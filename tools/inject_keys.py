#!/usr/bin/env python3
"""Copy key-region bytes from a user-supplied CX II BootROM dump into a built image.

WARNING:
  The output image produced by this script contains device/vendor key material
  copied from your local dump. DO NOT commit, upload, or redistribute it!

This script itself contains NO key bytes.
"""

import argparse
import sys
from pathlib import Path

ROM_HALF_SIZE = 0x40000

# 3DES keys 32..116 (24 bytes each), loaded by sec_mmio_dispatch case 5 in src/startup/early_boot.S.
# Dumps made without the full readout have zeros here.
KEY_START = 0x27800
KEY_END = 0x28000

WARNING_BANNER = """\
========================================================================
WARNING: The output image now contains key material copied from your
         local BootROM dump. DO NOT commit, upload, or redistribute it!
========================================================================"""


def read_keys(src_path: Path) -> bytes:
    """Return the key block of a dump, or raise ValueError if the dump does not have it."""
    src = src_path.read_bytes()
    if len(src) < ROM_HALF_SIZE:
        raise ValueError(f"{src_path} is too small ({len(src)} bytes; need >= {ROM_HALF_SIZE})")
    keys = src[KEY_START:KEY_END]
    if not any(keys):
        raise ValueError(f"{src_path} has no keys: 0x{KEY_START:05X}..0x{KEY_END - 1:05X} is all zeros")
    return keys


def count_keys(keys: bytes) -> int:
    return sum(any(keys[i:i + 24]) for i in range(0, len(keys) - 23, 24))


def inject_keys(src_path: Path, dst_path: Path, mirror: bool) -> int:
    keys = read_keys(src_path)
    dst = bytearray(dst_path.read_bytes())
    if len(dst) < ROM_HALF_SIZE:
        raise ValueError(f"{dst_path} is too small ({len(dst)} bytes; need >= {ROM_HALF_SIZE})")

    dst[KEY_START:KEY_END] = keys
    if mirror and len(dst) >= ROM_HALF_SIZE * 2:
        dst[ROM_HALF_SIZE:ROM_HALF_SIZE * 2] = dst[:ROM_HALF_SIZE]

    dst_path.write_bytes(dst)
    return count_keys(keys)


def main() -> None:
    p = argparse.ArgumentParser(
        description="Copy the key block from your own btrom.img.tns into a locally built image."
    )
    p.add_argument("src", type=Path, help="User-supplied ROM dump that contains the keys")
    p.add_argument("dst", type=Path, help="Target built ROM image to patch in place (e.g. out/rom/btrom.img.tns)")
    p.add_argument("--no-mirror", action="store_true", help="Do not mirror the first 256 KB half to the second half")
    args = p.parse_args()

    try:
        count = inject_keys(args.src, args.dst, mirror=not args.no_mirror)
    except (OSError, ValueError) as e:
        sys.exit(f"inject_keys: {e}")
    print(f"Copied {count} keys into {args.dst}")
    print(WARNING_BANNER)


if __name__ == "__main__":
    main()
