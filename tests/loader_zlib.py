"""Real data for zlib and the zip reader, used by tests/loadertest.py.

inflate() and its helpers keep tables in memory that only make sense after a real header was read. So data
packed by Python's zlib is unpacked by the boot loader and by our build, whole and in small pieces, intact,
damaged and cut off. Both must return the same codes, messages, output and state, and intact data must come out right.
Zip files made by Python's zipfile are listed, unpacked and read in pieces the same way. Only malloc and free are replaced.
The same zip files are also used through ZIPFS, from memory and written to a small disk; there the functions of Nucleus that
find the device and its data are replaced too.
"""
import io, random, struct, zipfile, zlib
from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_ARM, UC_HOOK_CODE
from unicorn import arm_const as A

NAMES = ("inflate", "inflate_table", "inflate_fast", "inflateSync", "zError")       # not run on made-up inputs
CALLED = NAMES + ("inflateInit2_", "inflateReset", "inflateEnd", "inflateSetDictionary", "inflateCopy", "updatewindow",
                  "fixedtables", "syncsearch", "adler32", "crc32", "crc32_little")
ZIP_CALLED = ("zip_open_memory", "zip_close", "zip_count_files", "zip_find_entry", "zip_extract_to", "zip_open_inner", "zip_file_open",
              "zip_file_open_buffered", "zip_file_read", "zip_file_seek", "zip_file_close", "zip_mem_file_size", "zip_mem_read_file")
ZIPFS_CALLED = ("zipfs_init", "zipfs_mount", "zipfs_unmount", "zipfs_format", "zipfs_find_first", "zipfs_find_next", "zipfs_find_done",
                "zipfs_open", "zipfs_read", "zipfs_seek", "zipfs_close", "zipfs_make_current_dir", "zip_disk_open", "zip_disk_close",
                "zip_disk_io", "zip_disk_ioctl")
HEAP, IN, OUT, STRM, TEXT, STACK, TRAP, END = 0x60000000, 0x60100000, 0x60200000, 0x60300000, 0x60300800, 0x60308000, \
    0x60309000, 0x60310000
NAME, ENTRY, PARAMS, DIR = TEXT + 64, TEXT + 0x400, TEXT + 0x600, TEXT + 0x800
SECTOR, SECTORS = 512, 400                  # of the small disk
OK, STREAM_END, NEED_DICT, DATA_ERROR, BUF_ERROR = 0, 1, 2, -3, -5
SIGNED = struct.Struct("<i")


def packed(data, level, strategy, wbits, zdict=None, flush=0):
    c = zlib.compressobj(level, zlib.DEFLATED, wbits, 9, strategy, *([zdict] if zdict else []))
    if not flush:
        return c.compress(data) + c.flush()
    return b"".join(c.compress(data[i:i + flush]) + c.flush(zlib.Z_FULL_FLUSH) for i in range(0, len(data), flush)) + c.flush()


def gzip_header(extra, name, comment, crc):
    h = b"\x1f\x8b\x08" + bytes([crc * 2 | 4 | 8 | 16]) + b"\x01\x02\x03\x04\x00\x03"
    h += struct.pack("<H", len(extra)) + extra + name + b"\0" + comment + b"\0"
    return h + (struct.pack("<H", zlib.crc32(h) & 0xFFFF) if crc else b"")


def samples():
    """(packed data, what it holds, window bits for inflate, dictionary, input piece, output piece, use inflateSync)"""
    r = random.Random(123)
    words = [bytes(r.randrange(97, 123) for _ in range(r.randrange(2, 9))) for _ in range(300)]
    text = lambda n: b" ".join(r.choice(words) for _ in range(n // 6))[:n]
    plain = [b"", b"a", b"abc" * 100, text(3000), bytes(r.getrandbits(8) for _ in range(900)), b"\0" * 9000, text(34000),
             bytes(min(255, int(r.expovariate(0.05))) for _ in range(6000)),
             b"".join(text(40) + b"=" * r.randrange(300) for _ in range(40))]
    out = []
    for d in plain:
        for level, strategy in ((0, 0), (1, 0), (9, 0), (6, zlib.Z_FIXED), (6, zlib.Z_HUFFMAN_ONLY)):
            for wbits, mine in ((15, 15), (-15, -15), (31, 31), (31, 47), (9, 15)):
                if len(d) > 5000 and wbits != r.choice((15, -15, 31)):
                    continue
                z = packed(d, level, strategy, wbits)
                out.append((z, d, mine, None, len(z) or 1, 65536, False))
                out.append((z, d, mine, None, r.choice((1, 2, 7, 50)) if len(z) < 1500 else 501, r.choice((1, 13, 300)) if len(d) < 1500 else 700, False))
    for d in (plain[2], plain[3], plain[6][:12000], plain[7], plain[8]):    # matches that reach around a small window
        for wbits in (9, 10, 12):
            for pout in (259, 300, 511, 700, 1000):
                out.append((packed(d, 9, 0, wbits), d, wbits, None, 4000, pout, False))
    d = plain[3]
    for crc in (0, 1):
        raw = packed(d, 6, 0, -15)
        z = gzip_header(b"EX\x02\x00ab", b"file.bin", b"a comment", crc) + raw + struct.pack("<II", zlib.crc32(d), len(d))
        out += [(z, d, 31, None, n, 65536, False) for n in (1, 5, len(z))]
    out += [(packed(d, 6, 0, 15, words[0] * 40), d, 15, words[0] * 40, n, 500, False) for n in (3, 4000)]
    good = [o for o in out if 60 < len(o[0]) < 1500]
    for i in range(700):                        # damaged or cut off
        z, d, mine, zd, a, b, _ = r.choice(good)
        z = bytearray(z)
        for _ in range(r.choice((1, 1, 2, 5))):
            z[r.choice((r.randrange(len(z)), r.randrange(min(40, len(z)))))] = r.getrandbits(8)
        if r.random() < 0.2:
            z = z[:r.randrange(1, len(z))]
        out.append((bytes(z), None, mine, zd, a, max(b, 50), i % 5 == 0))
    z = packed(text(4000), 6, 0, 15, flush=500)
    for i in range(20):                         # find the next good block after damaged data
        y = bytearray(z)
        y[r.randrange(20, 400)] ^= 1 << r.randrange(8)
        out.append((bytes(y), None, 15, None, r.choice((30, 200, len(z))), 65536, True))
    return out


class Endless(Exception):
    """the boot loader's zip_file_read never returns for some damaged files: it calls inflate again and again"""


class Machine:
    def __init__(self, t, elf):
        """elf: run our build instead of the boot loader"""
        self.t, self.elf = t, elf
        uc = self.uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        uc.ctl_set_cpu_model(A.UC_CPU_ARM_926)
        uc.mem_map(t.base, t.ram_end - t.base)
        uc.mem_write(t.base, t.ram)
        uc.mem_map(t.elf_base, t.elf_end - t.elf_base)
        uc.mem_write(t.elf_base, t.code)
        uc.mem_map(HEAP, END - HEAP)
        for name, fn in (("malloc", self.malloc), ("free", self.free)):
            a = t.addrs[name]
            uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))      # bx lr
            uc.hook_add(UC_HOOK_CODE, fn, None, a, a)
        self.at = {n: t.elf_funcs[n][0] if elf else t.addrs[n] for n in CALLED + ZIP_CALLED + ZIPFS_CALLED}
        uc.hook_add(UC_HOOK_CODE, self.count_inflate, None, self.at["inflate"], self.at["inflate"])
        uc.mem_write(TEXT, b"1.2.3\0")

    def malloc(self, uc, *_):
        n = uc.reg_read(A.UC_ARM_REG_R0)
        uc.reg_write(A.UC_ARM_REG_R0, self.heap)
        uc.mem_write(self.heap, b"\xA5" * n)
        self.blocks[self.heap] = n
        self.heap += n + 15 & ~15

    def free(self, uc, *_):
        self.freed.append(uc.reg_read(A.UC_ARM_REG_R0))

    def places(self, name):
        """Where a function is: in the boot loader, and in our build as well if it is written already."""
        ours = self.t.elf_funcs.get(name) if self.elf else None
        return [self.t.addrs[name]] + ([ours[0]] if ours else [])

    def add_devices(self):
        """Devices for ZIPFS: 0 is a zip disk in memory, 1 a disk of SECTORS sectors."""
        uc, t = self.uc, self.t
        for name, fn in (("DMC_Allocate_Memory", self.allocate), ("DMC_Deallocate_Memory", self.free), ("FILE_Mount_Get_Data", self.get_mount),
                         ("FILE_Mount_Set_Data", self.set_mount), ("FILE_Dev_Get_Data", self.get_data), ("FILE_Dev_Set_Data", self.set_data),
                         ("FILE_Mount_Get_Current_Dir", self.get_dir)):
            for a in self.places(name):
                uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))
                uc.hook_add(UC_HOOK_CODE, fn, None, a, a)
        for name, fn, real in (("FILE_Dev_IO", self.disk_io, "zip_disk_io"), ("FILE_Dev_Ioctl", self.disk_ioctl, "zip_disk_ioctl")):
            for a in self.places(name):     # cmp r0, #0; ldreq pc, =real; bx lr
                uc.mem_write(a, struct.pack("<4I", 0xE3500000, 0x059FF000, 0xE12FFF1E, self.at[real]))
                uc.hook_add(UC_HOOK_CODE, fn, None, a + 8, a + 8)

    def regs(self, n=4):
        return [self.uc.reg_read(r) for r in (A.UC_ARM_REG_R0, A.UC_ARM_REG_R1, A.UC_ARM_REG_R2, A.UC_ARM_REG_R3)[:n]]

    def answer(self, out, value, result=0):
        if out:
            self.uc.mem_write(out, struct.pack("<I", value))
        self.uc.reg_write(A.UC_ARM_REG_R0, result)

    def allocate(self, uc, *_):
        _, out, n = self.regs(3)
        self.blocks[self.heap] = n
        uc.mem_write(self.heap, b"\xA5" * n)
        self.answer(out, self.heap)
        self.heap += n + 15 & ~15

    def get_mount(self, *_):
        self.answer(self.regs(2)[1], self.mounts[self.regs(1)[0]])

    def set_mount(self, *_):
        dev, self.mounts[dev] = self.regs(2)
        self.answer(0, 0)

    def get_data(self, *_):
        self.answer(self.regs(2)[1], self.data[self.regs(1)[0]])

    def set_data(self, *_):
        dev, self.data[dev] = self.regs(2)
        self.answer(0, 0)

    def get_dir(self, *_):
        self.answer(self.regs(2)[1], DIR if self.dir else 0)

    def disk_io(self, uc, *_):
        _, sector, buf, count = self.regs()
        reading, = struct.unpack("<I", uc.mem_read(uc.reg_read(A.UC_ARM_REG_SP), 4))
        a, n = sector * SECTOR, count * SECTOR
        self.disk_log.append((sector, count, reading))
        if a + n > len(self.disk):
            return self.answer(0, 0, -1 & 0xFFFFFFFF)
        if reading:
            uc.mem_write(buf, bytes(self.disk[a:a + n]))
        else:
            self.disk[a:a + n] = uc.mem_read(buf, n)
        self.answer(0, 0)

    def disk_ioctl(self, uc, *_):
        _, cmd, arg, _ = self.regs()
        self.disk_log.append(("command", cmd))
        if cmd == 10:
            uc.mem_write(arg, struct.pack("<3I", SECTOR, SECTORS, 1))
        self.answer(0, 0)

    def count_inflate(self, uc, *_):
        self.inflates += 1
        if self.inflates > 1000:
            uc.emu_stop()

    def call(self, name, *args):
        uc, self.inflates = self.uc, 0
        uc.mem_write(STACK, struct.pack("<I", args[4] & 0xFFFFFFFF if len(args) > 4 else 0))
        for i, v in enumerate(args[:4]):
            uc.reg_write((A.UC_ARM_REG_R0, A.UC_ARM_REG_R1, A.UC_ARM_REG_R2, A.UC_ARM_REG_R3)[i], v & 0xFFFFFFFF)
        uc.reg_write(A.UC_ARM_REG_SP, STACK)
        uc.reg_write(A.UC_ARM_REG_LR, TRAP)
        uc.emu_start(self.at[name], TRAP, timeout=10_000_000)
        if self.inflates > 1000:
            raise Endless(name)
        if uc.reg_read(A.UC_ARM_REG_PC) != TRAP:
            raise UcError(0)
        return SIGNED.unpack(struct.pack("<I", uc.reg_read(A.UC_ARM_REG_R0)))[0]

    def words(self, a, n):
        """memory as words; pointers into the boot loader or our build are replaced by what they point to"""
        out = []
        for w in struct.unpack(f"<{n}I", self.uc.mem_read(a, 4 * n)):
            inside = self.t.base <= w < self.t.ram_end or self.t.elf_base <= w < self.t.elf_end
            out.append(("->", bytes(self.uc.mem_read(w, 16))) if inside else w)
        return out

    def text(self, a):
        return bytes(self.uc.mem_read(a, 40)).split(b"\0")[0] if a else None

    def unpack(self, z, wbits, zdict, piece_in, piece_out, sync):
        """every result on the way, the state at the end, and the output"""
        uc, self.heap, self.blocks, self.freed = self.uc, HEAP, {}, []
        uc.mem_write(STRM, bytes(56))
        uc.mem_write(IN, z)
        log, got, pos = [self.call("inflateInit2_", STRM, wbits, TEXT, 56)], bytearray(), 0
        for _ in range(20000):
            left, = struct.unpack("<I", uc.mem_read(STRM + 4, 4))
            if not left and pos < len(z):
                left = min(piece_in, len(z) - pos)
                uc.mem_write(STRM, struct.pack("<II", IN + pos, left))
                pos += left
            uc.mem_write(STRM + 12, struct.pack("<II", OUT, piece_out))
            rc = self.call("inflate", STRM, 0)
            room, = struct.unpack("<I", uc.mem_read(STRM + 16, 4))
            got += uc.mem_read(OUT, piece_out - room)
            log.append((rc, room))
            if rc == NEED_DICT and zdict:
                uc.mem_write(IN + len(z), zdict)
                log.append(self.call("inflateSetDictionary", STRM, IN + len(z), len(zdict)))
            elif rc == DATA_ERROR and sync:
                log.append(self.call("inflateSync", STRM))
                if log[-1] != OK and pos >= len(z):
                    break
            elif rc not in (OK, BUF_ERROR) or rc == BUF_ERROR and pos >= len(z) or len(got) > 200000:
                break
        strm = self.words(STRM, 14)
        msg, = struct.unpack("<I", uc.mem_read(STRM + 24, 4))
        strm[6] = self.text(msg)
        del strm[8:10]                          # the addresses of zcalloc and zcfree
        state = [self.words(a, n // 4) for a, n in self.blocks.items()]
        log.append(self.call("inflateEnd", STRM))
        return log, strm, state, self.freed, bytes(got)


def zips():
    """(zip file, {name: contents} if it is intact)"""
    r = random.Random(77)
    text = bytes(r.choice(b"etaoin shrdlu,.") for _ in range(7000))
    files = {"image.bin": text, "empty": b"", "folder/a.bmp": bytes(r.getrandbits(8) for _ in range(900)), "b": b"x",
             "folder/long name.txt": text[:2048] * 3}
    out = []
    for method in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
        for front in (b"", b"junk in front of the zip"):
            f = io.BytesIO()
            with zipfile.ZipFile(f, "w", method) as z:
                z.comment = b""
                for n, d in files.items():
                    i = zipfile.ZipInfo(n, (2023, 10, 20, 13, 41, 50))
                    i.compress_type, i.extra, i.comment = method, b"\x99\x99\x02\x00ab" if n == "b" else b"", b"hello" if n == "b" else b""
                    z.writestr(i, d)
            out.append((front + f.getvalue(), files))
    f = io.BytesIO()                            # a zip in a zip
    with zipfile.ZipFile(f, "w", zipfile.ZIP_STORED) as z:
        z.writestr("inner.zip", out[2][0])
    out.append((f.getvalue(), {"inner.zip": out[2][0]}))
    for i in range(160):                        # damaged, most of them in the headers, the directory or the end
        z = bytearray(out[i % 4][0])
        start = z.index(b"PK\1\2")
        for _ in range(r.choice((1, 1, 2))):
            z[r.choice((r.randrange(len(z)), r.randrange(start, len(z)), r.randrange(len(z) - 22, len(z)), r.randrange(60)))] = r.getrandbits(8)
        if r.random() < 0.1:
            z = z[:-r.randrange(1, 30)]
        out.append((bytes(z), None))
    return out


def use_zip(m, z, names):
    """everything that the zip functions say about this zip"""
    m.heap, m.blocks, m.freed, log = HEAP, {}, [], []
    try:
        run_zip(m, z, names, log)
    except Endless as e:
        log.append(f"{e} never returns")
    return log, sorted(m.freed)


def run_zip(m, z, names, log):
    uc, size, name = m.uc, len(z), TEXT + 64
    uc.mem_write(IN, z + bytes(64))
    data = lambda n: bytes(uc.mem_read(OUT, n))
    zp = m.call("zip_open_memory", IN, size)
    log.append(zp and m.call("zip_count_files", zp))
    for n in names:
        uc.mem_write(name, n.encode() + b"\0")
        uc.mem_write(OUT, b"\xEE" * 0x8000)
        whole = m.call("zip_mem_file_size", IN, size, name)
        m.call("zip_mem_read_file", IN, size, name, OUT, 0x8000)
        log.append((n, whole, data(0x8000)))
        entry = zp and m.call("zip_find_entry", zp, name)
        if not entry:
            continue
        for room in (whole, whole - 1, 0x8000):
            log.append((entry, m.call("zip_extract_to", zp, entry, OUT, room), data(0x8000)))
        for piece in (1500, 77):
            f = m.call("zip_file_open", zp, name)
            if not f:
                log.append("not opened")
                continue
            got = b""
            for _ in range(150):
                k = m.call("zip_file_read", f, OUT, piece)
                got += data(k) if 0 < k <= piece else b""
                if k <= 0:
                    break
            log.append((got, [m.call("zip_file_seek", f, o, w) for o, w in
                              ((0, 1), (-1, 1), (0, 2), (1, 2), (5, 0), (5, 1), (-3, 2), (-1, 0), (0, 3), (1 << 30, 0), (0, 0))]))
            m.call("zip_file_close", f)
        inner = m.call("zip_open_inner", zp, entry)
        log.append(inner and m.call("zip_count_files", inner))
        if inner:
            m.call("zip_close", inner)
    if zp:
        m.call("zip_close", zp)


def use_zipfs(m, z, names):
    """everything that ZIPFS says about this zip: from memory, and after it was written to the small disk"""
    log = []
    for dev in (0, 1):
        m.heap, m.blocks, m.freed, m.mounts, m.data, m.disk_log = HEAP, {}, [], [0, 0], [0, 0], []
        m.dir, m.disk = dev == 0, bytearray(b"\xEE" * SECTOR * SECTORS)
        m.uc.mem_write(IN, z + bytes(4096))
        m.uc.mem_write(DIR, b"\\\0")
        m.uc.mem_write(m.t.vars["g_open_files_ready"], bytes(44))
        try:
            run_zipfs(m, z, names, dev, log)
        except Endless as e:
            log.append(f"{e} never returns")
        log.append((m.disk_log, bytes(m.disk), sorted(m.freed), m.mounts))
    return log


def run_zipfs(m, z, names, dev, log):
    uc = m.uc

    def put(name):
        uc.mem_write(NAME, name.encode() + b"\0")
        return NAME

    def found():
        e = bytes(uc.mem_read(ENTRY, 0x134))
        size, = struct.unpack_from("<I", e, 0x120)
        return tuple(e[a:b].split(b"\0")[0].decode("latin1") for a, b in ((13, 269), (0, 9), (9, 13))) + (e[0x10D], size)

    m.call("zipfs_init")
    if dev == 0:
        uc.mem_write(PARAMS, struct.pack("<II256s8xI16s", 1, IN, b"memory.zip", len(z), b""))
        log.append(m.call("zip_disk_open", 0, NAME, PARAMS))
    else:
        uc.mem_write(PARAMS, struct.pack("<II16sII", 1, len(z), b"memory.zip", IN, 0))
        log.append(m.call("zipfs_format", 1, PARAMS))
    log.append(m.call("zipfs_mount", dev))
    if log[-1] == 0:
        for pattern in ("*.*", "*", "/folder/*", "folder\\*.bmp", "b", "A:\\image.*", "/../basezipfile.zip", "nothing/*"):
            uc.mem_write(ENTRY, bytes(0x130) + struct.pack("<I", dev))
            rc, got = m.call("zipfs_find_first", ENTRY, put(pattern)), []
            while rc == 0 and len(got) < 12:
                got.append(found())
                rc = m.call("zipfs_find_next", ENTRY) if pattern[1:3] != ".." else -3024
            log.append(("find", pattern, got, rc, m.call("zipfs_find_done", ENTRY)))
        for n in names + ["/../basezipfile.zip", "/folder/../b"]:
            got, fd = b"", m.call("zipfs_open", dev, put(n), 0)
            for piece in (700, 5000) * 30 if fd >= 0 else ():
                k = m.call("zipfs_read", fd, OUT, piece)
                got += bytes(uc.mem_read(OUT, k)) if 0 < k <= piece else b""
                if k <= 0:
                    break
            log.append(("read", n, fd, got))
            if fd >= 0:
                log.append([m.call("zipfs_seek", fd, o, w) for o, w in ((0, 1), (1, 2), (-1, 0), (0, 2), (0, 7), (0, 0))])
                log.append((m.call("zipfs_read", fd, OUT, 600), bytes(uc.mem_read(OUT, 600)), m.call("zipfs_close", fd)))
        log.append([m.call("zipfs_read", 3, OUT, 10), m.call("zipfs_seek", 3, 0, 0), m.call("zipfs_close", 12), m.call("zipfs_unmount", dev)])
    for path in ("folder", "\\folder", "A:folder\\", "\\", "x" * 255, "x" * 256) if dev == 0 else ():
        uc.mem_write(NAME, path.encode() + b"\0")
        rc = m.call("zipfs_make_current_dir", dev, NAME, OUT)
        log.append((rc, bytes(uc.mem_read(struct.unpack("<I", uc.mem_read(OUT, 4))[0], 256)) if rc == 0 else b""))
    if dev == 0:
        log.append(m.call("zip_disk_close", 0))


def check_zipfs(z, files, log):
    """What is wrong with the results for an intact zip, or None."""
    if any(isinstance(e, str) for e in log):
        return "zipfs_read", "never returns"
    for e in log:
        if isinstance(e, tuple) and e[0] == "read":
            n = "b" if e[1] == "/folder/../b" else e[1]
            want = z if n == "/../basezipfile.zip" else files.get(n) or None       # an empty file counts as a folder
            if (e[2] >= 0) != (want is not None) or want is not None and e[3] != want:
                return "zipfs_read", f"wrong contents of {e[1]}"
        elif isinstance(e, tuple) and e[0] == "find":
            folder = {"/folder/*": "folder/", "*": ""}.get(e[1])
            if folder is not None and sorted((x[0], x[4]) for x in e[2]) != sorted(
                    (n[len(folder):], len(d)) for n, d in files.items() if n.rpartition("/")[0] == folder.rstrip("/")):
                return "zipfs_find_next", f"wrong list for {e[1]}: {e[2]}"
    if log[1] != 0 or sum(isinstance(e, tuple) and e[0] == "find" for e in log) != 16:
        return "zipfs_mount", "intact zip was not mounted"
    return None


def test_zip(t, part, parts):
    """Like test(), for the zip reader."""
    a, b = Machine(t, False), Machine(t, True)
    fa, fb = Machine(t, False), Machine(t, True)
    fa.add_devices()
    fb.add_devices()
    bad, cases = {}, 0
    for z, files in zips()[part::parts]:
        x, y = (use_zip(m, z, [*(files or ("image.bin", "folder/a.bmp", "b")), "missing"]) for m in (a, b))
        cases += 1
        if x != y:
            k = next((i for i, (p, q) in enumerate(zip(x[0], y[0])) if p != q), "freed")
            bad.setdefault("zip_extract_packed", f"zip {part + parts * (cases - 1)}: result {k} differs")
        if files and isinstance(x[0][-1], str):
            bad.setdefault("zip_mem_read_file", f"intact zip: {x[0][-1]}")
        for e in x[0] if files else ():
            if isinstance(e, tuple) and e[0] in files and (e[1] != len(files[e[0]]) or e[2][:e[1]] != files[e[0]]):
                bad.setdefault("zip_mem_read_file", f"wrong contents of {e[0]}")
        x, y = (use_zipfs(m, z, [*(files or ("image.bin", "folder/a.bmp", "b")), "missing"]) for m in (fa, fb))
        if x != y:
            k = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), "count")
            bad.setdefault("zipfs_mount", f"zip {part + parts * (cases - 1)}: ZIPFS result {k} differs")
        wrong = files and check_zipfs(z, files, x)
        if wrong:
            bad.setdefault(*wrong)
    return bad, cases, {}


def test(t, part, parts):
    """Run every `parts`-th sample. ({name: error or None}, cases, outcomes seen {name: set of (address, taken)})"""
    a, b = Machine(t, False), Machine(t, True)
    conds = {f.name: f.conds for f in t.funcs if f.name in NAMES}
    seen, hooks = {n: set() for n in NAMES}, {}

    def on_cond(uc, pc, size, name):
        taken = t.passes(conds[name][pc], uc.reg_read(A.UC_ARM_REG_CPSR) >> 28)
        if (pc, taken) not in seen[name]:
            seen[name].add((pc, taken))
            if (pc, not taken) in seen[name]:
                done.append(pc)

    done = []
    for n, cs in conds.items():
        for pc in cs:
            hooks[pc] = a.uc.hook_add(UC_HOOK_CODE, on_cond, n, pc, pc)
    bad, cases = {}, 0
    for z, want, wbits, zdict, pin, pout, sync in samples()[part::parts]:
        args = z, wbits, zdict, pin, pout, sync
        x, y = a.unpack(*args), b.unpack(*args)
        cases += 1
        while done:
            a.uc.hook_del(hooks[done.pop()])
        if x != y:
            k = next(i for i in range(5) if x[i] != y[i])
            bad.setdefault("inflateSync" if sync else "inflate", f"data {z[:12].hex()}..., {('results', 'stream', 'state', 'freed', 'output')[k]} differ")
        if want is not None and (x[4] != want or x[0][-2][0] != STREAM_END):
            bad.setdefault("inflate", f"data {z[:12].hex()}...: wrong output, {x[0][-2]}")
    for err in range(-6, 3):
        x, y = (m.text(m.call("zError", err) & 0xFFFFFFFF) for m in (a, b))
        if x != y:
            bad["zError"] = f"zError({err}): {x} and {y}"
    return bad, cases, seen
