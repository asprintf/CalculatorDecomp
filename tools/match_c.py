#!/usr/bin/env python3
"""Per-function byte match of src/*.c against an image using GCC 4.4.1.

usage: [TARGET=bootloader] tools/match_c.py IMAGE [--write] [-v] [NAME ...]

Compiles src/*.c via tools/build.py, then compares every function listed in
the target's names.tsv against the image (see tools/target.py). For the boot loader the
same files are compared with the boot loader's own bytes, src/bootloader/ wins over a shared
file that defines the same function, and the assembly files are compared function by function.
Link-dependent fields are compared by meaning:
  - BL / B (external): callee symbol name
  - LDR [pc, #imm]: loaded word or referenced symbol name
  - ADR: destination register only
String literals are compared by their text.
Trailing literal pool words referenced by the code are allowed.

--write  record results in match.json of the target (read by tools/progress.py)
-v       print one line per function
NAME ... check only these functions and show a unified diff on mismatch
"""
import argparse, csv, difflib, json, re, struct, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, match_lib, progress, target

TARGET = target.get()
BASE = TARGET.base

FUNC_ADDRS = TARGET.names()
DATA_SYMS = TARGET.data_syms()
DATA_ADDRS = {}
for _name, _addr in DATA_SYMS.items():
    DATA_ADDRS.setdefault(_addr, _name)
if TARGET.name != "bootrom":
    DATA_ADDRS.update({a: n for n, a in FUNC_ADDRS.items() if a in DATA_ADDRS})
# Symbols sharing one address link to the same bytes; compare them by the function or the first name.
ALIASES = {name: DATA_ADDRS[addr] for name, addr in DATA_SYMS.items() if DATA_ADDRS[addr] != name}


def c_functions(path):
    return [(n, FUNC_ADDRS[n]) for n in target.c_definitions(path.read_text()) if n in FUNC_ADDRS]


class Rom:
    def __init__(self, data):
        self.data = data[:TARGET.size]
        self.funcs = {a: (False, n) for a, n in TARGET.funcs().items()}
        self.name = {addr: name for name, addr in FUNC_ADDRS.items()}

    def u32(self, a):
        return struct.unpack_from("<I", self.data, a - BASE)[0]

    def target(self, a):
        if self.name.get(a, "").endswith("_veneer"):    # the linker's long branch: ldr pc, =target
            a = self.u32(a + 4)
        if a in self.funcs:
            return self.name.get(a, f"sub_{a:08X}")
        return self.name.get(a, f"0x{a:08X}")

    def word(self, v):
        if v in self.funcs:
            return self.target(v)
        if v in DATA_ADDRS:
            return DATA_ADDRS[v]
        if BASE <= v < BASE + len(self.data):
            return "<rom-data>"
        return v

    def has_string(self, a, text):
        return self.data[a - BASE:a - BASE + len(text)] == text if BASE <= a < BASE + len(self.data) else False


def _find_jt_words(code, start, jt_check=None):
    """Return set of byte offsets in `code` that are ARM jump-table entries."""
    jt = set()
    n = len(code)
    for i in range(0, n - 8, 4):
        w = struct.unpack_from("<I", code, i)[0]
        if (w & 0x0FFFFFF0) == 0x079FF100:  # ldr<cond> pc, [pc, Rm, lsl #2]
            t = i + 8
            min_target = start + n
            # Scan consecutive word entries pointing within [start, start + n)
            while t + 4 <= n and t < (min_target - start):
                e = struct.unpack_from("<I", code, t)[0]
                if start <= e < start + n and (e - start) % 4 == 0 and (jt_check is None or jt_check(t)):
                    jt.add(t)
                    if e > start + t and e < min_target:
                        min_target = e
                    t += 4
                else:
                    break
    return jt


def arm_tokens(code, start, call_at, lit_at, jt_check=None, pool=()):
    out, i, n = [], 0, len(code)
    jt = _find_jt_words(code, start, jt_check)
    while i + 4 <= n:
        w = struct.unpack_from("<I", code, i)[0]
        if i in pool:       # constants between the code of a long function: compared where they are loaded
            out.append("POOL")
            i += 4
            continue
        if i in jt:
            out.append(("JT", f"local+{w - start}"))
            i += 4
            continue
        if (w & 0x0E000000) == 0x0A000000 or (w & 0xFE000000) == 0xFA000000:
            off = (w & 0xFFFFFF) << 2
            if off & 0x2000000:
                off -= 0x4000000
            t = start + i + 8 + off
            if (w & 0xFE000000) == 0xFA000000:
                t += 2 * ((w >> 24) & 1)
                kind = "BL"
            else:
                kind = "BL" if (w & 0x01000000) else ("B", w >> 28)
            r = call_at(i, t)
            if kind != "BL" and start <= t < start + n and str(r).startswith(("0x", "local+")):
                r = f"local+{t - start}"
            out.append((kind, r))
            i += 4
            continue
        if (w & 0x0F7F0000) == 0x051F0000:
            d = w & 0xFFF
            la = start + i + 8 + (d if (w & 0x00800000) else -d)
            out.append(("LDR", (w >> 12) & 15, w & 0xF0400000, lit_at(la - start)))
            i += 4
            continue
        if (w & 0x0FEF0000) in (0x028F0000, 0x024F0000):
            out.append(("ADR", (w >> 12) & 15))
            i += 4
            continue
        out.append(w)
        i += 4
    return out


class ObjFuncs:
    def __init__(self, path):
        self.o = match_lib.Obj(path.name, path.read_bytes())
        self.funcs, self.at = {}, {}
        for k, (n, v, info, sh) in enumerate(self.o.syms):
            if (info & 0xF) == 2 and sh in self.o.data and not n.startswith("$"):
                self.funcs[n] = (sh, v, self.o.sizes[k])
                self.at[(sh, v)] = n
        self.rel = {}
        for sec, rels in self.o.rels.items():
            for off, info in rels:
                self.rel[(sec, off)] = self.o.syms[info >> 8]

    def code_end(self, sec, off, size):
        maps = self.o.map_at.get(sec, [])
        code = [v for v, m in maps if m in ("a", "t") and off <= v < off + size]
        last = max(code) if code else off
        ends = [v for v, m in maps if m == "d" and last < v < off + size]
        return min(ends) - off if ends else size

    def data_words(self, sec, off, size):
        """Offsets in a function that the assembler marked as data."""
        out, maps = set(), sorted(self.o.map_at.get(sec, []))
        for (v, m), (end, _) in zip(maps, maps[1:] + [(off + size, "")]):
            if m == "d":
                out |= set(range(v - off, min(end, off + size) - off, 4))
        return {i for i in out if i >= 0}

    def describe(self, sym, addend):
        n, v, info, sh = sym
        if sh == 0:
            n = ALIASES.get(n, n)
            return n if addend == 0 else (n, addend)
        if (info & 0xF) == 2 or (sh, addend) in self.at:
            return self.at.get((sh, v + addend), n)
        # Data defined in this TU (section symbol or .LANCHOR): name the object it
        # lands in, so the reference is checked against its data_syms.tsv address.
        t = v + addend
        for k, (on, ov, oinfo, osh) in enumerate(self.o.syms):
            if osh == sh and (oinfo & 0xF) == 1 and on in DATA_SYMS and ov <= t < ov + self.o.sizes[k]:
                on = ALIASES.get(on, on)
                return on if t == ov else (on, t - ov)
        if self.o.secs[sh][0].startswith(".rodata.str"):
            text = self.o.data[sh][t:]
            return "<string>", text[:text.index(b"\0") + 1]
        return "<rom-data>"


def pool_words(code, data_at):
    """Offsets of the constants inside `code`: marked as data by the assembler and loaded by an instruction."""
    loaded = set()
    for i in range(0, len(code) - 3, 4):
        w, = struct.unpack_from("<I", code, i)
        if i not in data_at and (w & 0x0F7F0000) == 0x051F0000:
            loaded.add(i + 8 + (w & 0xFFF) * (1 if w & 0x00800000 else -1))
    return loaded & data_at


def compare(rom, obj, name, addr):
    sec, off, size = obj.funcs[name]
    rthumb, rsize = rom.funcs[addr]
    if rthumb:
        return "mode", 0.0, "ROM is Thumb", None
    data = obj.o.data[sec]
    n = obj.code_end(sec, off, size)

    def o_call(i, t):
        s = obj.rel.get((sec, off + i))
        if s:
            return obj.describe(s, 0)
        return obj.at.get((sec, t), f"local+{t - off}")

    def o_lit(lo):
        p = off + lo
        if p < 0 or p + 4 > len(data):
            return None
        w, = struct.unpack_from("<I", data, p)
        s = obj.rel.get((sec, p))
        if s:
            return obj.describe(s, w)
        return rom.word(w)

    def r_call(i, t):
        return rom.target(t)

    def r_lit(lo):
        a = addr + lo
        return rom.word(rom.u32(a)) if BASE <= a < BASE + len(rom.data) - 3 else None

    def _norm_sym_off(toks_m, toks_r, raw_lits):
        out_m = []
        for (idx, (tm, tr)) in enumerate(zip(toks_m, toks_r)):
            if (isinstance(tm, tuple) and tm[0] == "LDR" and isinstance(tm[3], tuple) and tm[3][0] == "<string>"
                    and isinstance(tr, tuple) and tr[0] == "LDR" and rom.has_string(raw_lits.get(idx, 0), tm[3][1])):
                out_m.append(tr)
                continue
            if (isinstance(tm, tuple) and tm[0] == "LDR" and isinstance(tm[3], tuple)
                    and len(tm[3]) == 2 and tm[3][0] in DATA_SYMS
                    and isinstance(tr, tuple) and tr[0] == "LDR"
                    and (tr[3] == "<rom-data>" or isinstance(tr[3], int))
                    and raw_lits.get(idx) == DATA_SYMS[tm[3][0]] + tm[3][1]):
                out_m.append((tm[0], tm[1], tm[2], tr[3]))
            else:
                out_m.append(tm)
        return out_m

    r_raw_lits = {}
    def r_lit_raw(lo):
        a = addr + lo
        if BASE <= a < BASE + len(rom.data) - 3:
            w = rom.u32(a)
            return rom.word(w), w
        return None, None

    pool = pool_words(data[off:off + n], obj.data_words(sec, off, n))
    mine = arm_tokens(data[off:off + n], off, o_call, o_lit, pool=pool)
    theirs = arm_tokens(rom.data[addr - BASE:addr - BASE + min(n, rsize)], addr, r_call, r_lit, pool=pool)
    if len(mine) == len(theirs) and mine != theirs:
        for idx in range(0, min(n, rsize), 4):
            w = rom.u32(addr + idx)
            if (w & 0x0F7F0000) == 0x051F0000:
                d = w & 0xFFF
                la = addr + idx + 8 + (d if (w & 0x00800000) else -d)
                if BASE <= la < BASE + len(rom.data) - 3:
                    r_raw_lits[idx // 4] = rom.u32(la)
        mine = _norm_sym_off(mine, theirs, r_raw_lits)
    if mine == theirs and n <= rsize:
        lits = set()
        for i in range(0, n, 4):
            w = rom.u32(addr + i)
            if (w & 0x0F7F0000) == 0x051F0000:
                d = w & 0xFFF
                lits.add(addr + i + 8 + (d if (w & 0x00800000) else -d))
        p = addr + n
        while p < addr + rsize and p in lits:
            p += 4
        if p < addr + rsize:
            return "size", 0.99, f"code equal, ROM has {addr + rsize - p} extra bytes", (mine, theirs)
        return "match", 1.0, "", (mine, theirs)
    full_theirs = arm_tokens(rom.data[addr - BASE:addr - BASE + rsize], addr, r_call, r_lit)
    score = difflib.SequenceMatcher(None, mine, full_theirs, autojunk=False).ratio()
    note = "" if n <= rsize else f"GCC code is {n - rsize} bytes longer"
    return "differs", score, note, (mine, full_theirs)


def library_functions(rom):
    """{address: name} of the libgcc.a functions whose bytes are in this image"""
    import find_funcs
    return {BASE + 4 * i: syms[0][1] if syms else member
            for member, i, _, syms in find_funcs.find_libgcc(find_funcs.Search(find_funcs.words(rom.data)))}


def assembly_functions(tc, rom):
    """{address: (name, file, status)} of the functions in the .S files of this image."""
    import match_s
    files = match_s.spans(TARGET)
    built = match_s.collect_global_addrs(tc, files, {**DATA_SYMS, **FUNC_ADDRS}, TARGET)
    out = {}
    for rel, (base, size) in files:
        for name, addr in FUNC_ADDRS.items():
            if base <= addr < base + size and addr in rom.funcs:
                at, (_, n) = addr - base, rom.funcs[addr]
                same = built[rel][at:at + n] == bytes(rom.data[addr - BASE:addr - BASE + n])
                out[addr] = (name, rel, "assembly" if same else "differs")
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rom")
    ap.add_argument("names", nargs="*")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args(argv)
    tc = build.find_gcc441()
    if not tc:
        print("match_c: GCC 4.4.1 not found (set GCC441_BIN or unpack to /tmp/cs441): skipped")
        return 0
    rom = Rom(Path(a.rom).read_bytes())
    c_files = TARGET.c_files()
    if a.names:
        c_files = [f for f in c_files if any(n in a.names for n, _ in c_functions(ROOT / f))]
    results = {}
    with tempfile.TemporaryDirectory() as tmp:
        objs = build.compile_c(tc, Path(tmp), c_files)
        for f in c_files:
            obj = ObjFuncs(objs[f])
            for name, addr in c_functions(ROOT / f):
                if addr not in rom.funcs or (a.names and name not in a.names):
                    continue
                if addr in results and results[addr][1].startswith("src/bootloader/"):
                    continue
                if name not in obj.funcs:
                    results[addr] = (name, f, "missing", 0.0, "not in object", None)
                    continue
                results[addr] = (name, f) + compare(rom, obj, name, addr)
    count = {}
    for addr in sorted(results):
        name, f, st, score, note, toks = results[addr]
        count[st] = count.get(st, 0) + 1
        if a.verbose or a.names:
            print(f"{addr:08X} {name:<26s} {st:<8s} {100*score:5.1f}% {note}")
        if a.names and toks and st != "match":
            fmt = lambda t: f"{t:08X}" if isinstance(t, int) else repr(t)
            for l in difflib.unified_diff([fmt(t) for t in toks[1]], [fmt(t) for t in toks[0]],
                                          "ROM", "GCC", lineterm="", n=2):
                print("   " + l)
    matched = count.get("match", 0)
    extra = ", ".join(f"{v} {k}" for k, v in sorted(count.items()) if k != "match")
    print(f"match_c: {matched} of {len(results)} C functions byte-match with GCC 4.4.1" + (f"; {extra}" if extra else ""))
    if a.write and not a.names:
        funcs_json = {f"{addr:08X}": {"name": r[0], "status": r[2], "score": round(r[3], 3)}
                      for addr, r in sorted(results.items())}
        # Credit libgcc functions verified byte-for-byte by tools/match_lib.py
        libgcc_funcs = {addr: name for name, addr in FUNC_ADDRS.items() if name.startswith("__aeabi_")}
        if TARGET.name != "bootrom":
            for addr, r in results.items():
                funcs_json[f"{addr:08X}"]["file"] = r[1]
            libgcc_funcs = library_functions(rom)
            for addr, (name, f, st) in sorted(assembly_functions(tc, rom).items()):
                funcs_json[f"{addr:08X}"] = {"name": name, "status": st, "score": float(st == "assembly"), "file": f}
        for addr, name in sorted(libgcc_funcs.items()):
            funcs_json[f"{addr:08X}"] = {"name": name, "status": "library", "score": 1.0}
        out = {
            "compiler": "Sourcery G++ Lite 2009q3-68 (arm-none-eabi-gcc 4.4.1)",
            "flags": " ".join(build.DEFAULT_OPT + build.BASE_CFLAGS),
            "generated_by": "tools/match_c.py",
            "functions": funcs_json,
        }
        p = TARGET.progress / "match.json"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(json.dumps(out, indent=1) + "\n")
        print("match_c: wrote", p.relative_to(ROOT), f"(+{len(libgcc_funcs)} libgcc library matches)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
