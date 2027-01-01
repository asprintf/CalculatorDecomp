#!/usr/bin/env python3
"""Link the whole BootROM with every function, object and string at its original address.

usage: tools/link_rom.py [--rom DUMP] [--keys IMAGE] [--out DIR] [--mirror] [--check]

How it works:
  - GCC 4.4.1 compiles src/**/*.c to assembly. The assembly is split into one section per
    function and data object, which does not change the generated code (-ffunction-sections
    would), then assembled.
  - ld places each section at its address from decomp/names.tsv and decomp/data_syms.tsv, and
    each string at its address from decomp/strings.tsv. Overlaps are link errors.
  - src/**/*.S files go to the address in their BASE comment, libgcc.a members to the
    addresses in tools/match_lib.py.

Some bytes are not in this repository: the RSA key tables (0x1FC70..0x203DF) and a
random-looking block that starts with 3DES keys (0x26000..0x277FF). They are zero unless
--rom names your own dump. The second 3DES key block (0x27800..0x27FFF) stays zero, as in a
normal dump, unless --keys names a local image that contains the keys.

With --rom the result is also compared with the dump. --check makes any difference an error.
--update-strings rewrites decomp/strings.tsv from the dump.

Writes out/rom/btrom.elf, btrom.map, btrom.bin (256 KB) and, with --mirror, btrom.img.tns
(512 KB, two identical halves).
"""
import argparse, csv, hashlib, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import build
import inject_keys
import match_lib
import match_s

ROM_SIZE = 0x40000
RODATA_START = 0x0001FC70
DATA_LOAD, DATA_ADDR, DATA_END = 0x0002233C, 0xA4027800, 0x00023718
STRINGS_TSV = ROOT / "decomp/strings.tsv"
# Regions copied from the user's own dump (never stored here).
FROM_DUMP = ((0x0001FC70, 0x000203E0, "RSA key tables"), (0x00026000, 0x00027800, "3DES keys 0..31 and unknown data"))
# Unused parts of the ROM: (start, end, repeated word).
FILLER = ((0x00000860, 0x00001000, 0xFFFFFFFF), (0x00023BC8, 0x00025FFC, 0xFFFFFFFF), (0x00028000, 0x00040000, 0x0FF59FF0))
# Strings get unique addresses here while decomp/strings.tsv is being rebuilt (not valid ARMv5 code).
PROBE_BASE = 0xF9000000

ESCAPES = {"n": 10, "r": 13, "t": 9, "b": 8, "f": 12, '"': 34, "\\": 92}


def load_tsv(path):
    with path.open() as f:
        return {r["name"]: int(r["addr"], 16) for r in csv.DictReader(f, delimiter="\t")}


def parse_ascii(text):
    out, i = bytearray(), 0
    while i < len(text):
        if text[i] != "\\":
            out.append(ord(text[i]))
            i += 1
        elif m := re.match(r"\\([0-7]{1,3})", text[i:]):
            out.append(int(m.group(1), 8))
            i += m.end()
        else:
            out.append(ESCAPES[text[i + 1]])
            i += 2
    return bytes(out)


def string_symbol(align, data):
    return f"__str{align}_{hashlib.sha1(data).hexdigest()[:12]}"


def split_asm(text, rel):
    """Give every function and data object its own section and pull the strings out.

    Returns (assembly, {symbol: (align, bytes)}, [(section, object or None)]).
    """
    lines = text.split("\n")
    strings, labels = {}, {}
    kept, align, cur = [], 0, None
    for line in lines:
        m = re.match(r"\t\.section\t\.rodata\.str1\.(\d)", line)
        if m:
            align, cur = int(m.group(1)), None
            continue
        if re.match(r"\t\.(section|text|data|bss|ident)\b", line):
            align = 0
        if not align:
            kept.append(line)
        elif m := re.match(r"(\.LC\d+):$", line):
            cur = m.group(1)
            labels[cur] = b""
        elif m := re.match(r'\t\.ascii\t"(.*)"$', line):
            labels[cur] += parse_ascii(m.group(1))
            strings[cur] = align
        elif not re.match(r"\t\.(align\t2|space\t\d)$", line):  # padding
            raise RuntimeError(f"{rel}: unexpected line in a string section: {line!r}")
    syms = {lc: string_symbol(strings[lc], data) for lc, data in labels.items()}
    table = {syms[lc]: (strings[lc], data) for lc, data in labels.items()}

    out, sections, sec = [], [], None
    # Objects that GCC addresses from one anchor have to stay together.
    anchored = {m for m in re.findall(r"\t(\.data|\.bss|\.section\t\.rodata)\n(?:\t\.align\t\d\n)?\t\.set\t\.LANCHOR", "\n".join(kept))}
    left = None     # bytes still to come in the current data object
    for line in kept:
        line = re.sub(r"\.LC\d+\b", lambda m: syms.get(m.group(0), m.group(0)), line)
        m = re.match(r"\t(\.text|\.data|\.bss|\.section\t\.rodata)$", line)
        if m:
            sec = m.group(1)
            if sec in anchored and sec == ".section\t.rodata":
                sections.append((".rodata", None))
        m = re.match(r"\t\.type\t([\w.]+), %(function|object)", line)
        if m and sec != ".bss" and (m.group(2) == "function" or sec not in anchored):
            name = m.group(1)
            base = {"function": ".text"}.get(m.group(2), (sec or "").split("\t")[-1])
            at = len(out)
            while at and re.match(r"\t\.(align|global)\t", out[at - 1]):
                at -= 1
            if m.group(2) == "object":
                out[at:] = [x for x in out[at:] if ".align" not in x]
            flags = {".text": '"ax"', ".data": '"aw"', ".rodata": '"a"'}[base]
            out.insert(at, f"\t.section\t{base}.{name},{flags},%progbits")
            sections.append((f"{base}.{name}", name))
        if m := re.match(r"\t\.size\t[\w.]+, (\d+)$", line):
            left = int(m.group(1))
        elif left is not None and (m := re.match(r"\t\.(word|short|byte|space|ascii)\t(.*)$", line)):
            # GCC pads between objects with .space: drop it, each object has its own address.
            if left == 0 and m.group(1) == "space" and sec not in anchored:
                continue
            kind, arg = m.groups()
            left -= {"word": 4, "short": 2, "byte": 1}.get(kind) or (int(arg) if kind == "space" else len(parse_ascii(arg[1:-1])))
        elif re.match(r"\t\.(text|section)", line):
            left = None
        out.append(line)
    return "\n".join(out), table, sections


def compile_split(tc, obj_dir):
    """Compile src/**/*.c; returns ({rel: object}, strings, {rel: sections})."""
    gcc = str(tc / "arm-none-eabi-gcc")

    def one(rel):
        src = ROOT / rel
        flags = build.file_cflags(src)
        asm, obj = obj_dir / (src.stem + ".s"), obj_dir / (src.stem + ".o")
        res = subprocess.run([gcc, *flags, "-S", str(src), "-o", "-"], capture_output=True, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"failed compiling {rel}:\n{res.stderr}")
        text, strings, sections = split_asm(res.stdout, rel)
        asm.write_text(text)
        subprocess.check_call([gcc, *flags, "-c", str(asm), "-o", str(obj)])
        return rel, obj, strings, sections

    files = sorted(str(p.relative_to(ROOT)) for p in (ROOT / "src").rglob("*.c"))
    objs, strings, sections = {}, {}, {}
    with ThreadPoolExecutor(max_workers=max(1, int(os.environ.get("JOBS", os.cpu_count() or 1)))) as pool:
        for rel, obj, strs, secs in pool.map(one, files):
            objs[rel], sections[rel] = obj, secs
            strings.update(strs)
    return objs, strings, sections


def load_strings():
    """decomp/strings.tsv: address, alignment, and the string (or @file for an unnamed table)."""
    out = {}
    if STRINGS_TSV.is_file():
        with STRINGS_TSV.open() as f:
            next(f)
            for line in f:
                addr, align, text = line.rstrip("\n").split("\t")
                key = text if text.startswith("@") else string_symbol(int(align), json.loads(text).encode("latin1") + b"\0")
                out[key] = int(addr, 16)
    return out


def write_strings(addrs, strings):
    rows = []
    for key, addr in addrs.items():
        if key.startswith("@"):
            rows.append((addr, 4, key))
        else:
            align, data = strings[key]
            rows.append((addr, align, json.dumps(data[:-1].decode("latin1"))))
    with STRINGS_TSV.open("w") as f:
        f.write("addr\talign\ttext\n")
        for addr, align, text in sorted(rows):
            f.write(f"0x{addr:08X}\t{align}\t{text}\n")


def string_runs(strings, addrs):
    """Merge strings that share bytes (one is the tail of another) into [(address, bytes)]."""
    runs = []
    for addr, key in sorted((addrs[k], k) for k in strings):
        data = strings[key][1]
        if runs and addr < runs[-1][0] + len(runs[-1][1]):
            base, have = runs[-1]
            off = addr - base
            n = min(len(data), len(have) - off)
            if have[off:off + n] != data[:n]:
                raise RuntimeError(f"strings.tsv: 0x{addr:08X} overlaps a different string")
            have += data[n:]
        else:
            runs.append((addr, bytearray(data)))
    return runs


def link(tc, out, objs, sections, strings, addrs, names, data_syms, probe=False):
    as_cmd = [str(tc / "arm-none-eabi-as"), "-mcpu=arm926ej-s", "-EL"]
    rom, sram, symbols, pinned_files = [], [], dict(data_syms), []

    def place(addr, what, sel):
        if DATA_ADDR <= addr < DATA_ADDR + DATA_END - DATA_LOAD:
            sram.append((addr, what, sel))
        else:
            rom.append((addr, what, sel))

    for rel, obj in objs.items():
        for sec, name in sections[rel]:
            if name is None:
                addr = addrs.get("@" + rel)
            else:
                addr = (names if sec.startswith(".text") else data_syms).get(name)
            if addr is None:
                raise RuntimeError(f"{rel}: no address for {name or 'the .rodata tables (run --update-strings)'}")
            place(addr, name or rel, f"{obj}({sec})")
    for path in sorted((ROOT / "src").rglob("*.S")):
        obj = out / "obj" / (path.stem + "_S.o")
        subprocess.check_call([*as_cmd, "-o", str(obj), str(path)])
        place(match_s.parse_span(path)[0], path.name, f"{obj}(.text .rodata)")
        pinned_files.append(obj)
    libdir = out / "obj/libgcc"
    libdir.mkdir(exist_ok=True)
    members = match_lib.ar_members(build.find_libgcc(tc))
    for addr, member, _ in match_lib.PLACEMENTS:
        (libdir / member).write_bytes(members[member])
        place(addr, member, f"{libdir / member}(.text)")
        pinned_files.append(libdir / member)

    bss, _ = build.pinned_sections(tc, objs, {k: v for k, v in data_syms.items() if v >= ROM_SIZE})
    bss = [(addr, f"{obj}({sec})") for obj, sec, addr in bss if sec == ".bss"]
    for addr, sel in bss:
        if addr < DATA_ADDR + DATA_END - DATA_LOAD:
            place(addr, "zeroed buffer", sel)

    if probe:
        symbols.update({k: addrs[k] for k in strings})
    else:
        asm = ["\t.syntax unified"]
        for addr, data in string_runs(strings, addrs):
            asm += [f'\t.section .str_{addr:08X},"a",%progbits', "\t.byte " + ",".join(str(b) for b in data)]
            place(addr, "string", f"{out / 'obj/strings.o'}(.str_{addr:08X})")
        symbols.update({k: addrs[k] for k in strings})
        (out / "obj/strings.s").write_text("\n".join(asm) + "\n")
        subprocess.check_call([*as_cmd, "-o", str(out / "obj/strings.o"), str(out / "obj/strings.s")])
        pinned_files.append(out / "obj/strings.o")

    low = [x for x in rom if x[0] < DATA_LOAD]
    tail = [x for x in rom if DATA_END <= x[0] < ROM_SIZE]
    high = [x for x in rom if x[0] >= ROM_SIZE]
    lds = ["/* Generated by tools/link_rom.py. */", "ENTRY(reset_entry)", "SECTIONS {", "  .rom 0x0 : {"]
    lds += [f"    . = 0x{a:08X}; {sel} /* {what} */" for a, what, sel in sorted(low)]
    lds += ["  } =0", f"  .data 0x{DATA_ADDR:08X} : AT(0x{DATA_LOAD:08X}) {{"]
    lds += [f"    . = 0x{a - DATA_ADDR:X}; {sel} /* {what} */" for a, what, sel in sorted(sram)]
    lds += ["  } =0", f"  .tail 0x{DATA_END:08X} : {{"]
    lds += [f"    . = 0x{a - DATA_END:X}; {sel} /* {what} */" for a, what, sel in sorted(tail)]
    lds += ["  } =0"]
    lds += [f"  .probe{i} 0x{a:08X} : {{ {sel} }}" for i, (a, _, sel) in enumerate(high)]
    lds += [f"  .pin{i} 0x{a:08X} (NOLOAD) : {{ {sel} }}" for i, (a, sel) in enumerate(sorted(bss)) if a >= DATA_ADDR + DATA_END - DATA_LOAD]
    lds += [f"  PROVIDE({n} = 0x{a:08X});" for n, a in sorted(symbols.items())]
    lds += ["  /DISCARD/ : { *(.comment) *(.ARM.*) *(.eh_frame*) *(.text) *(.data) *(.bss) }", "}"]
    script, elf = out / "rom.ld", out / "btrom.elf"
    script.write_text("\n".join(lds) + "\n")
    res = subprocess.run([str(tc / "arm-none-eabi-ld"), "-T", str(script), f"--Map={out / 'btrom.map'}", "-o", str(elf),
                          *map(str, objs.values()), *map(str, pinned_files)], capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError("ld failed:\n" + "\n".join(res.stderr.splitlines()[:25]))

    image = bytearray(ROM_SIZE)
    for sec, base in ((".rom", 0), (".data", DATA_LOAD), (".tail", DATA_END)):
        raw = out / f"{sec[1:]}.bin"
        subprocess.check_call([str(tc / "arm-none-eabi-objcopy"), "-O", "binary", "-j", sec, str(elf), str(raw)])
        data = raw.read_bytes() if raw.is_file() else b""
        image[base:base + len(data)] = data
    return image


def update_strings(tc, out, objs, sections, strings, names, data_syms, dump):
    """Link with a unique address for each string, then read the real ones from the dump."""
    keys = sorted(strings) + ["@" + rel for rel, secs in sections.items() if any(n is None for _, n in secs)]
    probe = {k: PROBE_BASE + i * 0x10000 for i, k in enumerate(keys)}
    image = link(tc, out, objs, sections, strings, probe, names, data_syms, probe=True)
    back, found = {v: k for k, v in probe.items()}, {}
    for off in range(0, DATA_END, 4):
        word = int.from_bytes(image[off:off + 4], "little")
        if word & 0xFFFF0000 in back and dump[off:off + 4] != image[off:off + 4]:
            addr = int.from_bytes(dump[off:off + 4], "little") - (word & 0xFFFF)
            found.setdefault(back[word & 0xFFFF0000], set()).add(addr)
    bad = [k for k in keys if len(found.get(k, ())) != 1]
    for k in bad:
        print(f"link_rom: {strings.get(k, (0, k))[1]!r}: {len(found.get(k, ()))} addresses {[hex(x) for x in found.get(k, ())]}")
    if bad:
        sys.exit("link_rom: each string must have exactly one address in the dump")
    addrs = {k: v.pop() for k, v in found.items()}
    write_strings(addrs, strings)
    print(f"link_rom: wrote {STRINGS_TSV.relative_to(ROOT)} ({len(addrs)} entries)")
    return addrs


def compare(image, dump, names):
    """Print the ranges that differ from the dump; returns the number of differing bytes."""
    diff = [i for i in range(0, ROM_SIZE) if image[i] != dump[i]]
    ranges = []
    for i in diff:
        if ranges and i - ranges[-1][1] <= 8:
            ranges[-1][1] = i + 1
        else:
            ranges.append([i, i + 1])
    funcs = sorted((a, n) for n, a in names.items() if a < RODATA_START)
    for a, b in ranges[:60]:
        near = [n for x, n in funcs if x <= a][-1:] if 0x1000 <= a < RODATA_START else []
        print(f"  differs 0x{a:05X}..0x{b - 1:05X} ({b - a} B) {' '.join(near)}")
    print(f"link_rom: {ROM_SIZE - len(diff):,} of {ROM_SIZE:,} bytes identical to the dump" + ("" if diff else ": the image matches"))
    return len(diff)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=ROOT / "out/rom")
    ap.add_argument("--rom", type=Path, help="your own ROM dump: supplies the bytes that are not in the repository")
    ap.add_argument("--keys", type=Path,
                    help="optional local ROM image to copy the 3DES key block from (default: leave it zeroed)")
    ap.add_argument("--mirror", action="store_true", help="also write the 512 KB btrom.img.tns")
    ap.add_argument("--check", action="store_true", help="fail unless the image is identical to --rom")
    ap.add_argument("--update-strings", action="store_true", help="rewrite decomp/strings.tsv from --rom")
    a = ap.parse_args(argv)
    if (a.check or a.update_strings) and not a.rom:
        ap.error("--check and --update-strings need --rom")

    keys = dump = None
    try:
        if a.keys:
            keys = inject_keys.read_keys(a.keys)
        if a.rom:
            dump = a.rom.read_bytes()[:ROM_SIZE]
            if len(dump) < ROM_SIZE:
                raise ValueError(f"{a.rom} is too small ({len(dump)} bytes; need >= {ROM_SIZE})")
    except (OSError, ValueError) as e:
        sys.exit(f"link_rom: {e}")
    tc = build.find_gcc441()
    if not tc:
        sys.exit("link_rom: GCC 4.4.1 not found (run `make toolchain` or set GCC441_BIN)")

    (a.out / "obj").mkdir(parents=True, exist_ok=True)
    names, data_syms = load_tsv(ROOT / "decomp/names.tsv"), load_tsv(ROOT / "decomp/data_syms.tsv")
    try:
        objs, strings, sections = compile_split(tc, a.out / "obj")
        if a.update_strings:
            addrs = update_strings(tc, a.out, objs, sections, strings, names, data_syms, dump)
        else:
            addrs = load_strings()
            missing = [s for k, (_, s) in strings.items() if k not in addrs]
            if missing:
                raise RuntimeError(f"no address in strings.tsv for {missing[:5]} (run --update-strings)")
        image = link(tc, a.out, objs, sections, strings, addrs, names, data_syms)
    except RuntimeError as e:
        sys.exit(f"link_rom: {e}")

    for start, end, word in FILLER:
        image[start:end] = word.to_bytes(4, "little") * ((end - start) // 4)
    for start, end, what in FROM_DUMP:
        if dump:
            image[start:end] = dump[start:end]
        print(f"link_rom: 0x{start:05X}..0x{end - 1:05X} ({what}): " + (f"copied from {a.rom}" if dump else "zero, needs --rom"))
    differs = compare(image, dump, names) if dump else 0
    if keys:
        image[inject_keys.KEY_START:inject_keys.KEY_END] = keys
        print(f"link_rom: copied {inject_keys.count_keys(keys)} keys from {a.keys}")
        print(inject_keys.WARNING_BANNER)

    (a.out / "btrom.bin").write_bytes(image)
    print(f"link_rom: wrote {a.out / 'btrom.bin'}")
    if a.mirror:
        (a.out / "btrom.img.tns").write_bytes(image * 2)
        print(f"link_rom: wrote {a.out / 'btrom.img.tns'}")
    return 1 if a.check and differs else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
