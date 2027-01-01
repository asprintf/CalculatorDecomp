#!/usr/bin/env python3
"""Compile src/*.c with Sourcery G++ Lite 2009q3-68 (arm-none-eabi-gcc 4.4.1).

usage: tools/build.py [OUT_DIR]

Toolchain lookup order:
  1. $GCC441_BIN
  2. toolchain/arm-2009q3/bin (in-repo; `make toolchain` downloads it)
  3. /tmp/cs441/arm-2009q3/bin
  4. PATH (only if arm-none-eabi-gcc reports version 4.4.1)

Per-file overrides: add a line `/* CFLAGS: -Os ... */` near the top of a .c file
to replace the default optimization flags for that translation unit.
"""
import os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import target

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OPT = ["-O2", "-funroll-loops", "--param", "max-unroll-times=2"]
BASE_CFLAGS = [
    "-mcpu=arm926ej-s",
    "-mabi=aapcs",
    "-mfloat-abi=soft",
    "-marm",
    "-fomit-frame-pointer",
    "-fno-strict-aliasing",
    "-fno-inline-small-functions",
    "-fno-builtin",
    "-ffreestanding",
    "-nostdlib",
    "-Wall",
]
CFLAGS_OVERRIDE = re.compile(r"/\*\s*CFLAGS:\s*([^*]+?)\s*\*/")


def find_gcc441():
    cands = []
    if os.environ.get("GCC441_BIN"):
        cands.append(Path(os.environ["GCC441_BIN"]))
    cands.append(ROOT / "toolchain/arm-2009q3/bin")
    cands.append(Path("/tmp/cs441/arm-2009q3/bin"))
    which = shutil.which("arm-none-eabi-gcc")
    if which:
        cands.append(Path(which).parent)
    for d in cands:
        gcc = d / "arm-none-eabi-gcc"
        if not gcc.is_file():
            continue
        try:
            out = subprocess.check_output([str(gcc), "--version"], text=True, stderr=subprocess.DEVNULL)
        except Exception:
            continue
        if "4.4.1" in out.splitlines()[0]:
            return d
    return None


def include_flags():
    """-I for src/ and each folder in it, so headers are included by name alone."""
    dirs = [ROOT / "src"] + sorted(p for p in (ROOT / "src").iterdir() if p.is_dir() and p.name != "bootloader")
    if target.get().name == "bootloader":
        dirs += sorted(p for p in (ROOT / "src/bootloader").iterdir() if p.is_dir())
    return [f"-I{d}" for d in dirs]


def file_cflags(path):
    head = path.read_text(errors="replace")[:1024]
    m = CFLAGS_OVERRIDE.search(head)
    opt = m.group(1).split() if m else DEFAULT_OPT
    base = [f for f in BASE_CFLAGS if not (f == "-fomit-frame-pointer" and ("-fno-omit-frame-pointer" in opt or "-mapcs-frame" in opt))]
    define = ["-DBOOTLOADER"] if target.get().name == "bootloader" else []
    return opt + base + define + include_flags()


def compile_c(tc_bin, out_dir, c_files=None):
    gcc = tc_bin / "arm-none-eabi-gcc"
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    if c_files is None:
        c_files = target.get().c_files()

    def compile_one(rel):
        src = ROOT / rel
        # src/bootloader/ may hold its own version of a shared file: keep the object names apart
        prefix = "bl_" if Path(rel).parts[:2] == ("src", "bootloader") else ""
        obj = out_dir / (prefix + Path(rel).stem + ".o")
        cflags = file_cflags(src)
        cmd = [str(gcc)] + cflags + ["-c", str(src), "-o", str(obj)]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"failed compiling {rel}:\n{res.stderr}")
        return rel, obj

    jobs = int(os.environ.get("JOBS", os.cpu_count() or 1))
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        return dict(pool.map(compile_one, c_files))


def pinned_sections(tc_bin, objs, data_syms):
    """Find .bss/.data sections holding globals listed in data_syms.tsv.

    Returns ([(object path, section, address)], {global names}). Each section is
    placed so every global in it lands on its ROM address; a TU whose layout
    disagrees with data_syms.tsv is an error.
    """
    pins, names = [], set()
    for rel, obj in sorted(objs.items()):
        out = subprocess.check_output([str(tc_bin / "arm-none-eabi-objdump"), "-t", str(obj)], text=True)
        bases = {}
        for line in out.splitlines():
            m = re.match(r"([0-9a-f]{8}) .{7} (\.bss|\.data)\t[0-9a-f]{8} (\w+)$", line)
            if m and m.group(3) in data_syms:
                sec, sym = m.group(2), m.group(3)
                base = data_syms[sym] - int(m.group(1), 16)
                if bases.setdefault(sec, (base, sym))[0] != base:
                    raise RuntimeError(f"{rel}: {sec} layout of {bases[sec][1]} and {sym} does not match data_syms.tsv")
                names.add(sym)
        pins += [(obj, sec, base) for sec, (base, _) in sorted(bases.items())]
    return pins, names


def find_libgcc(tc_bin):
    p = tc_bin.parent / "lib/gcc/arm-none-eabi/4.4.1/libgcc.a"
    return p if p.is_file() else None


def main(argv=None):
    out_dir = Path(argv[1]) if argv and len(argv) > 1 else ROOT / "out"
    tc = find_gcc441()
    if not tc:
        sys.exit("build: arm-none-eabi-gcc 4.4.1 not found (run `make toolchain`, set GCC441_BIN, or unpack to /tmp/cs441)")
    objs = compile_c(tc, out_dir)
    print(f"build: compiled {len(objs)} C files with {tc / 'arm-none-eabi-gcc'} into {out_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
