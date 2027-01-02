#!/usr/bin/env python3
"""Differential test of src/bootloader/ and the shared files with an #ifdef BOOTLOADER: every function runs on
the same inputs as the boot loader's own copy.

usage: tests/loadertest.py [--write] [-v] [-j N] [BOOTLOADER_BIN OUT/loader/test.elf] [-f NAME ...]

There are no hand-written cases. Each function runs alone: calls to other functions are recorded with their
arguments and answered with made-up results, hardware registers and unknown memory read as made-up values, and both
sides get the same ones. New inputs are made from the constants the function compares with, until both outcomes of every
conditional instruction were seen or the case limit is reached. Compared are the calls, register accesses and
their order, the return value, saved registers, and all memory written.

--write  list the functions that passed in decomp/bootloader/tested.txt (read by tools/progress.py)
-v       one line per function, with the conditional instructions that only went one way

The unpacking functions of zlib run on real packed data instead, and the zip reader and ZIPFS on real files as well, see
tests/loader_zlib.py. LOGFS and the NAND devices under it also run on a simulated NAND, see tests/loader_logfs.py,
and the core of Nucleus FILE runs under the FAT code of the boot loader on made-up disks, see tests/loader_file.py.
"""
import argparse, bisect, multiprocessing, os, random, re, struct, subprocess, sys, zlib
from concurrent.futures import ProcessPoolExecutor, as_completed
from concurrent.futures.process import BrokenProcessPool
from pathlib import Path
from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_BLOCK, UC_HOOK_CODE, UC_HOOK_MEM_READ, \
    UC_HOOK_MEM_WRITE, UC_HOOK_MEM_UNMAPPED
from unicorn import arm_const as A

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
os.environ["TARGET"] = "bootloader"
sys.path.insert(0, str(ROOT / "tests"))
import link_test, loader_file, loader_logfs, loader_zlib, match_c, target

T = target.TARGETS["bootloader"]
BASE, RAM_END = T.base, 0x112E2000
DATA, BSS = 0x11286324, 0x1129D400          # initialised variables, zeroed variables
ELF_BASE, ELF_END = 0x12000000, 0x12100000   # in reach of a branch from the boot loader
STACK, STACK_END, SP0 = 0x30000000, 0x30020000, 0x3001F000
TRAP = 0x40000000
BUFS, BUF_PAGES = 0x50000000, 16            # what made-up pointers point to
STRINGS = 0x58000000
MMIO = ((0x8FFF0000, 0x10000), (0x90000000, 0x200000), (0xB0000000, 0x10000), (0xB8000000, 0x10000),
        (0xBC000000, 0x10000), (0xC0000000, 0x10000), (0xC4000000, 0x10000), (0xCC000000, 0x10000), (0xDC000000, 0x10000))
REGS = [getattr(A, f"UC_ARM_REG_R{i}") for i in range(13)]
SP, LR, PC, CPSR = A.UC_ARM_REG_SP, A.UC_ARM_REG_LR, A.UC_ARM_REG_PC, A.UC_ARM_REG_CPSR
M32 = 0xFFFFFFFF
MIN_CASES, MAX_CASES, MAX_BLOCKS, MAX_CALLS = 24, 1500, 20000, 120
ALL_BLOCKS = 800000                         # all cases of one function: long loops get fewer cases
# Small functions without side effects run for real, so their results mean something.
PURE = ("memcpy", "memcpy_words", "memset", "memcmp", "strlen", "strncpy", "strcpy", "strnchr", "posix_ptr_valid")
NO_ARGS = ("NU_Register_File_System",)      # what they call through a pointer has no parameters
SIZES = {"DrvReq": 40}                      # what a callee may write through a pointer to this struct

WORDS = struct.Struct("<1024I")
u32 = lambda b, o=0: struct.unpack_from("<I", b, o)[0]


# ---- prototypes ----------------------------------------------------------------------------------------------------
PROTO = re.compile(r"^(?:extern\s+|static\s+)?((?:const\s+|unsigned\s+|signed\s+|struct\s+)*\w+(?:\s+(?:long|int|char|short))*"
                   r"[\s*]+)(?:const\s+)?(\w+)\s*\(([^;{}]*)\)\s*(?:__attribute__\s*\(\(.*?\)\)\s*)?[;{]", re.M)


# zlib's names for types and its macro around parameter lists
ZLIB = (("OF\\(\\((.*?)\\)\\);", r"(\1);"), ("\\b(ZEXTERN|ZEXPORT|FAR|local)\\b", ""), ("\\b(z_streamp|gz_headerp)\\b", "struct z_stream *"),
        ("\\bvoidpf?\\b", "void *"), ("\\bBytef?\\b", "unsigned char"), ("\\b(uInt|uLong)f?\\b", "unsigned int"),
        ("\\bz_off_t\\b", "int"))


def split_params(s):
    out, depth, cur = [], 0, ""
    for c in s:
        depth += (c == "(") - (c == ")")
        if c == "," and not depth:
            out.append(cur)
            cur = ""
        else:
            cur += c
    return [p.strip() for p in out + [cur] if p.strip() not in ("", "void")]


def kind(t):
    """How a value of C type `t` is made and compared."""
    if re.search(r"unsigned int base$", t):
        return "base"                       # address of a device's registers
    t = re.sub(r"\b(volatile|extern|static|register)\b", "", t)
    if "*" in t or "(" in t or "[" in t:
        if re.search(r"\bchar\b", t) and "const" in t and t.count("*") == 1:
            return "str"
        m = re.search(r"struct (\w+)", t)
        if "const" in t and re.search(r"\bshort\b", t) and t.count("*") == 1:
            return "const:2"                # only these two bytes belong to it
        return "const" if "const" in t else "ptr:%d" % SIZES.get(m[1] if m else "", 4)
    if re.search(r"long long|double|uint64|int64", t):
        return "u64"
    u = "unsigned" in t or "char" in t and "signed" not in t
    if "char" in t:
        return "u8" if u else "s8"
    if "short" in t:
        return "u16" if u else "s16"
    return "void" if re.search(r"\bvoid\b", t) else "u32"


def prototypes():
    """{name: (return kind, [parameter kinds], variadic)}; the boot loader's headers and sources win"""
    out = {}
    files = sorted((ROOT / "src").rglob("*.h")) + sorted((ROOT / "src").rglob("*.c"))
    for f in sorted(files, key=lambda p: "bootloader" in p.parts):
        text = target.COMMENT.sub(" ", f.read_text())
        if "zlib" in f.parts:
            for old, new in ZLIB:
                text = re.sub(old, new, text, flags=re.S)
            text = re.sub(r"^\s+(?=\w)", "", text, flags=re.M)
        for m in PROTO.finditer(text):
            if m[1].split()[0] in ("return", "else", "typedef", "goto", "case"):
                continue
            ps = split_params(m[3])
            out[m[2]] = (kind(m[1]), [kind(p) for p in ps if p != "..."], "..." in ps)
    return out


# ---- the two images ------------------------------------------------------------------------------------------------
class Case:
    """The inputs of one run. Values are made when they are first needed and kept, so the other side gets the same."""

    def __init__(self, seed, args=None, stream=None, over=None):
        self.seed, self.args, self.stream, self.over = seed, args, stream or [], over or {}


class Side:
    def __init__(self, t, elf):
        self.t, self.elf = t, elf                       # elf: None for the boot loader itself
        uc = self.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        uc.ctl_set_cpu_model(A.UC_CPU_ARM_926)
        uc.mem_map(BASE, RAM_END - BASE)
        uc.mem_write(BASE, t.ram)
        uc.mem_map(STACK, STACK_END - STACK)
        uc.mem_map(TRAP, 0x1000)
        uc.mem_map(ELF_BASE, ELF_END - ELF_BASE)
        uc.mem_write(ELF_BASE, t.code)
        for base, size in MMIO:
            uc.mmio_map(base, size, self.on_mmio_read, base, self.on_mmio_write, base)
        uc.hook_add(UC_HOOK_BLOCK, self.on_block)
        uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write)
        uc.hook_add(UC_HOOK_MEM_UNMAPPED, self.on_unmapped)
        if not elf:
            uc.hook_add(UC_HOOK_MEM_READ, self.on_read)
        self.pages, self.written, self.cond_hooks = [], set(), []

    def on_block(self, uc, a, size, _):
        self.blocks += 1
        if self.blocks > MAX_BLOCKS:
            self.why = "limit"
            uc.emu_stop()
        elif not self.lo <= a < self.hi and a != TRAP:
            p = self.t.pure.get(a)
            if p and not (p == "mem" and (uc.reg_read(REGS[2]) > 0x8000 or self.past_end(a))) or self.t.in_pure(a) and not p:
                return
            self.why = "call"
            uc.emu_stop()

    def past_end(self, a):
        """True if a memory function would run over the end of the address space: Unicorn can crash on that."""
        regs = REGS[:1] if self.t.by_addr[a] in ("memset", "strlen", "strnchr") else REGS[:2]
        return any(self.uc.reg_read(x) >= 0xFFFF0000 for x in regs)

    def on_write(self, uc, access, a, size, value, _):
        if not STACK <= a < STACK_END:
            self.written.update(range(a & ~3, a + size, 4))

    def on_read(self, uc, access, a, size, value, _):
        if (a >= DATA or a < BASE) and not STACK <= a < STACK_END and not ELF_BASE <= a < ELF_END and len(self.reads) < 400:
            a &= ~3
            if a not in self.reads and not any(b <= a < b + n for b, n in MMIO):
                self.reads[a] = u32(uc.mem_read(a, 4))

    def on_unmapped(self, uc, access, a, size, value, _):
        self.fault = a
        for p in range(a & ~0xFFF, a + size, 0x1000):
            if p in self.pages:
                continue
            try:
                uc.mem_map(p, 0x1000)
            except UcError:
                return False
            self.pages.append(p)
            uc.mem_write(p, self.page(p))
        return True

    def page(self, p):
        if p == STRINGS:
            b = bytearray(self.t.strings)
        else:
            k = (p >> 12) * 2654435761 >> 7 & 1023
            b = bytearray(self.noise[4 * k:] + self.noise[:4 * k])
        for a, v in self.case.over.items():
            if p <= a < p + 0x1000:
                struct.pack_into("<I", b, a - p, v)
        return bytes(b)

    def draw(self, k):
        s = self.case.stream
        if self.drawn == len(s):
            s.append(self.t.make(self.rng, k))
        self.drawn += 1
        return s[self.drawn - 1]

    def on_mmio_read(self, uc, off, size, base):
        v = self.draw("mmio") & (1 << 8 * size) - 1
        self.trace.append(("read", base + off, size))
        return v

    def on_mmio_write(self, uc, off, size, v, base):
        self.trace.append(("write", base + off, size, self.sym(v)))

    def sym(self, v):
        """A value that is the same on both sides: what an address into the test ELF or the image stands for"""
        return self.t.meaning(v) if ELF_BASE <= v < ELF_BASE + len(self.t.code) or BASE <= v < DATA else v

    def call(self, a, lr):
        """Record a call and make up its result."""
        uc, t = self.uc, self.t
        name = t.name(a)
        ret, params, variadic = t.protos.get(name, ("u32", ["u32"] * (0 if t.f.name in NO_ARGS else 4), False))
        regs = [uc.reg_read(r) for r in REGS[:4]]
        sp = uc.reg_read(SP)
        word = lambda i: regs[i] if i < 4 else u32(uc.mem_read(sp + 4 * (i - 4), 4))
        vals, outs, i = [], [], 0
        for p in params:
            if p == "u64":
                i += i & 1
                vals += [word(i), word(i + 1)]
                i += 2
                continue
            v = word(i)
            i += 1
            v = v & 0xFF if p == "u8" else v & 0xFFFF if p == "u16" else v
            vals.append(self.sym(v))
            if STACK <= v < SP0 and p[:3] in ("ptr", "con"):
                n = int(p[4:]) if p[:3] == "ptr" else 16
                n = min(max(n, 16), SP0 - v) & ~3
                vals.append(bytes(uc.mem_read(v, 2)) if p == "const:2" else
                            tuple(self.sym(w) for w, in struct.iter_unpack("<I", uc.mem_read(v, n))))
                if p[:3] == "ptr":
                    outs.append((v, int(p[4:])))
        if variadic:
            f = word(i - 1)
            text = t.cstr(self, f)
            for c in re.findall(r"%[-+ #0]*(\*?)[\d.]*(\*?)(l*)(\w)", text):
                for _ in range(len(c[0]) + len(c[1])):
                    vals.append(word(i))
                    i += 1
                if c[3] in "feg" or c[2] == "ll":
                    i += i & 1
                    vals.append(word(i))
                    i += 1
                vals.append(self.sym(word(i)))
                i += 1
        self.trace.append((name,) + tuple(vals))
        for o, n in outs:
            if n == 4:
                if self.draw("coin") & 1:
                    uc.mem_write(o, struct.pack("<I", self.draw("word")))
            else:
                # a driver answers in the same request: change a few words
                for w in range(0, n, 4):
                    if w in (8, 12, 16) or self.draw("coin") & 3 == 0:
                        uc.mem_write(o + w, struct.pack("<I", self.draw("word")))
        k = len(self.trace) * 0x01010101
        r0 = 0x0BAD0000 ^ k if ret == "void" else self.draw(ret)
        r1 = self.draw("word") if ret == "u64" else 0x1BAD0000 ^ k
        for r, v in zip(REGS[:4] + REGS[12:], (r0, r1, 0x2BAD0000 ^ k, 0x3BAD0000 ^ k, 0xCBAD0000 ^ k)):
            uc.reg_write(r, v & M32)

    def run(self, f, case):
        uc, t = self.uc, self.t
        for p in self.pages:
            uc.mem_unmap(p, 0x1000)
        for p in {a & ~0xFF for a in self.written if BASE <= a < RAM_END} | {a & ~0xFF for a in getattr(self, "touched", ())}:
            uc.mem_write(p, t.ram[p - BASE:p - BASE + 0x100])
        self.pages, self.written, self.trace, self.reads = [], set(), [], {}
        self.case, self.blocks, self.drawn, self.why, self.fault = case, 0, 0, "", 0
        self.rng = random.Random(case.seed)
        self.noise = t.noise(case.seed)
        ret, params, _ = f.proto
        if case.args is None:
            case.args = [t.make(self.rng, p) for p in params]
        self.touched = set()
        for a, v in {**t.globals(f, case.seed), **{a: v for a, v in case.over.items() if BASE <= a < RAM_END}}.items():
            uc.mem_write(a, struct.pack("<I", v))
            self.touched.add(a)
        uc.mem_write(SP0 - 0x1000, self.noise + self.noise)
        words = []
        for p, v in zip(params, case.args):
            if p == "u64":
                words += [0] * (len(words) & 1) + [v & M32, zlib.crc32(struct.pack("<I", v))]
            else:
                words.append(v & M32)
        for i, r in enumerate(REGS):
            uc.reg_write(r, words[i] if i < min(4, len(words)) else 0x77000000 + i)
        if len(words) > 4:
            uc.mem_write(SP0, struct.pack("<%dI" % (len(words) - 4), *words[4:]))
        uc.reg_write(CPSR, 0x400001D3)
        uc.reg_write(SP, SP0)
        uc.reg_write(LR, TRAP)
        self.lo = pc = f.elf if self.elf else f.addr
        self.hi = self.lo + (f.elf_size if self.elf else f.size)
        calls, err = 0, ""
        while pc != TRAP:
            self.why = ""
            try:
                uc.emu_start(pc, TRAP)
            except UcError as e:
                pc = uc.reg_read(PC)
                if self.lo <= pc < self.hi or t.in_pure(pc):
                    err = f"{e}, address {self.fault:#x}"
                    break
                self.why = "call"               # through a made-up function pointer
            pc = uc.reg_read(PC)
            if self.why == "limit":
                err = "endless loop"
                break
            if self.why == "call":
                lr = uc.reg_read(LR)
                self.call(pc, lr)
                calls += 1
                pc = lr & ~3
                if calls > MAX_CALLS:
                    err = "limit"
                    break
                if pc != TRAP and not self.lo <= pc < self.hi and not t.in_pure(pc):
                    err = "noreturn"                # the callee never comes back
                    break
                uc.reg_write(CPSR, uc.reg_read(CPSR) & ~0x20)
        self.err = err
        if err in ("limit", "noreturn") or not err:
            self.state = () if err else tuple(self.sym(uc.reg_read(r)) for r in REGS[4:12] + [SP]) + self.result(ret)
        else:
            self.state = ()
        return self

    def result(self, ret):
        r0 = self.uc.reg_read(REGS[0])
        if ret == "void":
            return ()
        if ret == "u64":
            return r0, self.uc.reg_read(REGS[1])
        return (self.sym(r0),)


class Func:
    pass


class Tester:
    def __init__(self, image, elf):
        self.image = image
        self.ram = image + bytes(RAM_END - BASE - len(image))
        self.code = Path(str(elf) + ".bin").read_bytes()
        self.addrs = {**{n: a for a, n in match_c.library_functions(match_c.Rom(image)).items()}, **T.names()}
        self.by_addr = {a: n for n, a in self.addrs.items()}
        self.vars = T.data_syms()
        self.protos = prototypes()
        sizes = T.funcs()
        self.elf_funcs, self.elf_objs = {}, {}
        for l in subprocess.check_output([str(match_c.build.find_gcc441() / "arm-none-eabi-readelf"), "-sW", str(elf)],
                                         text=True).splitlines():
            p = l.split()
            if len(p) >= 8 and p[3] in ("FUNC", "OBJECT") and p[6] not in ("UND", "ABS"):
                (self.elf_funcs if p[3] == "FUNC" else self.elf_objs)[p[7]] = (int(p[1], 16), int(p[2], 0))
        self.elf_at = sorted((a, n, s) for n, (a, s) in self.elf_funcs.items())
        self.spans = sorted((a, a + n) for a, n in sizes.items())
        self.pure, self.pure_spans = {}, []
        for n, a in self.addrs.items():
            if n in PURE or n.startswith(("__aeabi_", "__gnu_", "__div", "__udiv", "__mod", "__cmp", "__ge", "__le", "__clz")):
                self.pure[a] = "mem" if n.startswith(("mem", "str")) else "lib"
                self.pure_spans.append((a, a + sizes.get(a, 0x400 if n.startswith("__") else 4)))
        # the size of some library functions is not known: they end where the next other function starts
        others = sorted(a for a in sizes if a not in self.pure)
        self.pure_spans = [(a, min([end] + others[bisect.bisect_right(others, a):][:1])) for a, end in self.pure_spans]
        self.funcs = []
        defined = {n for fs in link_test.loader_files(T) for f in fs for n, _ in match_c.c_functions(ROOT / f)}
        for n in sorted(defined, key=self.addrs.get):
            f = Func()
            f.name, f.addr, f.size = n, self.addrs[n], sizes.get(self.addrs[n], 0)
            f.elf, f.elf_size = self.elf_funcs[n]
            f.proto = self.protos[n]
            self.study(f)
            self.funcs.append(f)
        self.sides = None

    def in_pure(self, a):
        return any(lo <= a < hi for lo, hi in self.pure_spans)

    def study(self, f):
        """Constants the function uses, its variables, and its conditional instructions."""
        code = self.image[f.addr - BASE:f.addr - BASE + f.size]
        ws = [w for w, in struct.iter_unpack("<I", code[:len(code) & ~3])]
        pool = set()
        for i, w in enumerate(ws):
            if (w & 0x0F7F0000) == 0x051F0000:
                pool.add(i + 2 + (w & 0xFFF) // 4 * (1 if w >> 23 & 1 else -1))
            if (w & 0x0FFFFFF0) == 0x079FF100:
                for j in range(i + 2, len(ws)):
                    if not f.addr <= ws[j] < f.addr + f.size:
                        break
                    pool.add(j)
        imm, subs, f.conds, f.cmps, f.vars = set(), [0], {}, {}, []
        for i, w in enumerate(ws):
            if i in pool:
                if BASE + len(self.image) > ws[i] >= DATA or len(self.image) + BASE <= ws[i] < RAM_END:
                    f.vars.append(ws[i])
                elif not BASE <= ws[i] < RAM_END:
                    imm.add(ws[i])
                continue
            a = f.addr + 4 * i
            if (w >> 25 & 7) == 1 and w >> 28 != 15:
                r = (w >> 8 & 15) * 2
                v = ((w & 0xFF) >> r | (w & 0xFF) << (32 - r)) & M32 if r else w & 0xFF
                imm.add(v)
                if w >> 21 & 15 in (2, 4):
                    subs.append(v if w >> 21 & 15 == 2 else -v & M32)
            if w >> 28 not in (14, 15):
                f.conds[a] = w >> 28
            if (w & 0x0C100000) == 0x00100000 and w >> 21 & 15 in (8, 9, 10, 11, 2) and (w & 0x90) != 0x90:
                f.cmps[a] = w
        big = sorted({(x + y) & M32 for x in subs for y in subs if x + y}) if len(subs) < 30 else subs
        f.dict = sorted({(v + d) & M32 for v in imm | set(big) for d in (-1, 0, 1)}
                        | {(b + n) & M32 for b in big if 256 <= b < 65536 for n in range(0, 40)})[:4000]
        f.vars = sorted(set(f.vars))

    # made-up values ------------------------------------------------------------------------------------------------
    def make(self, r, k):
        d = self.f.dict
        x = r.random()
        if k == "coin":
            return r.getrandbits(8)
        if k == "str":
            return 0 if x < 0.04 else STRINGS + 64 * r.randrange(64)
        if k[:3] in ("ptr", "con"):
            return 0 if x < 0.05 else BUFS + 0x100 * r.randrange(16 * BUF_PAGES)
        if k == "base":
            return r.choice(MMIO)[0] + 0x1000 * r.randrange(16) if x < 0.5 else BUFS + 0x100 * r.randrange(16 * BUF_PAGES)
        if k == "mmio":
            return r.getrandbits(32) if x < 0.5 else 0 if x < 0.65 else M32 if x < 0.8 else 1 << r.randrange(32)
        v = 0 if x < 0.2 else r.choice(d) if x < 0.5 and d else r.randrange(12) if x < 0.7 else \
            BUFS + 0x100 * r.randrange(16 * BUF_PAGES) if x < 0.78 and k in ("word", "u32") else \
            1 << r.randrange(32) if x < 0.84 else M32 if x < 0.9 else r.getrandbits(32)
        return fit(v, k)

    def noise(self, seed):
        if self.noise_key != (self.f.name, seed):
            r = random.Random(seed ^ 0x5EED)
            self.noise_key = self.f.name, seed
            base = [self.make(r, "word") for _ in range(256)]
            self.noise_val = WORDS.pack(*(base + base[7:] + base[:7] + base[99:] + base[:99] + base[201:] + base[:201]))
        return self.noise_val

    def globals(self, f, seed):
        """{address: value} of variables the function names"""
        r, out = random.Random(seed ^ 0x610BA1), {}
        for v in f.vars:
            if v & 3 or v >= BSS and r.random() < 0.15 or v < BSS and r.random() < 0.8:
                continue
            for i in range(24 if v >= BSS else 1):
                if v + 4 * i < RAM_END:
                    out[v + 4 * i] = self.make(r, "word")
        return out

    # addresses -----------------------------------------------------------------------------------------------------
    def elf_func(self, a):
        i = bisect.bisect_right(self.elf_at, (a, "\x7f", 0)) - 1
        if i >= 0 and self.elf_at[i][0] <= a < self.elf_at[i][0] + self.elf_at[i][2]:
            return self.elf_at[i][1], a - self.elf_at[i][0]
        return None

    def name(self, a):
        if ELF_BASE <= a < ELF_BASE + len(self.code):
            f = self.elf_func(a)
            return f[0] if f and not f[1] else f"elf_{a:08X}"
        return self.by_addr.get(a, f"sub_{a:08X}")

    def meaning(self, v):
        """(function, offset), or the constant data found at v"""
        if v >= ELF_BASE:
            f = self.elf_func(v)
            if f:
                return f
            b = self.code[v - ELF_BASE:v - ELF_BASE + 256]
        else:
            i = bisect.bisect_right(self.spans, (v, M32)) - 1
            if i >= 0 and v < self.spans[i][1]:
                return self.by_addr.get(self.spans[i][0], hex(self.spans[i][0])), v - self.spans[i][0]
            b = self.image[v - BASE:v - BASE + 256]
        return "text", b[:b.index(0)] if 0 in b and b[0] else b[:4]

    def cstr(self, side, a):
        try:
            b = bytes(side.uc.mem_read(a, 256))
        except UcError:
            return ""
        return b.split(b"\0")[0].decode("latin1")

    # one function --------------------------------------------------------------------------------------------------
    def test(self, f, max_cases=MAX_CASES):
        if not self.sides:
            self.sides = Side(self, None), Side(self, True)
        self.f, self.noise_key = f, None
        rom, elf = self.sides
        r = random.Random(zlib.crc32(f.name.encode()))
        texts = [b"", b"1", b"25", b"0x1F", b"/documents/a.tns", b"image.bin", b"%d %s\n", b"A" * 40]
        texts = [(texts[i] if i < len(texts) else bytes(r.randrange(33, 127) for _ in range(r.randrange(1, 60)))) for i in range(64)]
        self.strings = b"".join(t.ljust(64, b"\0") for t in texts)
        seen, want, corpus = set(), 2 * len(f.conds), []
        cmps = []

        def on_cond(uc, a, size, _):
            seen.add((a, passes(f.conds[a], uc.reg_read(CPSR) >> 28)))

        def on_cmp(uc, a, size, _):
            if len(cmps) < 200:
                w = f.cmps[a]
                x = uc.reg_read(REGS[w >> 16 & 15]) if w >> 16 & 15 < 13 else 0
                if w >> 25 & 1:
                    k = (w >> 8 & 15) * 2
                    y = ((w & 0xFF) >> k | (w & 0xFF) << (32 - k)) & M32 if k else w & 0xFF
                else:
                    y = uc.reg_read(REGS[w & 15]) if w & 15 < 13 else 0
                cmps.append((x, y))

        hooks = [rom.uc.hook_add(UC_HOOK_CODE, on_cond, None, a, a) for a in f.conds]
        hooks += [rom.uc.hook_add(UC_HOOK_CODE, on_cmp, None, a, a) for a in f.cmps]
        n = clean = spent = 0
        fail = None
        quiet = 0
        while n < max_cases and (n < MIN_CASES or (len(seen) < want or clean < 8) and quiet < 500
                                 and (spent < ALL_BLOCKS or clean < 8)):
            case = Case(r.getrandbits(32)) if not corpus or r.random() < 0.35 else self.mutate(r, *r.choice(corpus[-40:]))
            before = len(seen)
            cmps.clear()
            a, b = rom.run(f, case), elf.run(f, case)
            n += 1
            quiet += 1
            clean += a.err in ("", "noreturn") or a.err in ("limit", "endless loop") and len(a.trace) > 3
            spent += a.blocks
            fail = self.compare(f, a, b)
            if fail and "UC_ERR_MAP" in a.err + b.err:
                # Unicorn sometimes misses a page that was just mapped: let a new emulator decide
                fail = self.compare(f, Side(self, None).run(f, case), Side(self, True).run(f, case))
            if fail:
                fail = f"case {n} args {[hex(x) for x in case.args]}: {fail}"
                break
            if len(seen) > before or n <= 3:
                corpus.append((case, dict(a.reads), list(cmps)))
                quiet = 0
        for h in hooks:
            rom.uc.hook_del(h)
        for s in self.sides:
            s.uc.ctl_flush_tb()
        if not fail and clean < 8:
            fail = f"only {clean} of {n} cases ran to the end ({a.err})"
        half = sorted(a for a in f.conds if len({(a, True), (a, False)} & seen) < 2)
        return f.name, n, len(seen), want, fail, [f"+{a - f.addr:x}" for a in half]

    def mutate(self, r, case, reads, cmps):
        """Change one input: to what it was compared with, or to a new value."""
        c = Case(case.seed, list(case.args), list(case.stream), dict(case.over))
        slots = [(c.args, i) for i in range(len(c.args))] + [(c.stream, i) for i in range(len(c.stream))]
        for _ in range(r.choice((1, 1, 1, 2, 3))):
            if cmps and r.random() < 0.6:
                x, y = r.choice(cmps)
                if r.random() < 0.3:
                    x, y = y, x
                y = (y + r.choice((0, 0, 1, -1))) & M32
                hit = [s for s in slots if s[0][s[1]] == x] + [a for a, v in reads.items() if v == x or x and v & 0xFFFF == x]
                if hit:
                    h = r.choice(hit)
                    if isinstance(h, tuple):
                        h[0][h[1]] = y
                    else:
                        c.over[h] = y
                    continue
            if reads and r.random() < 0.5:
                a = r.choice(sorted(reads))         # now and then a pointer to registers
                c.over[a] = self.make(r, "word") if r.random() < 0.9 else r.choice(MMIO)[0] + 0x100 * r.randrange(16)
            elif slots:
                s, i = r.choice(slots)
                k = self.f.proto[1][i] if s is c.args else "word"
                s[i] = self.make(r, k)
        if r.random() < 0.2 and c.stream:
            del c.stream[r.randrange(len(c.stream)):]
        params = self.f.proto[1]
        c.args = [fit(v, k) for v, k in zip(c.args, params)]
        return c

    def compare(self, f, a, b):
        endless = "endless loop" in (a.err, b.err) and min(a.blocks, b.blocks) > MAX_BLOCKS // 2
        if a.err != b.err and not endless:
            return f"boot loader ended with '{a.err}', C with '{b.err}'"
        for i, (x, y) in enumerate(zip(a.trace, b.trace)):
            if x != y:
                return f"step {i}: boot loader {show(x)}, C {show(y)}"
        if endless:         # a page border splits a block, so the two sides are not stopped at the same place
            return None
        if len(a.trace) != len(b.trace):
            return f"{len(a.trace)} calls and register accesses, C {len(b.trace)}"
        if a.state != b.state:
            return f"registers or result: boot loader {show(a.state)}, C {show(b.state)}"
        for p in sorted(a.written | b.written):
            x, y = u32(a.uc.mem_read(p, 4)), u32(b.uc.mem_read(p, 4))
            if x != y and a.sym(x) != b.sym(y):
                return f"memory {p:08X}: boot loader {x:08X}, C {y:08X}"
        return None


def fit(v, k):
    if k == "base":
        return v & 0xFFFFFFFC
    if k in ("u8", "u16"):
        return v & (0xFF if k == "u8" else 0xFFFF)
    if k in ("s8", "s16"):
        n = 8 if k == "s8" else 16
        v &= (1 << n) - 1
        return (v - (1 << n) if v >> (n - 1) else v) & M32
    return v & M32


def passes(c, f):
    n, z, cy, v = f >> 3 & 1, f >> 2 & 1, f >> 1 & 1, f & 1
    return bool((z, cy, n, v, cy and not z, n == v, not z and n == v)[c >> 1]) != bool(c & 1)


def show(t):
    return "(" + ", ".join(hex(x) if isinstance(x, int) else show(x) if isinstance(x, tuple) else str(x) for x in t) + ")"


TESTER = None
ZLIB_PARTS = 6
LOGFS_PARTS = FILE_PARTS = 12


def work(i):
    try:
        return TESTER.test(TESTER.funcs[i])
    except Exception as e:
        import traceback
        return TESTER.funcs[i].name, 0, 0, 0, "test harness: " + traceback.format_exc()[-600:], []


def set_ranges():
    TESTER.base, TESTER.ram_end, TESTER.elf_base, TESTER.elf_end, TESTER.passes = BASE, RAM_END, ELF_BASE, ELF_END, passes


def work_zlib(part):
    set_ranges()
    try:
        return (loader_zlib.test if part < ZLIB_PARTS else loader_zlib.test_zip)(TESTER, part % ZLIB_PARTS, ZLIB_PARTS)
    except Exception:
        import traceback
        return {"inflate" if part < ZLIB_PARTS else "zip_extract_packed": "test harness: " + traceback.format_exc()[-600:]}, 0, {}


def work_logfs(part):
    set_ranges()
    try:
        return loader_logfs.test(TESTER, part, LOGFS_PARTS)
    except Exception:
        import traceback
        return {"logfs_mount": "test harness: " + traceback.format_exc()[-600:]}, 0, False


def work_file(part):
    set_ranges()
    try:
        return loader_file.test(TESTER, part, FILE_PARTS)
    except Exception:
        import traceback
        return {"NU_Open": "test harness: " + traceback.format_exc()[-600:]}, 0


def zlib_results(parts):
    """Like the results of Tester.test(), for the functions that are only run on real packed data."""
    out = []
    for f in TESTER.funcs:
        if f.name in loader_zlib.NAMES:
            seen = set().union(*(s.get(f.name, ()) for _, _, s in parts))
            fail = next((bad[f.name] for bad, _, _ in parts if f.name in bad), None)
            half = sorted(a for a in f.conds if len({(a, True), (a, False)} & seen) < 2)
            out.append((f.name, sum(n for _, n, _ in parts) if f.name == "inflate" else 0, len(seen), 2 * len(f.conds), fail,
                        [f"+{a - f.addr:x}" for a in half]))
    return out


def main():
    global TESTER
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image", nargs="?", default=str(T.image))
    ap.add_argument("elf", nargs="?", default=str(ROOT / "out/loader/test.elf"))
    ap.add_argument("-f", "--functions", nargs="+", default=[])
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("-j", "--jobs", type=int, default=multiprocessing.cpu_count())
    ap.add_argument("--write", action="store_true")
    a = ap.parse_args()
    TESTER = Tester(T.read(a.image), a.elf)
    todo = [i for i, f in enumerate(TESTER.funcs) if not a.functions or f.name in a.functions]
    todo.sort(key=lambda i: -TESTER.funcs[i].size)
    packed = [i for i in todo if TESTER.funcs[i].name in loader_zlib.NAMES]
    todo = [i for i in todo if i not in packed]
    logs = any(TESTER.funcs[i].name in loader_logfs.CALLED for i in todo)
    core = any(loader_file.CORE[0] <= TESTER.funcs[i].addr < loader_file.CORE[1] for i in todo)
    res, parts, runs, file_runs = {}, [], [], []
    with ProcessPoolExecutor(min(a.jobs, len(todo) + len(packed) or 1), multiprocessing.get_context("fork")) as pool:
        jobs = [pool.submit(work_zlib, n) for n in range(2 * ZLIB_PARTS if packed else 0)]
        log_jobs = [pool.submit(work_logfs, n) for n in range(LOGFS_PARTS if logs else 0)]
        file_jobs = [pool.submit(work_file, n) for n in range(FILE_PARTS if core else 0)]
        names = {pool.submit(work, i): TESTER.funcs[i].name for i in todo}
        try:
            for job in as_completed(names):
                res[names[job]] = job.result()
            parts = [job.result() for job in jobs]
            runs = [job.result() for job in log_jobs]
            file_runs = [job.result() for job in file_jobs]
        except BrokenProcessPool:
            sys.exit("loadertest: a worker process crashed, probably in Unicorn; not finished: "
                     + " ".join(sorted(set(names.values()) - set(res))[:40]))
    if packed:
        res.update({r[0]: r for r in zlib_results(parts[:ZLIB_PARTS])})
        for bad, n, _ in parts[ZLIB_PARTS:]:    # the zip reader: both made-up inputs and real files have to pass
            for name, error in bad.items():
                res[name] = (*res.get(name, (name, 0, 0, 0))[:4], error, [])
        print(f"loadertest: {sum(n for _, n, _ in parts[:ZLIB_PARTS]):,} packed streams and "
              f"{sum(n for _, n, _ in parts[ZLIB_PARTS:])} zip files unpacked by both")
    if runs:
        for bad, _, _ in runs:
            for name, error in bad.items():
                res[name] = (*res.get(name, (name, 0, 0, 0))[:4], error, [])
        print(f"loadertest: {sum(n for _, n, _ in runs)} runs of LOGFS on a simulated NAND"
              + ("" if any(used for *_, used in runs) else ", without a real flash: there is no rom/flash.img"))
    if file_runs:
        for bad, _ in file_runs:
            for name, error in bad.items():
                res[name] = (*res.get(name, (name, 0, 0, 0))[:4], error, [])
        print(f"loadertest: {sum(n for _, n in file_runs)} runs of Nucleus FILE with FAT disks")
    bad = got = want = cases = 0
    for f in TESTER.funcs:
        if f.name not in res:
            continue
        name, n, g, w, fail, half = res[f.name]
        cases, got, want, bad = cases + n, got + g, want + w, bad + bool(fail)
        if fail:
            print(f"FAIL {name}: {fail}")
        elif a.verbose:
            print(f"ok   {name:<32s} {n:5d} cases, {g}/{w} outcomes" + (f", one way only: {' '.join(half)}" if half else ""))
    print(f"loadertest: {len(res) - bad} of {len(res)} functions pass, {cases:,} cases, "
          f"{got} of {want} outcomes of conditional instructions seen")
    if a.write and not a.functions:
        rows = [f"0x{f.addr - BASE:05X}\t{f.name}\n" for f in TESTER.funcs if not res[f.name][4]]
        (T.decomp / "tested.txt").write_text("# offset and name of each function that passed tests/loadertest.py (generated)\n" + "".join(rows))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
