#!/usr/bin/env python3
"""Carry boot ROM names over to another image.

usage: TARGET=bootloader tools/carry_names.py [--write]

Compiles src/, looks for every boot ROM function in the image with the links masked,
and reads the addresses of the symbols it uses from the links found there. Evidence:
  same code     the whole function is there and every symbol it uses agrees
  by position   same code as other small functions; settled by its place between neighbours
  from callers  a function with the same code calls it here, but its own code differs
--write adds new rows to decomp/<target>/names.tsv and data_syms.tsv; rows that are
already there are never changed.
"""
import argparse, bisect, collections, csv, re, struct, sys, tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, match_c, target
from find_funcs import Finder, Search, branch_target, find_libgcc, words

EXACT = 0xFFFFFFFF


def local_object(obj, sec, at):
    """(name, offset into it) of the global defined in this object that covers `at`"""
    for k, (n, v, info, sh) in enumerate(obj.syms):
        if sh == sec and info & 15 == 1 and info >> 4 and v <= at < v + obj.sizes[k]:
            return n, at - v
    return None, 0


def compiled_functions(tc, files):
    """{name: (file, pattern, links)}; a link is (word, 'B' or 'L', symbol, addend)"""
    out = {}
    with tempfile.TemporaryDirectory() as tmp:
        objs = build.compile_c(tc, Path(tmp), files)
        for f in files:
            o = match_c.ObjFuncs(objs[f])
            for name, (sec, off, size) in o.funcs.items():
                data, code, pat, links = o.o.data[sec], o.code_end(sec, off, size), [], []
                for i in range(0, size - 3, 4):
                    w, = struct.unpack_from("<I", data, off + i)
                    branch = (w & 0x0E000000) == 0x0A000000 and i < code
                    sym = o.rel.get((sec, off + i))
                    if sym:
                        n, v, _, sh = sym
                        if branch:
                            pat.append((w & 0xFF000000, 0xFF000000))
                            links.append((i // 4, "B", o.at.get((sh, v), n) if sh else n, 0))
                        else:
                            pat.append((0, 0))
                            if sh:
                                n, w = (o.at[sh, v + w], 0) if (sh, v + w) in o.at else local_object(o.o, sh, v + w)
                            links.append((i // 4, "L", n, w))
                    elif branch and not off <= off + i + 8 + 4 * (branch_target(0, w) - 2) < off + size:
                        pat.append((w & 0xFF000000, 0xFF000000))
                        links.append((i // 4, "B", o.at.get((sec, off + 4 * branch_target(i // 4, w))), 0))
                    else:
                        pat.append((w, EXACT))
                out[name] = (f, pat, [l for l in links if l[2]])
    return out


def literal(W, i):
    """value the ldr rX, [pc, #n] at word i loads, or None"""
    w = W[i]
    if w & 0x0F7F0000 != 0x051F0000:
        return None
    j = i + 2 + (w & 0xFFF) // 4 * (1 if w >> 23 & 1 else -1)
    return W[j] if 0 <= j < len(W) else None


def assembly_functions(rom, names, sizes, data_syms):
    """The same for src/*.S, from the boot ROM's own bytes. Links of kind 'P' are literals that
    hold an address (named, or by their boot ROM address), 'V' literals with a plain value."""
    out, W, by_addr = {}, words(rom), {a: n for n, a in names.items()}
    pointers = {**{a: n for n, a in data_syms.items()}, **by_addr}
    for p in sorted((target.ROOT / "src").rglob("*.S")):
        m = re.search(r"BASE:\s*0x([0-9A-Fa-f]+)\s+SIZE:\s*0x([0-9A-Fa-f]+)", p.read_text())
        lo, size = int(m[1], 16), int(m[2], 16)
        for a in sorted(a for a in by_addr if lo <= a < lo + size and a in sizes):
            pat, links = [], []
            for i in range(sizes[a] // 4):
                w, v = W[a // 4 + i], literal(W, a // 4 + i)
                t = branch_target(a // 4 + i, w) * 4
                if (w & 0x0E000000) == 0x0A000000 and w >> 28 != 15 and not a <= t < a + sizes[a]:
                    pat.append((w & 0xFF000000, 0xFF000000))
                    links.append((i, "B", by_addr.get(t, f"rom_{t:08X}"), 0))
                    continue
                pat.append((0, 0) if 0xA4020000 <= w < 0xA4040000 else (w, EXACT))
                if v is not None:
                    is_ptr = v in pointers and v >= 0x1000 or 0xA4020000 <= v < 0xA4040000
                    links.append((i, "P", pointers.get(v, f"ram_{v:08X}"), 0) if is_ptr else (i, "V", "", v))
            out[by_addr[a]] = (str(p.relative_to(target.ROOT)), pat, links)
    return out


def solve(W, base, links, at):
    """{symbol: address} if the function sits at word `at`, None if its links disagree"""
    out = {}
    for i, kind, sym, add in links:
        w = W[at + i]
        if kind in "PV":
            v = literal(W, at + i)
            if kind == "V":
                if v != add:
                    return None
                continue
        else:
            v = base + 4 * branch_target(at + i, w) if kind == "B" else (w - add) & EXACT
        if out.setdefault(sym, v) != v:
            return None
    return out


class Carrier:
    def __init__(self, tgt, data, funcs, rom_names):
        self.t, self.W, self.funcs, self.rom = tgt, words(data), funcs, rom_names
        self.syms, self.placed, self.how, self.conflicts = {}, {}, {}, []
        search = Search(self.W)
        # A name may only go where the code itself shows a function start (assembly is exempt).
        starts = set(Finder(tgt, data, names={}).run())
        self.is_start = lambda a: a in starts or any(lo <= a < hi for lo, hi in tgt.asm)
        for _, i, _, syms in find_libgcc(search):
            by_off = collections.defaultdict(list)
            for off, n in syms:
                by_off[off].append(n)
            for off, ns in by_off.items():      # one name per address: the one GCC calls
                self.syms[min(ns, key=lambda n: (not n.startswith("__aeabi_"), n))] = tgt.base + 4 * (i + off)
        self.cand = {n: [(i, s) for i in search.find(p) for s in [self.solve(l, i)]
                         if s is not None and self.is_start(tgt.base + 4 * i)]
                     for n, (_, p, l) in funcs.items()}

    def solve(self, links, at):
        return solve(self.W, self.t.base, links, at)

    def fits(self, n, i, s):
        a = self.t.base + 4 * i
        return self.syms.get(n, a) == a and all(self.syms.get(k, v) == v for k, v in s.items())

    def accept(self, n, i, s, how):
        self.placed[n], self.how[n] = self.t.base + 4 * i, how
        self.syms.update(s)
        self.syms[n] = self.placed[n]

    def run(self):
        for n in sorted(self.funcs, key=lambda n: -len(self.funcs[n][1])):
            c = self.cand[n]
            if len(c) == 1 and len(self.funcs[n][1]) >= 12 and self.fits(n, *c[0]):
                self.accept(n, *c[0], "same code")
        while self.by_links() or self.by_position():
            pass

    def by_links(self):
        found = False
        for n, c in self.cand.items():
            if n not in self.placed:
                ok = [x for x in c if self.fits(n, *x)]
                if len(ok) == 1 and (n in self.syms or len(self.funcs[n][1]) >= 6):
                    self.accept(n, *ok[0], "same code")
                    found = True
        return found

    def by_position(self):
        """Identical small functions between the same two neighbours: assign them in order."""
        order = sorted((self.rom[n], n) for n in self.funcs if n in self.rom)
        taken, found = set(self.placed.values()), False
        anchors = [(r, self.placed[n], n) for r, n in order if n in self.placed]
        groups = collections.defaultdict(list)
        for r, n in order:
            if n not in self.placed and self.cand[n]:
                k = bisect.bisect(anchors, (r,))
                if 0 < k < len(anchors):
                    lo, hi = anchors[k - 1], anchors[k]
                    if 0 < hi[1] - lo[1] < 2 * (hi[0] - lo[0]) + 0x200:
                        groups[lo[2], hi[1], tuple(self.funcs[n][1])].append(n)
        for (lo, hi, pat), ns in groups.items():
            start = self.placed[lo] + 4 * len(self.funcs[lo][1])
            c = [x for x in self.cand[ns[0]] if start <= self.t.base + 4 * x[0] < hi and self.t.base + 4 * x[0] not in taken]
            if len(c) == len(ns):
                for n, x in zip(ns, c):
                    s = self.solve(self.funcs[n][2], x[0])
                    if s is not None and self.fits(n, x[0], s):
                        self.accept(n, x[0], s, "by position")
                        found = True
        return found


def add_rows(path, header, rows):
    old = list(csv.reader(open(path), delimiter="\t"))[1:] if path.is_file() else []
    have = {r[1] for r in old}
    new = [r for r in rows if r[1] not in have]
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w") as f:
        f.write("\t".join(header) + "\n")
        for r in sorted(old + new, key=lambda r: (int(r[0], 16), r[1])):
            f.write("\t".join(r) + "\n")
    print(f"carry_names: {path.relative_to(target.ROOT)}: {len(new)} rows added, {len(old)} kept")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write", action="store_true")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args()
    rom, t = target.get("bootrom"), target.get()
    if t is rom:
        sys.exit("carry_names: set TARGET to another image")
    tc = build.find_gcc441() or sys.exit("carry_names: GCC 4.4.1 not found")
    rom_names, rom_data = rom.names(), rom.data_syms()
    funcs = compiled_functions(tc, rom.c_files())
    funcs = {n: v for n, v in funcs.items() if n in rom_names}
    funcs.update(assembly_functions(rom.read(), rom_names, rom.funcs(), rom_data))
    c = Carrier(t, t.read(), funcs, rom_names)
    c.run()
    lo, hi = t.code
    callers = {n: v for n, v in c.syms.items() if n in rom_names and n not in c.placed and lo <= v < hi and c.is_start(v)
               and not n.startswith("__aeabi_")}
    how = collections.Counter(c.how.values())
    print(f"carry_names: {len(c.placed)} of {len(funcs)} functions found ({how['same code']} same code, "
          f"{how['by position']} by position), {len(callers)} more known from callers")
    if a.verbose:
        rest = [n for n in funcs if n not in c.placed and n not in callers]
        print("not found:", *sorted(rest, key=rom_names.get), sep="\n  ")
    if a.write:
        rows = [(f"0x{v:08X}", n, f"{c.how[n]} as boot ROM 0x{rom_names[n]:08X}, {funcs[n][0]}") for n, v in c.placed.items()]
        rows += [(f"0x{v:08X}", n, f"from callers, boot ROM 0x{rom_names[n]:08X} differs") for n, v in callers.items()]
        rows += [(f"0x{v:08X}", n, "libgcc.a") for n, v in c.syms.items() if n.startswith("__") and n not in rom_names and lo <= v < hi]
        rows += [(f"0x{v:08X}", n, "libgcc.a") for n, v in c.syms.items() if n.startswith("__aeabi_") and n in rom_names]
        add_rows(t.decomp / "names.tsv", ("addr", "name", "evidence"), rows)
        add_rows(t.decomp / "data_syms.tsv", ("addr", "name"),
                 [(f"0x{v:08X}", n) for n, v in c.syms.items() if n in rom_data])


if __name__ == "__main__":
    main()
