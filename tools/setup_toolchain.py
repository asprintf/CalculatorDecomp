#!/usr/bin/env python3
"""Download and trim Sourcery G++ Lite 2011.03-42 (GCC 4.5.2) into toolchain/.

usage: tools/setup_toolchain.py [--force]
"""
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLCHAIN_DIR = ROOT / "toolchain"
INSTALL_DIR = TOOLCHAIN_DIR / "arm-2011.03"
REPO_URL = "https://github.com/DiUS/arm-cs2011.03-42-toolchain"

TRIM_DIRS = [
    "share",
    "arm-none-linux-gnueabi",
    "lib/gcc/arm-none-linux-gnueabi",
    "libexec/gcc/arm-none-linux-gnueabi",
    "arm-none-eabi/share",
    "arm-none-eabi/include/c++",
    "lib/gcc/arm-none-eabi/4.5.2/armv6-m",
    "lib/gcc/arm-none-eabi/4.5.2/thumb",
    "lib/gcc/arm-none-eabi/4.5.2/thumb2",
    "arm-none-eabi/lib/armv6-m",
    "arm-none-eabi/lib/thumb",
    "arm-none-eabi/lib/thumb2",
]

TRIM_GLOBS = [
    "bin/arm-none-linux-gnueabi-*",
    "bin/*gdb*",
    "bin/*g++*",
    "bin/*c++*",
    "libexec/gcc/arm-none-eabi/4.5.2/cc1plus",
]


def gcc_version_ok(install_dir: Path) -> str | None:
    gcc = install_dir / "bin" / "arm-none-eabi-gcc"
    if not gcc.is_file():
        return None
    try:
        out = subprocess.check_output([str(gcc), "--version"], text=True, stderr=subprocess.DEVNULL)
    except Exception:
        return None
    first = out.splitlines()[0] if out else ""
    return first if "4.5.2" in first else None


def dir_size_mb(path: Path) -> float:
    total = sum(p.stat().st_size for p in path.rglob("*") if p.is_file() and not p.is_symlink())
    return total / (1024 * 1024)


def trim_install(install_dir: Path) -> None:
    for rel in TRIM_DIRS:
        target = install_dir / rel
        if target.exists():
            shutil.rmtree(target)
    for pattern in TRIM_GLOBS:
        for p in install_dir.glob(pattern):
            if p.is_dir():
                shutil.rmtree(p)
            elif p.exists() or p.is_symlink():
                p.unlink()


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="Set up local GCC 4.5.2 toolchain.")
    parser.add_argument("--force", action="store_true", help="Re-download even if already installed")
    args = parser.parse_args(argv)

    existing = gcc_version_ok(INSTALL_DIR)
    if existing and not args.force:
        print(f"toolchain: already installed ({existing}) at {INSTALL_DIR} ({dir_size_mb(INSTALL_DIR):.1f} MiB)")
        return 0

    TOOLCHAIN_DIR.mkdir(parents=True, exist_ok=True)
    staging = TOOLCHAIN_DIR / ".tmp-clone"
    if staging.exists():
        shutil.rmtree(staging)

    try:
        print(f"toolchain: cloning {REPO_URL} (depth 1)...")
        subprocess.run(["git", "clone", "--depth", "1", REPO_URL, str(staging)], check=True)
        src_tc = staging / "arm-2011.03"
        if not src_tc.is_dir():
            sys.exit(f"toolchain: expected {src_tc} inside cloned repo")
        if INSTALL_DIR.exists():
            shutil.rmtree(INSTALL_DIR)
        shutil.move(str(src_tc), str(INSTALL_DIR))
    finally:
        if staging.exists():
            shutil.rmtree(staging)

    print("toolchain: trimming unused multilibs, C++, gdb, and docs...")
    trim_install(INSTALL_DIR)

    ver = gcc_version_ok(INSTALL_DIR)
    if not ver:
        sys.exit(f"toolchain: verification failed at {INSTALL_DIR / 'bin' / 'arm-none-eabi-gcc'}")
    print(f"toolchain: ready ({ver}) at {INSTALL_DIR} ({dir_size_mb(INSTALL_DIR):.1f} MiB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
