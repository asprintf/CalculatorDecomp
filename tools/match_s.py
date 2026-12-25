#!/usr/bin/env python3
"""Byte-for-byte verification of src/*.S against btrom.img.tns using Sourcery as/ld.

usage: tools/match_s.py path/to/btrom.img.tns [-v] [FILE ...]

Each src/*.S file declares its ROM span in a top comment:
  /* BASE: 0x00000000 SIZE: 0x100 */

The script assembles each file with arm-none-eabi-as (GCC 4.4.1 toolchain),
links it at BASE with all symbols from decomp/names.tsv, decomp/data_syms.tsv,
and all other src/*.S symbol tables, and checks that every single byte matches
the first 256 KB of the ROM image.
"""
import argparse, csv, re, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build

ROM_SIZE = 0x40000
SPAN_RE = re.compile(r"/\*\s*BASE:\s*0x([0-9A-Fa-f]+)\s+SIZE:\s*0x([0-9A-Fa-f]+)\s*\*/")
# Optional extra cross-file symbol declarations in a comment line, if needed
LABEL_RE = re.compile(r"^\s*\.global\s+([A-Za-z_]\w*)", re.M)


def parse_span(path):
    head = path.read_text(errors="replace")[:1024]
    m = SPAN_RE.search(head)
    if not m:
        return None
    return int(m.group(1), 16), int(m.group(2), 16)


def load_tsv_syms(path):
    out = {}
    if path.is_file():
        with open(path) as f:
            for r in csv.DictReader(f, delimiter="\t"):
                out[r["name"]] = int(r["addr"], 16)
    return out


def collect_global_addrs(tc_bin, files, base_syms):
    """Assemble files first to export cross-file globals at their real ROM addresses."""
    as_bin = tc_bin / "arm-none-eabi-as"
    nm_bin = tc_bin / "arm-none-eabi-nm"
    syms = dict(base_syms)
    objs = {}
    with tempfile.TemporaryDirectory() as tmp:
        for rel, (base, size) in files:
            obj = Path(tmp) / (Path(rel).stem + ".o")
            res = subprocess.run(
                [str(as_bin), "-mcpu=arm926ej-s", "-EL", "-o", str(obj), str(ROOT / rel)],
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
            lds = Path(tmp) / (Path(rel).stem + ".ld")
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
            elf = Path(tmp) / (Path(rel).stem + ".elf")
            binp = Path(tmp) / (Path(rel).stem + ".bin")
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
    rom = Path(a.rom).read_bytes()[:ROM_SIZE]

    all_s = sorted((ROOT / "src").rglob("*.S"))
    entries = []
    for p in all_s:
        rel = str(p.relative_to(ROOT))
        if a.files and rel not in a.files and p.name not in a.files:
            continue
        span = parse_span(p)
        if not span:
            sys.exit(f"match_s: missing /* BASE: 0x... SIZE: 0x... */ header in {rel}")
        entries.append((rel, span))
    # Always include all .S files when resolving cross-file globals
    all_entries = [(str(p.relative_to(ROOT)), parse_span(p)) for p in all_s]
    base_syms = {}
    base_syms.update(load_tsv_syms(ROOT / "decomp/data_syms.tsv"))
    base_syms.update(load_tsv_syms(ROOT / "decomp/names.tsv"))

    built = collect_global_addrs(tc, all_entries, base_syms)
    ok_files = 0
    total_bytes = 0
    matched_bytes = 0
    for rel, (base, size) in entries:
        got = built[rel]
        exp = rom[base:base + size]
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
