#!/usr/bin/env python3
"""Compile src/*.c with Sourcery G++ Lite 2011.03-42 (arm-none-eabi-gcc 4.5.2).

usage: tools/build.py [OUT_DIR]

Toolchain lookup order:
  1. $GCC452_BIN
  2. toolchain/arm-2011.03/bin (in-repo; `make toolchain` downloads it)
  3. /tmp/cs452/arm-2011.03/bin
  4. PATH (only if arm-none-eabi-gcc reports version 4.5.2)

Per-file overrides: add a line `/* CFLAGS: -Os ... */` near the top of a .c file
to replace the default optimization flags for that translation unit.
"""
import os, re, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OPT = ["-O2", "-funroll-loops", "--param", "max-unroll-times=2"]
BASE_CFLAGS = [
    "-mcpu=arm926ej-s",
    "-mabi=aapcs",
    "-mfloat-abi=soft",
    "-marm",
    "-fomit-frame-pointer",
    "-fno-builtin",
    "-ffreestanding",
    "-nostdlib",
    "-Wall",
]
CFLAGS_OVERRIDE = re.compile(r"/\*\s*CFLAGS:\s*([^*]+?)\s*\*/")


def find_gcc452():
    cands = []
    if os.environ.get("GCC452_BIN"):
        cands.append(Path(os.environ["GCC452_BIN"]))
    cands.append(ROOT / "toolchain/arm-2011.03/bin")
    cands.append(Path("/tmp/cs452/arm-2011.03/bin"))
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
        if "4.5.2" in out.splitlines()[0]:
            return d
    return None


def file_cflags(path):
    head = path.read_text(errors="replace")[:1024]
    m = CFLAGS_OVERRIDE.search(head)
    opt = m.group(1).split() if m else DEFAULT_OPT
    base = [f for f in BASE_CFLAGS if not (f == "-fomit-frame-pointer" and ("-fno-omit-frame-pointer" in opt or "-mapcs-frame" in opt))]
    return opt + base


def find_as(tc_bin):
    """Return an arm-none-eabi-as that keeps single-reg `ldmfd sp!, {pc}` as 0xE8BD8000.

    Sourcery 2011.03-42's bundled gas 2.20.51 (and 2011.09-69's 2.21.53) rewrite
    `ldmfd sp!, {pc}` to `ldr pc, [sp], #4` (0xE49DF004), which never appears in
    btrom.img.tns (0xE8BD8000 appears 56x). Binutils >= 2.22 keeps 0xE8BD8000.
    """
    cands = []
    if os.environ.get("AS_BIN"):
        cands.append(Path(os.environ["AS_BIN"]))
    which = shutil.which("arm-none-eabi-as")
    if which:
        cands.append(Path(which))
    cands.append(tc_bin / "arm-none-eabi-as")
    ver_re = re.compile(r"(\d+)\.(\d+)")
    for p in cands:
        if not p.is_file():
            continue
        if p.parent == tc_bin:
            return p
        try:
            out = subprocess.check_output([str(p), "--version"], text=True, stderr=subprocess.DEVNULL)
        except Exception:
            continue
        m = ver_re.search(out.splitlines()[0])
        if m and (int(m.group(1)), int(m.group(2))) >= (2, 22):
            return p
    return tc_bin / "arm-none-eabi-as"


def compile_c(tc_bin, out_dir, c_files=None):
    gcc = tc_bin / "arm-none-eabi-gcc"
    as_bin = find_as(tc_bin)
    use_ext_as = as_bin.parent != tc_bin
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    if c_files is None:
        c_files = sorted(str(p.relative_to(ROOT)) for p in (ROOT / "src").rglob("*.c"))
    objs = {}
    for rel in c_files:
        src = ROOT / rel
        obj = out_dir / (Path(rel).stem + ".o")
        cflags = file_cflags(src)
        if use_ext_as:
            asm = out_dir / (Path(rel).stem + ".s")
            res = subprocess.run([str(gcc)] + cflags + ["-S", str(src), "-o", str(asm)],
                                 capture_output=True, text=True)
            if res.returncode != 0:
                raise RuntimeError(f"failed compiling {rel}:\n{res.stderr}")
            res = subprocess.run([str(as_bin), "-mcpu=arm926ej-s", "-mfloat-abi=soft", "-meabi=5",
                                  str(asm), "-o", str(obj)], capture_output=True, text=True)
            if res.returncode != 0:
                raise RuntimeError(f"failed assembling {rel}:\n{res.stderr}")
        else:
            cmd = [str(gcc)] + cflags + ["-c", str(src), "-o", str(obj)]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode != 0:
                raise RuntimeError(f"failed compiling {rel}:\n{res.stderr}")
        objs[rel] = obj
    return objs


def find_libgcc(tc_bin):
    p = tc_bin.parent / "lib/gcc/arm-none-eabi/4.5.2/libgcc.a"
    return p if p.is_file() else None


def main(argv=None):
    out_dir = Path(argv[1]) if argv and len(argv) > 1 else ROOT / "out"
    tc = find_gcc452()
    if not tc:
        sys.exit("build: arm-none-eabi-gcc 4.5.2 not found (run `make toolchain`, set GCC452_BIN, or unpack to /tmp/cs452)")
    objs = compile_c(tc, out_dir)
    print(f"build: compiled {len(objs)} C files with {tc / 'arm-none-eabi-gcc'} into {out_dir}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
