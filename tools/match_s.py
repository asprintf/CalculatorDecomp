#!/usr/bin/env python3
"""Byte-for-byte verification of src/*.S against an image using Sourcery as/ld.

usage: [TARGET=bootloader] tools/match_s.py IMAGE [-v] [FILE ...]

Each src/*.S file declares its ROM span in a top comment, and where it is in the boot loader
if that has the same code (with its size if it differs):
  /* BASE: 0x00000000 SIZE: 0x100 LOADER: 0x11200000 0x80 */
Files in src/bootloader/ have only a BASE, which is their boot loader address. The symbol
BOOTLOADER is defined when a file is assembled for the boot loader.

The script assembles each file with arm-none-eabi-as (GCC 4.4.1 toolchain),
links it at its address with all symbols from names.tsv and data_syms.tsv of the target,
and all other src/*.S symbol tables, and checks that every single byte matches
the image.
"""
import argparse, re, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, target

TARGET = target.get()
SPAN_RE = re.compile(r"/\*\s*BASE:\s*0x([0-9A-Fa-f]+)\s+SIZE:\s*0x([0-9A-Fa-f]+)(?:\s+LOADER:\s*0x([0-9A-Fa-f]+)(?:\s+0x([0-9A-Fa-f]+))?)?\s*\*/")
# Optional extra cross-file symbol declarations in a comment line, if needed
LABEL_RE = re.compile(r"^\s*\.global\s+([A-Za-z_]\w*)", re.M)


def parse_span(path, tgt=TARGET):
    """(address, size) of a .S file in the image, or None if the image does not have it"""
    m = SPAN_RE.search(path.read_text(errors="replace")[:1024])
    if not m:
        sys.exit(f"match_s: missing /* BASE: 0x... SIZE: 0x... */ header in {path}")
    own = path.relative_to(ROOT).parts[1] == "bootloader"
    if tgt.name == "bootrom":
        base = None if own else m.group(1)
    else:
        base = m.group(1) if own else m.group(3)
    size = m.group(4) if m.group(4) and tgt.name != "bootrom" else m.group(2)
    return (int(base, 16), int(size, 16)) if base else None


def spans(tgt=TARGET):
    """[(file, (address, size))] of the .S files the image has"""
    files = [(str(p.relative_to(ROOT)), parse_span(p, tgt)) for p in sorted((ROOT / "src").rglob("*.S"))]
    return [(f, s) for f, s in files if s]


def collect_global_addrs(tc_bin, files, base_syms, tgt=TARGET):
    """Assemble files first to export cross-file globals at their real ROM addresses."""
    as_bin = tc_bin / "arm-none-eabi-as"
    nm_bin = tc_bin / "arm-none-eabi-nm"
    syms = dict(base_syms)
    defs = ["--defsym", "BOOTLOADER=1"] if tgt.name == "bootloader" else []
    objs = {}
    with tempfile.TemporaryDirectory() as tmp:
        for rel, (base, size) in files:
            obj = Path(tmp) / (rel.replace("/", "_") + ".o")
            res = subprocess.run(
                [str(as_bin), "-mcpu=arm926ej-s", "-EL", *defs, "-o", str(obj), str(ROOT / rel)],
                capture_output=True, text=True,
            )
            if res.returncode != 0:
                raise RuntimeError(f"as failed for {rel}:\n{res.stderr}")
            nm_out = subprocess.check_output([str(nm_bin), "--defined-only", str(obj)], text=True)
            for line in nm_out.splitlines():
                parts = line.split()
                if len(parts) == 3 and parts[1] in ("T", "D", "R", "t", "d", "r"):
                    val, kind, name = int(parts[0], 16), parts[1], parts[2]
                    if name.startswith("$"):
                        continue
                    if kind.isupper():
                        syms[name] = base + val
            objs[rel] = obj
        # Now link each object at its base with all known symbols
        ld_bin = tc_bin / "arm-none-eabi-ld"
        objcopy = tc_bin / "arm-none-eabi-objcopy"
        results = {}
        lds_common = [f"{k} = 0x{v:08X};" for k, v in sorted(syms.items())]
        for rel, (base, size) in files:
            lds = Path(tmp) / (rel.replace("/", "_") + ".ld")
            lds_lines = [
                "SECTIONS {",
                f"  . = 0x{base:08X};",
                "  .text : { *(.text*) *(.rodata*) *(.data*) }",
                "}",
            ]
            # Provide symbols not defined inside this object to avoid multiple-def errors
            nm_def = set()
            nm_out = subprocess.check_output([str(nm_bin), "--defined-only", str(objs[rel])], text=True)
            for line in nm_out.splitlines():
                parts = line.split()
                if len(parts) == 3:
                    nm_def.add(parts[2])
            prov = [f"{k} = 0x{v:08X};" for k, v in sorted(syms.items()) if k not in nm_def]
            lds.write_text("\n".join(prov + lds_lines) + "\n")
            elf = Path(tmp) / (rel.replace("/", "_") + ".elf")
            binp = Path(tmp) / (rel.replace("/", "_") + ".bin")
            res = subprocess.run(
                [str(ld_bin), "-T", str(lds), "-o", str(elf), str(objs[rel])],
                capture_output=True, text=True,
            )
            if res.returncode != 0:
                raise RuntimeError(f"ld failed for {rel}:\n{res.stderr}")
            subprocess.check_call([str(objcopy), "-O", "binary", str(elf), str(binp)])
            results[rel] = binp.read_bytes()
    return results


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rom")
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args(argv)
    tc = build.find_gcc441()
    if not tc:
        sys.exit("match_s: GCC 4.4.1 not found (set GCC441_BIN or unpack to /tmp/cs441)")
    rom = TARGET.read(a.rom)

    all_entries = spans()
    entries = [(f, s) for f, s in all_entries if not a.files or f in a.files or Path(f).name in a.files]
    # Always include all .S files when resolving cross-file globals
    built = collect_global_addrs(tc, all_entries, {**TARGET.data_syms(), **TARGET.names()})
    ok_files = 0
    total_bytes = 0
    matched_bytes = 0
    for rel, (base, size) in entries:
        got = built[rel]
        exp = rom[base - TARGET.base:base - TARGET.base + size]
        total_bytes += size
        if got == exp:
            ok_files += 1
            matched_bytes += size
            print(f"{base:08X}..{base+size:08X} {rel:<24s} MATCH    ({size:5d} / {size:5d} B)")
        else:
            same = sum(1 for x, y in zip(got, exp) if x == y)
            matched_bytes += same
            diff_idx = next((i for i in range(min(len(got), len(exp))) if got[i] != exp[i]), min(len(got), len(exp)))
            print(f"{base:08X}..{base+size:08X} {rel:<24s} DIFFER   (got {len(got)} B vs exp {size} B; first diff @ +0x{diff_idx:X} / 0x{base+diff_idx:08X})")
            if a.verbose:
                for off in range(max(0, diff_idx - 8), min(max(len(got), len(exp)), diff_idx + 24), 4):
                    g = got[off:off+4].hex() if off + 4 <= len(got) else "--------"
                    e = exp[off:off+4].hex() if off + 4 <= len(exp) else "--------"
                    mark = " <-" if g != e else ""
                    print(f"    0x{base+off:08X}: rom={e} got={g}{mark}")
    print(f"match_s: {ok_files} / {len(entries)} assembly files byte-match ({matched_bytes:,} / {total_bytes:,} bytes)")
    return 0 if ok_files == len(entries) else 1


if __name__ == "__main__":
    sys.exit(main())
