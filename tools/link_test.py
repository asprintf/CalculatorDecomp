#!/usr/bin/env python3
"""Compile src/*.c and link a standalone test ELF at CODE_BASE for tests/difftest.py.

usage: [TARGET=bootloader] tools/link_test.py [OUT_DIR]

With TARGET=bootloader only src/bootloader/ and the shared files with an #ifdef BOOTLOADER are linked, to
OUT_DIR/loader, for tests/loadertest.py.
"""
import csv, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build, target

CODE_BASE = 0x20000000
LOADER_CODE_BASE = 0x12000000       # in reach of a branch from the boot loader


NO_ADDRESS = LOADER_CODE_BASE - 0x10        # for names that only boot ROM code uses


def loader_files(t):
    """(files of src/bootloader/, shared files with a part for the boot loader)"""
    files = t.c_files()
    own = [f for f in files if f.startswith("src/bootloader/")]
    return own, [f for f in files if f not in own and "def BOOTLOADER" in (ROOT / f).read_text()]


def link_loader(tc, out_dir):
    """Link the boot loader's own code alone: every name it does not define is an address in the boot loader."""
    import match_c
    t = target.get()
    rom = match_c.Rom(t.read())
    syms = {**{n: a for a, n in match_c.library_functions(rom).items()}, **t.data_syms(), **t.names()}
    own, shared = loader_files(t)
    objs = build.compile_c(tc, out_dir / "obj", own + shared)
    nm = str(tc / "arm-none-eabi-nm")
    defined, undefined, needed = set(), set(), set()
    for f, o in objs.items():
        if f in shared:         # a definition in src/bootloader/ wins
            subprocess.check_call([str(tc / "arm-none-eabi-objcopy"), "--weaken", str(o)])
        for line in subprocess.check_output([nm, "-g", str(o)], text=True).splitlines():
            p = line.split()
            (undefined if p[-2] == "U" else defined).add(p[-1])
            if p[-2] == "U" and f in own:
                needed.add(p[-1])
    missing = sorted(needed - defined - set(syms))
    if missing:
        sys.exit("link_test: no address in decomp/bootloader for " + ", ".join(missing))
    pins, pinned = build.pinned_sections(tc, objs, t.data_syms())
    lds = ["SECTIONS {", f"  . = 0x{LOADER_CODE_BASE:08X};", "  .text : { *(.text*) *(.rodata*) }"]
    lds += [f"  .pin{i} 0x{addr:08X} (NOLOAD) : {{ {obj}({sec}) }}" for i, (obj, sec, addr) in enumerate(pins)]
    lds += [f"  {n} = 0x{syms.get(n, NO_ADDRESS):08X};" for n in sorted(undefined - defined - pinned)] + ["}"]
    (out_dir / "test.ld").write_text("\n".join(lds) + "\n")
    elf = out_dir / "test.elf"
    subprocess.check_call([str(tc / "arm-none-eabi-ld"), "-T", str(out_dir / "test.ld"), "-o", str(elf)]
                          + [str(o) for o in objs.values()])
    subprocess.check_call([str(tc / "arm-none-eabi-objcopy"), "-O", "binary", "-j", ".text", str(elf), f"{elf}.bin"])
    print(f"link_test: linked {len(objs)} boot loader objects -> {elf}")
    return 0


def main(argv=None):
    out_dir = Path(argv[1]) if argv and len(argv) > 1 else ROOT / "out"
    tc = build.find_gcc441()
    if not tc:
        sys.exit("link_test: GCC 4.4.1 not found (set GCC441_BIN or unpack to /tmp/cs441)")
    if target.get().name == "bootloader":
        return link_loader(tc, out_dir / "loader")
    objs = build.compile_c(tc, out_dir / "obj")
    for rel in ("src/libc/memcpy.S",):
        asm_s = ROOT / rel
        if asm_s.is_file():
            asm_o = out_dir / "obj" / (asm_s.stem + ".o")
            subprocess.check_call(
                [str(tc / "arm-none-eabi-as"), "-mcpu=arm926ej-s", "-EL", "-o", str(asm_o), str(asm_s)]
            )
            objs[rel] = asm_o
    nm = tc / "arm-none-eabi-nm"
    # Files with tables only stay out: tests use the ROM's tables, tools/link_rom.py checks ours.
    for rel, o in list(objs.items()):
        if not re.search(r" [Tt] \w", subprocess.check_output([str(nm), str(o)], text=True)):
            del objs[rel]
    defined = set()
    undefined = set()
    for o in objs.values():
        out = subprocess.check_output([str(nm), str(o)], text=True)
        for line in out.splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[0] == "U":
                undefined.add(parts[1])
            elif len(parts) == 3 and parts[1].isupper():
                defined.add(parts[2])
    undefined -= defined

    ds_path = ROOT / "decomp/data_syms.tsv"
    names_path = ROOT / "decomp/names.tsv"
    name_addrs = ({r["name"]: r["addr"] for r in csv.DictReader(names_path.open(), delimiter="\t")}
                  if names_path.is_file() else {})
    lds_lines = [
        "SECTIONS {",
        f"  . = 0x{CODE_BASE:08X};",
        "  .text : { *(.text*) *(.rodata*) }",
    ]
    if ds_path.is_file():
        data_syms = {r["name"]: int(r["addr"], 16) for r in csv.DictReader(ds_path.open(), delimiter="\t")}
        pins, pinned = build.pinned_sections(tc, objs, data_syms)
        for i, (obj, sec, addr) in enumerate(pins):
            lds_lines.append(f"  .pin{i} 0x{addr:08X} (NOLOAD) : {{ {obj}({sec}) }}")
        for name, addr in data_syms.items():
            if name not in pinned:
                lds_lines.append(f"  {name} = 0x{addr:08X};")
    for sym in sorted(undefined):
        if sym in name_addrs:
            lds_lines.append(f"  {sym} = {name_addrs[sym]};")
        elif sym == "__aeabi_uidivmod":
            lds_lines.append("  __aeabi_uidivmod = 0x000136E0;")
        elif sym == "__aeabi_dsub":
            lds_lines.append("  __aeabi_dsub = 0x0001F1F0;")
        elif sym == "__aeabi_i2d":
            lds_lines.append("  __aeabi_i2d = 0x0001F528;")
        elif sym.startswith("sub_") and len(sym) == 12:
            lds_lines.append(f"  {sym} = 0x{sym[4:]};")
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
