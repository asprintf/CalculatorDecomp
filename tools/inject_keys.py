#!/usr/bin/env python3
"""Copy key-region bytes from a user-supplied CX II BootROM dump into a built image.

WARNING:
  The output image produced by this script contains device/vendor key material
  copied from your local dump. DO NOT commit, upload, or redistribute it!

This script itself contains NO key bytes.
"""

import argparse
from pathlib import Path

ROM_HALF_SIZE = 0x40000

# (offset, length) within the 256 KB BootROM half.
KEY_REGIONS = (
    (0x027878, 23),
    (0x0278A8, 23),
    (0x027938, 23),
    (0x027AB8, 23),
)

WARNING_BANNER = """\
========================================================================
WARNING: The output image now contains key material copied from your
         local BootROM dump. DO NOT commit, upload, or redistribute it!
========================================================================"""


def inject_keys(src_path: Path, dst_path: Path, mirror: bool) -> int:
    src = src_path.read_bytes()
    if len(src) < ROM_HALF_SIZE:
        raise ValueError(f"{src_path} is too small ({len(src)} bytes; need >= {ROM_HALF_SIZE})")

    dst = bytearray(dst_path.read_bytes())
    if len(dst) < ROM_HALF_SIZE:
        raise ValueError(f"{dst_path} is too small ({len(dst)} bytes; need >= {ROM_HALF_SIZE})")

    total = 0
    for off, length in KEY_REGIONS:
        dst[off:off + length] = src[off:off + length]
        total += length

    if mirror and len(dst) >= ROM_HALF_SIZE * 2:
        dst[ROM_HALF_SIZE:ROM_HALF_SIZE * 2] = dst[:ROM_HALF_SIZE]

    dst_path.write_bytes(dst)
    return total


def main() -> None:
    p = argparse.ArgumentParser(
        description="Copy key regions from your own btrom.img.tns into a locally built image."
    )
    p.add_argument("src", type=Path, help="User-supplied source ROM dump (e.g. rom/btrom.img.tns)")
    p.add_argument("dst", type=Path, help="Target built ROM image to patch in place (e.g. out/rom/btrom.img.tns)")
    p.add_argument("--no-mirror", action="store_true", help="Do not mirror the first 256 KB half to the second half")
    args = p.parse_args()

    total = inject_keys(args.src, args.dst, mirror=not args.no_mirror)
    print(f"Copied {total} bytes across {len(KEY_REGIONS)} regions into {args.dst}")
    print(WARNING_BANNER)


if __name__ == "__main__":
    main()
