#!/usr/bin/env python3
"""The images this repository decompiles. Every tool takes TARGET=bootrom (default) or TARGET=bootloader."""
import csv, os, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COMMENT = re.compile(r"/\*.*?\*/", re.S)
# A function definition; zlib still declares its parameters in the old style, between the ")" and the "{".
C_DEF = re.compile(r"^(?!extern\b)[A-Za-z_][^;{}()\n:]*?\b(\w+)\s*\([^;{}/]*\)\s*(?:[A-Za-z_][\w\s*,]*;\s*)*\{", re.M)


def c_definitions(text):
    """names of the functions that C source text defines"""
    return [m.group(1) for m in C_DEF.finditer(COMMENT.sub(" ", text))]


class Target:
    def __init__(self, name, title, base, size, image, decomp, progress, code, asm, checklist):
        self.name, self.title, self.base, self.size = name, title, base, size
        self.image, self.decomp, self.progress = ROOT / image, ROOT / decomp, ROOT / progress
        self.code = code            # first and last+1 address of the code, hand-written start code excluded
        self.asm = asm              # address ranges of hand-written assembly inside `code`
        self.checklist = ROOT / checklist

    def read(self, path=None):
        """The image, cut to its real size (the boot ROM dump holds two copies)."""
        data = Path(path or self.image).read_bytes()[:self.size]
        if len(data) != self.size:
            sys.exit(f"{path or self.image}: {len(data)} bytes, expected at least {self.size}")
        return data

    def names(self):
        return load_syms(self.decomp / "names.tsv")

    def data_syms(self):
        return load_syms(self.decomp / "data_syms.tsv")

    def funcs(self):
        """{address: size} of funcs.txt"""
        p = self.decomp / "funcs.txt"
        rows = [l.split() for l in p.read_text().splitlines() if l and not l.startswith("#")] if p.is_file() else []
        return {int(r[0], 16): int(r[2]) for r in rows}

    def c_files(self):
        """C files that belong to this image, relative to the repository."""
        files = sorted(p.relative_to(ROOT) for p in (ROOT / "src").rglob("*.c"))
        if self.name == "bootrom":
            files = [f for f in files if f.parts[1] != "bootloader"]
        return [str(f) for f in files]


def load_syms(path):
    if not path.is_file():
        return {}
    with open(path) as f:
        return {r["name"]: int(r["addr"], 16) for r in csv.DictReader(f, delimiter="\t")}


TARGETS = {t.name: t for t in (
    Target("bootrom", "Boot ROM", 0x00000000, 0x40000, "rom/btrom.img.tns", "decomp", "docs/progress",
           (0x1100, 0x1FC70), ((0xB7E0, 0xD2E0), (0x11284, 0x112A4), (0x156FC, 0x157D0)), "CHECKLIST.md"),
    Target("bootloader", "Boot loader 6.20.7", 0x11200000, 643568, "rom/bootloader.bin", "decomp/bootloader",
           "docs/progress/bootloader", (0x11200040, 0x1127E638),
           ((0x11200040, 0x112005A0), (0x112173F0, 0x11218EF0), (0x11242CEC, 0x11242D0C), (0x1121B704, 0x1121B7D8)),
           "docs/progress/bootloader/CHECKLIST.md"),
)}


def get(name=None):
    name = name or os.environ.get("TARGET") or "bootrom"
    if name not in TARGETS:
        sys.exit(f"unknown target {name}: use one of {', '.join(TARGETS)}")
    return TARGETS[name]
