#!/usr/bin/env python3
"""Differential test: original CX II BootROM functions (Unicorn) vs reconstructed C.

usage: tests/difftest.py <btrom.img.tns> <out/test.elf>
Maps the first 256 KB of btrom.img.tns at 0x00000000, SRAM at 0xA4020000..0xA4040000,
test code at 0x20000000, stack at 0x30000000..0x30010000, scratch buffers at
0x50000000..0x50010000, and return trap at 0x40000000.
"""
import csv, multiprocessing, os, random, struct, subprocess, sys, time
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.arm_const import (
    UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3,
    UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
    UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11,
    UC_ARM_REG_R12, UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC,
    UC_ARM_REG_CPSR, UC_CPU_ARM_926,
)

ROOT = Path(__file__).resolve().parent.parent
ROM_BASE = 0x00000000
ROM_SIZE = 0x40000
CODE_BASE = 0x20000000
STACK_BASE = 0x30000000
STACK_TOP = 0x30010000
TRAP = 0x40000000
BUF_BASE = 0x50000000
BUF_SIZE = 0x10000
SRAM_BASE = 0xA4020000
SRAM_SIZE = 0x20000
MMIO_BASE = 0x90000000
MMIO_SIZE = 0x200000
VIC_BASE = 0xDC000000
VIC_SIZE = 0x10000


def load_syms(elf_path):
    out = subprocess.check_output(["arm-none-eabi-readelf", "-sW", str(elf_path)], text=True)
    syms = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 8 and p[3] == "FUNC" and not p[7].startswith("$"):
            syms[p[7]] = int(p[1], 16)
    return syms


_Z256 = b"\x00" * 256
_ZERO_REGS = (
    UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3,
    UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
    UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11,
    UC_ARM_REG_R12,
)
_INIT_CPSR = 0x400001D3


_AUTO_STUB_MIRROR = {}
_CALLEE_REGS = (
    UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
    UC_ARM_REG_R8, UC_ARM_REG_R9, UC_ARM_REG_R10, UC_ARM_REG_R11,
)
_CALL_LOG_PAGE = BUF_BASE + 0xB000
_SP_INIT = STACK_TOP - 0x100
# Explicit benign words where ROM vs ELF legitimately differ (e.g. adjacent .rodata overread).
_DIRTY_IGNORE_WORDS = {
    "Ncs_Create_Ssl_Sem": {0x50000214},  # SMC_Create_Semaphore copies 8B from "SSL\0" (4B adjacent .rodata)
    "nand_ctx_init": {0x50000024},       # same, from "NAND\0" (3B adjacent .rodata)
    "console_reset_and_flush": {0x5000900C},  # mock drv_ioctl records scratch r3 into req.arg0
}


def _same_result(r_rom, r_elf, vr, ve):
    """Equal return values, or pointers to equal strings in the ROM and in the relocated ELF."""
    if vr == ve:
        return True
    if not (0x203E0 <= vr < 0x2233C and CODE_BASE <= ve < CODE_BASE + r_elf.code_size):
        return False
    text = r_rom.rom[vr:r_rom.rom.index(b"\0", vr) + 1]
    return bytes(r_elf.uc.mem_read(ve, len(text))) == text


def _same_mem(r_rom, r_elf, b_rom, b_elf):
    """Equal bytes, except that words may be pointers to equal strings (see _same_result)."""
    if b_rom == b_elf:
        return True
    if len(b_rom) % 4:
        return False
    return all(_same_result(r_rom, r_elf, vr, ve)
               for (vr,), (ve,) in zip(struct.iter_unpack("<I", b_rom), struct.iter_unpack("<I", b_elf)))


def _check_post_state(name, r_rom, r_elf, code_end):
    """Verify callee-saved registers, SP balance, and all non-stack dirty memory pages."""
    uc_rom = r_rom.uc
    uc_elf = r_elf.uc
    for idx, reg in enumerate(_CALLEE_REGS, 4):
        vr = uc_rom.reg_read(reg)
        ve = uc_elf.reg_read(reg)
        if vr != ve or ve != 0:
            return f"reg r{idx}: rom=0x{vr:08X} elf=0x{ve:08X} (expected 0)"
    sr = uc_rom.reg_read(UC_ARM_REG_SP)
    se = uc_elf.reg_read(UC_ARM_REG_SP)
    if sr != _SP_INIT or se != _SP_INIT:
        return f"sp imbalance: rom=0x{sr:08X} elf=0x{se:08X} (expected 0x{_SP_INIT:08X})"
    # Compare all non-stack dirty pages (skipping CALL_LOG scratch page unless in check_mem).
    ign = _DIRTY_IGNORE_WORDS.get(name)
    pages = r_rom.dirty | r_elf.dirty
    for pg in pages:
        if STACK_BASE <= pg < STACK_TOP or pg == _CALL_LOG_PAGE:
            continue
        br = bytes(uc_rom.mem_read(pg, 256))
        be = bytes(uc_elf.mem_read(pg, 256))
        if br == be:
            continue
        for woff in range(0, 256, 4):
            if br[woff:woff + 4] == be[woff:woff + 4]:
                continue
            addr = pg + woff
            if ign and addr in ign:
                continue
            wr = struct.unpack_from("<I", br, woff)[0]
            we = struct.unpack_from("<I", be, woff)[0]
            # Allow relocated ROM-vs-ELF code/rodata pointers and stack-frame pointers.
            if (wr < ROM_SIZE and CODE_BASE <= we < code_end) or (
                STACK_BASE <= wr < STACK_TOP and STACK_BASE <= we < STACK_TOP
            ):
                continue
            return f"dirty mem[0x{addr:08X}]: rom=0x{wr:08X} != elf=0x{we:08X}"
    return None


class UcRunner:
    """Reusable Unicorn ARM926EJ-S instance with fast 256-byte dirty-page isolation."""

    def __init__(self, rom, code_bin):
        self.rom = rom
        self.code_bin = code_bin
        self.code_size = max(0x10000, (len(code_bin) + 0xFFF) & ~0xFFF)
        uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        uc.ctl_set_cpu_model(UC_CPU_ARM_926)
        uc.mem_map(ROM_BASE, ROM_SIZE)
        uc.mem_write(ROM_BASE, rom)
        uc.mem_map(CODE_BASE, self.code_size)
        uc.mem_write(CODE_BASE, code_bin)
        uc.mem_map(STACK_BASE, 0x10000)
        uc.mem_map(TRAP, 0x1000)
        uc.mem_map(BUF_BASE, BUF_SIZE)
        uc.mem_map(0x10000000, 0x1000000)
        uc.mem_map(SRAM_BASE, SRAM_SIZE)
        uc.mem_map(0xA4010000, 0x10000)
        uc.mem_map(MMIO_BASE, MMIO_SIZE)
        uc.mem_map(0xBC000000, 0x1000)
        uc.mem_map(0xCC000000, 0x1000)
        uc.mem_map(VIC_BASE, VIC_SIZE)
        self.uc = uc
        self.dirty = set()
        self.undo = []

        def _on_write(uc_inst, access, addr, size, value, user_data):
            start = addr & ~0xFF
            end = (addr + max(size, 1) - 1) & ~0xFF
            d = self.dirty
            while start <= end:
                d.add(start)
                start += 0x100

        uc.hook_add(UC_HOOK_MEM_WRITE, _on_write)

    def reset(self):
        uc = self.uc
        if self.undo:
            for a, orig in reversed(self.undo):
                uc.mem_write(a, orig)
                uc.ctl_remove_cache(a, a + len(orig))
            self.undo.clear()
        if self.dirty:
            rom = self.rom
            code_bin = self.code_bin
            code_end = CODE_BASE + self.code_size
            code_len = len(code_bin)
            for pg in self.dirty:
                if pg < ROM_SIZE:
                    uc.mem_write(pg, rom[pg:pg + 0x100])
                    uc.ctl_remove_cache(pg, pg + 0x100)
                elif CODE_BASE <= pg < code_end:
                    off = pg - CODE_BASE
                    if off < code_len:
                        chunk = code_bin[off:off + 0x100]
                        if len(chunk) < 0x100:
                            chunk = chunk + _Z256[:0x100 - len(chunk)]
                        uc.mem_write(pg, chunk)
                    else:
                        uc.mem_write(pg, _Z256)
                    uc.ctl_remove_cache(pg, pg + 0x100)
                else:
                    uc.mem_write(pg, _Z256)
            self.dirty.clear()

    def run(self, addr, args=(), mem_init=None, max_insns=2000000, on_read=None):
        self.reset()
        uc = self.uc
        if mem_init:
            dirty = self.dirty
            undo = self.undo
            code_end = CODE_BASE + self.code_size
            for a, data in mem_init.items():
                n = len(data)
                if n == 0:
                    continue
                if a < ROM_SIZE or (CODE_BASE <= a < code_end):
                    undo.append((a, bytes(uc.mem_read(a, n))))
                    uc.mem_write(a, data)
                    uc.ctl_remove_cache(a, a + n)
                    if a < ROM_SIZE and a in _AUTO_STUB_MIRROR:
                        ea = _AUTO_STUB_MIRROR[a]
                        if ea not in mem_init:
                            undo.append((ea, bytes(uc.mem_read(ea, n))))
                            uc.mem_write(ea, data)
                            uc.ctl_remove_cache(ea, ea + n)
                    continue
                pg = a & ~0xFF
                end = (a + n - 1) & ~0xFF
                while pg <= end:
                    dirty.add(pg)
                    pg += 0x100
                uc.mem_write(a, data)
                if BUF_BASE <= a < BUF_BASE + 0x10000:
                    uc.ctl_remove_cache(a, a + n)
        rh = uc.hook_add(UC_HOOK_MEM_READ, on_read) if on_read else None
        for r in _ZERO_REGS:
            uc.reg_write(r, 0)
        uc.reg_write(UC_ARM_REG_CPSR, _INIT_CPSR)
        sp = STACK_TOP - 0x100
        if len(args) > 4:
            for i, v in enumerate(args[4:]):
                uc.mem_write(sp + 4 * i, struct.pack("<I", v & 0xFFFFFFFF))
            self.dirty.add(sp & ~0xFF)
        uc.reg_write(UC_ARM_REG_SP, sp)
        uc.reg_write(UC_ARM_REG_LR, TRAP)
        for r, v in zip(_ZERO_REGS[:4], args):
            uc.reg_write(r, v & 0xFFFFFFFF)
        try:
            uc.emu_start(addr, TRAP, count=max_insns)
        finally:
            if rh is not None:
                uc.hook_del(rh)
        pc = uc.reg_read(UC_ARM_REG_PC)
        assert pc == TRAP, f"did not return to TRAP (pc=0x{pc:08X})"
        return uc.reg_read(UC_ARM_REG_R0), uc


_RUNNER_PAIR = None


def _get_runners(rom, code_bin):
    global _RUNNER_PAIR
    if _RUNNER_PAIR is None:
        _RUNNER_PAIR = (UcRunner(rom, code_bin), UcRunner(rom, code_bin))
    return _RUNNER_PAIR


def run_once(rom, code_bin, addr, args=(), mem_init=None, max_insns=2000000, on_read=None):
    # Use distinct runners for ROM vs ELF addresses so callers can compare both post-run.
    r_rom, r_elf = _get_runners(rom, code_bin)
    runner = r_elf if addr >= CODE_BASE else r_rom
    return runner.run(addr, args, mem_init, max_insns, on_read)


_FUZZ_SHARED = None


def _is_ptr_like(v):
    return (
        0x20000000 <= v < 0x20200000
        or 0x30000000 <= v < 0x30010000
        or 0x40000000 <= v < 0x40010000
        or 0x50000000 <= v < 0x50010000
        or 0xA4000000 <= v < 0xA4040000
        or 0x90000000 <= v < 0x90200000
        or 0xBC000000 <= v < 0xBC001000
        or 0xCC000000 <= v < 0xCC001000
        or 0xDC000000 <= v < 0xDC010000
    )


_AUTO_EDGE_U32 = (
    0, 1, 2, 3, 4, 7, 8, 15, 16, 31, 32, 63, 64, 127, 128, 255, 256,
    0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE, 0xFFFFFFFF,
)
_SAFE_SCALAR_FUNCS = frozenset((
    "boot_set_progress", "crypt_sha_cmd_process_block", "crypt_sha_cmd_read_digest",
    "drv_broadcast_ready", "drv_broadcast_verbose", "nand_cmd_read_spare", "nand_cmd_write_spare",
    "nand_part_cmd_limit_to_chip", "nand_part_cmd_locate_all", "nand_part_cmd_restore_limit",
    "nand_part_cmd_set_blocks", "nor_cmd_1021", "nor_cmd_1031", "pmu_clr_800_mode", "pmu_cmd_1009",
    "pmu_cmd_1015", "pmu_cmd_enter_sleep", "pmu_cmd_get_rail", "pmu_cmd_periph_is_off",
    "pmu_cmd_periph_off", "pmu_cmd_periph_on", "pmu_cmd_set_800_mode", "pmu_cmd_set_818_bit4",
    "pmu_cmd_set_mode", "pmu_cmd_set_rail", "pmu_cmd_wakeup_ack", "pmu_cmd_wakeup_disable",
    "pmu_cmd_wakeup_enable", "pmu_set_800_mode", "pmu_set_direct_clock_reads",
    "sdram_cmd_get_init_table", "sdram_cmd_init", "sdram_cmd_set_init_table", "sfc_cmd_read_info",
    "vic_set_intenable",
))


def _auto_rand_u32(r):
    return r.choice(_AUTO_EDGE_U32) if r.random() < 0.35 else r.getrandbits(32)


def _mutate_auto_case(r, name, args, mem_init):
    # Safely mutate scalar args for known scalar-taking wrappers.
    if args and name in _SAFE_SCALAR_FUNCS:
        new_args = []
        for a in args:
            if name.startswith("nor_cmd_") and len(new_args) == 0:
                new_args.append(a)  # keep the sub_id
            elif name == "console_set_port":
                new_args.append(r.choice((0, 1, 2, 3, 255, _auto_rand_u32(r))))
            elif _is_ptr_like(a):
                new_args.append(a)
            else:
                new_args.append(_auto_rand_u32(r))
        args = tuple(new_args)

    if not mem_init:
        return args, mem_init

    lb2 = BUF_BASE + 0x9100
    lb3 = BUF_BASE + 0x9200
    mut = None
    for a, data in mem_init.items():
        if a == lb2 and len(data) == 52:
            if mut is None:
                mut = dict(mem_init)
            words = list(struct.unpack("<13I", data))
            words[10] = _auto_rand_u32(r)  # status
            words[11] = _auto_rand_u32(r)  # arg0
            mut[a] = struct.pack("<13I", *words)
        elif a == lb3 and len(data) == 40:
            if mut is None:
                mut = dict(mem_init)
            words = list(struct.unpack("<10I", data))
            words[6] = _auto_rand_u32(r)   # status
            words[7] = _auto_rand_u32(r)   # arg0
            words[8] = _auto_rand_u32(r)   # out0
            words[9] = r.getrandbits(16)   # write_u16
            mut[a] = struct.pack("<10I", *words)
        elif a in (0x90140800, 0x90140804, 0x90140810, 0x90140830, 0x90140834, 0x90140858,
                   0x90120004, 0x90120010, 0x900A0000, 0xA402A70C, 0xA4028360,
                   0xA402A72C, 0xA402DC00, 0xA402EC04, 0xDC000010, 0xDC000014,
                   0xBC000000, 0xBC000004, 0xBC000008, 0xBC00000C, 0xBC000010):
            if mut is None:
                mut = dict(mem_init)
            if len(data) == 1:
                mut[a] = bytes((r.choice((0, 1, 2, 255)),))
            elif len(data) == 4:
                mut[a] = struct.pack("<I", _auto_rand_u32(r))
    return args, (mut if mut is not None else mem_init)


def _fuzz_worker(shard_args):
    shard_id, jobs = shard_args
    rom, code_bin, syms, auto_specs = _FUZZ_SHARED
    import fuzz_cases
    r_rom = UcRunner(rom, code_bin)
    r_elf = UcRunner(rom, code_bin)
    count = 0
    mismatches = 0
    first_err = None
    per = {}

    def _run_case(idx, name, rom_addr, args, mem_init, check_mem, cmp_ret, on_read_fn):
        nonlocal count, mismatches, first_err
        elf_addr = syms[name]
        try:
            r0_rom, uc_rom = r_rom.run(rom_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
            r0_elf, uc_elf = r_elf.run(elf_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
        except Exception as exc:
            c, b = per.get(name, (0, 0))
            per[name] = (c + 1, b + 1)
            count += 1
            mismatches += 1
            if first_err is None:
                first_err = f"{name} fuzz#{idx} args={tuple(hex(a) for a in args)} EXC: {type(exc).__name__}: {exc}"
            return
        ok = True
        err = None
        if cmp_ret and not _same_result(r_rom, r_elf, r0_rom, r0_elf):
            ok = False
            err = f"{name} fuzz#{idx} args={tuple(hex(a) for a in args)}: r0 rom=0x{r0_rom:08X} != elf=0x{r0_elf:08X}"
        if ok and check_mem:
            for ma, mlen in check_mem:
                b_rom = bytes(uc_rom.mem_read(ma, mlen))
                b_elf = bytes(uc_elf.mem_read(ma, mlen))
                if not _same_mem(r_rom, r_elf, b_rom, b_elf):
                    ok = False
                    err = f"{name} fuzz#{idx} args={tuple(hex(a) for a in args)} mem[0x{ma:08X}:{mlen}]: rom={b_rom.hex()} != elf={b_elf.hex()}"
                    break
        if ok:
            pst = _check_post_state(name, r_rom, r_elf, CODE_BASE + r_elf.code_size)
            if pst:
                ok = False
                err = f"{name} fuzz#{idx} args={tuple(hex(a) for a in args)} {pst}"
        c, b = per.get(name, (0, 0))
        per[name] = (c + 1, b + (0 if ok else 1))
        count += 1
        if not ok:
            mismatches += 1
            if first_err is None:
                first_err = err

    idx = 0
    for name, rom_addr, args, mem_init, check_mem, cmp_ret in fuzz_cases.iter_fuzz_cases():
        if idx % jobs == shard_id:
            _run_case(idx, name, rom_addr, args, mem_init, check_mem, cmp_ret, None)
        idx += 1

    # Auto-fuzz every remaining tested function (deterministic per-function RNG).
    for name, rom_addr, cases, check_mem, cmp_ret, on_read_fn, n_auto in auto_specs:
        r = random.Random(20261225 ^ (rom_addr * 0x9E3779B1))
        nc = len(cases)
        for k in range(n_auto):
            if idx % jobs == shard_id:
                base_args, base_mem = cases[k % nc]
                args, mem_init = _mutate_auto_case(r, name, base_args, base_mem)
                _run_case(idx, name, rom_addr, args, mem_init, check_mem, cmp_ret, on_read_fn)
            else:
                # Advance RNG identically? No, each func has its own deterministic RNG;
                # run only on our shard to avoid wasted RNG calls.
                pass
            idx += 1
    return count, mismatches, per, first_err


def check_fn(rom, code_bin, syms, name, rom_addr, cases, check_mem=(), on_read_fn=None):
    elf_addr = syms[name]
    r_rom, r_elf = _get_runners(rom, code_bin)
    code_end = CODE_BASE + r_elf.code_size
    for idx, (args, mem_init) in enumerate(cases):
        r0_rom, uc_rom = run_once(rom, code_bin, rom_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
        r0_elf, uc_elf = run_once(rom, code_bin, elf_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
        if not _same_result(r_rom, r_elf, r0_rom, r0_elf):
            raise AssertionError(
                f"{name} case {idx} args={tuple(hex(a) for a in args)}: "
                f"r0 rom=0x{r0_rom:08X} != elf=0x{r0_elf:08X}"
            )
        for ma, mlen in check_mem:
            b_rom = bytes(uc_rom.mem_read(ma, mlen))
            b_elf = bytes(uc_elf.mem_read(ma, mlen))
            if not _same_mem(r_rom, r_elf, b_rom, b_elf):
                raise AssertionError(
                    f"{name} case {idx} mem[0x{ma:08X}:{mlen}]: "
                    f"rom={b_rom.hex()} != elf={b_elf.hex()}"
                )
        pst = _check_post_state(name, r_rom, r_elf, code_end)
        if pst:
            raise AssertionError(f"{name} case {idx} {pst}")
    return len(cases)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    rom = Path(sys.argv[1]).read_bytes()[:ROM_SIZE]
    elf_path = Path(sys.argv[2])
    code_bin = Path(str(elf_path) + ".bin").read_bytes()
    syms = load_syms(elf_path)
    rng = random.Random(20180302)

    def rand_auth():
        return {0xA4029400: struct.pack("<6I", rng.randint(0, 2), rng.randint(0, 3),
                                        rng.choice([0, 0x50000100]), rng.choice([0, 0x50000200]),
                                        rng.choice([0, 0x50000300]), rng.choice([0, 0x50000400]))}

    def rand_geom():
        return {0xA402A624: struct.pack("<9IB", *[rng.randint(0, 0xFFFF) for _ in range(3)],
                                        rng.randint(8, 14), rng.randint(0, 0xFFFFFFFF),
                                        rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF),
                                        0, 0, rng.randint(0, 255))}

    def rand_buf_pair(size=128):
        return {BUF_BASE: bytes(rng.getrandbits(8) for _ in range(size)),
                BUF_BASE + 0x1000: bytes(rng.getrandbits(8) for _ in range(size))}

    # Note: ROM_BASE + 0x... markers are parsed by tools/progress.py for "tested" counts.
    tests = [
        ("auth_set_prod_tables", ROM_BASE + 0x00001000,
         [((rng.choice([0, 0x50001000]), rng.choice([0, 0x50002000])), rand_auth()) for _ in range(16)],
         [(0xA4029400, 24)]),
        ("auth_set_dev_tables", ROM_BASE + 0x00001028,
         [((rng.choice([0, 0x50001000]), rng.choice([0, 0x50002000])), rand_auth()) for _ in range(16)],
         [(0xA4029400, 24)]),
        ("auth_get_root_table", ROM_BASE + 0x00001050,
         [((), rand_auth()) for _ in range(16)], []),
        ("auth_get_entry", ROM_BASE + 0x0000107C,
         [((rng.choice([0, 1, 15, 31, 32, 100, 0xFFFFFFFF]),), rand_auth()) for _ in range(24)], []),
        ("auth_is_dev_mode", ROM_BASE + 0x000010C0,
         [((), rand_auth()) for _ in range(8)], []),
        ("auth_toggle_dev_mode", ROM_BASE + 0x000010D0,
         [((), rand_auth()) for _ in range(12)], [(0xA4029400, 24)]),
        ("auth_clear_dev_mode", ROM_BASE + 0x000010EC,
         [((), rand_auth()) for _ in range(8)], [(0xA4029400, 24)]),
        ("auth_entry_size", ROM_BASE + 0x00001130, [((), {})], []),

        ("nand_geom_get", ROM_BASE + 0x00003E4C, [((), rand_geom())], []),
        ("nand_geom_page_size", ROM_BASE + 0x00003E58, [((), rand_geom()) for _ in range(16)], []),
        ("nand_geom_spare_size", ROM_BASE + 0x00003E70, [((), rand_geom()) for _ in range(16)], []),
        ("nand_geom_page_align_down", ROM_BASE + 0x00003E80,
         [((rng.randint(0, 0xFFFFFFFF),), rand_geom()) for _ in range(16)], []),
        ("nand_geom_block_count", ROM_BASE + 0x00003EE4, [((), rand_geom()) for _ in range(16)], []),
        ("nand_geom_user_spare_size", ROM_BASE + 0x00003EF4, [((), rand_geom()) for _ in range(16)], []),

        ("nand_part_get_start", ROM_BASE + 0x000058D8,
         [((rng.randint(0, 20),), {0xA402A6CC: bytes(rng.getrandbits(8) for _ in range(128))}) for _ in range(16)], []),
        ("nand_part_get_blocks", ROM_BASE + 0x000058E8,
         [((rng.randint(0, 20),), {0xA4027BA0: bytes(rng.getrandbits(8) for _ in range(128))}) for _ in range(16)], []),
        ("nand_part_set_blocks", ROM_BASE + 0x000058F8,
         [((rng.randint(0, 20), rng.randint(0, 0xFFFFFFFF)), {0xA4027BA0: bytes(128)}) for _ in range(16)],
         [(0xA4027BA0, 128)]),
        ("nand_part_restore_limit", ROM_BASE + 0x00005908,
         [((), {0xA402A6CC: bytes(rng.getrandbits(8) for _ in range(128))}) for _ in range(8)],
         [(0xA402A6CC, 128)]),

        ("isdigit", ROM_BASE + 0x00013704,
         [((c,), {}) for c in list(range(-2, 130)) + [0xFF, 0x130, 0xFFFFFFFF]], []),
        ("isxdigit", ROM_BASE + 0x00013718,
         [((c,), {}) for c in list(range(-2, 130)) + [0xFF, 0x141, 0xFFFFFFFF]], []),
        ("toupper", ROM_BASE + 0x00013754,
         [((c,), {}) for c in list(range(-2, 130)) + [0xFF, 0x161, 0xFFFFFFFF]], []),

        ("strlen", ROM_BASE + 0x000155FC,
         [((BUF_BASE + off,), {BUF_BASE: b"\x00" + b"abc\x00" + b"A" * 50 + b"\x00"})
          for off in (0, 1, 2, 3, 4, 5, 54, 55)], []),
        ("memset", ROM_BASE + 0x00015498,
         [((BUF_BASE + align, val, n), rand_buf_pair(160))
          for align in (0, 1, 2, 3)
          for val in (0, 0x5A, 0x1FF)
          for n in (0, 1, 2, 3, 4, 31, 32, 33, 36, 63, 64, 97)],
         [(BUF_BASE, 160)]),
        ("strncpy", ROM_BASE + 0x00015624,
         [((BUF_BASE, BUF_BASE + 0x1000, n),
           {BUF_BASE: b"\xAA" * 64, BUF_BASE + 0x1000: s.ljust(64, b"\x00")})
          for s in (b"", b"a", b"ab", b"hello", b"1234567890abcdef")
          for n in (0, 1, 2, 3, 4, 5, 6, 12, 20)],
         [(BUF_BASE, 64)]),
        ("isspace", ROM_BASE + 0x000157D0,
         [((c,), {}) for c in list(range(-2, 130)) + [0xFF, 0x120, 0xFFFFFFFF]], []),

        ("gpio_is_valid", ROM_BASE + 0x0000174C,
         [((v,), {}) for v in (0, 1, 31, 32, 33, 100, 0xFFFFFFFF)], []),
        ("sdram_init_done", ROM_BASE + 0x00003A94,
         [((), {0x90120004: struct.pack("<I", v)}) for v in (0, 0xFF, 0x100, 0x1FF, 0xFFFFFFFF)], []),

        ("pmu_rail0_is_ready", ROM_BASE + 0x00005F68,
         [((), {0x90140858: struct.pack("<I", v)}) for v in (0, 4, 8, 12, 0x3C, 0xFF, 0xFFFFFFFF)], []),
        ("pmu_rail1_is_ready", ROM_BASE + 0x00005F88,
         [((), {0x90140858: struct.pack("<I", v)}) for v in (0, 0x10, 0x20, 0x30, 0x3C, 0xFF, 0xFFFFFFFF)], []),
        ("pmu_wakeup_ack_all", ROM_BASE + 0x00005FF4,
         [((), {0x90140000: struct.pack("<I", 0x12345678)})], [(0x90140000, 4)]),
        ("pmu_get_on_key_level", ROM_BASE + 0x00006008,
         [((), {0x90140810: struct.pack("<I", v)}) for v in (0, 1, 0x100, 0x101, 0xFFFFFFFF)], []),
        ("pmu_inc_clamp_32", ROM_BASE + 0x00006178,
         [((v,), {}) for v in (0, 1, 31, 32, 33, 100, 0xFFFFFFFF)], []),
        ("pmu_dec_floor_3", ROM_BASE + 0x00006184,
         [((v,), {}) for v in (0, 1, 2, 3, 4, 5, 100, 0xFFFFFFFF)], []),
        ("pmu_get_810_bit0", ROM_BASE + 0x00006190,
         [((), {0x90140810: struct.pack("<I", v)}) for v in (0, 1, 2, 0x100, 0x101, 0xFFFFFFFF)], []),
        ("pmu_set_804_bit8", ROM_BASE + 0x0000627C,
         [((), {0x90140804: struct.pack("<I", v)}) for v in (0, 1, 0x100, 0xFF00)], [(0x90140804, 4)]),
        ("pmu_clear_804_bit8", ROM_BASE + 0x00006294,
         [((), {0x90140804: struct.pack("<I", v)}) for v in (0, 0x100, 0xFFFF, 0xFFFFFFFF)], [(0x90140804, 4)]),

        ("ptt_clear_entry", ROM_BASE + 0x00007954,
         [((BUF_BASE,), {BUF_BASE: b"\xFF" * 16})], [(BUF_BASE, 16)]),
        ("console_get_port", ROM_BASE + 0x00007FBC,
         [((), {0xA402A72C: bytes([v])}) for v in (0, 1, 0x7F, 0xFF)], []),
        ("uart_clear_stats", ROM_BASE + 0x00008734,
         [((BUF_BASE,), {BUF_BASE: b"\xAA" * 80})], [(BUF_BASE, 80)]),
        ("sfc_rx_ready", ROM_BASE + 0x00008B64,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", v)})
          for v in (0, 1, 2, 3, 0xFFFFFFFF)], []),
        ("sfc_tx_ready", ROM_BASE + 0x00008B78,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", v)})
          for v in (0, 1, 2, 3, 0xFFFFFFFF)], []),
        ("sfc_cmd_complete", ROM_BASE + 0x00008B88,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x124: struct.pack("<I", v)})
          for v in (0, 1, 2, 3, 0xFFFFFFFF)], []),
        ("timer2_read_inv16", ROM_BASE + 0x00009478,
         [((), {0x900D0024: struct.pack("<I", v)}) for v in (0, 1, 0x1234, 0xFFFF, 0xFFFFFFFF)], []),
        ("keypad_is_key_pressed", ROM_BASE + 0x0000E2AC,
         [((r, c), {0xA402CC60: bytes(rng.getrandbits(8) for _ in range(128))})
          for r in (0, 1, 5, 11) for c in (0, 3, 7, 15)], []),
        ("keypad_scan_done", ROM_BASE + 0x0000E468,
         [((), {0xA402CCD8: struct.pack("<I", v)}) for v in (0, 1, 0xDEADBEEF)], []),
        ("crc32_init", ROM_BASE + 0x0000F888, [((), {})], []),
        ("crc32_finish", ROM_BASE + 0x0000F890,
         [((v,), {}) for v in (0, 1, 0x12345678, 0xFFFFFFFF)], []),
        ("hex_nibble", ROM_BASE + 0x000117D0,
         [((v,), {}) for v in list(range(32)) + [0xFF, 0xFFFFFFFF]], []),

        ("vic_enable_irq", ROM_BASE + 0x00013308,
         [((i,), {0xA4028394: struct.pack("<I", BUF_BASE), BUF_BASE: struct.pack("<4I", 0, 5, 12, 31)})
          for i in range(4)], [(0xDC000010, 4)]),
        ("vic_disable_irq", ROM_BASE + 0x0001337C,
         [((i,), {0xA4028394: struct.pack("<I", BUF_BASE), BUF_BASE: struct.pack("<4I", 0, 5, 12, 31)})
          for i in range(4)], [(0xDC000014, 4)]),
        ("vic_get_irq_bit", ROM_BASE + 0x000133E8,
         [((i,), {0xA4028394: struct.pack("<I", BUF_BASE), BUF_BASE: struct.pack("<4I", 0, 5, 12, 31)})
          for i in range(4)], []),
        ("vic_get_intenable", ROM_BASE + 0x000133FC,
         [((), {0xDC000010: struct.pack("<I", v)}) for v in (0, 0x101, 0xDEADBEEF)], []),
        ("vic_set_intenable", ROM_BASE + 0x00013408,
         [((v,), {}) for v in (0, 0x101, 0xDEADBEEF)], [(0xDC000010, 4)]),
        ("vic_clear_all_irqs", ROM_BASE + 0x00013414,
         [((), {0xDC000014: struct.pack("<I", 0)})], [(0xDC000014, 4)]),

        ("pool_table_set_default", ROM_BASE + 0x0001357C,
         [((i, 0x12340000 + i), {0xA402ECE0: bytes(16)}) for i in (0, 1, 2, 0xFFFFFFFF)],
         [(0xA402ECE0, 16)]),
        ("pool_table_get_default", ROM_BASE + 0x00013590,
         [((i,), {0xA402ECE0: struct.pack("<2I", 0x1111, 0x2222)}) for i in (0, 1, 2, 0xFFFFFFFF)], []),
        ("pool_table_set", ROM_BASE + 0x000135A8,
         [((i, 0x55550000 + i), {0xA402ECE0: bytes(168)}) for i in (0, 1, 37, 38, 0xFFFFFFFF)],
         [(0xA402ECE0, 168)]),
        ("pool_table_get", ROM_BASE + 0x000135C0,
         [((i, fb), {0xA402ECE0: struct.pack("<2I", 0xAAAA, 0xBBBB) + struct.pack("<38I", *[0 if k % 2 == 0 else 0x100 + k for k in range(38)])})
          for i in (0, 1, 2, 37, 38) for fb in (0, 1, 2)], []),

        ("IOI_Initialize", ROM_BASE + 0x00016D2C, [((), {0xA402FCB8: b"\xFF" * 16})], [(0xA402FCB8, 16)]),
        ("MBI_Initialize", ROM_BASE + 0x00016D58, [((), {0xA402FD70: b"\xFF" * 12})], [(0xA402FD70, 12)]),
        ("PII_Initialize", ROM_BASE + 0x00016D84, [((), {0xA402FD80: b"\xFF" * 16})], [(0xA402FD80, 16)]),
        ("PMI_Initialize", ROM_BASE + 0x00017198, [((), {0xA402FCC8: b"\xFF" * 12})], [(0xA402FCC8, 12)]),
        ("QUI_Initialize", ROM_BASE + 0x000171C4, [((), {0xA402FD90: b"\xFF" * 12})], [(0xA402FD90, 12)]),
        ("SMI_Initialize", ROM_BASE + 0x000171FC, [((), {0xA402F710: b"\xFF" * 16})], [(0xA402F710, 16)]),
        ("TMC_Init_Task_Timer", ROM_BASE + 0x00017228,
         [((BUF_BASE, 0x12345678), {BUF_BASE: b"\xFF" * 24})], [(BUF_BASE, 24)]),
        ("DMI_Initialize", ROM_BASE + 0x000179E0, [((), {0xA402F720: b"\xFF" * 12})], [(0xA402F720, 12)]),
        ("ERI_Initialize", ROM_BASE + 0x00017A0C, [((), {0xA402F70C: b"\xFF" * 4})], [(0xA402F70C, 4)]),
        ("EVI_Initialize", ROM_BASE + 0x00017A20, [((), {0xA402FDA0: b"\xFF" * 16})], [(0xA402FDA0, 16)]),
        ("HII_Initialize", ROM_BASE + 0x00017A4C, [((), {0xA402FDB0: b"\xFF" * 24})], [(0xA402FDB0, 24)]),
        ("SHA1_Init", ROM_BASE + 0x00018368, [((), {})], []),
        ("SHA1_Update", ROM_BASE + 0x00018370, [((), {})], []),
        ("SHA1_Final", ROM_BASE + 0x00018378, [((), {})], []),
        ("SHA1", ROM_BASE + 0x00018380, [((), {})], []),
        ("i2d_X509_SIG", ROM_BASE + 0x000183CC, [((), {})], []),
        ("d2i_X509_SIG", ROM_BASE + 0x000183D4, [((), {})], []),
        ("RAND_bytes", ROM_BASE + 0x000183DC, [((), {})], []),
        ("BN_RECP_CTX_set", ROM_BASE + 0x000183EC, [((), {})], []),
        ("BN_mod_mul_reciprocal", ROM_BASE + 0x000183F4, [((), {})], []),
        ("OBJ_nid2obj", ROM_BASE + 0x000183FC, [((), {})], []),
        ("OBJ_obj2nid", ROM_BASE + 0x00018404, [((), {})], []),
        ("ERR_put_error", ROM_BASE + 0x0001A81C,
         [((1, 2, 3, 4), {STACK_TOP - 0x100: struct.pack("<I", 0xCAFEBABE), 0xA402FE44: bytes(4)})],
         [(0xA402FE44, 4)]),
        ("BN_CTX_start", ROM_BASE + 0x0001C728,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", 0x12345678), BUF_BASE + 0x288: struct.pack("<i", cnt) + bytes(48)})
          for cnt in (0, 1, 5, 11, 12, 20)],
         [(BUF_BASE + 0x288, 52)]),

        ("nand_geom_align_down_block", ROM_BASE + 0x00003E98,
         [((rng.randint(0, 0xFFFFFFFF),), rand_geom()) for _ in range(16)], []),
        ("pmu_prepare_sleep", ROM_BASE + 0x00006320,
         [((), {0x90140020: struct.pack("<I", 0x12), 0x90140850: bytes(8)})],
         [(0x90140020, 4), (0x90140850, 8)]),
        ("vic_select_irq", ROM_BASE + 0x00013354,
         [((i,), {0xA4028394: struct.pack("<I", BUF_BASE), BUF_BASE: struct.pack("<4I", 0, 5, 12, 31),
                  0xDC00000C: struct.pack("<I", 0xFFFFFFFF)}) for i in range(4)],
         [(0xDC00000C, 4)]),
        ("uart_save_regs", ROM_BASE + 0x000088E8,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
                         BUF_BASE + 0x124: struct.pack("<4I", 0x11, 0x22, 0x33, 0x44)})],
         [(BUF_BASE + 0x9C, 16)]),
        ("sfc_set_clk_mode", ROM_BASE + 0x00008C54,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x1C: struct.pack("<I", b),
                         BUF_BASE + 0x110: struct.pack("<I", 0xFF)}) for b in (0, 1, 2, 3)],
         [(BUF_BASE + 0x110, 4)]),
        ("sfc_set_clk_div", ROM_BASE + 0x00008C80,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x20: struct.pack("<I", b),
                         BUF_BASE + 0x110: struct.pack("<I", 0xFF)}) for b in (0, 1, 2, 3, 7)],
         [(BUF_BASE + 0x110, 4)]),
        ("CSC_Place_On_List", ROM_BASE + 0x0000A570,
         [((BUF_BASE, BUF_BASE + 0x10), {BUF_BASE: struct.pack("<I", 0)}),
          ((BUF_BASE, BUF_BASE + 0x20),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<2I", BUF_BASE + 0x10, BUF_BASE + 0x10)}),
          ((BUF_BASE, BUF_BASE + 0x30),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<2I", BUF_BASE + 0x20, BUF_BASE + 0x20),
            BUF_BASE + 0x20: struct.pack("<2I", BUF_BASE + 0x10, BUF_BASE + 0x10)})],
         [(BUF_BASE, 0x40)]),
        ("CSC_Priority_Place_On_List", ROM_BASE + 0x0000A5A0,
         [((BUF_BASE, BUF_BASE + 0x10),
           {BUF_BASE: struct.pack("<I", 0), BUF_BASE + 0x10: struct.pack("<3I", 0, 0, 5)}),
          ((BUF_BASE, BUF_BASE + 0x20),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<3I", BUF_BASE + 0x10, BUF_BASE + 0x10, 5),
            BUF_BASE + 0x20: struct.pack("<3I", 0, 0, 2)})]
         + [((BUF_BASE, BUF_BASE + 0x30),
             {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
              BUF_BASE + 0x10: struct.pack("<3I", BUF_BASE + 0x20, BUF_BASE + 0x20, 2),
              BUF_BASE + 0x20: struct.pack("<3I", BUF_BASE + 0x10, BUF_BASE + 0x10, 8),
              BUF_BASE + 0x30: struct.pack("<3I", 0, 0, prio)}) for prio in (1, 2, 5, 8, 9)],
         [(BUF_BASE, 0x40)]),
        ("CSC_Remove_From_List", ROM_BASE + 0x0000A618,
         [((BUF_BASE, BUF_BASE + 0x10),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<2I", BUF_BASE + 0x10, BUF_BASE + 0x10)}),
          ((BUF_BASE, BUF_BASE + 0x10),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<2I", BUF_BASE + 0x20, BUF_BASE + 0x20),
            BUF_BASE + 0x20: struct.pack("<2I", BUF_BASE + 0x10, BUF_BASE + 0x10)}),
          ((BUF_BASE, BUF_BASE + 0x10),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
            BUF_BASE + 0x10: struct.pack("<2I", BUF_BASE + 0x30, BUF_BASE + 0x20),
            BUF_BASE + 0x20: struct.pack("<2I", BUF_BASE + 0x10, BUF_BASE + 0x30),
            BUF_BASE + 0x30: struct.pack("<2I", BUF_BASE + 0x20, BUF_BASE + 0x10)})],
         [(BUF_BASE, 0x40)]),
        ("pmu_set_direct_clock_reads", ROM_BASE + 0x00006F64,
         [((v,), {0xA402A70C: bytes(4)}) for v in (0, 1, 0xDEADBEEF)], [(0xA402A70C, 4)]),
        ("get_errno_addr", ROM_BASE + 0x0000DE48, [((), {})], []),
        ("batt_read_stub", ROM_BASE + 0x0000DE80, [((), {})], []),
        ("pmu_rails_busy_stub", ROM_BASE + 0x0000DED0, [((), {})], []),
        ("boot_get_stage", ROM_BASE + 0x0000DF6C, [((), {})], []),
        ("mmu_get_l1_entry", ROM_BASE + 0x000112A4,
         [((va,), {0xA4034000: bytes(rng.getrandbits(8) for _ in range(256))})
          for va in (0, 0x00100000, 0x00F00000, 0x03F00000)], []),
        ("drv_table_start", ROM_BASE + 0x0001156C, [((), {})], []),
        ("set_verbose_log", ROM_BASE + 0x00011694,
         [((v,), {0xA4028360: bytes(4)}) for v in (0, 1, 0xCAFEBABE)], [(0xA4028360, 4)]),
        ("drv_get_nu_driver", ROM_BASE + 0x000116B4,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE + 0x74: struct.pack("<I", 0), BUF_BASE + 0x80: struct.pack("<I", 0x50001000)}),
          ((BUF_BASE,), {BUF_BASE + 0x74: struct.pack("<I", 1), BUF_BASE + 0x80: struct.pack("<I", 0x50001000)})],
         []),
        ("misc_cache_chip_id", ROM_BASE + 0x000116D0,
         [((), {0xA402EC04: struct.pack("<IB", 0, 0), 0x900A0000: struct.pack("<I", 0x12345678)}),
          ((), {0xA402EC04: struct.pack("<IB", 0xAABBCC, 0x55), 0x900A0000: struct.pack("<I", 0x12345678)})],
         [(0xA402EC04, 8)]),
        ("rand", ROM_BASE + 0x00015350,
         [((), {0xA402848C: struct.pack("<I", s)}) for s in (0, 1, 42, 0x12345678, 0xFFFFFFFF)],
         [(0xA402848C, 4)]),
        ("srand", ROM_BASE + 0x000153EC,
         [((s,), {0xA402848C: bytes(4)}) for s in (0, 1, 0xDEADBEEF)], [(0xA402848C, 4)]),
        ("get_pow10_table", ROM_BASE + 0x0001652C, [((), {})], []),
        ("get_pow10_neg_table", ROM_BASE + 0x00016538, [((), {})], []),
        # libc_ext.c
        ("popcount_u32", ROM_BASE + 0x0000E24C,
         [((x,), {}) for x in (0, 1, 2, 0xFF, 0x55555555, 0x80000001, 0xFFFFFFFF)], []),
        ("bit_length_u32", ROM_BASE + 0x0000EC6C,
         [((x,), {}) for x in (0, 1, 2, 3, 7, 8, 0x8000, 0x80000000, 0xFFFFFFFF)], []),
        ("sum8_checksum", ROM_BASE + 0x0000F3C8,
         [((BUF_BASE, ln), {BUF_BASE: bytes(range(32))}) for ln in (0, 1, 5, 16, 32)], []),
        ("crc32_update_byte", ROM_BASE + 0x0000F898,
         [((c, b), {}) for c, b in ((0xFFFFFFFF, 0), (0xFFFFFFFF, 0x41), (0x12345678, 0xFF), (0, 0x55))], []),
        ("memchr_nz", ROM_BASE + 0x0000FEE0,
         [((BUF_BASE, mx, tg), {BUF_BASE: b"hello\x00world"})
          for mx, tg in ((0, ord("h")), (5, ord("h")), (5, ord("o")), (10, ord("w")), (5, ord("z")))], []),
        ("u32_to_hex_str", ROM_BASE + 0x00010ED4,
         [((v, BUF_BASE, w), {BUF_BASE: b"\xAA" * 16})
          for v, w in ((0, 4), (0x12AB, 4), (0x12345, 4), (0xDEADBEEF, 8))], [(BUF_BASE, 10)]),
        ("zero_u32_array", ROM_BASE + 0x000112B8,
         [((BUF_BASE, n), {BUF_BASE: b"\x55" * 32}) for n in (0, 1, 4, 8)], [(BUF_BASE, 32)]),
        ("memcmp", ROM_BASE + 0x000153FC,
         [((BUF_BASE, BUF_BASE + 0x20, n), {BUF_BASE: b"abcdef", BUF_BASE + 0x20: b"abcxef"})
          for n in (0, 1, 3, 4, 6)]
         + [((BUF_BASE, BUF_BASE + 0x20, n), {BUF_BASE: b"abcxef", BUF_BASE + 0x20: b"abcdef"})
            for n in (3, 4, 6)], []),
        ("reverse_bytes", ROM_BASE + 0x000157E8,
         [((BUF_BASE, n), {BUF_BASE: bytes(range(16))}) for n in (0, 1, 2, 3, 4, 7, 16)], [(BUF_BASE, 16)]),
        ("strcpy_inline", ROM_BASE + 0x00015F80,
         [((BUF_BASE, BUF_BASE + 0x20), {BUF_BASE: b"\xCC" * 16, BUF_BASE + 0x20: s})
          for s in (b"\x00", b"A\x00", b"hello\x00", b"0123456789\x00")], [(BUF_BASE, 16)]),
        # pmu_ext.c
        ("pmu_periph_is_off", ROM_BASE + 0x00005F10,
         [((BUF_BASE, i), {BUF_BASE: bytes([0xFF, 0x80, 0x83, 0x00, 0x05]),
                           0x90140050: struct.pack("<I", 0x01),
                           0x90140060: struct.pack("<I", 0x20)}) for i in range(5)], []),
        ("pmu_get_rail_state", ROM_BASE + 0x00005FA8,
         [((BUF_BASE, i), {BUF_BASE: bytes(range(128))}) for i in (0, 1, 5, 16)], []),
        ("pmu_find_wakeup_source", ROM_BASE + 0x00005FB4,
         [((BUF_BASE,), {BUF_BASE: bytes([0xFF] * 0x1D + [0xFF, 2, 5] + [0xFF] * 20),
                         0x90140000: struct.pack("<I", m)}) for m in (0, 1 << 5, 1 << 2, 1 << 10)], []),
        ("pmu_find_freq_band", ROM_BASE + 0x00006020,
         [((f,), {}) for f in (0, 1000000, 50000000, 150000000, 300000000, 500000000)], []),
        ("pmu_freq_to_code", ROM_BASE + 0x00006054,
         [((f,), {}) for f in (0, 0x02FAF07F, 0x02FAF080, 0x05F5E100, 0x0D1CEF00, 0x13F7B1C0)], []),
        ("pmu_pack_pll_cfg", ROM_BASE + 0x000060EC,
         [((i,), {}) for i in range(4)], []),
        ("pmu_set_800_mode", ROM_BASE + 0x000061A4,
         [((m,), {0x90140800: struct.pack("<I", 0x0C)}) for m in range(10)], [(0x90140800, 4)]),
        ("pmu_clr_800_mode", ROM_BASE + 0x00006210,
         [((m,), {0x90140800: struct.pack("<I", 0x32)}) for m in range(10)], [(0x90140800, 4)]),
        ("pmu_set_830_834_field", ROM_BASE + 0x000062AC,
         [((0, s, BUF_BASE), {BUF_BASE: bytes([3, 0, 2, 0]),
                              0x90140830: struct.pack("<I", 0xFFFFFFFF),
                              0x90140834: struct.pack("<I", 0xFFFFFFFF)}) for s in (0, 1, 2, 16, 4)],
         [(0x90140830, 8)]),
        ("pmu_wakeup_source_name", ROM_BASE + 0x00006F48,
         [((i,), {}) for i in (0, 1, 8, 16, 17, 100)], []),
        # vic_fastboot.c
        ("fastboot_cache_get", ROM_BASE + 0x0000D2E0,
         [((), {0xA402CB08: struct.pack("<I", 0), 0x90030000: bytes(range(256))}),
          ((), {0xA402CB08: struct.pack("<I", 1), 0xA402CB0C: b"\x77" * 256})],
         [(0xA402CB08, 260)]),
        ("fastboot_cache_clear", ROM_BASE + 0x0000D32C,
         [((), {0xA402CC0C: struct.pack("<2I", 0x11, 0x22), 0x90030000: b"\xAA" * 256})],
         [(0x90030000, 256), (0xA402CC0C, 8)]),
        ("vic_save_state", ROM_BASE + 0x0001324C,
         [((), {0xDC000034: struct.pack("<I", 0x1234),
                0xDC000100: struct.pack("<16I", *range(100, 116)),
                0xDC000200: struct.pack("<16I", *range(200, 216))})],
         [(0xA402EC5C, 132)]),
        ("vic_restore_state", ROM_BASE + 0x000132A8,
         [((), {0xA402EC5C: struct.pack("<I", 0x5678),
                0xA402EC60: struct.pack("<16I", *range(300, 316)),
                0xA402ECA0: struct.pack("<16I", *range(400, 416))})],
         [(0xDC000034, 4), (0xDC000100, 64), (0xDC000200, 64)]),
        # hw_helpers.c
        ("sfc_set_xip", ROM_BASE + 0x00008B20,
         [((BUF_BASE, en), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
                            BUF_BASE + 0x18: struct.pack("<I", old),
                            BUF_BASE + 0x110: struct.pack("<I", 0x0)})
          for old, en in ((0, 0), (0, 1), (1, 0), (1, 1))],
         [(BUF_BASE + 0x18, 4), (BUF_BASE + 0x110, 4)]),
        ("sfc_read_info", ROM_BASE + 0x00008B98,
         [((BUF_BASE, BUF_BASE + 0x40),
           {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
            BUF_BASE + 0x150: struct.pack("<2I", 0xCAFEBABE, 0xF300ABCD)})],
         [(BUF_BASE + 0x40, 32)]),
        ("sdram_addr_pattern", ROM_BASE + 0x0000EC40,
         [((b, s), {}) for b in (0, 1, 5, 16, 23) for s in (0, 1)], []),
        ("drv_table_count", ROM_BASE + 0x00011550, [((), {})], []),
        # misc_leaf3.c
        ("sdram_bank_size_mb", ROM_BASE + 0x00003A40, [((i,), {}) for i in range(8)], []),
        ("pmu_calc_pll_freq", ROM_BASE + 0x00005E24,
         [((c,), {}) for c in (0, 0x02040000, 0x02040001, 0x10030001)], []),
        ("boot_fatal_error_hook", ROM_BASE + 0x0000D364, [((), {})], []),
        ("log_stub", ROM_BASE + 0x0000DED8, [((), {})], []),
        ("decomp_finish", ROM_BASE + 0x0000F120, [((), {})], []),
        ("decomp_init", ROM_BASE + 0x0000F124,
         [((BUF_BASE, 0x12345678), {BUF_BASE: b"\xFF" * 160})], [(BUF_BASE, 160)]),
        ("boot_before_jump_hook", ROM_BASE + 0x0000F854, [((), {})], []),
        ("div10_u8", ROM_BASE + 0x0000FAFC, [((x,), {}) for x in (0, 9, 10, 99, 255, 1234)], []),
        ("mod10_u8", ROM_BASE + 0x0000FB10, [((x,), {}) for x in (0, 9, 10, 99, 255, 1234)], []),
        ("boot_copyright_str", ROM_BASE + 0x0000FB5C, [((), {})], []),
        ("div_ceil_u32", ROM_BASE + 0x00010F58,
         [((n, d), {}) for n, d in ((0, 10), (1, 10), (10, 10), (11, 10), (4096, 4096), (4097, 4096))], []),
        ("div_ceil_64k", ROM_BASE + 0x00010F88,
         [((n,), {}) for n in (0, 1, 0xFFFF, 0x10000, 0x10001)], []),
        ("div_ceil_4k", ROM_BASE + 0x00010F90,
         [((n,), {}) for n in (0, 1, 0xFFF, 0x1000, 0x1001)], []),
        ("is_model_cx2", ROM_BASE + 0x00011708,
         [((), {0x900A0000: struct.pack("<I", m), 0xA402EC04: bytes(8)}) for m in (0x202, 0x101, 0x10)], []),
        ("is_model_101", ROM_BASE + 0x00011734,
         [((), {0x900A0000: struct.pack("<I", m), 0xA402EC04: bytes(8)}) for m in (0x202, 0x101, 0x10)], []),
        ("is_model_10", ROM_BASE + 0x00011760,
         [((), {0x900A0000: struct.pack("<I", m), 0xA402EC04: bytes(8)}) for m in (0x202, 0x101, 0x10)], []),
        ("sha256_clock_off", ROM_BASE + 0x00012E7C, [((), {})], []),
        ("BN_init", ROM_BASE + 0x0001A670,
         [((BUF_BASE,), {BUF_BASE: b"\xEE" * 24})], [(BUF_BASE, 24)]),
        ("BN_CTX_init", ROM_BASE + 0x0001C834,
         [((BUF_BASE,), {BUF_BASE: b"\xEE" * 708})], [(BUF_BASE, 708)]),
        ("copy_if_len_eq", ROM_BASE + 0x0001B774,
         [((BUF_BASE, 8, BUF_BASE + 0x20, 8), {BUF_BASE: bytes(8), BUF_BASE + 0x20: b"12345678"}),
          ((BUF_BASE, 8, BUF_BASE + 0x20, 4), {BUF_BASE: bytes(8), BUF_BASE + 0x20: b"12345678"})],
         [(BUF_BASE, 8)]),
        # nucleus_helpers.c
        ("nu_nop", ROM_BASE + 0x00009684, [((), {})], []),
        ("TCC_Current_HISR_Pointer", ROM_BASE + 0x0000A808,
         [((), {0xA402FB98: struct.pack("<I", 0)}),
          ((), {0xA402FB98: struct.pack("<I", BUF_BASE), BUF_BASE + 12: struct.pack("<I", 0x48495352)}),
          ((), {0xA402FB98: struct.pack("<I", BUF_BASE), BUF_BASE + 12: struct.pack("<I", 0x5441534B)})], []),
        ("SMC_Cleanup", ROM_BASE + 0x0000988C,
         [((BUF_BASE + 0x60,),
           {BUF_BASE + 0x20: struct.pack("<II", 1, BUF_BASE + 0x60),
            BUF_BASE + 0x60: struct.pack("<6I", BUF_BASE + 0x60, BUF_BASE + 0x60, 0, BUF_BASE, 0, 0)})],
         [(BUF_BASE + 0x20, 8), (BUF_BASE + 0x74, 4)]),
        ("DMC_Cleanup", ROM_BASE + 0x00009E18,
         [((BUF_BASE + 0x60,),
           {BUF_BASE + 0x3C: struct.pack("<II", 1, BUF_BASE + 0x60),
            BUF_BASE + 0x60: struct.pack("<8I", BUF_BASE + 0x60, BUF_BASE + 0x60, 0, BUF_BASE, 0, 0, 99, 0)})],
         [(BUF_BASE + 0x3C, 8), (BUF_BASE + 0x78, 8)]),
        ("PMC_Cleanup", ROM_BASE + 0x00016DB0,
         [((BUF_BASE + 0x60,),
           {BUF_BASE + 0x34: struct.pack("<II", 1, BUF_BASE + 0x60),
            BUF_BASE + 0x60: struct.pack("<8I", BUF_BASE + 0x60, BUF_BASE + 0x60, 0, BUF_BASE, 0, 99, 0, 0)})],
         [(BUF_BASE + 0x34, 8), (BUF_BASE + 0x74, 8)]),
    ]

    # Device manager (0x11578..0x11ACC), IOC_Delete_Driver (0x16BBC), and drv_clients.c wrappers.
    STUB_OPEN_OK = BUF_BASE + 0x8000
    STUB_OPEN_NO = BUF_BASE + 0x8008
    STUB_IOCTL = BUF_BASE + 0x8010
    LOG_BUF = BUF_BASE + 0x9000
    DRV_OBJ = BUF_BASE + 0xA000
    open_ok_code = struct.pack("<2I", 0xE3A00001, 0xE12FFF1E)
    open_no_code = struct.pack("<2I", 0xE3A00000, 0xE12FFF1E)
    ioctl_code = struct.pack(
        "<18I",
        0xE59FC03C,  # ldr r12, [pc, #0x3c] -> LOG_BUF
        0xE5912000,  # ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # str r2, [r12, #0]
        0xE5913004,  # ldr r3, [r1, #4] (flags)
        0xE58C3004,  # str r3, [r12, #4]
        0xE591300C,  # ldr r3, [r1, #12] (arg0)
        0xE58C3008,  # str r3, [r12, #8]
        0xE5913010,  # ldr r3, [r1, #16] (arg1)
        0xE58C300C,  # str r3, [r12, #12]
        0xE58C0010,  # str r0, [r12, #16] (nu_drv obj)
        0xE59C3014,  # ldr r3, [r12, #20] (cfg_status)
        0xE5813008,  # str r3, [r1, #8]
        0xE59C3018,  # ldr r3, [r12, #24] (cfg_arg0)
        0xE0233002,  # eor r3, r3, r2
        0xE581300C,  # str r3, [r1, #12]
        0xE3A00000,  # mov r0, #0
        0xE12FFF1E,  # bx lr
        LOG_BUF,
    )

    def make_drv_env(drv_id=15, sub_id=0, is_open=0, nu_drv=1, name_flag=0,
                     open_fn=STUB_OPEN_OK, status=0, arg0=0xA5B6C7D8,
                     handle_addr=None, drv_addr=DRV_OBJ, extra=None):
        mem = {
            STUB_OPEN_OK: open_ok_code,
            STUB_OPEN_NO: open_no_code,
            STUB_IOCTL: ioctl_code,
            LOG_BUF: struct.pack("<7I", 0, 0, 0, 0, 0, status & 0xFFFFFFFF, arg0 & 0xFFFFFFFF),
            0xA402F704: struct.pack("<I", 0),  # TCD_Current_Thread = NULL (check_stack no-op)
        }
        buf = bytearray(0x90)
        struct.pack_into("<III", buf, 0x08, open_fn, nu_drv, is_open)
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL)  # inline obj[9]
        struct.pack_into("<III", buf, 0x64, drv_id, sub_id, 0)
        struct.pack_into("<I", buf, 0x74, name_flag)
        if name_flag:
            ext = drv_addr + 0x100
            ext_buf = bytearray(0x30)
            struct.pack_into("<I", ext_buf, 0x24, STUB_IOCTL)
            mem[ext] = bytes(ext_buf)
            struct.pack_into("<I", buf, 0x80, ext)
        mem[drv_addr] = bytes(buf)
        if handle_addr is not None:
            mem[handle_addr] = struct.pack("<I", drv_addr)
        if extra:
            mem.update(extra)
        return mem

    def make_open_tbl(entries):
        # entries: list of (id, sub_id, is_open, open_fn)
        mem = {STUB_OPEN_OK: open_ok_code, STUB_OPEN_NO: open_no_code}
        ptrs = []
        for i, (did, sid, is_open, fn) in enumerate(entries):
            daddr = DRV_OBJ + i * 0x100
            buf = bytearray(0x90)
            struct.pack_into("<III", buf, 0x08, fn, 1, is_open)
            struct.pack_into("<II", buf, 0x64, did, sid)
            mem[daddr] = bytes(buf)
            ptrs.append(daddr)
        mem[0xA4028BA8] = struct.pack(f"<{len(ptrs)}I", *ptrs)
        return mem

    drv_tests = [
        ("drv_open", ROM_BASE + 0x00011578,
         [((14, 0xFFFFFFFF), make_open_tbl([(14, 0x80000001, 0, STUB_OPEN_OK)])),
          ((14, 1), make_open_tbl([(14, 0x80000001, 0, STUB_OPEN_OK)])),
          ((14, 2), make_open_tbl([(14, 0x80000001, 0, STUB_OPEN_OK)])),
          ((14, 0xFFFFFFFF), make_open_tbl([(14, 0, 1, STUB_OPEN_OK), (14, 0, 0, STUB_OPEN_NO), (14, 0, 0, STUB_OPEN_OK)])),
          ((99, 0xFFFFFFFF), make_open_tbl([(14, 0, 0, STUB_OPEN_OK)]))],
         []),
        ("drv_open_disabled", ROM_BASE + 0x00011604,
         [((14, 0), make_open_tbl([(14, 0, 1, STUB_OPEN_OK)])),
          ((14, 0), make_open_tbl([(14, 0, 0, STUB_OPEN_OK)])),
          ((14, 1), make_open_tbl([(14, 0x80000001, 1, STUB_OPEN_OK)])),
          ((14, 0x80000001), make_open_tbl([(14, 0x80000001, 1, STUB_OPEN_OK)])),
          ((14, 0), make_open_tbl([(14, 0, 1, STUB_OPEN_NO), (14, 0, 1, STUB_OPEN_OK)]))],
         []),
        ("drv_ioctl", ROM_BASE + 0x000119B4,
         [((0, BUF_BASE), make_drv_env()),
          ((DRV_OBJ, 0), make_drv_env()),
          ((DRV_OBJ, BUF_BASE), make_drv_env(nu_drv=0)),
          ((DRV_OBJ, BUF_BASE), make_drv_env(extra={BUF_BASE: struct.pack("<10I", 0x55, 1, 9, 0x11, 0x22, 0, 0, 0, 0, 0)})),
          ((DRV_OBJ, BUF_BASE), make_drv_env(name_flag=1, extra={BUF_BASE: struct.pack("<10I", 0x77, 2, 0, 0x33, 0x44, 0, 0, 0, 0, 0)}))],
         [(LOG_BUF, 20), (BUF_BASE, 16)]),
        ("drv_get_periph_id", ROM_BASE + 0x000119F4,
         [((DRV_OBJ, BUF_BASE), make_drv_env(arg0=0x12345678)),
          ((DRV_OBJ, 0), make_drv_env()),
          ((0, BUF_BASE), make_drv_env())],
         [(LOG_BUF, 4), (BUF_BASE, 4)]),
        ("drv_get_primecell_id", ROM_BASE + 0x00011A34,
         [((DRV_OBJ, BUF_BASE), make_drv_env(arg0=0x87654321)),
          ((DRV_OBJ, 0), make_drv_env()),
          ((0, BUF_BASE), make_drv_env())],
         [(LOG_BUF, 4), (BUF_BASE, 4)]),
        ("drv_set_verbose", ROM_BASE + 0x00011A74,
         [((DRV_OBJ, 0), make_drv_env()), ((DRV_OBJ, 1), make_drv_env()), ((0, 1), make_drv_env())],
         [(LOG_BUF, 4)]),
        ("drv_set_disabled", ROM_BASE + 0x00011AA0,
         [((DRV_OBJ, 0), make_drv_env()), ((DRV_OBJ, 1), make_drv_env()), ((0, 0), make_drv_env())],
         [(LOG_BUF, 4)]),
        ("IOC_Delete_Driver", ROM_BASE + 0x00016BBC,
         [((BUF_BASE + 0x100,),
           {0xA402F704: struct.pack("<I", 0),
            0xA402FCB8: struct.pack("<I", 0),
            0xA402FCC0: struct.pack("<I", 1),
            0xA402FCC4: struct.pack("<I", BUF_BASE + 0x100),
            BUF_BASE + 0x100: struct.pack("<10I", BUF_BASE + 0x100, BUF_BASE + 0x100, 0, 0, 0, 0, 0, 0, 0x44525652, 0)})],
         [(0xA402FCC0, 8), (BUF_BASE + 0x120, 4)]),
        ("drv_close", ROM_BASE + 0x00011ACC,
         [((0,), make_drv_env()),
          ((DRV_OBJ,), make_drv_env(nu_drv=0)),
          ((DRV_OBJ,),
           make_drv_env(extra={
               0xA402FCB8: struct.pack("<I", 0),
               0xA402FCC0: struct.pack("<I", 1),
               0xA402FCC4: struct.pack("<I", DRV_OBJ + 0x24),
               DRV_OBJ + 0x24: struct.pack("<10I", DRV_OBJ + 0x24, DRV_OBJ + 0x24, 0, 0, 0, 0, 0, 0, 0x44525652, STUB_IOCTL),
           }))],
         [(LOG_BUF, 4), (DRV_OBJ + 0x0C, 4), (0xA402FCC0, 8)]),
    ]

    # Add tests for drv_clients.c handle getters, ioctl dispatchers, and fixed-cmd wrappers.
    for h_name, h_rom, h_addr, h_id in [
        ("crypt_sha_get_handle", ROM_BASE + 0x0000131C, 0xA4029418, 14),
        ("efuse_get_handle", ROM_BASE + 0x00001638, 0xA402941C, 17),
        ("gpio_get_handle", ROM_BASE + 0x0000266C, 0xA4029434, 18),
        ("mf_get_handle", ROM_BASE + 0x00002E08, 0xA402A5C8, 23),
        ("sdram_get_handle", ROM_BASE + 0x00003CE8, 0xA402A620, 22),
        ("nand_part_get_handle", ROM_BASE + 0x00005C58, 0xA402A708, 24),
        ("pmu_get_handle", ROM_BASE + 0x00007030, 0xA402A710, 15),
        ("ptt_get_handle", ROM_BASE + 0x000077EC, 0xA402A714, 25),
        ("nand_get_handle",  ROM_BASE + 0x000120A0, 0xA402EC10, 8),
        ("sfc_get_handle", ROM_BASE + 0x00012BC4, 0xA402EC18, 16),
    ]:
        drv_tests.append((h_name, h_rom,
                          [((), {h_addr: struct.pack("<I", 0x50001234)}),
                           ((), make_open_tbl([(h_id, 0, 0, STUB_OPEN_OK)])),
                           ((), make_open_tbl([(99, 0, 0, STUB_OPEN_OK)]))],
                          [(h_addr, 4)]))

    for i_name, i_rom, h_addr in [
        ("gpio_ioctl", ROM_BASE + 0x000026A0, 0xA4029434),
        ("mf_ioctl", ROM_BASE + 0x00002E3C, 0xA402A5C8),
        ("sdram_ioctl", ROM_BASE + 0x00003D1C, 0xA402A620),
        ("ptt_ioctl", ROM_BASE + 0x00007820, 0xA402A714),
    ]:
        req_b = struct.pack("<10I", 0x3FC, 0, 99, 0x11, 0x22, 0, 0, 0, 0, 0)
        drv_tests.append((i_name, i_rom,
                          [((BUF_BASE,), make_drv_env(handle_addr=h_addr, status=-7, extra={BUF_BASE: req_b})),
                           ((BUF_BASE,), {h_addr: struct.pack("<I", 0), BUF_BASE: req_b})],
                          [(BUF_BASE, 16)]))

    for w_name, w_rom in [
        ("mf_cmd_get_code_size", ROM_BASE + 0x00002EA0), ("mf_cmd_get_nand_quad", ROM_BASE + 0x00002ED4),
        ("mf_cmd_get_state",  ROM_BASE + 0x00002F30), ("mf_cmd_1012", ROM_BASE + 0x00002F64),
        ("mf_cmd_get_dram_table_count", ROM_BASE + 0x00003048), ("mf_cmd_get_tag_5200", ROM_BASE + 0x00003078),
        ("mf_cmd_get_model_id", ROM_BASE + 0x000030AC),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(handle_addr=0xA402A5C8, status=0, arg0=0xDEADBEEF)),
                           ((), make_drv_env(handle_addr=0xA402A5C8, status=-1, arg0=0xDEADBEEF))],
                          [(LOG_BUF, 8)]))

    drv_tests.append(("sdram_cmd_init", ROM_BASE + 0x00003D88,
                      [((0xCAFEBABE,), make_drv_env(handle_addr=0xA402A620))],
                      [(LOG_BUF, 4), (LOG_BUF + 8, 4)]))

    for w_name, w_rom in [
        ("nand_part_cmd_restore_limit", ROM_BASE + 0x00005C8C), ("nand_part_cmd_limit_to_chip", ROM_BASE + 0x00005CC0), ("nand_part_cmd_locate_all", ROM_BASE + 0x00005D34),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(handle_addr=0xA402A708)),
                           ((), {0xA402A708: struct.pack("<I", 0), LOG_BUF: struct.pack("<I", 0x11111111)})],
                          [(LOG_BUF, 4)]))

    for w_name, w_rom in [
        ("pmu_cmd_prepare_sleep", ROM_BASE + 0x0000709C), ("pmu_cmd_clear_804_bit8", ROM_BASE + 0x000071B0), ("pmu_cmd_set_804_bit8", ROM_BASE + 0x000071DC),
        ("pmu_cmd_restore_clocks", ROM_BASE + 0x000072DC), ("pmu_cmd_wakeup_ack_all", ROM_BASE + 0x00007628), ("pmu_cmd_rails_off", ROM_BASE + 0x000076D4),
        ("pmu_cmd_1012", ROM_BASE + 0x0000772C), ("pmu_cmd_1011", ROM_BASE + 0x00007754),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(handle_addr=0xA402A710))],
                          [(LOG_BUF, 4)]))

    for w_name, w_rom in [
        ("pmu_cmd_1016", ROM_BASE + 0x000070C8), ("pmu_cmd_get_on_key_level", ROM_BASE + 0x00007180),
        ("pmu_cmd_get_810_bit4", ROM_BASE + 0x00007268), ("pmu_cmd_get_810_bit0", ROM_BASE + 0x00007298),
        ("pmu_cmd_810_bit0_is_clear", ROM_BASE + 0x000072C8), ("pmu_cmd_apply_pending_freq", ROM_BASE + 0x00007338),
        ("pmu_cmd_1030",  ROM_BASE + 0x00007368), ("pmu_cmd_1029", ROM_BASE + 0x00007398),
        ("pmu_cmd_get_freq_step",  ROM_BASE + 0x000073F4), ("pmu_cmd_get_clock_reg", ROM_BASE + 0x0000744C),
        ("pmu_cmd_get_pll_clock", ROM_BASE + 0x0000747C), ("pmu_cmd_get_apb_clock", ROM_BASE + 0x000074AC),
        ("pmu_cmd_get_ahb_clock", ROM_BASE + 0x000074F4), ("pmu_cmd_get_cpu_clock", ROM_BASE + 0x00007540),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(handle_addr=0xA402A710, arg0=0x13579BDF))],
                          [(LOG_BUF, 4)]))

    for w_name, w_rom in [
        ("clock_get_apb", ROM_BASE + 0x000074D8),
        ("clock_get_ahb", ROM_BASE + 0x00007524),
        ("clock_get_cpu", ROM_BASE + 0x00007570),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(handle_addr=0xA402A710, arg0=0x55AA33CC,
                                             extra={0xA402A70C: struct.pack("<I", 0)}))],
                          [(LOG_BUF, 4)]))

    drv_tests.append(("pmu_cmd_wakeup_ack", ROM_BASE + 0x00007654,
                      [((0x11223344,), make_drv_env(handle_addr=0xA402A710))],
                      [(LOG_BUF, 4), (LOG_BUF + 8, 4)]))
    drv_tests.append(("ptt_cmd_reload", ROM_BASE + 0x0000792C,
                      [((), make_drv_env(handle_addr=0xA402A714))],
                      [(LOG_BUF, 8)]))
    drv_tests.append(("nand_cmd_set_io_mode", ROM_BASE + 0x00012108,
                      [((0x77,), make_drv_env(handle_addr=0xA402EC10, status=-3))],
                      [(LOG_BUF, 4), (LOG_BUF + 8, 4)]))
    drv_tests.append(("nand_cmd_print_bad_blocks", ROM_BASE + 0x000124A0,
                      [((), make_drv_env(handle_addr=0xA402EC10, arg0=0xAABBCCDD))],
                      [(LOG_BUF, 4)]))

    info_init = {
        0xA402EC14: struct.pack("<I", 1),
        0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0x123456),
    }
    for w_name, w_rom, args in [
        ("nand_page_align_down", ROM_BASE + 0x00012540, (0x12345678,)),
        ("nand_block_align_down", ROM_BASE + 0x00012564, (0x12345678,)),
        ("nand_get_name",      ROM_BASE + 0x000125C0, ()),
        ("nand_get_block_count",      ROM_BASE + 0x000125D8, ()),
        ("nand_get_pages_per_block",      ROM_BASE + 0x000125F0, ()),
        ("nand_get_page_size",   ROM_BASE + 0x00012638, ()),
        ("nand_get_block_size",   ROM_BASE + 0x00012658, ()),
    ]:
        drv_tests.append((w_name, w_rom, [(args, info_init)], []))

    def make_nor_env(sub_id, status=0):
        mem = make_open_tbl([(20, sub_id, 0, STUB_OPEN_OK)])
        mem[STUB_IOCTL] = ioctl_code
        mem[LOG_BUF] = struct.pack("<7I", 0, 0, 0, 0, 0, status & 0xFFFFFFFF, 0)
        mem[0xA402F704] = struct.pack("<I", 0)
        buf = bytearray(mem[DRV_OBJ])
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL)
        mem[DRV_OBJ] = bytes(buf)
        return mem

    drv_tests.append(("nor_cmd_1040", ROM_BASE + 0x000129C0,
                      [((2, 0x55), make_nor_env(2, status=-4))], [(LOG_BUF, 4), (LOG_BUF + 8, 4)]))
    drv_tests.append(("nor_cmd_erase", ROM_BASE + 0x00012A30,
                      [((2,), make_nor_env(2, status=0))], [(LOG_BUF, 4)]))
    drv_tests.append(("nor_cmd_1020", ROM_BASE + 0x00012A94,
                      [((2, 0x99), make_nor_env(2, status=-2))], [(LOG_BUF, 4), (LOG_BUF + 8, 4)]))
    drv_tests.append(("sfc_cmd_xip_off", ROM_BASE + 0x00012BF8,
                      [((), make_drv_env(handle_addr=0xA402EC18, status=-5))], [(LOG_BUF, 4)]))
    drv_tests.append(("sfc_cmd_xip_on", ROM_BASE + 0x00012C28,
                      [((), make_drv_env(handle_addr=0xA402EC18, status=0))], [(LOG_BUF, 4)]))
    drv_tests.append(("sfc_cmd_read_info", ROM_BASE + 0x00012C58,
                      [((0x33445566,), make_drv_env(handle_addr=0xA402EC18, status=0))],
                      [(LOG_BUF, 4), (LOG_BUF + 12, 4)]))

    for w_name, w_rom in [
        ("drv_broadcast_cmd_102", ROM_BASE + 0x000130AC),
        ("drv_broadcast_resume", ROM_BASE + 0x000130DC),
        ("drv_broadcast_suspend", ROM_BASE + 0x00013108),
    ]:
        drv_tests.append((w_name, w_rom,
                          [((), make_drv_env(status=0, extra={
                              0xA402FCB8: struct.pack("<I", 0),
                              0xA402FCC0: struct.pack("<I", 1),
                              0xA402FCC4: struct.pack("<I", DRV_OBJ + 0x24),
                              DRV_OBJ + 0x24: struct.pack("<10I", DRV_OBJ + 0x24, DRV_OBJ + 0x24, 0, 0, 0, 0, 0, 0, 0x44525652, STUB_IOCTL),
                          }))],
                          [(LOG_BUF, 8)]))

    tests.extend(drv_tests)

    # --- Tests for all 35 drv_clients2.c wrappers, 41 misc_leaf4.c, and 19 misc_leaf5.c functions ---
    CALL_LOG = BUF_BASE + 0xB000
    STUB_RET0 = struct.pack("<2I", 0xE3A00000, 0xE12FFF1E)
    STUB_RET1 = struct.pack("<2I", 0xE3A00001, 0xE12FFF1E)
    STUB_RET2 = struct.pack("<2I", 0xE3A00002, 0xE12FFF1E)
    STUB_RET_M1 = struct.pack("<2I", 0xE3E00000, 0xE12FFF1E)
    STUB_RET_VAL = lambda v: struct.pack("<3I", 0xE59F0000, 0xE12FFF1E, v & 0xFFFFFFFF)
    STUB_BX_LR = struct.pack("<I", 0xE12FFF1E)

    # Log (r0, r1, r2, r3, ret_tag) at CALL_LOG and return ret_val.
    def stub_log(ret_val=0, tag=0x10):
        return struct.pack(
            "<10I",
            0xE59FC014,  # ldr r12, [pc, #0x14] -> CALL_LOG (pc=+8, word 7 = +0x1C)
            0xE88C000F,  # stmia r12, {r0, r1, r2, r3}
            0xE59F0010,  # ldr r0, [pc, #0x10] -> tag (pc=+0x10, word 8 = +0x20)
            0xE58C0010,  # str r0, [r12, #16]
            0xE59F000C,  # ldr r0, [pc, #0x0c] -> ret_val (pc=+0x18, word 9 = +0x24)
            0xE12FFF1E,  # bx lr
            0xE1A00000,  # nop
            CALL_LOG,
            tag & 0xFFFFFFFF,
            ret_val & 0xFFFFFFFF,
        )

    # Log (r0, r1, r2, r3) and accumulate tag += 1 into CALL_LOG+16 (safe for multi-call functions).
    def stub_log_add(ret_val=0, tag=1):
        return struct.pack(
            "<12I",
            0xE59FC01C,  # ldr r12, [pc, #0x1c] -> CALL_LOG (pc=+8, word 9 = +0x24)
            0xE88C000F,  # stmia r12, {r0, r1, r2, r3}
            0xE59C0010,  # ldr r0, [r12, #16]
            0xE59F1014,  # ldr r1, [pc, #0x14] -> tag (pc=+0x14, word 10 = +0x28)
            0xE0800001,  # add r0, r0, r1
            0xE58C0010,  # str r0, [r12, #16]
            0xE59F000C,  # ldr r0, [pc, #0x0c] -> ret_val (pc=+0x1c, word 11 = +0x2c)
            0xE12FFF1E,  # bx lr
            0xE1A00000,  # nop
            CALL_LOG,
            tag & 0xFFFFFFFF,
            ret_val & 0xFFFFFFFF,
        )

    for _i, (_wn, _wr, _wc, _wcm) in enumerate(tests):
        if _wn in ("nand_get_name", "nand_get_block_count", "nand_get_pages_per_block"):
            _a, _m = _wc[0]
            tests[_i] = (_wn, _wr, [(_a, {**_m, 0x000124D0: stub_log(0, 77), syms["nand_load_info"]: stub_log(0, 77)})], [(CALL_LOG + 16, 4)])

    # Extended ioctl stub: logs cmd, flags, arg0, arg1, arg2, arg3, and if arg1 points into BUF_BASE,
    # also logs up to 3 words dereferenced from arg1 at LOG_BUF2+24..32.
    STUB_IOCTL2 = BUF_BASE + 0x8100
    LOG_BUF2 = BUF_BASE + 0x9100
    ioctl2_code = struct.pack(
        "<27I",
        0xE59FC05C,  # 00: ldr r12, [pc, #0x5c] -> LOG_BUF2 (0x64)
        0xE5912000,  # 04: ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # 08: str r2, [r12, #0]
        0xE5913004,  # 0c: ldr r3, [r1, #4] (flags)
        0xE58C3004,  # 10: str r3, [r12, #4]
        0xE591300C,  # 14: ldr r3, [r1, #12] (arg0)
        0xE58C3008,  # 18: str r3, [r12, #8]
        0xE5913010,  # 1c: ldr r3, [r1, #16] (arg1)
        0xE58C300C,  # 20: str r3, [r12, #12]
        0xE5913018,  # 24: ldr r3, [r1, #24] (arg2)
        0xE58C3010,  # 28: str r3, [r12, #16]
        0xE591301C,  # 2c: ldr r3, [r1, #28] (arg3)
        0xE58C3014,  # 30: str r3, [r12, #20]
        0xE59C3028,  # 34: ldr r3, [r12, #40] (cfg_status)
        0xE5813008,  # 38: str r3, [r1, #8]
        0xE59C302C,  # 3c: ldr r3, [r12, #44] (cfg_arg0)
        0xE0233002,  # 40: eor r3, r3, r2
        0xE581300C,  # 44: str r3, [r1, #12]
        0xE59C3030,  # 48: ldr r3, [r12, #48] (cfg_deref_nwords)
        0xE3530000,  # 4c: cmp r3, #0
        0x03A00000,  # 50: moveq r0, #0
        0x012FFF1E,  # 54: bxeq lr
        0xE5912010,  # 58: ldr r2, [r1, #16] (arg1 ptr)
        0xE5920000,  # 5c: ldr r0, [r2, #0]
        0xE58C0018,  # 60: str r0, [r12, #24]
        0xE3A00000,  # 64: mov r0, #0
        0xE12FFF1E,  # 68: bx lr
        # wait: fix pc-relative above: word 27 is at offset 0x6c
    )
    ioctl2_code = struct.pack(
        "<28I",
        0xE59FC064,  # 00: ldr r12, [pc, #0x64] -> LOG_BUF2 (0x6c)
        0xE5912000,  # 04: ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # 08: str r2, [r12, #0]
        0xE5913004,  # 0c: ldr r3, [r1, #4] (flags)
        0xE58C3004,  # 10: str r3, [r12, #4]
        0xE591300C,  # 14: ldr r3, [r1, #12] (arg0)
        0xE58C3008,  # 18: str r3, [r12, #8]
        0xE5913010,  # 1c: ldr r3, [r1, #16] (arg1)
        0xE58C300C,  # 20: str r3, [r12, #12]
        0xE5913018,  # 24: ldr r3, [r1, #24] (arg2)
        0xE58C3010,  # 28: str r3, [r12, #16]
        0xE591301C,  # 2c: ldr r3, [r1, #28] (arg3)
        0xE58C3014,  # 30: str r3, [r12, #20]
        0xE59C3028,  # 34: ldr r3, [r12, #40] (cfg_status)
        0xE5813008,  # 38: str r3, [r1, #8]
        0xE59C302C,  # 3c: ldr r3, [r12, #44] (cfg_arg0)
        0xE0233002,  # 40: eor r3, r3, r2
        0xE581300C,  # 44: str r3, [r1, #12]
        0xE59C3030,  # 48: ldr r3, [r12, #48] (cfg_deref_nwords)
        0xE3530000,  # 4c: cmp r3, #0
        0x03A00000,  # 50: moveq r0, #0
        0x012FFF1E,  # 54: bxeq lr
        0xE5912010,  # 58: ldr r2, [r1, #16] (arg1 ptr)
        0xE5920000,  # 5c: ldr r0, [r2, #0]
        0xE58C0018,  # 60: str r0, [r12, #24]
        0xE3A00000,  # 64: mov r0, #0
        0xE12FFF1E,  # 68: bx lr
        LOG_BUF2,    # 6c: LOG_BUF2
    )

    def make_drv2_env(handle_addr=None, status=0, arg0=0x5A6B7C8D, deref=0, extra=None):
        mem = {
            STUB_IOCTL2: ioctl2_code,
            LOG_BUF2: struct.pack("<13I", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, status & 0xFFFFFFFF, arg0 & 0xFFFFFFFF, deref),
            0xA402F704: struct.pack("<I", 0),
        }
        buf = bytearray(0x90)
        struct.pack_into("<III", buf, 0x08, STUB_OPEN_OK, 1, 0)
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL2)
        struct.pack_into("<III", buf, 0x64, 20, 2, 0)
        mem[DRV_OBJ] = bytes(buf)
        if handle_addr is not None:
            mem[handle_addr] = struct.pack("<I", DRV_OBJ)
        if extra:
            mem.update(extra)
        return mem

    def make_nor_env2(sub_id, status=0):
        mem = make_open_tbl([(20, sub_id, 0, STUB_OPEN_OK)])
        mem[STUB_IOCTL2] = ioctl2_code
        mem[LOG_BUF2] = struct.pack("<13I", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, status & 0xFFFFFFFF, 0, 0)
        mem[0xA402F704] = struct.pack("<I", 0)
        buf = bytearray(mem[DRV_OBJ])
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL2)
        mem[DRV_OBJ] = bytes(buf)
        return mem

    def make_11cb0_env2(status=0):
        return make_drv2_env(status=status, extra={
            0xA402FCB8: struct.pack("<I", 0),
            0xA402FCC0: struct.pack("<I", 1),
            0xA402FCC4: struct.pack("<I", DRV_OBJ + 0x24),
            DRV_OBJ + 0x24: struct.pack("<10I", DRV_OBJ + 0x24, DRV_OBJ + 0x24, 0, 0, 0, 0, 0, 0, 0x44525652, STUB_IOCTL2),
        })

    new_tests = [
        # --- drv_clients2.c (35 functions) ---
        ("crypt_sha_cmd_process_block", ROM_BASE + 0x00001350,
         [((0x1122,), make_drv2_env(0xA4029418)), ((0x1122,), {0xA4029418: struct.pack("<I", 0), LOG_BUF2: bytes(52)})],
         [(LOG_BUF2, 4), (LOG_BUF2 + 12, 4)]),
        ("crypt_sha_cmd_read_digest", ROM_BASE + 0x000013E8,
         [((0x3344,), make_drv2_env(0xA4029418)), ((0x3344,), {0xA4029418: struct.pack("<I", 0), LOG_BUF2: bytes(52)})],
         [(LOG_BUF2, 4), (LOG_BUF2 + 12, 4)]),
        ("gpio_get_snapshot", ROM_BASE + 0x000026C8,
         [((0,), make_drv2_env(0xA4029434)), ((BUF_BASE,), make_drv2_env(0xA4029434, status=-3))],
         [(LOG_BUF2, 16)]),
        ("mf_cmd_read_code", ROM_BASE + 0x00002E64,
         [((0,), make_drv2_env(0xA402A5C8)), ((BUF_BASE,), make_drv2_env(0xA402A5C8, status=-2))],
         [(LOG_BUF2, 8), (LOG_BUF2 + 12, 4)]),
        ("mf_cmd_1019", ROM_BASE + 0x00002F04,
         [((), make_drv2_env(0xA402A5C8, status=-5))], [(LOG_BUF2, 8)]),
        ("mf_cmd_get_tags_57xx", ROM_BASE + 0x00002F94,
         [((0,), make_drv2_env(0xA402A5C8)), ((BUF_BASE,), make_drv2_env(0xA402A5C8, status=0))],
         [(LOG_BUF2, 8), (LOG_BUF2 + 12, 4)]),
        ("mf_cmd_get_str_5300", ROM_BASE + 0x00002FD0,
         [((0,), make_drv2_env(0xA402A5C8)), ((BUF_BASE,), make_drv2_env(0xA402A5C8, status=-1))],
         [(LOG_BUF2, 8), (LOG_BUF2 + 12, 4)]),
        ("mf_cmd_read_dram_table", ROM_BASE + 0x0000300C,
         [((0,), make_drv2_env(0xA402A5C8)), ((BUF_BASE,), make_drv2_env(0xA402A5C8, status=0))],
         [(LOG_BUF2, 8), (LOG_BUF2 + 12, 4)]),
        ("sdram_cmd_get_size_mb", ROM_BASE + 0x00003D44,
         [((), make_drv2_env(0xA402A620, status=0, arg0=0x123)), ((), make_drv2_env(0xA402A620, status=-1, arg0=0x123))],
         [(LOG_BUF2, 4)]),
        ("sdram_cmd_get_size_bytes", ROM_BASE + 0x00003D78,
         [((), make_drv2_env(0xA402A620, status=0, arg0=0x305)), ((), make_drv2_env(0xA402A620, status=-1, arg0=0x305))],
         [(LOG_BUF2, 4)]),
        ("sdram_cmd_get_init_table", ROM_BASE + 0x00003DAC,
         [((0xABCD,), make_drv2_env(0xA402A620))], [(LOG_BUF2, 4), (LOG_BUF2 + 12, 4)]),
        ("sdram_cmd_get_init_count", ROM_BASE + 0x00003DD4,
         [((), make_drv2_env(0xA402A620, status=0, arg0=0x456)), ((), make_drv2_env(0xA402A620, status=-1, arg0=0x456))],
         [(LOG_BUF2, 4)]),
        ("sdram_cmd_set_init_table", ROM_BASE + 0x00003E08,
         [((0x11, 0x22), make_drv2_env(0xA402A620))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 8)]),
        ("pmu_cmd_set_830_834_field", ROM_BASE + 0x00007064,
         [((0xAA, 0xBB), make_drv2_env(0xA402A710, deref=1))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4), (LOG_BUF2 + 24, 4)]),
        ("pmu_cmd_1015", ROM_BASE + 0x000070F4,
         [((0x77,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_get_rail", ROM_BASE + 0x00007120,
         [((0x55,), make_drv2_env(0xA402A710, arg0=0x1234))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_set_rail", ROM_BASE + 0x00007150,
         [((0x12, 0x34), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 8)]),
        ("pmu_cmd_set_800_mode", ROM_BASE + 0x00007208,
         [((0x13, 0x24), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4), (LOG_BUF2 + 16, 4)]),
        ("pmu_cmd_reset", ROM_BASE + 0x00007238,
         [((), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4)]),
        ("pmu_cmd_enter_sleep", ROM_BASE + 0x00007308,
         [((0x99,), make_drv2_env(0xA402A710, arg0=0x5678))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_set_mode", ROM_BASE + 0x000073C8,
         [((0x31,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_set_818_bit4", ROM_BASE + 0x00007420,
         [((0x32,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_1009", ROM_BASE + 0x0000758C,
         [((0x33,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_wakeup_disable", ROM_BASE + 0x0000767C,
         [((0x34,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_wakeup_enable", ROM_BASE + 0x000076A8,
         [((0x35,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_periph_is_off", ROM_BASE + 0x000076FC,
         [((0x36,), make_drv2_env(0xA402A710, arg0=0xCAFE0000))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_periph_on", ROM_BASE + 0x00007780,
         [((0x37,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("pmu_cmd_periph_off", ROM_BASE + 0x000077AC,
         [((0x38,), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("drv_broadcast_ready", ROM_BASE + 0x00011D38,
         [((0x42,), make_11cb0_env2())], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("drv_broadcast_verbose", ROM_BASE + 0x00011D60,
         [((0,), make_11cb0_env2()), ((1,), make_11cb0_env2())], [(LOG_BUF2, 4)]),
        ("nand_cmd_get_io_mode", ROM_BASE + 0x000120D4,
         [((), make_drv2_env(0xA402EC10, arg0=0x9ABC))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("nand_cmd_is_bad_block", ROM_BASE + 0x000121CC,
         [((0x111, 0x222), make_drv2_env(0xA402EC10, arg0=0x7777, deref=1))],
         [(LOG_BUF2, 4), (LOG_BUF2 + 24, 4)]),
        ("nand_cmd_erase_block", ROM_BASE + 0x00012248,
         [((0x333, 0x444), make_drv2_env(0xA402EC10, status=-9, deref=1))],
         [(LOG_BUF2, 4), (LOG_BUF2 + 24, 4)]),
        ("nor_cmd_1021", ROM_BASE + 0x00012A60,
         [((2, 0x55, 0x66), make_nor_env2(2, status=-4))],
         [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4), (LOG_BUF2 + 20, 4)]),
        ("nor_cmd_1031", ROM_BASE + 0x00012B94,
         [((2, 0x77), make_nor_env2(2, status=-2))],
         [(LOG_BUF2, 4), (LOG_BUF2 + 12, 4)]),

        # --- misc_leaf4.c (41 functions) ---
        ("sha256_reset", ROM_BASE + 0x0000153C,
         [((BUF_BASE,), make_drv2_env(0xA402EC18))],
         [(BUF_BASE + 0x40, 8), (0xCC000000, 4)]),
        ("isrmgr_hisr_trigger", ROM_BASE + 0x00002D7C,
         [((), {0xA4028394: struct.pack("<I", BUF_BASE + 0x200), BUF_BASE + 0x200 + 8 * 4: struct.pack("<I", 7), 0x0000CE90: stub_log(0, 0x2D)})],
         [(0xDC000014, 4), (CALL_LOG, 20)]),
        ("mf_set_defaults", ROM_BASE + 0x00003100,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<II", BUF_BASE + 0x100, BUF_BASE + 0x200), BUF_BASE + 0x200: bytes(range(52))})],
         [(BUF_BASE + 8, 1), (BUF_BASE + 0x100, 52)]),
        ("sdram_total_size", ROM_BASE + 0x00003A58,
         [((), {0x90120010: struct.pack("<I", 0x00000001)}),
          ((), {0x90120010: struct.pack("<I", 0x00010201)})],
         []),
        ("nand_geom_block_size", ROM_BASE + 0x00003EB8,
         [((), rand_geom())], []),
        ("nand_ctx_init", ROM_BASE + 0x0000402C,
         [((BUF_BASE,), {
             **make_drv_env(drv_id=16, status=0),
             BUF_BASE + 0x38: struct.pack("<I", 99),
             0xA402F710: struct.pack("<I", 0),
             0xA402F71C: struct.pack("<I", 0),
          })],
         [(BUF_BASE + 0x38, 4), (0xA402F71C, 4)]),
        ("nand_part_skip_bad_start", ROM_BASE + 0x000059F4,
         [((2,), {0xA402A6CC: struct.pack("<4I", 0, 0, 0x100, 0),
                  0xA402EC14: struct.pack("<I", 1),
                  0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0),
                  0x000126D0: STUB_RET0})],
         [(0xA402A6CC + 8, 4)]),
        ("pmu_get_busy_level", ROM_BASE + 0x00006358,
         [((BUF_BASE,), {BUF_BASE + 0x56: bytes([1, 1])}),
          ((BUF_BASE,), {BUF_BASE + 0x56: bytes([1, 0])}),
          ((BUF_BASE,), {BUF_BASE + 0x56: bytes([0, 1])})],
         []),
        ("pmu_restore_clocks", ROM_BASE + 0x0000685C,
         [((BUF_BASE,), {0x90140030: struct.pack("<I", 0x04030003), BUF_BASE + 80: struct.pack("<I", 0x0D020203), 0x0001FC48: stub_log_add(0, 1)}),
          ((BUF_BASE,), {0x90140030: struct.pack("<I", 0x12345678), 0x0001FC48: stub_log_add(0, 1)})],
         [(CALL_LOG, 20)]),
        ("pmu_rail0_on", ROM_BASE + 0x000068F4,
         [((), {0x90140008: struct.pack("<I", 0x10), 0x90140858: struct.pack("<I", 0x0C)})],
         [(0x90140008, 4)]),
        ("pmu_rail1_on", ROM_BASE + 0x00006924,
         [((), {0x90140008: struct.pack("<I", 0x20), 0x90140858: struct.pack("<I", 0x30)})],
         [(0x90140008, 4)]),
        ("pmu_rails_off", ROM_BASE + 0x00006994,
         [((0x55,), {0x90140030: struct.pack("<I", 0), 0x90140810: struct.pack("<I", 0), 0x90140800: struct.pack("<I", 0)})],
         [(0x90140030, 4)]),
        ("clock_read_apb", ROM_BASE + 0x00007018,
         [((), {0x90140020: struct.pack("<I", 0x00200000), 0x90140030: struct.pack("<I", 0x08030001), 0x90140810: struct.pack("<I", 0x10)})], []),
        ("clock_read_ahb", ROM_BASE + 0x00007020,
         [((), {0x90140020: struct.pack("<I", 0x00200000), 0x90140030: struct.pack("<I", 0x08030001), 0x90140810: struct.pack("<I", 0x10)})], []),
        ("clock_read_cpu", ROM_BASE + 0x00007028,
         [((), {0x90140020: struct.pack("<I", 0x00200000), 0x90140030: struct.pack("<I", 0x08030001), 0x90140810: struct.pack("<I", 0x10)})], []),
        ("RingBuf_Status", ROM_BASE + 0x00007F3C,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<7I", 0, 0, 0, 5, 0, 0, 5), 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<7I", 0, 0, 0, 5, 0, 0, 3), 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<7I", 0, 0, 0, 5, 0, 0, 0), 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR})],
         []),
        ("console_set_port", ROM_BASE + 0x00008360,
         [((0,), {0x900A0000: struct.pack("<I", 0x00000101), 0xA402EC04: struct.pack("<I", 0)}),
          ((1,), {0x900A0000: struct.pack("<I", 0x00000202), 0xA402EC04: struct.pack("<I", 0)}),
          ((2,), {0xA402A72C: struct.pack("<I", 0x55)})],
         [(0xA402A72C, 1), (0xA4012EB0 + 0x68, 4), (0xA403F600 + 0x68, 4)]),
        ("boot_read_bootdata", ROM_BASE + 0x0000D958,
         [((), {**make_drv2_env(0xA402A710, status=0), 0x00008644: stub_log(0, 9)}),
          ((), {**make_drv2_env(0xA402A710, status=-1), 0x00008644: stub_log(0, 9)})],
         [(CALL_LOG, 12), (CALL_LOG + 16, 4)]),
        ("keypad_total_pressed", ROM_BASE + 0x0000E274,
         [((), {0xA402CC60: struct.pack("<9H", 0x0001, 0x0003, 0x0007, 0x000F, 0x0101, 0x0000, 0xFFFF, 0x8000, 0x0010)})],
         []),
        ("nand_part_load_image", ROM_BASE + 0x0000EB3C,
         [((1, 2, 3), {**make_drv2_env(0xA402A708, status=0, arg0=0x44), 0x0000E8BC: stub_log(0, 1)})],
         [(CALL_LOG, 20)]),
        ("nand_part_write", ROM_BASE + 0x0000EB5C,
         [((1, 2, 3), {**make_drv2_env(0xA402A708, status=0, arg0=0x44), 0x00012004: stub_log(0, 2), syms["nand_write_skip_bad"]: stub_log(0, 2)})],
         [(CALL_LOG, 20)]),
        ("nand_part_erase", ROM_BASE + 0x0000EB84,
         [((1,), {**make_drv2_env(0xA402A708, status=0, arg0=2),
                  0x00012564: struct.pack("<I", 0xE12FFF1E), 0x000126D0: STUB_RET0,
                  0x000126F4: STUB_RET0, 0x00012658: struct.pack("<2I", 0xE3A00010, 0xE12FFF1E)})],
         []),
        ("nand_print_info", ROM_BASE + 0x0000EBA8,
         [((), {0xA402EC14: struct.pack("<I", 1),
                0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0x77),
                0x00008644: stub_log(0, 4),
                0x000124D0: STUB_BX_LR, syms["nand_load_info"]: STUB_BX_LR})],
         [(CALL_LOG, 20)]),
        ("decomp_feed_data", ROM_BASE + 0x0000F0F0,
         [((BUF_BASE, 0xAB), {BUF_BASE + 4: struct.pack("<I", 3), BUF_BASE + 0x88: struct.pack("<I", BUF_BASE + 0x200),
                              BUF_BASE + 0x9A: struct.pack("<H", 16), BUF_BASE + 0x9C: struct.pack("<I", 0x1234)})],
         [(BUF_BASE + 4, 4), (BUF_BASE + 0x88, 4), (BUF_BASE + 0x9A, 6), (BUF_BASE + 0x200, 8)]),
        ("device_get_id_prefix", ROM_BASE + 0x0000FAD8,
         [((), {0x000030AC: STUB_RET_VAL(0x12), 0x00003078: STUB_RET_VAL(0x3F),
                syms["mf_cmd_get_model_id"]: STUB_RET_VAL(0x12), syms["mf_cmd_get_tag_5200"]: STUB_RET_VAL(0x3F)})],
         []),
        ("crypto_init", ROM_BASE + 0x0000FF2C,
         [((), {0xA402ECE0 + 8 + 16: struct.pack("<I", BUF_BASE + 0x500),
                BUF_BASE + 0x500: stub_log(0x42, 7),
                0xA402F6E0: bytes([1])})],
         [(0xA402F6E0, 1), (CALL_LOG, 20)]),
        ("asn1_skip_hdr", ROM_BASE + 0x000100C0,
         [((BUF_BASE,), {BUF_BASE: bytes([0x80, 0x01, 0x05, 0xAA])})], []),
        ("read_be16_mask", ROM_BASE + 0x000100D8,
         [((BUF_BASE,), {BUF_BASE: bytes([0xAB, 0xCD])}), ((BUF_BASE,), {BUF_BASE: bytes([0x12, 0x34])})],
         []),
        ("sdram_size_mb_clamped", ROM_BASE + 0x00010FD4,
         [((), {0xA402DC00: struct.pack("<I", 42)}),
          ((), {0xA402DC00: struct.pack("<I", 0), 0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202), 0x90120010: struct.pack("<I", 0x00000001)})],
         [(0xA402DC00, 4)]),
        ("vic_choose_irq_map", ROM_BASE + 0x00013480,
         [((), {0xA402EC58: struct.pack("<I", 1), 0xA4028394: struct.pack("<I", 0)}),
          ((), {0xA402EC58: struct.pack("<I", 0), 0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202)})],
         [(0xA402EC58, 4), (0xA4028394, 4)]),
        ("dmc_free_if_in_pool", ROM_BASE + 0x00013764,
         [((0,), {0x00013A30: STUB_RET1, syms["pool_free_by_range"]: STUB_RET1, 0x00009E48: stub_log(0, 7)}),
          ((BUF_BASE,), {0x00013A30: STUB_RET0, syms["pool_free_by_range"]: STUB_RET0, 0x00009E48: stub_log(0, 7)}),
          ((BUF_BASE,), {0x00013A30: STUB_RET1, syms["pool_free_by_range"]: STUB_RET1, 0x00009E48: stub_log(0, 7)})],
         [(CALL_LOG, 20)]),
        ("X509_SIG_free", ROM_BASE + 0x000183C8, [((), {})], []),
        ("BN_RECP_CTX_init", ROM_BASE + 0x000183E4, [((), {})], []),
        ("BN_RECP_CTX_free", ROM_BASE + 0x000183E8, [((), {})], []),
        ("RSA_size", ROM_BASE + 0x00018E50,
         [((BUF_BASE,), {BUF_BASE + 12: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x200, 1), BUF_BASE + 0x200: struct.pack("<I", 0x100)})],
         []),
        ("ASN1_STRING_free", ROM_BASE + 0x000192D4,
         [((0,), {0x00009E48: stub_log_add(0, 1)}),
          ((BUF_BASE,), {BUF_BASE + 8: struct.pack("<I", BUF_BASE + 0x100), 0x00009E48: stub_log_add(0, 1)})],
         [(BUF_BASE + 8, 4), (CALL_LOG, 20)]),
        ("BN_value_one", ROM_BASE + 0x00019EB4, [((), {})], []),
        ("highest_bit_u8", ROM_BASE + 0x00019EC0,
         [((x,), {}) for x in (0, 1, 2, 0x10, 0x7F, 0x80, 0xFF)], []),
        ("BN_num_bits", ROM_BASE + 0x00019F3C,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x100, 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x100, 2), BUF_BASE + 0x100: struct.pack("<2I", 0, 0x55)})],
         []),
        ("BN_MONT_CTX_init", ROM_BASE + 0x0001D700,
         [((BUF_BASE,), {BUF_BASE: bytes([0xAA] * 0x48)})],
         [(BUF_BASE, 0x48)]),

        # --- misc_leaf5.c (19 functions) ---
        ("gpio_configure", ROM_BASE + 0x00002A94,
         [((0x11, 0), make_drv2_env(0xA4029434)), ((0x22, BUF_BASE), make_drv2_env(0xA4029434, status=-4))],
         [(LOG_BUF2, 16)]),
        ("spi_nand_read_spare_bytes", ROM_BASE + 0x00004B3C,
         [((1, 2, 3, 4, 5), {**rand_geom(), 0x00004A6C: stub_log(0, 9), syms["spi_nand_read_page_bytes"]: stub_log(0, 9)})],
         [(CALL_LOG, 20)]),
        ("nand_part_cmd_set_blocks", ROM_BASE + 0x00005CF4,
         [((0xAA, 0xBB), make_drv2_env(0xA402A708)), ((0xAA, 0xBB), {0xA402A708: struct.pack("<I", 0), LOG_BUF2: bytes(52)})],
         [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4), (LOG_BUF2 + 20, 4)]),
        ("pmu_set_mode", ROM_BASE + 0x0000654C,
         [((BUF_BASE, 5), {0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0, 0x0000AC8C: stub_log(0, 10), syms["TCC_Suspend_Task"]: stub_log(0, 10)}),
          ((BUF_BASE, 10), {0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0, 0x0000AC8C: stub_log(0, 10), syms["TCC_Suspend_Task"]: stub_log(0, 10)}),
          ((BUF_BASE, 12), {0x0001FC40: stub_log(0, 12)}),
          ((BUF_BASE, 13), {0x0001FC68: stub_log(0, 13)})],
         [(BUF_BASE + 0x55, 1), (CALL_LOG, 20)]),
        ("keypad_wait_release", ROM_BASE + 0x0000D518,
         [((), {0xA402CCD8: struct.pack("<I", 1), 0xA402CC60: struct.pack("<9H", 1, 0, 0, 0, 0, 0, 0, 0, 0), 0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0, 0x0000AC8C: stub_log_add(0, 1), syms["TCC_Suspend_Task"]: stub_log_add(0, 1)}),
          ((), {0xA402CCD8: struct.pack("<I", 1), 0xA402CC60: struct.pack("<9H", 0xFF, 0, 0, 0, 0, 0, 0, 0, 0), 0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0, 0x0000AC8C: stub_log_add(0, 1), syms["TCC_Suspend_Task"]: stub_log_add(0, 1)})],
         [(CALL_LOG, 20)]),
        ("console_drain_input", ROM_BASE + 0x0000F510,
         [((), {0xA402D4E4: struct.pack("<HHB", 0, 1, 0x55)})], [(0xA402D4E4, 4)]),
        ("asn1_decode_80a0", ROM_BASE + 0x00010300,
         [((BUF_BASE + 0x100, 16, BUF_BASE), {BUF_BASE + 0x100: bytes([0xFF, 0xF0, 0, 0])}),
          ((BUF_BASE + 0x100, 16, BUF_BASE), {BUF_BASE + 0x100: bytes([0x80, 0xA0, 3, 1, 2, 3, 0xFF, 0xF0])}),
          ((BUF_BASE + 0x100, 16, BUF_BASE), {BUF_BASE + 0x100: bytes([0x80, 0xA0, 4, 1, 2, 3, 4, 0xFF, 0xF0])})],
         [(BUF_BASE + 0x44, 4)]),
        ("hex_char_to_nibble", ROM_BASE + 0x00010F1C,
         [((ord(c),) , {}) for c in "09afAFgZ!"], []),
        ("fill_64k_pages", ROM_BASE + 0x00010F98,
         [((BUF_BASE, 1, 0x12345678), {})],
         [(BUF_BASE, 0x80)]),
        ("nand_cmd_erase_blocks", ROM_BASE + 0x00012208,
         [((0x11, 0x22, 0x33), make_drv2_env(0xA402EC10, status=-6, deref=1))],
         [(LOG_BUF2, 4), (LOG_BUF2 + 24, 4)]),
        ("nand_pages_to_block_end", ROM_BASE + 0x00012670,
         [((0x1000,), {0xA402EC14: struct.pack("<I", 1), 0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0)})],
         []),
        ("nand_find_last_written_page", ROM_BASE + 0x00013540,
         [((0x5000,), {0xA402EC14: struct.pack("<I", 1), 0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0), 0x000134BC: STUB_RET_M1, syms["nand_find_erased_page"]: STUB_RET_M1}),
          ((0x5000,), {0xA402EC14: struct.pack("<I", 1), 0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0), 0x000134BC: STUB_RET_VAL(0x8000), syms["nand_find_erased_page"]: STUB_RET_VAL(0x8000)})],
         []),
        ("dma_hisr_delete", ROM_BASE + 0x00016924,
         [((), {0xBC000024: struct.pack("<I", 0xFF), 0xA4028394: struct.pack("<I", BUF_BASE + 0x200),
                BUF_BASE + 0x200 + 12: struct.pack("<I", 11), 0x0000B478: STUB_BX_LR,
                0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
                0x0000B8D4: STUB_RET1})],
         [(0xBC000024, 4), (0xA402FC20, 33), (0xA402FB9C, 16)]),
        ("dma_irq_dispatch", ROM_BASE + 0x000169E4,
         [((), {0xBC000000: struct.pack("<I", 0x25), 0xA4028394: struct.pack("<I", BUF_BASE + 0x200), BUF_BASE + 0x200 + 12: struct.pack("<I", 3), 0x00016864: stub_log_add(0, 1)})],
         [(0xDC000010, 4), (CALL_LOG, 4), (CALL_LOG + 16, 4)]),
        ("ncs_crypto_malloc", ROM_BASE + 0x00017AF0,
         [((0x40,), {0xA402FE40: struct.pack("<I", 0x1111), 0xA402FE44: struct.pack("<I", 0), 0x0000A360: STUB_RET0}),
          ((0x40,), {0xA402FE40: struct.pack("<I", 0x1111), 0xA402FE44: struct.pack("<I", 0), 0x0000A360: STUB_RET1})],
         [(0xA402FE44, 4)]),
        ("BN_is_bit_set", ROM_BASE + 0x0001A128,
         [((BUF_BASE, b), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x100, 2), BUF_BASE + 0x100: struct.pack("<2I", 0xA5A5A5A5, 0x12345678)}) for b in (-1, 0, 1, 5, 31, 32, 63, 64)],
         []),
        ("ncs_init_locks", ROM_BASE + 0x0001A740,
         [((), {0xA402F6E4: struct.pack("<10I", 1, 0, 2, 0, 0, 0, 0, 0, 0, 9),
                0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET1})],
         [(0xA402F6E4, 40)]),
        ("CRYPTO_lock", ROM_BASE + 0x0001A778,
         [((1, 0), {0xA402F6E4: struct.pack("<10I", 0x11, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0x000099FC: stub_log(0, 15)}),
          ((2, 0), {0xA402F6E4: struct.pack("<10I", 0x22, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0x000098B4: stub_log(0, 16)})],
         [(CALL_LOG, 4), (CALL_LOG + 16, 4)]),
        ("CRYPTO_add_lock", ROM_BASE + 0x0001A7C4,
         [((BUF_BASE, 5, 0), {BUF_BASE: struct.pack("<I", 10), 0xA402F6E4: struct.pack("<10I", 0x33, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0x000099FC: stub_log_add(0, 1), 0x000098B4: stub_log_add(0, 2)})],
         [(BUF_BASE, 4), (CALL_LOG, 4), (CALL_LOG + 16, 4)]),
    ]
    tests.extend(new_tests)

    # --- Backfill Unicorn tests for all remaining 99 C functions (100% C test coverage) ---
    stub_ctx_mem = lambda status=0, arg0=0x5A6B7C8D: make_drv2_env(0xA402A710, status=status, arg0=arg0)
    vic_map_mem = lambda irq, bit: {0xA4028394: struct.pack("<I", BUF_BASE + 0x200), BUF_BASE + 0x200 + irq * 4: struct.pack("<I", bit)}
    info_mem = {0xA402EC14: struct.pack("<I", 1), 0xA4028364: struct.pack("<11I", 0, 0, 0, 9, 0, 64, 128, 0, 0, 0, 0)}

    # Small stub that sets *r0 = 0 (for polling loops that wait on bit clear)
    STUB_CLR_FLAG = struct.pack("<2I", 0xE3A00000, 0xE12FFF1E)
    # Small stub writing (r0, r1) -> *(uint32_t *)r1 = 0xAB (for console_read_into -> console_read_byte)
    STUB_WRITE_B_R1 = struct.pack("<3I", 0xE3A020AB, 0xE5C12000, 0xE12FFF1E)
    # Small stub for efuse_get_id(int *a, int *b, u8 *c) -> *c = 0x5D
    STUB_WRITE_B_R2 = struct.pack("<3I", 0xE3A0305D, 0xE5C23000, 0xE12FFF1E)
    # Stub for 0xA4028B9C init_array entries: increment CALL_LOG+16 by r0 tag
    init_fn1 = BUF_BASE + 0x8300
    init_fn2 = BUF_BASE + 0x8340
    init_fn_code = lambda tag: stub_log_add(0, tag)

    backfill_tests = [
        ("gpio_deinit_hw", ROM_BASE + 0x00001B1C, [((), {0x00002B5C: stub_log(0, 1), syms["isrmgr_deinit"]: stub_log(0, 1)})], [(CALL_LOG, 20)]),
        ("sdram_size_mb_cx2", ROM_BASE + 0x00003E34,
         [((), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202), 0x90120010: struct.pack("<I", 0x00000001),
                0x00003A58: stub_log(0, 5), syms["sdram_total_size"]: stub_log(0, 5)}),
          ((), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101), 0x90120010: struct.pack("<I", 0x00000001),
                0x00003A58: stub_log(0, 5), syms["sdram_total_size"]: stub_log(0, 5)})],
         [(CALL_LOG + 16, 4)]),
        ("nand_ctx_deinit", ROM_BASE + 0x00004064, [((BUF_BASE,), {0x00009AD0: stub_log(0, 2)})], [(CALL_LOG, 20)]),
        ("nand_page_number", ROM_BASE + 0x00004620, [((0x5000,), {0xA402A624: struct.pack("<4I", 0, 0, 0, 11)})], []),
        ("nand_plane_select", ROM_BASE + 0x00004748,
         [((0,), {0xA402A624: struct.pack("<6I", 0, 0, 0, 11, 0, 64)}),
          ((0x20000,), {0xA402A624: struct.pack("<6I", 0, 0, 0, 11, 0, 64)})],
         []),
        ("nand_part_get_size", ROM_BASE + 0x0000591C,
         [((1,), {**info_mem, 0xA4027BA0: struct.pack("<2I", 0, 5)})], []),
        ("nand_part_set_next_start", ROM_BASE + 0x00005938,
         [((1, 2), {**info_mem, 0xA4027BA0: struct.pack("<2I", 0, 3), 0xA402A6CC: struct.pack("<3I", 0, 0, 10)})],
         [(0xA402A6CC, 12)]),
        ("nand_part_limit_to_chip", ROM_BASE + 0x00005968,
         [((), {**info_mem, 0xA402A6CC + 13 * 4: struct.pack("<2I", 0x99, 0)})],
         [(0xA402A6CC + 13 * 4, 8)]),
        ("nand_part_locate_next", ROM_BASE + 0x00005A2C,
         [((1, 2), {**info_mem, 0xA4027BA0: struct.pack("<2I", 0, 3), 0xA402A6CC: struct.pack("<3I", 0, 0, 10),
                    0x000126D0: STUB_RET0, 0x000059F4: stub_log_add(0, 2)})],
         [(0xA402A6CC, 12), (CALL_LOG + 16, 4)]),
        ("pmu_periph_off", ROM_BASE + 0x0000638C,
         [((BUF_BASE, 0), {BUF_BASE: bytes([0xFF]), 0x90140050: struct.pack("<I", 0xFF), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 0), {BUF_BASE: bytes([0x83]), 0x90140050: struct.pack("<I", 0xFF), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 0), {BUF_BASE: bytes([0x04]), 0x90140060: struct.pack("<I", 0xFF), 0x0000C700: STUB_RET0})],
         [(0x90140050, 4), (0x90140060, 4)]),
        ("pmu_periph_on", ROM_BASE + 0x0000641C,
         [((BUF_BASE, 0), {BUF_BASE: bytes([0xFF]), 0x90140050: struct.pack("<I", 0), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 0), {BUF_BASE: bytes([0x83]), 0x90140050: struct.pack("<I", 0), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 0), {BUF_BASE: bytes([0x04]), 0x90140060: struct.pack("<I", 0), 0x0000C700: STUB_RET0})],
         [(0x90140050, 4), (0x90140060, 4)]),
        ("pmu_wakeup_ack", ROM_BASE + 0x000064BC,
         [((BUF_BASE, 0), {BUF_BASE + 0x1D: bytes([5]), 0x90140000: struct.pack("<I", 1), 0x0000C700: STUB_RET0})],
         [(0x90140000, 4)]),
        ("pmu_set_818_bit4", ROM_BASE + 0x000064D8,
         [((0, 1), {0x90140818: struct.pack("<I", 0xFF), 0x0000C700: STUB_RET0}),
          ((0, 0), {0x90140818: struct.pack("<I", 0x00), 0x0000C700: STUB_RET0})],
         [(0x90140818, 4)]),
        ("pmu_rail0_off", ROM_BASE + 0x000064FC,
         [((), {0x90140008: struct.pack("<I", 0xFFF), 0x0000C700: STUB_RET0})],
         [(0x90140008, 4)]),
        ("pmu_rail1_off", ROM_BASE + 0x00006524,
         [((), {0x90140008: struct.pack("<I", 0x3FFF), 0x0000C700: STUB_RET0})],
         [(0x90140008, 4)]),
        ("mmio_bic_locked", ROM_BASE + 0x00006F74,
         [((0x90140008, 0x300), {0x90140008: struct.pack("<I", 0xFFF), 0x0000C700: STUB_RET0})],
         [(0x90140008, 4)]),
        ("mmio_orr_locked", ROM_BASE + 0x00006F9C,
         [((0x90140008, 0x300), {0x90140008: struct.pack("<I", 0x00F), 0x0000C700: STUB_RET0})],
         [(0x90140008, 4)]),
        ("console_has_data", ROM_BASE + 0x00008184,
         [((), {0xA402A72C: bytes([1]), 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})], [(LOG_BUF, 4)]),
        ("console_read_into", ROM_BASE + 0x000081E0,
         [((BUF_BASE,), {0xA402A72C: bytes([1]), 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})], [(LOG_BUF, 4)]),
        ("console_puts", ROM_BASE + 0x000082C4,
         [((BUF_BASE,), {0xA402A72C: bytes([1]), BUF_BASE: b"hi\x00", 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})], [(LOG_BUF, 4)]),
        ("uart_reset_stats_save", ROM_BASE + 0x00008754,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x200), BUF_BASE + 0x9C: bytes([0xFF] * 16),
                         BUF_BASE + 0x200 + 36: struct.pack("<4I", 1, 2, 3, 4)})],
         [(BUF_BASE + 0x9C, 16)]),
        ("uart_deinit", ROM_BASE + 0x00008778,
         [((BUF_BASE,), {0x00009AD0: stub_log_add(0, 1), 0x00008A98: stub_log_add(0, 2)})],
         [(CALL_LOG + 16, 4)]),
        ("uart_tx_empty", ROM_BASE + 0x00008794,
         [((BUF_BASE,), {BUF_BASE: b"\xAA" * 0x100, BUF_BASE + 0x60 + 12: struct.pack("<I", 8), BUF_BASE + 0x60 + 24: struct.pack("<I", 8)}),
          ((BUF_BASE,), {BUF_BASE: b"\xAA" * 0x100, BUF_BASE + 0x60 + 12: struct.pack("<I", 8), BUF_BASE + 0x60 + 24: struct.pack("<I", 3)})], []),
        ("uart_rx_empty", ROM_BASE + 0x000087AC,
         [((BUF_BASE,), {BUF_BASE: b"\xAA" * 0x100, BUF_BASE + 0x44 + 12: struct.pack("<I", 8), BUF_BASE + 0x44 + 24: struct.pack("<I", 8)}),
          ((BUF_BASE,), {BUF_BASE: b"\xAA" * 0x100, BUF_BASE + 0x44 + 12: struct.pack("<I", 8), BUF_BASE + 0x44 + 24: struct.pack("<I", 3)})], []),
        ("uart_rx_has_data", ROM_BASE + 0x000087C4,
         [((BUF_BASE,), {BUF_BASE + 0x44 + 12: struct.pack("<I", 8), BUF_BASE + 0x44 + 24: struct.pack("<I", 8)}),
          ((BUF_BASE,), {BUF_BASE + 0x44 + 12: struct.pack("<I", 8), BUF_BASE + 0x44 + 24: struct.pack("<I", 3)})], []),
        ("uart_tx_unlock", ROM_BASE + 0x000087D8, [((BUF_BASE,), {0x000098B4: stub_log(0, 4)})], [(CALL_LOG, 20)]),
        ("uart_tx_lock", ROM_BASE + 0x000087E0, [((BUF_BASE,), {0x000099FC: stub_log(0, 5)})], [(CALL_LOG, 20)]),
        ("uart_write_buf", ROM_BASE + 0x000087EC,
         [((BUF_BASE, BUF_BASE + 0x100, 3), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 16, 0, 0, 0),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0),
             BUF_BASE + 0x100: b"abc",
             0x000099FC: STUB_RET0, 0x000098B4: stub_log(0, 6),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(CALL_LOG, 12), (CALL_LOG + 16, 4)]),
        ("uart_write_byte", ROM_BASE + 0x000087F0,
         [((BUF_BASE, 0x41), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 16, 0, 0, 0),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0),
             0x000099FC: STUB_RET0, 0x000098B4: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x200, 4)]),
        ("uart_write_str", ROM_BASE + 0x0000880C,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 16, 0, 0, 0),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0),
             BUF_BASE + 0x100: b"hello\x00",
             0x000099FC: STUB_RET0, 0x000098B4: stub_log(0, 7),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(CALL_LOG, 12), (CALL_LOG + 16, 4)]),
        ("uart_read_byte", ROM_BASE + 0x00008834,
         [((BUF_BASE,), {
             BUF_BASE + 0x44: struct.pack("<7I", 0, 0, BUF_BASE + 0x200, 8, 1, 2, 1),
             BUF_BASE + 0x200: b"01234567",
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x44, 28)]),
        ("sfc_abort", ROM_BASE + 0x00008C2C,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x200), BUF_BASE + 0x210: struct.pack("<I", 0)})],
         [(CALL_LOG, 4)]),
        ("sfc_wait_rx_ready", ROM_BASE + 0x00008FA8,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", 3)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", 0)})], []),
        ("sfc_wait_tx_ready", ROM_BASE + 0x000090B8,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", 3)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x118: struct.pack("<I", 0)})], []),
        ("timer2_read_inv16_thunk", ROM_BASE + 0x00009494,
         [((), {0x900D0004: struct.pack("<I", 0x1234)})], []),
        ("delay_ms_thunk", ROM_BASE + 0x000094D8,
         [((0,), {0x900D0004: struct.pack("<I", 0x100)})], []),
        ("run_init_array", ROM_BASE + 0x00009658,
         [((), {0xA4028B9C: struct.pack("<3I", init_fn1, init_fn2, init_fn1), init_fn1: init_fn_code(1), init_fn2: init_fn_code(2)})],
         [(CALL_LOG + 16, 4)]),
        ("nu_elapsed_ticks", ROM_BASE + 0x000096B4,
         [((), {0xA402A9F8: struct.pack("<I", 100), 0x0000D034: STUB_RET_VAL(250)})], []),
        ("DMF_Established_Memory_Pools", ROM_BASE + 0x0000A64C,
         [((), {0xA402F720: struct.pack("<I", 0x123456), 0xA402FB98: struct.pack("<I", 0), 0x0000C8E0: stub_log(0, 3)})], [(CALL_LOG + 16, 4)]),
        ("thunk_wdog_disable_a", ROM_BASE + 0x0000D3C4, [((), {0x00013138: stub_log(0, 1)})], [(CALL_LOG, 20)]),
        ("thunk_wdog_disable_b", ROM_BASE + 0x0000D3C8, [((), {0x00013138: stub_log(0, 2)})], [(CALL_LOG, 20)]),
        ("boot_stop_until_on_key", ROM_BASE + 0x0000D3D8,
         [((), {0x0000D438: stub_log_add(0, 1), 0xA402CB08 + 0x10C: struct.pack("<I", 1), 0x00013A30: stub_log_add(0, 4), syms["pool_free_by_range"]: stub_log_add(0, 4)})],
         [(CALL_LOG + 16, 4)]),
        ("boot_set_progress", ROM_BASE + 0x0000D4A8,
         [((50,), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101)}),
          ((50,), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202)})],
         [(0xA4012EB0 + 14, 2), (0xA403F600 + 14, 2)]),
        ("boot_apply_bootdata", ROM_BASE + 0x0000D990,
         [((), {**make_drv2_env(0xA402A710, status=0), 0x00008644: stub_log_add(0, 1), 0x0000D4D8: stub_log_add(0, 2)})],
         [(CALL_LOG + 16, 4)]),
        ("boot_mfg_install_msg", ROM_BASE + 0x0000D9E8,
         [((), {0x00013138: stub_log_add(0, 1), 0x00008644: stub_log_add(0, 2), 0x0000D9A0: stub_log_add(0, 4), syms["boot_xmodem_update_or_reboot"]: stub_log_add(0, 4)})],
         [(CALL_LOG + 16, 4)]),
        ("boot_print_percent", ROM_BASE + 0x0000DD1C,
         [((50,), {0x00008644: stub_log_add(0, 1), 0xA402CB08 + 0x10C: struct.pack("<I", 1)}),
          ((100,), {0x00008644: stub_log_add(0, 1), 0xA402CB08 + 0x10C: struct.pack("<I", 1)})],
         [(CALL_LOG + 16, 4)]),
        ("keypad_chord_recovery", ROM_BASE + 0x0000E348,
         [((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x4E: bytes([0xFF]), 0xA402CC60: b"\x00" * 18}),
          ((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x4E: bytes([0, 1, 0xFF]), 0xA402CC60: b"\x02\x00" + b"\x00" * 16})], []),
        ("keypad_chord_mfg_data", ROM_BASE + 0x0000E35C,
         [((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x46: bytes([0xFF]), 0xA402CC60: b"\x00" * 18}),
          ((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x46: bytes([0, 1, 0xFF]), 0xA402CC60: b"\x02\x00" + b"\x00" * 16})], []),
        ("keypad_chord_boot_loader", ROM_BASE + 0x0000E384,
         [((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x56: bytes([0xFF]), 0xA402CC60: b"\x00" * 18}),
          ((), {0xA402831C: struct.pack("<I", BUF_BASE), BUF_BASE + 0x56: bytes([0, 1, 0xFF]), 0xA402CC60: b"\x02\x00" + b"\x00" * 16})], []),
        ("keypad_copy_state", ROM_BASE + 0x0000E48C,
         [((BUF_BASE,), {BUF_BASE: b"\xAA" * 32, 0xA402CC60: bytes(range(1, 21))})], [(BUF_BASE, 20)]),
        ("keypad_irq_activate", ROM_BASE + 0x0000E5B0,
         [((), {**vic_map_mem(17, 5), 0x0000CE90: stub_log(0, 4)})], [(0xDC000014, 4), (CALL_LOG, 20)]),
        ("keypad_wait_ready", ROM_BASE + 0x0000E64C,
         [((), {0xA402CCD8: struct.pack("<I", 1), 0xA402CC60: struct.pack("<9H", 0, 0, 0, 0, 0, 0, 0, 0, 0)}),
          ((), {0xA402CCD8: struct.pack("<I", 1), 0xA402CC60: struct.pack("<9H", 1, 0, 0, 0, 0, 0, 0, 0, 0)})],
         []),
        ("call_fn_ptr", ROM_BASE + 0x0000E698,
         [((init_fn1,), {init_fn1: init_fn_code(7)})], [(CALL_LOG + 16, 4)]),
        ("sdram_data_bus_test", ROM_BASE + 0x0000EBE4, [((1,), {}), ((0,), {})], []),
        ("batt_is_low", ROM_BASE + 0x0000F198,
         [((), {0x0000DE80: STUB_RET_VAL(v), syms["batt_read_stub"]: STUB_RET_VAL(v)}) for v in (0xBB6, 0xBB7, 0xBB8, 0xBB9)], []),
        ("batt_is_ok", ROM_BASE + 0x0000F1BC,
         [((), {0x0000DE80: STUB_RET_VAL(v), syms["batt_read_stub"]: STUB_RET_VAL(v)}) for v in (0xBB6, 0xBB7, 0xBB8, 0xBB9)], []),
        ("on_key_is_pressed", ROM_BASE + 0x0000F230,
         [((), stub_ctx_mem(arg0=0x40A)), ((), stub_ctx_mem(arg0=0x123))], []),
        ("on_key_wait_release", ROM_BASE + 0x0000F244,
         [((), {**stub_ctx_mem(arg0=0x123), 0x00009498: stub_log_add(0, 1), syms["delay_ms"]: stub_log_add(0, 1)}),
          ((), {**stub_ctx_mem(arg0=0x40A), 0x00009498: stub_log_add(0, 1), syms["delay_ms"]: stub_log_add(0, 1)})],
         [(CALL_LOG + 16, 4)]),
        ("thunk_wait_on_key_reset", ROM_BASE + 0x0000F39C, [((), {0x0000D438: stub_log(0, 1)})], [(CALL_LOG, 20)]),
        ("boot_fatal_error", ROM_BASE + 0x0000F3A0,
         [((11, 22), {0x00008644: stub_log_add(0, 1), 0x0000D438: stub_log_add(0, 2)})], [(CALL_LOG + 16, 4)]),
        ("console_has_data_u8", ROM_BASE + 0x0000F3FC,
         [((), {0xA402A72C: bytes([1]), 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})], []),
        ("console_read_byte", ROM_BASE + 0x0000F428,
         [((), {0xA402A72C: bytes([1]), 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})], []),
        ("boot_save_load_time", ROM_BASE + 0x0000F858,
         [((), {0xA402A9F8: struct.pack("<I", 10), 0x0000D034: STUB_RET_VAL(50), 0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101)}),
          ((), {0xA402A9F8: struct.pack("<I", 10), 0x0000D034: STUB_RET_VAL(50), 0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202)})],
         [(0xA4012EB0 + 0x64, 4), (0xA403F600 + 0x64, 4)]),
        ("device_get_model_id", ROM_BASE + 0x0000FAD0, [((), make_drv2_env(0xA402A5C8, status=0, arg0=0x3EA ^ 0x55))], []),
        ("device_get_tag_5200", ROM_BASE + 0x0000FAD4, [((), make_drv2_env(0xA402A5C8, status=0, arg0=0x3EB ^ 0x66))], []),
        ("thunk_boot_get_version_u32", ROM_BASE + 0x0000FDCC, [((), {})], []),
        ("boot_get_version_if_stage5", ROM_BASE + 0x0000FDD0, [((), {})], []),
        ("__stack_chk_fail", ROM_BASE + 0x000113A8, [((), {0x00009814: stub_log(0, 1), syms["fatal_error_handler"]: stub_log(0, 1)})], [(CALL_LOG, 20)]),
        ("stack_guard_init", ROM_BASE + 0x000113B0,
         [((), {0xA402EC00: struct.pack("<I", 1), 0x0000DEDC: stub_log(0, 1)}),
          ((), {0xA402EC00: struct.pack("<I", 0), 0x0000DEDC: stub_log(0x42, 2)})],
         [(0xA402EC00, 4), (CALL_LOG, 20)]),
        ("console_puts_if_enabled", ROM_BASE + 0x0001186C,
         [((0, BUF_BASE), {0xA402A72C: bytes([1]), BUF_BASE: b"hi\x00", 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE + 0x50: struct.pack("<I", 1), 0xA402A72C: bytes([1]), BUF_BASE + 0x100: b"ok\x00", 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})],
         [(LOG_BUF, 4)]),
        ("console_puts_if_verbose", ROM_BASE + 0x0001195C,
         [((BUF_BASE,), {0xA4028360: struct.pack("<I", 0), 0xA402A72C: bytes([1]), BUF_BASE: b"hi\x00", 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)}),
          ((BUF_BASE,), {0xA4028360: struct.pack("<I", 1), 0xA402A72C: bytes([1]), BUF_BASE: b"hi\x00", 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)})],
         [(LOG_BUF, 4)]),
        ("nand_raw_is_bad_block", ROM_BASE + 0x000126D0,
         [((0x44,), make_drv2_env(0xA402EC10, arg0=0x777, deref=1))], [(LOG_BUF2, 4), (LOG_BUF2 + 24, 4)]),
        ("nand_raw_erase_block", ROM_BASE + 0x000126F4,
         [((0x55,), make_drv2_env(0xA402EC10, status=-3, deref=1))], [(LOG_BUF2, 4), (LOG_BUF2 + 24, 4)]),
        ("nor_open", ROM_BASE + 0x000129B4,
         [((2,), make_open_tbl([(20, 2, 0, STUB_OPEN_OK)]))], []),
        ("sha256_clock_on", ROM_BASE + 0x00012E90,
         [((), make_drv2_env(0xA402A710))], [(LOG_BUF2, 4), (LOG_BUF2 + 8, 4)]),
        ("gpio_pins_28_27_output", ROM_BASE + 0x00012EB4,
         [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("idle_enable_sleep", ROM_BASE + 0x00012ED4,
         [((0,), make_drv2_env(0xA4029434)), ((1,), make_drv2_env(0xA4029434))],
         [(0xA402EC1C, 1), (LOG_BUF2, 20)]),
        ("gpio_pin28_clr", ROM_BASE + 0x00012EFC, [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("gpio_pin27_set", ROM_BASE + 0x00012F08, [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("gpio_pin27_clr", ROM_BASE + 0x00012F14, [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("gpio_pin28_set", ROM_BASE + 0x00013030, [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("gpio_pin28_pulse", ROM_BASE + 0x0001303C,
         [((), make_drv2_env(0xA4029434))], [(LOG_BUF2, 20)]),
        ("idle_exit_cb", ROM_BASE + 0x0001305C,
         [((), {0xA402EC1C: bytes([0]), 0xA4029434: struct.pack("<I", DRV_OBJ), **make_drv2_env(0xA402A710)}),
          ((), {0xA402EC1C: bytes([1]), 0xA4029434: struct.pack("<I", DRV_OBJ), **make_drv2_env(0xA402A710)})],
         [(LOG_BUF2, 20)]),
        ("board_power_off", ROM_BASE + 0x00013094,
         [((), {0xA4029434: struct.pack("<I", DRV_OBJ), **make_drv2_env(0xA402A710),
                0x0001303C: struct.pack("<2I", 0xE51FF004, BUF_BASE + 0x700),
                syms["gpio_pin28_pulse"]: struct.pack("<2I", 0xE51FF004, BUF_BASE + 0x700),
                0x00012EB4: struct.pack("<2I", 0xE51FF004, BUF_BASE + 0x740),
                syms["gpio_pins_28_27_output"]: struct.pack("<2I", 0xE51FF004, BUF_BASE + 0x740),
                BUF_BASE + 0x700: stub_log_add(0, 1),
                BUF_BASE + 0x740: stub_log_add(0, 4)})],
         [(LOG_BUF2, 20), (CALL_LOG + 16, 4)]),
        ("thunk_vsprintf_ext_0", ROM_BASE + 0x00013B48,
         [((1, 2, 3), {0x00013B50: stub_log(0, 5)})], [(CALL_LOG, 20)]),
        ("dma_set_callback", ROM_BASE + 0x00016758,
         [((1, 0x111, 0x222), {0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR})],
         [(0xA402EE4C, 32)]),
        ("dma_hisr_trigger", ROM_BASE + 0x00016A20,
         [((), {**vic_map_mem(3, 9), 0x0000CE90: stub_log(0, 6)})], [(0xDC000014, 4), (CALL_LOG, 20)]),
        ("IOC_Request_Driver", ROM_BASE + 0x00016AA0,
         [((BUF_BASE, 0x99), {0xA402FB98: struct.pack("<I", 0), BUF_BASE + 36: struct.pack("<I", init_fn1), init_fn1: init_fn_code(3)})],
         [(CALL_LOG + 16, 4)]),
        ("IOF_Established_Drivers", ROM_BASE + 0x00016CB4,
         [((), {0xA402FB98: struct.pack("<I", 0), 0xA402FCC0: struct.pack("<I", 7), 0x0000C8E0: stub_log(0, 3)})], [(CALL_LOG + 16, 4)]),
        ("TMC_Stop_Task_Timer", ROM_BASE + 0x000172C4,
         [((BUF_BASE,), {BUF_BASE + 12: struct.pack("<I", 0)}),
          ((BUF_BASE,), {
              0xA402FD50: struct.pack("<I", BUF_BASE + 0x100),
              BUF_BASE + 4: struct.pack("<I", 10),
              BUF_BASE + 12: struct.pack("<I", BUF_BASE + 0x100),
              BUF_BASE + 16: struct.pack("<I", BUF_BASE + 0x100),
              BUF_BASE + 0x100 + 4: struct.pack("<I", 5),
              BUF_BASE + 0x100 + 12: struct.pack("<I", BUF_BASE),
              BUF_BASE + 0x100 + 16: struct.pack("<I", BUF_BASE),
          })],
         [(BUF_BASE, 20), (BUF_BASE + 0x100, 20), (0xA402FD50, 4)]),
        ("thunk_tmc_start_timer", ROM_BASE + 0x000175D0, [((), {0x000172D4: stub_log(0, 3), syms["TMC_Start_Timer"]: stub_log(0, 3)})], [(CALL_LOG, 20)]),
        ("ncs_crypto_free", ROM_BASE + 0x00017A90,
         [((BUF_BASE,), {0xA402FE44: struct.pack("<I", 0), 0x00009E48: STUB_RET0}),
          ((BUF_BASE,), {0xA402FE44: struct.pack("<I", 0), 0x00009E48: STUB_RET1})],
         [(0xA402FE44, 4)]),
        ("nu_release_sem", ROM_BASE + 0x0001A834,
         [((BUF_BASE,), {0x000098B4: STUB_RET0}), ((BUF_BASE,), {0x000098B4: STUB_RET1})], []),
        ("nu_obtain_sem", ROM_BASE + 0x0001A848,
         [((BUF_BASE,), {0x000099FC: STUB_RET0}), ((BUF_BASE,), {0x000099FC: STUB_RET_VAL(-50)}),
          ((BUF_BASE,), {0x000099FC: STUB_RET1})], []),
        ("nu_delete_sem_and_free", ROM_BASE + 0x0001A868,
         [((BUF_BASE,), {0xA402FE44: struct.pack("<I", 0), 0x00009AD0: STUB_RET1, 0x00009E48: STUB_RET1}),
          ((BUF_BASE,), {0xA402FE44: struct.pack("<I", 0), 0x00009AD0: STUB_RET0, 0x00009E48: STUB_RET1})],
         [(0xA402FE44, 4)]),
    ]
    tests.extend(backfill_tests)

    # --- Tests for all 24 batch6.c functions ---
    # Extended stub that also writes arg2=0x9999 into *(uint32_t*)(arg1+8) and out0=0x7777 at req+0x20
    STUB_IOCTL3 = BUF_BASE + 0x8200
    LOG_BUF3 = BUF_BASE + 0x9200
    ioctl3_code = struct.pack(
        "<26I",
        0xE59FC05C,  # 00: ldr r12, [pc, #0x5c] -> LOG_BUF3 (0x64)
        0xE5912000,  # 04: ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # 08: str r2, [r12, #0]
        0xE5913004,  # 0c: ldr r3, [r1, #4] (flags)
        0xE58C3004,  # 10: str r3, [r12, #4]
        0xE591300C,  # 14: ldr r3, [r1, #12] (arg0)
        0xE58C3008,  # 18: str r3, [r12, #8]
        0xE5913010,  # 1c: ldr r3, [r1, #16] (arg1)
        0xE58C300C,  # 20: str r3, [r12, #12]
        0xE591301C,  # 24: ldr r3, [r1, #28] (arg3)
        0xE58C3010,  # 28: str r3, [r12, #16]
        0xE5913024,  # 2c: ldr r3, [r1, #36] (in1)
        0xE58C3014,  # 30: str r3, [r12, #20]
        0xE59C3018,  # 34: ldr r3, [r12, #24] (cfg_status)
        0xE5813008,  # 38: str r3, [r1, #8]
        0xE59C301C,  # 3c: ldr r3, [r12, #28] (cfg_arg0)
        0xE0233002,  # 40: eor r3, r3, r2
        0xE581300C,  # 44: str r3, [r1, #12]
        0xE59C3020,  # 48: ldr r3, [r12, #32] (cfg_out0)
        0xE5813020,  # 4c: str r3, [r1, #32]
        0xE59C3024,  # 50: ldr r3, [r12, #36] (cfg_write_u16_arg1)
        0xE3530000,  # 54: cmp r3, #0
        0x15912010,  # 58: ldrne r2, [r1, #16]
        0x11C230B0,  # 5c: strhne r3, [r2]
        0xE3A00000,  # 60: mov r0, #0
        0xE12FFF1E,  # 64: bx lr  (wait: LOG_BUF3 must be at 0x68!)
    )
    ioctl3_code = struct.pack(
        "<27I",
        0xE59FC060,  # 00: ldr r12, [pc, #0x60] -> LOG_BUF3 (0x68)
        0xE5912000,  # 04: ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # 08: str r2, [r12, #0]
        0xE5913004,  # 0c: ldr r3, [r1, #4] (flags)
        0xE58C3004,  # 10: str r3, [r12, #4]
        0xE591300C,  # 14: ldr r3, [r1, #12] (arg0)
        0xE58C3008,  # 18: str r3, [r12, #8]
        0xE5913010,  # 1c: ldr r3, [r1, #16] (arg1)
        0xE58C300C,  # 20: str r3, [r12, #12]
        0xE591301C,  # 24: ldr r3, [r1, #28] (arg3)
        0xE58C3010,  # 28: str r3, [r12, #16]
        0xE5913024,  # 2c: ldr r3, [r1, #36] (in1)
        0xE58C3014,  # 30: str r3, [r12, #20]
        0xE59C3018,  # 34: ldr r3, [r12, #24] (cfg_status)
        0xE5813008,  # 38: str r3, [r1, #8]
        0xE59C301C,  # 3c: ldr r3, [r12, #28] (cfg_arg0)
        0xE0233002,  # 40: eor r3, r3, r2
        0xE581300C,  # 44: str r3, [r1, #12]
        0xE59C3020,  # 48: ldr r3, [r12, #32] (cfg_out0)
        0xE5813020,  # 4c: str r3, [r1, #32]
        0xE59C3024,  # 50: ldr r3, [r12, #36] (cfg_write_u16_arg1)
        0xE3530000,  # 54: cmp r3, #0
        0x15912010,  # 58: ldrne r2, [r1, #16]
        0x11C230B0,  # 5c: strhne r3, [r2]
        0xE3A00000,  # 60: mov r0, #0
        0xE12FFF1E,  # 64: bx lr
        LOG_BUF3,    # 68: LOG_BUF3
    )

    def make_drv3_env(handle_addr=None, status=0, arg0=0x11223344, out0=0x778899AA, write_u16=0, extra=None):
        mem = {
            STUB_IOCTL3: ioctl3_code,
            LOG_BUF3: struct.pack("<10I", 0, 0, 0, 0, 0, 0, status & 0xFFFFFFFF, arg0 & 0xFFFFFFFF, out0 & 0xFFFFFFFF, write_u16),
            0xA402F704: struct.pack("<I", 0),
        }
        buf = bytearray(0x90)
        struct.pack_into("<III", buf, 0x08, STUB_OPEN_OK, 1, 0)
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL3)
        struct.pack_into("<III", buf, 0x64, 20, 2, 0)
        mem[DRV_OBJ] = bytes(buf)
        if handle_addr is not None:
            mem[handle_addr] = struct.pack("<I", DRV_OBJ)
        if extra:
            mem.update(extra)
        return mem

    ioctl3_desc_code = struct.pack(
        "<29I",
        0xE59FC064,  # 00: ldr r12, [pc, #0x64] -> LOG_BUF3
        0xE5912000,  # 04: ldr r2, [r1, #0]
        0xE58C2000,  # 08: str r2, [r12, #0]
        0xE5913004,  # 0c: ldr r3, [r1, #4]
        0xE58C3004,  # 10: str r3, [r12, #4]
        0xE591301C,  # 14: ldr r3, [r1, #28]
        0xE58C3010,  # 18: str r3, [r12, #16]
        0xE5913024,  # 1c: ldr r3, [r1, #36]
        0xE58C3014,  # 20: str r3, [r12, #20]
        0xE5913010,  # 24: ldr r3, [r1, #16] (desc ptr)
        0xE3530000,  # 28: cmp r3, #0
        0x159F003C,  # 2c: ldrne r0, [pc, #0x3c] -> BUF_BASE + 0x500
        0x15932000,  # 30: ldrne r2, [r3, #0]
        0x15802000,  # 34: strne r2, [r0, #0]
        0x15932004,  # 38: ldrne r2, [r3, #4]
        0x15802004,  # 3c: strne r2, [r0, #4]
        0x15932008,  # 40: ldrne r2, [r3, #8]
        0x15802008,  # 44: strne r2, [r0, #8]
        0x1593200C,  # 48: ldrne r2, [r3, #12]
        0x1580200C,  # 4c: strne r2, [r0, #12]
        0xE59C3018,  # 50: ldr r3, [r12, #24]
        0xE5813008,  # 54: str r3, [r1, #8]
        0xE59C301C,  # 58: ldr r3, [r12, #28]
        0xE581300C,  # 5c: str r3, [r1, #12]
        0xE59C3020,  # 60: ldr r3, [r12, #32]
        0xE5813020,  # 64: str r3, [r1, #32]
        0xE12FFF1E,  # 68: bx lr
        LOG_BUF3,
        BUF_BASE + 0x500,
    )

    def make_drv3_desc_env(handle_addr, status=0, arg0=0xBE):
        m = make_drv3_env(handle_addr, status=status, arg0=arg0)
        m[STUB_IOCTL3] = ioctl3_desc_code
        m[BUF_BASE + 0x500] = b"\xAA" * 16
        return m

    def make_nor_env3(sub_id, status=0, out0=0x55667788):
        mem = make_open_tbl([(20, sub_id, 0, STUB_OPEN_OK)])
        mem[STUB_IOCTL3] = ioctl3_code
        mem[LOG_BUF3] = struct.pack("<10I", 0, 0, 0, 0, 0, 0, status & 0xFFFFFFFF, 0, out0 & 0xFFFFFFFF, 0)
        mem[0xA402F704] = struct.pack("<I", 0)
        buf = bytearray(mem[DRV_OBJ])
        struct.pack_into("<I", buf, 0x24 + 0x24, STUB_IOCTL3)
        mem[DRV_OBJ] = bytes(buf)
        return mem

    batch6_tests = [
        ("gpio_int_disable", ROM_BASE + 0x0000275C,
         [((32,), make_drv3_env(0xA4029434)), ((1,), make_drv3_env(0xA4029434, status=-5))],
         [(LOG_BUF3, 16)]),
        ("gpio_int_enable", ROM_BASE + 0x000027A0,
         [((32,), make_drv3_env(0xA4029434)), ((2,), make_drv3_env(0xA4029434, status=-6))],
         [(LOG_BUF3, 16)]),
        ("gpio_int_ack", ROM_BASE + 0x000027E8,
         [((32,), make_drv3_env(0xA4029434)), ((3,), make_drv3_env(0xA4029434, status=-7))],
         [(LOG_BUF3, 16)]),
        ("nand_part_cmd_get_blocks", ROM_BASE + 0x00005D64,
         [((0x55,), make_drv3_env(0xA402A708, arg0=0xAABBCCDD)),
          ((0x55,), {0xA402A708: struct.pack("<I", 0)})],
         [(LOG_BUF3, 4)]),
        ("nand_part_cmd_get_size", ROM_BASE + 0x00005DA4,
         [((0x66,), make_drv3_env(0xA402A708, arg0=0x12345678)),
          ((0x66,), {0xA402A708: struct.pack("<I", 0)})],
         [(LOG_BUF3, 4)]),
        ("nand_part_cmd_get_start", ROM_BASE + 0x00005DE4,
         [((0x77,), make_drv3_env(0xA402A708, arg0=0x87654321)),
          ((0x77,), {0xA402A708: struct.pack("<I", 0)})],
         [(LOG_BUF3, 4)]),
        ("pmu_pll_idx_to_code", ROM_BASE + 0x000060A8, [((0,), {}), ((1,), {}), ((2,), {})], []),
        ("pmu_set_rail_state", ROM_BASE + 0x00006954,
         [((BUF_BASE, 0, 0), {0x90140008: struct.pack("<I", 0), 0x90140858: struct.pack("<I", 0x0C), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 1, 0), {0x90140008: struct.pack("<I", 0), 0x90140858: struct.pack("<I", 0x30), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 0, 1), {0x90140008: struct.pack("<I", 0xFFF), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 1, 2), {0x90140008: struct.pack("<I", 0x3FFF), 0x0000C700: STUB_RET0}),
          ((BUF_BASE, 2, 0), {}), ((BUF_BASE, 0, 3), {})],
         [(BUF_BASE + 0x56, 2), (0x90140008, 4)]),
        ("ptt_cmd_read_first_u16", ROM_BASE + 0x00007848,
         [((BUF_BASE,), make_drv3_env(0xA402A714, arg0=0x2222, write_u16=0x1357))],
         [(BUF_BASE, 2), (LOG_BUF3, 8)]),
        ("ptt_cmd_write_entry", ROM_BASE + 0x0000788C,
         [((0x11, 0x22, 0x33445566), make_drv3_env(0xA402A714, arg0=0x9999))],
         [(LOG_BUF3, 8)]),
        ("serial_clear_stats", ROM_BASE + 0x000080E4,
         [((0,), {0xA402A730: struct.pack("<I", 0), 0x00011578: STUB_RET0}),
          ((0,), {0xA402A730: struct.pack("<I", DRV_OBJ), **make_drv3_env(status=-8)}),
          ((1,), {0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv3_env(status=0)}),
          ((2,), {})],
         [(LOG_BUF3, 8), (LOG_BUF3 + 20, 4)]),
        ("uart_irq_disable", ROM_BASE + 0x00008A98,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<IB", BUF_BASE + 0x200, 4), 0x0000C700: STUB_RET0, **vic_map_mem(4, 6),
                         BUF_BASE + 0x238: struct.pack("<I", 0xFFF)})],
         [(BUF_BASE + 0x238, 4), (BUF_BASE + 0x244, 4), (0xDC000014, 4)]),
        ("uart_irq_enable", ROM_BASE + 0x00008ADC,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<IB", BUF_BASE + 0x200, 4), 0x0000C700: STUB_RET0, **vic_map_mem(4, 6)})],
         [(BUF_BASE + 0x238, 4), (BUF_BASE + 0x244, 4), (0xDC000010, 4)]),
        ("delay_ms", ROM_BASE + 0x00009498,
         [((0,), {0x900D0004: struct.pack("<I", 0x100)}),
          ((1,), {0x900D0024: struct.pack("<I", 0xFFFF)}),
          ((5,), {0x900D0024: struct.pack("<I", 0xFFFF)})], []),
        ("mmu_restore_boot_rom", ROM_BASE + 0x00012DDC,
         [((0x55,), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202),
                     0xA403F638: struct.pack("<I", 0x12345678), 0x0000BBFC: STUB_BX_LR, 0x00011284: STUB_BX_LR}),
          ((0x55,), {0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101),
                     0xA4012EE8: struct.pack("<I", 0x12345678), 0x0000BBFC: STUB_BX_LR, 0x00011284: STUB_BX_LR})],
         [(0xA4034000, 0x40)]),
        ("boot_set_lock_preset", ROM_BASE + 0x0000D4D8,
         [((0x77,), {0x0000C700: STUB_RET0, 0x900A0000: struct.pack("<I", 0x101), 0xA402EC04: struct.pack("<I", 0), 0x00000384: stub_log(0, 1),
                     0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101)})],
         [(CALL_LOG, 20)]),
        ("asn1_hdr_len", ROM_BASE + 0x0001007C,
         [((BUF_BASE,), {BUF_BASE: bytes([0, b])}) for b in (0x00, 0x0C, 0x0D, 0x0E, 0x0F, 0x1D)], []),
        ("nand_cmd_get_wear_state", ROM_BASE + 0x00012184,
         [((0x11, 0x22, BUF_BASE), make_drv3_env(0xA402EC10, status=-3))],
         [(LOG_BUF3, 4)]),
        ("nor_cmd_1030", ROM_BASE + 0x000129EC,
         [((2, 0x11, BUF_BASE), {BUF_BASE: struct.pack("<I", 0x22), **make_nor_env3(2, status=-4, out0=0x99)})],
         [(BUF_BASE, 4), (LOG_BUF3, 4), (LOG_BUF3 + 16, 8)]),
        ("nor_cmd_write", ROM_BASE + 0x00012AC0,
         [((2, 0x10, 0x11, BUF_BASE), {BUF_BASE: struct.pack("<I", 0x22), **make_nor_env3(2, status=-5, out0=0x88)})],
         [(BUF_BASE, 4), (LOG_BUF3, 4), (LOG_BUF3 + 8, 4), (LOG_BUF3 + 16, 8)]),
        ("nor_cmd_1001", ROM_BASE + 0x00012B08,
         [((2, 0x10, 0x11, BUF_BASE), {BUF_BASE: struct.pack("<I", 0x22), **make_nor_env3(2, status=-6, out0=0x77)})],
         [(BUF_BASE, 4), (LOG_BUF3, 4), (LOG_BUF3 + 8, 4), (LOG_BUF3 + 16, 8)]),
        ("nor_cmd_1000", ROM_BASE + 0x00012B50,
         [((2, 0x10, 0x11, BUF_BASE), {BUF_BASE: struct.pack("<I", 0x22), **make_nor_env3(2, status=-7, out0=0x66)})],
         [(BUF_BASE, 4), (LOG_BUF3, 4), (LOG_BUF3 + 8, 4), (LOG_BUF3 + 16, 8)]),
        ("ASN1_object_size", ROM_BASE + 0x000191D8,
         [((0, 0, 1), {}), ((2, 0, 16), {}), ((1, 10, 31), {}), ((1, 128, 200), {}), ((0, 70000, 16384), {})], []),
        ("BN_dup", ROM_BASE + 0x0001A630,
         [((0,), {}),
          ((BUF_BASE,), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 1, 2, 0, 0),
              BUF_BASE + 0x100: struct.pack("<2I", 0x12345678, 0),
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: STUB_RET_VAL(1),
          }),
          ((BUF_BASE,), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 1, 2, 0, 0),
              BUF_BASE + 0x100: struct.pack("<2I", 0x12345678, 0),
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
              0x0001A348: STUB_RET0,
              syms["bn_expand2"]: STUB_RET0,
              0x00009E48: STUB_RET0,
              0xA402FE44: struct.pack("<I", 0),
          })],
         [(BUF_BASE + 0x200, 20), (0xA402FE44, 4)]),
    ]
    tests.extend(batch6_tests)

    # Stub for 0x7FCC + DRV_OBJ ioctl handler: runs real drv_ioctl(DRV_OBJ, &req),
    # reads *(u8*)req->in1 (because &arg stack address differs between ROM and ELF)
    # and logs (cmd, flags, in1_byte) at LOG_BUF3, writing status to req+8.
    IOCTL_U8_CODE = bytes().join(struct.pack("<I", w) for w in (
        0xE59FC02C,  # ldr r12, [pc, #0x2c] -> LOG_BUF3 (word 13)
        0xE5912000,  # ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # str r2, [r12, #0]
        0xE5912004,  # ldr r2, [r1, #4] (flags)
        0xE58C2004,  # str r2, [r12, #4]
        0xE5912024,  # ldr r2, [r1, #0x24] (in1 ptr)
        0xE3520000,  # cmp r2, #0
        0x15D22000,  # ldrbne r2, [r2]
        0xE58C2008,  # str r2, [r12, #8]
        0xE59C0018,  # ldr r0, [r12, #0x18] (cfg_status)
        0xE5810008,  # str r0, [r1, #8]
        0xE3A00000,  # mov r0, #0
        0xE12FFF1E,  # bx lr
        LOG_BUF3,
    ))

    def make_7fcc_ioctl_stub(handle_val, status=-2):
        mem = make_drv3_env(status=status)
        mem[STUB_IOCTL3] = IOCTL_U8_CODE
        mem[0xA402A730] = struct.pack("<I", handle_val)
        mem[0x00011578] = STUB_RET0
        return mem

    # Real g_mmu_l1_table (0xA4034000, 4096 entries) for mmu_unmap_ap0_sections:
    # entry 2 is AP=0 section (0x2 -> va 0x00200000), entry 5 is fault (0x0), entry 7 is AP=3 (0xC02), rest AP=1 (0x402).
    MMU_L1_AP1_WITH_ONE_AP0 = struct.pack(
        "<4096I",
        *[0x2 if i == 2 else (0x0 if i == 5 else (0xC02 if i == 7 else 0x402)) for i in range(4096)]
    )
    # Stub for 0x8644: logs (r0, r1, *(u32*)r2) at CALL_LOG.
    STUB_LOG_VA = bytes().join(struct.pack("<I", w) for w in (
        0xE59FC010,  # ldr r12, [pc, #0x10] -> CALL_LOG (word 6)
        0xE58C0000,
        0xE58C1004,
        0xE5923000,  # ldr r3, [r2] (first vararg)
        0xE58C3008,
        0xE12FFF1E,
        CALL_LOG,
    ))
    # Stub for 0xAC8C: logs (r0, r1, r2, r3, [sp]) at CALL_LOG.
    STUB_LOG_5 = bytes().join(struct.pack("<I", w) for w in (
        0xE59FC018,  # ldr r12, [pc, #0x18] -> CALL_LOG (word 8)
        0xE58C0000,
        0xE58C1004,
        0xE58C2008,
        0xE58C300C,
        0xE59D3000,  # ldr r3, [sp]
        0xE58C3010,
        0xE12FFF1E,
        CALL_LOG,
    ))
    # Tiny DMA callback: logs (r0=flags, r1=arg) at CALL_LOG.
    DMA_CB_ADDR = BUF_BASE + 0x900
    DMA_CB_CODE = bytes().join(struct.pack("<I", w) for w in (
        0xE59FC008,  # ldr r12, [pc, #0x8] -> CALL_LOG
        0xE58C0000,
        0xE58C1004,
        0xE12FFF1E,
        CALL_LOG,
    ))

    # Build a 2-node circular list for TCC_Delete_HISR tests.
    NU_NODE0 = BUF_BASE + 0x600
    NU_NODE1 = BUF_BASE + 0x620
    def make_nu_del_mem(target):
        return {
            0xA402FB94: struct.pack("<I", NU_NODE0),
            0xA402F778: struct.pack("<I", 2),
            NU_NODE0: struct.pack("<IIII", NU_NODE1, NU_NODE1, 0, 0xCAFEBABE),
            NU_NODE1: struct.pack("<IIII", NU_NODE0, NU_NODE0, 0, 0xDEADBEEF),
            0x0000C8E0: STUB_RET0,
            0x0000CB18: stub_log(0, 1),
            0x0000CB80: STUB_RET0,
        }

    batch7_tests = [
        ("nand_drv_unlock", ROM_BASE + 0x000040B8,
         [((BUF_BASE,), {
             BUF_BASE + 0x4C: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 0x38: struct.pack("<I", 0),
             BUF_BASE + 0x100 + 0x0C: struct.pack("<I", 1),
             0x0000CB18: stub_log(0, 1),
             0x0000CB80: STUB_RET0,
             0x000098B4: stub_log(0, 2),
         }),
          ((BUF_BASE,), {
             BUF_BASE + 0x4C: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 0x38: struct.pack("<I", 3),
             BUF_BASE + 0x100 + 0x0C: struct.pack("<I", 1),
             0x0000CB18: stub_log(0, 1),
             0x0000CB80: STUB_RET0,
             0x000098B4: stub_log(0, 2),
         })],
         [(BUF_BASE + 0x100 + 0x38, 4), (BUF_BASE + 0x100 + 0x0C, 4), (CALL_LOG, 8), (CALL_LOG + 16, 4)]),
        ("serial_write_byte", ROM_BASE + 0x000081F4,
         [((1, 0), make_7fcc_ioctl_stub(0, status=-9)),
          ((1, 0x15), make_7fcc_ioctl_stub(0, status=-9)),
          ((1, 0x15), make_7fcc_ioctl_stub(DRV_OBJ, status=-9))],
         [(LOG_BUF3, 12)]),
        ("console_write_byte", ROM_BASE + 0x00008250,
         [((0,), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(0, status=5)}),
          ((0x15,), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(0, status=5)}),
          ((0x15,), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(DRV_OBJ, status=5)})],
         [(LOG_BUF3, 12)]),
        ("TCC_Task_Sleep", ROM_BASE + 0x0000AF04,
         [((25,), {
             0xA402FB98: struct.pack("<I", 0xA4030100),
             0x0000C8E0: STUB_RET0,
             0x0000CB18: STUB_RET0,
             0x0000CB80: STUB_RET0,
             0x0000AC8C: STUB_LOG_5, syms["TCC_Suspend_Task"]: STUB_LOG_5,
         })],
         [(CALL_LOG, 20)]),
        ("TCC_Suspend_Service", ROM_BASE + 0x0000AF4C,
         [((0xA4030200,), {
             0x0000C8E0: STUB_RET0,
             0x0000CB18: STUB_RET0,
             0x0000CB80: STUB_RET0,
             0x0000AC8C: STUB_LOG_5, syms["TCC_Suspend_Task"]: STUB_LOG_5,
         })],
         [(CALL_LOG, 20)]),
        ("TCC_Delete_HISR", ROM_BASE + 0x0000B478,
         [((NU_NODE0,), make_nu_del_mem(NU_NODE0)),
          ((NU_NODE1,), make_nu_del_mem(NU_NODE1))],
         [(0xA402FB94, 4), (0xA402F778, 4), (NU_NODE0, 16), (NU_NODE1, 16)]),
        ("thunk_console_write_byte", ROM_BASE + 0x0000F40C,
         [((21,), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(DRV_OBJ, status=5)}),
          ((0,), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(0, status=5)})],
         [(LOG_BUF3, 12)]),
        ("hex_str_to_u16", ROM_BASE + 0x00010BEC,
         [((BUF_BASE, 0), {BUF_BASE: b""}),
          ((BUF_BASE, 4), {BUF_BASE: b"1a2b"}),
          ((BUF_BASE, 4), {BUF_BASE: b"00FF"}),
          ((BUF_BASE, 5), {BUF_BASE: b"abcd1"})], []),
        ("mmu_unmap_ap0_sections", ROM_BASE + 0x00011060,
         [((), {0xA4034000: MMU_L1_AP1_WITH_ONE_AP0, 0x0000BBFC: STUB_BX_LR, 0x00011284: STUB_BX_LR})],
         [(0xA4034000, len(MMU_L1_AP1_WITH_ONE_AP0))]),
        ("log_if_enabled", ROM_BASE + 0x00011974,
         [((0, BUF_BASE + 0x80, 0x1234), {0xA402A72C: b"\x01", 0x00008644: STUB_LOG_VA}),
          ((BUF_BASE, BUF_BASE + 0x80, 0x1234), {BUF_BASE + 0x50: struct.pack("<I", 0), 0xA402A72C: b"\x01", 0x00008644: STUB_LOG_VA}),
          ((BUF_BASE, BUF_BASE + 0x80, 0x1234), {BUF_BASE + 0x50: struct.pack("<I", 1), 0xA402A72C: b"\x01", 0x00008644: STUB_LOG_VA})],
         [(CALL_LOG, 12)]),
        ("wdog_disable", ROM_BASE + 0x00013138,
         [((), make_drv3_env(0xA402A710, extra={
             0x90060008: struct.pack("<I", 3),
             0x9006000C: struct.pack("<I", 0),
             0x90060C00: struct.pack("<I", 1),
         }))],
         [(0x90060008, 4), (0x9006000C, 4), (0x90060C00, 4), (LOG_BUF3, 4), (LOG_BUF3 + 8, 4)]),
        ("dma_ch_irq_handler", ROM_BASE + 0x00016864,
         [((2,), {
             0xA402EE4C: struct.pack("<I", 0) * 12,
             0xBC000004: struct.pack("<I", 0x04),
             0xBC000008: struct.pack("<I", 0),
             0xBC00000C: struct.pack("<I", (1 << 2) | (1 << 18)),
             0xBC000010: struct.pack("<I", 0),
             0x0000CB18: STUB_RET0,
             0x0000CB80: STUB_RET0,
         }),
          ((2,), {
             DMA_CB_ADDR: DMA_CB_CODE,
             0xA402EE4C: struct.pack("<" + "I" * 12, 0, 0, DMA_CB_ADDR, 0, 0, 0, 0, 0, 0x7777, 0, 0, 0),
             0xBC000004: struct.pack("<I", 0x04),
             0xBC000008: struct.pack("<I", 0),
             0xBC00000C: struct.pack("<I", (1 << 2) | (1 << 18)),
             0xBC000010: struct.pack("<I", 0),
             0x0000CB18: STUB_RET0,
             0x0000CB80: STUB_RET0,
         })],
         [(0xA402EE4C, 48), (0xBC000008, 4), (0xBC000010, 4), (CALL_LOG, 8)]),
        ("RSA_eay_finish", ROM_BASE + 0x0001A8F8,
         [((BUF_BASE,), {BUF_BASE + 0x34: struct.pack("<III", 0, 0, 0), 0x0001D8F0: stub_log_add(0, 1), syms["BN_MONT_CTX_free"]: stub_log_add(0, 1)}),
          ((BUF_BASE,), {BUF_BASE + 0x34: struct.pack("<III", 0x1111, 0, 0x3333), 0x0001D8F0: stub_log_add(0, 1), syms["BN_MONT_CTX_free"]: stub_log_add(0, 1)}),
          ((BUF_BASE,), {BUF_BASE + 0x34: struct.pack("<III", 0x1111, 0x2222, 0x3333), 0x0001D8F0: stub_log_add(0, 1), syms["BN_MONT_CTX_free"]: stub_log_add(0, 1)})],
         [(CALL_LOG, 20)]),
    ]
    batch7_tests.extend([
        ("xmodem_send_nak", ROM_BASE + 0x0000F410, [((), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(DRV_OBJ, status=5)})], [(LOG_BUF3, 12)]),
        ("xmodem_send_ack", ROM_BASE + 0x0000F418, [((), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(DRV_OBJ, status=5)})], [(LOG_BUF3, 12)]),
        ("xmodem_send_can", ROM_BASE + 0x0000F420, [((), {0xA402A72C: b"\x01", **make_7fcc_ioctl_stub(DRV_OBJ, status=5)})], [(LOG_BUF3, 12)]),
    ])
    tests.extend(batch7_tests)

    # Custom ioctl stub for efuse_get_id: logs req.cmd at LOG_BUF3, fills out struct at req+0x10, returns 0.
    IOCTL_166C_CODE = struct.pack(
        "<15I",
        0xE59FC028,  # ldr r12, [pc, #0x28] -> LOG_BUF3 (word 12)
        0xE5912000,  # ldr r2, [r1, #0] (cmd)
        0xE58C2000,  # str r2, [r12, #0]
        0xE5912010,  # ldr r2, [r1, #0x10] (arg1 -> out struct)
        0xE59F301C,  # ldr r3, [pc, #0x1c] -> 0x11223344 (word 13)
        0xE5823000,  # str r3, [r2, #0]
        0xE59F3018,  # ldr r3, [pc, #0x18] -> 0x55667788 (word 14)
        0xE5823004,  # str r3, [r2, #4]
        0xE3A03099,  # mov r3, #0x99
        0xE5C23008,  # strb r3, [r2, #8]
        0xE3A00000,  # mov r0, #0
        0xE12FFF1E,  # bx lr
        LOG_BUF3,
        0x11223344,
        0x55667788,
    )
    # Tiny polling callback for poll_until_timeout: increments *(u32*)CALL_LOG, returns 0 twice then 7 (or always 0).
    POLL_CB_ADDR = BUF_BASE + 0xA00
    POLL_CB_3RD = struct.pack(
        "<10I",
        0xE59FC018,  # ldr r12, [pc, #0x18] -> CALL_LOG (word 8)
        0xE59C2000,  # ldr r2, [r12]
        0xE2822001,  # add r2, r2, #1
        0xE58C2000,  # str r2, [r12]
        0xE3520003,  # cmp r2, #3
        0x23A00007,  # movcs r0, #7
        0x33A00000,  # movcc r0, #0
        0xE12FFF1E,  # bx lr
        CALL_LOG,
        0,
    )
    # timer2_read_inv16 stub: increments *(u32*)(CALL_LOG+8) by 2 and returns it.
    TMR2_INC_CODE = struct.pack(
        "<6I",
        0xE59FC00C,  # ldr r12, [pc, #0xc] -> CALL_LOG + 8
        0xE59C0000,  # ldr r0, [r12]
        0xE2800002,  # add r0, r0, #2
        0xE58C0000,  # str r0, [r12]
        0xE12FFF1E,  # bx lr
        CALL_LOG + 8,
    )
    # BN_CTX_start stub: increments count at [r0+0x288] and sets hist[0]=0xABCD.
    PUSH_1C728_CODE = struct.pack(
        "<7I",
        0xE3A02001,  # mov r2, #1
        0xE5802288,  # str r2, [r0, #0x288]
        0xE59F2008,  # ldr r2, [pc, #0x8] -> 0xABCD (word 6)
        0xE580228C,  # str r2, [r0, #0x28c]
        0xE3A00000,  # mov r0, #0
        0xE12FFF1E,  # bx lr
        0x0000ABCD,
    )

    batch8_tests = [
        ("efuse_get_rev", ROM_BASE + 0x0000F8FC,
         [((), {**make_drv3_env(0xA402941C), STUB_IOCTL3: IOCTL_166C_CODE})], []),
        ("sha256_hw_read_digest", ROM_BASE + 0x000011AC,
         [((BUF_BASE,), {
             0xCC000060: struct.pack("<8I", 0x01020304, 0x11223344, 0x55667788, 0x99AABBCC,
                                            0xDDEEFF00, 0x12345678, 0x9ABCDEF0, 0xCAFEBABE),
         })],
         [(BUF_BASE, 32)]),
        ("efuse_get_id", ROM_BASE + 0x0000166C,
         [((BUF_BASE, BUF_BASE + 4, BUF_BASE + 8), {0xA402941C: struct.pack("<I", 0)}),
          ((BUF_BASE, BUF_BASE + 4, BUF_BASE + 8), {
              **make_drv3_env(0xA402941C),
              STUB_IOCTL3: IOCTL_166C_CODE,
          })],
         [(BUF_BASE, 9), (LOG_BUF3, 4)]),
        ("gpio_get_pin_number", ROM_BASE + 0x00002708,
         [((32,), make_drv3_env(0xA4029434)),
          ((2,), make_drv3_env(0xA4029434, status=0, arg0=0x55667788)),
          ((2,), make_drv3_env(0xA4029434, status=-5, arg0=0x55667788))],
         [(LOG_BUF3, 16)]),
        ("gpio_int_raw", ROM_BASE + 0x00002830,
         [((32,), make_drv3_env(0xA4029434)),
          ((1,), make_drv3_env(0xA4029434, status=0, arg0=0x11223344)),
          ((1,), make_drv3_env(0xA4029434, status=-4, arg0=0x11223344))],
         [(LOG_BUF3, 12)]),
        ("gpio_int_pending", ROM_BASE + 0x00002880,
         [((32,), make_drv3_env(0xA4029434)),
          ((1,), make_drv3_env(0xA4029434, status=0, arg0=0x11223355)),
          ((1,), make_drv3_env(0xA4029434, status=-4, arg0=0x11223355))],
         [(LOG_BUF3, 12)]),
        ("gpio_get_input", ROM_BASE + 0x000028CC,
         [((32,), make_drv3_env(0xA4029434)),
          ((1,), make_drv3_env(0xA4029434, status=0, arg0=0x11223366)),
          ((1,), make_drv3_env(0xA4029434, status=-4, arg0=0x11223366))],
         [(LOG_BUF3, 12)]),
        ("pmu_encode_clk_freq_code", ROM_BASE + 0x00006124,
         [((cfg,), {}) for cfg in (0x01010000, 0x03010001, 0x06010001, 0x0A010001)],
         []),
        ("pmu_wakeup_disable", ROM_BASE + 0x000063C4,
         [((BUF_BASE, a2), {
             BUF_BASE + 29 + a2: b"\x04",
             BUF_BASE + 62: struct.pack("<H", 0xABCD),
             0x90140004: struct.pack("<I", 0),
             0x90140008: struct.pack("<I", 0xFF),
             0xA402F704: struct.pack("<I", 0),
         }) for a2 in (5, 6, 7)],
         [(BUF_BASE + 60, 4), (0x90140004, 4), (0x90140008, 4)]),
        ("pmu_select_pll_idx", ROM_BASE + 0x00006584,
         [((BUF_BASE, 1), {
             0x0001FC50: stub_log(0, 2),
         })],
         [(BUF_BASE + 84, 1), (CALL_LOG, 12)]),
        ("uart_set_baud_divisor", ROM_BASE + 0x0000888C,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x8C: struct.pack("<I", d)})
          for d in (1, 65, 390)],
         [(BUF_BASE + 0x100 + 36, 8)]),
        ("sfc_reset", ROM_BASE + 0x00008CAC,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x210: struct.pack("<I", 0),
         })],
         [(BUF_BASE + 0x18, 4), (BUF_BASE + 0x200, 0x40)]),
        ("poll_until_timeout", ROM_BASE + 0x0000960C,
         [((POLL_CB_ADDR, 0xCAFE, 1000), {POLL_CB_ADDR: POLL_CB_3RD, 0x900D0024: struct.pack("<I", 0xFFFF)}),
          ((POLL_CB_ADDR, 0xCAFE, 100), {POLL_CB_ADDR: POLL_CB_3RD, 0x900D0024: struct.pack("<I", 0xFFFF)})],
         [(CALL_LOG, 8)]),
        ("ASN1_check_infinite_end", ROM_BASE + 0x00019088,
         [((BUF_BASE, 0), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x20)}),
          ((BUF_BASE, 1), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x20), BUF_BASE + 0x20: b"\x00\x00"}),
          ((BUF_BASE, 2), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x20), BUF_BASE + 0x20: b"\x00\x00"}),
          ((BUF_BASE, 2), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x20), BUF_BASE + 0x20: b"\x00\x01"}),
          ((BUF_BASE, 2), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x20), BUF_BASE + 0x20: b"\x01\x00"})],
         [(BUF_BASE, 4)]),
        ("ASN1_STRING_type_new", ROM_BASE + 0x00019304,
         [((0x12345678,), {0xA402FE40: struct.pack("<I", 0x1111), 0xA402FE44: struct.pack("<I", 0), 0x0000A360: STUB_RET1}),
          ((0x12345678,), {0xA402FE40: struct.pack("<I", 0x1111), 0xA402FE44: struct.pack("<I", 0),
                           0x0000A360: struct.pack("<4I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E) + struct.pack("<I", BUF_BASE),
                           BUF_BASE: b"\xFF" * 16})],
         [(BUF_BASE, 16), (0xA402FE44, 4)]),
        ("BN_num_bits_word", ROM_BASE + 0x00019EE8,
         [((x,), {}) for x in (0, 1, 0x80, 0x100, 0x10000, 0x80000000)], []),
        ("BN_get_word", ROM_BASE + 0x00019F68,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x20, 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x20, 1), BUF_BASE + 0x20: struct.pack("<I", 0x12345678)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<2I", BUF_BASE + 0x20, 2), BUF_BASE + 0x20: struct.pack("<2I", 0x11, 0x22)})],
         []),
        ("BN_CTX_get", ROM_BASE + 0x0001C74C,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<I", 5), BUF_BASE + 0x288: struct.pack("<I", 3), BUF_BASE + 0x2BC: struct.pack("<I", 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 32), BUF_BASE + 0x288: struct.pack("<I", 3), BUF_BASE + 0x2BC: struct.pack("<I", 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 5), BUF_BASE + 0x288: struct.pack("<I", 13), BUF_BASE + 0x2BC: struct.pack("<I", 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 5), BUF_BASE + 0x288: struct.pack("<I", 13), BUF_BASE + 0x2BC: struct.pack("<I", 7)})],
         [(BUF_BASE, 4), (BUF_BASE + 0x2BC, 4)]),
        ("BN_CTX_end", ROM_BASE + 0x0001C798,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 99), BUF_BASE + 0x288: struct.pack("<I", 0), BUF_BASE + 0x2BC: struct.pack("<I", 1)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 99), BUF_BASE + 0x288: struct.pack("<3I", 2, 0x1111, 0x5678), BUF_BASE + 0x2BC: struct.pack("<I", 1)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<I", 99), BUF_BASE + 0x288: struct.pack("<I", 14), BUF_BASE + 0x2BC: struct.pack("<I", 1)})],
         [(BUF_BASE, 4), (BUF_BASE + 0x288, 4), (BUF_BASE + 0x2BC, 4)]),
    ]
    tests.extend(batch8_tests)

    # Helper for 3-node circular list (next pointer at +4)
    cnode0, cnode1, cnode2 = BUF_BASE + 0x100, BUF_BASE + 0x110, BUF_BASE + 0x120
    circ_list_mem = {
        cnode0: struct.pack("<2I", cnode2, cnode1),
        cnode1: struct.pack("<2I", cnode0, cnode2),
        cnode2: struct.pack("<2I", cnode1, cnode0),
        0xA402FB98: struct.pack("<I", 0),
    }
    # Stub callback for drv_close_all init table entry
    INIT_CB_ADDR = BUF_BASE + 0xB00
    INIT_OBJ_ON = BUF_BASE + 0xB40
    INIT_OBJ_OFF = BUF_BASE + 0xB60
    init_tbl_mem = {
        0xA4028BA8: struct.pack("<13I", INIT_OBJ_ON, *([INIT_OBJ_OFF] * 12)),
        INIT_OBJ_ON: struct.pack("<4I", 0, INIT_CB_ADDR, 0, 1),
        INIT_OBJ_OFF: struct.pack("<4I", 0, INIT_CB_ADDR, 0, 0),
        INIT_CB_ADDR: stub_log_add(0, 1),
        0xBC000024: struct.pack("<I", 0xFF),
        0xA4028394: struct.pack("<I", BUF_BASE + 0x200),
        BUF_BASE + 0x200 + 12: struct.pack("<I", 11),
        0xA402FB98: struct.pack("<I", 0),
        0xA402F778: struct.pack("<I", 1),
        0xA402FB94: struct.pack("<I", BUF_BASE + 0xC00),
        BUF_BASE + 0xC00: struct.pack("<2I", BUF_BASE + 0xC00, BUF_BASE + 0xC00),
        0x0000B8D4: STUB_RET1,
        0x0000C8E0: STUB_BX_LR,
        0x0000CB18: STUB_BX_LR,
        0x0000CB80: STUB_BX_LR,
    }
    # Alloc stub for Dyn_Reallocate: writes BUF_BASE+0x200 to *r1 and returns 0.
    ALLOC_OK_200 = struct.pack(
        "<5I",
        0xE59F3008,  # ldr r3, [pc, #8] -> BUF_BASE + 0x200
        0xE5813000,  # str r3, [r1]
        0xE3A00000,  # mov r0, #0
        0xE12FFF1E,  # bx lr
        BUF_BASE + 0x200,
    )
    # Double helper for va_arg_double_abs
    def d2u64(x):
        return struct.pack("<d", x)

    batch9_tests = [
        ("gpio_restore_int_masks", ROM_BASE + 0x000017C8,
         [((BUF_BASE,), {
             0xA4029420: struct.pack("<5I", 0x11, 0x22, 0x33, 0x44, 0x55),
             BUF_BASE: b"\xAA" * 0x160,
         })],
         [(BUF_BASE, 0x160)]),
        ("gpio_set_output", ROM_BASE + 0x0000291C,
         [((32, 0x1234), make_drv3_env(0xA4029434)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=0)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=-7))],
         [(LOG_BUF3, 20)]),
        ("gpio_set_reg24", ROM_BASE + 0x00002968,
         [((32, 0x1234), make_drv3_env(0xA4029434)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=0))],
         [(LOG_BUF3, 20)]),
        ("gpio_set_sticky", ROM_BASE + 0x000029B4,
         [((32, 0x1234), make_drv3_env(0xA4029434)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=0))],
         [(LOG_BUF3, 20)]),
        ("gpio_set_invert", ROM_BASE + 0x000029FC,
         [((32, 0x1234), make_drv3_env(0xA4029434)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=0))],
         [(LOG_BUF3, 20)]),
        ("gpio_set_direction", ROM_BASE + 0x00002A48,
         [((32, 0x1234), make_drv3_env(0xA4029434)),
          ((3, 0x5678), make_drv3_env(0xA4029434, status=0))],
         [(LOG_BUF3, 20)]),
        ("nand_part_add_bad_blocks", ROM_BASE + 0x00005994,
         [((1, 2), {
             0xA402A6CC: struct.pack("<4I", 0, 0x1000, 0x2000, 0),
             0xA4027BA0: struct.pack("<4I", 0, 2, 0, 0),
             0xA4028364: struct.pack("<11I", 0, 0, 0, 8, 0, 4, 2, 0, 0, 0, 0),
             0x000126D0: STUB_RET0,
         }),
          ((1, 2), {
             0xA402A6CC: struct.pack("<4I", 0, 0x1000, 0x2000, 0),
             0xA4027BA0: struct.pack("<4I", 0, 3, 0, 0),
             0xA4028364: struct.pack("<11I", 0, 0, 0, 8, 0, 4, 2, 0, 0, 0, 0),
             # nand_raw_is_bad_block returns 1 if arg == 0x2000 else 0
             0x000126D0: struct.pack("<6I", 0xE3500A02, 0x03A00001, 0x13A00000, 0xE12FFF1E, 0, 0),
         })],
         [(0xA402A6CC, 16)]),
        ("pmu_install_sleep_code", ROM_BASE + 0x00006FC4,
         [((BUF_BASE, BUF_BASE + 64), {BUF_BASE: b"\x00" * 64, 0xA4028BDC: struct.pack("<I", 0x12345678)})],
         [(BUF_BASE, 64), (0xA4028BDC, 4)]),
        ("ptt_cmd_read_entry", ROM_BASE + 0x000078D0,
         [((BUF_BASE, BUF_BASE + 2, BUF_BASE + 4), {
             **make_drv3_env(0xA402A714),
             STUB_IOCTL3: struct.pack(
                 "<12I",
                 0xE59FC028, 0xE5912000, 0xE58C2000, 0xE5912010,
                 0xE59F301C, 0xE5823000, 0xE59F3018, 0xE5823004,
                 0xE3A03077, 0xE581300C, 0xE3A00000, 0xE12FFF1E,
             ) + struct.pack("<3I", LOG_BUF3, 0x22221111, 0xAABBCCDD),
         })],
         [(BUF_BASE, 8), (LOG_BUF3, 4)]),
        ("RingBuf_Init", ROM_BASE + 0x00007F70,
         [((BUF_BASE, 0, 10), {0xA402FB98: struct.pack("<I", 0)}),
          ((BUF_BASE, 10, 0), {0xA402FB98: struct.pack("<I", 0)}),
          ((BUF_BASE, 0x1111, 0x2222), {BUF_BASE: b"\xFF" * 28, 0xA402FB98: struct.pack("<I", 0)})],
         [(BUF_BASE, 28)]),
        ("uart_irq_dispatch", ROM_BASE + 0x000083A0,
         [((5,), {
             0xA4028394: struct.pack("<I", BUF_BASE),
             BUF_BASE: struct.pack("<4I", 0, 5, 12, 31),
             0xA402A738: b"\x01" + bytes(15) + struct.pack("<I", 1),
             0xA402A738 + 352: b"\x02" + bytes(15) + struct.pack("<I", 1),
             0xDC000014: struct.pack("<I", 0),
             0x0000CE90: stub_log(0, 1),
         }),
          ((12,), {
             0xA4028394: struct.pack("<I", BUF_BASE),
             BUF_BASE: struct.pack("<4I", 0, 5, 12, 31),
             0xA402A738: b"\x01" + bytes(15) + struct.pack("<I", 1),
             0xA402A738 + 352: b"\x02" + bytes(15) + struct.pack("<I", 0),
             0xDC000014: struct.pack("<I", 0),
             0x0000CE90: stub_log(0, 1),
         })],
         [(CALL_LOG, 4), (CALL_LOG + 16, 4), (0xDC000014, 4)]),
        ("sfc_wait_cmd_complete", ROM_BASE + 0x00008D9C,
         [((BUF_BASE, 5), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x120: struct.pack("<I", 0xFF),
             BUF_BASE + 0x124: struct.pack("<I", 0),
             0x900D0024: struct.pack("<I", 0xFFFF),
         }),
          ((BUF_BASE, 5), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x120: struct.pack("<I", 0xFF),
             BUF_BASE + 0x124: struct.pack("<I", 1),
             0x900D0024: struct.pack("<I", 0xFFFF),
         })],
         [(BUF_BASE + 0x120, 8)]),
        ("DMF_Memory_Pool_Pointers", ROM_BASE + 0x0000A770,
         [((BUF_BASE, 5), {**circ_list_mem, 0xA402F724: struct.pack("<I", 0)}),
          ((BUF_BASE, 0), {**circ_list_mem, 0xA402F724: struct.pack("<I", cnode0)}),
          ((BUF_BASE, 2), {**circ_list_mem, 0xA402F724: struct.pack("<I", cnode0)}),
          ((BUF_BASE, 5), {**circ_list_mem, 0xA402F724: struct.pack("<I", cnode0)})],
         [(BUF_BASE, 20)]),
        ("sdram_write_pattern", ROM_BASE + 0x0000EDC4,
         [((32641,), {0x10000000: b"\x00" * 520}),
          ((40000,), {0x10000000: b"\x00" * 520})],
         [(0x10000000, 520)]),
        ("tlv_match_model_id", ROM_BASE + 0x00010450,
         [((BUF_BASE,), {
             **make_drv3_env(0xA402A5C8, status=0, arg0=0x42),
             BUF_BASE + 100: struct.pack("<I", 3) + b"\x11\x00\x42\x00\x99\x00",
         }),
          ((BUF_BASE,), {
             **make_drv3_env(0xA402A5C8, status=0, arg0=0x77),
             BUF_BASE + 100: struct.pack("<I", 3) + b"\x11\x00\x42\x00\x99\x00",
         })],
         []),
        ("drv_close_all", ROM_BASE + 0x00011D90,
         [((), init_tbl_mem)],
         [(CALL_LOG + 16, 4), (0xA402FC20, 33), (0xBC000024, 4)]),
        ("nand_cmd_read_pages_raw", ROM_BASE + 0x00012134,
         [((0x11, 0x22, 0x33, BUF_BASE), {
             BUF_BASE: struct.pack("<H", 0xABCD),
             **make_drv3_env(0xA402EC10, status=9, arg0=0x55),
         })],
         [(BUF_BASE, 2), (LOG_BUF3, 12)]),
        ("nand_cmd_write_spare", ROM_BASE + 0x00012344,
         [((0x11, 0x22, 0x33, 0x4455), make_drv3_env(0xA402EC10, status=-3))],
         [(LOG_BUF3, 12)]),
        ("nand_cmd_read_spare", ROM_BASE + 0x00012390,
         [((0x11, 0x22, 0x33, 0x4455), make_drv3_env(0xA402EC10, status=4))],
         [(LOG_BUF3, 12)]),
        ("sfc_cmd_read_flash_status", ROM_BASE + 0x00012C84,
         [((1, 2, 3, 4, 0, BUF_BASE, 0x77), make_drv3_desc_env(0xA402EC18, status=5, arg0=0xBE))],
         [(BUF_BASE, 1), (BUF_BASE + 0x500, 16), (LOG_BUF3, 12)]),
        ("sfc_cmd_read_data", ROM_BASE + 0x00012CDC,
         [((1, 2, 3, 4, 0, 0xAA, 0xBB, 0xCC), make_drv3_desc_env(0xA402EC18, status=6))],
         [(BUF_BASE + 0x500, 16), (LOG_BUF3, 12)]),
        ("sfc_cmd_write_data", ROM_BASE + 0x00012D38,
         [((1, 2, 3, 4, 0, 0xAA, 0xBB, 0xCC), make_drv3_desc_env(0xA402EC18, status=7))],
         [(BUF_BASE + 0x500, 16), (LOG_BUF3, 12)]),
        ("sfc_cmd_start", ROM_BASE + 0x00012D90,
         [((1, 2, 3, 4, 0, 0xDD), make_drv3_desc_env(0xA402EC18, status=8))],
         [(BUF_BASE + 0x500, 16), (LOG_BUF3, 12)]),
        ("va_arg_double_abs", ROM_BASE + 0x00015BD4,
         [((BUF_BASE, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x14),
             BUF_BASE + 0x18: d2u64(3.25),
         }),
          ((BUF_BASE, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
             BUF_BASE + 0x10: d2u64(-7.5),
         }),
          ((BUF_BASE, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x10),
             BUF_BASE + 0x10: d2u64(0.0),
         })],
         [(BUF_BASE, 4), (BUF_BASE + 0x40, 8)]),
        ("IOF_Driver_Pointers", ROM_BASE + 0x00016CCC,
         [((BUF_BASE, 5), {**circ_list_mem, 0xA402FCC4: struct.pack("<I", 0)}),
          ((BUF_BASE, 0), {**circ_list_mem, 0xA402FCC4: struct.pack("<I", cnode0)}),
          ((BUF_BASE, 2), {**circ_list_mem, 0xA402FCC4: struct.pack("<I", cnode0)}),
          ((BUF_BASE, 5), {**circ_list_mem, 0xA402FCC4: struct.pack("<I", cnode0)})],
         [(BUF_BASE, 20)]),
        ("Dyn_Reallocate", ROM_BASE + 0x00017B34,
         [((0, 16), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200, 0x00009E48: STUB_RET0}),
          ((BUF_BASE + 0x20, 8), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET1, 0x00009E48: STUB_RET0}),
          ((BUF_BASE + 0x20, 8), {
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
              0x00009E48: stub_log(0, 1),
              BUF_BASE + 0x10: struct.pack("<I", BUF_BASE + 0x30),
              BUF_BASE + 0x20: b"0123456789ABCDEF",
              BUF_BASE + 0x200: b"\xFF" * 24,
          }),
          ((BUF_BASE + 0x20, 24), {
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
              0x00009E48: stub_log(0, 1),
              BUF_BASE + 0x10: struct.pack("<I", BUF_BASE + 0x2C),
              BUF_BASE + 0x20: b"ABCDEFGHijkl",
              BUF_BASE + 0x200: b"\xFF" * 24,
          })],
         [(BUF_BASE + 0x200, 24), (CALL_LOG, 4)]),
        ("RSA_padding_check_none", ROM_BASE + 0x0001B8B0,
         [((BUF_BASE, 8, BUF_BASE + 0x40, 10, 0x33), {BUF_BASE: b"\xAA" * 16, BUF_BASE + 0x40: b"0123456789"}),
          ((BUF_BASE, 8, BUF_BASE + 0x40, 3, 0x44), {BUF_BASE: b"\xAA" * 16, BUF_BASE + 0x40: b"XYZ"})],
         [(BUF_BASE, 16), (0xA402FE44, 4)]),
    ]
    tests.extend(batch9_tests)

    # Batch A (27 Wave 1 functions)
    sha_blk = bytes(range(64))
    batch_a_tests = [
        ("sha256_hw_process_block", ROM_BASE + 0x00001218,
         [((BUF_BASE,), {BUF_BASE: sha_blk + struct.pack("<BB", 0, 12), 0x0000C700: STUB_RET0}),
          ((BUF_BASE,), {BUF_BASE: sha_blk + struct.pack("<BB", 1, 7), 0x0000C700: STUB_RET0})],
         [(0xCC000000, 0x50), (BUF_BASE + 0x40, 2)]),
        ("sha256_update", ROM_BASE + 0x00001388,
         [((BUF_BASE, BUF_BASE + 0x100, 10), {
             BUF_BASE: b"\x00" * 0x48,
             BUF_BASE + 0x100: b"0123456789",
             **make_drv_env(drv_id=14, status=0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100, 5), {
             BUF_BASE: b"\xAA" * 62 + b"\x00\x00" + struct.pack("<BBHI", 0, 62, 0, 100),
             BUF_BASE + 0x100: b"ABCDE",
             **make_drv_env(drv_id=14, status=0),
          })],
         [(BUF_BASE, 0x48), (LOG_BUF, 4)]),
        ("sha256_final", ROM_BASE + 0x00001420,
         [((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200), {
             BUF_BASE: b"\x00" * 0x48,
             BUF_BASE + 0x200: struct.pack("<I", 16),
          }),
          ((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200), {
             BUF_BASE: b"abc" + b"\x00" * 61 + struct.pack("<BB", 0, 3) + b"\x00\x00" + struct.pack("<I", 3),
             BUF_BASE + 0x100: b"\xAA" * 32,
             BUF_BASE + 0x200: struct.pack("<I", 64),
             **make_drv_env(drv_id=14, status=0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200), {
             BUF_BASE: b"x" * 60 + b"\x00" * 4 + struct.pack("<BB", 0, 60) + b"\x00\x00" + struct.pack("<I", 60),
             BUF_BASE + 0x100: b"\xBB" * 32,
             BUF_BASE + 0x200: struct.pack("<I", 32),
             **make_drv_env(drv_id=14, status=0),
          })],
         [(BUF_BASE, 0x48), (BUF_BASE + 0x100, 32), (BUF_BASE + 0x200, 4), (LOG_BUF, 4)]),
        ("gpio_save_int_masks", ROM_BASE + 0x0000175C,
         [((BUF_BASE,), {
             BUF_BASE: bytes((i * 3) & 0xFF for i in range(0x160)),
             0xA4029420: b"\x00" * 20,
          })],
         [(0xA4029420, 20)]),
        ("gpio_init_hw", ROM_BASE + 0x00001A58,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<3I", 0, BUF_BASE + 0x100, 0),
             BUF_BASE + 0x100: b"\x11" * 0x160,
             0x00002C7C: STUB_RET0, syms["isrmgr_init"]: STUB_RET0,
          }),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<3I", 0, BUF_BASE + 0x100, INIT_CB_ADDR),
             BUF_BASE + 0x100: b"\x22" * 0x160,
             INIT_CB_ADDR: stub_log_add(0, 1),
             0x00002C7C: STUB_RET0, syms["isrmgr_init"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x100, 0x160), (CALL_LOG, 4)]),
        ("isrmgr_hisr_handler", ROM_BASE + 0x00002D98,
         [((), {
             **make_drv_env(drv_id=18, status=0, arg0=1),
             0xA4029438 + 8 + 8 * 3: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: stub_log_add(12, 1),
          })],
         [(VIC_BASE + 0x10, 4), (CALL_LOG, 16)]),
        ("sdram_replay_init_table", ROM_BASE + 0x00003B24,
         [((0,), {0xA402A618: struct.pack("<2I", 0, 0)}),
          ((1,), {
              0xA402A618: struct.pack("<2I", BUF_BASE + 0x100, 2),
              BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x200, 0x1234, BUF_BASE + 0x204, 0x5678),
              0x90120004: struct.pack("<I", 0),
          }),
          ((0,), {
              0xA402A618: struct.pack("<2I", BUF_BASE + 0x100, 1),
              BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x200, 0xABCD),
              0x90120004: struct.pack("<I", 0),
          })],
         [(0xA402A618, 8), (BUF_BASE + 0x200, 8), (0x90120004, 4)]),
        ("spi_nand_build_cmd", ROM_BASE + 0x000044D4,
         [((BUF_BASE, op, 0x12345678, 0x9ABCDEF0), {BUF_BASE: b"\xAA" * 20})
          for op in (0, 0x02, 0x04, 0x06, 0x0B, 0x0F, 0x10, 0x13, 0x1F, 0x32, 0x34, 0x6B, 0x84, 0xD8, 0xFF)],
         [(BUF_BASE, 20)]),
        ("nand_get_oob_wear_state", ROM_BASE + 0x00004B7C,
         [((0, 0x1234, BUF_BASE, 7), {
             0xA402A624: struct.pack("<I", 11),
             **make_drv_env(drv_id=16, status=0, arg0=0),
             0x0000D034: STUB_RET0,
             BUF_BASE: struct.pack("<I", 99),
          }),
          ((0, 0x1234, BUF_BASE, 7), {
             0xA402A624: struct.pack("<I", 11),
             **make_drv_env(drv_id=16, status=-1, arg0=0),
             0x0000D034: STUB_RET0,
             BUF_BASE: struct.pack("<I", 99),
          })],
         [(BUF_BASE, 4)]),
        ("nand_spare_scatter", ROM_BASE + 0x0000517C,
         [((BUF_BASE, 0, 10), {BUF_BASE: b"\xAA" * 64}),
          ((BUF_BASE, BUF_BASE + 0x100, 10), {
             0xA402A624 + 0x10: struct.pack("<I", 64),
             BUF_BASE: b"\x00" * 64,
             BUF_BASE + 0x100: b"0123456789ABCDEF",
          }),
          ((BUF_BASE, BUF_BASE + 0x100, 20), {
             0xA402A624 + 0x10: struct.pack("<I", 32),
             0xA402A624 + 0x24: struct.pack("<I", 8),
             BUF_BASE: b"\x00" * 64,
             BUF_BASE + 0x100: b"0123456789ABCDEFGHIJ",
          })],
         [(BUF_BASE, 64)]),
        ("nand_spare_gather", ROM_BASE + 0x00005310,
         [((BUF_BASE, 0, 10), {BUF_BASE + 0x100: b"\xAA" * 24}),
          ((BUF_BASE, BUF_BASE + 0x100, 10), {
             0xA402A624 + 0x10: struct.pack("<I", 64),
             BUF_BASE: bytes(range(64)),
             BUF_BASE + 0x100: b"\x00" * 24,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, 20), {
             0xA402A624 + 0x10: struct.pack("<I", 32),
             0xA402A624 + 0x24: struct.pack("<I", 8),
             BUF_BASE: bytes(range(64)),
             BUF_BASE + 0x100: b"\x00" * 24,
          })],
         [(BUF_BASE + 0x100, 24)]),
        ("nand_is_bad_block", ROM_BASE + 0x000055A4,
         [((0, 0x2000, 5), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<I", 64),
             **make_drv_env(drv_id=16, status=0, arg0=0),
             0x0000D034: STUB_RET0,
          }),
          ((0, 0x2000, 5), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<I", 64),
             **make_drv_env(drv_id=16, status=-1, arg0=0),
             0x0000D034: STUB_RET0,
          })],
         []),
        ("nand_part_locate_all", ROM_BASE + 0x00005A54,
         [((), {
             0x000126D0: STUB_RET0,
             0xA402EC14: struct.pack("<I", 1),
             0xA402A6CC: struct.pack("<I", 99),
             0xA402A6CC + 13 * 4: struct.pack("<I", 48),
             0xA4028364 + 0x0C: struct.pack("<I", 4),
             0xA4028364 + 0x14: struct.pack("<I", 16),
             0xA4028364 + 0x18: struct.pack("<I", 100),
          })],
         [(0xA402A6CC, 4), (0xA4027BA0 + 0x34, 4)]),
        ("pmu_get_clock_freq", ROM_BASE + 0x00005E54,
         [((sel,), {0x90140020: struct.pack("<I", 0x00200000),
                    0x90140030: struct.pack("<I", 0x08030001),
                    0x90140810: struct.pack("<I", 0x10)})
          for sel in (0, 1, 2, 3, 4, 5)] +
         [((1,), {0x90140030: struct.pack("<I", 0x08030000), 0x90140810: struct.pack("<I", 0)}),
          ((1,), {0x90140030: struct.pack("<I", 0x08030011), 0x90140810: struct.pack("<I", 0x10)})],
         []),
        ("pmu_wakeup_enable", ROM_BASE + 0x00006454,
         [((BUF_BASE, idx), {
             BUF_BASE + 29 + idx: bytes([18 + idx]),
             BUF_BASE + 60: struct.pack("<I", 0x00010005),
             0x90140814: struct.pack("<I", 0x02),
             0x90140008: struct.pack("<I", 0x00),
          }) for idx in (2, 6, 7)],
         [(BUF_BASE + 60, 4), (0x90140004, 4), (0x90140008, 4), (0x90140814, 4)]),
        ("pmu_step_clk_div", ROM_BASE + 0x000065B4,
         [((BUF_BASE, 1), {
             0x90140030: struct.pack("<I", 0x04030003),
             BUF_BASE + 80: struct.pack("<I", 0x08020103),
             0x0001FC48: stub_log(0, 1),
          }),
          ((BUF_BASE, 0), {
             0x90140030: struct.pack("<I", 0x08020103),
             BUF_BASE + 80: struct.pack("<I", 0x11223344),
             0x0001FC48: stub_log(0, 1),
          })],
         [(BUF_BASE + 80, 4), (CALL_LOG, 4)]),
        ("pmu_step_freq_down", ROM_BASE + 0x00006750,
         [((BUF_BASE,), {0x90140030: struct.pack("<I", 0x04030003), 0x0001FC48: stub_log_add(0, 1)}),
          ((BUF_BASE,), {
             0x90140030: struct.pack("<I", 0x0D020203),
             BUF_BASE + 80: struct.pack("<I", 0),
             0x0001FC48: stub_log_add(0, 1),
          })],
         [(BUF_BASE + 80, 4), (CALL_LOG, 4)]),
        ("pmu_step_freq_up", ROM_BASE + 0x000067E8,
         [((BUF_BASE,), {
             BUF_BASE + 80: struct.pack("<I", 0x0D020203),
             0x0001FC48: stub_log_add(0, 1),
          })],
         [(CALL_LOG, 4)]),
        ("TI_PMU_wakeupStatus", ROM_BASE + 0x000075B8,
         [((), make_drv_env(drv_id=15, arg0=5)),
          ((), make_drv_env(drv_id=15, arg0=0))],
         [(LOG_BUF, 4)]),
        ("Drv_Query_Max_Busy", ROM_BASE + 0x00011C28,
         [((), {
             0xA402FCC0: struct.pack("<I", 0),
          }),
          ((), {
             0xA402FCC0: struct.pack("<I", 1),
             0xA402FCC4: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x100, BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 28: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x100 + 36: struct.pack("<I", INIT_CB_ADDR),
             BUF_BASE + 0x200 + 0x5C: struct.pack("<I", 1),
             INIT_CB_ADDR: struct.pack("<4I", 0xE3A0302A, 0xE581300C, 0xE3A00000, 0xE12FFF1E),
          })],
         []),
        ("Drv_Broadcast_Request", ROM_BASE + 0x00011CB0,
         [((BUF_BASE, 0), {
             BUF_BASE: bytes(range(40)),
             0xA402FCC0: struct.pack("<I", 1),
             0xA402FCC4: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x100, BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 36: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: stub_log_add(0, 1),
          }),
          ((BUF_BASE, 1), {
             BUF_BASE: bytes(range(40)),
             0xA402FCC0: struct.pack("<I", 1),
             0xA402FCC4: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x100, BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 36: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: stub_log_add(0, 1),
          })],
         [(CALL_LOG, 4)]),
        ("nand_erase_good_blocks", ROM_BASE + 0x00011E90,
         [((0x1000, 0), {}),
          ((0x1000, 2), {
             **make_drv_env(drv_id=8, status=0, arg0=0),
             0xA402EC14: struct.pack("<I", 1),
             0xA4028364 + 0x0C: struct.pack("<I", 16),
             0xA4028364 + 0x10: struct.pack("<I", 4),
          })],
         []),
        ("nand_cmd_write_spare_user", ROM_BASE + 0x00012284,
         [((1, 2, 3, 4, BUF_BASE), {
             **make_drv_env(drv_id=8, status=0),
             BUF_BASE: struct.pack("<H", 0x1234),
          })],
         [(BUF_BASE, 2), (LOG_BUF, 4)]),
        ("nand_cmd_read_spare_user", ROM_BASE + 0x000122E4,
         [((1, 2, 3, 4, BUF_BASE), {
             **make_drv_env(drv_id=8, status=-3),
             BUF_BASE: struct.pack("<H", 0x5678),
          })],
         [(BUF_BASE, 2), (LOG_BUF, 4)]),
        ("nand_cmd_write_pages", ROM_BASE + 0x000123E0,
         [((1, 2, 3, 4, 5, BUF_BASE), {
             **make_drv_env(drv_id=8, status=0),
             BUF_BASE: struct.pack("<H", 0x9ABC),
          })],
         [(BUF_BASE, 2), (LOG_BUF, 4)]),
        ("nand_cmd_read_pages", ROM_BASE + 0x00012440,
         [((1, 2, 3, 4, 5, BUF_BASE), {
             **make_drv_env(drv_id=8, status=-5),
             BUF_BASE: struct.pack("<H", 0xDEF0),
          })],
         [(BUF_BASE, 2), (LOG_BUF, 4)]),
        ("nand_load_info", ROM_BASE + 0x000124D0,
         [((), {0xA402EC14: struct.pack("<I", 1), 0xA4028364: b"\xAA" * 44}),
          ((), {**make_drv_env(drv_id=8, status=0), 0xA402EC14: struct.pack("<I", 0), 0xA4028364: b"\xAA" * 44}),
          ((), {**make_drv_env(drv_id=8, status=-1), 0xA402EC14: struct.pack("<I", 0), 0xA4028364: b"\xAA" * 44})],
         [(0xA402EC14, 4), (0xA4028364, 44)]),
    ]
    tests.extend(batch_a_tests)

    # Batch B (35 Wave 1 functions)
    vt5_addr = BUF_BASE + 0x400
    vt5_fn = lambda tag: stub_log(tag, tag)
    vt5_obj = BUF_BASE + 0x300
    vt5_mem = {
        vt5_obj: struct.pack("<3I", 0, 0, vt5_addr),
        vt5_addr: struct.pack("<4I", INIT_CB_ADDR, INIT_CB_ADDR + 0x40, INIT_CB_ADDR + 0x80, INIT_CB_ADDR + 0xC0),
        INIT_CB_ADDR: vt5_fn(0x11),
        INIT_CB_ADDR + 0x40: vt5_fn(0x22),
        INIT_CB_ADDR + 0x80: vt5_fn(0x33),
        INIT_CB_ADDR + 0xC0: vt5_fn(0x44),
    }
    batch_b_tests = [
        ("RingBuf_Pop", ROM_BASE + 0x00007E7C,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<7I", 0, 0, BUF_BASE + 0x200, 8, 2, 2, 0),
             BUF_BASE + 0x100: b"\xAA",
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<7I", 0, 0, BUF_BASE + 0x200, 8, 7, 1, 2),
             BUF_BASE + 0x200: b"ABCDEFGH",
             BUF_BASE + 0x100: b"\xAA",
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 28), (BUF_BASE + 0x100, 1)]),
        ("RingBuf_Push", ROM_BASE + 0x00007EDC,
         [((BUF_BASE, 0x5A), {
             BUF_BASE: struct.pack("<7I", 0, 0, BUF_BASE + 0x200, 4, 0, 0, 4),
             BUF_BASE + 0x200: b"\x00" * 4,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE, 0x5A), {
             BUF_BASE: struct.pack("<7I", 0, 0, BUF_BASE + 0x200, 4, 0, 3, 2),
             BUF_BASE + 0x200: b"\x11\x22\x33\x44",
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 28), (BUF_BASE + 0x200, 4)]),
        ("serial_get_handle", ROM_BASE + 0x00007FCC,
         [((2,), {}),
          ((0,), {0xA402A730: struct.pack("<I", 0x1234)}),
          ((1,), {0xA402A734: struct.pack("<I", 0), 0xA4028BA8: struct.pack("<I", 0)})],
         [(0xA402A730, 8)]),
        ("uart_hw_configure", ROM_BASE + 0x00008A1C,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x84: struct.pack("<5I", 0x60, 0, 10, 0x08, 0x01),
             BUF_BASE + 0x200: b"\x00" * 0x40,
             0x0000C700: STUB_RET0,
          })],
         [(BUF_BASE + 0x200, 0x38)]),
        ("SMC_Create_Semaphore", ROM_BASE + 0x0000992C,
         [((BUF_BASE, BUF_BASE + 0x100, 3, 6), {
             BUF_BASE + 0x100: b"TESTSEM\x00",
             0xA402F710: struct.pack("<I", 0),
             0xA402F71C: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, 1, 11), {
             BUF_BASE + 0x100: b"SEM2000\x00",
             0xA402F710: struct.pack("<I", 0),
             0xA402F71C: struct.pack("<I", 2),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 40), (0xA402F71C, 4)]),
        ("TCC_Time_Slice", ROM_BASE + 0x0000A9C0,
         [((BUF_BASE,), {
             BUF_BASE + 24: bytes([1, 0, 1, 1]),
             BUF_BASE + 32: struct.pack("<I", 0),
             BUF_BASE + 64: struct.pack("<I", 7),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
             BUF_BASE + 24: bytes([0, 0, 1, 1]),
             BUF_BASE + 32: struct.pack("<I", 0),
             BUF_BASE + 64: struct.pack("<I", 9),
             BUF_BASE + 72: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 80: struct.pack("<I", BUF_BASE + 0x140),
             0xA402FC4C: struct.pack("<I", 1),
             0xA402F794 + 4: struct.pack("<I", 0xABCD),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000CB0C: stub_log(0, 1),
          })],
         [(BUF_BASE + 32, 4), (BUF_BASE + 0x140, 4)]),
        ("TCC_Create_HISR", ROM_BASE + 0x0000B518,
         [((BUF_BASE, BUF_BASE + 0x100, 0x1234, 5, BUF_BASE + 0x200, 512), {
             BUF_BASE + 0x100: b"MY_HISR\x00",
             0xA402FB94: struct.pack("<I", 0),
             0xA402F778: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000C7F4: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 72), (0xA402F778, 4)]),
        ("boot_stage_banner", ROM_BASE + 0x0000DF74, [((), {})], []),
        ("keypad_match_chord", ROM_BASE + 0x0000E2C8,
         [((BUF_BASE,), {BUF_BASE: bytes([0xFF, 0xFF]), 0xA402CC60: b"\x00" * 18}),
          ((BUF_BASE,), {BUF_BASE: bytes([0, 1, 0xFF, 0]), 0xA402CC60: struct.pack("<H", 2) + b"\x00" * 16}),
          ((BUF_BASE,), {BUF_BASE: bytes([0, 1, 0xFF, 0]), 0xA402CC60: struct.pack("<H", 3) + b"\x00" * 16})],
         []),
        ("keypad_hisr_handler", ROM_BASE + 0x0000E5CC,
         [((), {0x900E0008: struct.pack("<I", 0), 0x00013308: stub_log(0, 1)}),
          ((), {
             0x900E0008: struct.pack("<I", 1),
             0x900E0010: struct.pack("<9H", 1, 2, 3, 4, 5, 6, 7, 8, 9),
             0xA402CC60: b"\x00" * 0x80,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x00013308: stub_log(0, 2),
          })],
         [(0xA402CC60, 0x7C), (0x900E0008, 4), (VIC_BASE + 0x10, 4)]),
        ("sdram_addr_bus_test", ROM_BASE + 0x0000EC8C,
         [((1,), {}), ((0,), {})],
         []),
        ("sdram_verify_pattern", ROM_BASE + 0x0000EE20,
         [((0x8000,), {0x10000000: rom[0x21088:0x21088 + 514]}),
          ((0x8000,), {0x10000000: b"\xAA" * 514})],
         []),
        ("device_id_format_chip_hex", ROM_BASE + 0x0000F91C,
         [((BUF_BASE, 16), {}),
          ((BUF_BASE, 64), {
             BUF_BASE: b"\x00" * 20,
             **make_drv3_env(0xA402941C),
             STUB_IOCTL3: IOCTL_166C_CODE,
             0x900A0000: struct.pack("<I", 0x101),
             0xA402EC04: struct.pack("<I", 0),
          }),
          ((BUF_BASE, 64), {
             BUF_BASE: b"\x00" * 20,
             **make_drv3_env(0xA402941C),
             STUB_IOCTL3: IOCTL_166C_CODE,
             0x900A0000: struct.pack("<I", 0x202),
             0xA402EC04: struct.pack("<I", 0),
          })],
         [(BUF_BASE, 20)]),
        ("boot_build_date_str", ROM_BASE + 0x0000FB50, [((), {})], []),
        ("boot_get_version_str", ROM_BASE + 0x0000FC30,
         [((), {0xA4028320: b"\x00" * 16}),
          ((), {0xA4028320: b"9.9\x00" + b"\x00" * 12})],
         [(0xA4028320, 16)]),
        ("tlv_read_len", ROM_BASE + 0x0000FFD4,
         [((BUF_BASE,), {BUF_BASE: bytes([0x00, 0x05, 0, 0, 0, 0])}),
          ((BUF_BASE,), {BUF_BASE: bytes([0x00, 0x0D, 0xAB, 0, 0, 0])}),
          ((BUF_BASE,), {BUF_BASE: bytes([0x00, 0x0E, 0x12, 0x34, 0, 0])}),
          ((BUF_BASE,), {BUF_BASE: bytes([0x00, 0x0F, 0x12, 0x34, 0x56, 0x78])})],
         []),
        ("mmu_set_l1_section", ROM_BASE + 0x00011344,
         [((0x00200000, 0x12340C1E), {
             0xA4034008: struct.pack("<I", 0x56780C1E),
             0x0000C700: STUB_RET0, 0x0000BBFC: STUB_BX_LR, 0x00011284: STUB_BX_LR,
          })],
         [(0xA4034008, 4)]),
        ("u32_to_dec_str", ROM_BASE + 0x000117E4,
         [((v, BUF_BASE), {BUF_BASE: b"\xAA" * 16}) for v in (0, 1, 9, 10, 12345, 0xFFFFFFFF)],
         [(BUF_BASE, 16)]),
        ("log_u32_hex", ROM_BASE + 0x000118D8,
         [((0, 0xDEADBEEF), {0xA402EC00: struct.pack("<I", 0x12345), 0xA402A70C: struct.pack("<I", 0)})],
         []),
        ("wdog_sp805_init", ROM_BASE + 0x0001317C,
         [((1,), {
             0xA402EC48: struct.pack("<4I", 0, 0, 0, 0),
             0xA4028390: struct.pack("<I", 0x55),
             0xA402A708: struct.pack("<I", 0),
             0xA402ECE0 + 7 * 4: struct.pack("<I", 0),
          }),
          ((1,), {
             0xA402EC48: struct.pack("<4I", 0, 0, 0, 1),
             0xA4028390: struct.pack("<I", 0x55),
             **make_drv_env(drv_id=15, status=0, arg0=7),
             0xA402ECE0 + 7 * 4: struct.pack("<I", 0x99),
             0xA402ECE0 + 8 * 4: struct.pack("<I", 0x77),
             0x90060000: b"\x00" * 16,
             0x90060C00: struct.pack("<I", 0),
          })],
         [(0xA402EC48, 12), (0xA4028390, 4), (0x90060000, 12), (0x90060C00, 4)]),
        ("atoi_simple", ROM_BASE + 0x000152C8,
         [((BUF_BASE,), {BUF_BASE: s}) for s in (b"0\x00", b"  -42abc\x00", b"+12345\x00", b"\t\n99\x00", b"xyz\x00")],
         []),
        ("err_tbl_lookup_str", ROM_BASE + 0x00015F14,
         [((2, BUF_BASE), {
             0xA4028490: struct.pack("<9I", 1, 0, BUF_BASE + 0x100, 2, 0, BUF_BASE + 0x110, 0, 0, 0),
             BUF_BASE + 0x100: b"one\x00",
             BUF_BASE + 0x110: b"hello\x00",
             BUF_BASE: b"\xAA" * 16,
          }),
          ((9, BUF_BASE), {
             0xA4028490: struct.pack("<6I", 1, 0, BUF_BASE + 0x100, 0, 0, 0),
             BUF_BASE + 0x100: b"one\x00",
             BUF_BASE: b"\xAA" * 16,
          })],
         [(BUF_BASE, 16)]),
        ("IOC_Create_Driver", ROM_BASE + 0x00016C0C,
         [((BUF_BASE, BUF_BASE + 0x100, 0xABCD), {
             BUF_BASE + 0x100: b"MYDRV01\x00",
             0xA402FCC4: struct.pack("<I", 0),
             0xA402FCC0: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 40), (0xA402FCC0, 4)]),
        ("RLC_Release_Information", ROM_BASE + 0x000171F0, [((), {})], []),
        ("TMC_Stop_Timer", ROM_BASE + 0x00017240,
         [((BUF_BASE,), {
             0xA402FD50: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 4: struct.pack("<I", 10),
             BUF_BASE + 12: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 16: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 4: struct.pack("<I", 5),
             BUF_BASE + 0x100 + 12: struct.pack("<I", BUF_BASE),
             BUF_BASE + 0x100 + 16: struct.pack("<I", BUF_BASE),
          }),
          ((BUF_BASE,), {
             0xA402FD50: struct.pack("<I", BUF_BASE),
             BUF_BASE + 4: struct.pack("<I", 7),
             BUF_BASE + 12: struct.pack("<I", BUF_BASE),
             BUF_BASE + 16: struct.pack("<I", BUF_BASE),
             0x0000D088: STUB_BX_LR,
          })],
         [(BUF_BASE, 20), (BUF_BASE + 0x100, 20), (0xA402FD50, 4)]),
        ("ncs_sig_sign", ROM_BASE + 0x00017CAC,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE + 20: bytes([2])}),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<3I4H", 0, BUF_BASE + 0x100, BUF_BASE + 0x200, 0, 8, 8, 1),
             BUF_BASE + 20: bytes([0]),
             0xA40289C4 + 4: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: struct.pack("<3I", 0xE3A00055, 0xE59DC000, 0xE1CC00B0) + struct.pack("<I", 0xE12FFF1E),
             # write 0x0055 to *sp[0] (out_len) and return 0x55
          })],
         [(BUF_BASE + 12, 2)]),
        ("ncs_sig_verify", ROM_BASE + 0x00017D44,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE + 20: bytes([2])}),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<3I4H", BUF_BASE + 0x80, BUF_BASE + 0x100, BUF_BASE + 0x200, 4, 8, 8, 1),
             BUF_BASE + 20: bytes([1]),
             0xA40289C4 + 12 + 8: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: struct.pack("<2I", 0xE3A00042, 0xE12FFF1E),
          })],
         []),
        ("RSA_public_encrypt", ROM_BASE + 0x00018DE0, [((1, 2, 3, vt5_obj, 5), vt5_mem)], []),
        ("RSA_private_encrypt", ROM_BASE + 0x00018DFC, [((1, 2, 3, vt5_obj, 5), vt5_mem)], []),
        ("RSA_private_decrypt", ROM_BASE + 0x00018E18, [((1, 2, 3, vt5_obj, 5), vt5_mem)], []),
        ("RSA_public_decrypt", ROM_BASE + 0x00018E34, [((1, 2, 3, vt5_obj, 5), vt5_mem)], []),
        ("asn1_Finish", ROM_BASE + 0x00019218,
         [((BUF_BASE,), {BUF_BASE: struct.pack("<7i", 0, 0, 0, 32, 0, 0, 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<7i", 0, 0, 0, 32, 0, 0, 5)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<7i", 0, 0, 0, 33, 0, 0, -1)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<7i", 0, 0, 0, 33, 0, 0, 4), 0x00017AF0: STUB_RET0})],
         [(BUF_BASE, 28)]),
        ("ASN1_STRING_set", ROM_BASE + 0x00019548,
         [((BUF_BASE, 0, -1), {BUF_BASE: struct.pack("<3I", 0, 0, 0)}),
          ((BUF_BASE, BUF_BASE + 0x100, 3), {
             BUF_BASE: struct.pack("<3I", 10, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x100: b"xyz!",
             BUF_BASE + 0x200: b"\xAA" * 8,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, -1), {
             BUF_BASE: struct.pack("<3I", 0, 0, 0),
             BUF_BASE + 0x100: b"hi\x00",
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
          })],
         [(BUF_BASE, 12), (BUF_BASE + 0x200, 8)]),
        ("BN_bn2bin", ROM_BASE + 0x00019FAC,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 2),
             BUF_BASE + 0x200: struct.pack("<2I", 0x04030201, 0x00000605),
             BUF_BASE + 0x100: b"\xAA" * 8,
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 1),
             BUF_BASE + 0x200: struct.pack("<1I", 0),
             BUF_BASE + 0x100: b"\xAA" * 8,
          })],
         [(BUF_BASE + 0x100, 8)]),
        ("BN_ucmp", ROM_BASE + 0x0001A008,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 2),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x220, 2),
             BUF_BASE + 0x200: struct.pack("<2I", 1, 5),
             BUF_BASE + 0x220: struct.pack("<2I", 2, 5),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 2),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x220, 2),
             BUF_BASE + 0x200: struct.pack("<2I", 9, 5),
             BUF_BASE + 0x220: struct.pack("<2I", 9, 5),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 3),
             BUF_BASE + 0x100: struct.pack("<2I", BUF_BASE + 0x220, 2),
          })],
         []),
    ]
    tests.extend(batch_b_tests)

    # Batch C (24 Wave 1 functions)
    batch_c_tests = [
        ("sfc_start_cmd", ROM_BASE + 0x00008DFC,
         [((BUF_BASE, 0x11223344, 0x01020304, 0x55667788, 0x01000101, 0x02030102, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x200, 0, 0, INIT_CB_ADDR, 0, 0, 0),
             BUF_BASE + 0x200: b"\x00" * 0x40,
             INIT_CB_ADDR: stub_log(0, 7),
          })],
         [(BUF_BASE + 0x200, 0x30), (CALL_LOG, 20)]),
        ("TCC_Register_LISR", ROM_BASE + 0x0000A840,
         [((33, 0x1234, BUF_BASE), {0x0000C8E0: STUB_BX_LR}),
          ((5, 0x1234, BUF_BASE), {
              0xA402FC20: b"\x00" * 33, 0xA402FB9C: b"\x00" * 136,
              0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
              0x0000B8D4: STUB_RET1,
          }),
          ((5, 0x5678, BUF_BASE), {
              0xA402FC20: b"\x00" * 5 + b"\x02" + b"\x00" * 27,
              0xA402FB9C + 8: struct.pack("<I", 0xABCD),
              0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((5, 0, BUF_BASE), {
              0xA402FC20: b"\x00" * 5 + b"\x02" + b"\x00" * 27,
              0xA402FB9C + 8: struct.pack("<I", 0xABCD),
              0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((5, 0, BUF_BASE), {
              0xA402FC20: b"\x00" * 33,
              0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE, 4), (0xA402FC20, 33), (0xA402FB9C, 16)]),
        ("decomp_write_halfwords", ROM_BASE + 0x0000EF94,
         [((BUF_BASE,), {
             BUF_BASE + 8: struct.pack("<4H", 0x1111, 0x2222, 0x3333, 0x4444),
             BUF_BASE + 136: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 154: struct.pack("<HI", 18, 0x0002ABCD),
             BUF_BASE + 0x200: b"\x00" * 16,
          }),
          ((BUF_BASE,), {
             BUF_BASE + 8: struct.pack("<64H", *range(64)),
             BUF_BASE + 136: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 154: struct.pack("<HI", 10, 0x00000055),
             BUF_BASE + 0x200: b"\x00" * 16,
          })],
         [(BUF_BASE + 136, 4), (BUF_BASE + 154, 6), (BUF_BASE + 0x200, 16)]),
        ("decomp_feed_header", ROM_BASE + 0x0000F048,
         [((BUF_BASE, 0xAB), {BUF_BASE: b"\x00" * 160}),
          ((BUF_BASE, 0xCD), {BUF_BASE + 144: struct.pack("<IIH", 1, 1, 2), BUF_BASE + 12: struct.pack("<H", 0x12)}),
          ((BUF_BASE, 0xEF), {BUF_BASE + 144: struct.pack("<IIH", 1, 1, 63), BUF_BASE + 134: struct.pack("<H", 0x34)})],
         [(BUF_BASE, 160)]),
        ("boot_reboot_or_poweroff", ROM_BASE + 0x0000F2C4,
         [((2, 0), {
             **make_drv_env(drv_id=15, status=0),
             0x900A0000: struct.pack("<I", 0x101), 0xA402EC04: struct.pack("<I", 0),
             0x0000D3C4: STUB_BX_LR, 0x0000AF04: STUB_BX_LR, 0x0000C700: STUB_RET0,
          }),
          ((2, 0), {
             **make_drv_env(drv_id=15, status=0),
             0x900A0000: struct.pack("<I", 0x202), 0xA402EC04: struct.pack("<I", 0),
             0x0000D3C4: STUB_BX_LR, 0x0000AF04: STUB_BX_LR, 0x0000C700: STUB_RET0,
          })],
         [(0xA4012EB0 + 52, 2), (0xA403F600 + 52, 2), (LOG_BUF, 4)]),
        ("console_read_byte_timeout", ROM_BASE + 0x0000F43C,
         [((BUF_BASE, 1), {0xA402D4E4: struct.pack("<HHB", 0, 1, 0x5A), BUF_BASE: b"\x00"}),
          ((BUF_BASE, 0), {0xA402D4E4: struct.pack("<HH", 2, 2), 0x0000D034: STUB_RET0})],
         [(BUF_BASE, 1), (0xA402D4E4, 4)]),
        ("Drv_Common_Ioctl", ROM_BASE + 0x000113E8,
         [((0, BUF_BASE), {BUF_BASE: struct.pack("<4I", 2, 0, 0, 0)})] +
         [((BUF_BASE + 0x100, BUF_BASE), {
              BUF_BASE: struct.pack("<4I", cmd, 0, 0, 0),
              BUF_BASE + 0x100 + 28: struct.pack("<I", BUF_BASE + 0x200),
              BUF_BASE + 0x200 + 0x74: struct.pack("<I", 1),
              BUF_BASE + 0x200 + 0x84: struct.pack("<I", BUF_BASE + 0x1000),
              BUF_BASE + 0x1000 + 0xFE0: struct.pack("<8I", 1, 2, 3, 4, 5, 6, 7, 8),
          }) for cmd in (1, 2, 3, 110, 111, 120, 121, 99)],
         [(BUF_BASE, 16), (BUF_BASE + 0x200, 0x90)]),
        ("pool_check_range_min", ROM_BASE + 0x0001389C,
         [((0x100, 5), {0xA402ED80: struct.pack("<I", 0)}),
          ((0x150, 5), {
              0xA402ED80: struct.pack("<2I", 2, 0) +
                          struct.pack("<5I", 0x100, 0x200, 0, 10, 0) +
                          struct.pack("<5I", 0x300, 0x400, 0, 3, 0),
          }),
          ((0x350, 5), {
              0xA402ED80: struct.pack("<2I", 2, 0) +
                          struct.pack("<5I", 0x100, 0x200, 0, 10, 0) +
                          struct.pack("<5I", 0x300, 0x400, 0, 3, 0),
          }),
          ((0x900, 5), {
              0xA402ED80: struct.pack("<2I", 2, 0) +
                          struct.pack("<5I", 0x100, 0x200, 0, 10, 0) +
                          struct.pack("<5I", 0x300, 0x400, 0, 3, 0),
          })],
         []),
        ("ASN1_put_object", ROM_BASE + 0x000190CC,
         [((BUF_BASE, con, ln, tag, cls), {BUF_BASE: struct.pack("<I", BUF_BASE + 0x100), BUF_BASE + 0x100: b"\x00" * 16})
          for con, ln, tag, cls in ((0, 5, 2, 0), (1, 200, 16, 0), (2, 0, 31, 0x80), (0, 0x12345, 0x4567, 0xC0))],
         [(BUF_BASE, 4), (BUF_BASE + 0x100, 16)]),
        ("ASN1_get_object", ROM_BASE + 0x00019368,
         [((BUF_BASE, BUF_BASE + 0x10, BUF_BASE + 0x14, BUF_BASE + 0x18, len(raw)), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: raw,
             BUF_BASE + 0x10: b"\x00" * 12,
             0x0001A81C: STUB_BX_LR,
          }) for raw in (bytes([0x02, 0x03, 1, 2, 3]), bytes([0x30, 0x80, 0, 0]),
                         bytes([0x9F, 0x81, 0x02, 0x82, 0x01, 0x00]), bytes([0x02]))],
         [(BUF_BASE, 4), (BUF_BASE + 0x10, 12)]),
        ("ASN1_INTEGER_set", ROM_BASE + 0x000197DC,
         [((BUF_BASE, v), {
             BUF_BASE: struct.pack("<3I", 8, 0, BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"\xAA" * 8,
          }) for v in (0, 42, -300, 0x123456)],
         [(BUF_BASE, 12), (BUF_BASE + 0x100, 8)]),
        ("BN_cmp", ROM_BASE + 0x0001A068,
         [((0, 0), {}), ((BUF_BASE, 0), {}), ((0, BUF_BASE), {}),
          ((BUF_BASE, BUF_BASE + 0x100), {
              BUF_BASE: struct.pack("<4I", BUF_BASE + 0x200, 2, 0, 0),
              BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x220, 2, 0, 1),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
              BUF_BASE: struct.pack("<4I", BUF_BASE + 0x200, 2, 0, 1),
              BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x220, 2, 0, 1),
              BUF_BASE + 0x200: struct.pack("<2I", 1, 9),
              BUF_BASE + 0x220: struct.pack("<2I", 2, 9),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
              BUF_BASE: struct.pack("<4I", BUF_BASE + 0x200, 2, 0, 0),
              BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x220, 2, 0, 0),
              BUF_BASE + 0x200: struct.pack("<2I", 5, 5),
              BUF_BASE + 0x220: struct.pack("<2I", 5, 5),
          })],
         []),
        ("RSA_padding_check_SSLv23", ROM_BASE + 0x0001B5B8,
         [((BUF_BASE, 16, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE: b"\x00" * 16,
             BUF_BASE + 0x100: bytes([2]) + b"\x11" * 8 + bytes([0]) + b"HELLO",
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE: b"\x00" * 16,
             BUF_BASE + 0x100: bytes([2]) + b"\x03" * 8 + bytes([0]) + b"HELLO",
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100, 5, 6), {BUF_BASE + 0x100: b"12345"})],
         [(BUF_BASE, 16)]),
        ("RSA_padding_check_PKCS1_type_2", ROM_BASE + 0x0001B660,
         [((BUF_BASE, 16, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE: b"\x00" * 16,
             BUF_BASE + 0x100: bytes([2]) + b"\xAA" * 9 + bytes([0]) + b"TEST",
          }),
          ((BUF_BASE, 2, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE + 0x100: bytes([2]) + b"\xAA" * 9 + bytes([0]) + b"TEST",
          })],
         [(BUF_BASE, 16)]),
        ("RSA_padding_check_PKCS1_type_1", ROM_BASE + 0x0001B6E0,
         [((BUF_BASE, 16, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE: b"\x00" * 16,
             BUF_BASE + 0x100: bytes([1]) + b"\xFF" * 9 + bytes([0]) + b"SIGN",
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100, 15, 16), {
             BUF_BASE + 0x100: bytes([1]) + b"\xFF" * 4 + b"\x01" + b"\x00" + b"SIGN",
          })],
         [(BUF_BASE, 16)]),
        ("RSA_padding_add_PKCS1_type_2", ROM_BASE + 0x0001B798,
         [((BUF_BASE, 16, BUF_BASE + 0x100, 4), {
             BUF_BASE: b"\x00" * 16, BUF_BASE + 0x100: b"DATA",
          }),
          ((BUF_BASE, 12, BUF_BASE + 0x100, 4), {BUF_BASE + 0x100: b"DATA"})],
         [(BUF_BASE, 16)]),
        ("RSA_padding_add_PKCS1_type_1", ROM_BASE + 0x0001B844,
         [((BUF_BASE, 16, BUF_BASE + 0x100, 4), {BUF_BASE: b"\x00" * 16, BUF_BASE + 0x100: b"DATA"}),
          ((BUF_BASE, 12, BUF_BASE + 0x100, 4), {BUF_BASE + 0x100: b"DATA"})],
         [(BUF_BASE, 16)]),
        ("MGF1", ROM_BASE + 0x0001B908,
         [((BUF_BASE, 25, BUF_BASE + 0x100, 8), {BUF_BASE: b"\xAA" * 32, BUF_BASE + 0x100: b"SEED1234"})],
         [(BUF_BASE, 32)]),
        ("bn_mul_add_words", ROM_BASE + 0x0001C108,
         [((BUF_BASE, BUF_BASE + 0x100, n, w), {
             BUF_BASE: struct.pack("<6I", 1, 2, 0xFFFFFFFF, 4, 5, 6),
             BUF_BASE + 0x100: struct.pack("<6I", 0x12345678, 0x9ABCDEF0, 0xFFFFFFFF, 1, 2, 3),
          }) for n, w in ((0, 7), (1, 0x12345678), (2, 0xFFFFFFFF), (3, 0x80000001), (6, 0xCAFEBABE))],
         [(BUF_BASE, 24)]),
        ("bn_mul_words", ROM_BASE + 0x0001C2A4,
         [((BUF_BASE, BUF_BASE + 0x100, n, w), {
             BUF_BASE: b"\x00" * 24,
             BUF_BASE + 0x100: struct.pack("<6I", 0x12345678, 0x9ABCDEF0, 0xFFFFFFFF, 1, 2, 3),
          }) for n, w in ((0, 7), (1, 0x12345678), (2, 0xFFFFFFFF), (3, 0x80000001), (6, 0xCAFEBABE))],
         [(BUF_BASE, 24)]),
        ("bn_sqr_words", ROM_BASE + 0x0001C414,
         [((BUF_BASE, BUF_BASE + 0x100, n), {
             BUF_BASE: b"\x00" * 48,
             BUF_BASE + 0x100: struct.pack("<6I", 0x12345678, 0x9ABCDEF0, 0xFFFFFFFF, 1, 2, 3),
          }) for n in (0, 1, 2, 5)],
         [(BUF_BASE, 48)]),
        ("bn_add_words", ROM_BASE + 0x0001C528,
         [((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200, n), {
             BUF_BASE: b"\x00" * 24,
             BUF_BASE + 0x100: struct.pack("<6I", 0xFFFFFFFF, 0xFFFFFFFF, 1, 2, 0x80000000, 4),
             BUF_BASE + 0x200: struct.pack("<6I", 1, 0xFFFFFFFF, 2, 3, 0x80000000, 5),
          }) for n in (0, 1, 2, 6)],
         [(BUF_BASE, 24)]),
        ("bn_div_words", ROM_BASE + 0x0001C618,
         [((h, l, d), {}) for h, l, d in (
             (0, 0, 0), (0, 100, 7), (1, 0, 3), (0x1234, 0x56789ABC, 0x80001234),
             (0x7FFFFFFF, 0xFFFFFFFF, 0x80000000), (0x12345678, 0x9ABCDEF0, 0x10001),
         )],
         []),
        ("TCI_Initialize", ROM_BASE + 0x0001EEF0,
         [((), {
             0xA402F794: b"\xFF" * 0x400,
             0xA402FC4C: struct.pack("<I", 0x11),
             0xA402FB9C: b"\xAA" * 132,
             0xA402FC20: b"\x55" * 33,
          })],
         [(0xA402F794, 0x400), (0xA402FC4C, 4), (0xA402FB9C, 132), (0xA402FC20, 33)]),
    ]
    tests.extend(batch_c_tests)

    # Batch D (39 Wave 2 functions)
    drv7_mem = {0xA402A730: struct.pack("<I", DRV_OBJ), 0xA402A734: struct.pack("<I", DRV_OBJ), **make_drv_env(drv_id=7, status=0)}
    drv7_ctx_mem = {
        0xA402A730: struct.pack("<I", BUF_BASE + 0x200),
        BUF_BASE + 0x200: struct.pack("<2I", INIT_CB_ADDR, INIT_CB_ADDR + 0x40),
        BUF_BASE + 0x200 + 20: struct.pack("<2I", 0x11, 0x22),
        BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
        BUF_BASE + 0x300 + 124: bytes(range(32)),
        INIT_CB_ADDR: STUB_RET0,
        INIT_CB_ADDR + 0x40: STUB_RET0,
    }
    batch_d_tests = [
        ("sha256_hash_chunked", ROM_BASE + 0x00001574,
         [((BUF_BASE, 10, BUF_BASE + 0x100, 32), {
             BUF_BASE: b"0123456789", BUF_BASE + 0x100: b"\x00" * 32,
             0xA402EC00: struct.pack("<I", 0xCAFE), **make_drv_env(drv_id=14, status=0),
          })],
         [(BUF_BASE + 0x100, 32)]),
        ("sha256_hash", ROM_BASE + 0x00003240,
         [((BUF_BASE, 6, BUF_BASE + 0x100, BUF_BASE + 0x140), {
             BUF_BASE: b"abcdef", BUF_BASE + 0x100: b"\x00" * 32,
             BUF_BASE + 0x140: struct.pack("<I", 32),
             0xA402EC00: struct.pack("<I", 0xBEEF), **make_drv_env(drv_id=14, status=0),
          })],
         [(BUF_BASE + 0x100, 32), (BUF_BASE + 0x140, 4)]),
        ("spi_nand_read_status_ecc", ROM_BASE + 0x0000463C,
         [((), make_drv_env(drv_id=16, status=0, arg0=0x00)),
          ((), make_drv_env(drv_id=16, status=-1, arg0=0x00))],
         []),
        ("spi_nand_unlock_blocks", ROM_BASE + 0x000046B0,
         [((), make_drv_env(drv_id=16, status=0, arg0=0))],
         []),
        ("spi_nand_wait_ready", ROM_BASE + 0x0000476C,
         [((10,), {**make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0}),
          ((10,), {**make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0})],
         []),
        ("nand_print_bad_blocks", ROM_BASE + 0x00005634,
         [((0,), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<3I", 64, 2, 0),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0,
          }),
          ((0,), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<3I", 64, 2, 0),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0, 0xA402EC00: struct.pack("<I", 0x111),
          })],
         []),
        ("nand_part_drv_ioctl", ROM_BASE + 0x00005B3C,
         [((0, BUF_BASE), {
             BUF_BASE: struct.pack("<8I", cmd, 0, 99, 2, 0, 0, 0, 0x55),
             0xA402A6CC: struct.pack("<4I", 1, 2, 3, 4),
             0xA4027BA0: struct.pack("<4I", 10, 20, 30, 40),
             0xA402EC14: struct.pack("<I", 1),
             0xA4028364 + 0x0C: struct.pack("<I", 4),
             0xA4028364 + 0x14: struct.pack("<I", 16),
             0xA4028364 + 0x18: struct.pack("<I", 100),
          }) for cmd in (100, 7, 0x3E9, 0x3EA, 0x3EB, 0x3ED, 0x3EF, 999)],
         [(BUF_BASE, 16), (0xA4027BA0, 16)]),
        ("pmu_transition_band", ROM_BASE + 0x00006630,
         [((BUF_BASE, 3), {
             BUF_BASE + 80: struct.pack("<I", 0x08020103),
             BUF_BASE + 84: bytes([6, 2]),
             0x0001FC50: STUB_RET0,
          }),
          ((BUF_BASE, 2), {
             BUF_BASE + 80: struct.pack("<I", 0x08020103),
             BUF_BASE + 84: bytes([2, 2]),
          })],
         [(BUF_BASE + 80, 6)]),
        ("pmu_enter_sleep_mode", ROM_BASE + 0x0000687C,
         [((BUF_BASE, mode), {
             BUF_BASE + 84: bytes([6]),
             0x0001FC60: stub_log(0, 1),
             0x0001FC58: stub_log(0, 2),
          }) for mode in (0, 9, 10, 11)],
         [(CALL_LOG, 20)]),
        ("serial_set_config", ROM_BASE + 0x00008018,
         [((2, BUF_BASE), {}),
          ((0, 0), drv7_ctx_mem),
          ((0, BUF_BASE), {**drv7_ctx_mem, BUF_BASE: b"\xAA" * 32,
                           **make_drv_env(drv_id=7, status=0)})],
         [(BUF_BASE + 0x300 + 124, 32), (0xA4028360, 4)]),
        ("serial_get_config", ROM_BASE + 0x0000809C,
         [((2, BUF_BASE), {}),
          ((0, BUF_BASE), {**drv7_ctx_mem, BUF_BASE: b"\x00" * 32})],
         [(BUF_BASE, 32)]),
        ("serial_has_data", ROM_BASE + 0x00008138, [((0,), drv7_mem), ((2,), {})], []),
        ("serial_read_byte", ROM_BASE + 0x00008194, [((0, 0), {}), ((2, BUF_BASE), {}), ((0, BUF_BASE), drv7_mem)], []),
        ("serial_write_str", ROM_BASE + 0x00008264,
         [((0, 0), {}), ((0, BUF_BASE), {BUF_BASE: b"\x00"}),
          ((0, BUF_BASE), {BUF_BASE: b"abc\x00", **drv7_mem})], []),
        ("serial_write_buf", ROM_BASE + 0x000082D8,
         [((0, 0, 5), {}), ((0, BUF_BASE, 0), {BUF_BASE: b"x"}),
          ((0, BUF_BASE, 3), {BUF_BASE: b"xyz", **drv7_mem})], []),
        ("uart_rx_drain_fifo", ROM_BASE + 0x00008404,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0x10),  # empty
          })],
         [(BUF_BASE + 0x30, 16)]),
        ("uart_tx_pump_fifo", ROM_BASE + 0x0000848C,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0x20),  # TX full
             0x0000C700: STUB_RET0,
          }),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0x00),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 8, 0, 0, 0),
             0x0000C700: STUB_RET0, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x60, 28)]),
        ("uart_init", ROM_BASE + 0x0000883C,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x84: struct.pack("<5I", 0x60, 0, 10, 0x08, 0x01),
             BUF_BASE + 0x200: b"\x00" * 0x40,
             0xA402F710: struct.pack("<I", 0), 0xA402F71C: struct.pack("<I", 0),
             0x0000C700: STUB_RET0, 0x0000C8E0: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             **vic_map_mem(4, 6),
          })],
         [(BUF_BASE + 8, 40), (BUF_BASE + 0x200, 0x38)]),
        ("uart_tx_enqueue_byte", ROM_BASE + 0x00008960,
         [((BUF_BASE, 0x41), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0x00),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 8, 0, 0, 0),
             BUF_BASE + 0x300: b"\x00" * 8,
             0x0000C700: STUB_RET0, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x60, 28), (BUF_BASE + 0x200, 4)]),
        ("sfc_read_flash_status", ROM_BASE + 0x00008F50,
         [((BUF_BASE, 1, 0x01020304, 2, 0x01000101, 0x02030102, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x200, 0, 0, INIT_CB_ADDR, 0, 0, 0),
             BUF_BASE + 0x200: b"\x00" * 0x28 + struct.pack("<I", 0x123456AB) + b"\x00" * 0x14,
             INIT_CB_ADDR: STUB_RET0,
          })],
         [(BUF_BASE + 0x200, 0x30)]),
        ("boot_decompress_image", ROM_BASE + 0x0000E7C0,
         [((BUF_BASE, 0, 100, 0), {
             BUF_BASE: struct.pack("<9I", 0, 0, BUF_BASE + 0x200, 260, 0, 0, 0, 0, BUF_BASE + 0x400),
             BUF_BASE + 0x200: bytes(i & 0xFF for i in range(260)),
             BUF_BASE + 0x400: b"\x00" * 512,
             0xA402D4DC: struct.pack("<2I", 0, 0),
          })],
         [(BUF_BASE + 16, 4), (0xA402D4DC, 8), (BUF_BASE + 0x400, 64)]),
        ("boot_get_version_u32", ROM_BASE + 0x0000FD64, [((), {})], []),
        ("boot_print_banner_info", ROM_BASE + 0x0000FE58,
         [((), {0xA402A72C: bytes([0]), 0xA4028320: b"\x00" * 16})],
         [(0xA4028320, 16)]),
        ("crypto_verify_sig", ROM_BASE + 0x0000FF44,
         [((BUF_BASE, 8, BUF_BASE + 0x100, 4, BUF_BASE + 0x200, 8), {
             0xA40289C4 + 12 + 8: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: STUB_RET0,
          })],
         []),
        ("tlv_next_entry", ROM_BASE + 0x00010108,
         [((BUF_BASE, 32), {BUF_BASE: bytes([0xFF, 0xF0, 0, 0])}),
          ((BUF_BASE, 32), {BUF_BASE: bytes([0x80, 0x00, 0, 0])}),
          ((BUF_BASE, 32), {BUF_BASE: bytes([0x00, 0x0D, 0x05, 0, 0, 0, 0, 0])})],
         []),
        ("tlv_read_uint", ROM_BASE + 0x00010250,
         [((0, BUF_BASE), {}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE: bytes([0x00, 0x0D, 1, 0xAB]), BUF_BASE + 0x100: b"\x00" * 4}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE: bytes([0x00, 0x0D, 2, 0x34, 0x12]), BUF_BASE + 0x100: b"\x00" * 4}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE: bytes([0x00, 0x0D, 4, 1, 2, 3, 4]), BUF_BASE + 0x100: b"\x00" * 4})],
         [(BUF_BASE + 0x100, 4)]),
        ("ascii_parse_uint_bounded", ROM_BASE + 0x0001072C,
         [((BUF_BASE, 4), {BUF_BASE: b"1234", 0xA402EC00: struct.pack("<I", 0x55)}),
          ((BUF_BASE, 120), {0xA402EC00: struct.pack("<I", 0x55)})],
         []),
        ("log_u32_dec", ROM_BASE + 0x00011888,
         [((0, 123456), {0xA402EC00: struct.pack("<I", 0x55), 0xA402A70C: struct.pack("<I", 0)})],
         []),
        ("mmu_map_boot_rom", ROM_BASE + 0x00012E24,
         [((), {0x900A0000: struct.pack("<I", 0x101), 0xA402EC04: struct.pack("<I", 0)}),
          ((), {0x900A0000: struct.pack("<I", 0x202), 0xA402EC04: struct.pack("<I", 0),
                0xA403F600 + 56: struct.pack("<I", 0x00200000),
                0xA4034008: struct.pack("<I", 0),
                0x0000C700: STUB_RET0, 0x0000BBFC: STUB_BX_LR, 0x00011284: STUB_BX_LR,
                **make_drv_env(drv_id=15, status=0, arg0=1)})],
         [(0xA4034008, 4)]),
        ("idle_enter_cb", ROM_BASE + 0x00012F20,
         [((), {
             0x0000C700: STUB_RET0, 0xA402FCC0: struct.pack("<I", 0),
             0xA402EC1C: bytes([1]),
             **make_drv_env(drv_id=15, status=0, arg0=0),
          })],
         [(0xA402EC30, 8)]),
        ("dma_hisr_init", ROM_BASE + 0x0001695C,
         [((), {
             0xA402FB94: struct.pack("<I", 0), 0xA402F778: struct.pack("<I", 0),
             0xA402FC20: b"\x00" * 33, 0xA402FB9C: b"\x00" * 136,
             0xBC000024: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000C7F4: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000B8D4: STUB_RET1, **vic_map_mem(3, 5),
          })],
         [(0xBC000024, 4), (0xA402FC20, 33)]),
        ("Ncs_Init_Sems", ROM_BASE + 0x00017B80,
         [((0,), {0xA402F6E0: bytes([0])}),
          ((0x1234,), {
             0xA402F6E0: bytes([0]), 0xA402F710: struct.pack("<I", 0), 0xA402F71C: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((0x1234,), {0xA402F6E0: bytes([1])})],
         [(0xA402F6E0, 1), (0xA402FE40, 4), (0xA402F71C, 4)]),
        ("asn1_GetSequence", ROM_BASE + 0x000194A0,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", BUF_BASE + 0x200, 0, 0, 0, 0, 0, 0, 0),
             BUF_BASE + 0x100: struct.pack("<I", 4),
             BUF_BASE + 0x200: bytes([0x30, 0x02, 0, 0]),
             0x0001A81C: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", BUF_BASE + 0x200, 0, 0, 0, 0, 0, 0, 0),
             BUF_BASE + 0x100: struct.pack("<I", 4),
             BUF_BASE + 0x200: bytes([0x02, 0x01, 0, 0]),
             0x0001A81C: STUB_BX_LR,
          })],
         [(BUF_BASE, 32), (BUF_BASE + 0x100, 4)]),
        ("ASN1_STRING_dup", ROM_BASE + 0x000195F8,
         [((0,), {}),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<4I", 3, 4, BUF_BASE + 0x100, 7),
             BUF_BASE + 0x100: b"abc",
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
          })],
         [(BUF_BASE + 0x200, 16)]),
        ("BN_to_ASN1_INTEGER", ROM_BASE + 0x00019738,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x200, 1, 0, 0),
             BUF_BASE + 0x200: struct.pack("<I", 0x1234),
             BUF_BASE + 0x100: struct.pack("<4I", 0, 0, 0, 0),
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
          })],
         [(BUF_BASE + 0x100, 12)]),
        ("Ncs_Create_Ssl_Sem", ROM_BASE + 0x0001A890,
         [((1,), {
             0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200,
             0xA402F710: struct.pack("<I", 0), 0xA402F71C: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x200, 20), (BUF_BASE + 0x200 + 24, 16), (0xA402F71C, 4)]),
        ("bn_mul_normal", ROM_BASE + 0x0001DC74,
         [((BUF_BASE, BUF_BASE + 0x100, 3, BUF_BASE + 0x200, 2), {
             BUF_BASE: b"\x00" * 24,
             BUF_BASE + 0x100: struct.pack("<3I", 0x12345678, 0x9ABCDEF0, 0xFFFFFFFF),
             BUF_BASE + 0x200: struct.pack("<2I", 0x11223344, 0x55667788),
          })],
         [(BUF_BASE, 24)]),
        ("bn_sqr_normal", ROM_BASE + 0x0001E144,
         [((BUF_BASE, BUF_BASE + 0x100, 3, BUF_BASE + 0x200), {
             BUF_BASE: b"\x00" * 24,
             BUF_BASE + 0x100: struct.pack("<3I", 0x12345678, 0x9ABCDEF0, 0xFFFFFFFF),
             BUF_BASE + 0x200: b"\x00" * 24,
          })],
         [(BUF_BASE, 24)]),
        ("BN_div_word", ROM_BASE + 0x0001E588,
         [((BUF_BASE, 7), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x100, 2),
             BUF_BASE + 0x100: struct.pack("<2I", 0x12345678, 0x00000005),
          }),
          ((BUF_BASE, 9), {
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x100, 0),
          })],
         [(BUF_BASE, 8), (BUF_BASE + 0x100, 8)]),
    ]
    tests.extend(batch_d_tests)

    f800_mem = {
        **make_drv_env(drv_id=7, is_open=1, status=1),
        0xA402A72C: bytes([0]),
        0xA402A730: struct.pack("<I", DRV_OBJ),
        BUF_BASE + 0x300 + 124: bytes(range(32)),
        INIT_CB_ADDR: STUB_RET0,
        INIT_CB_ADDR + 0x40: STUB_RET0,
    }
    _f800_drv = bytearray(f800_mem[DRV_OBJ])
    struct.pack_into("<2I", _f800_drv, 0, INIT_CB_ADDR, INIT_CB_ADDR + 0x40)
    struct.pack_into("<I", _f800_drv, 76, BUF_BASE + 0x300)
    f800_mem[DRV_OBJ] = bytes(_f800_drv)
    batch_e_tests = [
        ("spi_nand_read_page_bytes", ROM_BASE + 0x00004A6C,
         [((0x2000, BUF_BASE, 0, 16, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<I", 64),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          }),
          ((0x2000, BUF_BASE, 4, 16, 1), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<I", 64),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          })],
         []),
        ("spi_nand_read_full_page", ROM_BASE + 0x00004C10,
         [((0x2000, BUF_BASE, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             0x00004A6C: stub_log(0, 11), syms["spi_nand_read_page_bytes"]: stub_log(0, 11),
          }),
          ((0x2000, BUF_BASE, 1), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             0x00004A6C: stub_log(-1, 12), syms["spi_nand_read_page_bytes"]: stub_log(-1, 12),
          })],
         [(CALL_LOG, 20)]),
        ("spi_nand_read_page_ecc", ROM_BASE + 0x00004FC4,
         [((0x2000, BUF_BASE, 0, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0,
          }),
          ((0x2000, BUF_BASE, 0, 1), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0,
          })],
         []),
        ("nand_read_spare_pages", ROM_BASE + 0x000053A0,
         [((BUF_BASE, 0), {
             BUF_BASE: struct.pack("<5I", 0, 0x2000, 0, 0, BUF_BASE + 0x100) + struct.pack("<BBH", 8, 0, 2),
             BUF_BASE + 0x100: b"\x00" * 32,
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
             0xA402EC00: struct.pack("<I", 0x123),
          }),
          ((BUF_BASE, 0), {
             BUF_BASE: struct.pack("<5I", 0, 0x2000, BUF_BASE + 0x200, 0, 0) + struct.pack("<BBH", 8, 0, 1),
             BUF_BASE + 0x200: b"\x00" * 32,
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
             0xA402EC00: struct.pack("<I", 0x123),
          })],
         [(BUF_BASE, 24)]),
        ("nand_erase_block", ROM_BASE + 0x000056D8,
         [((0x20464658, 0x2000, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<2I", 64, 16),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
          }),
          ((0x12345678, 0x2000, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<2I", 64, 16),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
          })],
         []),
        ("nand_erase_blocks", ROM_BASE + 0x00005804,
         [((0x20464658, 0x2000, 0, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<2I", 64, 16),
          }),
          ((0x20464658, 0x2000, 2, 0), {
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 16 + struct.pack("<2I", 64, 16),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
          })],
         []),
        ("spi_nand_reset", ROM_BASE + 0x0000585C,
         [((), {
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0,
          }),
          ((), {
             **make_drv_env(drv_id=16, status=-2, arg0=0), 0x0000D034: STUB_RET0,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x000120A0: STUB_RET0,
          })],
         []),
        ("pmu_apply_pending_freq", ROM_BASE + 0x000066C4,
         [((BUF_BASE,), {BUF_BASE + 85: bytes([14]), BUF_BASE + 84: bytes([0])}),
          ((BUF_BASE,), {
              BUF_BASE + 85: bytes([2]), BUF_BASE + 84: bytes([2]),
              BUF_BASE + 80: struct.pack("<I", 0x08020103),
              0x90140030: struct.pack("<I", 0x04030003),
              0x0001FC48: STUB_BX_LR, 0x0001FC50: STUB_RET0,
              0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
              0x0000AC8C: STUB_BX_LR, syms["TCC_Suspend_Task"]: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
              BUF_BASE + 85: bytes([6]), BUF_BASE + 84: bytes([0]),
              BUF_BASE + 80: struct.pack("<I", 0x08020103),
              0x90140030: struct.pack("<I", 0x04030003),
              0x0001FC48: STUB_BX_LR, 0x0001FC50: STUB_RET0,
              0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
              0x0000AC8C: STUB_BX_LR, syms["TCC_Suspend_Task"]: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
              BUF_BASE + 85: bytes([7]), BUF_BASE + 84: bytes([0]),
              BUF_BASE + 80: struct.pack("<I", 0x08020103),
              0x90140030: struct.pack("<I", 0x04030003),
              0x0001FC48: STUB_BX_LR, 0x0001FC50: STUB_RET0,
              0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
              0x0000AC8C: STUB_BX_LR, syms["TCC_Suspend_Task"]: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
              BUF_BASE + 85: bytes([8]), BUF_BASE + 84: bytes([0]),
              BUF_BASE + 80: struct.pack("<I", 0x08020103),
              0x90140030: struct.pack("<I", 0x04030003),
              0x0001FC48: STUB_BX_LR, 0x0001FC50: STUB_RET0,
              0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
              0x0000AC8C: STUB_BX_LR, syms["TCC_Suspend_Task"]: STUB_BX_LR,
          })],
         [(BUF_BASE + 84, 2)]),
        ("uart_hisr_handler", ROM_BASE + 0x000084E4,
         [((), {
             0x0000CD8C: STUB_RET_VAL(BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 84: bytes([3]),
             0xA402A738: struct.pack("<I", 0),
          }),
          ((), {
             0x0000CD8C: STUB_RET_VAL(BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 84: bytes([1]),
             0xA402A734: struct.pack("<I", DRV_OBJ),
             DRV_OBJ + 76: struct.pack("<I", BUF_BASE),
             BUF_BASE: struct.pack("<2I", BUF_BASE + 0x200, 17),
             BUF_BASE + 0x200 + 0x40: struct.pack("<I", 0),
             **vic_map_mem(17, 5),
          })],
         [(0xDC000014, 4)]),
        ("console_printf_ch", ROM_BASE + 0x000086E0,
         [((7, BUF_BASE + 0x100, 42), {BUF_BASE + 0x100: b"%d\x00", 0x00008644: stub_log(0, 1)})],
         [(CALL_LOG, 12), (CALL_LOG + 16, 4)]),
        ("console_printf", ROM_BASE + 0x00008708,
         [((BUF_BASE + 0x100, 42), {0xA402A72C: bytes([5]), BUF_BASE + 0x100: b"%d\x00", 0x00008644: stub_log(0, 2)})],
         [(CALL_LOG, 20)]),
        ("uart_tx_write_buf", ROM_BASE + 0x000089BC,
         [((BUF_BASE, BUF_BASE + 0x100, 3), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x60: struct.pack("<7I", 0, 0, BUF_BASE + 0x300, 16, 0, 0, 0),
             BUF_BASE + 0x200 + 0x18: struct.pack("<I", 0),
             BUF_BASE + 0x100: b"xyz",
             0x000099FC: STUB_RET0, 0x000098B4: stub_log(0, 3),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, 3), {
             0x000099FC: STUB_RET_VAL(0xFFFFFFFE), 0x000098B4: stub_log(0, 4),
          })],
         [(CALL_LOG, 12), (CALL_LOG + 16, 4)]),
        ("boot_kernel_error", ROM_BASE + 0x0000D398,
         [((5,), {0x00008644: stub_log_add(0, 1), 0x0000D438: stub_log_add(0, 2)})],
         [(CALL_LOG + 16, 4)]),
        ("boot_set_ship_mode", ROM_BASE + 0x0000D3E8,
         [((0,), {**make_drv2_env(0xA4029434), 0x00008644: stub_log_add(0, 2)}),
          ((1,), {**make_drv2_env(0xA4029434), 0x00008644: stub_log_add(0, 2)})],
         [(CALL_LOG + 16, 4), (LOG_BUF2, 16)]),
        ("boot_print_option", ROM_BASE + 0x0000D550,
         [((), {0xA402831C: struct.pack("<I", BUF_BASE), 0xA402CC60: b"\x00" * 18, 0x00008644: stub_log_add(0, 1)}),
          ((), {0xA402831C: struct.pack("<I", BUF_BASE), 0xA402CC60: struct.pack("<9H", 1, 0, 0, 0, 0, 0, 0, 0, 0), 0x00008644: stub_log_add(0, 1)})],
         [(CALL_LOG + 16, 4)]),
        ("fastboot_header_valid", ROM_BASE + 0x0000D67C,
         [((), {0xA402CB08 + 0x104: struct.pack("<2I", 1, 1)}),
          ((), {0xA402CB08 + 0x104: struct.pack("<2I", 0, 0), 0xA402CB08: struct.pack("<2I", 0, 0)}),
          ((), {0xA402CB08 + 0x104: struct.pack("<2I", 0, 0), 0xA402CB08: struct.pack("<2I", 0xB1A7E3B1, 1), 0x90030004: struct.pack("<I", 5)})],
         [(0xA402CB08 + 0x104, 8)]),
        ("fastboot_verify_segments_crc", ROM_BASE + 0x0000D6F8,
         [((BUF_BASE,), {0xA402CB08: struct.pack("<7I", 0, 0, 0, 0, 0, 0, 1)}),
          ((BUF_BASE,), {
             0xA402CB08: struct.pack("<7I", 0, 0, 0, 0, 0, 0, 2) + b"\x00" * 16 +
                         struct.pack("<4I", BUF_BASE + 0x100, BUF_BASE + 0x104, 1, 0xDEADBEEF),
             BUF_BASE + 0x100: b"abcd",
             BUF_BASE: struct.pack("<I", 99),
          })],
         [(BUF_BASE, 4)]),
        ("boot_maybe_start_wdog", ROM_BASE + 0x0000DCCC,
         [((), {0xA402CB08 + 0x10C: struct.pack("<I", 1)}),
          ((), {0xA402CB08 + 0x10C: struct.pack("<I", 0), 0x0000D034: STUB_RET_VAL(10),
                0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
                0x00005DE4: STUB_RET_VAL(0x01000000)})],
         [(0xA402CB08 + 0x10C, 4)]),
        ("boot_keypad_init", ROM_BASE + 0x0000E49C,
         [((), {
             0x900E0000: struct.pack("<I", 3),
             0xA402CC60 + 20: struct.pack("<I", 0),
             0xA402FB94: struct.pack("<I", 0), 0xA402F778: struct.pack("<I", 0),
             0xA402FC20: b"\x00" * 33, 0xA402FB9C: b"\x00" * 136,
             0x0000C8E0: STUB_BX_LR, 0x0000C7F4: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000B8D4: STUB_RET1,
             **vic_map_mem(17, 5),
          })],
         [(0x900E0000, 16), (0xA402CC60, 18), (0xDC000014, 4), (0xA402F778, 4)]),
        ("boot_jump_to_image", ROM_BASE + 0x0000E6A4,
         [((0,), {
             0x00008644: stub_log_add(0, 1),
             0x0000D034: STUB_RET_VAL(50), 0xA402A9F8: struct.pack("<I", 10),
             0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x00013138: stub_log_add(0, 2),
          }),
          ((BUF_BASE + 0x100,), {
             BUF_BASE + 0x100 + 112: b"OS\x00",
             0x00008644: stub_log_add(0, 1),
             0x0000D034: STUB_RET_VAL(50), 0xA402A9F8: struct.pack("<I", 10),
             0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x00013138: stub_log_add(0, 2),
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_clear_sdram", ROM_BASE + 0x0000ED6C,
         [((BUF_BASE, BUF_BASE + 16, 1), {
             BUF_BASE: b"\xAA" * 16,
             0x00008644: stub_log_add(0, 1), 0x0000D034: STUB_RET_VAL(5),
          })],
         [(BUF_BASE, 16), (CALL_LOG + 16, 4)]),
        ("sdram_run_memtest", ROM_BASE + 0x0000EE90,
         [((), {
             0x0000D034: STUB_RET_VAL(1),
             0x0000EDC4: STUB_BX_LR,
             syms["sdram_write_pattern"]: STUB_BX_LR,
             0x0000EE20: STUB_RET0,
             syms["sdram_verify_pattern"]: STUB_RET0,
          }),
          ((), {
             0x0000D034: STUB_RET_VAL(1),
             0x0000EDC4: STUB_BX_LR,
             syms["sdram_write_pattern"]: STUB_BX_LR,
             0x0000EE20: STUB_RET1,
             syms["sdram_verify_pattern"]: STUB_RET1,
          })],
         []),
        ("boot_check_battery", ROM_BASE + 0x0000F1E0,
         [((), {
             0x00008644: stub_log_add(0, 1),
             0x0000DE80: STUB_RET_VAL(4000),
             syms["batt_read_stub"]: STUB_RET_VAL(4000),
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_power_off", ROM_BASE + 0x0000F274,
         [((), {
             0x00008644: stub_log_add(0, 1),
             0x0000D438: stub_log_add(0, 2),
             0x00013A30: stub_log_add(0, 4),
             syms["pool_free_by_range"]: stub_log_add(0, 4),
             0xA402CB08 + 0x10C: struct.pack("<I", 1),
             **stub_ctx_mem(arg0=0x123),
             **vic_map_mem(16, 5),
             0xA402A70C: struct.pack("<I", 0), 0xA402A72C: bytes([0]),
             0x00005DE4: STUB_RET0,
             **make_drv2_env(0xA4029434),
          })],
         [(CALL_LOG + 16, 4), (0xDC000014, 4)]),
        ("boot_countdown_reboot", ROM_BASE + 0x0000F338,
         [((0, 1, 0), {
             0x00008644: stub_log_add(0, 1),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             **make_drv_env(drv_id=15, status=0),
          }),
          ((1, 2, 0), {
             0x00008644: stub_log_add(0, 1),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             **make_drv_env(drv_id=15, status=0),
          })],
         [(CALL_LOG + 16, 4)]),
        ("console_reset_and_flush", ROM_BASE + 0x0000F800, [((), f800_mem)], []),
        ("crc32_buf_strided", ROM_BASE + 0x0000F8B0,
         [((BUF_BASE, 8, 0), {BUF_BASE: b"12345678"}),
          ((BUF_BASE, 8, 2), {BUF_BASE: b"12345678"}),
          ((BUF_BASE, 0, 1), {BUF_BASE: b"12345678"})],
         []),
        ("boot_print_clocks", ROM_BASE + 0x0000FDF0,
         [((), {
             0x00008708: stub_log(0, 1), syms["console_printf"]: stub_log(0, 1),
             0x00007570: STUB_RET_VAL(396000000), syms["clock_get_cpu"]: STUB_RET_VAL(396000000),
             0x00007524: STUB_RET_VAL(132000000), syms["clock_get_ahb"]: STUB_RET_VAL(132000000),
             0x000074D8: STUB_RET_VAL(66000000),  syms["clock_get_apb"]: STUB_RET_VAL(66000000),
          })],
         [(CALL_LOG + 4, 16)]),
        ("crypto_verify_sig_sizes", ROM_BASE + 0x0000FF90,
         [((BUF_BASE, 32, BUF_BASE + 0x100, 256, BUF_BASE + 0x200, 0x10E), {
             0xA40289C4 + 12 + 8: struct.pack("<I", INIT_CB_ADDR),
             INIT_CB_ADDR: STUB_RET_VAL(7),
          }),
          ((0, 31, 0, 256, 0, 0x10E), {}),
          ((0, 32, 0, 255, 0, 0x10E), {}),
          ((0, 32, 0, 256, 0, 0x10D), {})],
         []),
        ("tlv_find_tag", ROM_BASE + 0x00010178,
         [((BUF_BASE, 16, 0x80A0), {BUF_BASE: bytes([0x80, 0xA0, 2, 1, 2, 0xFF, 0xF0])}),
          ((BUF_BASE, 16, 0x80B0), {BUF_BASE: bytes([0x80, 0xA0, 2, 1, 2, 0xFF, 0xF0])})],
         []),
        ("tlv_find_subtag_2a0", ROM_BASE + 0x000101DC,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0x01, 6, 0x02, 0xA0, 2, 0xAA, 0xBB, 0xFF, 0xF0]),
             BUF_BASE + 0x100: struct.pack("<H", 0),
          }),
          ((BUF_BASE, 4, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0x01, 10, 0x02, 0xA0, 2, 0xAA, 0xBB]),
             BUF_BASE + 0x100: struct.pack("<H", 0),
          })],
         [(BUF_BASE + 0x100, 2)]),
        ("tlv_read_tag_80e0", ROM_BASE + 0x000103F0,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0xE0, 3, 1, 2, 3, 0xFF, 0xF0]),
             BUF_BASE + 0x100 + 92: b"\x00" * 16,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0xE0, 5, 1, 2, 3, 4, 5, 0xFF, 0xF0]),
             BUF_BASE + 0x100 + 92: b"\x00" * 16,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0xFF, 0xF0, 0, 0]),
             BUF_BASE + 0x100 + 92: b"\xAA" * 16,
          })],
         [(BUF_BASE + 0x100 + 92, 8)]),
        ("version_parse_dotted", ROM_BASE + 0x00010538,
         [((BUF_BASE, 5), {BUF_BASE: b"1.2.3\x00", 0xA402EC00: struct.pack("<I", 0x123)}),
          ((BUF_BASE, 8), {BUF_BASE: b"10.20.30", 0xA402EC00: struct.pack("<I", 0x123)}),
          ((BUF_BASE, 4), {BUF_BASE: b"1234", 0xA402EC00: struct.pack("<I", 0x123)}),
          ((BUF_BASE, 100), {BUF_BASE: b"1.2.3", 0xA402EC00: struct.pack("<I", 0x123)})],
         []),
        ("tlv_collect_tags_8010", ROM_BASE + 0x00010C30,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0x10, 2, ord("A"), ord("1"), 0xFF, 0xF0]),
             BUF_BASE + 0x100 + 100: b"\x00" * 16,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0xFF, 0xF0, 0, 0]),
             BUF_BASE + 0x100 + 100: b"\x00" * 16,
          })],
         [(BUF_BASE + 0x100 + 100, 8)]),
        ("drv_register_and_init", ROM_BASE + 0x00011B28,
         [((0, 1, 2), {}),
          ((BUF_BASE, 1, 2), {BUF_BASE + 0x6C: struct.pack("<2I", 0, 0)}),
          ((BUF_BASE, 1, 2), {BUF_BASE + 0x6C: struct.pack("<2I", BUF_BASE + 0x100, BUF_BASE + 0x110), BUF_BASE + 12: struct.pack("<I", 1)})],
         []),
        ("BN_CTX_new", ROM_BASE + 0x0001C840,
         [((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200, BUF_BASE + 0x200: b"\xAA" * 704}),
          ((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET_VAL(1)})],
         [(BUF_BASE + 0x200, 64), (BUF_BASE + 0x200 + 640, 16)]),
        ("BN_MONT_CTX_new", ROM_BASE + 0x0001D93C,
         [((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200, BUF_BASE + 0x200: b"\xAA" * 72}),
          ((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET_VAL(1)})],
         [(BUF_BASE + 0x200, 72)]),
    ]
    tests.extend(batch_e_tests)

    batch_f_tests = [
        ("mf_read_code", ROM_BASE + 0x000031F4,
         [((BUF_BASE, 0x55), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 20: struct.pack("<2I", 0x1000, 0x20),
             **make_drv2_env(0xA402A708, status=0, arg0=0x40),
             0x00011EF0: STUB_RET1, syms["nand_read_skip_bad"]: STUB_RET1,
             0x00003F04: STUB_RET0, syms["nand_probe_otp_geom"]: STUB_RET0,
          }),
          ((BUF_BASE, 0x55), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 20: struct.pack("<2I", 0x1000, 0x20),
             **make_drv2_env(0xA402A708, status=0, arg0=0x40),
             0x00011EF0: STUB_RET0, syms["nand_read_skip_bad"]: STUB_RET0,
          })],
         []),
        ("nand_drv_lock", ROM_BASE + 0x0000406C,
         [((BUF_BASE,), {
             BUF_BASE + 76: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 12: struct.pack("<I", 0),
             BUF_BASE + 0x100 + 56: struct.pack("<I", 0),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
             BUF_BASE + 76: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100 + 12: struct.pack("<I", 1),
             BUF_BASE + 0x100 + 56: struct.pack("<I", 0),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x000099FC: stub_log(0, 7),
          })],
         [(BUF_BASE + 0x100 + 12, 4), (BUF_BASE + 0x100 + 56, 4), (CALL_LOG, 12)]),
        ("cx2_nand_hw_probe", ROM_BASE + 0x00004474,
         [((BUF_BASE,), {
             BUF_BASE + 76: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", 1, 7),
             0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202),
          }),
          ((BUF_BASE,), {
             BUF_BASE + 76: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", 0, 0),
             0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x202),
             **make_drv2_env(0xA4029434),
             0x900D0004: struct.pack("<I", 0x100),
             0x00003F04: STUB_RET0, syms["nand_probe_otp_geom"]: STUB_RET0,
          }),
          ((BUF_BASE,), {
             BUF_BASE + 76: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<2I", 0, 0),
             0xA402EC04: struct.pack("<I", 0), 0x900A0000: struct.pack("<I", 0x101),
          })],
         [(BUF_BASE + 0x100, 8)]),
        ("spi_nand_write_spare_page", ROM_BASE + 0x0000481C,
         [((0x2000, BUF_BASE, 0, 0x20464658), {
             BUF_BASE: b"\x00" * 128,
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          }),
          ((0x2000, BUF_BASE, 1, 0), {
             BUF_BASE: b"\x00" * 128,
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          })],
         [(BUF_BASE + 52, 8)]),
        ("spi_nand_read_otp_page1", ROM_BASE + 0x00004C58,
         [((BUF_BASE,), {
             BUF_BASE: b"\x00" * 100,
             **make_drv_env(drv_id=16, status=0, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          }),
          ((BUF_BASE,), {
             BUF_BASE: b"\x00" * 100,
             **make_drv_env(drv_id=16, status=-1, arg0=0), 0x0000D034: STUB_RET0,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
          }),
          # Happy path with stubbed SPI callees verifying sequence and saved/restored val
          ((BUF_BASE,), {
             BUF_BASE: b"\xAA" * 100,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
             0x000044D4: stub_log_add(0, 1), syms["spi_nand_build_cmd"]: stub_log_add(0, 1),
             0x00012C84: stub_log_add(0, 2), syms["sfc_cmd_read_flash_status"]: stub_log_add(0, 2),
             0x00012D38: stub_log_add(0, 4), syms["sfc_cmd_write_data"]: stub_log_add(0, 4),
             0x00012D90: stub_log_add(0, 8), syms["sfc_cmd_start"]: stub_log_add(0, 8),
             0x00012CDC: stub_log_add(0, 16), syms["sfc_cmd_read_data"]: stub_log_add(0, 16),
          }),
          # spi_nand_wait_ready failure early return
          ((BUF_BASE,), {
             BUF_BASE: b"\xAA" * 100,
             0x0000476C: STUB_RET_VAL(-7), syms["spi_nand_wait_ready"]: STUB_RET_VAL(-7),
          }),
          # sfc_cmd_start failure still restores reg 0xB0 via sfc_cmd_write_data
          ((BUF_BASE,), {
             BUF_BASE: b"\xAA" * 100,
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
             0x000044D4: stub_log_add(0, 1), syms["spi_nand_build_cmd"]: stub_log_add(0, 1),
             0x00012C84: stub_log_add(0, 2), syms["sfc_cmd_read_flash_status"]: stub_log_add(0, 2),
             0x00012D38: stub_log_add(0, 4), syms["sfc_cmd_write_data"]: stub_log_add(0, 4),
             0x00012D90: stub_log_add(-3, 8), syms["sfc_cmd_start"]: stub_log_add(-3, 8),
          })],
         [(CALL_LOG + 16, 4)]),
        ("sfc_read_data", ROM_BASE + 0x00008FD0,
         [((BUF_BASE, 1, 2, 3, 4, 5, BUF_BASE + 0x200, 0, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x100, INIT_CB_ADDR, INIT_CB_ADDR + 0x40, INIT_CB_ADDR + 0x80, 0, 0, 0),
             BUF_BASE + 0x100: b"\x00" * 0x60,
             BUF_BASE + 0x100 + 0x20: struct.pack("<2I", 0xFF, 0),
             BUF_BASE + 0x100 + 0x54: struct.pack("<I", 0x0400),
             INIT_CB_ADDR + 0x80: STUB_BX_LR,
          }),
          ((BUF_BASE, 1, 2, 3, 4, 5, BUF_BASE + 0x200, 2, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x100, INIT_CB_ADDR, INIT_CB_ADDR + 0x40, INIT_CB_ADDR + 0x80, 0, 0, 0),
             BUF_BASE + 0x100: b"\x00" * 0x60,
             BUF_BASE + 0x100 + 0x20: struct.pack("<2I", 0xFF, 0),
             BUF_BASE + 0x100 + 0x54: struct.pack("<I", 0x0400),
             INIT_CB_ADDR: STUB_RET0, INIT_CB_ADDR + 0x80: STUB_BX_LR,
          })],
         []),
        ("sfc_write_data", ROM_BASE + 0x000090E0,
         [((BUF_BASE, 1, 2, 3, 4, 5, BUF_BASE + 0x200, 0, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x100, INIT_CB_ADDR, INIT_CB_ADDR + 0x40, INIT_CB_ADDR + 0x80, 0, 0, 0),
             BUF_BASE + 0x100: b"\x00" * 0x60,
             BUF_BASE + 0x100 + 0x20: struct.pack("<2I", 0xFF, 0),
             BUF_BASE + 0x100 + 0x54: struct.pack("<I", 0x0400),
             INIT_CB_ADDR + 0x80: STUB_BX_LR,
          }),
          ((BUF_BASE, 1, 2, 3, 4, 5, BUF_BASE + 0x200, 2, 0), {
             BUF_BASE: struct.pack("<7I", BUF_BASE + 0x100, INIT_CB_ADDR, INIT_CB_ADDR + 0x40, INIT_CB_ADDR + 0x80, 0, 0, 0),
             BUF_BASE + 0x100: b"\x00" * 0x60,
             BUF_BASE + 0x100 + 0x20: struct.pack("<2I", 0xFF, 0),
             BUF_BASE + 0x100 + 0x54: struct.pack("<I", 0x0400),
             INIT_CB_ADDR + 0x40: STUB_RET0, INIT_CB_ADDR + 0x80: STUB_BX_LR,
          })],
         []),
        ("TCC_Dispatch_LISR", ROM_BASE + 0x0000A970,
         [((0,), {0xA402FC20: bytes([0]), 0xA402F784: struct.pack("<I", 99)}),
          ((5,), {0xA402FC20: b"\x00" * 5 + bytes([0]), 0xA402F784: struct.pack("<I", 99), 0x00009814: stub_log(0, 4), syms["fatal_error_handler"]: stub_log(0, 4)}),
          ((5,), {0xA402FC20: b"\x00" * 5 + bytes([1]), 0xA402FB9C + 4: struct.pack("<I", INIT_CB_ADDR), INIT_CB_ADDR: stub_log(0, 5)})],
         [(0xA402F784, 4), (CALL_LOG + 16, 4)]),
        ("TCC_Task_Shell", ROM_BASE + 0x0000AEB0,
         [((), {
             0xA402FC50: struct.pack("<I", BUF_BASE),
             BUF_BASE + 92: struct.pack("<3I", INIT_CB_ADDR, 0x11, 0x22),
             INIT_CB_ADDR: stub_log_add(0, 1),
             0x0000CB18: STUB_BX_LR,
             0x0000AC8C: stub_log_add(0, 2), syms["TCC_Suspend_Task"]: stub_log_add(0, 2),
          })],
         [(CALL_LOG + 16, 4)]),
        ("device_id_get_tail", ROM_BASE + 0x0000FA40,
         [((BUF_BASE, 0), {0xA402EC00: struct.pack("<I", 0x123)}),
          ((BUF_BASE, 1), {0xA402EC00: struct.pack("<I", 0x123)}),
          ((BUF_BASE, 5), {
              BUF_BASE: b"\xAA" * 8,
              0xA402EC00: struct.pack("<I", 0x123),
              0x0000F99C: struct.pack("<5I", 0xE3A02041, 0xE5C02000, 0xE3A00008, 0xE12FFF1E, 0),
             syms["device_id_format"]: struct.pack("<5I", 0xE3A02041, 0xE5C02000, 0xE3A00008, 0xE12FFF1E, 0),
          })],
         [(BUF_BASE, 8)]),
        ("Dyn_Alloc_Zero_Words", ROM_BASE + 0x000112DC,
         [((4, 16), {0x000176D8: STUB_RET_VAL(1)}),
          ((4, 16), {
              0x000176D8: struct.pack(
                  "<11I",
                  0xE59FC01C,  # ldr ip, [pc, #28] -> CALL_LOG (word 9)
                  0xE58C2000,  # str r2, [ip, #0]  (size)
                  0xE58C3004,  # str r3, [ip, #4]  (align)
                  0xE59D2000,  # ldr r2, [sp, #0]  (suspend)
                  0xE58C2008,  # str r2, [ip, #8]
                  0xE59F300C,  # ldr r3, [pc, #12] -> BUF_BASE + 0x200 (word 10)
                  0xE5813000,  # str r3, [r1]
                  0xE3A00000,  # mov r0, #0
                  0xE12FFF1E,  # bx lr
                  CALL_LOG,
                  BUF_BASE + 0x200,
              ),
              BUF_BASE + 0x200: b"\xAA" * 16,
              CALL_LOG: b"\xFF" * 12,
          })],
         [(BUF_BASE + 0x200, 16), (CALL_LOG, 12)]),
        ("snprintf_wrapper", ROM_BASE + 0x00013AF8,
         [((0, 4, 1, 2), {}),
          ((BUF_BASE, 4, 1, 2), {0x000144D4: STUB_RET_VAL(9)}),
          ((BUF_BASE, 0, 1, 2), {0x000144D4: STUB_RET_VAL(7)})],
         []),
        ("INC_Initialize", ROM_BASE + 0x00016A3C,
         [((), {
             0xA402FCB4: struct.pack("<I", 0),
             0x000175D4: stub_log_add(0, 1),
             0x000096D0: stub_log_add(0, 2), syms["Application_Initialize"]: stub_log_add(0, 2),
             0x0000C93C: stub_log_add(0, 4),
             0x0000C8E0: STUB_BX_LR,
             0xA4028B9C: struct.pack("<I", 0),
          })],
         [(0xA402FCB4, 4), (CALL_LOG + 16, 4)]),
        ("TMC_Timer_HISR", ROM_BASE + 0x00017570,
         [((), {0xA402FD68: struct.pack("<I", 0), 0x0000D098: STUB_RET0, 0xA402FCD8: struct.pack("<I", 0), 0xA402FD54: struct.pack("<I", 9)}),
          ((), {
              0xA402FD68: struct.pack("<I", 2),
              0x00017430: stub_log_add(0, 1), syms["TMC_Timer_Expiration"]: stub_log_add(0, 1),
              0x0000D098: STUB_RET_VAL(BUF_BASE),
              BUF_BASE + 24: bytes([1, 0, 0, 0]),
              BUF_BASE + 64: struct.pack("<I", 0x77),
              0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
              0xA402FCD8: struct.pack("<I", 0), 0xA402FD54: struct.pack("<I", 9),
          })],
         [(0xA402FCD8, 4), (0xA402FD54, 4), (BUF_BASE + 32, 4), (CALL_LOG + 16, 4)]),
        ("ASN1_INTEGER_to_BN", ROM_BASE + 0x000196C8,
         [((BUF_BASE, 7), {BUF_BASE: struct.pack("<3I", 1, 0x102, 2), 0x0001A444: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_bin2bn"]: STUB_RET_VAL(BUF_BASE + 0x100), BUF_BASE + 0x100 + 12: struct.pack("<I", 0)}),
          ((BUF_BASE, 7), {BUF_BASE: struct.pack("<3I", 1, 0x100, 2), 0x0001A444: STUB_RET0, syms["BN_bin2bn"]: STUB_RET0, 0xA402FE40: struct.pack("<I", 0)})],
         [(BUF_BASE + 0x100 + 12, 4)]),
        ("i2d_ASN1_INTEGER", ROM_BASE + 0x00019E44,
         [((0, 0), {}),
          ((BUF_BASE, 0), {0x00019CE8: STUB_RET_VAL(4), syms["i2c_ASN1_INTEGER"]: STUB_RET_VAL(4)}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE + 0x100: b"\x00" * 16, 0x00019CE8: STUB_RET_VAL(4), syms["i2c_ASN1_INTEGER"]: STUB_RET_VAL(4)})],
         [(BUF_BASE + 0x100, 8)]),
        ("BN_free", ROM_BASE + 0x0001A208,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 1, 2, 0, 1), 0x00009E48: STUB_RET0, 0xA402FE44: struct.pack("<I", 0)}),
          ((BUF_BASE,), {BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 1, 2, 0, 3), 0x00009E48: STUB_RET1, 0xA402FE44: struct.pack("<I", 0)})],
         [(BUF_BASE + 16, 4), (0xA402FE44, 4)]),
        ("BN_new", ROM_BASE + 0x0001A274,
         [((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200, BUF_BASE + 0x200: b"\xAA" * 20}),
          ((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET_VAL(1)})],
         [(BUF_BASE + 0x200, 20)]),
        ("bn_expand_internal", ROM_BASE + 0x0001A2D4,
         [((BUF_BASE, 0x1000000), {}),
          ((BUF_BASE, 4), {BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 2, 2, 0, 2)}),
          ((BUF_BASE, 4), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 2, 2, 0, 1),
              BUF_BASE + 0x100: struct.pack("<2I", 0x11223344, 0x55667788),
              0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200,
              BUF_BASE + 0x200: b"\xAA" * 20,
          })],
         [(BUF_BASE + 0x200, 20)]),
        ("BN_set_word", ROM_BASE + 0x0001A560,
         [((BUF_BASE, 0), {BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 1, 2, 1, 1), BUF_BASE + 0x100: struct.pack("<I", 99)}),
          ((BUF_BASE, 0x1234), {BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 0, 2, 1, 1), BUF_BASE + 0x100: struct.pack("<I", 0)})],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 4)]),
        ("BN_copy", ROM_BASE + 0x0001A5BC,
         [((BUF_BASE, BUF_BASE), {}),
          ((BUF_BASE, BUF_BASE + 0x100), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x200, 0, 2, 0, 1),
              BUF_BASE + 0x100: struct.pack("<5I", BUF_BASE + 0x300, 2, 2, 1, 1),
              BUF_BASE + 0x300: struct.pack("<2I", 0x11112222, 0x33334444),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x200, 1, 2, 1, 1),
              BUF_BASE + 0x100: struct.pack("<5I", BUF_BASE + 0x300, 0, 2, 0, 1),
              BUF_BASE + 0x200: struct.pack("<I", 0x99999999),
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x200, 8)]),
        ("BN_clear_free", ROM_BASE + 0x0001A67C,
         [((0,), {}),
          ((BUF_BASE,), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 2, 2, 0, 1),
              BUF_BASE + 0x100: struct.pack("<2I", 0x11223344, 0x55667788),
              0x00009E48: STUB_RET0, 0xA402FE44: struct.pack("<I", 0),
          }),
          ((BUF_BASE,), {
              BUF_BASE: struct.pack("<5I", BUF_BASE + 0x100, 2, 2, 0, 2),
              BUF_BASE + 0x100: struct.pack("<2I", 0x11223344, 0x55667788),
              0x00009E48: STUB_RET1, 0xA402FE44: struct.pack("<I", 0),
          })],
         [(BUF_BASE, 20), (BUF_BASE + 0x100, 8), (0xA402FE44, 4)]),
    ]
    tests.extend(batch_f_tests)

    batch_g_tests = [
        ("memcpy_words", ROM_BASE + 0x000156FC,
         [((BUF_BASE, BUF_BASE + 0x100, 0), {BUF_BASE: b"\xAA" * 64, BUF_BASE + 0x100: bytes(range(64))}),
          ((BUF_BASE, BUF_BASE + 0x100, 3), {BUF_BASE: b"\xAA" * 64, BUF_BASE + 0x100: bytes(range(64))}),
          ((BUF_BASE + 1, BUF_BASE + 0x101, 45), {BUF_BASE: b"\xAA" * 64, BUF_BASE + 0x100: bytes(range(64))}),
          ((BUF_BASE + 1, BUF_BASE + 0x102, 23), {BUF_BASE: b"\xAA" * 64, BUF_BASE + 0x100: bytes(range(64))})],
         [(BUF_BASE, 64)]),
        ("memcpy", ROM_BASE + 0x00015494,
         [((BUF_BASE, BUF_BASE + 0x100, 37), {BUF_BASE: b"\x55" * 64, BUF_BASE + 0x100: bytes(range(64))}),
          ((BUF_BASE + 2, BUF_BASE + 0x102, 19), {BUF_BASE: b"\x55" * 64, BUF_BASE + 0x100: bytes(range(64))})],
         [(BUF_BASE, 64)]),
        ("fatal_set_hook0", ROM_BASE + 0x000097A4,
         [((0x12345678,), {0xA402CAA8: struct.pack("<3I", 0, 0, 0)})],
         [(0xA402CAA8, 12)]),
        ("fatal_set_hook1", ROM_BASE + 0x000097C0,
         [((0xCAFEBABE,), {0xA402CAA8: struct.pack("<3I", 0, 0, 0)})],
         [(0xA402CAA8, 12)]),
        ("fatal_set_mode", ROM_BASE + 0x000097DC,
         [((1,), {0xA402CAA8: struct.pack("<3I", 0, 0, 0)})],
         [(0xA402CAA8, 12)]),
        ("fatal_get_mode", ROM_BASE + 0x000097F8,
         [((), {0xA402CAA8: struct.pack("<3I", 1, 2, 0x99887766)})],
         []),
        ("fatal_error_handler", ROM_BASE + 0x00009814,
         [((5,), {0xA402CAA8: struct.pack("<3I", 0, 0, 1), 0xA402F70C: struct.pack("<I", 0), 0x900A0008: struct.pack("<I", 0)}),
          ((12,), {0xA402CAA8: struct.pack("<3I", INIT_CB_ADDR, INIT_CB_ADDR + 0x40, 1), 0xA402F70C: struct.pack("<I", 0), 0x900A0008: struct.pack("<I", 0), INIT_CB_ADDR: stub_log_add(0, 1), INIT_CB_ADDR + 0x40: stub_log_add(0, 2)}),
          # Hook 0 alone: the logged first argument must be the error code.
          ((7,), {0xA402CAA8: struct.pack("<3I", INIT_CB_ADDR, 0, 1), 0xA402F70C: struct.pack("<I", 0), 0x900A0008: struct.pack("<I", 0), INIT_CB_ADDR: stub_log(0, 1)})],
         [(0xA402F70C, 4), (0x900A0008, 4), (CALL_LOG, 4), (CALL_LOG + 16, 4)]),
        ("boot_stage1_init", ROM_BASE + 0x0000977C,
         [((), {
             0x00009658: stub_log_add(0, 1), syms["run_init_array"]: stub_log_add(0, 1),
             0x0000FF2C: STUB_RET0, syms["crypto_init"]: STUB_RET0,
             0x00011DDC: stub_log_add(0, 2), syms["drv_init_all"]: stub_log_add(0, 2),
             0x000113B0: stub_log_add(0, 4), syms["stack_guard_init"]: stub_log_add(0, 4),
             0x0000DA10: stub_log_add(0, 8),
          }),
          ((), {
             0x00009658: stub_log_add(0, 1), syms["run_init_array"]: stub_log_add(0, 1),
             0x0000FF2C: STUB_RET1, syms["crypto_init"]: STUB_RET1,
             0x00009814: stub_log_add(0, 16), syms["fatal_error_handler"]: stub_log_add(0, 16),
             0x00011DDC: stub_log_add(0, 2), syms["drv_init_all"]: stub_log_add(0, 2),
             0x000113B0: stub_log_add(0, 4), syms["stack_guard_init"]: stub_log_add(0, 4),
             0x0000DA10: stub_log_add(0, 8),
          })],
         [(CALL_LOG + 16, 4)]),
        ("sdram_set_init_table", ROM_BASE + 0x00003AAC,
         [((BUF_BASE, 0, BUF_BASE + 0x100), {0xA402A618: struct.pack("<2I", 0, 5)}),
          ((BUF_BASE, 2, BUF_BASE + 0x100), {
              0xA402A618: struct.pack("<2I", 0x1234, 1),
              BUF_BASE + 20: struct.pack("<I", 0x1111),
              BUF_BASE + 0x100: struct.pack("<4I", 1, 2, 3, 4),
              0x00009E48: STUB_RET0,
              0x0000A360: ALLOC_OK_200,
              BUF_BASE + 0x200: b"\x00" * 16,
          })],
         [(0xA402A618, 8), (BUF_BASE + 0x200, 16)]),
        ("tlv_parse_u32_pair_8080", ROM_BASE + 0x0001033C,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {BUF_BASE + 0x100: b"\x00" * 48, 0x00010178: STUB_RET0, syms["tlv_find_tag"]: STUB_RET0}),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
              BUF_BASE + 0x100: b"\x00" * 48,
              BUF_BASE + 0x10: bytes([0x80, 0x80, 0x04, 0x01, 0x02, 0x03, 0x04]),
              0x00010178: STUB_RET_VAL(BUF_BASE + 0x10), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE + 0x10),
              0x000100C0: STUB_RET_VAL(BUF_BASE + 0x13), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 0x13),
              0x0000FFD4: STUB_RET_VAL(4), syms["tlv_read_len"]: STUB_RET_VAL(4),
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
              BUF_BASE + 0x100: b"\x00" * 48,
              BUF_BASE + 0x10: bytes([0x80, 0x80, 0x08, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x0C, 0x0D]),
              0x00010178: STUB_RET_VAL(BUF_BASE + 0x10), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE + 0x10),
              0x000100C0: STUB_RET_VAL(BUF_BASE + 0x13), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 0x13),
              0x0000FFD4: STUB_RET_VAL(8), syms["tlv_read_len"]: STUB_RET_VAL(8),
          })],
         [(BUF_BASE + 0x100 + 32, 8)]),
        ("tlv_parse_version_flags", ROM_BASE + 0x00010620,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {BUF_BASE + 0x100: b"\x00" * 96, 0x00010178: STUB_RET0, syms["tlv_find_tag"]: STUB_RET0}),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
              BUF_BASE + 0x100: b"\x00" * 96,
              0x00010178: STUB_RET_VAL(BUF_BASE), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE),
              0x000100C0: STUB_RET_VAL(BUF_BASE + 2), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 2),
              0x0000FFD4: STUB_RET_VAL(4), syms["tlv_read_len"]: STUB_RET_VAL(4),
              0x00010538: STUB_RET_VAL(0x102), syms["version_parse_dotted"]: STUB_RET_VAL(0x102),
              0x00010108: STUB_RET0, syms["tlv_next_entry"]: STUB_RET0,
              0x00010250: STUB_RET1, syms["tlv_read_uint"]: STUB_RET1,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
              BUF_BASE + 0x100: b"\x00" * 96,
              0x00010178: STUB_RET_VAL(BUF_BASE), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE),
              0x000100C0: STUB_RET_VAL(BUF_BASE + 2), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 2),
              0x0000FFD4: STUB_RET_VAL(4), syms["tlv_read_len"]: STUB_RET_VAL(4),
              0x00010538: STUB_RET_VAL(0x102), syms["version_parse_dotted"]: STUB_RET_VAL(0x102),
              0x00010108: STUB_RET0, syms["tlv_next_entry"]: STUB_RET0,
              0x00010250: STUB_RET0, syms["tlv_read_uint"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x100 + 72, 16)]),
        ("tlv_init_header_desc", ROM_BASE + 0x00010CBC,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: b"\xAA" * 132,
             0x00010498: STUB_BX_LR, syms["tlv_read_str_8040"]: STUB_BX_LR,
             0x0001033C: STUB_RET0, syms["tlv_parse_u32_pair_8080"]: STUB_RET0,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: b"\xAA" * 132,
             0x00010498: STUB_BX_LR, syms["tlv_read_str_8040"]: STUB_BX_LR,
             0x0001033C: STUB_RET1, syms["tlv_parse_u32_pair_8080"]: STUB_RET1,
             0x00010300: STUB_RET1, syms["asn1_decode_80a0"]: STUB_RET1,
             0x00010620: STUB_RET1, syms["tlv_parse_version_flags"]: STUB_RET1,
             0x00010C30: STUB_RET1, syms["tlv_collect_tags_8010"]: STUB_RET1,
             0x000103F0: stub_log_add(0, 7), syms["tlv_read_tag_80e0"]: stub_log_add(0, 7),
          })],
         [(BUF_BASE + 0x100, 132), (CALL_LOG + 16, 4)]),
        ("pool_alloc_from_ranges", ROM_BASE + 0x000139B0,
         [((64,), {0xA402ED80: struct.pack("<I", 0)}),
          ((64,), {
              0xA402ED80: struct.pack("<6I", 1, 0x1111, 0, 0, 0, 128),
              0x00016FB8: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, 0xAABBCCDD),
              syms["PMC_Allocate_Partition"]: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, 0xAABBCCDD),
          }),
          ((200,), {0xA402ED80: struct.pack("<6I", 1, 0x1111, 0, 0, 0, 128), 0x00016FB8: STUB_RET1, syms["PMC_Allocate_Partition"]: STUB_RET1})],
         []),
        ("pool_alloc_or_fallback", ROM_BASE + 0x0001379C,
         [((0,), {}),
          ((-1,), {}),
          ((32,), {0x000139B0: STUB_RET_VAL(0xCAFE0000), syms["pool_alloc_from_ranges"]: STUB_RET_VAL(0xCAFE0000)}),
          ((32,), {0x000139B0: STUB_RET0, syms["pool_alloc_from_ranges"]: STUB_RET0, 0xA4028488: struct.pack("<I", 0x1111), 0x0000A360: ALLOC_OK_200}),
          ((32,), {0x000139B0: STUB_RET0, syms["pool_alloc_from_ranges"]: STUB_RET0, 0xA4028488: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET_VAL(-22), 0xA402CC5C: struct.pack("<I", 0)}),
          ((32,), {0x000139B0: STUB_RET0, syms["pool_alloc_from_ranges"]: STUB_RET0, 0xA4028488: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET_VAL(-99), 0x00009814: stub_log(0, 3), syms["fatal_error_handler"]: stub_log(0, 3)})],
         [(0xA402CC5C, 4), (CALL_LOG, 20)]),
        ("pool_free_by_range", ROM_BASE + 0x00013A30,
         [((0x500,), {0xA402ED80: struct.pack("<I", 0)}),
          ((0x500,), {0xA402ED80: struct.pack("<6I", 1, 0, 0x100, 0x600, 0, 0), 0x00016DE0: stub_log_add(0, 1), syms["PMC_Deallocate_Partition"]: stub_log_add(0, 1)}),
          ((0x900,), {0xA402ED80: struct.pack("<11I", 2, 0, 0x100, 0x200, 0, 0, 0, 0x800, 0xA00, 0, 0), 0x00016DE0: stub_log_add(0, 2), syms["PMC_Deallocate_Partition"]: stub_log_add(0, 2)}),
          ((0x700,), {0xA402ED80: struct.pack("<11I", 2, 0, 0x100, 0x200, 0, 0, 0, 0x800, 0xA00, 0, 0)})],
         [(CALL_LOG + 16, 4)]),
        ("RSA_free", ROM_BASE + 0x00018E70,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: b"\x00" * 72, BUF_BASE + 44: struct.pack("<I", 2), 0x0001A7C4: STUB_RET_VAL(1), syms["CRYPTO_add_lock"]: STUB_RET_VAL(1)}),
          ((BUF_BASE,), {
              BUF_BASE: b"\x00" * 72,
              BUF_BASE + 8: struct.pack("<I", BUF_BASE + 0x100),
              BUF_BASE + 12: struct.pack("<I", BUF_BASE + 0x200),
              BUF_BASE + 64: struct.pack("<I", 0x5555),
              BUF_BASE + 0x100 + 28: struct.pack("<I", INIT_CB_ADDR),
              BUF_BASE + 0x200: b"\x00" * 20,
              INIT_CB_ADDR: STUB_RET1,
              0x0001A7C4: STUB_RET0, syms["CRYPTO_add_lock"]: STUB_RET0,
              0x00009E48: STUB_RET1,
              0xA402FE44: struct.pack("<I", 0),
          })],
         [(0xA402FE44, 4)]),
        ("RSA_new", ROM_BASE + 0x00018F74,
         [((), {0xA402FE40: struct.pack("<I", 0x1111), 0x0000A360: STUB_RET1}),
          ((), {
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: ALLOC_OK_200,
              BUF_BASE + 0x200: b"\xAA" * 68,
              0x0001A8E0: STUB_RET1,
          }),
          ((), {
              0xA402FE40: struct.pack("<I", 0x1111),
              0x0000A360: ALLOC_OK_200,
              BUF_BASE + 0x200: b"\xAA" * 68,
              0x0001A8E0: STUB_RET0,
              0x00009E48: STUB_RET1,
              0xA402FE44: struct.pack("<I", 0),
          })],
         [(BUF_BASE + 0x200, 68), (0xA402FE44, 4)]),
        ("bn_expand2", ROM_BASE + 0x0001A348,
         [((BUF_BASE, 2), {BUF_BASE: struct.pack("<5I", 0x1111, 1, 4, 0, 0)}),
          ((BUF_BASE, 8), {BUF_BASE: struct.pack("<5I", 0x1111, 1, 4, 0, 0), 0x0001A2D4: STUB_RET0, syms["bn_expand_internal"]: STUB_RET0}),
          ((BUF_BASE, 8), {BUF_BASE: struct.pack("<5I", 0x1111, 1, 4, 0, 0), 0x0001A2D4: STUB_RET_VAL(0x2222), syms["bn_expand_internal"]: STUB_RET_VAL(0x2222), 0x00009E48: STUB_RET1, 0xA402FE44: struct.pack("<I", 0)})],
         [(BUF_BASE, 16), (0xA402FE44, 4)]),
        ("BN_add", ROM_BASE + 0x0001C050,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x20: struct.pack("<4I", 0, 0, 0, 1),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 1),
             0x0001BE50: STUB_RET1, syms["BN_uadd"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x20: struct.pack("<4I", 0, 0, 0, 1),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x0001BD10: STUB_RET1, syms["BN_usub"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x20: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 1),
             0x0001A008: STUB_RET1, syms["BN_ucmp"]: STUB_RET1,
             0x0001BD10: STUB_RET1, syms["BN_usub"]: STUB_RET1,
          })],
         [(BUF_BASE + 12, 4)]),
        ("BN_CTX_free", ROM_BASE + 0x0001C7DC,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: b"\x00" * 660, BUF_BASE + 644: struct.pack("<I", 1), 0x00009E48: STUB_RET1, 0xA402FE44: struct.pack("<I", 0)})],
         [(0xA402FE44, 4)]),
        ("BN_nnmod", ROM_BASE + 0x0001D5EC,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {BUF_BASE + 12: struct.pack("<I", 0), 0x0001C888: STUB_RET0}),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {BUF_BASE + 12: struct.pack("<I", 0), 0x0001C888: STUB_RET1}),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {BUF_BASE + 12: struct.pack("<I", 1), BUF_BASE + 0x40 + 12: struct.pack("<I", 0), 0x0001C888: STUB_RET1, 0x0001C050: STUB_RET_VAL(7), syms["BN_add"]: STUB_RET_VAL(7)})],
         []),
        ("BN_MONT_CTX_free", ROM_BASE + 0x0001D8F0,
         [((0,), {}),
          ((BUF_BASE,), {BUF_BASE: b"\x00" * 72, BUF_BASE + 64: struct.pack("<I", 1), 0x00009E48: STUB_RET1, 0xA402FE44: struct.pack("<I", 0)})],
         [(0xA402FE44, 4)]),
        ("BN_mul_word", ROM_BASE + 0x0001E350,
         [((BUF_BASE, 5), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 2, 0)}),
          ((BUF_BASE, 0), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 2, 2, 0), BUF_BASE + 0x100: struct.pack("<2I", 1, 2)}),
          ((BUF_BASE, 3), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 1, 0), BUF_BASE + 0x100: struct.pack("<I", 7), 0x0001C2A4: STUB_RET_VAL(9), syms["bn_mul_words"]: STUB_RET_VAL(9), 0x0001A348: STUB_RET0, syms["bn_expand2"]: STUB_RET0}),
          ((BUF_BASE, 3), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 2, 0), BUF_BASE + 0x100: struct.pack("<2I", 7, 0), 0x0001C2A4: STUB_RET_VAL(9), syms["bn_mul_words"]: STUB_RET_VAL(9)})],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 8)]),
        ("BN_mod_word", ROM_BASE + 0x0001E610,
         [((BUF_BASE, 3), {0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0}),
          ((BUF_BASE, 3), {0x0001C840: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x100), BUF_BASE + 0x100: b"\x00" * 660, 0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1, 0x0001C888: STUB_RET1, 0x00019F68: STUB_RET_VAL(11), syms["BN_get_word"]: STUB_RET_VAL(11)})],
         []),
    ]
    tests.extend(batch_g_tests)

    batch_h_tests = [
        ("Application_Initialize", ROM_BASE + 0x000096D0,
         [((0x1234,), {
             0x0000D034: STUB_RET_VAL(77),
             0x0000B608: STUB_RET0, syms["TCC_Create_Task"]: STUB_RET0,
             0xA402CAA8: struct.pack("<3I", 0, 0, 0),
          }),
          ((0x5678,), {
             0x0000D034: STUB_RET_VAL(88),
             0x0000B608: STUB_RET_VAL(3), syms["TCC_Create_Task"]: STUB_RET_VAL(3),
             0x00009814: stub_log_add(0, 9), syms["fatal_error_handler"]: stub_log_add(0, 9),
             0xA402CAA8: struct.pack("<3I", 0, 0, 0),
          })],
         [(0xA402A9F8, 4), (0xA402CAA4, 4), (0xA402CAA8 + 4, 8), (CALL_LOG + 16, 4)]),
        ("TCC_Task_Timeout", ROM_BASE + 0x0000B158,
         [((BUF_BASE,), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([5]),
             BUF_BASE + 104: struct.pack("<I", INIT_CB_ADDR),
             BUF_BASE + 108: struct.pack("<I", 0x42),
             BUF_BASE + 116: struct.pack("<I", 1),
             INIT_CB_ADDR: stub_log_add(0, 1),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000AF94: stub_log_add(0, 2), syms["TCC_Resume_Task"]: stub_log_add(0, 2),
          }),
          ((BUF_BASE,), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([5]),
             BUF_BASE + 116: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 116, 4), (CALL_LOG + 16, 4)]),
        ("IOC_Suspend_Driver", ROM_BASE + 0x00016AC8,
         [((1, 2, 3), {
             0xA402FB98: struct.pack("<I", BUF_BASE),
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 56: struct.pack("<I", 0x3333),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR,
             0x0000CBE0: stub_log_add(0, 1),
             0x0000CB00: STUB_RET_VAL(0x4444),
             0x0000AC8C: stub_log_add(0, 2), syms["TCC_Suspend_Task"]: stub_log_add(0, 2),
          })],
         [(BUF_BASE + 112, 4), (CALL_LOG + 16, 4)]),
        ("PMC_Deallocate_Partition", ROM_BASE + 0x00016DE0,
         [((BUF_BASE + 8,), {
             BUF_BASE: struct.pack("<2I", 0, BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"\x00" * 64,
             BUF_BASE + 0x100 + 36: struct.pack("<3I", 2, 3, 0x9999),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE + 8,), {
             BUF_BASE: struct.pack("<2I", 0, BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"\x00" * 64,
             BUF_BASE + 0x100 + 52: struct.pack("<2I", 1, BUF_BASE + 0x200),
             BUF_BASE + 0x200: struct.pack("<7I", 0, 0, 0, 0, 0x7777, 0, 1),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000A618: STUB_BX_LR, syms["CSC_Remove_From_List"]: STUB_BX_LR,
             0x0000AF94: STUB_RET1, syms["TCC_Resume_Task"]: STUB_RET1, 0x0000CA20: stub_log_add(0, 4),
          })],
         [(BUF_BASE, 4), (BUF_BASE + 0x100 + 36, 12), (BUF_BASE + 0x200 + 20, 8), (CALL_LOG + 16, 4)]),
        ("nand_find_erased_page", ROM_BASE + 0x000134BC,
         [((0x1000,), {0x00012564: STUB_RET_VAL(0x1000), syms["nand_block_align_down"]: STUB_RET_VAL(0x1000),
                       0x00012658: STUB_RET_VAL(0x200), syms["nand_get_block_size"]: STUB_RET_VAL(0x200),
                       0x0001379C: STUB_RET0, syms["pool_alloc_or_fallback"]: STUB_RET0}),
          ((0x1000,), {0x00012564: STUB_RET_VAL(0x1000), syms["nand_block_align_down"]: STUB_RET_VAL(0x1000),
                       0x00012658: STUB_RET_VAL(0x200), syms["nand_get_block_size"]: STUB_RET_VAL(0x200),
                       0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
                       0x0001379C: STUB_RET_VAL(BUF_BASE), syms["pool_alloc_or_fallback"]: STUB_RET_VAL(BUF_BASE),
                       BUF_BASE: struct.pack("<I", 0xFFFFFFFF),
                       0x00012868: STUB_RET_VAL(0x100), syms["nand_read_units"]: STUB_RET_VAL(0x100),
                       0x00013764: STUB_BX_LR, syms["dmc_free_if_in_pool"]: STUB_BX_LR})],
         []),
        ("ptt_read_last_entry", ROM_BASE + 0x00007968,
         [((BUF_BASE,), {BUF_BASE: b"\xAA" * 8,
                         0x00005DE4: STUB_RET_VAL(0x2000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x2000),
                         0x000134BC: STUB_RET_VAL(0x2000), syms["nand_find_erased_page"]: STUB_RET_VAL(0x2000)}),
          ((BUF_BASE,), {BUF_BASE: b"\xAA" * 8,
                         0x00005DE4: STUB_RET_VAL(0x2000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x2000),
                         0x000134BC: STUB_RET_M1, syms["nand_find_erased_page"]: STUB_RET_M1,
                         0x00012658: STUB_RET_VAL(0x400), syms["nand_get_block_size"]: STUB_RET_VAL(0x400),
                         0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
                         0x00012868: STUB_RET0, syms["nand_read_units"]: STUB_RET0})],
         [(BUF_BASE, 8)]),
        ("ptt_append_entry", ROM_BASE + 0x000079D0,
         [((BUF_BASE, BUF_BASE + 0x20), {BUF_BASE: b"12345678", BUF_BASE + 0x20: b"12345678"}),
          ((BUF_BASE, BUF_BASE + 0x20), {BUF_BASE: b"12345678", BUF_BASE + 0x20: b"ABCDEFGH",
                                         0x00005DE4: STUB_RET_VAL(0x2000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x2000),
                                         0x000134BC: STUB_RET_VAL(0x2100), syms["nand_find_erased_page"]: STUB_RET_VAL(0x2100),
                                         0x0001273C: STUB_RET_VAL(8), syms["nand_write_units"]: STUB_RET_VAL(8)})],
         [(BUF_BASE, 8)]),
        ("ptt_drv_ioctl", ROM_BASE + 0x00007A50,
         [((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE + 28: struct.pack("<I", BUF_BASE + 0x40), BUF_BASE + 0x40 + 76: struct.pack("<I", BUF_BASE + 0x80), BUF_BASE + 0x80: b"ABCDEFGH", BUF_BASE + 0x100: struct.pack("<5I", 1001, 0, 9, 9, BUF_BASE + 0x200)}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE + 28: struct.pack("<I", BUF_BASE + 0x40), BUF_BASE + 0x40 + 76: struct.pack("<I", BUF_BASE + 0x80), BUF_BASE + 0x80: struct.pack("<H", 0xBEEF), BUF_BASE + 0x100: struct.pack("<5I", 1003, 0, 9, 9, BUF_BASE + 0x200)}),
          ((BUF_BASE, BUF_BASE + 0x100), {BUF_BASE + 28: struct.pack("<I", BUF_BASE + 0x40), BUF_BASE + 0x40 + 76: struct.pack("<I", BUF_BASE + 0x80), BUF_BASE + 0x100: struct.pack("<5I", 999, 0, 9, 9, BUF_BASE + 0x200)})],
         [(BUF_BASE + 0x100, 16), (BUF_BASE + 0x200, 8)]),
        ("drv_init_all", ROM_BASE + 0x00011DDC,
         [((), {
             0x0001156C: STUB_RET_VAL(BUF_BASE), syms["drv_table_start"]: STUB_RET_VAL(BUF_BASE),
             0x00011550: STUB_RET_VAL(1), syms["drv_table_count"]: STUB_RET_VAL(1),
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"\x00" * 104,
             BUF_BASE + 0x100 + 8: struct.pack("<I", INIT_CB_ADDR),
             BUF_BASE + 0x100 + 16: struct.pack("<I", 1),
             0x00013480: STUB_BX_LR, syms["vic_choose_irq_map"]: STUB_BX_LR,
             0x0001695C: STUB_BX_LR, syms["dma_hisr_init"]: STUB_BX_LR,
             0xA4028360: struct.pack("<I", 0),
             0x0001195C: stub_log_add(0, 4), syms["console_puts_if_verbose"]: stub_log_add(0, 4),
          })],
         [(CALL_LOG + 16, 4)]),
        ("nand_write_skip_bad", ROM_BASE + 0x00012004,
         [((BUF_BASE, 0, 0x1000), {0x00005DE4: STUB_RET_VAL(0x4000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x4000)}),
          ((BUF_BASE, 8, 0x1000), {
             0x00005DE4: STUB_RET_VAL(0x4000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x4000),
             0x00012564: STUB_RET_VAL(0x1000), syms["nand_block_align_down"]: STUB_RET_VAL(0x1000),
             0x000126D0: STUB_RET0, syms["nand_raw_is_bad_block"]: STUB_RET0,
             0x00012658: STUB_RET_VAL(0x400), syms["nand_get_block_size"]: STUB_RET_VAL(0x400),
             0x0001273C: STUB_RET_VAL(8), syms["nand_write_units"]: STUB_RET_VAL(8),
          })],
         []),
        ("isrmgr_deinit", ROM_BASE + 0x00002B5C,
         [((), {0xA4029438: struct.pack("<I", 0)}),
          ((), {
             0xA4029438: struct.pack("<I", 1),
             0x000133E8: STUB_RET_VAL(8), syms["vic_get_irq_bit"]: STUB_RET_VAL(8),
             0x0000A840: STUB_RET0, syms["TCC_Register_LISR"]: STUB_RET0,
             0x0000B478: STUB_BX_LR, syms["TCC_Delete_HISR"]: STUB_BX_LR,
             0x0001337C: STUB_BX_LR, syms["vic_disable_irq"]: STUB_BX_LR,
             0x000099FC: STUB_RET0, 0x000098B4: STUB_RET0,
             0x00009AD0: STUB_RET0,
          })],
         [(0xA4029438, 16)]),
        ("isrmgr_register_slot", ROM_BASE + 0x00002C00,
         [((0, 0x1234, BUF_BASE), {0xA4029438: struct.pack("<I", 0)}),
          ((40, 0x1234, BUF_BASE), {0xA4029438: struct.pack("<I", 1)}),
          ((2, 0x1234, BUF_BASE), {
             0xA4029438: struct.pack("<I", 1),
             0xA4029438 + 24: struct.pack("<I", 0xABCD),
             0x000099FC: STUB_RET0, 0x000098B4: STUB_RET0,
             0x00002708: STUB_RET_VAL(7), syms["gpio_get_pin_number"]: STUB_RET_VAL(7),
          })],
         [(BUF_BASE, 4), (0xA4029438 + 20, 8)]),
        ("mf_read_dram_table", ROM_BASE + 0x00003124,
         [((BUF_BASE, BUF_BASE + 0x200), {
             BUF_BASE: struct.pack("<3I", BUF_BASE + 0x40, BUF_BASE + 0x80, 1),
             BUF_BASE + 0x40 + 32: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x80 + 28: struct.pack("<2I", 8, BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"12345678",
             BUF_BASE + 0x200: b"\x00" * 8,
          }),
          ((BUF_BASE, BUF_BASE + 0x200), {
             BUF_BASE: struct.pack("<3I", BUF_BASE + 0x40, BUF_BASE + 0x80, 3),
             BUF_BASE + 0x40 + 28: struct.pack("<2I", 8, 0x200),
             BUF_BASE + 0x80 + 28: struct.pack("<2I", 8, BUF_BASE + 0x100),
             BUF_BASE + 0x100: b"12345678",
             BUF_BASE + 0x200: bytes([1, 2, 3, 4, 5, 6, 7, 8]),
             0x00005DE4: STUB_RET_VAL(0x1000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x1000),
             0x00011EF0: STUB_RET1, syms["nand_read_skip_bad"]: STUB_RET1,
             0x00003F04: STUB_RET0, syms["nand_probe_otp_geom"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x200, 8)]),
        ("mf_load", ROM_BASE + 0x00003768,
         [((BUF_BASE,), {
             BUF_BASE + 20: struct.pack("<I", 0x1111),
             0x00005DA4: STUB_RET_VAL(16), syms["nand_part_cmd_get_size"]: STUB_RET_VAL(16),
             0x0000A360: STUB_RET1,
          }),
          ((BUF_BASE,), {
             BUF_BASE + 20: struct.pack("<I", 0x1111),
             0x00005DA4: STUB_RET_VAL(16), syms["nand_part_cmd_get_size"]: STUB_RET_VAL(16),
             0x00005DE4: STUB_RET_VAL(0x1000), syms["nand_part_cmd_get_start"]: STUB_RET_VAL(0x1000),
             0x0000A360: ALLOC_OK_200,
             BUF_BASE + 0x200: b"\xAA" * 16,
             0x00011EF0: STUB_RET0, syms["nand_read_skip_bad"]: STUB_RET0,
             0x00009E48: STUB_RET0,
          })],
         [(BUF_BASE + 0x200, 16)]),
        ("boot_enter_recovery", ROM_BASE + 0x0000D5DC,
         [((), {
             0x00008708: STUB_BX_LR, syms["console_printf"]: STUB_BX_LR,
             0x00013138: stub_log_add(0, 1),
             0x0000AF04: STUB_BX_LR, syms["TCC_Task_Sleep"]: STUB_BX_LR,
             0x0001317C: stub_log_add(0, 2), syms["wdog_sp805_init"]: stub_log_add(0, 2),
             0x0000F39C: stub_log_add(0, 4), syms["thunk_wait_on_key_reset"]: stub_log_add(0, 4),
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_run_mf_code", ROM_BASE + 0x0000D624,
         [((), {0x00002EA0: STUB_RET0, syms["mf_cmd_get_code_size"]: STUB_RET0}),
          ((), {
             0x00002EA0: STUB_RET_VAL(16), syms["mf_cmd_get_code_size"]: STUB_RET_VAL(16),
             0x000135C0: STUB_RET_VAL(0x1111), syms["pool_table_get"]: STUB_RET_VAL(0x1111),
             0x0000A360: ALLOC_OK_200,
             0x00002E64: STUB_RET0, syms["mf_cmd_read_code"]: STUB_RET0,
             0x0000E698: stub_log_add(0, 3), syms["call_fn_ptr"]: stub_log_add(0, 3),
             0x00009E48: STUB_RET0,
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_init_dram_table", ROM_BASE + 0x0000D760,
         [((), {
             0x00003048: STUB_RET0, syms["mf_cmd_get_dram_table_count"]: STUB_RET0,
             0x0000D67C: STUB_RET0, syms["fastboot_header_valid"]: STUB_RET0,
             0x00003D88: STUB_BX_LR, syms["sdram_cmd_init"]: STUB_BX_LR,
             0x00003D44: STUB_RET_VAL(64), syms["sdram_cmd_get_size_mb"]: STUB_RET_VAL(64),
             0x000110A4: STUB_BX_LR, syms["mmu_init_sdram_tables"]: STUB_BX_LR,
             0x00008708: stub_log_add(0, 5), syms["console_printf"]: stub_log_add(0, 5),
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_fastboot_resume", ROM_BASE + 0x0000D7F4,
         [((), {0x0000D2E0: STUB_RET_VAL(BUF_BASE), syms["fastboot_cache_get"]: STUB_RET_VAL(BUF_BASE),
                0x0000D67C: STUB_RET0, syms["fastboot_header_valid"]: STUB_RET0}),
          ((), {
             0x0000D2E0: STUB_RET_VAL(BUF_BASE), syms["fastboot_cache_get"]: STUB_RET_VAL(BUF_BASE),
             BUF_BASE + 8: struct.pack("<I", 0),
             0x0000D67C: STUB_RET1, syms["fastboot_header_valid"]: STUB_RET1,
             0x0000D6F8: STUB_RET1, syms["fastboot_verify_segments_crc"]: STUB_RET1,
             0x00008708: STUB_BX_LR, syms["console_printf"]: STUB_BX_LR,
             0x0000D32C: stub_log_add(0, 7), syms["fastboot_cache_clear"]: stub_log_add(0, 7),
          })],
         [(CALL_LOG + 16, 4)]),
        ("boot_sdram_memtest", ROM_BASE + 0x0000D888,
         [((), {0x00008708: STUB_BX_LR, syms["console_printf"]: STUB_BX_LR, 0x0000D034: STUB_RET0, 0x0000EE90: STUB_RET0, syms["sdram_run_memtest"]: STUB_RET0}),
          ((), {0x00008708: STUB_BX_LR, syms["console_printf"]: STUB_BX_LR, 0x0000D034: STUB_RET0, 0x0000EE90: STUB_RET_VAL(0xFE), syms["sdram_run_memtest"]: STUB_RET_VAL(0xFE)})],
         []),
        ("boot_xmodem_update_or_reboot", ROM_BASE + 0x0000D9A0,
         [((1, 2), {0x0000F800: STUB_BX_LR, syms["console_reset_and_flush"]: STUB_BX_LR, 0x0000E09C: STUB_RET0, syms["boot_xmodem_download"]: STUB_RET0, 0x0000F39C: stub_log_add(0, 1), syms["thunk_wait_on_key_reset"]: stub_log_add(0, 1)}),
          ((1, 2), {0x0000F800: STUB_BX_LR, syms["console_reset_and_flush"]: STUB_BX_LR, 0x0000E09C: STUB_RET1, syms["boot_xmodem_download"]: STUB_RET1, 0x0000F338: stub_log_add(0, 2), syms["boot_countdown_reboot"]: stub_log_add(0, 2)})],
         [(CALL_LOG + 16, 4)]),
        ("sys_create_mem_pools", ROM_BASE + 0x0000DD50,
         [((BUF_BASE,), {
             0x0000A214: STUB_RET0, syms["DMC_Create_Memory_Pool"]: STUB_RET0,
             0x0001357C: STUB_BX_LR, syms["pool_table_set_default"]: STUB_BX_LR,
             0x000135A8: STUB_BX_LR, syms["pool_table_set"]: STUB_BX_LR,
             0x00006F64: STUB_BX_LR, syms["pmu_set_direct_clock_reads"]: STUB_BX_LR,
             0x0001317C: STUB_RET_VAL(5), syms["wdog_sp805_init"]: STUB_RET_VAL(5),
             0x00011344: STUB_BX_LR, syms["mmu_set_l1_section"]: STUB_BX_LR,
          })],
         []),
        ("boot_load_and_exec_part", ROM_BASE + 0x0000E708,
         [((1, BUF_BASE), {0x0000EB3C: STUB_RET0, syms["nand_part_load_image"]: STUB_RET0, 0x00008708: stub_log_add(0, 1), syms["console_printf"]: stub_log_add(0, 1), 0xA402EC00: struct.pack("<I", 0x99)})],
         [(CALL_LOG + 16, 4)]),
        ("boot_print_device_id", ROM_BASE + 0x0000F144,
         [((), {0x0000F99C: STUB_BX_LR, syms["device_id_format"]: STUB_BX_LR, 0x00008708: stub_log_add(0, 3), syms["console_printf"]: stub_log_add(0, 3), 0xA402EC00: struct.pack("<I", 0x99)})],
         [(CALL_LOG + 16, 4)]),
        ("device_id_format", ROM_BASE + 0x0000F99C,
         [((BUF_BASE, 10), {BUF_BASE: b"\xAA" * 10}),
          ((BUF_BASE, 53), {
             BUF_BASE: b"\xAA" * 53,
             0x0000FAD8: STUB_RET_VAL(0x123), syms["device_get_id_prefix"]: STUB_RET_VAL(0x123),
             0x0000F91C: STUB_RET_VAL(4), syms["device_id_format_chip_hex"]: STUB_RET_VAL(4),
          })],
         [(BUF_BASE, 53)]),
        ("tlv_read_str_8040", ROM_BASE + 0x00010498,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {BUF_BASE + 0x100 + 112: b"\xAA" * 17, 0x00010178: STUB_RET0, syms["tlv_find_tag"]: STUB_RET0}),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE + 0x100 + 112: b"\xAA" * 17,
             BUF_BASE + 4: b"ABCD  ",
             0x00010178: STUB_RET_VAL(BUF_BASE), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE),
             0x0000FFD4: STUB_RET_VAL(6), syms["tlv_read_len"]: STUB_RET_VAL(6),
             0x000100C0: STUB_RET_VAL(BUF_BASE + 4), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 4),
          })],
         [(BUF_BASE + 0x100 + 112, 17)]),
        ("d2i_ASN1_INTEGER", ROM_BASE + 0x00019C50,
         [((BUF_BASE, BUF_BASE + 0x40, 16), {
             BUF_BASE + 0x40: struct.pack("<I", BUF_BASE + 0x80),
             0x00019368: STUB_RET_VAL(0x80), syms["ASN1_get_object"]: STUB_RET_VAL(0x80),
             0x0001A81C: STUB_BX_LR, syms["ERR_put_error"]: STUB_BX_LR,
          })],
         []),
        ("BN_set_bit", ROM_BASE + 0x0001A3A4,
         [((BUF_BASE, 5), {BUF_BASE: struct.pack("<3I", BUF_BASE + 0x100, 1, 2), BUF_BASE + 0x100: struct.pack("<2I", 0, 0)}),
          ((BUF_BASE, 35), {BUF_BASE: struct.pack("<3I", BUF_BASE + 0x100, 0, 2), BUF_BASE + 0x100: struct.pack("<2I", 0xAAAA, 0xBBBB)})],
         [(BUF_BASE, 12), (BUF_BASE + 0x100, 8)]),
        ("BN_mod_mul", ROM_BASE + 0x0001D66C,
         [((BUF_BASE, 1, 1, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET0, syms["BN_CTX_get"]: STUB_RET0,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
          })],
         []),
        ("BN_mod_mul_montgomery", ROM_BASE + 0x0001DBE0,
         [((BUF_BASE, 1, 1, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET0, syms["BN_CTX_get"]: STUB_RET0,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
          })],
         []),
    ]
    tests.extend(batch_h_tests)

    batch_i_tests = [
        ("rsa_priv_op_with_key", ROM_BASE + 0x00018074,
         [((3, 1, 2, BUF_BASE, BUF_BASE + 4, 0, 0), {0xA402FE44: struct.pack("<I", 0), 0x000187C4: STUB_BX_LR}),
          ((3, 1, 2, BUF_BASE, BUF_BASE + 4, 0, 0), {
             0xA402FE44: struct.pack("<I", 0),
             0x000187C4: struct.pack("<5I", 0xE59F3008, 0xE5803000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x100),
             0x00018E50: STUB_RET_VAL(8), syms["RSA_size"]: STUB_RET_VAL(8),
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
             0x00018DFC: STUB_RET_VAL(5), syms["RSA_private_encrypt"]: STUB_RET_VAL(5),
             0x00018E70: STUB_BX_LR, syms["RSA_free"]: STUB_BX_LR,
             BUF_BASE: struct.pack("<2I", 0, 0),
          })],
         [(BUF_BASE, 8), (0xA402FE44, 4)]),
        ("BN_bin2bn", ROM_BASE + 0x0001A444,
         [((BUF_BASE, 0, BUF_BASE + 0x100), {BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x200, 3, 4, 0)}),
          ((BUF_BASE, 5, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x01, 0x02, 0x03, 0x04, 0x05]),
             BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x200, 0, 4, 1),
             BUF_BASE + 0x200: b"\x00" * 16,
          }),
          ((BUF_BASE, 4, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x00, 0x00, 0x00, 0x00]),
             BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x200, 0, 4, 0),
             BUF_BASE + 0x200: b"\x00" * 16,
          })],
         [(BUF_BASE + 0x100, 16), (BUF_BASE + 0x200, 16)]),
        ("BN_uadd", ROM_BASE + 0x0001BE50,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 1),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x140, 1, 4, 0),
             BUF_BASE + 0x100: b"\x00" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0xFFFFFFFF, 0x00000005),
             BUF_BASE + 0x140: struct.pack("<I", 0x00000001),
             0x0001C528: STUB_RET1,
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_sub", ROM_BASE + 0x0001BF58,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", 0, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", 0, 2, 4, 1),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 1, 4, 0),
             0x0001BE50: STUB_RET1, syms["BN_uadd"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", 0, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", 0, 2, 4, 0),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 2, 4, 0),
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x0001BD10: STUB_RET1, syms["BN_usub"]: STUB_RET1,
          })],
         [(BUF_BASE + 12, 4)]),
        ("BN_add_word", ROM_BASE + 0x0001E3D4,
         [((BUF_BASE, 5), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 4, 0), BUF_BASE + 0x100: struct.pack("<4I", 0xFFFFFFFE, 0, 0, 0)}),
          ((BUF_BASE, 1), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 4, 1), BUF_BASE + 0x100: struct.pack("<4I", 1, 0, 0, 0)})],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_sub_word", ROM_BASE + 0x0001E4A8,
         [((BUF_BASE, 5), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 4, 0), BUF_BASE + 0x100: struct.pack("<4I", 3, 0, 0, 0)}),
          ((BUF_BASE, 1), {BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 2, 4, 0), BUF_BASE + 0x100: struct.pack("<4I", 0, 1, 0, 0)})],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_gcd", ROM_BASE + 0x0001EE20,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET0, syms["BN_CTX_get"]: STUB_RET0,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
          })],
         []),
        ("PMC_Allocate_Partition", ROM_BASE + 0x00016FB8,
         [((BUF_BASE, BUF_BASE + 0x80, 0), {
             BUF_BASE: b"\x00" * 64,
             BUF_BASE + 36: struct.pack("<3I", 2, 1, BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<I", 0xCAFE0000),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x80, 0), {
             BUF_BASE: b"\x00" * 64,
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          })],
         [(BUF_BASE + 36, 12), (BUF_BASE + 0x80, 4), (BUF_BASE + 0x100, 4)]),
        ("TMC_Timer_Expiration", ROM_BASE + 0x00017430,
         [((), {
             0xA402FD50: struct.pack("<I", 0),
             0xA402FD48: struct.pack("<I", 9),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR, 0x0000D088: STUB_BX_LR,
          }),
          ((), {
             0xA402FD50: struct.pack("<I", BUF_BASE),
             0xA402FCEC: struct.pack("<I", 10),
             BUF_BASE: struct.pack("<3I", 0, 25, 0),
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR, 0x0000D088: STUB_BX_LR,
             0x0000D04C: stub_log_add(0, 7),
          })],
         [(0xA402FD48, 4), (0xA402FCEC, 4), (BUF_BASE + 4, 4), (CALL_LOG + 16, 4)]),
        ("nand_write_spare_pages", ROM_BASE + 0x00004980,
         [((BUF_BASE, 1), {
             BUF_BASE: struct.pack("<5I", 0x77, 0x2000, 0, 0, 0) + struct.pack("<H", 2),
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             0x0000481C: STUB_RET0, syms["spi_nand_write_spare_page"]: STUB_RET0,
             0xA402EC00: struct.pack("<I", 0x99),
          }),
          ((BUF_BASE, 1), {
             BUF_BASE: struct.pack("<5I", 0x77, 0x2000, BUF_BASE + 0x100, 0, 1) + struct.pack("<H", 2),
             BUF_BASE + 0x100: b"\x00" * 128,
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 8, 16, 64, 4),
             0x0000481C: STUB_RET1, syms["spi_nand_write_spare_page"]: STUB_RET1,
             0xA402EC00: struct.pack("<I", 0x99),
          })],
         [(BUF_BASE + 20, 4)]),
        ("nand_read_pages_retry", ROM_BASE + 0x00005050,
         [((0x2000, BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200, 1), {
             BUF_BASE + 0x200: struct.pack("<H", 1),
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 4, 4, 64, 4),
             0x000120A0: STUB_RET_VAL(BUF_BASE + 0x300), syms["nand_get_handle"]: STUB_RET_VAL(BUF_BASE + 0x300),
             BUF_BASE + 0x300 + 20: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
             0x00004C10: STUB_RET0, syms["spi_nand_read_full_page"]: STUB_RET0,
             0x00009E48: STUB_RET0,
          })],
         [(BUF_BASE + 0x200, 2)]),
        ("nand_write_pages_spare", ROM_BASE + 0x0000520C,
         [((1, 0x2000, BUF_BASE, 0, 0, BUF_BASE + 0x100, 2), {
             BUF_BASE + 0x100: struct.pack("<H", 1),
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 4, 4, 64, 4),
             0x0000517C: STUB_BX_LR, syms["nand_spare_scatter"]: STUB_BX_LR,
             0x00004DB8: STUB_RET0,
             0xA402EC00: struct.pack("<I", 0x99),
          })],
         [(BUF_BASE + 0x100, 2)]),
        ("nand_read_pages_spare_retry", ROM_BASE + 0x00005480,
         [((1, 0x2000, BUF_BASE, 0, 0, BUF_BASE + 0x100, 2), {
             BUF_BASE + 0x100: struct.pack("<H", 1),
             0xA402A624: struct.pack("<I", 11) + b"\x00" * 4 + struct.pack("<4I", 4, 4, 64, 4),
             0x000120A0: STUB_RET_VAL(BUF_BASE + 0x300), syms["nand_get_handle"]: STUB_RET_VAL(BUF_BASE + 0x300),
             BUF_BASE + 0x300 + 20: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
             0x00004FC4: STUB_RET0, syms["spi_nand_read_page_ecc"]: STUB_RET0,
             0x00009E48: STUB_RET0,
          })],
         [(BUF_BASE + 0x100, 2)]),
        ("nand_read_skip_bad", ROM_BASE + 0x00011EF0,
         [((BUF_BASE, 0, 0x1000, 0, 100, 0), {
             0x000125D8: STUB_RET_VAL(4), syms["nand_get_block_count"]: STUB_RET_VAL(4),
             0x00012658: STUB_RET_VAL(0x1000), syms["nand_get_block_size"]: STUB_RET_VAL(0x1000),
          }),
          ((BUF_BASE, 8, 0x1000, 0, 100, INIT_CB_ADDR), {
             0x000125D8: STUB_RET_VAL(4), syms["nand_get_block_count"]: STUB_RET_VAL(4),
             0x00012658: STUB_RET_VAL(0x1000), syms["nand_get_block_size"]: STUB_RET_VAL(0x1000),
             0x00012564: STUB_RET_VAL(0x1000), syms["nand_block_align_down"]: STUB_RET_VAL(0x1000),
             0x000126D0: STUB_RET0, syms["nand_raw_is_bad_block"]: STUB_RET0,
             0x00012868: STUB_RET_VAL(8), syms["nand_read_units"]: STUB_RET_VAL(8),
             INIT_CB_ADDR: stub_log_add(0, 5),
          })],
         [(CALL_LOG + 16, 4)]),
        ("nand_write_units", ROM_BASE + 0x0001273C,
         [((0x1000, BUF_BASE, 0x100), {
             0x00012540: STUB_RET_VAL(0x1000), syms["nand_page_align_down"]: STUB_RET_VAL(0x1000),
             0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
             0x00012670: STUB_RET_VAL(4), syms["nand_pages_to_block_end"]: STUB_RET_VAL(4),
             0x000123E0: STUB_RET0, syms["nand_cmd_write_pages"]: STUB_RET0,
          }),
          ((0x1000, BUF_BASE, 0x100), {
             0x00012540: STUB_RET_VAL(0x1000), syms["nand_page_align_down"]: STUB_RET_VAL(0x1000),
             0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
             0x00012670: STUB_RET_VAL(4), syms["nand_pages_to_block_end"]: STUB_RET_VAL(4),
             0x000123E0: STUB_RET1, syms["nand_cmd_write_pages"]: STUB_RET1,
          })],
         []),
        ("sdram_drv_ioctl", ROM_BASE + 0x00003BC0,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE + 28: struct.pack("<I", 0),
             BUF_BASE + 0x100: struct.pack("<5I", 1002, 0, 9, 0, 0),
             0xA402A618: struct.pack("<2I", 0, 77),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE + 28: struct.pack("<I", 0),
             BUF_BASE + 0x100: struct.pack("<5I", 1005, 0, 9, 0, 0),
             0x00003A58: STUB_RET_VAL(0x4000000), syms["sdram_total_size"]: STUB_RET_VAL(0x4000000),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE + 28: struct.pack("<I", 0),
             BUF_BASE + 0x100: struct.pack("<5I", 999, 0, 9, 0, 0),
          })],
         [(BUF_BASE + 0x100, 16)]),
        ("nand_probe_otp_geom", ROM_BASE + 0x00003F04,
         [((), {
             0x00004C58: STUB_RET1, syms["spi_nand_read_otp_page1"]: STUB_RET1,
             0xA402EC00: struct.pack("<I", 0x99),
          })],
         [(0xA402A624, 60)]),
        ("uart_slot_init_irq", ROM_BASE + 0x00008540,
         [((5, 1), {0xA402EC00: struct.pack("<I", 0x99)}),
          ((0, 1), {0xA402A738 + 348: struct.pack("<I", 1), 0xA402EC00: struct.pack("<I", 0x99)})],
         []),
        ("xmodem_recv_stream", ROM_BASE + 0x0000F708,
         [((BUF_BASE, 256, BUF_BASE + 0x100, INIT_CB_ADDR), {
             0x0000F510: STUB_BX_LR, syms["console_drain_input"]: STUB_BX_LR,
             0x0000F410: STUB_RET0, syms["xmodem_send_nak"]: STUB_RET0,
             INIT_CB_ADDR: STUB_RET1,
          }),
          ((BUF_BASE, 256, BUF_BASE + 0x100, 0), {
             0x0000F510: STUB_BX_LR, syms["console_drain_input"]: STUB_BX_LR,
             0x0000F410: STUB_RET0, syms["xmodem_send_nak"]: STUB_RET0,
             0x0000F548: STUB_RET1, syms["xmodem_recv_packet"]: STUB_RET1,
          })],
         [(BUF_BASE + 0x100, 4)]),
        ("fmt_scientific_exp", ROM_BASE + 0x00015ACC,
         [((BUF_BASE, 1, 5, 0, 0, 0), {BUF_BASE: b"1.23\x00" + b"\x00" * 80, 0x00015878: STUB_BX_LR}),
          ((BUF_BASE, 1, -123, 0, 0, 2), {BUF_BASE: b"9.9\x00" + b"\x00" * 80, 0x00015878: STUB_BX_LR})],
         [(BUF_BASE, 16)]),
    ]
    tests.extend(batch_i_tests)

    batch_j_tests = [
        ("tlv_parse_header_desc", ROM_BASE + 0x00010D74,
         [((BUF_BASE, 16, BUF_BASE + 0x100), {0x00010CBC: STUB_RET0, syms["tlv_init_header_desc"]: STUB_RET0}),
          ((BUF_BASE, 16, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: b"\x00" * 132,
             0x00010CBC: STUB_RET1, syms["tlv_init_header_desc"]: STUB_RET1,
             0x00010178: STUB_RET0, syms["tlv_find_tag"]: STUB_RET0,
          }),
          # 0x8000 + 0x8200 + 0x8210 path
          ((BUF_BASE, 64, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0x00, 0x08, 1, 2, 3, 4, 5, 6, 7, 8,
                              0x82, 0x00, 0x04, 0xAA, 0xBB, 0xCC, 0xDD,
                              0x82, 0x10, 0x04, 0x11, 0x22, 0x33, 0x44]) + b"\x00" * 39,
             BUF_BASE + 0x100: b"\x55" * 132,
             0x00010CBC: STUB_RET1, syms["tlv_init_header_desc"]: STUB_RET1,
          }),
          # 0x8000 + 0x8070 (no 0x8200) path
          ((BUF_BASE, 64, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x80, 0x00, 0x04, 1, 2, 3, 4,
                              0x80, 0x70, 0x05, 0x99, 0x88, 0x77, 0x66, 0x55]) + b"\x00" * 49,
             BUF_BASE + 0x100: b"\x55" * 132,
             0x00010CBC: STUB_RET1, syms["tlv_init_header_desc"]: STUB_RET1,
          })],
         [(BUF_BASE + 0x100, 48)]),
        ("i2d_RSAPublicKey", ROM_BASE + 0x00018654,
         [((0, 0), {}),
          ((BUF_BASE, 0), {
             BUF_BASE + 12: struct.pack("<2I", BUF_BASE + 0x40, BUF_BASE + 0x80),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x80: struct.pack("<4I", 0, 0, 0, 1),
             0x00019F3C: STUB_RET_VAL(16),
             0x000191D8: STUB_RET_VAL(5), syms["ASN1_object_size"]: STUB_RET_VAL(5),
          }),
          ((BUF_BASE, BUF_BASE + 0x10), {
             BUF_BASE + 12: struct.pack("<2I", BUF_BASE + 0x40, BUF_BASE + 0x80),
             BUF_BASE + 0x10: struct.pack("<I", BUF_BASE + 0x180),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x80: struct.pack("<4I", 0, 0, 0, 1),
             0x00019F3C: STUB_RET_VAL(16),
             0x000191D8: STUB_RET_VAL(5), syms["ASN1_object_size"]: STUB_RET_VAL(5),
             0x000190CC: STUB_BX_LR, syms["ASN1_put_object"]: STUB_BX_LR,
             0x0000A360: STUB_RET1, syms["DMC_Allocate_Memory"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x10), {
             BUF_BASE + 12: struct.pack("<2I", BUF_BASE + 0x40, BUF_BASE + 0x80),
             BUF_BASE + 0x10: struct.pack("<I", BUF_BASE + 0x180),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x80: struct.pack("<4I", 0, 0, 0, 1),
             0x00019F3C: STUB_RET_VAL(16),
             0x000191D8: STUB_RET_VAL(5), syms["ASN1_object_size"]: STUB_RET_VAL(5),
             0x000190CC: STUB_BX_LR, syms["ASN1_put_object"]: STUB_BX_LR,
             0x0000A360: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
             syms["DMC_Allocate_Memory"]: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
             0x00019FAC: STUB_RET_VAL(2), syms["BN_bn2bin"]: STUB_RET_VAL(2),
             0x00019E44: struct.pack("<5I", 0xE5913000, 0xE2833004, 0xE5813000, 0xE3A00004, 0xE12FFF1E),
             syms["i2d_ASN1_INTEGER"]: struct.pack("<5I", 0xE5913000, 0xE2833004, 0xE5813000, 0xE3A00004, 0xE12FFF1E),
             0x00009E48: STUB_RET0, syms["DMC_Deallocate_Memory"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x10, 4)]),
        ("d2i_ASN1_UINTEGER", ROM_BASE + 0x000198E8,
         [((BUF_BASE, BUF_BASE + 0x40, 16), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x40: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 0x80: struct.pack("<3I", 0, 0, 0),
             0x00019368: STUB_RET_VAL(0x80), syms["ASN1_get_object"]: STUB_RET_VAL(0x80),
             0x0001A81C: STUB_BX_LR, syms["ERR_put_error"]: STUB_BX_LR,
          })],
         []),
        ("i2c_ASN1_INTEGER", ROM_BASE + 0x00019CE8,
         [((0, 0), {}),
          ((BUF_BASE, BUF_BASE + 0x20), {
             BUF_BASE: struct.pack("<3I", 0, 0, BUF_BASE + 0x40),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x80: b"\xAA" * 8,
          }),
          ((BUF_BASE, BUF_BASE + 0x20), {
             BUF_BASE: struct.pack("<3I", 3, 0, BUF_BASE + 0x40),
             BUF_BASE + 0x40: bytes([0x80, 0x01, 0x02]),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x80: b"\xAA" * 8,
          }),
          ((BUF_BASE, BUF_BASE + 0x20), {
             BUF_BASE: struct.pack("<3I", 3, 0x100, BUF_BASE + 0x40),
             BUF_BASE + 0x40: bytes([0x01, 0x02, 0x00]),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x80: b"\xAA" * 8,
          })],
         [(BUF_BASE + 0x20, 4), (BUF_BASE + 0x80, 8)]),
        ("RSA_padding_add_PKCS1_OAEP", ROM_BASE + 0x0001BBA4,
         [((BUF_BASE, 40, BUF_BASE + 0x100, 10), {}),
          ((BUF_BASE, 64, BUF_BASE + 0x100, 30), {}),
          ((BUF_BASE, 64, BUF_BASE + 0x100, 8), {
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: STUB_RET1,
          })],
         []),
        ("BN_usub", ROM_BASE + 0x0001BD10,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 1),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x140, 2, 4, 0),
             BUF_BASE + 0x100: b"\x00" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0x00000001, 0x00000005),
             BUF_BASE + 0x140: struct.pack("<2I", 0x00000002, 0x00000004),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 1),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x140, 2, 4, 0),
             BUF_BASE + 0x100: b"\x00" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0x11223344, 0x55667788),
             BUF_BASE + 0x140: struct.pack("<2I", 0x11223344, 0x55667788),
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_mul", ROM_BASE + 0x0001DD48,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 2, 4, 1),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 0, 4, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x140, 2, 4, 0),
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 1),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x140, 1, 4, 0),
             BUF_BASE + 0x100: struct.pack("<4I", 1, 2, 0, 0),
             BUF_BASE + 0x120: struct.pack("<2I", 3, 4),
             BUF_BASE + 0x140: struct.pack("<I", 5),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
             0x0001DC74: STUB_BX_LR, syms["bn_mul_normal"]: STUB_BX_LR,
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_rshift", ROM_BASE + 0x0001DE7C,
         [((BUF_BASE, BUF_BASE + 0x20, 5), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 1),
             BUF_BASE + 0x100: b"\x00" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0x12345678, 0x9ABCDEF0),
          }),
          ((BUF_BASE, BUF_BASE, 32), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 2, 4, 0),
             BUF_BASE + 0x100: struct.pack("<4I", 0x11112222, 0x33334444, 0x55, 0x66),
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_lshift", ROM_BASE + 0x0001DFE0,
         [((BUF_BASE, BUF_BASE + 0x20, 4), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 1),
             BUF_BASE + 0x100: b"\x00" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0x12345678, 0x9ABCDEF0),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, 32), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 2, 4, 0),
             BUF_BASE + 0x100: b"\xAA" * 16,
             BUF_BASE + 0x120: struct.pack("<2I", 0x11112222, 0x33334444),
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 16)]),
        ("BN_sqr", ROM_BASE + 0x0001E21C,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 3, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 0, 4, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 0, 10, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 4, 10, 0),
             BUF_BASE + 0x100: b"\x00" * 40,
             BUF_BASE + 0x120: struct.pack("<4I", 1, 2, 3, 4),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x200), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x200),
             0x0001E144: STUB_BX_LR, syms["bn_sqr_normal"]: STUB_BX_LR,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x100, 32)]),
        ("euclid", ROM_BASE + 0x0001ECDC,
         [((BUF_BASE, BUF_BASE + 0x20), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 0, 4, 0),
             BUF_BASE + 0x100: struct.pack("<I", 7),
          }),
          ((BUF_BASE, BUF_BASE + 0x20), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x100, 1, 4, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x120, 1, 4, 0),
             BUF_BASE + 0x100: struct.pack("<I", 12),
             BUF_BASE + 0x120: struct.pack("<I", 8),
          })],
         [(BUF_BASE, 16), (BUF_BASE + 0x20, 16), (BUF_BASE + 0x100, 8), (BUF_BASE + 0x120, 8)]),
        ("DMC_Create_Memory_Pool", ROM_BASE + 0x0000A214,
         [((BUF_BASE, BUF_BASE + 0x80, BUF_BASE + 0x100, 128, 30, 6), {
             BUF_BASE: b"\x00" * 68,
             BUF_BASE + 0x80: b"TESTPOOL",
             BUF_BASE + 0x100: b"\x00" * 128,
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000A570: STUB_BX_LR, syms["CSC_Place_On_List"]: STUB_BX_LR,
             0xA402F720: struct.pack("<I", 5),
          })],
         [(BUF_BASE, 68), (BUF_BASE + 0x100, 128), (0xA402F720, 4)]),
        ("TCC_Terminate_Task", ROM_BASE + 0x0000B29C,
         [((BUF_BASE,), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([12]),
             0xA402FB98: struct.pack("<I", 0x9999),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
          }),
          ((BUF_BASE,), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([1]),
             BUF_BASE + 104: struct.pack("<I", INIT_CB_ADDR),
             BUF_BASE + 108: struct.pack("<I", 0x55),
             BUF_BASE + 116: struct.pack("<I", 1),
             INIT_CB_ADDR: stub_log_add(0, 3),
             0xA402FB98: struct.pack("<I", 0x9999),
             0x0000C8E0: STUB_BX_LR, 0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x000172C4: STUB_BX_LR, syms["TMC_Stop_Task_Timer"]: STUB_BX_LR,
          })],
         [(BUF_BASE + 24, 1), (BUF_BASE + 116, 4), (CALL_LOG + 16, 4)]),
        ("TMC_Start_Timer", ROM_BASE + 0x000172D4,
         [((BUF_BASE, 50), {
             BUF_BASE: b"\x00" * 24,
             0xA402FD50: struct.pack("<I", 0),
             0xA402FCEC: struct.pack("<I", 0),
             0xA402FD68: struct.pack("<I", 0),
             0x0000D04C: stub_log_add(0, 1),
          }),
          ((BUF_BASE, 0), {
             BUF_BASE: b"\x00" * 24,
             0xA402FD50: struct.pack("<I", 0),
             0xA402FCEC: struct.pack("<I", 0),
             0xA402FD68: struct.pack("<I", 0),
          })],
         [(BUF_BASE, 20), (0xA402FD50, 4), (0xA402FCEC, 4), (0xA402FD68, 4), (CALL_LOG + 16, 4)]),
        ("nand_read_units", ROM_BASE + 0x00012868,
         [((0x1000, BUF_BASE, 0x200), {
             0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
             0x00012670: STUB_RET_VAL(4), syms["nand_pages_to_block_end"]: STUB_RET_VAL(4),
             0x00012440: STUB_RET0, syms["nand_cmd_read_pages"]: STUB_RET0,
          }),
          ((0x1000, BUF_BASE, 0x200), {
             0x00012638: STUB_RET_VAL(0x100), syms["nand_get_page_size"]: STUB_RET_VAL(0x100),
             0x00012670: STUB_RET_VAL(4), syms["nand_pages_to_block_end"]: STUB_RET_VAL(4),
             0x00012440: STUB_RET1, syms["nand_cmd_read_pages"]: STUB_RET1,
          })],
         []),
    ]
    tests.extend(batch_j_tests)

    batch_k_tests = [
        ("isrmgr_init", ROM_BASE + 0x00002C7C,
         [((), {0xA4029438: struct.pack("<I", 1)}),
          ((), {
             0xA4029438: struct.pack("<I", 0),
             0xA402956C: bytes([2]),
             0x0000B518: STUB_RET0, syms["TCC_Create_HISR"]: STUB_RET0,
             0x0000992C: STUB_RET0, syms["SMC_Create_Semaphore"]: STUB_RET0,
             0x000133E8: STUB_RET_VAL(8), syms["vic_get_irq_bit"]: STUB_RET_VAL(8),
             0x0000A840: STUB_RET0, syms["TCC_Register_LISR"]: STUB_RET0,
             0x00013354: STUB_BX_LR, syms["vic_select_irq"]: STUB_BX_LR,
             0x00013308: STUB_BX_LR, syms["vic_enable_irq"]: STUB_BX_LR,
          })],
         [(0xA4029438, 16)]),
        ("xmodem_recv_packet", ROM_BASE + 0x0000F548,
         [((BUF_BASE, 100, 1, 0), {0x0000F510: STUB_BX_LR, syms["console_drain_input"]: STUB_BX_LR}),
          ((BUF_BASE, 2048, 1, INIT_CB_ADDR), {INIT_CB_ADDR: STUB_RET1}),
          ((BUF_BASE, 2048, 1, 0), {
             0x0000F43C: struct.pack("<5I", 0xE3A03004, 0xE5C03000, 0xE3A00001, 0xE12FFF1E, 0),
             syms["console_read_byte_timeout"]: struct.pack("<5I", 0xE3A03004, 0xE5C03000, 0xE3A00001, 0xE12FFF1E, 0),
             0x0000F418: STUB_BX_LR, syms["xmodem_send_ack"]: STUB_BX_LR,
          })],
         []),
        ("mmu_init_sdram_tables", ROM_BASE + 0x000110A4,
         [((), {
             0x00010FD4: STUB_RET_VAL(64), syms["sdram_size_mb_clamped"]: STUB_RET_VAL(64),
             0x000112B8: STUB_BX_LR, syms["zero_u32_array"]: STUB_BX_LR,
             0x00010F88: STUB_RET_VAL(2), syms["div_ceil_64k"]: STUB_RET_VAL(2),
             0x00010F98: STUB_BX_LR, syms["fill_64k_pages"]: STUB_BX_LR,
             0x00011344: STUB_BX_LR, syms["mmu_set_l1_section"]: STUB_BX_LR,
             0x00011060: STUB_BX_LR, syms["mmu_unmap_ap0_sections"]: STUB_BX_LR,
          }),
          # Real table helpers: compare all three L2 tables and the 16 words below them.
          ((), {
             0x00010FD4: STUB_RET_VAL(64), syms["sdram_size_mb_clamped"]: STUB_RET_VAL(64),
             0x00011344: stub_log_add(0, 1), syms["mmu_set_l1_section"]: stub_log_add(0, 1),
             0x00011060: STUB_BX_LR, syms["mmu_unmap_ap0_sections"]: STUB_BX_LR,
             0xA402DFC0: b"\x5A" * 0xC40,
          })],
         [(0xA402DFC0, 0xC40), (CALL_LOG + 16, 4)]),
        ("mf_verify_signed_block", ROM_BASE + 0x000032B0,
         [((BUF_BASE, BUF_BASE + 0x40), {
             BUF_BASE + 0x40: struct.pack("<I", 128),
             0x000100D8: STUB_RET_VAL(0x1234), syms["read_be16_mask"]: STUB_RET_VAL(0x1234),
             0xA402EC00: struct.pack("<I", 0x99),
          }),
          ((0, BUF_BASE + 0x40), {
             BUF_BASE + 0x40: struct.pack("<I", 128),
             0x000100D8: STUB_RET_VAL(0x5000), syms["read_be16_mask"]: STUB_RET_VAL(0x5000),
             0xA402EC00: struct.pack("<I", 0x99),
          })],
         []),
        ("tlv_verify_cert_header", ROM_BASE + 0x000107A4,
         [((832, BUF_BASE, 64), {
             0x000100D8: STUB_RET_VAL(100), syms["read_be16_mask"]: STUB_RET_VAL(100),
             0xA402EC00: struct.pack("<I", 0x99),
          }),
          ((832, BUF_BASE, 64), {
             0x000100D8: STUB_RET_VAL(832), syms["read_be16_mask"]: STUB_RET_VAL(832),
             0x00010108: STUB_RET0, syms["tlv_next_entry"]: STUB_RET0,
             0xA402EC00: struct.pack("<I", 0x99),
          }),
          # Full valid path: boot_get_stage=0, auth_get_entry non-NULL, crypto_verify_sig_sizes returns 0 and 0x80
          ((832, BUF_BASE, 64), {
             BUF_BASE: bytes([0x03, 0x40, 0x0C, 0x02, 0x70, 0x01, 0x02, 0x02, 0x90, 0x03, 0xAA, 0xBB, 0xCC]) + b"\x00" * 51,
             0xA4029400: struct.pack("<6I", 0, 0, BUF_BASE + 0x200, 0, 0, 0),
             0xA402EC00: struct.pack("<I", 0x99),
             0x0000153C: STUB_BX_LR, syms["sha256_reset"]: STUB_BX_LR,
             0x00001388: STUB_RET0, syms["sha256_update"]: STUB_RET0,
             0x00001420: STUB_RET0, syms["sha256_final"]: STUB_RET0,
             0x0000FF90: STUB_RET0, syms["crypto_verify_sig_sizes"]: STUB_RET0,
          }),
          ((832, BUF_BASE, 64), {
             BUF_BASE: bytes([0x03, 0x40, 0x0C, 0x02, 0x70, 0x01, 0x02, 0x02, 0x90, 0x03, 0xAA, 0xBB, 0xCC]) + b"\x00" * 51,
             0xA4029400: struct.pack("<6I", 0, 0, BUF_BASE + 0x200, 0, 0, 0),
             0xA402EC00: struct.pack("<I", 0x99),
             0x0000153C: STUB_BX_LR, syms["sha256_reset"]: STUB_BX_LR,
             0x00001388: STUB_RET0, syms["sha256_update"]: STUB_RET0,
             0x00001420: STUB_RET0, syms["sha256_final"]: STUB_RET0,
             0x0000FF90: STUB_RET_VAL(0x80), syms["crypto_verify_sig_sizes"]: STUB_RET_VAL(0x80),
          }),
          # boot_get_stage != 0 (uses auth_get_root_table)
          ((832, BUF_BASE, 64), {
             BUF_BASE: bytes([0x03, 0x40, 0x0C, 0x02, 0x70, 0x01, 0x02, 0x02, 0x90, 0x03, 0xAA, 0xBB, 0xCC]) + b"\x00" * 51,
             0xA4029400: struct.pack("<6I", 0, 0, 0, BUF_BASE + 0x200, 0, 0),
             0xA402EC00: struct.pack("<I", 0x99),
             0x0000DF6C: STUB_RET1, syms["boot_get_stage"]: STUB_RET1,
             0x0000153C: STUB_BX_LR, syms["sha256_reset"]: STUB_BX_LR,
             0x00001388: STUB_RET0, syms["sha256_update"]: STUB_RET0,
             0x00001420: STUB_RET0, syms["sha256_final"]: STUB_RET0,
             0x0000FF90: STUB_RET0, syms["crypto_verify_sig_sizes"]: STUB_RET0,
          })],
         []),
        ("rsa_verify_pkcs1_digest", ROM_BASE + 0x00017EF8,
         [((1, BUF_BASE, 20, BUF_BASE + 0x40, 64, 0, 0), {0x00018C1C: STUB_BX_LR, syms["d2i_RSAPublicKey"]: STUB_BX_LR}),
          ((1, BUF_BASE, 20, BUF_BASE + 0x40, 64, 0, 0), {
             0x00018C1C: struct.pack("<5I", 0xE59F3008, 0xE5803000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x100),
             syms["d2i_RSAPublicKey"]: struct.pack("<5I", 0xE59F3008, 0xE5803000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x100),
             0x00018E50: STUB_RET_VAL(32), syms["RSA_size"]: STUB_RET_VAL(32),
             0x00018E70: STUB_BX_LR, syms["RSA_free"]: STUB_BX_LR,
          })],
         []),
        ("rsa_sign_digest_info", ROM_BASE + 0x00018160,
         [((1, BUF_BASE, 20, BUF_BASE + 0x40, BUF_BASE + 0x44, 0, 0), {0x000187C4: STUB_BX_LR}),
          ((1, BUF_BASE, 20, BUF_BASE + 0x40, BUF_BASE + 0x44, 0, 0), {
             0x000187C4: struct.pack("<5I", 0xE59F3008, 0xE5803000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x100),
             0x000183FC: STUB_RET0, syms["OBJ_nid2obj"]: STUB_RET0,
             0x00018E70: STUB_BX_LR, syms["RSA_free"]: STUB_BX_LR,
          })],
         []),
        ("i2d_RSAPrivateKey", ROM_BASE + 0x00018488,
         [((0, 0), {}),
          ((BUF_BASE, 0), {
             BUF_BASE: b"\x00" * 48,
             BUF_BASE + 12: struct.pack("<8I", BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             0x00019E44: STUB_RET_VAL(3), syms["i2d_ASN1_INTEGER"]: STUB_RET_VAL(3),
             0x00019F3C: STUB_RET_VAL(16),
             0x000191D8: STUB_RET_VAL(5), syms["ASN1_object_size"]: STUB_RET_VAL(5),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: b"\x00" * 48,
             BUF_BASE + 12: struct.pack("<8I", BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40, BUF_BASE + 0x40),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x100: struct.pack("<I", BUF_BASE + 0x180),
             0x00019E44: struct.pack("<5I", 0xE5913000, 0xE2833004, 0xE5813000, 0xE3A00004, 0xE12FFF1E),
             syms["i2d_ASN1_INTEGER"]: struct.pack("<5I", 0xE5913000, 0xE2833004, 0xE5813000, 0xE3A00004, 0xE12FFF1E),
             0x00019F3C: STUB_RET_VAL(16),
             0x000191D8: STUB_RET_VAL(5), syms["ASN1_object_size"]: STUB_RET_VAL(5),
             0x000190CC: STUB_BX_LR, syms["ASN1_put_object"]: STUB_BX_LR,
             0x0000A360: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
             syms["DMC_Allocate_Memory"]: struct.pack("<5I", 0xE59F3008, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x200),
             0x00019FAC: STUB_RET_VAL(2), syms["BN_bn2bin"]: STUB_RET_VAL(2),
             0x00009E48: STUB_RET0, syms["DMC_Deallocate_Memory"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x100, 4)]),
        ("TCC_Resume_Task", ROM_BASE + 0x0000AF94,
         [((BUF_BASE, 5), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([3]),
             0x0000C8E0: STUB_BX_LR,
          }),
          ((BUF_BASE, 5), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([5]),
             BUF_BASE + 25: bytes([1]),
             0x0000C8E0: STUB_BX_LR,
          }),
          # reason != task[24], reason==1, task[89]==reason, task[90]!=0, task[116]!=0
          ((BUF_BASE, 1), {
             BUF_BASE: b"\x00" * 140,
             BUF_BASE + 24: bytes([3, 1]),
             BUF_BASE + 89: bytes([1, 2]),
             BUF_BASE + 116: struct.pack("<I", 0x1234),
             0x0000C8E0: STUB_BX_LR,
             0x000172C4: STUB_BX_LR, syms["TMC_Stop_Task_Timer"]: STUB_BX_LR,
          }),
          # Ready queue empty, task[26] < TCD_Highest_Priority, TCD_Execute_Task != 0, cur_thread == "TASK"
          ((BUF_BASE, 5), {
             BUF_BASE: b"\x00" * 140,
             BUF_BASE + 24: bytes([5, 0, 10]),
             BUF_BASE + 76: struct.pack("<I", 0x04),
             BUF_BASE + 80: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 84: struct.pack("<I", BUF_BASE + 0x210),
             BUF_BASE + 88: bytes([0x20]),
             BUF_BASE + 104: struct.pack("<4I", 1, 2, 3, 4),
             BUF_BASE + 0x200: struct.pack("<I", 0),
             BUF_BASE + 0x210: struct.pack("<I", 0x01),
             BUF_BASE + 0x300 + 27: bytes([1]),
             BUF_BASE + 0x400 + 12: struct.pack("<I", 0x5441534B),
             0xA402FC4C: struct.pack("<I", 50),
             0xA402FC50: struct.pack("<I", BUF_BASE + 0x300),
             0xA402FC5C: struct.pack("<I", 0x10),
             0xA402FB98: struct.pack("<I", BUF_BASE + 0x400),
             0x0000C8E0: STUB_BX_LR,
             0x0000C748: STUB_BX_LR,
             0x000172C4: STUB_BX_LR, syms["TMC_Stop_Task_Timer"]: STUB_BX_LR,
          }),
          # Ready queue non-empty (circular append)
          ((BUF_BASE, 5), {
             BUF_BASE: b"\x00" * 140,
             BUF_BASE + 24: bytes([5, 0, 10]),
             BUF_BASE + 80: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x200: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300 + 68: struct.pack("<2I", BUF_BASE + 0x300, BUF_BASE + 0x300),
             0x0000C8E0: STUB_BX_LR,
          }),
          # TCD_Execute_Task == 0 path
          ((BUF_BASE, 5), {
             BUF_BASE: b"\x00" * 140,
             BUF_BASE + 24: bytes([5, 0, 10]),
             BUF_BASE + 76: struct.pack("<I", 0x08),
             BUF_BASE + 80: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 84: struct.pack("<I", BUF_BASE + 0x210),
             BUF_BASE + 88: bytes([0x40]),
             BUF_BASE + 0x200: struct.pack("<I", 0),
             0xA402FC4C: struct.pack("<I", 50),
             0xA402FC50: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR,
             0x0000C748: STUB_BX_LR,
          })],
         [(BUF_BASE, 128), (BUF_BASE + 0x200, 20), (BUF_BASE + 0x300 + 68, 8)]),
        ("TCC_Create_Task", ROM_BASE + 0x0000B608,
         [((BUF_BASE, BUF_BASE + 0x100, 0x1234, 0, 0, BUF_BASE + 0x200, 1024, 20, 5, 10, 0), {
             BUF_BASE: b"\x00" * 160,
             BUF_BASE + 0x100: b"TASKNAME",
             0x0000C8E0: STUB_BX_LR, 0x0000C748: STUB_BX_LR,
             0x00017228: STUB_BX_LR, syms["TMC_Init_Task_Timer"]: STUB_BX_LR,
             0x0000CB18: STUB_BX_LR, 0x0000CB80: STUB_BX_LR,
             0x0000A570: STUB_BX_LR, syms["CSC_Place_On_List"]: STUB_BX_LR,
             0xA402FC60: struct.pack("<I", 2),
          })],
         [(BUF_BASE, 152), (0xA402FC60, 4)]),
        ("TCC_Suspend_Task", ROM_BASE + 0x0000AC8C,
         [((BUF_BASE, 1, 0, 0, -1), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([5]),
             0xA402FB98: struct.pack("<I", BUF_BASE),
             0x0000C8E0: STUB_BX_LR,
          }),
          ((BUF_BASE, 6, 0x1111, 0x2222, -1), {
             BUF_BASE: b"\x00" * 128,
             BUF_BASE + 24: bytes([0]),
             BUF_BASE + 26: bytes([5]),
             BUF_BASE + 72: struct.pack("<I", BUF_BASE),
             BUF_BASE + 80: struct.pack("<I", BUF_BASE + 0x100),
             BUF_BASE + 84: struct.pack("<I", BUF_BASE + 0x104),
             BUF_BASE + 88: bytes([1]),
             BUF_BASE + 76: struct.pack("<I", 1),
             BUF_BASE + 0x100: struct.pack("<I", BUF_BASE),
             BUF_BASE + 0x104: bytes([1]),
             0xA402FB98: struct.pack("<I", 0x9999),
             0xA402FC5C: struct.pack("<I", 1),
             0xA402FC4C: struct.pack("<I", 5),
             0xA402FC50: struct.pack("<I", 0),
             0x0000C8E0: STUB_BX_LR,
          })],
         [(BUF_BASE + 24, 2), (BUF_BASE + 104, 8), (0xA402FC4C, 4), (0xA402FC5C, 4)]),
    ]
    tests.extend(batch_k_tests)

    batch_l_tests = [
        ("boot_xmodem_download", ROM_BASE + 0x0000E09C,
         [((0, BUF_BASE + 0x100, 0, 0), {
             BUF_BASE + 0x100: b"os\x00",
             0x000135C0: STUB_RET_VAL(0x1111), syms["pool_table_get"]: STUB_RET_VAL(0x1111),
             0x00005DA4: STUB_RET_VAL(128), syms["nand_part_cmd_get_size"]: STUB_RET_VAL(128),
             0x0000A360: STUB_RET1,
             0x00008708: stub_log_add(0, 3), syms["console_printf"]: stub_log_add(0, 3),
          }),
          ((1, BUF_BASE + 0x100, 0, 0), {
             BUF_BASE + 0x100: b"os\x00",
             0x00005DA4: STUB_RET_VAL(128), syms["nand_part_cmd_get_size"]: STUB_RET_VAL(128),
             0x0000F708: STUB_RET1, syms["xmodem_recv_stream"]: STUB_RET1,
             0x00008708: STUB_BX_LR, syms["console_printf"]: STUB_BX_LR,
             0x10000000: b"\xAA" * 128,
          })],
         [(CALL_LOG + 16, 4), (0x10000000, 128)]),
        ("d2i_RSAPublicKey", ROM_BASE + 0x00018C1C,
         [((BUF_BASE, BUF_BASE + 0x40, 16), {
             BUF_BASE: struct.pack("<I", 0),
             BUF_BASE + 0x40: struct.pack("<I", BUF_BASE + 0x100),
             0x00018F74: STUB_RET0, syms["RSA_new"]: STUB_RET0,
          }),
          ((BUF_BASE, BUF_BASE + 0x40, 16), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x40: struct.pack("<I", BUF_BASE + 0x100),
             0x000194A0: STUB_RET0, syms["asn1_GetSequence"]: STUB_RET0,
          })],
         []),
        ("RSA_eay_public_decrypt", ROM_BASE + 0x0001ACC4,
         [((16, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, 1), {
             0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0,
          })],
         []),
        ("RSA_eay_private_decrypt", ROM_BASE + 0x0001AEF0,
         [((16, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, 1), {
             0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0,
          })] + [
          ((16, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, pad_mode), {
             BUF_BASE + 0x80: struct.pack("<13I", 0, 0, BUF_BASE + 0x300, BUF_BASE + 0x340, 0, BUF_BASE + 0x360,
                                          0 if pad_mode == 1 else 1, 1, 1, 1, 1, 0, 0),
             BUF_BASE + 0x300 + 16: struct.pack("<2I", BUF_BASE + 0x600, BUF_BASE + 0x600),
             BUF_BASE + 0x600: STUB_RET1,
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0001C840: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x100),
             0x00019F3C: STUB_RET_VAL(128), syms["BN_num_bits"]: STUB_RET_VAL(128),
             0x0000A360: ALLOC_OK_200,
             0x0001A444: STUB_RET1, syms["BN_bin2bn"]: STUB_RET1,
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x00019FAC: STUB_RET_VAL(12), syms["BN_bn2bin"]: STUB_RET_VAL(12),
             0x0001B660: STUB_RET_VAL(11), syms["RSA_padding_check_PKCS1_type_2"]: STUB_RET_VAL(11),
             0x0001B5B8: STUB_RET_VAL(12), syms["RSA_padding_check_SSLv23"]: STUB_RET_VAL(12),
             0x0001B8B0: STUB_RET_VAL(13), syms["RSA_padding_check_none"]: STUB_RET_VAL(13),
             0x0001B9D0: STUB_RET_VAL(14), syms["RSA_padding_check_PKCS1_OAEP"]: STUB_RET_VAL(14),
             0x0001C7DC: STUB_BX_LR, syms["BN_CTX_free"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
             0x00009E48: STUB_RET0,
          }) for pad_mode in (1, 2, 3, 4, 99)],
         []),
        ("RSA_padding_check_PKCS1_OAEP", ROM_BASE + 0x0001B9D0,
         [((BUF_BASE, 16, BUF_BASE + 0x40, 16, 40), {}),
          ((BUF_BASE, 16, BUF_BASE + 0x40, 16, 64), {
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: STUB_RET1,
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x40, 47, 48), {
             0xA402FE40: struct.pack("<I", 0x1111),
             0xA402FE44: struct.pack("<I", 0),
             0x0000A360: ALLOC_OK_200,
             0x0001B908: stub_log_add(0, 1), syms["MGF1"]: stub_log_add(0, 1),
             0x00018380: STUB_RET1, syms["SHA1"]: STUB_RET1,
             0x00009E48: STUB_RET1,
             BUF_BASE + 0x40: bytes(range(1, 65)),
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x40, 45, 48), {
             0xA402FE40: struct.pack("<I", 0x1111),
             0xA402FE44: struct.pack("<I", 0),
             0x0000A360: ALLOC_OK_200,
             0x0001B908: STUB_RET0, syms["MGF1"]: STUB_RET0,
             0x00018380: STUB_RET1, syms["SHA1"]: STUB_RET1,
             0x00009E48: STUB_RET0,
             BUF_BASE + 0x40: bytes(range(1, 65)),
          }),
          ((BUF_BASE, 16, BUF_BASE + 0x40, 50, 48), {
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0000A360: ALLOC_OK_200,
             0x0001B908: STUB_RET0, syms["MGF1"]: STUB_RET0,
             0x00018380: STUB_RET1, syms["SHA1"]: STUB_RET1,
             0x00009E48: STUB_RET0,
             BUF_BASE + 0x40: bytes(range(1, 65)),
          })],
         [(0xA402FE44, 4), (BUF_BASE + 0x200, 27)]),
        ("BN_MONT_CTX_set", ROM_BASE + 0x0001D72C,
         [((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200), {
             0x0001A5BC: STUB_RET0, syms["BN_copy"]: STUB_RET0,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200), {
             BUF_BASE: b"\x00" * 76,
             BUF_BASE + 0x100: struct.pack("<4I", BUF_BASE + 0x300, 1, 2, 0),
             BUF_BASE + 0x300: struct.pack("<I", 17),
             0x0001A5BC: STUB_RET1, syms["BN_copy"]: STUB_RET1,
             0x00019F3C: STUB_RET_VAL(5),
             0x0001A560: STUB_RET0, syms["BN_set_word"]: STUB_RET0,
          })],
         [(BUF_BASE + 68, 4)]),
    ]
    tests.extend(batch_l_tests)

    # Mirror ROM stubs onto newly reconstructed ELF symbols for existing caller tests.
    _new_m_syms = [
        ("boot_check_nand", 0x0000DA10), ("console_vprintf_ch", 0x00008644), ("timer_save_sp804_all", 0x000094DC),
        ("boot_wait_on_key_reset", 0x0000D438), ("boot_seed_rand_chip_id", 0x0000DEDC), ("SMC_Release_Semaphore", 0x000098B4),
        ("SMC_Obtain_Semaphore", 0x000099FC), ("SMC_Delete_Semaphore", 0x00009AD0), ("TMI_Initialize", 0x000175D4),
        ("sfc_drv_ioctl", 0x000091C8), ("spi_nand_program_page", 0x00004DB8), ("fmt_decimal_digits", 0x00015878),
        ("double_extract_frac_digits", 0x00016544), ("DMC_Allocate_Memory", 0x0000A360), ("gpio_snapshot_regs", 0x00001828),
        ("boot_load_nand_image", 0x0000E8BC), ("c2i_ASN1_INTEGER", 0x00019A48), ("RSA_eay_private_encrypt", 0x0001B120),
        ("RSA_eay_public_encrypt", 0x0001B33C), ("BN_from_montgomery", 0x0001D984), ("mf_parse_block", 0x00003430),
        ("serial_drv_ioctl", 0x00007B1C), ("nand_drv_ioctl", 0x000040FC), ("fmt_double_efg", 0x00015C2C),
        ("DMC_Deallocate_Memory", 0x00009E48), ("DMS_Allocate_Aligned_Memory", 0x000176D8), ("tlv_verify_signed_image", 0x00010958),
        ("RSA_eay_mod_exp", 0x0001A938), ("BN_mod_exp_recp", 0x0001D1DC), ("double_normalize_pow10", 0x00015F9C),
        ("vsprintf_ext", 0x00013B50), ("vsnprintf_bounded", 0x000144D4), ("d2i_RSAPrivateKey", 0x000187C4),
        ("BN_div", 0x0001C888), ("BN_mod_exp_mont", 0x0001CD88), ("BN_mod_inverse", 0x0001E6B4),
        ("gpio_drv_ioctl", 0x00001B20), ("pmu_drv_ioctl", 0x000069BC),
        ("wdog_disable", 0x00013138), ("dma_ch_irq_handler", 0x00016864),
        ("nand_raw_is_bad_block", 0x000126D0), ("nand_part_skip_bad_start", 0x000059F4),
        ("uart_irq_disable", 0x00008A98), ("boot_set_lock_preset", 0x0000D4D8),
        ("TCC_Delete_HISR", 0x0000B478), ("thunk_wdog_disable_a", 0x0000D3C4),
        ("TCC_Task_Sleep", 0x0000AF04), ("ERR_put_error", 0x0001A81C),
    ]
    for _nm, _ra in _new_m_syms:
        if _nm in syms:
            _AUTO_STUB_MIRROR[_ra] = syms[_nm]
    with open(ROOT / "decomp/names.tsv") as f:
        rom_syms = {r["name"]: int(r["addr"], 16) for r in csv.DictReader(f, delimiter="\t")}
    with open(ROOT / "decomp/data_syms.tsv") as f:
        data_syms = {r["name"]: int(r["addr"], 16) for r in csv.DictReader(f, delimiter="\t")}

    # Build minimal valid Nucleus dynamic pool at BUF_BASE + 0x1000 (header=68B, 2 blocks).
    def _mk_pool(paddr=BUF_BASE + 0x1000, blk_sz=0x100, min_alloc=4, avail=0x100, free=1, waiter=0):
        b0 = paddr + 0x100
        b1 = b0 + 16 + blk_sz
        hdr = bytearray(0x44)
        struct.pack_into("<I", hdr, 40, min_alloc)
        struct.pack_into("<I", hdr, 44, avail)
        struct.pack_into("<I", hdr, 52, b0)
        struct.pack_into("<B", hdr, 56, 1)
        struct.pack_into("<I", hdr, 64, waiter)
        m0 = struct.pack("<6I", b1, b1, free, paddr, b0, b0)
        m1 = struct.pack("<6I", b0, b0, 0, paddr, 0, 0)
        return {paddr: bytes(hdr), b0: m0 + b"\x00" * blk_sz, b1: m1}

    _s_hello = b"Hello %s %d %x %04u %-5s %c %o %%\x00"
    _s_world = b"world\x00"
    _s_abc = b"12345\x00"
    _d_123 = struct.pack("<d", 123.456)
    _d_small = struct.pack("<d", 0.0025)
    _d_neg = struct.pack("<d", -9876.5)
    _d_zero = struct.pack("<d", 0.0)
    _d_frac = struct.pack("<d", 0.375)
    _d_round = struct.pack("<d", 0.999)
    _d_huge = struct.pack("<d", 1.23e20)
    _d_tiny = struct.pack("<d", 4.56e-20)
    _d_inf = struct.pack("<Q", 0x7FF0000000000000)
    _d_nan = struct.pack("<Q", 0x7FF8000000000001)

    batch_m_tests = [
        ("timer_save_sp804_all", ROM_BASE + 0x000094DC,
         [((0,), {}),
          ((BUF_BASE,), {
              0x90010000: struct.pack("<III", 11, 0, 0x81),
              0x90010020: struct.pack("<III", 22, 0, 0x82),
              0x90010080: struct.pack("<I", 0xA1),
              0x900C0000: struct.pack("<III", 33, 0, 0x83),
              0x900C0020: struct.pack("<III", 44, 0, 0x84),
              0x900C0080: struct.pack("<I", 0xA2),
              0x900D0000: struct.pack("<III", 55, 0, 0x85),
              0x900D0020: struct.pack("<III", 66, 0, 0x86),
              0x900D0080: struct.pack("<I", 0xA3),
          })],
         [(BUF_BASE, 60), (0x90010008, 4), (0x90010028, 4), (0x900C0008, 4), (0x900D0008, 4)]),
        ("console_vprintf_ch", ROM_BASE + 0x00008644,
         [((0, BUF_BASE, 0), {0x00007FCC: STUB_RET0, syms["serial_get_handle"]: STUB_RET0}),
          ((1, BUF_BASE, BUF_BASE + 0x80), {
              0x00007FCC: STUB_RET_VAL(BUF_BASE + 0x100), syms["serial_get_handle"]: STUB_RET_VAL(BUF_BASE + 0x100),
              BUF_BASE + 0x100: struct.pack("<6I", 0, 0, 0, 0, 0, 0x5555),
              0x0000A360: STUB_RET1, syms["DMC_Allocate_Memory"]: STUB_RET1,
              0x000119B4: stub_log(0, 1), syms["drv_ioctl"]: stub_log(0, 1),
          })],
         [(CALL_LOG, 16)]),
        ("boot_wait_on_key_reset", ROM_BASE + 0x0000D438,
         [((), {
             0x00013138: STUB_RET0, 0x0001313C: STUB_RET0, syms["wdog_disable"]: STUB_RET0,
             0x0000AF04: stub_log(0, 1), syms["TCC_Task_Sleep"]: stub_log(0, 1),
             0x0000D3E8: stub_log(0, 2), syms["boot_set_ship_mode"]: stub_log(0, 2),
             0x0000F230: STUB_RET1, syms["on_key_is_pressed"]: STUB_RET1,
             0x00008708: stub_log(0, 3), syms["console_printf"]: stub_log(0, 3),
             0x0000F2C4: stub_log(0, 4), syms["boot_reboot_or_poweroff"]: stub_log(0, 4),
          })],
         [(CALL_LOG, 32)]),
        ("boot_seed_rand_chip_id", ROM_BASE + 0x0000DEDC,
         [((), {
             0x0000166C: STUB_RET0, syms["efuse_get_id"]: STUB_RET0,
             0x00009494: STUB_RET_VAL(0x1234), syms["timer2_read_inv16_thunk"]: STUB_RET_VAL(0x1234),
          })],
         []),
        ("SMC_Release_Semaphore", ROM_BASE + 0x000098B4,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<10I", 0, 0, 0, 0, 0, 0, 3, 0, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          }),
          ((BUF_BASE,), {
             BUF_BASE: struct.pack("<10I", 0, 0, 0, 0, 0, 0, 0, 0, 1, BUF_BASE + 0x100),
             BUF_BASE + 0x100: struct.pack("<6I", BUF_BASE + 0x100, BUF_BASE + 0x100, 0, BUF_BASE, 0x4444, 0x99),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
             0x0000AF94: STUB_RET0, syms["TCC_Resume_Task"]: STUB_RET0,
          })],
         [(BUF_BASE + 24, 16), (BUF_BASE + 0x114, 4)]),
        ("SMC_Obtain_Semaphore", ROM_BASE + 0x000099FC,
         [((BUF_BASE, 0), {
             BUF_BASE: struct.pack("<10I", 0, 0, 0, 0, 0, 0, 2, 0, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          }),
          ((BUF_BASE, 0), {
             BUF_BASE: struct.pack("<10I", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          })],
         [(BUF_BASE + 24, 4)]),
        ("SMC_Delete_Semaphore", ROM_BASE + 0x00009AD0,
         [((BUF_BASE,), {
             BUF_BASE: struct.pack("<10I", BUF_BASE, BUF_BASE, 0, 0x1234, 0, 0, 0, 0, 0, 0),
             0xA402F710: struct.pack("<I", BUF_BASE),
             0xA402F71C: struct.pack("<I", 1),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          })],
         [(BUF_BASE + 12, 4), (0xA402F71C, 4)]),
        ("TMI_Initialize", ROM_BASE + 0x000175D4,
         [((), {
             0xA402FCD8: b"\xAA" * 0x98,
             0xA402FD5C: struct.pack("<B", 2),
             0xA402FD60: struct.pack("<I", 0xA4030000),
             0xA402FD6C: struct.pack("<I", 0x200),
             0x0000B518: STUB_RET0, syms["TCC_Create_HISR"]: STUB_RET0,
          })],
         [(0xA402FCD8, 0x98)]),
        ("boot_check_nand", ROM_BASE + 0x0000DA10,
         [((), {
             0x00011734: STUB_RET0, syms["is_model_101"]: STUB_RET0,
             0x00008708: stub_log(0, 1), syms["console_printf"]: stub_log(0, 1),
             0x0000D4A8: STUB_RET0, syms["boot_set_progress"]: STUB_RET0,
             0x0000E49C: STUB_RET0, syms["boot_keypad_init"]: STUB_RET0,
             0x0000FDCC: STUB_RET_VAL(7), syms["thunk_boot_get_version_u32"]: STUB_RET_VAL(7),
             0x00007180: STUB_RET_VAL(9), syms["pmu_cmd_get_on_key_level"]: STUB_RET_VAL(9),
             0x0000C700: STUB_RET_VAL(0x50),
             0x00012E90: STUB_RET0, syms["sha256_clock_on"]: STUB_RET0,
             0x00012E24: STUB_RET0, syms["mmu_map_boot_rom"]: STUB_RET0,
             0x00000384: STUB_RET0,
             0x00012DDC: STUB_RET0, syms["mmu_restore_boot_rom"]: STUB_RET0,
             0x0000EBA8: STUB_RET0, syms["nand_print_info"]: STUB_RET0,
             0x0000F144: STUB_RET0, syms["boot_print_device_id"]: STUB_RET0,
             0x0000D518: STUB_RET0, syms["keypad_wait_release"]: STUB_RET0,
             0x0000E348: STUB_RET0, syms["keypad_chord_recovery"]: STUB_RET0,
             0x0000E35C: STUB_RET0, syms["keypad_chord_mfg_data"]: STUB_RET0,
             0x00002F30: STUB_RET0, syms["mf_cmd_get_state"]: STUB_RET0,
             0x0000E48C: STUB_RET0, syms["keypad_copy_state"]: STUB_RET0,
             0x0000D624: STUB_RET0, syms["boot_run_mf_code"]: STUB_RET0,
             0x000075B8: STUB_RET_VAL(1), syms["TI_PMU_wakeupStatus"]: STUB_RET_VAL(1),
             0x00006F48: STUB_RET0, syms["pmu_wakeup_source_name"]: STUB_RET0,
             0x0000D67C: STUB_RET1, syms["fastboot_header_valid"]: STUB_RET1,
             0x0000D32C: stub_log(0, 2), syms["fastboot_cache_clear"]: stub_log(0, 2),
             0x0000D760: STUB_RET0, syms["boot_init_dram_table"]: STUB_RET0,
             0x0000D7F4: STUB_RET0, syms["boot_fastboot_resume"]: STUB_RET0,
             0x0000D888: STUB_RET1, syms["boot_sdram_memtest"]: STUB_RET1,
             0x0000ED6C: STUB_RET0, syms["boot_clear_sdram"]: STUB_RET0,
             0x000097A4: STUB_RET0, syms["fatal_set_hook0"]: STUB_RET0,
             0x0000D550: STUB_RET0, syms["boot_print_option"]: STUB_RET0,
             0x0000D990: STUB_RET0, syms["boot_apply_bootdata"]: STUB_RET0,
             0x0000E384: STUB_RET0, syms["keypad_chord_boot_loader"]: STUB_RET0,
             0x0000E708: STUB_RET0, syms["boot_load_and_exec_part"]: STUB_RET0,
             0x00013138: STUB_RET0, 0x0001313C: STUB_RET0, syms["wdog_disable"]: STUB_RET0,
             0x0000D9A0: STUB_RET0, syms["boot_xmodem_update_or_reboot"]: STUB_RET0,
             0x0000F39C: STUB_RET0, syms["thunk_wait_on_key_reset"]: STUB_RET0,
          })],
         [(0xA403F600, 16), (0xA403F638, 12)]),
        ("sfc_drv_ioctl", ROM_BASE + 0x000091C8,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0x5555),
             BUF_BASE + 0x100: struct.pack("<10I", 7, 0, 99, 0, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0x5555),
             BUF_BASE + 0x100: struct.pack("<10I", 999, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0x5555),
             BUF_BASE + 0x100: struct.pack("<10I", 1002, 0, 0, 0, BUF_BASE + 0x300, 0, 0, 8, 0, 0x7777),
             BUF_BASE + 0x300: struct.pack("<5I", 1, 2, 3, 4, 5),
             0x00008FD0: STUB_RET_VAL(8), syms["sfc_read_data"]: STUB_RET_VAL(8),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0x5555),
             BUF_BASE + 0x100: struct.pack("<10I", 1005, 0, 0, 0, 0, 0, 0, 0, 0, 0),
             0x00008B20: stub_log(0, 1), syms["sfc_set_xip"]: stub_log(0, 1),
          })],
         [(BUF_BASE + 0x108, 4), (BUF_BASE + 0x120, 4)]),
        ("spi_nand_program_page", ROM_BASE + 0x00004DB8,
         [((0x1000, BUF_BASE, BUF_BASE + 0x100, 0x20464658, 1), {
             0x00003E58: STUB_RET_VAL(2048), syms["nand_geom_page_size"]: STUB_RET_VAL(2048),
             0x0000476C: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0, syms["spi_nand_wait_ready"]: STUB_RET0,
             0x000044D4: STUB_RET0, syms["spi_nand_build_cmd"]: STUB_RET0,
             0x00012D90: STUB_RET0, syms["sfc_cmd_start"]: STUB_RET0,
             0x00012D38: STUB_RET0, syms["sfc_cmd_write_data"]: STUB_RET0,
             0x00004748: STUB_RET0, syms["nand_plane_select"]: STUB_RET0,
             0x00004620: STUB_RET0, syms["nand_page_number"]: STUB_RET0,
             0x00012C84: STUB_RET0, syms["sfc_cmd_read_flash_status"]: STUB_RET0,
          }),
          ((0x1000, BUF_BASE, BUF_BASE + 0x100, 0, 0), {
             0x00003E58: STUB_RET_VAL(2048), syms["nand_geom_page_size"]: STUB_RET_VAL(2048),
             0x0000476C: STUB_RET_VAL(-5), syms["spi_nand_wait_ready"]: STUB_RET_VAL(-5),
          })],
         [(BUF_BASE + 0x100 + 55, 1)]),
        ("fmt_decimal_digits", ROM_BASE + 0x00015878,
         [((BUF_BASE, BUF_BASE + 0x80, 2, 5, 3, 0), {BUF_BASE + 0x80: _s_abc}),
          ((BUF_BASE, BUF_BASE + 0x80, -2, 5, 4, 1), {BUF_BASE + 0x80: _s_abc}),
          ((BUF_BASE, BUF_BASE + 0x80, -1, 5, 3, 0), {BUF_BASE + 0x80: _s_abc}),
          ((BUF_BASE, BUF_BASE + 0x80, 6, 5, 0, 0), {BUF_BASE + 0x80: _s_abc})],
         [(BUF_BASE, 24), (0xA402FCB0, 4)]),
        ("double_extract_frac_digits", ROM_BASE + 0x00016544,
         [((*struct.unpack("<II", _d_zero), 4, BUF_BASE), {}),
          ((*struct.unpack("<II", _d_frac), 4, BUF_BASE), {}),
          ((*struct.unpack("<II", _d_round), 2, BUF_BASE), {})],
         [(BUF_BASE, 8)]),
        ("DMC_Allocate_Memory", ROM_BASE + 0x0000A360,
         [((BUF_BASE + 0x1000, BUF_BASE, 32, 0), {
             **_mk_pool(BUF_BASE + 0x1000, 0x100, 4, 0x100, 1),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          }),
          ((BUF_BASE + 0x1000, BUF_BASE, 0x200, 0), {
             **_mk_pool(BUF_BASE + 0x1000, 0x100, 4, 0x100, 1),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          })],
         [(BUF_BASE, 4), (BUF_BASE + 0x1000 + 44, 4)]),
        ("DMC_Deallocate_Memory", ROM_BASE + 0x00009E48,
         [((BUF_BASE + 0x1110,), {
             **_mk_pool(BUF_BASE + 0x1000, 0x100, 4, 0x100, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          })] + [
          # All 4 coalesce modes (prev_free, next_free) using 4-block ring: b0 -> b1 (target) -> b2 -> b3 -> b0
          ((BUF_BASE + 0x1210,), {
             BUF_BASE + 0x1000: (lambda: (
                 lambda h: (struct.pack_into("<IIIII", h, 40, 4, 0x200, 0, BUF_BASE + 0x1400, 0),
                            struct.pack_into("<B", h, 56, 1), bytes(h))[2]
             )(bytearray(0x44)))(),
             BUF_BASE + 0x1100: struct.pack("<6I", BUF_BASE + 0x1200, BUF_BASE + 0x1400, pf, BUF_BASE + 0x1000, BUF_BASE + 0x1400, BUF_BASE + 0x1400),
             BUF_BASE + 0x1200: struct.pack("<6I", BUF_BASE + 0x1300, BUF_BASE + 0x1100, 0,  BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1300: struct.pack("<6I", BUF_BASE + 0x1400, BUF_BASE + 0x1200, nf, BUF_BASE + 0x1000, BUF_BASE + 0x1400, BUF_BASE + 0x1400),
             BUF_BASE + 0x1400: struct.pack("<6I", BUF_BASE + 0x1100, BUF_BASE + 0x1300, 1,  BUF_BASE + 0x1000, BUF_BASE + 0x1300 if nf else (BUF_BASE + 0x1100 if pf else BUF_BASE + 0x1400), BUF_BASE + 0x1100 if pf else (BUF_BASE + 0x1300 if nf else BUF_BASE + 0x1400)),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          }) for pf, nf in ((0, 0), (1, 0), (0, 1), (1, 1))] + [
          # Bad header guard -> returns -15
          ((BUF_BASE + 0x1110,), {
             **_mk_pool(BUF_BASE + 0x1000, 0x100, 4, 0x100, 0),
             BUF_BASE + 0x1100: struct.pack("<6I", BUF_BASE + 0x1210, BUF_BASE + 0x1210, 0, BUF_BASE + 0x1000, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          }),
          # Waiter wakeup (split block path)
          ((BUF_BASE + 0x1210,), {
             BUF_BASE + 0x1000: (lambda: (
                 lambda h: (struct.pack_into("<IIIII", h, 40, 4, 0x200, 0, BUF_BASE + 0x1400, 0),
                            struct.pack_into("<BI", h, 56, 1, 0),
                            struct.pack_into("<II", h, 60, 1, BUF_BASE + 0x1600), bytes(h))[3]
             )(bytearray(0x44)))(),
             BUF_BASE + 0x1100: struct.pack("<6I", BUF_BASE + 0x1200, BUF_BASE + 0x1400, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1200: struct.pack("<6I", BUF_BASE + 0x1300, BUF_BASE + 0x1100, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1300: struct.pack("<6I", BUF_BASE + 0x1400, BUF_BASE + 0x1200, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1400: struct.pack("<6I", BUF_BASE + 0x1100, BUF_BASE + 0x1300, 1, BUF_BASE + 0x1000, BUF_BASE + 0x1400, BUF_BASE + 0x1400),
             BUF_BASE + 0x1600: struct.pack("<8I", BUF_BASE + 0x1600, BUF_BASE + 0x1600, 0, 0, 0, BUF_BASE + 0x1700, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
             0x0000AF94: STUB_RET1, syms["TCC_Resume_Task"]: STUB_RET1,
             0x0000CA20: STUB_BX_LR,
          }),
          # Waiter wakeup (whole-block path: avail < min_alloc + 16 + bsize)
          ((BUF_BASE + 0x1210,), {
             BUF_BASE + 0x1000: (lambda: (
                 lambda h: (struct.pack_into("<IIIII", h, 40, 0xF0, 0x200, 0, BUF_BASE + 0x1400, 0),
                            struct.pack_into("<BI", h, 56, 1, 0),
                            struct.pack_into("<II", h, 60, 1, BUF_BASE + 0x1600), bytes(h))[3]
             )(bytearray(0x44)))(),
             BUF_BASE + 0x1100: struct.pack("<6I", BUF_BASE + 0x1200, BUF_BASE + 0x1400, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1200: struct.pack("<6I", BUF_BASE + 0x1300, BUF_BASE + 0x1100, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1300: struct.pack("<6I", BUF_BASE + 0x1400, BUF_BASE + 0x1200, 0, BUF_BASE + 0x1000, 0, 0),
             BUF_BASE + 0x1400: struct.pack("<6I", BUF_BASE + 0x1100, BUF_BASE + 0x1300, 1, BUF_BASE + 0x1000, BUF_BASE + 0x1400, BUF_BASE + 0x1400),
             BUF_BASE + 0x1600: struct.pack("<8I", BUF_BASE + 0x1600, BUF_BASE + 0x1600, 0, 0, 0, BUF_BASE + 0x1700, 0, 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
             0x0000AF94: STUB_RET0, syms["TCC_Resume_Task"]: STUB_RET0,
          })],
         [(BUF_BASE + 0x1000, 0x44), (BUF_BASE + 0x1100, 24), (BUF_BASE + 0x1200, 24), (BUF_BASE + 0x1300, 24), (BUF_BASE + 0x1400, 24)]),
        ("DMS_Allocate_Aligned_Memory", ROM_BASE + 0x000176D8,
         [((BUF_BASE + 0x1000, BUF_BASE, 32, 16, 0), {
             **_mk_pool(BUF_BASE + 0x1000, 0x200, 4, 0x200, 1),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
          })],
         [(BUF_BASE, 4), (BUF_BASE + 0x1000 + 44, 4)]),
        ("gpio_snapshot_regs", ROM_BASE + 0x00001828,
         [((BUF_BASE, BUF_BASE + 0x200), {BUF_BASE: bytes(range(256)) + bytes(range(128))})],
         [(BUF_BASE + 0x200, 50)]),
        ("boot_load_nand_image", ROM_BASE + 0x0000E8BC,
         [((0x1000, BUF_BASE, 0), {
             0x00011EF0: STUB_RET0, syms["nand_read_skip_bad"]: STUB_RET0,
          }),
          ((0x1000, BUF_BASE, 0), {
             0x00011EF0: STUB_RET1, syms["nand_read_skip_bad"]: STUB_RET1,
             0x00010D74: STUB_RET0, syms["tlv_parse_header_desc"]: STUB_RET0,
          }),
          # Full success path: hdr[9]=0 (memcpy to hdr[8]), boot_get_stage=0
          ((0x1000, BUF_BASE, BUF_BASE + 0x600), {
             BUF_BASE: struct.pack("<17I", 0, 0x100, 0, 0x200, 0, 0, 0, 0, 0x10010000, 0, 0, 0x40, 0, 0x100, 0, 0, 0),
             0x10000000: bytes(range(1, 65)),
             0x00011EF0: STUB_RET1, syms["nand_read_skip_bad"]: STUB_RET1,
             0x00010D74: STUB_RET1, syms["tlv_parse_header_desc"]: STUB_RET1,
             0x00010450: STUB_RET1, syms["tlv_match_model_id"]: STUB_RET1,
             0x00010178: STUB_RET_VAL(0x10000200), syms["tlv_find_tag"]: STUB_RET_VAL(0x10000200),
             0x000107A4: STUB_RET1, syms["tlv_verify_cert_header"]: STUB_RET1,
             0x000101DC: STUB_RET_VAL(0x10000210), syms["tlv_find_subtag_2a0"]: STUB_RET_VAL(0x10000210),
             0x00010958: STUB_RET1, syms["tlv_verify_signed_image"]: STUB_RET1,
          }),
          # Verification failure path: zeroes hdr[2], hdr[10], hdr[12]
          ((0x1000, BUF_BASE, BUF_BASE + 0x600), {
             BUF_BASE: struct.pack("<17I", 0, 0x100, 0, 0x200, 0, 0, 0, 0, 0x10010000, 1, 0, 0x40, 0, 0x100, 0, 0, 0),
             0x10000000: b"\xAA" * 0x200,
             0x10000200: b"\xBB" * 0x100,
             0x00011EF0: STUB_RET1, syms["nand_read_skip_bad"]: STUB_RET1,
             0x00010D74: STUB_RET1, syms["tlv_parse_header_desc"]: STUB_RET1,
             0x00010450: STUB_RET1, syms["tlv_match_model_id"]: STUB_RET1,
             0x00010178: STUB_RET_VAL(0x10000200), syms["tlv_find_tag"]: STUB_RET_VAL(0x10000200),
             0x000107A4: STUB_RET1, syms["tlv_verify_cert_header"]: STUB_RET1,
             0x000101DC: STUB_RET_VAL(0x10000210), syms["tlv_find_subtag_2a0"]: STUB_RET_VAL(0x10000210),
             0x00010958: STUB_RET0, syms["tlv_verify_signed_image"]: STUB_RET0,
          })],
         [(BUF_BASE, 68), (0x10000000, 0x200)]),
        ("c2i_ASN1_INTEGER", ROM_BASE + 0x00019A48,
         [((BUF_BASE, BUF_BASE + 0x20, 4), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x40),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x80: b"\x00\x12\x34\x56",
             0x00017AF0: STUB_RET_VAL(BUF_BASE + 0x100), syms["ncs_crypto_malloc"]: STUB_RET_VAL(BUF_BASE + 0x100),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, 3), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x40),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             BUF_BASE + 0x40: struct.pack("<4I", 0, 0, 0, 0),
             BUF_BASE + 0x80: b"\xFF\x80\x00",
             0x00017AF0: STUB_RET_VAL(BUF_BASE + 0x100), syms["ncs_crypto_malloc"]: STUB_RET_VAL(BUF_BASE + 0x100),
          })],
         [(BUF_BASE + 0x40, 12), (BUF_BASE + 0x100, 8), (BUF_BASE + 0x20, 4)]),
        ("RSA_eay_private_encrypt", ROM_BASE + 0x0001B120,
         [((4, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, 99), {
             0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0,
             0x0001A67C: STUB_RET0, syms["BN_clear_free"]: STUB_RET0,
          })] + [
          ((4, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, pad_mode), {
             BUF_BASE + 0x40: b"\xAA" * 24,
             BUF_BASE + 0x80: struct.pack("<13I", 0, 0, BUF_BASE + 0x300, BUF_BASE + 0x340, 0, BUF_BASE + 0x360,
                                          1 if pad_mode == 3 else 0, 1, 1, 1, 1, 0, 0),
             BUF_BASE + 0x300 + 16: struct.pack("<2I", BUF_BASE + 0x600, BUF_BASE + 0x600),
             BUF_BASE + 0x600: STUB_RET1,
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0001C840: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x100),
             0x00019F3C: STUB_RET_VAL(128), syms["BN_num_bits"]: STUB_RET_VAL(128),
             0x0000A360: ALLOC_OK_200,
             0x0001B844: STUB_RET_VAL(16), syms["RSA_padding_add_PKCS1_type_1"]: STUB_RET_VAL(16),
             0x0001B774: STUB_RET_VAL(16), syms["copy_if_len_eq"]: STUB_RET_VAL(16),
             0x0001A444: STUB_RET1, syms["BN_bin2bn"]: STUB_RET1,
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x00019FAC: STUB_RET_VAL(10), syms["BN_bn2bin"]: STUB_RET_VAL(10),
             0x0001C7DC: STUB_BX_LR, syms["BN_CTX_free"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
             0x00009E48: STUB_RET1,
          }) for pad_mode in (1, 3, 9)],
         [(BUF_BASE + 0x40, 16)]),
        ("RSA_eay_public_encrypt", ROM_BASE + 0x0001B33C,
         [((4, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, 99), {
             0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0,
             0x0001A67C: STUB_RET0, syms["BN_clear_free"]: STUB_RET0,
          })] + [
          ((4, BUF_BASE, BUF_BASE + 0x40, BUF_BASE + 0x80, pad_mode), {
             BUF_BASE + 0x40: b"\xAA" * 24,
             BUF_BASE + 0x80: struct.pack("<14I", 0, 0, BUF_BASE + 0x300, BUF_BASE + 0x340, BUF_BASE + 0x360, 0,
                                          0, 0, 0, 0, 0, 0, 2, 0 if pad_mode == 1 else BUF_BASE + 0x380),
             BUF_BASE + 0x300 + 20: struct.pack("<I", BUF_BASE + 0x600),
             BUF_BASE + 0x600: STUB_RET1,
             0xA402FE40: struct.pack("<I", 0x1111),
             0x0001C840: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x100),
             0x00019F3C: STUB_RET_VAL(128), syms["BN_num_bits"]: STUB_RET_VAL(128),
             0x0000A360: ALLOC_OK_200,
             0x0001B774: STUB_RET_VAL(16), syms["copy_if_len_eq"]: STUB_RET_VAL(16),
             0x0001BBA4: STUB_RET_VAL(16), syms["RSA_padding_add_PKCS1_OAEP"]: STUB_RET_VAL(16),
             0x0001B798: STUB_RET_VAL(16), syms["RSA_padding_add_PKCS1_type_2"]: STUB_RET_VAL(16),
             0x0001A444: STUB_RET1, syms["BN_bin2bn"]: STUB_RET1,
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x0001D93C: STUB_RET_VAL(BUF_BASE + 0x400), syms["BN_MONT_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x0001D72C: STUB_RET1, syms["BN_MONT_CTX_set"]: STUB_RET1,
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             0x0001D8F0: STUB_BX_LR, syms["BN_MONT_CTX_free"]: STUB_BX_LR,
             0x00019FAC: STUB_RET_VAL(10), syms["BN_bn2bin"]: STUB_RET_VAL(10),
             0x0001C7DC: STUB_BX_LR, syms["BN_CTX_free"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
             0x00009E48: STUB_RET1,
          }) for pad_mode in (1, 3, 4, 9)],
         [(BUF_BASE + 0x40, 16), (BUF_BASE + 0x80 + 52, 4)]),
        ("BN_from_montgomery", ROM_BASE + 0x0001D984,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x100), {
             BUF_BASE + 0x40 + 24: struct.pack("<I", 0),
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x200), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x200),
             0x0001A5BC: STUB_RET1, syms["BN_copy"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<4I", BUF_BASE + 0x300, 0, 8, 0),
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x340, 2, 4, 1),
             BUF_BASE + 0x340: struct.pack("<2I", 0x12345678, 0x9ABCDEF0),
             BUF_BASE + 0x40: struct.pack("<18I", 0, 0, 0, 0, 0, BUF_BASE + 0x380, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0x11, 0, 64),
             BUF_BASE + 0x380: struct.pack("<2I", 0x33333333, 0x55555555),
             BUF_BASE + 0x200: struct.pack("<4I", BUF_BASE + 0x400, 2, 8, 0),
             BUF_BASE + 0x400: b"\xAA" * 32,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x200), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x200),
             0x0001A5BC: STUB_RET1, syms["BN_copy"]: STUB_RET1,
             0x0001C108: STUB_RET_VAL(0xFFFFFFFF), syms["bn_mul_add_words"]: STUB_RET_VAL(0xFFFFFFFF),
             0x0001DE7C: STUB_RET1, syms["BN_rshift"]: STUB_RET1,
             0x0001A008: STUB_RET_VAL(0), syms["BN_ucmp"]: STUB_RET_VAL(0),
             0x0001BD10: STUB_RET1, syms["BN_usub"]: STUB_RET1,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x204, 12), (BUF_BASE + 0x400, 24)]),
        ("mf_parse_block", ROM_BASE + 0x00003430,
         [((BUF_BASE, 64, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: struct.pack("<3I", BUF_BASE + 0x200, 0, 0),
             0x00010108: STUB_RET0, syms["tlv_next_entry"]: STUB_RET0,
          }),
          ((BUF_BASE, 64, BUF_BASE + 0x100), {
             BUF_BASE: bytes([0x56, 0x00, 0x04, 0x12, 0x34, 0x56, 0x78,
                              0x53, 0x00, 0x04, ord("A"), ord("B"), ord("C"), ord("D"),
                              0x51, 0x00, 0x02, 0x11, 0x22,
                              0x52, 0x00, 0x02, 0x33, 0x44,
                              0x55, 0x00, 0x03, 0xAA, 0xBB, 0xCC,
                              0x59, 0x00, 0x02, 0xDD, 0xEE,
                              0x54, 0x00, 0x02, 0x01, 0x02,
                              0x57, 0x20, 0x02, 0x03, 0x04,
                              0x57, 0x30, 0x02, 0x05, 0x06,
                              0x57, 0x00, 0x02, 0x07, 0x08,
                              0x57, 0x10, 0x02, 0x09, 0x0A,
                              0x00, 0x00, 0x00, 0x00]),
             BUF_BASE + 0x100: struct.pack("<3I", BUF_BASE + 0x200, 0, 0),
             BUF_BASE + 0x200: b"\xAA" * 64,
          })],
         [(BUF_BASE + 0x108, 1), (BUF_BASE + 0x200, 56)]),
        ("serial_drv_ioctl", ROM_BASE + 0x00007B1C,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x100: struct.pack("<10I", 100, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x100: struct.pack("<10I", 999, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<I", BUF_BASE + 0x400),
             BUF_BASE + 0x400 + 24: struct.pack("<I", 8),
             BUF_BASE + 0x100: struct.pack("<10I", 103, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          })],
         [(BUF_BASE + 0x108, 4), (BUF_BASE + 0x10C, 4), (0xA402A720, 1)]),
        ("nand_drv_ioctl", ROM_BASE + 0x000040FC,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<4I", 0, 0, 1, 1),
             BUF_BASE + 0x100: struct.pack("<10I", 103, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x100: struct.pack("<10I", 1012, 0, 0, 2, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x100: struct.pack("<10I", 999, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          })],
         [(BUF_BASE + 0x108, 8), (BUF_BASE + 0x308, 4)]),
        ("fmt_double_efg", ROM_BASE + 0x00015C2C,
         [((ord("f"), BUF_BASE, BUF_BASE + 0x80, 2, 8), {BUF_BASE + 0x80: _d_123}),
          ((ord("e"), BUF_BASE, BUF_BASE + 0x80, 3, 8), {BUF_BASE + 0x80: _d_small}),
          ((ord("g"), BUF_BASE, BUF_BASE + 0x80, 4, 8), {BUF_BASE + 0x80: _d_123}),
          ((ord("f"), BUF_BASE, BUF_BASE + 0x80, 2, 0), {BUF_BASE + 0x80: _d_inf}),
          ((ord("f"), BUF_BASE, BUF_BASE + 0x80, 2, 0), {BUF_BASE + 0x80: _d_nan})],
         [(BUF_BASE, 24)]),
        ("double_normalize_pow10", ROM_BASE + 0x00015F9C,
         [((*struct.unpack("<II", _d_zero), BUF_BASE), {}),
          ((*struct.unpack("<II", _d_123), BUF_BASE), {}),
          ((*struct.unpack("<II", _d_small), BUF_BASE), {}),
          ((*struct.unpack("<II", _d_huge), BUF_BASE), {}),
          ((*struct.unpack("<II", _d_tiny), BUF_BASE), {})],
         [(BUF_BASE, 4)]),
        ("tlv_verify_signed_image", ROM_BASE + 0x00010958,
         [((0, 0, BUF_BASE, 16) + (0,) * 32, {
             0x00010178: STUB_RET0, syms["tlv_find_tag"]: STUB_RET0,
          }),
          # preset_hash path with progress_cb and boot_get_stage != 0
          ((0, 0, BUF_BASE, 16) + (0, 0, 0, 0, 0, 0, BUF_BASE + 0x100, 32, BUF_BASE + 0x200, BUF_BASE + 0x300, 16) + (0,) * 16 + (10, 90, BUF_BASE + 0x600), {
             BUF_BASE + 0x200: bytes(range(32)),
             BUF_BASE + 0x600: stub_log_add(0, 5),
             0x00010178: STUB_RET_VAL(BUF_BASE + 0x400), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x00010108: STUB_RET1, syms["tlv_next_entry"]: STUB_RET1,
             0x0000FFD4: STUB_RET_VAL(16), syms["tlv_read_len"]: STUB_RET_VAL(16),
             0x000100C0: STUB_RET_VAL(BUF_BASE + 0x410), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 0x410),
             0x0000DF6C: STUB_RET1, syms["boot_get_stage"]: STUB_RET1,
             0x0000FF90: STUB_RET0, syms["crypto_verify_sig_sizes"]: STUB_RET0,
          }),
          # SHA-256 loop path with boot_get_stage == 0 and ktlv verified
          ((0, 0, BUF_BASE, 64) + (0, 0, 0, 0, 0, 0, BUF_BASE + 0x100, 32, 0, BUF_BASE + 0x300, 16) + (0,) * 16 + (20, 80, BUF_BASE + 0x600), {
             BUF_BASE: bytes(range(64)),
             BUF_BASE + 0x600: stub_log_add(0, 3),
             0x00010178: STUB_RET_VAL(BUF_BASE + 0x400), syms["tlv_find_tag"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x00010108: STUB_RET1, syms["tlv_next_entry"]: STUB_RET1,
             0x0000FFD4: STUB_RET_VAL(16), syms["tlv_read_len"]: STUB_RET_VAL(16),
             0x000100C0: STUB_RET_VAL(BUF_BASE + 0x410), syms["asn1_skip_hdr"]: STUB_RET_VAL(BUF_BASE + 0x410),
             0x000107A4: STUB_RET1, syms["tlv_verify_cert_header"]: STUB_RET1,
             0x000101DC: STUB_RET_VAL(BUF_BASE + 0x420), syms["tlv_find_subtag_2a0"]: STUB_RET_VAL(BUF_BASE + 0x420),
             0x0000153C: STUB_BX_LR, syms["sha256_reset"]: STUB_BX_LR,
             0x00001388: STUB_RET0, syms["sha256_update"]: STUB_RET0,
             0x00001420: STUB_RET0, syms["sha256_final"]: STUB_RET0,
             0x0000FF90: STUB_RET_VAL(-1), syms["crypto_verify_sig_sizes"]: STUB_RET_VAL(-1),
          })],
         [(CALL_LOG + 16, 4)]),
        ("RSA_eay_mod_exp", ROM_BASE + 0x0001A938,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             0x0001C840: STUB_RET0, syms["BN_CTX_new"]: STUB_RET0,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40), {
             BUF_BASE + 0x40: struct.pack("<16I", 0, 0, BUF_BASE + 0x200, BUF_BASE + 0x300, 1, BUF_BASE + 0x320,
                                          BUF_BASE + 0x340, BUF_BASE + 0x360, 0, 0, BUF_BASE + 0x380, 0, 4, 0, 0, 0),
             BUF_BASE + 0x200 + 20: struct.pack("<I", BUF_BASE + 0x600),
             BUF_BASE + 0x600: STUB_RET1,
             0x0001C840: STUB_RET_VAL(BUF_BASE + 0x100), syms["BN_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x100),
             0x0001D93C: STUB_RET_VAL(BUF_BASE + 0x400), syms["BN_MONT_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x0001D72C: STUB_RET1, syms["BN_MONT_CTX_set"]: STUB_RET1,
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             0x0001D8F0: STUB_BX_LR, syms["BN_MONT_CTX_free"]: STUB_BX_LR,
             0x0001C888: STUB_RET1, syms["BN_div"]: STUB_RET1,
             0x0001BF58: STUB_RET1, syms["BN_sub"]: STUB_RET1,
             0x0001C050: STUB_RET1, syms["BN_add"]: STUB_RET1,
             0x0001DD48: STUB_RET1, syms["BN_mul"]: STUB_RET1,
             0x0001A068: STUB_RET_VAL(-1), syms["BN_cmp"]: STUB_RET_VAL(-1),
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
             0x0001C7DC: STUB_BX_LR, syms["BN_CTX_free"]: STUB_BX_LR,
          })],
         [(BUF_BASE + 0x40 + 56, 8)]),
        ("BN_mod_exp_recp", ROM_BASE + 0x0001D1DC,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100), {
             0x00019F3C: STUB_RET0, syms["BN_num_bits"]: STUB_RET0,
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
          }),
          # bits = 25 (w = 3) with non-zero p, testing window loop & finish
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100), {
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x240, 1, 2, 0),
             BUF_BASE + 0x240: struct.pack("<I", 0x01000005),
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x260, 1, 2, 0),
             BUF_BASE + 0x260: struct.pack("<I", 0x10001),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x300), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x300),
             0x000183EC: STUB_RET1, syms["BN_RECP_CTX_set"]: STUB_RET1,
             0x000183F4: STUB_RET1, syms["BN_mod_mul_reciprocal"]: STUB_RET1,
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             # BN_nnmod stub sets r0->d = BUF_BASE+0x280, r0->top = 1, returns 1
             0x0001D5EC: struct.pack("<6I", 0xE59F1010, 0xE5801000, 0xE3A01001, 0xE5801004, 0xE3A00001, 0xE12FFF1E) + struct.pack("<I", BUF_BASE + 0x280),
             syms["BN_nnmod"]: struct.pack("<6I", 0xE59F1010, 0xE5801000, 0xE3A01001, 0xE5801004, 0xE3A00001, 0xE12FFF1E) + struct.pack("<I", BUF_BASE + 0x280),
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
             BUF_BASE + 0x280: struct.pack("<I", 7),
          }),
          # bits = 5 (w = 1) hitting g_ncs_exp_window == 0 early return
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100), {
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x240, 1, 2, 0),
             BUF_BASE + 0x240: struct.pack("<I", 0x15),
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x260, 1, 2, 0),
             BUF_BASE + 0x260: struct.pack("<I", 0x10001),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x300), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x300),
             0x000183EC: STUB_RET1, syms["BN_RECP_CTX_set"]: STUB_RET1,
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             0x0001D5EC: STUB_RET1, syms["BN_nnmod"]: STUB_RET1,
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
          })],
         []),
        ("vsprintf_ext", ROM_BASE + 0x00013B50,
         [((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200, 0), {
             BUF_BASE + 0x100: _s_hello,
             BUF_BASE + 0x200: struct.pack("<7I", BUF_BASE + 0x300, (-42) & 0xFFFFFFFF, 0xABCD, 7, BUF_BASE + 0x300, ord("Z"), 0o77),
             BUF_BASE + 0x300: _s_world,
          })],
         [(BUF_BASE, 48)]),
        ("vsnprintf_bounded", ROM_BASE + 0x000144D4,
         [((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200, 0), {
             BUF_BASE + 0x100: _s_hello,
             BUF_BASE + 0x200: struct.pack("<7I", BUF_BASE + 0x300, (-42) & 0xFFFFFFFF, 0xABCD, 7, BUF_BASE + 0x300, ord("Z"), 0o77),
             BUF_BASE + 0x300: _s_world,
          }),
          ((BUF_BASE, BUF_BASE + 0x100, BUF_BASE + 0x200, 12), {
             BUF_BASE + 0x100: _s_hello,
             BUF_BASE + 0x200: struct.pack("<7I", BUF_BASE + 0x300, (-42) & 0xFFFFFFFF, 0xABCD, 7, BUF_BASE + 0x300, ord("Z"), 0o77),
             BUF_BASE + 0x300: _s_world,
          })],
         [(BUF_BASE, 48)]),
        ("d2i_RSAPrivateKey", ROM_BASE + 0x000187C4,
         [((BUF_BASE, BUF_BASE + 0x20, 16), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x40),
             BUF_BASE + 0x20: struct.pack("<I", BUF_BASE + 0x80),
             0x000194A0: STUB_RET0, syms["asn1_GetSequence"]: STUB_RET0,
          })],
         []),
        ("BN_div", ROM_BASE + 0x0001C888,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100), {
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100), {
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x210, 1, 2, 0),
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 10),
             BUF_BASE + 0x210: struct.pack("<I", 3),
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x0001A5BC: STUB_RET1, syms["BN_copy"]: STUB_RET1,
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
          })],
         []),
        ("BN_mod_exp_mont", ROM_BASE + 0x0001CD88,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100, 0), {
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 4),
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100, 0), {
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 5),
             0x00019F3C: STUB_RET0, syms["BN_num_bits"]: STUB_RET0,
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100, BUF_BASE + 0x300), {
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x220, 1, 2, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x240, 1, 2, 0),
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 0x10001),
             BUF_BASE + 0x220: struct.pack("<I", 7),
             BUF_BASE + 0x240: struct.pack("<I", 0x01000005),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x400), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             0x0001A008: STUB_RET_VAL(-1), syms["BN_ucmp"]: STUB_RET_VAL(-1),
             0x0001DBE0: STUB_RET1, syms["BN_mod_mul_montgomery"]: STUB_RET1,
             0x0001D984: STUB_RET1, syms["BN_from_montgomery"]: STUB_RET1,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
          }),
          ((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x60, BUF_BASE + 0x100, 0), {
             BUF_BASE + 0x20: struct.pack("<4I", BUF_BASE + 0x220, 1, 2, 0),
             BUF_BASE + 0x40: struct.pack("<4I", BUF_BASE + 0x240, 1, 2, 0),
             BUF_BASE + 0x60: struct.pack("<4I", BUF_BASE + 0x200, 1, 2, 0),
             BUF_BASE + 0x200: struct.pack("<I", 0x10001),
             BUF_BASE + 0x220: struct.pack("<I", 0),
             BUF_BASE + 0x240: struct.pack("<I", 0x15),
             0x0001C728: STUB_BX_LR, syms["BN_CTX_start"]: STUB_BX_LR,
             0x0001C74C: STUB_RET_VAL(BUF_BASE + 0x400), syms["BN_CTX_get"]: STUB_RET_VAL(BUF_BASE + 0x400),
             0x0001D93C: STUB_RET_VAL(BUF_BASE + 0x300), syms["BN_MONT_CTX_new"]: STUB_RET_VAL(BUF_BASE + 0x300),
             0x0001D72C: STUB_RET1, syms["BN_MONT_CTX_set"]: STUB_RET1,
             0x000099FC: STUB_RET0,
             0x000098B4: STUB_RET0,
             0x0001A008: STUB_RET_VAL(1), syms["BN_ucmp"]: STUB_RET_VAL(1),
             0x0001D5EC: STUB_RET1, syms["BN_nnmod"]: STUB_RET1,
             0x0001A560: STUB_RET1, syms["BN_set_word"]: STUB_RET1,
             0x0001D8F0: STUB_BX_LR, syms["BN_MONT_CTX_free"]: STUB_BX_LR,
             0x0001C798: STUB_BX_LR, syms["BN_CTX_end"]: STUB_BX_LR,
             0x0001A67C: STUB_BX_LR, syms["BN_clear_free"]: STUB_BX_LR,
          })],
         []),
        ("BN_mod_inverse", ROM_BASE + 0x0001E6B4,
         [((BUF_BASE, BUF_BASE + 0x20, BUF_BASE + 0x40, BUF_BASE + 0x100), {
             0x0001C74C: STUB_RET0, syms["BN_CTX_get"]: STUB_RET0,
          })],
         []),
        ("gpio_drv_ioctl", ROM_BASE + 0x00001B20,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0),
             BUF_BASE + 0x100: struct.pack("<10I", 1002, 0, 0, 0, 1, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<2I", BUF_BASE + 0x400, BUF_BASE + 0x500),
             BUF_BASE + 0x400: bytes([3, 10, 18, 26, 34]),
             BUF_BASE + 0x100: struct.pack("<10I", 1013, 0, 0, 2, 0, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<2I", BUF_BASE + 0x400, BUF_BASE + 0x500),
             BUF_BASE + 0x400: bytes([3, 10, 18, 26, 34]),
             BUF_BASE + 0x100: struct.pack("<10I", 1002, 0, 0, 1, 1, 0, 0, 0, 0, 0),
          }),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<2I", BUF_BASE + 0x400, BUF_BASE + 0x500),
             BUF_BASE + 0x400: bytes([3, 10, 18, 26, 34]),
             BUF_BASE + 0x100: struct.pack("<10I", 999, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          })],
         [(BUF_BASE + 0x108, 8), (BUF_BASE + 0x500 + 64 + 16, 1)]),
        ("pmu_drv_ioctl", ROM_BASE + 0x000069BC,
         [((BUF_BASE, BUF_BASE + 0x100), {
             **vic_map_mem(16, 5),
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x100: struct.pack("<10I", cmd, 0, 0xFF, 2, BUF_BASE + 0x400, 0, flag, 0, 0, 0),
             BUF_BASE + 0x400: struct.pack("<I", 0x55),
             0x90140030: struct.pack("<I", 0x10 if flag else 0),
             0x90140810: struct.pack("<I", 0x111 if flag else 0),
             0x0000C8E0: STUB_RET0, 0x0000CB18: STUB_RET0, 0x0000CB80: STUB_RET0,
             0x00006FC4: STUB_BX_LR, syms["pmu_install_sleep_code"]: STUB_BX_LR,
             0x00006954: STUB_RET0, syms["pmu_set_rail_state"]: STUB_RET0,
             0x00006320: STUB_BX_LR, syms["pmu_prepare_sleep"]: STUB_BX_LR,
             0x0000654C: STUB_BX_LR, syms["pmu_set_mode"]: STUB_BX_LR,
             0x000066C4: STUB_RET_VAL(7), syms["pmu_apply_pending_freq"]: STUB_RET_VAL(7),
             0x0000687C: STUB_RET_VAL(9), syms["pmu_enter_sleep_mode"]: STUB_RET_VAL(9),
             0x0000685C: STUB_BX_LR, syms["pmu_restore_clocks"]: STUB_BX_LR,
             0x00005E54: STUB_RET_VAL(1234), syms["pmu_get_clock_freq"]: STUB_RET_VAL(1234),
             0x00006994: STUB_BX_LR, syms["pmu_rails_off"]: STUB_BX_LR,
             0x00006454: STUB_BX_LR, syms["pmu_wakeup_enable"]: STUB_BX_LR,
             0x000063C4: STUB_BX_LR, syms["pmu_wakeup_disable"]: STUB_BX_LR,
             0x000062AC: STUB_BX_LR, syms["pmu_set_830_834_field"]: STUB_BX_LR,
             0x0000638C: STUB_BX_LR, syms["pmu_periph_off"]: STUB_BX_LR,
             0x0000641C: STUB_BX_LR, syms["pmu_periph_on"]: STUB_BX_LR,
             0x000064BC: STUB_BX_LR, syms["pmu_wakeup_ack"]: STUB_BX_LR,
             0x000064D8: STUB_BX_LR, syms["pmu_set_818_bit4"]: STUB_BX_LR,
             0x00005F10: STUB_RET1, syms["pmu_periph_is_off"]: STUB_RET1,
             0x00005FB4: STUB_RET_VAL(3), syms["pmu_find_wakeup_source"]: STUB_RET_VAL(3),
             0x00005FA8: STUB_RET_VAL(4), syms["pmu_get_rail_state"]: STUB_RET_VAL(4),
             0x00006358: STUB_RET_VAL(5), syms["pmu_get_busy_level"]: STUB_RET_VAL(5),
             0x000061A4: STUB_BX_LR, syms["pmu_set_800_mode"]: STUB_BX_LR,
             0x00006210: STUB_BX_LR, syms["pmu_clr_800_mode"]: STUB_BX_LR,
          }) for cmd, flag in (
              (1, 0), (1, 1), (7, 0), (100, 0), (101, 0), (102, 0), (103, 0),
              (1001, 0), (1002, 0), (1003, 0), (1004, 0), (1005, 0), (1006, 0),
              (1007, 0), (1008, 0), (1010, 0), (1011, 0), (1012, 0), (1013, 0),
              (1014, 0), (1015, 0), (1016, 0), (1017, 0), (1018, 0), (1019, 0),
              (1020, 0), (1021, 0), (1022, 1), (1023, 0), (1024, 0), (1025, 0),
              (1026, 0), (1027, 0), (1028, 0), (1029, 0), (1030, 0), (1031, 1),
              (1032, 1), (1032, 0), (1033, 0), (1034, 1), (1035, 0), (1035, 1),
              (1036, 0), (1037, 0), (1038, 0), (999, 0),
          )],
         [(BUF_BASE + 0x108, 8), (BUF_BASE + 0x300 + 56, 32), (0x90140020, 4), (0x9014083C, 8), (0x90140804, 4)]),
        # --- driver commands, constructors and callbacks (20 funcs) ---
        ("init_auth_tables", ROM_BASE + 0x0000113C,
         [((), {
             0x00001028: STUB_BX_LR, syms["auth_set_dev_tables"]: STUB_BX_LR,
          })],
         []),
        ("crypt_sha_process_block", ROM_BASE + 0x000012A4,
         [((BUF_BASE + 0x100,), {
             BUF_BASE + 0x100: struct.pack("<5I", 1006, 0, 0, 0, 0),
             0x00001218: STUB_BX_LR, syms["sha256_hw_process_block"]: STUB_BX_LR,
          }),
          ((BUF_BASE + 0x100,), {
             BUF_BASE + 0x100: struct.pack("<5I", 1006, 0, 0, 0, BUF_BASE + 0x200),
             0x00001218: STUB_BX_LR, syms["sha256_hw_process_block"]: STUB_BX_LR,
          })],
         []),
        ("crypt_sha_read_digest", ROM_BASE + 0x00001208,
         [((BUF_BASE + 0x100,), {
             BUF_BASE + 0x100: struct.pack("<5I", 1007, 0, 0, 0, 0),
             0x000011AC: STUB_BX_LR, syms["sha256_hw_read_digest"]: STUB_BX_LR,
          }),
          ((BUF_BASE + 0x100,), {
             BUF_BASE + 0x100: struct.pack("<5I", 1007, 0, 0, 0, BUF_BASE + 0x200),
             0x000011AC: STUB_BX_LR, syms["sha256_hw_read_digest"]: STUB_BX_LR,
          })],
         []),
        ("crypt_sha_drv_ioctl", ROM_BASE + 0x000012B4,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: struct.pack("<5I", cmd, 0, 0xFF, 0, BUF_BASE + 0x200),
             0x00001218: STUB_BX_LR, syms["sha256_hw_process_block"]: STUB_BX_LR,
             0x000011AC: STUB_BX_LR, syms["sha256_hw_read_digest"]: STUB_BX_LR,
          }) for cmd in (1, 7, 100, 101, 1006, 1007, 999)],
         [(BUF_BASE + 0x108, 4)]),
        ("efuse_read_id", ROM_BASE + 0x000016C4,
         [((BUF_BASE, BUF_BASE + 4, BUF_BASE + 8), {
             0x90140808: struct.pack("<I", 0x12345678),
             0x9014080C: struct.pack("<I", 0x01ABCDEF),
          }),
          ((BUF_BASE, BUF_BASE + 4, BUF_BASE + 8), {
             0x90140808: struct.pack("<I", 0xCAFEBABE),
             0x9014080C: struct.pack("<I", 0x00100001),
          })],
         [(BUF_BASE, 9)]),
        ("efuse_drv_ioctl", ROM_BASE + 0x000016F4,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE + 0x100: struct.pack("<5I", cmd, 0, 0xFF, 0, BUF_BASE + 0x200),
             0x90140808: struct.pack("<I", 0x87654321),
             0x9014080C: struct.pack("<I", 0x00A12345),
          }) for cmd in (1, 7, 100, 101, 1000, 999)],
         [(BUF_BASE + 0x108, 4), (BUF_BASE + 0x200, 9)]),
        ("boot_set_tlv_cbs", ROM_BASE + 0x000030E0,
         [((0, 0x11112222, 0x33334444), {}),
          ((1, 0x55556666, 0x77778888), {})],
         [(0xA402A5CC, 16)]),
        ("tlv_find_340", ROM_BASE + 0x00003A30,
         [((BUF_BASE, 0x40), {
             0x00010178: struct.pack("<2I", 0xE1A00002, 0xE12FFF1E),
             syms["tlv_find_tag"]: struct.pack("<2I", 0xE1A00002, 0xE12FFF1E),
          })],
         []),
        ("tlv_find_290", ROM_BASE + 0x00003A38,
         [((BUF_BASE, 0x40), {
             0x00010178: struct.pack("<2I", 0xE1A00002, 0xE12FFF1E),
             syms["tlv_find_tag"]: struct.pack("<2I", 0xE1A00002, 0xE12FFF1E),
          })],
         []),
        ("init_tlv_cbs", ROM_BASE + 0x00003A18,
         [((), {})],
         []),
        ("mf_data_drv_ioctl", ROM_BASE + 0x0000382C,
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", 0),
             BUF_BASE + 0x100: struct.pack("<5I", 1002, 0, 0, 0, 0),
          })] +
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x200 + 76: struct.pack("<I", BUF_BASE + 0x300),
             BUF_BASE + 0x300: struct.pack("<3I", BUF_BASE + 0x400, 0, 0x01),
             BUF_BASE + 0x400: struct.pack("<13I", 0x00020001, 0x11111111, 0x22222222, 0,
                                            0x33333333, h5, 0, 0x80, 0,
                                            0xAAAAAAAA, 0xBBBBBBBB, 0xCCCCCCCC, 0xDDDDDDDD),
             BUF_BASE + 0x100: struct.pack("<5I", cmd, 0, 0xFF, 0xEE, BUF_BASE + 0x500),
             0xA402A5CC: struct.pack("<6I", 0x10, 0x20, 0x30, 0x40, 0, 0),
             0x0000DF6C: STUB_RET0 if h5 == 0 else STUB_RET1,
             syms["boot_get_stage"]: STUB_RET0 if h5 == 0 else STUB_RET1,
             0x00003100: STUB_BX_LR, syms["mf_set_defaults"]: STUB_BX_LR,
             0x00003768: STUB_BX_LR, syms["mf_load"]: STUB_BX_LR,
             0x00003124: STUB_RET_VAL(5), syms["mf_read_dram_table"]: STUB_RET_VAL(5),
             0x000031F4: STUB_RET_VAL(9), syms["mf_read_code"]: STUB_RET_VAL(9),
          }) for cmd, h5 in (
              (1, 0), (1, 1), (7, 0), (100, 0), (101, 0), (1001, 0), (1002, 0),
              (1003, 0), (1004, 0), (1005, 0), (1006, 0), (1017, 0), (1018, 0),
              (1019, 0), (1020, 0), (1021, 0), (1022, 0), (1022, 1), (999, 0),
          )],
         [(BUF_BASE + 0x108, 8), (BUF_BASE + 0x500, 16), (0xA402A5CC + 16, 8)]),
        ("sfc_read_fifo", ROM_BASE + 0x00008CDC,
         [((BUF_BASE, BUF_BASE + 0x100, n), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x300: struct.pack("<I", 0x11223344),
          }) for n in (0, 1, 3, 4, 8)],
         [(BUF_BASE + 0x100, 4)]),
        ("sfc_write_fifo", ROM_BASE + 0x00008D24,
         [((BUF_BASE, BUF_BASE + 0x100, n), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
             BUF_BASE + 0x100: b"\x11\x22\x33\x44",
          }) for n in (0, 1, 3, 4, 8)],
         [(BUF_BASE + 0x300, 4)]),
        ("sfc_write_cmd_regs", ROM_BASE + 0x00008D70,
         [((BUF_BASE, 0x11, 0x22, 0x33, 0x44), {
             BUF_BASE: struct.pack("<I", BUF_BASE + 0x200),
          })],
         [(BUF_BASE + 0x200, 16)]),
        ("timer_drv_ioctl", ROM_BASE + 0x000093A8,
         [((0, BUF_BASE + 0x100), {}),
          ((BUF_BASE, 0), {}),
          ((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, 0),
          })] +
         [((BUF_BASE, BUF_BASE + 0x100), {
             BUF_BASE: struct.pack("<8I", 0, 0, 0, 0, 0, 0, 0, BUF_BASE + 0x200),
             BUF_BASE + 0x100: struct.pack("<10I", cmd, 0, 0xFF, 0, 0x11, 0, 0, 0x22, 0, ptr),
             BUF_BASE + 0x300: struct.pack("<H", 0x1234),
             0x00009478: STUB_RET_VAL(0x5678), syms["timer2_read_inv16"]: STUB_RET_VAL(0x5678),
             0x00009498: STUB_BX_LR, syms["delay_ms"]: STUB_BX_LR,
          }) for cmd, ptr in (
              (1, 0), (6, 0), (7, 0), (100, 0), (101, 0),
              (1001, 0), (1001, BUF_BASE + 0x300),
              (1002, 0), (1002, BUF_BASE + 0x300), (999, 0),
          )],
         [(BUF_BASE + 0x108, 4), (BUF_BASE + 0x200 + 20, 8), (BUF_BASE + 0x300, 2)]),
        ("init_mem_pools", ROM_BASE + 0x00009688,
         [((), {
             0xA402A9F8 + 0x20AC: struct.pack("<I", BUF_BASE + 0x100),
             0x0000DD50: STUB_RET0 if r == 0 else STUB_RET_VAL(r),
             syms["sys_create_mem_pools"]: STUB_RET0 if r == 0 else STUB_RET_VAL(r),
             0x00009814: STUB_BX_LR, syms["fatal_error_handler"]: STUB_BX_LR,
          }) for r in (0, -5)],
         []),
        ("thunk_is_model_cx2", ROM_BASE + 0x000117B4,
         [((), {
             0x00011708: STUB_RET0 if v == 0 else STUB_RET1,
             syms["is_model_cx2"]: STUB_RET0 if v == 0 else STUB_RET1,
          }) for v in (0, 1)],
         []),
        ("return_one", ROM_BASE + 0x000117C0,
         [((), {})],
         []),
        ("rsa_verify_raw", ROM_BASE + 0x00017DE4,
         [((7, BUF_BASE, 4, BUF_BASE + 0x100, 4, BUF_BASE + 0x200, 8), {
             BUF_BASE: b"ABCD",
             BUF_BASE + 0x100: b"WXYZ",
             0x00018C1C: struct.pack("<5I", 0xE59F3004, 0xE5803000, 0xE1A00003, 0xE12FFF1E, BUF_BASE + 0x500),
             syms["d2i_RSAPublicKey"]: struct.pack("<5I", 0xE59F3004, 0xE5803000, 0xE1A00003, 0xE12FFF1E, BUF_BASE + 0x500),
             0x00018E50: STUB_RET_VAL(4), syms["RSA_size"]: STUB_RET_VAL(4),
             0x0000A360: struct.pack("<5I", 0xE59F3004, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x600),
             syms["DMC_Allocate_Memory"]: struct.pack("<5I", 0xE59F3004, 0xE5813000, 0xE3A00000, 0xE12FFF1E, BUF_BASE + 0x600),
             0x00018E34: STUB_RET_VAL(dec), syms["RSA_public_decrypt"]: STUB_RET_VAL(dec),
             0x000153FC: STUB_RET0 if cmp_r == 0 else STUB_RET1,
             syms["memcmp"]: STUB_RET0 if cmp_r == 0 else STUB_RET1,
             0x00009E48: STUB_RET0 if dealloc_r == 0 else STUB_RET1,
             syms["DMC_Deallocate_Memory"]: STUB_RET0 if dealloc_r == 0 else STUB_RET1,
             0x00018E70: STUB_BX_LR, syms["RSA_free"]: STUB_BX_LR,
          }) for dec, cmp_r, dealloc_r in ((4, 0, 0), (4, 1, 0), (0, 0, 1), (4, 0, 1))] +
         [((7, BUF_BASE, 4, BUF_BASE + 0x100, 4, BUF_BASE + 0x200, 8), {
             0x00018C1C: STUB_RET0, syms["d2i_RSAPublicKey"]: STUB_RET0,
             0x00018E70: STUB_BX_LR, syms["RSA_free"]: STUB_BX_LR,
          })],
         [(0xA402FE44, 4)]),
        ("RSA_eay_init", ROM_BASE + 0x0001A8E0,
         [((BUF_BASE,), {BUF_BASE + 48: struct.pack("<I", v)}) for v in (0, 1, 0x10)],
         [(BUF_BASE + 48, 4)]),
    ]
    tests.extend(batch_m_tests)

    # Recording stubs: every call appends (r0..r3, stub index) to a log in scratch RAM, which
    # the dirty-page check compares, so call order and arguments must agree with the ROM.
    rec_code = BUF_BASE + 0xC000
    rec_log = BUF_BASE + 0xD000

    def rec_handler(idx, ret=0):
        return {rec_code + idx * 0x40: struct.pack(
            "<15I",
            0xE92D0030,  # push {r4, r5}
            0xE59F4024,  # ldr r4, =rec_log
            0xE5945000,  # ldr r5, [r4]
            0xE2855014,  # add r5, r5, #20
            0xE5845000,  # str r5, [r4]
            0xE0844005,  # add r4, r4, r5
            0xE59F5014,  # ldr r5, =idx
            0xE884002F,  # stm r4, {r0-r3, r5}
            0xE8BD0030,  # pop {r4, r5}
            0xE59F000C,  # ldr r0, =ret
            0xE12FFF1E,  # bx lr
            0, rec_log, idx, ret & 0xFFFFFFFF)}

    def rec(**rets):
        """Replace the named functions, in ROM and ELF, with recording stubs."""
        mem = {}
        for idx, (fn, ret) in enumerate(rets.items()):
            mem.update(rec_handler(idx, ret))
            jump = struct.pack("<2I", 0xE51FF004, rec_code + idx * 0x40)  # ldr pc, [pc, #-4]
            mem[rom_syms[fn]] = jump
            if fn in syms:
                mem[syms[fn]] = jump
        return mem

    def words(*vals):
        return struct.pack(f"<{len(vals)}I", *[v & 0xFFFFFFFF for v in vals])

    def gvar(name, *vals):
        return {data_syms[name]: words(*vals)}

    rn = random.Random(20270101)
    u32 = lambda: _auto_rand_u32(rn)
    B = BUF_BASE
    nu_rec = dict(TCT_Check_Stack=0, TCT_Protect=0, TCT_Unprotect=0, TCT_Unprotect_Specific=0,
                  TCT_Set_Current_Protect=0, TCT_Control_To_System=0)

    def resize_case():
        """Pool at B+0x1000, blocks prev/hdr/next/after in one ring, free list through `search`."""
        pool, b0, hdr = B + 0x1000, B + 0x1100, B + 0x1200
        cur = rn.randrange(8, 0x100, 4)
        nxt = hdr + 16 + cur
        gap = rn.randrange(0x18, 0x100, 4)
        aft = nxt + gap
        nfree = rn.randint(0, 1)
        search = rn.choice((nxt, aft)) if nfree else aft
        fl = (nxt, aft) if nfree else (aft, aft)
        size = rn.choice((cur, cur - 4, cur + 4, cur + gap, cur + gap - 20, cur + gap + 4, 0,
                          max(cur - 20, 0), max(cur - 40, 0), rn.randrange(0, 0x200)))
        mem = rec(**nu_rec)
        mem.update({
            pool: bytes(0x28) + words(rn.choice((4, 8, 20)), 0x1000, b0, search),
            b0: words(hdr, aft, 0, pool, 0, 0),
            hdr: words(nxt, b0, 0, pool, 0x11, 0x22),
            nxt: words(aft, hdr, nfree, pool, aft, aft),
            aft: words(b0, nxt, 1, pool, fl[0], fl[0]),
        })
        return (hdr + 16, size), mem

    def delete_pool_case(list_off, task_off, n):
        """Pool at B with n suspended waiters in a ring at B+0x200."""
        w = [B + 0x200 + i * 0x40 for i in range(n)]
        mem = rec(CSC_Remove_From_List=0, TCC_Resume_Task=rn.randint(0, 1), **nu_rec)
        mem[B] = bytes(rn.getrandbits(8) for _ in range(list_off)) + words(w[0] if w else 0)
        for i, a in enumerate(w):
            blk = bytearray(0x20)
            struct.pack_into("<2I", blk, 0, w[i - 1], w[(i + 1) % n])
            struct.pack_into("<I", blk, task_off, B + 0x800 + i * 0x100)
            mem[a] = bytes(blk)
        mem.update(gvar("DMD_Total_Pools", 3))
        mem.update(gvar("PMD_Total_Pools", 3))
        return (B,), mem

    def pool_info_case(pid, fifo, waiting):
        pool = bytearray(0x44)
        struct.pack_into("<I8s4I", pool, 0x14, pid, b"POOLNAME", *(u32() for _ in range(4)))
        pool[0x38] = fifo
        struct.pack_into("<2I", pool, 0x3C, waiting, B + 0x200 if waiting else 0)
        return ((B, *(B + 0x400 + i * 0x10 for i in range(8))),
                {B: bytes(pool), B + 0x200: words(0, 0, 0, 0, 0, 0xABCD1234), **rec(**nu_rec)})

    lut = bytes([0] + [(x & -x).bit_length() - 1 for x in range(1, 256)])

    def signal_shell_case():
        prio = rn.choice((0, 9, 77, 130, 255))
        alone = rn.randint(0, 1)
        others = rn.choice((0, 1 << rn.randint(0, 31)))
        other = B + 0x300
        task = bytearray(0x98)
        task[0x1A] = prio
        struct.pack_into("<I", task, 0x3C, rn.choice((0, 0x1234, 0x1234)))
        struct.pack_into("<3I", task, 0x44, *((B, B) if alone else (other, other)), 1 << (prio >> 3))
        struct.pack_into("<2I", task, 0x50, data_syms["TCD_Priority_List"] + 4 * prio, data_syms["TCD_Sub_Priority_Groups"] + (prio >> 3))
        task[0x58:0x5B] = bytes((1 << (prio & 7), rn.choice((0, 5, 5)), 1))
        struct.pack_into("<3I", task, 0x8C, rn.getrandbits(3), rn.getrandbits(3),
                         rn.choice((0, rec_code + 15 * 0x40)))
        group = bytearray(32)
        for g in range(32):
            if others >> g & 1:
                group[g] = 1 << rn.randint(0, 7)
        group[prio >> 3] |= 1 << (prio & 7)
        ready = [B + 0x4000 + 0x100 * (x & 15) for x in range(256)]
        ready[prio] = rn.choice((B, B if alone else other))
        return (), {
            B: bytes(task), other: bytes(0x44) + words(B, B),
            data_syms["TCD_Priority_List"]: words(*ready),
            data_syms["TCD_Sub_Priority_Groups"]: bytes(group),
            data_syms["TCD_Lowest_Set_Bit"]: lut,
            **gvar("TCD_Priority_Groups", others | 1 << (prio >> 3)),
            **gvar("TCD_Highest_Priority", rn.choice((prio, prio, 3, 256))),
            **gvar("TCD_Current_Thread", B),
            **rec(TCT_Set_Execute_Task=0, TCT_Signal_Exit=0, **nu_rec), **rec_handler(15)}

    def resume_case(prot, ret):
        return ((B + 0x200,), {B: bytes(0x38) + words(prot), **gvar("TCD_Current_Thread", B),
                               **rec(TCC_Resume_Task=ret, **nu_rec)})

    def bn(addr, data, limbs, neg=0):
        return {addr: words(data, len(limbs), 8, neg, 0), data: words(*limbs)}

    def asn1(addr, typ, data, null=False):
        return {addr: words(len(data), typ, 0 if null else addr + 0x40, 0), addr + 0x40: data.ljust(16, b"\xEE")}

    def asn1_pair():
        a = rn.randbytes(rn.randint(0, 6))
        b = rn.choice((a, rn.randbytes(len(a)), rn.randbytes(rn.randint(0, 6))))
        return ((B, B + 0x100), {**asn1(B, rn.choice((2, 0x102)), a), **asn1(B + 0x100, rn.choice((2, 0x102)), b)})

    def keypad_case(args, down):
        tbl = bytes(x for i in range(0x50 // 2) for x in (i % 9, i % 11))
        state = [0] * 9
        for r, c in down:
            state[r] |= 1 << c
        return args, {**gvar("g_keypad_ptr", B), B: tbl, data_syms["g_keypad_state"]: struct.pack("<9H", *state)}

    key_sets = ([], [(0, 0)], [(6, 2)], [(7, 3)], [(6, 2), (0, 0)], [(r, c) for r in range(9) for c in range(11)])
    none = [((), {})]
    batch_n_tests = [
        ("auth_set_dev_mode", ROM_BASE + 0x00001100, [((), rand_auth()) for _ in range(4)], []),
        ("auth_toggle_table_mode", ROM_BASE + 0x00001114, [((), rand_auth()) for _ in range(8)], []),
        ("auth_key_size_a", ROM_BASE + 0x0000114C, none, []),
        ("auth_get_key_a0", ROM_BASE + 0x00001158, none, []),
        ("auth_get_key_a1", ROM_BASE + 0x00001164, none, []),
        ("auth_get_key_a2", ROM_BASE + 0x00001170, none, []),
        ("auth_key_size_b", ROM_BASE + 0x0000117C, none, []),
        ("auth_get_key_b0", ROM_BASE + 0x00001188, none, []),
        ("auth_get_key_b1", ROM_BASE + 0x00001194, none, []),
        ("auth_get_key_b2", ROM_BASE + 0x000011A0, none, []),
        ("isrmgr_clear_slot", ROM_BASE + 0x00002AD8,
         [((s,), gvar("g_isrmgr", i, *(u32() for _ in range(66))))
          for i in (0, 1) for s in (0, 5, 32, 33, 0xFFFFFFFF)], []),
        ("isrmgr_get_slot", ROM_BASE + 0x00002B14,
         [((s, out), gvar("g_isrmgr", i, *(u32() for _ in range(66))))
          for i in (0, 1) for s in (0, 5, 32, 33, 0xFFFFFFFF) for out in (0, B)], []),
        ("nand_geom_block_pages", ROM_BASE + 0x00003ED4, [((), rand_geom()) for _ in range(8)], []),
        ("nand_part_clear_handle", ROM_BASE + 0x00005C44, [((), gvar("g_nand_part_handle", 5))], []),
        ("ptt_clear_handle", ROM_BASE + 0x000077D8, [((), gvar("g_ptt_handle", 5))], []),
        ("nand_clear_handle", ROM_BASE + 0x0001208C, [((), gvar("g_nand_handle", 5))], []),
        ("console_clear_stats", ROM_BASE + 0x00008128,
         [((), {data_syms["g_console"]: bytes([v]), **rec(serial_clear_stats=v + 7)}) for v in (0, 1, 255)], []),
        ("console_write_buf", ROM_BASE + 0x00008344,
         [((B, 12), {data_syms["g_console"]: bytes([v]), **rec(serial_write_buf=-v)}) for v in (0, 1)], []),
        ("uart_restore_regs", ROM_BASE + 0x00008918,
         [((0,), {})] + [((B,), {B: words(B + 0x200, *(u32() for _ in range(15)))}) for _ in range(4)], []),
        ("thunk_uart_restore_regs", ROM_BASE + 0x00008750,
         [((0,), {})] + [((B,), {B: words(B + 0x200, *(u32() for _ in range(15)))}) for _ in range(4)], []),
        ("timer_restore_sp804_all", ROM_BASE + 0x00009594,
         [((0,), {})] + [((B,), {B: words(*(u32() for _ in range(15)))}) for _ in range(6)], []),
        ("DMC_Memory_Block_Size", ROM_BASE + 0x00009BA4,
         [((B + 0x110,), {B + 0x100: words(B + 0x110 + n, 0, 0, pool),
                          **rec(DMF_Memory_Pool_Pointers=cnt), **gvar("g_nu_pool_ptrs", B + 0x500, B + 0x600, B + 0x700)})
          for n in (16, 400) for cnt in (0, 1, 3) for pool in (B + 0x500, B + 0x700, B + 0x900)], []),
        ("DMC_Resize_Memory", ROM_BASE + 0x00009C20, [resize_case() for _ in range(300)], []),
        ("DMC_Delete_Memory_Pool", ROM_BASE + 0x0000A138,
         [delete_pool_case(0x40, 0x14, n) for n in (0, 1, 2, 3) for _ in range(4)], []),
        ("PMC_Delete_Partition_Pool", ROM_BASE + 0x000170BC,
         [delete_pool_case(0x38, 0x10, n) for n in (0, 1, 2, 3) for _ in range(4)], []),
        ("DMF_Memory_Pool_Information", ROM_BASE + 0x0000A664,
         [((0,) + (B + 0x400,) * 8, rec(**nu_rec))] +
         [pool_info_case(pid, fifo, w) for pid in (0x44594E41, 0) for fifo in (0, 1) for w in (0, 2)], []),
        ("TCC_Current_Task_Pointer", ROM_BASE + 0x0000A7D0,
         [((), {**gvar("TCD_Current_Thread", c), B: words(0, 0, 0, tid)})
          for c in (0, B) for tid in (0x5441534B, 0x48495352)], []),
        ("CRYPTO_thread_id", ROM_BASE + 0x0001A830,
         [((), {**gvar("TCD_Current_Thread", c), B: words(0, 0, 0, tid)})
          for c in (0, B) for tid in (0x5441534B, 0x48495352)], []),
        ("TCC_Signal_Shell", ROM_BASE + 0x0000AA48, [signal_shell_case() for _ in range(300)], []),
        ("TCC_Relinquish", ROM_BASE + 0x0000AC18,
         [((), {B: bytes(0x1A) + bytes([prio]) + bytes(0x2D) + words(nx, 0, B + 0x200),
                **gvar("TCD_Current_Thread", B), **gvar("TCD_Highest_Priority", cur), **gvar("TCD_Priority_List", *range(1, 257)),
                **rec(TCT_Set_Execute_Task=0, **nu_rec)})
          for prio, cur in ((5, 5), (5, 4), (255, 255)) for nx in (B, B + 0x300)], []),
        ("TCC_Resume_Service", ROM_BASE + 0x0000B224,
         [((B + 0x200,), {**gvar("TCD_Current_Thread", 0), **rec(TCC_Resume_Task=r, **nu_rec)}) for r in (0, 1)] +
         [resume_case(p, r) for p in (0, B + 0x400) for r in (0, 1)], []),
        ("IOC_Resume_Driver", ROM_BASE + 0x00016B38,
         [resume_case(p, r) for p in (0, B + 0x400) for r in (0, 1)], []),
        ("TCC_Reset_Task", ROM_BASE + 0x0000B400,
         [((B, 0x1111, 0x2222), {B: bytes([0xA5]) * 0x18 + bytes([st]) + bytes([0xA5]) * 0x60,
                                 **rec(TCT_Build_Task_Stack=0, **nu_rec)}) for st in (0, 1, 10, 11, 12, 13)], []),
        ("TCC_Delete_Task", ROM_BASE + 0x0000B4C8,
         [((B,), {B: b"\xA5" * 32, **gvar("TCD_Total_Tasks", 4), **rec(CSC_Remove_From_List=0, **nu_rec)})], []),
        ("PMC_Create_Partition_Pool", ROM_BASE + 0x00016E7C,
         [((B, B + 0x100, B + 0x1000, total, part, susp),
           {B: b"\xA5" * 0x3C, B + 0x100: b"PARTPOOL", **gvar("PMD_Total_Pools", 2), **rec(CSC_Place_On_List=0, **nu_rec)})
          for total in (0, 64, 1000) for part in (1, 16, 57, 2000) for susp in (6, 11)], []),
        ("boot_assert_failed", ROM_BASE + 0x0000D368,
         [((B, 123), {B: b"file.c\0", **rec(console_printf=0, boot_fatal_error=0)})], []),
        ("boot_reboot", ROM_BASE + 0x0000D3CC, [((), rec(boot_reboot_or_poweroff=0))], []),
        ("stub_clear_dea0", ROM_BASE + 0x0000DEA0, [((B,), {B: words(99)})], []),
        ("thunk_memcpy", ROM_BASE + 0x0000DF64, [((B, B + 0x1000, n), rand_buf_pair()) for n in (0, 1, 32, 77)], []),
        ("thunk_memset", ROM_BASE + 0x0000DF68, [((B, 0x5A, n), rand_buf_pair()) for n in (0, 1, 32, 77)], []),
        ("boot_xmodem_update_nor", ROM_BASE + 0x0000DF80,
         [((chk, 0x77), rec(console_printf=0, xmodem_recv_stream=err, TCC_Task_Sleep=0, batt_is_ok=batt,
                            nor_cmd_erase=erase, nor_cmd_write=prog))
          for chk, err, batt, erase, prog in ((0, 0, 0, 0, 0), (1, 0, 0, 0, 0), (1, 0, 1, 0, 0), (1, 0, 1, 1, 0),
                                              (0, 0, 0, 0, 1), (0, 3, 0, 0, 0), (0, 256, 0, 0, 0))], []),
        ("keypad_only_ctrl", ROM_BASE + 0x0000E338, [keypad_case((), k) for k in key_sets], []),
        ("keypad_chord_doc_enter_ee", ROM_BASE + 0x0000E370, [keypad_case((), k) for k in key_sets], []),
        ("keypad_chord_doc_enter_2", ROM_BASE + 0x0000E398, [keypad_case((), k) for k in key_sets], []),
        ("keypad_chord_doc_enter_minus", ROM_BASE + 0x0000E3AC, [keypad_case((), k) for k in key_sets], []),
        ("keypad_chord_esc_menu_minus", ROM_BASE + 0x0000E3C0, [keypad_case((), k) for k in key_sets], []),
        ("keypad_only_enter", ROM_BASE + 0x0000E3D4, [keypad_case((), k) for k in key_sets], []),
        ("keypad_only_digit", ROM_BASE + 0x0000E414,
         [keypad_case((n,), k) for n in (0, 1, 9, 10, 0xFFFFFFFF)
          for k in (*key_sets, [(min(n + 25, 34) % 9, min(n + 25, 34) % 11)])], []),
        ("keypad_set_state", ROM_BASE + 0x0000E478, [((B,), rand_buf_pair(32))], []),
        ("thunk_console_puts", ROM_BASE + 0x0000F3F8, [((B,), rec(console_puts=0))], []),
        ("version_major", ROM_BASE + 0x0000FB24, [((v,), {}) for v in (0, 0x12345678, 0xFFFFFFFF)], []),
        ("version_minor", ROM_BASE + 0x0000FB2C, [((v,), {}) for v in (0, 0x12345678, 0xFFFFFFFF)], []),
        ("version_build", ROM_BASE + 0x0000FB38, [((v,), {}) for v in (0, 0x12345678, 0xFFFFFFFF)], []),
        ("boot_empty_str", ROM_BASE + 0x0000FB44, none, []),
        ("boot_const_290", ROM_BASE + 0x0000FF1C, none, []),
        ("boot_const_2a0", ROM_BASE + 0x0000FF24, none, []),
        ("sdram_top_region_1", ROM_BASE + 0x0001100C,
         [((), rec(sdram_size_mb_clamped=v)) for v in (0, 32, 64, 127)], []),
        ("sdram_top_region_2", ROM_BASE + 0x00011034,
         [((), rec(sdram_size_mb_clamped=v)) for v in (0, 32, 64, 127)], []),
        ("thunk_dmc_deallocate", ROM_BASE + 0x000112D8, [((B,), rec(DMC_Deallocate_Memory=-5))], []),
        ("alloc_4k_table", ROM_BASE + 0x0001132C, [((), rec(Dyn_Alloc_Zero_Words=B))], []),
        ("alloc_1k_table", ROM_BASE + 0x00011338, [((), rec(Dyn_Alloc_Zero_Words=B))], []),
        ("misc_set_chip_id", ROM_BASE + 0x000113D4, [((u32(), u32()), {}) for _ in range(4)], []),
        ("misc_set_field_8", ROM_BASE + 0x00011684, [((u32(),), {}) for _ in range(4)], []),
        ("is_model_10_tag0", ROM_BASE + 0x00011784,
         [((), {**gvar("g_misc_id", i, tag), **rec(misc_cache_chip_id=0)})
          for i in (0x10, 0x101) for tag in (0, 1, 0x100)], []),
        ("thunk_is_model_101", ROM_BASE + 0x000117B8, [((), rec(is_model_101=v)) for v in (0, 1)], []),
        ("thunk_is_model_10", ROM_BASE + 0x000117BC, [((), rec(is_model_10=v)) for v in (0, 1)], []),
        ("nand_reset_info", ROM_BASE + 0x000126AC,
         [((), {data_syms["g_nand_info"]: b"\xA5" * 48, **gvar("g_nand_info_loaded", 1)})], []),
        ("nand_raw_erase_blocks", ROM_BASE + 0x000126E0, [((u32(), u32()), rec(nand_cmd_erase_blocks=3)) for _ in range(4)], []),
        ("nand_raw_write_spare", ROM_BASE + 0x00012704, [((u32(), u32(), u32()), rec(nand_cmd_write_spare=3)) for _ in range(4)], []),
        ("nand_raw_read_spare", ROM_BASE + 0x00012720, [((u32(), u32(), u32()), rec(nand_cmd_read_spare=3)) for _ in range(4)], []),
        ("sha256_hw_test_reg8", ROM_BASE + 0x00012E80, [((u32(),), {0xCC000008: words(u32())}) for _ in range(6)], []),
        ("idle_swap_sleep_mode", ROM_BASE + 0x00012E98,
         [((u32(),), {data_syms["g_idle_sleep_mode"]: bytes([v])}) for v in (0, 1, 255)], []),
        ("board_halt", ROM_BASE + 0x00013080, [((), rec(gpio_pin28_pulse=0, pmu_cmd_set_mode=0))], []),
        ("vic_init_irq_map", ROM_BASE + 0x00013228, [((), gvar("g_vic_state", 1))], []),
        ("vic_get_periph_id", ROM_BASE + 0x00013424,
         [((), {VIC_BASE + 0xFE0: words(*(u32() for _ in range(4)))}) for _ in range(6)], []),
        ("pool_set_fallback", ROM_BASE + 0x00013788, [((v,), gvar("g_sysmem_pool_ptr", 9)) for v in (0, B)], []),
        ("pool_add_range", ROM_BASE + 0x00013820,
         [(a, gvar("g_pool_ranges", n))
          for a in ((B, 0x1000, 0x200, 64), (0, 1, 2, 3), (1, 0, 2, 3), (1, 2, 0, 3), (1, 2, 3, 0))
          for n in (0, 4, 9, 10, 0xFFFFFFFF)], []),
        ("rand_r", ROM_BASE + 0x00015398, [((B,), {B: words(v)}) for v in (0, 1, *(u32() for _ in range(20)))], []),
        ("dma_get_enabled", ROM_BASE + 0x00016738, [((), {0xBC00001C: words(u32())}) for _ in range(3)], []),
        ("dma_is_busy", ROM_BASE + 0x00016744, [((c,), {0xBC000020: words(0xA5)}) for c in range(8)], []),
        ("dma_start", ROM_BASE + 0x0001678C,
         [((c, u32(), u32(), u32(), u32(), u32()),
           {0xBC000100: words(*(u32() for _ in range(64))), **rec(dma_set_callback=0)}) for c in range(8)], []),
        ("ncs_free_result", ROM_BASE + 0x00017AB0,
         [((0,), {}), ((B,), {})] + [((B,), {B: words(B + 0x100), **rec(DMC_Deallocate_Memory=r)}) for r in (0, -4)], []),
        ("ncs_sig_call_fn0", ROM_BASE + 0x00017C30,
         [((0,), {})] +
         [((B,), {B: words(0, a, o) + struct.pack("<H2B", h, k, ch), B + 0x200: words(0x1234),
                  **gvar("g_ncs_sig_methods", rec_code, 0, 0, rec_code + 0x40), **rec_handler(0, 5), **rec_handler(1, 6)})
          for a, o, h, k, ch in ((B + 0x100, B + 0x200, 8, 4, 0), (B + 0x100, B + 0x200, 8, 4, 1),
                                 (B + 0x100, B + 0x200, 8, 4, 2), (0, B + 0x200, 8, 4, 0), (B + 0x100, 0, 8, 4, 0),
                                 (B + 0x100, B + 0x200, 0, 4, 0), (B + 0x100, B + 0x200, 8, 0, 0))], []),
        ("asn1_add_error", ROM_BASE + 0x00019288, [((B, u32()), {}) for _ in range(3)], []),
        ("ASN1_STRING_cmp", ROM_BASE + 0x00019298, [asn1_pair() for _ in range(60)], []),
        ("ASN1_INTEGER_cmp", ROM_BASE + 0x00019EB0, [asn1_pair() for _ in range(20)], []),
        ("ASN1_STRING_new", ROM_BASE + 0x00019360, [((), rec(ASN1_STRING_type_new=B))], []),
        ("ASN1_INTEGER_new", ROM_BASE + 0x00019730, [((), rec(ASN1_STRING_type_new=B))], []),
        ("ASN1_INTEGER_free", ROM_BASE + 0x000197D8, [((B,), rec(ASN1_STRING_free=0))], []),
        ("ASN1_INTEGER_get", ROM_BASE + 0x00019648,
         [((0,), {})] + [((B,), asn1(B, typ, rn.randbytes(n), null))
                         for typ in (2, 0x102, 3) for n in range(6) for null in (False, True)], []),
        ("BN_mask_bits", ROM_BASE + 0x0001A160,
         [((B, n), bn(B, B + 0x100, [rn.choice((0, 0x80, u32())) for _ in range(k)]))
          for k in (0, 1, 3, 5) for n in (0, 1, 31, 32, 33, 64, 95, 96, 159, 160, 500)], []),
        ("ncs_free_locks", ROM_BASE + 0x0001A708,
         [((), {**gvar("g_ncs_locks", *(rn.choice((0, B + 0x100 * i)) for i in range(10))),
                **rec(nu_delete_sem_and_free=0)}) for _ in range(6)], []),
        ("ncs_locks_attach", ROM_BASE + 0x0001A800, [((r,), rec(ncs_init_locks=0)) for r in range(5)], []),
        ("BN_mod_exp", ROM_BASE + 0x0001D584,
         [((B, B + 0x20, B + 0x40, B + 0x60, B + 0x80),
           {**bn(B + 0x60, B + 0x200, m), **rec(BN_mod_exp_mont=1, BN_mod_exp_recp=2)}) for m in ([], [6], [7], [7, 1])], []),
    ]
    for _nm, _ra in (("boot_info_get_46", ROM_BASE + 0x0000FB68), ("boot_info_get_44", ROM_BASE + 0x0000FB90),
                     ("boot_info_get_4c", ROM_BASE + 0x0000FBB8), ("boot_info_get_04", ROM_BASE + 0x0000FBE0),
                     ("boot_info_get_00", ROM_BASE + 0x0000FC08)):
        batch_n_tests.append((_nm, _ra, [
            ((), {0xA4012EB0: rn.randbytes(0x50), 0xA403F600: rn.randbytes(0x50), **rec(is_model_101=v)})
            for v in (0, 1)], []))
    for _nm, _ra in (("nand_get_info_byte1", ROM_BASE + 0x00012590), ("nand_get_info_byte0", ROM_BASE + 0x000125A8),
                     ("nand_get_user_spare_size", ROM_BASE + 0x00012608), ("nand_get_spare_size", ROM_BASE + 0x00012620)):
        batch_n_tests.append((_nm, _ra, [
            ((), {data_syms["g_nand_info"]: rn.randbytes(44), **rec(nand_load_info=0)}) for _ in range(3)], []))
    for _nm, _ra in (("vic_select_fiq", ROM_BASE + 0x0001332C), ("vic_softint_set", ROM_BASE + 0x000133A0),
                     ("vic_softint_clear", ROM_BASE + 0x000133C4), ("vic_raw_pending", ROM_BASE + 0x0001345C)):
        batch_n_tests.append((_nm, _ra, [
            ((i,), {**gvar("g_vic_irq_map", *(rn.randint(0, 31) for _ in range(33))),
                    VIC_BASE: words(*(u32() for _ in range(16)))}) for i in (0, 1, 17, 31)], []))
    # Constant-return and empty functions.
    for _nm, _ra in (
        ("pmu_nop_1", ROM_BASE + 0x00005F08),
        ("pmu_nop_2", ROM_BASE + 0x00005F0C),
        ("stub_zero_de28", ROM_BASE + 0x0000DE28),
        ("stub_zero_de30", ROM_BASE + 0x0000DE30),
        ("stub_zero_de38", ROM_BASE + 0x0000DE38),
        ("stub_zero_de40", ROM_BASE + 0x0000DE40),
        ("stub_nop_de54", ROM_BASE + 0x0000DE54),
        ("stub_zero_de58", ROM_BASE + 0x0000DE58),
        ("stub_zero_de60", ROM_BASE + 0x0000DE60),
        ("stub_zero_de68", ROM_BASE + 0x0000DE68),
        ("stub_zero_de70", ROM_BASE + 0x0000DE70),
        ("stub_zero_de78", ROM_BASE + 0x0000DE78),
        ("stub_zero_de88", ROM_BASE + 0x0000DE88),
        ("stub_zero_de90", ROM_BASE + 0x0000DE90),
        ("stub_minus1_de98", ROM_BASE + 0x0000DE98),
        ("stub_one_deb0", ROM_BASE + 0x0000DEB0),
        ("stub_one_deb8", ROM_BASE + 0x0000DEB8),
        ("stub_one_dec0", ROM_BASE + 0x0000DEC0),
        ("stub_one_dec8", ROM_BASE + 0x0000DEC8),
        ("stub_nop_e7b8", ROM_BASE + 0x0000E7B8),
        ("stub_nop_e7bc", ROM_BASE + 0x0000E7BC),
        ("stub_nop_ebe0", ROM_BASE + 0x0000EBE0),
        ("stub_zero_116a4", ROM_BASE + 0x000116A4),
        ("stub_zero_116ac", ROM_BASE + 0x000116AC),
        ("return_zero", ROM_BASE + 0x000117C8),
        ("board_nop", ROM_BASE + 0x00012EB0),
        ("ncs_des3_stub0", ROM_BASE + 0x000182D4),
        ("ncs_des3_stub1", ROM_BASE + 0x000182DC),
        ("ncs_des3_stub2", ROM_BASE + 0x000182E4),
        ("ncs_des3_stub3", ROM_BASE + 0x000182E8),
        ("ncs_des3_stub4", ROM_BASE + 0x000182EC),
        ("ncs_des3_stub5", ROM_BASE + 0x000182F0),
        ("ncs_cast_stub0", ROM_BASE + 0x000182F4),
        ("ncs_cast_stub1", ROM_BASE + 0x000182FC),
        ("ncs_cast_stub2", ROM_BASE + 0x00018304),
        ("ncs_cast_stub3", ROM_BASE + 0x00018308),
        ("ncs_cast_stub4", ROM_BASE + 0x0001830C),
        ("ncs_cast_stub5", ROM_BASE + 0x00018310),
        ("ncs_des_stub0", ROM_BASE + 0x00018314),
        ("ncs_des_stub1", ROM_BASE + 0x0001831C),
        ("ncs_des_stub_unused", ROM_BASE + 0x00018324),
        ("ncs_des_stub2", ROM_BASE + 0x00018328),
        ("ncs_des_stub3", ROM_BASE + 0x0001832C),
        ("ncs_des_stub4", ROM_BASE + 0x00018330),
        ("ncs_des_stub5", ROM_BASE + 0x00018334),
        ("ncs_md4_stub_init", ROM_BASE + 0x00018338),
        ("ncs_md4_stub_update", ROM_BASE + 0x00018340),
        ("ncs_md4_stub_final", ROM_BASE + 0x00018348),
        ("ncs_md5_stub_init", ROM_BASE + 0x00018350),
        ("ncs_md5_stub_update", ROM_BASE + 0x00018358),
        ("ncs_md5_stub_final", ROM_BASE + 0x00018360),
        ("ncs_sha256_stub_init", ROM_BASE + 0x00018388),
        ("ncs_sha256_stub_update", ROM_BASE + 0x00018390),
        ("ncs_sha256_stub_final", ROM_BASE + 0x00018398),
        ("ncs_blowfish_stub0", ROM_BASE + 0x000183A0),
        ("ncs_blowfish_stub1", ROM_BASE + 0x000183A8),
        ("ncs_blowfish_stub2", ROM_BASE + 0x000183B0),
        ("ncs_blowfish_stub3", ROM_BASE + 0x000183B4),
        ("ncs_blowfish_stub4", ROM_BASE + 0x000183B8),
        ("ncs_blowfish_stub5", ROM_BASE + 0x000183BC),
        ("ncs_sig_stub", ROM_BASE + 0x000183C0),
        ("ncs_rc2_stub0", ROM_BASE + 0x0001840C),
        ("ncs_rc2_stub1", ROM_BASE + 0x00018414),
        ("ncs_rc2_stub2", ROM_BASE + 0x0001841C),
        ("ncs_rc2_stub3", ROM_BASE + 0x00018420),
        ("ncs_rc4_stub0", ROM_BASE + 0x00018424),
        ("ncs_rc4_stub1", ROM_BASE + 0x0001842C),
        ("ncs_rc4_stub2", ROM_BASE + 0x00018434),
        ("ncs_unknown_stub0", ROM_BASE + 0x00018438),
        ("ncs_unknown_stub1", ROM_BASE + 0x00018440),
        ("ncs_unknown_stub2", ROM_BASE + 0x00018448),
        ("ncs_aes_stub0", ROM_BASE + 0x00018450),
        ("ncs_aes_stub1", ROM_BASE + 0x00018458),
        ("ncs_aes_stub_unused0", ROM_BASE + 0x00018460),
        ("ncs_aes_stub_unused1", ROM_BASE + 0x00018468),
        ("ncs_aes_stub_unused2", ROM_BASE + 0x00018470),
        ("ncs_aes_stub_unused3", ROM_BASE + 0x00018474),
        ("ncs_aes_stub2", ROM_BASE + 0x00018478),
        ("ncs_aes_stub3", ROM_BASE + 0x0001847C),
        ("ncs_aes_stub4", ROM_BASE + 0x00018480),
        ("ncs_aes_stub5", ROM_BASE + 0x00018484),
    ):
        batch_n_tests.append((_nm, _ra, none, []))
    tests.extend(batch_n_tests)

    total_cases = 0
    auto_specs = []
    import fuzz_cases
    core_fuzzed = {t[0] for t in fuzz_cases.iter_fuzz_cases()}
    def _make_hw_clear():
        reads = [0]
        def _cb(uc, access, addr, size, value, user_data):
            if addr == BUF_BASE + 0x210:
                reads[0] += 1
                if reads[0] == 2:
                    uc.mem_write(CALL_LOG, bytes(uc.mem_read(addr, 4)))
                    uc.mem_write(addr, struct.pack("<I", 0))
        return _cb
    def _make_timer2_tick():
        t = [0]
        def _cb(uc, access, addr, size, value, user_data):
            if addr == 0x900D0024:
                t[0] = (t[0] + 0x100) & 0xFFFF
                uc.mem_write(0x900D0024, struct.pack("<I", (~t[0]) & 0xFFFF))
        return _cb
    for name, rom_addr, cases, check_mem in tests:
        # Note: memset/auth_set_* return void in ROM (r0 clobbered), so check memory only for void functions.
        is_void = name in ("auth_set_prod_tables", "auth_set_dev_tables", "auth_toggle_dev_mode",
                    "auth_clear_dev_mode", "nand_part_set_blocks", "nand_part_restore_limit", "memset",
                    "pmu_wakeup_ack_all", "pmu_set_804_bit8", "pmu_clear_804_bit8",
                    "ptt_clear_entry", "uart_clear_stats", "vic_enable_irq", "vic_disable_irq",
                    "vic_set_intenable", "vic_clear_all_irqs", "pool_table_set_default",
                    "pool_table_set", "IOI_Initialize", "MBI_Initialize", "PII_Initialize",
                    "PMI_Initialize", "QUI_Initialize", "SMI_Initialize", "TMC_Init_Task_Timer",
                    "DMI_Initialize", "ERI_Initialize", "EVI_Initialize", "HII_Initialize",
                    "ERR_put_error", "BN_CTX_start", "pmu_prepare_sleep",
                    "vic_select_irq", "uart_save_regs", "sfc_set_clk_mode",
                    "sfc_set_clk_div", "CSC_Place_On_List", "CSC_Priority_Place_On_List", "CSC_Remove_From_List",
                    "pmu_set_direct_clock_reads", "set_verbose_log", "misc_cache_chip_id", "srand",
                    "zero_u32_array", "reverse_bytes", "strcpy_inline", "pmu_set_800_mode",
                    "pmu_clr_800_mode", "pmu_set_830_834_field", "fastboot_cache_clear",
                    "vic_save_state", "vic_restore_state", "sfc_set_xip",
                    "sfc_read_info", "boot_fatal_error_hook",
                    "log_stub", "decomp_finish", "decomp_init", "boot_before_jump_hook", "sha256_clock_off",
                    "BN_init", "BN_CTX_init", "nu_nop",
                    "SMC_Cleanup", "DMC_Cleanup", "PMC_Cleanup",
                    "sdram_cmd_init", "nand_part_cmd_restore_limit", "nand_part_cmd_limit_to_chip", "nand_part_cmd_locate_all",
                    "pmu_cmd_prepare_sleep", "pmu_cmd_clear_804_bit8", "pmu_cmd_set_804_bit8", "pmu_cmd_restore_clocks",
                    "pmu_cmd_wakeup_ack_all", "pmu_cmd_wakeup_ack", "pmu_cmd_rails_off", "pmu_cmd_1012",
                    "pmu_cmd_1011", "ptt_cmd_reload",
                    "crypt_sha_cmd_process_block", "crypt_sha_cmd_read_digest", "sdram_cmd_get_init_table", "sdram_cmd_set_init_table",
                    "pmu_cmd_set_830_834_field", "pmu_cmd_1015", "pmu_cmd_set_rail", "pmu_cmd_set_800_mode",
                    "pmu_cmd_reset", "pmu_cmd_set_mode", "pmu_cmd_set_818_bit4", "pmu_cmd_1009",
                    "pmu_cmd_wakeup_disable", "pmu_cmd_wakeup_enable", "pmu_cmd_periph_on", "pmu_cmd_periph_off",
                    "drv_broadcast_ready", "drv_broadcast_verbose", "isrmgr_hisr_trigger", "mf_set_defaults",
                    "nand_part_skip_bad_start", "pmu_restore_clocks", "pmu_rails_off", "console_set_port",
                    "nand_part_load_image", "nand_part_write", "nand_part_erase",
                    "nand_print_info", "decomp_feed_data", "crypto_init", "vic_choose_irq_map",
                    "dmc_free_if_in_pool", "X509_SIG_free", "BN_RECP_CTX_init", "BN_RECP_CTX_free",
                    "ASN1_STRING_free", "BN_MONT_CTX_init", "nand_part_cmd_set_blocks", "spi_nand_read_spare_bytes",
                    "pmu_set_mode", "keypad_wait_release", "fill_64k_pages", "dma_hisr_delete",
                    "dma_irq_dispatch", "ncs_init_locks", "CRYPTO_lock",
                    "gpio_deinit_hw", "sdram_size_mb_cx2", "nand_ctx_deinit", "nand_part_set_next_start",
                    "nand_part_limit_to_chip", "nand_part_locate_next", "pmu_periph_off",
                    "pmu_periph_on", "pmu_wakeup_ack", "pmu_set_818_bit4",
                    "pmu_rail0_off", "pmu_rail1_off", "mmio_bic_locked", "mmio_orr_locked",
                    "console_has_data", "console_read_into", "console_puts", "uart_reset_stats_save",
                    "uart_deinit", "uart_tx_unlock", "uart_tx_lock", "uart_write_buf",
                    "uart_write_byte", "uart_write_str", "uart_read_byte", "sfc_abort",
                    "delay_ms_thunk", "run_init_array", "thunk_wdog_disable_a", "thunk_wdog_disable_b",
                    "boot_stop_until_on_key", "boot_set_progress", "boot_apply_bootdata", "boot_mfg_install_msg",
                    "boot_print_percent",
                    "keypad_copy_state", "keypad_irq_activate", "call_fn_ptr", "on_key_wait_release",
                    "thunk_wait_on_key_reset", "boot_fatal_error", "boot_save_load_time", "thunk_boot_get_version_u32", "__stack_chk_fail",
                    "stack_guard_init", "console_puts_if_enabled", "console_puts_if_verbose", "sha256_clock_on",
                    "gpio_pins_28_27_output", "idle_enable_sleep", "gpio_pin28_clr", "gpio_pin27_set",
                    "gpio_pin27_clr", "gpio_pin28_set", "gpio_pin28_pulse", "idle_exit_cb",
                    "board_power_off", "thunk_vsprintf_ext_0", "dma_set_callback", "dma_hisr_trigger",
                    "TMC_Stop_Task_Timer", "thunk_tmc_start_timer", "ncs_crypto_free",
                    "pmu_set_rail_state", "uart_irq_disable", "uart_irq_enable", "delay_ms",
                    "mmu_restore_boot_rom", "boot_set_lock_preset",
                    "nand_drv_unlock", "TCC_Task_Sleep", "mmu_unmap_ap0_sections",
                    "log_if_enabled", "dma_ch_irq_handler",
                    "sha256_hw_read_digest", "pmu_wakeup_disable", "BN_CTX_end",
                    "uart_irq_dispatch", "drv_close_all",
                    "gpio_save_int_masks", "gpio_init_hw", "isrmgr_hisr_handler", "sdram_replay_init_table",
                    "spi_nand_build_cmd", "nand_get_oob_wear_state", "nand_spare_scatter", "nand_spare_gather",
                    "nand_part_locate_all", "pmu_wakeup_enable", "pmu_step_freq_down", "pmu_step_freq_up",
                    "Drv_Broadcast_Request", "nand_load_info",
                    "TCC_Time_Slice", "keypad_hisr_handler", "log_u32_hex", "TMC_Stop_Timer",
                    "decomp_write_halfwords", "decomp_feed_header", "Drv_Common_Ioctl", "ASN1_put_object",
                    "bn_sqr_words", "TCI_Initialize",
                    "sha256_hash", "nand_part_drv_ioctl", "pmu_transition_band", "uart_rx_drain_fifo",
                    "uart_tx_pump_fifo", "boot_decompress_image", "boot_print_banner_info", "log_u32_dec",
                    "mmu_map_boot_rom", "idle_enter_cb", "bn_mul_normal", "bn_sqr_normal",
                    "uart_hisr_handler", "console_printf_ch", "console_printf", "boot_kernel_error",
                    "boot_set_ship_mode", "boot_print_option", "boot_maybe_start_wdog", "boot_keypad_init",
                    "boot_jump_to_image", "boot_check_battery", "boot_power_off", "console_reset_and_flush",
                    "boot_print_clocks",
                    "nand_drv_lock", "TCC_Dispatch_LISR", "TCC_Task_Shell", "INC_Initialize",
                    "TMC_Timer_HISR", "BN_free", "BN_clear_free",
                    "fatal_set_hook0", "fatal_set_hook1", "fatal_set_mode", "fatal_error_handler", "boot_stage1_init", "sdram_set_init_table", "BN_CTX_free",
                    "BN_MONT_CTX_free", "Application_Initialize",
                    "TCC_Task_Timeout", "ptt_read_last_entry", "ptt_drv_ioctl", "drv_init_all",
                    "mf_load", "boot_enter_recovery", "boot_run_mf_code", "boot_init_dram_table",
                    "boot_fastboot_resume", "boot_xmodem_update_or_reboot", "boot_load_and_exec_part", "boot_print_device_id",
                    "tlv_read_str_8040",
                    "sdram_drv_ioctl", "fmt_scientific_exp",
                    "TMC_Start_Timer", "mmu_init_sdram_tables", "TCC_Suspend_Task",
                    "timer_save_sp804_all", "TMI_Initialize", "boot_check_nand", "sfc_drv_ioctl",
                    "gpio_snapshot_regs", "mf_parse_block", "serial_drv_ioctl", "nand_drv_ioctl",
                    "gpio_drv_ioctl", "pmu_drv_ioctl", "boot_wait_on_key_reset",
                    "init_auth_tables", "crypt_sha_process_block", "crypt_sha_read_digest",
                    "crypt_sha_drv_ioctl", "efuse_read_id", "efuse_drv_ioctl",
                    "boot_set_tlv_cbs", "init_tlv_cbs", "mf_data_drv_ioctl",
                    "timer_drv_ioctl", "init_mem_pools")
        on_read_fn = None
        if name in ("sfc_abort", "sfc_reset"):
            on_read_fn = _make_hw_clear
        elif name in ("sfc_wait_rx_ready", "sfc_wait_tx_ready", "poll_until_timeout", "sfc_wait_cmd_complete",
                      "pmu_rail0_on", "pmu_rail1_on", "pmu_set_rail_state",
                      "keypad_wait_ready", "sdram_replay_init_table", "cx2_nand_hw_probe",
                      "sfc_read_data", "sfc_write_data", "pmu_rails_off", "delay_ms"):
            on_read_fn = _make_timer2_tick
        # console_reset_and_flush spins in `while (console_has_data_u8()) console_read_byte()` when mock drv7 status==0;
        # nand_part_erase passes the fuzzed mock drv24 arg0 straight as a loop count into nand_erase_good_blocks.
        if name not in core_fuzzed and name not in ("console_reset_and_flush", "nand_part_erase"):
            n_auto = 600
            auto_specs.append((name, rom_addr, cases, check_mem, not is_void, on_read_fn, n_auto))
        if is_void:
            elf_addr = syms[name]
            r_rom, r_elf = _get_runners(rom, code_bin)
            code_end = CODE_BASE + r_elf.code_size
            for idx, (args, mem_init) in enumerate(cases):
                _, uc_rom = run_once(rom, code_bin, rom_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
                _, uc_elf = run_once(rom, code_bin, elf_addr, args, mem_init, on_read=on_read_fn() if on_read_fn else None)
                for ma, mlen in check_mem:
                    b_rom = bytes(uc_rom.mem_read(ma, mlen))
                    b_elf = bytes(uc_elf.mem_read(ma, mlen))
                    if not _same_mem(r_rom, r_elf, b_rom, b_elf):
                        raise AssertionError(
                            f"{name} case {idx} mem[0x{ma:08X}:{mlen}]: "
                            f"rom={b_rom.hex()} != elf={b_elf.hex()}"
                        )
                pst = _check_post_state(name, r_rom, r_elf, code_end)
                if pst:
                    raise AssertionError(f"{name} case {idx} {pst}")
            n = len(cases)
        else:
            n = check_fn(rom, code_bin, syms, name, rom_addr, cases, check_mem, on_read_fn=on_read_fn)
        total_cases += n
        print(f"PASS  {rom_addr:08X} {name:<26s} ({n} cases)")
    print(f"smoke: {len(tests)}/{len(tests)} functions passed ({total_cases} cases)")

    if os.environ.get("FAST") == "1":
        print(f"difftest: {len(tests)}/{len(tests)} functions passed ({total_cases} total cases, FAST=1)")
        return

    global _FUZZ_SHARED
    _FUZZ_SHARED = (rom, code_bin, syms, auto_specs)
    jobs = max(1, int(os.environ.get("JOBS", os.cpu_count() or 1)))
    t0 = time.perf_counter()
    if jobs == 1:
        results = [_fuzz_worker((0, 1))]
    else:
        ctx = multiprocessing.get_context("fork")
        with ctx.Pool(jobs) as pool:
            results = pool.map(_fuzz_worker, [(w, jobs) for w in range(jobs)])
    elapsed = time.perf_counter() - t0
    fuzz_total = sum(r[0] for r in results)
    fuzz_bad = sum(r[1] for r in results)
    per = {}
    first_errs = []
    for _, _, p, fe in results:
        for k, (c, b) in p.items():
            oc, ob = per.get(k, (0, 0))
            per[k] = (oc + c, ob + b)
        if fe:
            first_errs.append(fe)
    print(f"fuzz:  {len(per)}/{len(tests)} functions, {fuzz_total} cases, {fuzz_bad} mismatches ({jobs} jobs, {elapsed:.2f}s)")
    if fuzz_bad:
        for k, (c, b) in sorted(per.items()):
            if b:
                print(f"  FAIL {k:<26s} {b}/{c} mismatches")
        raise AssertionError(first_errs[0])
    print(f"difftest: {len(tests)}/{len(tests)} functions passed ({total_cases + fuzz_total} total cases)")


if __name__ == "__main__":
    main()
