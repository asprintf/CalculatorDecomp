#!/usr/bin/env python3
"""Unpack the boot loader of a TI-Nspire CX II OS update.

usage: tools/unpack_img.py bootloader.img [rom/bootloader.bin]

bootloader.img is part of TI's public CX II OS update (.tco / .tcc, a zip archive).
The file is a list of tagged values. Value 0x8080 holds the load address and 0x8070
the packed image: a length, 64 common halfwords, then a bit stream in which a 0 bit
and 6 bits select a common halfword and a 1 bit is followed by a literal one.
"""
import struct, sys
from pathlib import Path


def tlv(data, pos):
    """(tag, start, length) of the value at pos; the low tag nibble encodes the length."""
    tag = data[pos] << 8 | data[pos + 1]
    n, pos = tag & 15, pos + 2
    extra = {13: 1, 14: 2, 15: 4}.get(n, 0)
    if extra:
        n = int.from_bytes(data[pos:pos + extra], "big")
    return tag & 0xFFF0, pos + extra, n


def unpack(data):
    size, = struct.unpack_from(">I", data)
    common = [data[4 + 2 * i:6 + 2 * i] for i in range(64)]
    acc = bits = 0
    out = bytearray()
    for byte in data[132:]:
        acc, bits = (acc << 8 | byte), bits + 8
        while bits > 6:
            if not acc >> (bits - 1) & 1:
                bits -= 7
                out += common[acc >> bits & 63]
            elif bits > 16:
                bits -= 17
                out += (acc >> bits & 0xFFFF).to_bytes(2, "big")
            else:
                break
        acc &= (1 << bits) - 1
    if len(out) < size:
        sys.exit(f"unpacked {len(out)} bytes, the header says {size}")
    return bytes(out[:size])


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    data = Path(sys.argv[1]).read_bytes()
    _, pos, length = tlv(data, 0)
    end, load, image = min(pos + length, len(data)), None, None
    while pos < end:
        tag, start, n = tlv(data, pos)
        if tag == 0xFFF0:
            break
        if tag == 0x8080:
            load = int.from_bytes(data[start:start + 4], "big")
        elif tag == 0x8070:
            image = unpack(data[start:start + n])
        pos = start + n
    if image is None:
        sys.exit("no packed image in this file")
    out = Path(sys.argv[2] if len(sys.argv) > 2 else "rom/bootloader.bin")
    out.write_bytes(image)
    print(f"unpack_img: {out}: {len(image)} bytes, load address 0x{load or 0:08X}")


if __name__ == "__main__":
    main()
