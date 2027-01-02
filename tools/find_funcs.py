#!/usr/bin/env python3
"""List the functions of an image by following its control flow.

usage: [TARGET=bootloader] tools/find_funcs.py [--write] [--check]

Starts are: names already in names.tsv, call targets, tail-call targets, libgcc.a
members found by their bytes, and the first word after the end of each function.
--write  write decomp/.../funcs.txt (address, mode, size; literal pools included)
--check  compare the result with the existing funcs.txt
"""
import argparse, collections, struct, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, match_lib, target

PADDING = (0, 0xE1A00000, 0xE320F000)
BRANCH_RELOCS = (match_lib.R_ARM_PC24, match_lib.R_ARM_PLT32, match_lib.R_ARM_CALL, match_lib.R_ARM_JUMP24)


def words(data):
    return struct.unpack(f"<{len(data) // 4}I", data[:len(data) // 4 * 4])


def branch_target(i, w):
    """word index a b/bl at word index i jumps to"""
    off = w & 0xFFFFFF
    return i + 2 + (off - 0x1000000 if off & 0x800000 else off)


def saves_lr(w):
    """stmfd sp!, {..., lr} or str lr, [sp, #-4]!"""
    return (w & 0xFFFF4000) == 0xE92D4000 or w == 0xE52DE004


class Search:
    """Find a list of (value, mask) words in an image."""
    def __init__(self, W):
        self.W, self.at = W, collections.defaultdict(list)
        for i, w in enumerate(W):
            self.at[w].append(i)

    def find(self, pat):
        exact = [(len(self.at.get(v, ())), k, v) for k, (v, m) in enumerate(pat) if m == 0xFFFFFFFF]
        if not exact:
            return []
        _, k, v = min(exact)
        W, n = self.W, len(pat)
        return [i - k for i in self.at.get(v, ()) if i >= k and i - k + n <= len(W)
                and all((W[i - k + j] & m) == (x & m) for j, (x, m) in enumerate(pat))]


def find_libgcc(search, min_size=12):
    """[(member, word index, words, [(word offset, symbol)])] of the libgcc.a members in the image"""
    tc = build.find_gcc441()
    lib = build.find_libgcc(tc) if tc else None
    out = []
    for member, body in (match_lib.ar_members(lib) if lib else {}).items():
        o = match_lib.Obj(member, body)
        for sec in o.text:
            code = words(o.data[sec])
            if len(code) * 4 < min_size:
                continue
            rel = {off // 4: info & 255 for off, info in o.rels.get(sec, [])}
            pat = [(w, 0xFFFFFFFF) if rel.get(k, 40) == 40 else
                   (w & 0xFF000000, 0xFF000000) if rel[k] in BRANCH_RELOCS else (0, 0) for k, w in enumerate(code)]
            hits = search.find(pat)
            if len(hits) == 1:
                syms = sorted((v // 4, n) for n, v, info, sh in o.syms if sh == sec and info >> 4 and n[0] != "$")
                out.append((member, hits[0], len(code), syms))
    return out


class Finder:
    def __init__(self, tgt, data, names=None):
        """names={} finds the functions without using names.tsv"""
        self.t, self.W = tgt, words(data)
        self.idx = lambda a: (a - tgt.base) // 4
        self.lo, self.hi = map(self.idx, tgt.code)
        self.asm = [(self.idx(a), self.idx(b)) for a, b in tgt.asm]
        names = tgt.names() if names is None else names
        self.noreturn = {self.idx(names[n]) for n in ("__stack_chk_fail",) if n in names}
        self.lib = {i: i + n for _, i, n, _ in find_libgcc(Search(self.W))}
        self.lib_words = {w for a, b in self.lib.items() for w in range(a, b)}
        self.starts = {self.idx(a) for a in names.values() if tgt.code[0] <= a < tgt.code[1]} | {self.lo} | set(self.lib) \
            | {b for _, b in self.asm if self.lo <= b < self.hi}

    def in_asm(self, i):
        return any(a <= i < b for a, b in self.asm)

    def trace(self, s, lim):
        """(code words, pool words, calls and tail calls) of the function at s, which ends before lim"""
        W, code, pool, calls, todo = self.W, set(), set(), set(), [s]
        pushed = lambda: any(saves_lr(W[c]) for c in code)
        while todo:
            i, first = todo.pop(), True
            while s <= i < lim and i not in code and i not in pool:
                w = W[i]
                if not first and saves_lr(w) and pushed():
                    calls.add(i)            # ran into the next function: the call before it never returns
                    break
                code.add(i)
                cond, first = w >> 28, False
                always = cond == 14
                indirect_call = i > s and W[i - 1] == 0xE1A0E00F    # mov lr, pc
                if (w & 0x0E000000) == 0x0A000000:
                    t = branch_target(i, w)
                    if cond == 15 or w >> 24 & 1:
                        calls.add(t)
                        if always and t in self.noreturn:
                            break
                    elif s <= t < lim and not (always and t > i and saves_lr(W[t]) and (t == i + 1 or pushed())):
                        todo.append(t)
                    else:
                        calls.add(t)
                    if always and not w >> 24 & 1:
                        break
                elif (w & 0x0F7F0000) == 0x051F0000:                # ldr rX, [pc, #n]
                    pool.add(i + 2 + (w & 0xFFF) // 4 * (1 if w >> 23 & 1 else -1))
                    if w >> 12 & 15 == 15 and always and not indirect_call:
                        break
                elif (w & 0x0FFFFFF0) == 0x079FF100:                # ldr pc, [pc, rX, lsl #2]
                    j, end = i + 2, lim
                    while j < end:
                        t = (W[j] - self.t.base) // 4
                        if not s <= t < lim or W[j] & 3:
                            break
                        todo.append(t)
                        pool.add(j)
                        end = min(end, t) if t > j else end
                        j += 1
                    if always:
                        break
                elif always and not indirect_call and (
                        (w & 0x0FFFFFF0) == 0x012FFF10              # bx
                        or (w & 0x0E108000) == 0x08108000           # ldm {..., pc}
                        or (w & 0x0C10F000) == 0x0410F000           # ldr pc
                        or ((w & 0x0C00F000) == 0x0000F000 and (w >> 21 & 15) not in (8, 9, 10, 11)
                            and (w & 0x0FC000F0) != 0x90)):         # mov pc and similar
                    break
                i += 1
        return code, {p for p in pool if s <= p < lim}, calls

    def run(self):
        W, starts = self.W, self.starts
        while True:
            new, res, order = set(), {}, sorted(starts)
            for s, lim in zip(order, order[1:] + [self.hi]):
                if s in self.lib:
                    end = self.lib[s]
                elif s in self.lib_words:
                    continue
                else:
                    code, pool, calls = self.trace(s, lim)
                    new |= {t for t in calls if self.lo <= t < self.hi and t not in self.lib_words}
                    end = max(code | pool) + 1
                res[s] = end
                while end < lim and W[end] in PADDING:
                    end += 1
                # Inside assembly only labels and branch targets count: what is left there is data.
                if end < lim and end not in self.lib_words and not self.in_asm(end):
                    new.add(end)
            if new <= starts:
                return {self.t.base + s * 4: (e - s) * 4 for s, e in sorted(res.items())}
            starts |= new


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image", nargs="?")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    t = target.get()
    f = Finder(t, t.read(a.image))
    res = f.run()
    print(f"find_funcs: {len(res)} functions, {sum(res.values()):,} bytes, {len(f.lib)} libgcc members")
    if a.check:
        known = {x for x in t.funcs() if t.code[0] <= x < t.code[1]}
        show = lambda xs: " ".join(f"{x:X}" for x in xs) or "none"
        print(f"  listed {len(known)}\n  missed: {show(sorted(known - set(res)))}\n  extra: {show(sorted(set(res) - known))}")
    if a.write:
        p = t.decomp / "funcs.txt"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("# addr mode(0=ARM,1=Thumb) size_bytes\n" + "".join(f"0x{x:08X} 0 {n}\n" for x, n in res.items()))
        print("find_funcs: wrote", p.relative_to(target.ROOT))


if __name__ == "__main__":
    main()
