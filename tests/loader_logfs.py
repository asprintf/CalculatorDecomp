"""LOGFS and the NAND devices under it on a simulated NAND, used by tests/loadertest.py.

Only the lowest layer is replaced: the calls into the NAND driver, the heap, the clock, and the functions of Nucleus that
find a device, its data and its drive. The boot loader and our build get the same random work (write, read, seek, rename, delete, mount
again, change the size) on a flash with bad blocks, and in some runs with pages that cannot be read or writes that
fail. Results, messages, every access to the flash and its contents afterwards must be the same. Without such errors the files
must also hold what was written, up to a point where the original itself loses data (see Flash.lost). If there is a dump of a real flash in rom/flash.img, its LOGFS is read too, and
compared with what a small reader in Python finds.
"""
import random, struct
from pathlib import Path
from unicorn import UcError, UC_HOOK_CODE
from unicorn import arm_const as A
from loader_zlib import Machine, HEAP, IN, OUT, TEXT, NAME, ENTRY, DIR

CALLED = [f"logfs_{n}" for n in "init mount unmount format open read write seek close delete rename get_attributes freespace find_first "
          "find_next find_done make_current_dir free_current_dir get_current_dir".split()]
CALLED += ["nand_dev_create", "nand_part_dev_create", "logfs_dev_create", "open_files_set_buffer_sizes"]
DRIVER = ("open", "close", "io", "ioctl", "check")
PARAMS, TABLES, MOUNT, ARG = TEXT + 0x1000, TEXT + 0x1800, TEXT + 0x1900, TEXT + 0x1A00
NAND, LOG, PART = 0, 1, 2                   # devices
PAGE, DUMP_PAGE, DUMP_BLOCK_PAGES = 2048, 2112, 64
START = 0x1280000                           # address of the partition
NO_FILE, CREATE, TRUNCATE = -3024, 0x103, 0x303
RUNS, STEPS = 144, 45
DUMP = Path(__file__).resolve().parents[1] / "rom/flash.img"
DUMP_FIRST, DUMP_BLOCKS = 148, 32           # where LOGFS is in the dump


class Flash:
    def __init__(self, blocks, block_pages, bad=(), data=None):
        self.block_pages, self.block = block_pages, block_pages * PAGE
        self.bad = set(bad)
        self.data = bytearray(data or b"\xFF" * (blocks * self.block))
        self.good = [b for b in range(blocks) if b not in self.bad]
        self.unreadable, self.fail_writes, self.writes, self.log = set(), 0, 0, []
        # The original loses data in two cases. The bytes after the last whole page are written over the page that says that there are
        # none, if LOGFS was mounted in between; and after a change of the size some blocks can be outside of the new area.
        self.lost = False

    def check_size(self, first, count):
        """was a block of LOGFS left outside of its new area?"""
        outside = self.good[:first] + self.good[first + count:]
        self.lost |= any(self.data[b * self.block + 4:b * self.block + 12] == b"LOGGING\0" for b in outside)

    def pages(self, addr, size):
        """addresses of the pages of a transfer, which goes on after bad blocks"""
        a = addr - START
        for _ in range(0, size, PAGE):
            while a // self.block in self.bad:
                a += self.block
            yield a
            a += PAGE


class LogMachine(Machine):
    def __init__(self, t, elf):
        super().__init__(t, elf)
        self.at.update({n: t.elf_funcs[n][0] if elf else t.addrs[n] for n in CALLED})
        for name in ("nand_get_pages_per_block", "nand_get_page_size", "nand_get_block_size", "nand_part_cmd_get_blocks",
                     "nand_part_cmd_get_start", "nand_raw_is_bad_block", "nand_read_skip_bad", "nand_write_skip_bad",
                     "nand_erase_good_blocks", "time", "localtime", "pool_table_get", "console_printf", "file_mount_of_path",
                     "file_dev_check", "NU_Create_File_Device"):
            self.replace(name, getattr(self, name))
        for name, fn in (("DMC_Allocate_Memory", self.allocate), ("DMC_Deallocate_Memory", self.release), ("mount_get_data", self.get_mount),
                         ("mount_set_data", self.set_mount), ("file_dev_get_data", self.get_data), ("file_dev_set_data", self.set_data),
                         ("mount_get_current_dir", self.get_dir)):
            self.replace(name, fn)
        for i, name in enumerate(("file_dev_io", "file_dev_ioctl")):        # ldr ip, =table; ldr pc, [ip, r0, lsl #2]
            for a in self.copies(name):
                self.uc.mem_write(a, struct.pack("<3I", 0xE59FC000, 0xE79CF100, TABLES + 32 * i))

    def copies(self, name):
        return {self.t.addrs[name]} | ({self.t.elf_funcs[name][0]} if name in self.t.elf_funcs else set())

    def replace(self, name, fn):
        for a in self.copies(name):
            self.uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))             # bx lr
            self.uc.hook_add(UC_HOOK_CODE, fn, None, a, a)

    # the heap
    def malloc(self, *_):
        self.answer(0, 0, self.take(self.regs(1)[0]))

    def free(self, *_):
        self.release()

    def allocate(self, *_):
        _, out, n = self.regs(3)
        self.answer(out, self.take(n))

    def take(self, n):
        n = n + 15 & ~15
        if self.unused.get(n):
            a = self.unused[n].pop()
        else:
            a, self.heap = self.heap, self.heap + n
        if self.heap > HEAP + 0x100000:
            raise MemoryError("heap of the test is full")
        self.blocks[a] = n
        self.uc.mem_write(a, b"\xA5" * n)
        return a

    def release(self, *_):
        a = self.regs(1)[0]
        if a in self.blocks:
            self.unused.setdefault(self.blocks.pop(a), []).append(a)
            return self.answer(0, 0)
        self.log.append(("freed twice or never allocated", a))
        self.answer(0, 0, -1 & 0xFFFFFFFF)

    # the NAND driver
    def nand_get_pages_per_block(self, *_):
        self.answer(0, 0, self.flash.block_pages)

    def nand_get_page_size(self, *_):
        self.answer(0, 0, PAGE)

    def nand_get_block_size(self, *_):
        self.answer(0, 0, self.flash.block)

    def nand_part_cmd_get_blocks(self, *_):
        self.answer(0, 0, len(self.flash.data) // self.flash.block - len(self.flash.bad))

    def nand_part_cmd_get_start(self, *_):
        self.answer(0, 0, START)

    def nand_raw_is_bad_block(self, *_):
        self.answer(0, 0, int((self.regs(1)[0] - START) // self.flash.block in self.flash.bad))

    def nand_read_skip_bad(self, uc, *_):
        buf, size, addr = self.regs(3)
        f, ok = self.flash, 1
        f.log.append(("read", addr, size))
        for i, a in enumerate(f.pages(addr, size)):
            if a in f.unreadable or a + PAGE > len(f.data):
                ok = 0
                break
            uc.mem_write(buf + i * PAGE, bytes(f.data[a:a + PAGE]))
        self.answer(0, 0, ok)

    def nand_write_skip_bad(self, uc, *_):
        buf, size, addr = self.regs(3)
        f, ok = self.flash, 1
        f.log.append(("write", addr, size))
        f.writes += 1
        if f.fail_writes and f.writes % f.fail_writes == 0:
            return self.answer(0, 0, 0)
        for i, a in enumerate(f.pages(addr, size)):
            if a + PAGE > len(f.data):
                ok = 0
                break
            old, new = int.from_bytes(f.data[a:a + PAGE]), int.from_bytes(uc.mem_read(buf + i * PAGE, PAGE))
            f.data[a:a + PAGE] = (old & new).to_bytes(PAGE)                 # a write can only clear bits
            f.lost |= old != (1 << 8 * PAGE) - 1
        self.answer(0, 0, ok)

    def nand_erase_good_blocks(self, *_):
        addr, blocks = self.regs(2)
        f = self.flash
        f.log.append(("erase", addr, blocks))
        for a in f.pages(addr, blocks * f.block) if addr % f.block == 0 else ():
            if a + PAGE <= len(f.data):
                f.data[a:a + PAGE] = b"\xFF" * PAGE
                f.unreadable.discard(a)
        self.answer(0, 0)

    # the rest
    def time(self, *_):
        self.clock += 7
        self.answer(self.regs(1)[0], self.clock, self.clock)

    def localtime(self, uc, *_):
        self.log.append(("localtime", bytes(uc.mem_read(self.regs(1)[0], 4))))
        self.answer(0, 0)

    def pool_table_get(self, *_):
        self.answer(0, 0, 0x1000 + self.regs(1)[0])

    def console_printf(self, uc, *_):
        text, args = self.text(self.regs(1)[0]), self.regs()[1:]
        args.append(struct.unpack("<I", uc.mem_read(uc.reg_read(A.UC_ARM_REG_SP), 4))[0])
        kinds = [k[:1] for k in bytes(uc.mem_read(self.regs(1)[0], 120)).split(b"\0")[0].split(b"%")[1:]]
        self.log.append((text, [self.text(a) if k == b"s" else a for k, a in zip(kinds, args)]))

    def file_mount_of_path(self, uc, *_):
        path = self.text(self.regs(1)[0])
        self.answer(0, 0, 0 if path[1:2] == b":" and path[:1] != b"A" else MOUNT)

    def file_dev_check(self, *_):
        self.answer(0, 0, 0 if self.regs(1)[0] == LOG else -1 & 0xFFFFFFFF)

    def NU_Create_File_Device(self, uc, *_):
        _, driver, params = self.regs(3)
        table = struct.unpack("<5I", uc.mem_read(driver, 20))
        if self.elf:                        # our build uses the table in the image, which holds the functions of the boot loader
            table = [self.t.elf_funcs[self.t.by_addr[a]][0] if a in self.t.by_addr else a for a in table]
        self.created = dict(zip(DRIVER, table)), bytes(uc.mem_read(params, 0x428))
        self.answer(0, 0)

    def put(self, name):
        self.uc.mem_write(NAME, name.encode() + b"\0")
        return NAME

    def driver(self, dev, name, *args):
        """call a function of a device through the table of its driver"""
        self.at[name] = self.drivers[dev][name]
        return self.call(name, dev, *args)

    def start(self, flash, parts, sizes):
        """parts: {device: (first block, blocks)}"""
        uc, self.flash = self.uc, flash
        self.heap, self.blocks, self.unused, self.log = HEAP, {}, {}, []
        self.clock, self.dir, self.mounts, self.data, self.drivers = 1000, 0, [0] * 3, [0] * 3, {}
        uc.mem_write(self.t.vars["g_open_files_ready"], bytes(44))
        uc.mem_write(MOUNT, struct.pack("<5IHH4I", 0, 0, 0, 0, 0, 0, LOG, 0, 0, 0, 0))
        uc.mem_write(DIR, b"\\\0")
        log = [self.call("open_files_set_buffer_sizes", *sizes), self.call("logfs_init")]
        for dev, create in ((NAND, "nand_dev_create"), (LOG, "logfs_dev_create"), (PART, "nand_part_dev_create")):
            if dev == NAND:
                self.call(create, self.put("dev"), 5)
            elif dev in parts:
                uc.mem_write(PARAMS, struct.pack("<4I16s", *parts[dev], 0, 0, b"label"))
                self.call(create, self.put("dev"), NAND, PARAMS)
            else:
                continue
            self.drivers[dev], params = self.created
            uc.mem_write(TABLES + 4 * dev, struct.pack("<I", self.drivers[dev]["io"]))
            uc.mem_write(TABLES + 32 + 4 * dev, struct.pack("<I", self.drivers[dev]["ioctl"]))
            uc.mem_write(PARAMS, params)
            log.append((self.driver(dev, "open", NAME, PARAMS), self.driver(dev, "check"), self.info(dev)))
        return log

    def info(self, dev):
        self.uc.mem_write(ARG, bytes(12))
        return self.driver(dev, "ioctl", 10, ARG), struct.unpack("<3I", self.uc.mem_read(ARG, 12))

    # LOGFS
    def read_all(self, name, piece):
        fd, got = self.call("logfs_open", LOG, self.put(name), 0), b""
        for _ in range(2000) if fd >= 0 else ():
            k = self.call("logfs_read", fd, OUT, piece)
            got += bytes(self.uc.mem_read(OUT, k)) if 0 < k <= piece else b""
            if k <= 0:
                break
        return (got, self.call("logfs_close", fd)) if fd >= 0 else (None, fd)

    def find(self, pattern):
        uc, out = self.uc, []
        uc.mem_write(ENTRY, bytes(0x130) + struct.pack("<I", LOG))
        rc = self.call("logfs_find_first", ENTRY, self.put(pattern))
        while rc == 0 and len(out) < 70:
            e = bytes(uc.mem_read(ENTRY, 0x134))
            out.append((*(e[a:b].split(b"\0")[0].decode("latin1") for a, b in ((13, 269), (0, 9), (9, 13))), e[0x10D:0x114],
                        struct.unpack_from("<I", e, 0x120)[0]))
            rc = self.call("logfs_find_next", ENTRY)
        return out, rc, self.call("logfs_find_done", ENTRY)

    def space(self):
        self.uc.mem_write(ARG, b"\xEE" * 16)
        return self.call("logfs_freespace", LOG, ARG, ARG + 4, ARG + 8, ARG + 12), bytes(self.uc.mem_read(ARG, 16))

    def end(self):
        """everything that is left: open blocks of the heap with their contents, and the flash"""
        return (self.log, self.mounts, {a: bytes(self.uc.mem_read(a, n)) for a, n in self.blocks.items()}, self.flash.log,
                bytes(self.flash.data), self.flash.lost)


NAMES = ["install_log.txt", "boot log", "error_log_1.txt", "a", "folder/debug.txt", "folder/b.log", "x" * 60 + ".long"]


def work(m, seed):
    """One run. Returns (log, what is wrong with the files or None)."""
    r = random.Random(seed)
    errors, wild = seed % 3 == 2, seed % 6 == 5
    blocks, block_pages = r.choice((28, 40)), r.choice((4, 8, 16))
    bad = r.sample(range(blocks), r.choice((0, 2, 4)))
    flash = Flash(blocks, block_pages, bad)
    for b in range(blocks) if seed % 4 == 1 else ():                # something else was there before
        flash.data[b * flash.block:b * flash.block + 64] = r.randbytes(64)
    if errors:
        flash.fail_writes = r.choice((0, 0, 9, 23))
    log = m.start(flash, {LOG: (3, 18), PART: (0, 2)}, r.choice(((0x800, 0x800), (0x1800, 0x1000), (0x8000, 0x8000), (1, 1 << 20), (0x2000, 0x1400))))
    wrong, files, uc = None, {}, m.uc
    log += [m.call("logfs_format", LOG, 0), m.call("logfs_mount", LOG), m.driver(LOG, "ioctl", 12, ARG)]

    def check(what, got, want):
        nonlocal wrong
        if not errors and not flash.lost and got != want and not wrong:
            wrong = f"run {seed}, {what}: " + (f"{len(got)} bytes, not {len(want)}" if isinstance(got, bytes) and isinstance(want, bytes)
                                               and len(got) != len(want) else f"wrong result {got!r:.200}")

    size = lambda: r.choice((0, 1, r.randrange(300), r.randrange(6000), PAGE - 1, PAGE - 2, PAGE, PAGE * block_pages, r.randrange(PAGE * 9)))
    used = lambda: sum(2 + len(d) // flash.block for d in files.values())
    for step in range(STEPS):
        op = r.choice(("write",) * 8 + ("read",) * 4 + ("seek", "seek", "delete", "rename", "rename", "mount", "mount", "find", "space", "odd", "size", "error",
                                                        "part", "dir") + ("size",) * (4 if seed % 4 == 2 else 0))
        name = r.choice(NAMES)
        full = r.choice(("", "", "/", "\\", "A:\\")) + name
        if op == "write":
            pieces = [r.randbytes(size()) for _ in range(r.choice((1, 1, 2, 5)))]
            flags = r.choice((CREATE, CREATE, CREATE, 3, TRUNCATE))
            if not errors and used() + 2 + sum(map(len, pieces)) // flash.block >= m.area[1]:
                continue                    # it would be full; runs with errors try that
            fd = m.call("logfs_open", LOG, m.put(name), flags)
            log.append(("open", name, fd))
            if name in files or flags != 3:
                check("open", fd >= 0, True)
            if fd < 0:
                continue
            old = b"" if flags == TRUNCATE else files.get(name, b"")
            for p in pieces:
                uc.mem_write(IN, p + b"\0")
                n = m.call("logfs_write", fd, IN, len(p))
                log.append(n)
                check("write", n, len(p))
            log.append(m.call("logfs_close", fd))
            files[name] = old + b"".join(pieces)
        elif op == "read":
            got = m.read_all(name, r.choice((100, 2048, 5000, 30000)) if len(files.get(name, b"")) < 9000 else 7000)
            log.append(("read", name, got))
            check(f"step {step}: read {name}", got[0], files.get(name))
            check("read", got[1], 0 if name in files else NO_FILE)
        elif op == "seek":
            fd, here, d = m.call("logfs_open", LOG, m.put(name), 0), 0, files.get(name, b"")
            for _ in range(6) if fd >= 0 else ():
                n = r.choice((10, 700, 3000))
                if wild:                    # back as well: the original then reads from the wrong place, or crashes
                    pos = m.call("logfs_seek", fd, r.choice((0, 0, 1, -1, 5, 2047, 4096, -3000, r.randrange(9000))), r.choice((0, 0, 1, 2, 3)))
                    log.append((pos, m.call("logfs_read", fd, OUT, n) if pos >= 0 else 0, bytes(uc.mem_read(OUT, n))))
                    continue
                to, whence = here + r.choice((0, 1, 5, 2047, 4096, r.randrange(9000))), r.randrange(3)
                pos = m.call("logfs_seek", fd, to - (0, here, len(d))[whence], whence)
                check("seek", pos, to if to <= len(d) else -1)
                here = pos if pos >= 0 else here
                k = m.call("logfs_read", fd, OUT, n)
                got = bytes(uc.mem_read(OUT, max(0, min(k, n))))
                log.append((pos, k, got))
                check(f"step {step}: seek in {name} to {here} and read", got, d[here:here + n])
                here += len(got)
            log.append(fd >= 0 and m.call("logfs_close", fd))
        elif op == "delete":
            rc = m.call("logfs_delete", m.put(full))
            log.append(("delete", full, rc))
            if not full.startswith("A:"):
                check(f"delete {full}", rc, 0 if files.pop(name, None) is not None else NO_FILE)
            elif rc == 0:
                files.pop(name, None)
        elif op == "rename":
            new = r.choice(NAMES)
            if new in files and not errors:
                continue
            uc.mem_write(ARG, new.encode() + b"\0")
            rc = m.call("logfs_rename", m.put(name), ARG)
            log.append(("rename", name, new, rc))
            check("rename", rc, 0 if name in files else NO_FILE)
            if name in files:
                files[new] = files.pop(name)
        elif op in ("mount", "size", "error"):
            log.append(m.call("logfs_unmount", LOG))
            if op == "error" and errors:
                for _ in range(r.choice((1, 3))):
                    flash.unreadable.add(r.randrange(len(flash.data) // PAGE) * PAGE)
            if op == "size":
                first, count = r.choice(((3, 18), (3, 20), (5, 18), (2, 19), (3, 8), (4, 12)))
                uc.mem_write(ARG, struct.pack("<2I", first, count))
                log.append(("size", first, count, m.driver(LOG, "ioctl", 13, ARG), m.info(LOG)))
                flash.check_size(first, count)
            log.append((m.driver(LOG, "close"), m.data))                    # open it again, as after a restart
            m.data[LOG] = 0
            uc.mem_write(PARAMS, struct.pack("<4I16sHH1032x", *(first, count) if op == "size" else m.area, 0, 0, b"label", NAND, 0))
            if op == "size":
                m.area = first, count
            log.append(m.driver(LOG, "open", NAME, PARAMS))
            log.append(m.call("logfs_mount", LOG))
            check("mount", log[-1], 0)
        elif op == "find":
            for pattern in ("*", "*.txt", "folder/*", "\\folder\\b*", "none*"):
                found = m.find(pattern)
                log.append(("find", pattern, found))
                if pattern in ("*", "folder/*"):
                    folder = pattern[:-1]
                    check(f"step {step}: find {pattern}", sorted((f[0], f[4]) for f in found[0]),
                          sorted((n[len(folder):], len(d)) for n, d in files.items() if n.rpartition("/")[0] == folder.rstrip("/")))
        elif op == "space":
            log.append(("space", m.space(), bytes(uc.mem_read(ARG, 16))))
        elif op == "odd":
            uc.mem_write(ARG, b"\xEE")
            log.append([m.call("logfs_get_attributes", a, m.put(full)) for a in (ARG, 0)] + [bytes(uc.mem_read(ARG, 1))])
            log.append([m.call("logfs_delete", m.put("B:\\a")), m.call("logfs_rename", m.put("B:a"), NAME), m.call("logfs_read", 9, OUT, 1),
                        m.call("logfs_write", 20, OUT, 1), m.call("logfs_seek", 11, 0, 0), m.call("logfs_open", LOG, m.put("none"), 3)])
            log.append([m.driver(d, "ioctl", c, ARG) for d in (NAND, LOG, PART) for c in (11, 99)])
            log.append([m.driver(d, "io", 1 << 20, OUT, 1, 1) for d in (NAND, LOG, PART)])
        elif op == "part":
            data = r.randbytes(PAGE * 2)
            uc.mem_write(IN, data)
            sector = r.randrange(2 * block_pages - 1)
            uc.mem_write(ARG, struct.pack("<2I", 0, 2))
            log.append([m.driver(PART, "ioctl", c, ARG) for c in (12, 13)] + [m.driver(PART, "io", sector, IN, 2, 0), m.driver(PART, "io", sector, OUT, 2, 1)])
            check("part", bytes(uc.mem_read(OUT, PAGE * 2)), data)
        elif op == "dir":
            for path in ("folder", "\\folder\\", "A:x", "y" * 256):
                uc.mem_write(OUT, bytes(4))
                rc = m.call("logfs_make_current_dir", LOG, m.put(path), OUT) if m.dir or path[0] in "\\y" else 0
                a, = struct.unpack("<I", uc.mem_read(OUT, 4))
                log.append((path, rc, a and bytes(uc.mem_read(a, 256)), a and m.call("logfs_free_current_dir", LOG, a)))
            uc.mem_write(DIR, b"\\\0")
            m.dir = r.randrange(2)          # the main folder, or none
            log.append((m.call("logfs_get_current_dir", LOG, 0, OUT), m.text(OUT)))
    log += [(n, m.read_all(n, 7000)) for n in NAMES]
    for n, got in log[-len(NAMES):]:
        check(f"at the end: read {n}", got[0], files.get(n))
    log.append(m.call("logfs_unmount", LOG))
    for dev in (PART, LOG, NAND):
        log.append((m.driver(dev, "close"), m.driver(dev, "check")))
        m.data[dev] = 0
        log.append((m.driver(dev, "close"), m.driver(dev, "check")))
    return log, wrong


def parse(data, block, blocks):
    """{name: contents} of the LOGFS in `data`. Simple, for intact ones."""
    parts, names, last = {}, {}, {}
    for a in range(0, blocks * block, block):
        if data[a + 4:a + 12] == b"LOGGING\0":
            file, part = struct.unpack_from("<2I", data, a + 12)
            pages = [data[p:p + PAGE] for p in range(a + PAGE, a + block, PAGE)]
            if part == 63:
                names[file] = data[a + 24:a + 280].split(b"\0")[0].decode("latin1")
                last[file] = [p for p in pages if p[0] != 0xFF]
            else:
                parts[file, part] = b"".join(p for p in pages if p != b"\xFF" * PAGE)
    out = {}
    for file, name in names.items():
        end = b""
        if last[file]:
            p = last[file][-1]
            end = p[1:] if p[0] == 0x80 else p[2:2 + int.from_bytes(p[:2], "big")]
        out[name] = b"".join(d for (f, _), d in sorted(parts.items()) if f == file) + end
    return out


def read_dump(path=DUMP):
    """the blocks of LOGFS in the dump of a flash, without the spare bytes of each page; None if there is no dump"""
    if not path.exists():
        return None
    with open(path, "rb") as f:
        f.seek(DUMP_FIRST * DUMP_BLOCK_PAGES * DUMP_PAGE)
        raw = f.read(DUMP_BLOCKS * DUMP_BLOCK_PAGES * DUMP_PAGE)
    return b"".join(raw[a:a + PAGE] for a in range(0, len(raw), DUMP_PAGE))


def work_dump(m, data):
    """use the LOGFS of a real flash"""
    files = parse(data, DUMP_BLOCK_PAGES * PAGE, DUMP_BLOCKS)
    log = m.start(Flash(DUMP_BLOCKS, DUMP_BLOCK_PAGES, data=data), {LOG: (0, DUMP_BLOCKS)}, (0x8000, 0x8000))
    log += [m.call("logfs_mount", LOG), m.space(), m.find("*")]
    wrong = None
    extra = [bytes([65 + i]) * (3000 if len(d) % PAGE else PAGE) for i, d in enumerate(files.values())]     # see Flash.lost
    if not files or sorted((f[0], f[4]) for f in log[-1][0]) != sorted((n, len(d)) for n, d in files.items()):
        wrong = "real flash: wrong list of files"
    for n, d in files.items():
        got = m.read_all(n, 30000)
        log.append(got)
        if got[0] != d:
            wrong = wrong or "real flash: wrong contents of a file"
    for i, n in enumerate(files):           # add to each, then look at them after a restart
        fd = m.call("logfs_open", LOG, m.put(n), 3)
        m.uc.mem_write(IN, bytes([65 + i]) * 3000)
        log += [fd, m.call("logfs_write", fd, IN, 3000), m.call("logfs_close", fd)]
    log += [m.call("logfs_unmount", LOG), m.call("logfs_mount", LOG)]
    for i, (n, d) in enumerate(files.items()):
        got = m.read_all(n, 30000)
        log.append(got)
        if got[0] != d + extra[i]:
            wrong = wrong or "real flash: wrong contents after a write"
    return log, wrong


def difference(x, y):
    """where two results differ first"""
    if isinstance(x, (list, tuple)) and isinstance(y, (list, tuple)):
        for i, (p, q) in enumerate(zip(x, y)):
            if p != q:
                return f"[{i}]" + difference(p, q)
        return f" has {len(x)} and {len(y)} entries"
    return f" {x!r:.60} and {y!r:.60}"


def test(t, part, parts):
    """Every `parts`-th run. ({name: error}, runs, whether the real flash was used)"""
    machines = LogMachine(t, False), LogMachine(t, True)
    bad, runs = {}, 0
    jobs = [(f"run {s}", lambda m, s=s: work(m, s)) for s in range(part, RUNS, parts)]
    data = read_dump() if part == 0 else None
    if data:
        jobs.append(("real flash", lambda m: work_dump(m, data)))
    for what, job in jobs:
        res = []
        for m in machines:
            m.area = 3, 18
            try:
                log, wrong = job(m)
            except UcError as e:
                log, wrong = [f"crash: {e}"], None if what.startswith("run") and int(what[4:]) % 6 == 5 else f"{what}: crash, {e}"
            res.append((log, m.end(), wrong))
        runs += 1
        x, y = res
        if x[:2] != y[:2]:
            bad.setdefault("logfs_mount", f"{what}: results differ at {difference(x[:2], y[:2])}")
        if x[2]:
            bad.setdefault("logfs_read", x[2])
    return bad, runs, bool(data)
