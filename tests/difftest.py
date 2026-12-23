#!/usr/bin/env python3
"""Differential test: original CX II BootROM functions (Unicorn) vs reconstructed C.

usage: tests/difftest.py <btrom.img.tns> <out/test.elf>
Maps the first 256 KB of btrom.img.tns at 0x00000000, SRAM at 0xA4020000..0xA4040000,
test code at 0x20000000, stack at 0x30000000..0x30010000, scratch buffers at
0x50000000..0x50010000, and return trap at 0x40000000.
"""
import csv, random, struct, subprocess, sys
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import (
    UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3,
    UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC,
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


def load_syms(elf_path):
    out = subprocess.check_output(["arm-none-eabi-readelf", "-sW", str(elf_path)], text=True)
    syms = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 8 and p[3] == "FUNC" and not p[7].startswith("$"):
            syms[p[7]] = int(p[1], 16)
    return syms


def run_once(rom, code_bin, addr, args=(), mem_init=None, max_insns=50000):
    uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    uc.mem_map(ROM_BASE, ROM_SIZE)
    uc.mem_write(ROM_BASE, rom)
    uc.mem_map(CODE_BASE, max(0x10000, (len(code_bin) + 0xFFF) & ~0xFFF))
    uc.mem_write(CODE_BASE, code_bin)
    uc.mem_map(STACK_BASE, 0x10000)
    uc.mem_map(TRAP, 0x1000)
    uc.mem_map(BUF_BASE, BUF_SIZE)
    uc.mem_map(SRAM_BASE, SRAM_SIZE)
    if mem_init:
        for a, data in mem_init.items():
            uc.mem_write(a, data)
    uc.reg_write(UC_ARM_REG_SP, STACK_TOP - 0x100)
    uc.reg_write(UC_ARM_REG_LR, TRAP)
    regs = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
    for r, v in zip(regs, args):
        uc.reg_write(r, v & 0xFFFFFFFF)
    uc.emu_start(addr, TRAP, count=max_insns)
    pc = uc.reg_read(UC_ARM_REG_PC)
    assert pc == TRAP, f"did not return to TRAP (pc=0x{pc:08X})"
    return uc.reg_read(UC_ARM_REG_R0), uc


def check_fn(rom, code_bin, syms, name, rom_addr, cases, check_mem=()):
    elf_addr = syms[name]
    for idx, (args, mem_init) in enumerate(cases):
        r0_rom, uc_rom = run_once(rom, code_bin, rom_addr, args, mem_init)
        r0_elf, uc_elf = run_once(rom, code_bin, elf_addr, args, mem_init)
        if r0_rom != r0_elf:
            raise AssertionError(
                f"{name} case {idx} args={tuple(hex(a) for a in args)}: "
                f"r0 rom=0x{r0_rom:08X} != elf=0x{r0_elf:08X}"
            )
        for ma, mlen in check_mem:
            b_rom = bytes(uc_rom.mem_read(ma, mlen))
            b_elf = bytes(uc_elf.mem_read(ma, mlen))
            if b_rom != b_elf:
                raise AssertionError(
                    f"{name} case {idx} mem[0x{ma:08X}:{mlen}]: "
                    f"rom={b_rom.hex()} != elf={b_elf.hex()}"
                )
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
        ("nand_geom_get_10", ROM_BASE + 0x00003E70, [((), rand_geom()) for _ in range(16)], []),
        ("nand_geom_page_align_down", ROM_BASE + 0x00003E80,
         [((rng.randint(0, 0xFFFFFFFF),), rand_geom()) for _ in range(16)], []),
        ("nand_geom_get_18", ROM_BASE + 0x00003EE4, [((), rand_geom()) for _ in range(16)], []),
        ("nand_geom_get_flag24", ROM_BASE + 0x00003EF4, [((), rand_geom()) for _ in range(16)], []),

        ("nand_stats_get", ROM_BASE + 0x000058D8,
         [((rng.randint(0, 20),), {0xA402A6CC: bytes(rng.getrandbits(8) for _ in range(128))}) for _ in range(16)], []),
        ("nand_map_get", ROM_BASE + 0x000058E8,
         [((rng.randint(0, 20),), {0xA4027BA0: bytes(rng.getrandbits(8) for _ in range(128))}) for _ in range(16)], []),
        ("nand_map_set", ROM_BASE + 0x000058F8,
         [((rng.randint(0, 20), rng.randint(0, 0xFFFFFFFF)), {0xA4027BA0: bytes(128)}) for _ in range(16)],
         [(0xA4027BA0, 128)]),
        ("nand_stats_latch", ROM_BASE + 0x00005908,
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
    ]

    total_cases = 0
    for name, rom_addr, cases, check_mem in tests:
        # Note: memset/auth_set_* return void in ROM (r0 clobbered), so check memory only for void functions.
        if name in ("auth_set_prod_tables", "auth_set_dev_tables", "auth_toggle_dev_mode",
                    "auth_clear_dev_mode", "nand_map_set", "nand_stats_latch", "memset"):
            elf_addr = syms[name]
            for idx, (args, mem_init) in enumerate(cases):
                _, uc_rom = run_once(rom, code_bin, rom_addr, args, mem_init)
                _, uc_elf = run_once(rom, code_bin, elf_addr, args, mem_init)
                for ma, mlen in check_mem:
                    b_rom = bytes(uc_rom.mem_read(ma, mlen))
                    b_elf = bytes(uc_elf.mem_read(ma, mlen))
                    if b_rom != b_elf:
                        raise AssertionError(
                            f"{name} case {idx} mem[0x{ma:08X}:{mlen}]: "
                            f"rom={b_rom.hex()} != elf={b_elf.hex()}"
                        )
            n = len(cases)
        else:
            n = check_fn(rom, code_bin, syms, name, rom_addr, cases, check_mem)
        total_cases += n
        print(f"PASS  {rom_addr:08X} {name:<26s} ({n} cases)")
    print(f"difftest: {len(tests)}/{len(tests)} functions passed ({total_cases} total cases)")


if __name__ == "__main__":
    main()
