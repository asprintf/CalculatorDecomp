#!/usr/bin/env python3
"""Compile src/*.c and link a standalone test ELF at CODE_BASE for tests/difftest.py.

usage: tools/link_test.py [OUT_DIR]
"""
import csv, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build

CODE_BASE = 0x20000000


def main(argv=None):
    out_dir = Path(argv[1]) if argv and len(argv) > 1 else ROOT / "out"
    tc = build.find_gcc452()
    if not tc:
        sys.exit("link_test: GCC 4.5.2 not found (set GCC452_BIN or unpack to /tmp/cs452)")
    objs = build.compile_c(tc, out_dir / "obj")
    ds_path = ROOT / "decomp/data_syms.tsv"
    lds_lines = [
        "SECTIONS {",
        f"  . = 0x{CODE_BASE:08X};",
        "  .text : { *(.text*) *(.rodata*) }",
    ]
    if ds_path.is_file():
        for r in csv.DictReader(ds_path.open(), delimiter="\t"):
            lds_lines.append(f"  {r['name']} = {r['addr']};")
    lds_lines.append("}")
    lds = out_dir / "test.ld"
    lds.write_text("\n".join(lds_lines) + "\n")

    elf = out_dir / "test.elf"
    ld = tc / "arm-none-eabi-ld"
    objcopy = tc / "arm-none-eabi-objcopy"
    subprocess.check_call(
        [str(ld), "-T", str(lds), "-o", str(elf)] + [str(o) for o in objs.values()]
    )
    subprocess.check_call([str(objcopy), "-O", "binary", str(elf), str(elf) + ".bin"])
    print(f"link_test: linked {len(objs)} objects -> {elf} ({(out_dir / 'test.elf.bin').stat().st_size} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
