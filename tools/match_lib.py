#!/usr/bin/env python3
"""Byte-match the ROM's libgcc objects against Sourcery G++ Lite 2009q3-68 libgcc.a.

usage: tools/match_lib.py [path/to/btrom.img.tns] [LIBGCC_A]

Verifies the 6 default ARMv4T libgcc archive members present in the CX II BootROM
(first 256 KB, base 0x00000000), applying R_ARM_PC24 / R_ARM_CALL / R_ARM_JUMP24
relocations and requiring every byte to match.
"""
import struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build

BASE = 0x00000000
ROM_SIZE = 0x40000
# Verified placements in btrom.img.tns (first 256 KB)
PLACEMENTS = [
    (0x000135EC, "_udivsi3.o",       {"__aeabi_idiv0": 0x00013700}),
    (0x00013700, "_dvmd_tls.o",      {}),
    (0x0001F0A0, "_divsi3.o",        {"__aeabi_idiv0": 0x00013700}),
    (0x0001F1E8, "_arm_addsubdf3.o", {}),
    (0x0001F604, "_arm_muldivdf3.o", {}),
    (0x0001FAA0, "_arm_cmpdf2.o",    {"__aeabi_cdcmpeq": 0x0001FAB0, "__aeabi_cdcmple": 0x0001FB54, "__aeabi_cdrcmple": 0x0001FB38}),
    (0x0001FBE4, "_arm_fixdfsi.o",   {}),
]
R_ARM_PC24, R_ARM_PLT32, R_ARM_CALL, R_ARM_JUMP24, R_ARM_V4BX = 1, 27, 28, 29, 40


def ar_members(path):
    data = Path(path).read_bytes()
    if not data.startswith(b"!<arch>\n"):
        return {}
    pos, longnames, out = 8, b"", {}
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        name = hdr[:16].decode("latin1").strip()
        size = int(hdr[48:58].decode("latin1").strip() or 0)
        body = data[pos + 60:pos + 60 + size]
        if name == "//":
            longnames = body
        elif name.startswith("/") and name[1:].isdigit() and longnames:
            o = int(name[1:])
            name = longnames[o:longnames.index(b"\n", o)].decode("latin1")
        if name not in ("/", "//") and body.startswith(b"\x7fELF"):
            out[name.rstrip("/")] = body
        pos += 60 + size + (size & 1)
    return out


class Obj:
    """Minimal ELF32 little-endian relocatable object parser."""
    def __init__(self, label, data):
        self.label = label
        sh_off, = struct.unpack_from("<I", data, 0x20)
        sh_ent, sh_num, sh_str = struct.unpack_from("<HHH", data, 0x2E)
        secs = [struct.unpack_from("<10I", data, sh_off + i * sh_ent) for i in range(sh_num)]
        strtab = secs[sh_str]
        def nm(tab, o):
            s = data[tab[4] + o:]
            return s[:s.index(b"\0")].decode("latin1")
        self.secs = [(nm(strtab, s[0]), s) for s in secs]
        self.data = {}
        for i, (n, s) in enumerate(self.secs):
            if s[1] == 1:  # SHT_PROGBITS
                self.data[i] = data[s[4]:s[4] + s[5]]
        self.syms, self.rels, self.sizes = [], {}, {}
        for i, (n, s) in enumerate(self.secs):
            if s[1] == 2:  # SHT_SYMTAB
                st = self.secs[s[6]][1]
                for k in range(s[5] // 16):
                    name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", data, s[4] + 16 * k)
                    self.syms.append((nm(st, name), value, info, shndx))
                    self.sizes[k] = size
        for i, (n, s) in enumerate(self.secs):
            if s[1] == 9:  # SHT_REL
                self.rels[s[7]] = [struct.unpack_from("<II", data, s[4] + 8 * k) for k in range(s[5] // 8)]
        self.text = [i for i, (n, s) in enumerate(self.secs) if s[1] == 1 and (s[2] & 4) and n.startswith(".text")]
        self.map_at = {}
        for i in self.text:
            maps = sorted((v, n[1]) for n, v, info, sh in self.syms if sh == i and n[:2] in ("$a", "$t", "$d"))
            self.map_at[i] = maps


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    rom_path = Path(argv[0]) if argv else ROOT / "rom/btrom.img.tns"
    if len(argv) > 1:
        libgcc = Path(argv[1])
    else:
        tc = build.find_gcc441()
        libgcc = build.find_libgcc(tc) if tc else None
    if not libgcc or not libgcc.is_file():
        print("match_lib: GCC 4.4.1 libgcc.a not found (set GCC441_BIN or pass path): skipped")
        return 0
    if not rom_path.is_file():
        print(f"match_lib: ROM not found at {rom_path}", file=sys.stderr)
        return 1

    rom = rom_path.read_bytes()[:ROM_SIZE]
    objs = ar_members(libgcc)
    bad, total = 0, 0
    for addr, member, ext in PLACEMENTS:
        if member not in objs:
            print(f"{addr:08X}       {member:<18s} MISSING")
            bad += 1
            continue
        o = Obj(member, objs[member])
        sec = o.text[0]
        code = bytearray(o.data[sec])
        symtab_local = {n: addr + v for n, v, info, sh in o.syms if sh == sec and not n.startswith("$")}
        for off, info in o.rels.get(sec, []):
            n, v, sinfo, sh = o.syms[info >> 8]
            typ = info & 0xFF
            P = addr + off
            if typ == R_ARM_V4BX:
                continue
            S = ext.get(n, symtab_local.get(n))
            if S is None:
                print(f"  {P:08X} {member}: unresolved {n}")
                bad += 1
                continue
            if typ in (R_ARM_PC24, R_ARM_PLT32, R_ARM_CALL, R_ARM_JUMP24):
                w, = struct.unpack_from("<I", code, off)
                a = (w & 0xFFFFFF) << 2
                if a & (1 << 25):
                    a -= 1 << 26
                d = S + a - P
                struct.pack_into("<I", code, off, (w & 0xFF000000) | ((d >> 2) & 0xFFFFFF))
            else:
                print(f"  {P:08X} {member}: unhandled reloc type {typ}")
                bad += 1
        r = rom[addr - BASE:addr - BASE + len(code)]
        same = bytes(code) == r
        total += len(code)
        print(f"{addr:08X} {len(code):4d}  {member:<18s} {'identical' if same else 'MISMATCH'}")
        if not same:
            bad += 1
            for i in range(0, len(code), 4):
                if code[i:i + 4] != r[i:i + 4]:
                    print(f"    +{i:03X} lib {code[i:i+4][::-1].hex()} rom {r[i:i+4][::-1].hex()}")
    print(f"match_lib: {len(PLACEMENTS)} objects, {total} bytes: {'all identical to the ROM' if not bad else f'{bad} problems'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
