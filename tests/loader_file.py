"""The core of Nucleus FILE on real FAT disks, used by tests/loadertest.py.

The FAT code of the boot loader is not written in C yet, but it only reaches the core through its functions. So both sides run the FAT
code of the image, once on the core in the image and once on ours: in the second machine every function of the core jumps to our build.
Replaced are only the kernel (semaphores, events, memory, tasks) and the driver of the disk, which keeps its sectors in Python. The FAT
code allows only one drive, so drive B has a tiny file system in Python with one file. It also shows what the core passes on.

Both sides get the same random work from several tasks on FAT12, FAT16 and FAT32 disks made here. Results, calls of the driver and of
the kernel, the tables of the core, memory that is still allocated and the disks must be the same. The files also have to hold what was
written, as read by a small FAT reader in Python. In some runs the driver fails now and then; those are only compared.
"""
import random, struct
from unicorn import UcError, UC_HOOK_CODE
from unicorn import arm_const as A
from loader_zlib import Machine, HEAP, IN, OUT, TEXT, NAME, ENTRY

CORE = 0x11221004, 0x11224E1C               # where the core is in the image
CODE_END = 0x1127E638
FAT_REGISTER = 0x11229310
CALLED = """NU_Open NU_Close NU_Read NU_Write NU_Seek NU_Truncate NU_Flush NU_Delete NU_Rename NU_Open_Disk NU_Close_Disk NU_Disk_Abort
    NU_Set_Default_Drive NU_Get_Default_Drive NU_Set_Current_Dir NU_Current_Dir NU_Make_Dir NU_Remove_Dir NU_Get_First NU_Get_Next NU_Done
    NU_Utime NU_FreeSpace NU_Become_File_User NU_Release_File_User NU_Check_File_User NU_Register_File_System NU_Unregister_File_System
    NU_Create_File_Device NU_Remove_File_Device NU_Mount_File_System NU_Unmount_File_System FILE_Core_Init FILE_Write_String
    FILE_Entry_Get_Drive FILE_Dev_Get_Flags FILE_Dev_Set_Flags FILE_User_Get_Error FILE_User_Set_Error FILE_Dev_Find
    FILE_Dev_Get_Name""".split()
DRIVER, ARG, PATH2, BAD_OPS = TEXT + 0x1000, TEXT + 0x1100, TEXT + 0x1200, TEXT + 0x1400
HOOKS = TEXT + 0x1600                       # code of the driver
TABLES = {"g_file_systems": 10 * 136, "g_file_mounts": 20 * 40, "g_file_devs": 40 * 44, "g_file_dev_data": 40 * 36, "g_file_table": 10 * 16,
          "g_file_user_of_task": 128, "g_file_tasks": 256}
OPS = TEXT + 0x1700                         # functions of the file system in Python, and their code
FS_CALLS = """init mount unmount disk_abort open read write seek close remove utime set_attributes get_attributes truncate flush make_dir
    remove_dir rename find_first find_next find_done format get_format_info freespace make_current_dir free_current_dir get_current_dir
    release reclaim""".split()
PATHS = {"open": 1, "remove": 0, "make_dir": 0, "remove_dir": 0, "rename": 0, "find_first": 1, "make_current_dir": 1}    # which parameter is a path
COUNTS = {"init": 0, "mount": 2, "open": 4, "read": 3, "write": 3, "seek": 3, "utime": 4, "set_attributes": 1, "get_attributes": 2, "truncate": 2,
          "rename": 2, "find_first": 2, "format": 2, "freespace": 4, "make_current_dir": 3, "free_current_dir": 2, "get_current_dir": 3}
SECTOR, RUNS, STEPS = 512, 60, 90
FOUND_NOTHING, KEEP = -3024, 0xFFFF
MODE = 0x180                                # may be read and written
O_RDWR, O_APPEND, O_CREAT, O_TRUNC, O_EXCL = 2, 8, 0x100, 0x200, 0x400


# ---- FAT in Python -------------------------------------------------------------------------------------------------
class Disk:
    """sectors of a disk; the ones that were never written are zero"""
    def __init__(self, count):
        self.count, self.sectors = count, {}

    def read(self, first, n):
        return b"".join(self.sectors.get(s, bytes(SECTOR)) for s in range(first, first + n))

    def write(self, first, data):
        for i in range(0, len(data), SECTOR):
            self.sectors[first + i // SECTOR] = bytes(data[i:i + SECTOR]).ljust(SECTOR, b"\0")


def short_name(name, taken):
    """(8.3 name, whether the real name needs its own entries)"""
    stem, _, ext = name.rpartition(".") if "." in name else (name, "", "")
    if len(stem) <= 8 and len(ext) <= 3 and name == name.upper() and " " not in name and "." not in stem:
        return stem.ljust(8).encode() + ext.ljust(3).encode(), False
    clean = lambda s: "".join(c for c in s.upper() if c.isalnum() or c in "_-")
    for i in range(1, 100):
        s = (clean(stem)[:6] + f"~{i}").ljust(8).encode() + clean(ext)[:3].ljust(3).encode()
        if s not in taken:
            return s, True


def dir_entries(name, short, long, attr, first, size):
    out = b""
    if long:
        check = 0
        for c in short:
            check = ((check & 1) << 7) + (check >> 1) + c & 0xFF
        u = name.encode("utf-16-le") + b"\0\0"
        u = u.ljust((len(name) + 12) // 13 * 26, b"\xFF")[:(len(name) + 12) // 13 * 26]
        n = len(u) // 26
        for i in reversed(range(n)):
            p = u[26 * i:26 * i + 26]
            out += bytes([i + 1 | (0x40 if i == n - 1 else 0)]) + p[:10] + b"\x0F\0" + bytes([check]) + p[10:22] + b"\0\0" + p[22:]
    return out + short + struct.pack("<3B7HI", attr, 0, 0, 0x6000, 0x3C21, 0x3C21, first >> 16, 0x6000, 0x3C21, first & 0xFFFF, size)


def make_fat(bits, tree):
    """a disk with the files and folders of `tree`: {name: bytes or another tree}"""
    sectors, per, reserved, root = {12: (1440, 2, 1, 112), 16: (9000, 2, 1, 512), 32: (67200, 1, 32, 0)}[bits]
    fat = (sectors // per * bits // 8 + SECTOR) // SECTOR
    first = reserved + 2 * fat + root * 32 // SECTOR
    d = Disk(sectors)
    table, media = [0xF8 | (1 << bits) - 256, (1 << bits) - 1], 0xF8

    def put(data):
        """write clusters, return the number of the first"""
        if not data:
            return 0
        n = -(-len(data) // (per * SECTOR))
        c = len(table)
        table.extend(range(c + 1, c + n))
        table.append((1 << bits) - 1)
        d.write(first + (c - 2) * per, data.ljust(n * per * SECTOR, b"\0"))
        return c

    def folder(tree, parent, main):
        own = 0
        if not main or bits == 32:
            own = put(bytes(per * SECTOR * 4))      # room for more entries
        raw, taken = b"" if main else b"".join(dir_entries("", n.ljust(11), False, 16, c, 0) for n, c in ((b".", own), (b"..", parent))), set()
        for name, what in tree.items():
            short, long = short_name(name, taken)
            taken.add(short)
            if isinstance(what, dict):
                raw += dir_entries(name, short, long, 16, folder(what, 0 if main else own, False), 0)
            else:
                raw += dir_entries(name, short, long, 32, put(what), len(what))
        d.write(first + (own - 2) * per if own else first - root * 32 // SECTOR, raw)
        return own

    main = folder(tree, 0, True)
    boot = b"\xEB\x3C\x90MSDOS5.0" + struct.pack("<HBHBHHBHHHII", SECTOR, per, reserved, 2, root, sectors if sectors < 65536 else 0, media,
                                                0 if bits == 32 else fat, 63, 255, 0, 0 if sectors < 65536 else sectors)
    tail = b"\x80\0\x29" + struct.pack("<I", 0x12345678) + b"NO NAME    " + f"FAT{bits}   ".encode()
    if bits == 32:
        boot += struct.pack("<IHHIHH12x", fat, 0, 0, main, 1, 6)
        d.write(1, (b"RRaA" + bytes(480) + b"rrAa" + struct.pack("<II", 0xFFFFFFFF, len(table))).ljust(508, b"\0") + b"\0\0\x55\xAA")
    for s in (0, 6) if bits == 32 else (0,):    # FAT32 has a copy
        d.write(s, (boot + tail).ljust(510, b"\0") + b"\x55\xAA")
    if bits == 12:
        v = sum(x << 12 * i for i, x in enumerate(table))
        raw = v.to_bytes(len(table) * 3 // 2 + 1, "little")
    else:
        raw = struct.pack(f"<{len(table)}{'H' if bits == 16 else 'I'}", *(x & 0x0FFFFFFF for x in table))
    for i in range(2):
        d.write(reserved + i * fat, raw)
    return d


def read_fat(d):
    """{path: contents, None for a folder}; raises ValueError if the disk is damaged"""
    b = d.read(0, 1)
    _, per, reserved, _, root, small, _, fat16 = struct.unpack_from("<HBHBHHBH", b, 11)
    fat = fat16 or struct.unpack_from("<I", b, 36)[0]
    first = reserved + 2 * fat + root * 32 // SECTOR
    count = ((small or struct.unpack_from("<I", b, 32)[0]) - first) // per
    bits = 12 if count < 4085 else 16 if count < 65525 else 32
    raw = d.read(reserved, fat)
    if raw != d.read(reserved + fat, fat):
        raise ValueError("the two FATs differ")
    used = set()

    def chain(c):
        out = []
        while 2 <= c < count + 2:
            if c in used:
                raise ValueError(f"cluster {c} is used twice")
            used.add(c)
            out.append(d.read(first + (c - 2) * per, per))
            c = struct.unpack_from("<H", raw, c * 3 // 2)[0] >> 4 * (c & 1) & 0xFFF if bits == 12 else \
                struct.unpack_from("<H", raw, 2 * c)[0] if bits == 16 else struct.unpack_from("<I", raw, 4 * c)[0] & 0x0FFFFFFF
        return b"".join(out)

    files = {}

    def folder(data, path, depth=0):
        long = ""
        for i in range(0, len(data), 32):
            e = data[i:i + 32]
            if e[0] == 0 or depth > 8:
                break
            if e[0] == 0xE5:
                long = ""
            elif e[11] == 15:
                long = (e[1:11] + e[14:26] + e[28:32]).decode("utf-16-le", "replace").split("\0")[0] + long
            elif e[0] != 0x2E and not e[11] & 8:
                name = long or e[:8].decode("latin1").rstrip() + ("." + e[8:11].decode("latin1").rstrip()).rstrip(".")
                long, size = "", struct.unpack_from("<I", e, 28)[0]
                got = chain(struct.unpack_from("<H", e, 26)[0] | (struct.unpack_from("<H", e, 20)[0] << 16 if bits == 32 else 0))
                if e[11] & 16:
                    files[path + name] = None
                    folder(got, path + name + "\\", depth + 1)
                elif size > len(got):
                    raise ValueError(f"{name} is longer than its clusters")
                else:
                    files[path + name] = got[:size]

    folder(chain(struct.unpack_from("<I", b, 44)[0]) if bits == 32 else d.read(first - root * 32 // SECTOR, root * 32 // SECTOR), "")
    return files


# ---- the boot loader -----------------------------------------------------------------------------------------------
class FileMachine(Machine):
    def __init__(self, t, elf):
        super().__init__(t, elf)
        uc = self.uc
        self.at.update({n: t.elf_funcs[n][0] if elf else t.addrs[n] for n in CALLED}, fat_register=FAT_REGISTER)
        for name in ("SMC_Create_Semaphore", "SMC_Obtain_Semaphore", "SMC_Release_Semaphore", "EVC_Create_Event_Group", "EVC_Set_Events",
                     "EVC_Retrieve_Events", "DMC_Allocate_Memory", "DMC_Deallocate_Memory", "TCC_Current_Task_Pointer", "TCS_Change_Preemption",
                     "PMC_Create_Partition_Pool", "PMC_Allocate_Partition", "PMC_Deallocate_Partition"):
            for a in self.places(name):
                uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))              # bx lr
                uc.hook_add(UC_HOOK_CODE, getattr(self, name), None, a, a)
        for i, name in enumerate(("dev_open", "dev_close", "dev_io", "dev_ioctl", "dev_check")):
            a = HOOKS + 4 * i
            uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))
            uc.mem_write(DRIVER + 4 * i, struct.pack("<I", a))
            uc.hook_add(UC_HOOK_CODE, getattr(self, name), None, a, a)
        for i, name in enumerate(FS_CALLS):
            a = OPS + 0x100 + 4 * i
            uc.mem_write(a, struct.pack("<I", 0xE12FFF1E))
            uc.mem_write(OPS + 4 * i, struct.pack("<I", a))
            uc.hook_add(UC_HOOK_CODE, self.fs_call, name, a, a)
        uc.mem_map(0, 0x1000)               # the boot ROM: FILE_Dev_Find reads through null pointers
        self.ours = 0
        for name, a in t.addrs.items() if elf else ():
            if CORE[0] <= a < CORE[1] and name in t.elf_funcs and name != "FILE_Open":      # that one is only a branch
                uc.mem_write(a, struct.pack("<2I", 0xE51FF004, t.elf_funcs[name][0]))       # ldr pc, [pc, #-4]
                self.ours += 1
        self.fresh = bytes(t.ram[CODE_END - t.base:])

    # the kernel
    def SMC_Create_Semaphore(self, *_):
        sem, name, count, kind = self.regs()
        self.sems[sem] = count
        self.log.append(("semaphore", self.text(name), count, kind))
        self.answer(0, 0)

    def SMC_Obtain_Semaphore(self, uc, *_):
        sem, wait = self.regs(2)
        self.locks.append((sem, wait))
        if self.sems.get(sem, 0) <= 0:
            self.log.append(("waits forever", sem))
            uc.emu_stop()
            return
        self.sems[sem] -= 1
        self.answer(0, 0)

    def SMC_Release_Semaphore(self, *_):
        sem = self.regs(1)[0]
        self.locks.append(-sem)
        self.sems[sem] = self.sems.get(sem, 0) + 1
        self.answer(0, 0)

    def EVC_Create_Event_Group(self, *_):
        self.log.append(("events", self.text(self.regs(2)[1])))
        self.answer(0, 0)

    def EVC_Set_Events(self, *_):
        self.log.append(("set events", *self.regs(3)))
        self.answer(0, 0)

    def EVC_Retrieve_Events(self, *_):
        self.answer(self.regs()[3], self.regs(2)[1])

    def DMC_Allocate_Memory(self, *_):
        _, out, n = self.regs(3)
        self.allocs += 1
        if self.fail_alloc and self.allocs % self.fail_alloc == 0:
            return self.answer(0, 0, -32 & 0xFFFFFFFF)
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

    def DMC_Deallocate_Memory(self, *_):
        a = self.regs(1)[0]
        if a in self.blocks:
            self.unused.setdefault(self.blocks.pop(a), []).append(a)
            return self.answer(0, 0)
        self.log.append(("freed twice or never allocated", a))
        self.answer(0, 0, -11 & 0xFFFFFFFF)

    def PMC_Create_Partition_Pool(self, uc, *_):
        pool = self.regs(1)[0]
        self.pools[pool], = struct.unpack("<I", uc.mem_read(uc.reg_read(A.UC_ARM_REG_SP), 4))
        self.answer(0, 0)

    def PMC_Allocate_Partition(self, *_):
        pool, out = self.regs(2)
        self.answer(out, self.take(self.pools[pool]))

    PMC_Deallocate_Partition = DMC_Deallocate_Memory

    def TCC_Current_Task_Pointer(self, *_):
        self.answer(0, 0, self.task)

    def TCS_Change_Preemption(self, *_):
        self.answer(0, 0, 10)

    # the driver of the disk
    def dev_open(self, uc, *_):
        dev, name, params = self.regs(3)
        self.log.append(("open device", dev, self.text(name), params))
        if params in self.disks:
            self.devs[dev] = params
        self.answer(0, 0, 0 if params in self.disks else -5 & 0xFFFFFFFF)

    def dev_close(self, *_):
        self.log.append(("close device", self.regs(1)[0]))
        self.devs.pop(self.regs(1)[0], None)
        self.answer(0, 0)

    def dev_io(self, uc, *_):
        dev, sector, buf, count = self.regs()
        reading, = struct.unpack("<I", uc.mem_read(uc.reg_read(A.UC_ARM_REG_SP), 4))
        d = self.disks[self.devs[dev]]
        count &= 0xFFFF
        self.ios.append((dev, sector, count, reading))
        if sector + count > d.count or self.fail_io and len(self.ios) % self.fail_io == 0:
            return self.answer(0, 0, -7 & 0xFFFFFFFF)
        if reading:
            uc.mem_write(buf, d.read(sector, count))
        else:
            d.write(sector, bytes(uc.mem_read(buf, count * SECTOR)))
        self.answer(0, 0)

    def dev_ioctl(self, uc, *_):
        dev, cmd, arg = self.regs(3)
        self.ios.append((dev, "command", cmd))
        if cmd != 10:
            return self.answer(0, 0, -3051 & 0xFFFFFFFF)
        uc.mem_write(arg, struct.pack("<3I", SECTOR, self.disks[self.devs[dev]].count, 0))
        self.answer(0, 0)

    def dev_check(self, *_):
        self.answer(0, 0, 0 if self.devs.get(self.regs(1)[0]) else -3004 & 0xFFFFFFFF)

    # the file system in Python
    def fs_call(self, uc, a, size, name):
        args = self.regs(COUNTS.get(name, 1))
        path = self.text(args[PATHS[name]]) if name in PATHS else None
        self.log.append((name, args, path, self.text(args[1]) if name == "rename" else None))
        ret = 0
        if name in ("open", "find_first", "remove") and not path.upper().endswith((b"X.DAT", b"*")):
            ret = FOUND_NOTHING
        elif name == "open":
            self.fs_files.append(0)
            ret = len(self.fs_files) + 99
        elif name == "read" and args[0] >= 100:
            pos = self.fs_files[args[0] - 100]
            got = self.fs_data[pos:pos + args[2]]
            uc.mem_write(args[1], got)
            self.fs_files[args[0] - 100] += len(got)
            ret = len(got)
        elif name == "write":
            self.log.append(bytes(uc.mem_read(args[1], args[2])))
            ret = args[2]
        elif name == "seek":
            ret = args[1] + 1
        elif name == "find_first":
            uc.mem_write(args[0] + 13, b"X.DAT\0")
        elif name == "find_next":
            ret = FOUND_NOTHING
        elif name == "make_current_dir":
            uc.mem_write(args[2], struct.pack("<I", self.take(16)))
        elif name == "free_current_dir":
            self.blocks.pop(args[1], self.log.append(("current folder", args[1] in self.blocks)))
            self.fs_freed += 1
            ret = -5 if self.fs_fail and self.fs_freed % 3 == 0 else 0
        elif name == "get_current_dir":
            uc.mem_write(args[2], b"\\FOLDER\0")
        self.answer(0, 0, ret & 0xFFFFFFFF)

    def call(self, name, *args):
        """like Machine.call(), for up to 7 parameters"""
        uc = self.uc
        sp = TEXT + 0x7800
        uc.mem_write(sp, struct.pack("<4I", *[a & 0xFFFFFFFF for a in (*args[4:], 0, 0, 0, 0)[:4]]))
        for r, v in zip((A.UC_ARM_REG_R0, A.UC_ARM_REG_R1, A.UC_ARM_REG_R2, A.UC_ARM_REG_R3), args):
            uc.reg_write(r, v & 0xFFFFFFFF)
        uc.reg_write(A.UC_ARM_REG_SP, sp)
        uc.reg_write(A.UC_ARM_REG_LR, self.trap)
        uc.emu_start(self.at[name], self.trap, timeout=10_000_000)
        if uc.reg_read(A.UC_ARM_REG_PC) != self.trap:
            raise UcError(0)
        v = uc.reg_read(A.UC_ARM_REG_R0)
        return v - (1 << 32) if v >> 31 else v

    def put(self, name, where=NAME):
        self.uc.mem_write(where, name.encode("latin1") + b"\0")
        return where

    def start(self, disks):
        self.trap = TEXT + 0x7FF0
        self.heap, self.blocks, self.unused, self.log, self.locks, self.ios = HEAP, {}, {}, [], [], []
        self.sems, self.pools, self.devs, self.disks = {}, {}, {}, disks
        self.task, self.allocs, self.fail_alloc, self.fail_io = 0x70000000, 0, 0, 0
        self.fs_files, self.fs_data, self.fs_freed, self.fs_fail = [], b"", 0, False
        self.uc.mem_write(CODE_END, self.fresh)
        return [self.call("FILE_Core_Init", 0), self.call("FILE_Core_Init", 0x1000), self.call("fat_register", self.put("FAT"))]

    def end(self):
        """everything that is left"""
        free = [s for s, n in self.sems.items() if n != 1]
        v, uc = self.t.vars, self.uc
        return (self.log, self.locks, self.ios, {a: bytes(uc.mem_read(a, n)) for a, n in self.blocks.items()},
                {n: bytes(uc.mem_read(v[n], size)) for n, size in TABLES.items()}, [d.sectors for d in self.disks.values()], free)


# ---- the work ------------------------------------------------------------------------------------------------------
LONG = "a longer name, with spaces.text"
NAMES = ["A.TXT", "README.MD", LONG, "B", "DIR\\C.BIN", "DIR\\another long name.bin", "DIR\\SUB\\D"]


def work(m, seed):
    """One run. Returns (log, what is wrong or None)."""
    r, uc = random.Random(seed), m.uc
    bits, errors = (12, 16, 32)[seed % 3], seed % 4 == 3
    texts = [r.randbytes(n) for n in (0, 5, 700, 3000, 9000)]
    tree = {"A.TXT": texts[2], LONG: texts[4], "EMPTY": texts[0], "DIR": {"C.BIN": texts[3], "SUB": {"D": texts[1]}}}
    files = {"A.TXT": texts[2], LONG: texts[4], "EMPTY": texts[0], "DIR": None, "DIR\\C.BIN": texts[3], "DIR\\SUB": None, "DIR\\SUB\\D": texts[1]}
    other = {"X.DAT": texts[3]}
    disks = {1: make_fat(bits, tree), 2: Disk(100)}
    log, wrong = m.start(disks), None
    m.fs_data, m.fs_fail = texts[3], errors

    def check(what, got, want):
        nonlocal wrong
        if not errors and got != want and not wrong:
            wrong = f"run {seed}, {what}: " + (f"{len(got)} bytes, not {len(want)}" if isinstance(got, bytes) and isinstance(want, bytes)
                                               and len(got) != len(want) else f"{got!r:.120} and not {want!r:.120}")

    def do(name, *args):
        v = m.call(name, *args)
        log.append((name, v))
        return v

    fat = m.t.vars["g_file_systems"]
    fs = bytes(uc.mem_read(fat, 8)).split(b"\0")[0].decode("latin1")
    check("start", log, [-3002, 0, 0])
    # devices and systems, also wrong ones
    uc.mem_write(BAD_OPS, bytes(uc.mem_read(fat + 20, 116)))
    check("system exists", do("NU_Register_File_System", m.put(fs), BAD_OPS), -3045)
    if seed % 5 == 0:
        do("NU_Register_File_System", 0, BAD_OPS)
        do("NU_Register_File_System", m.put("SECOND"), 0)
        for i in range(12):                                     # fill the table
            do("NU_Register_File_System", m.put(f"FS{i}"), BAD_OPS)
        for i in (3, 11, 3):
            do("NU_Unregister_File_System", m.put(f"FS{i}"))
        k = r.randrange(27) * 4
        k += 8 * (k >= 108)
        uc.mem_write(BAD_OPS + k, bytes(4))                     # a function is missing
        do("NU_Register_File_System", m.put("BAD"), BAD_OPS)
        for n in ("FS0", "BAD", "nothing"):
            do("NU_Unregister_File_System", m.put(n))
        do("NU_Unregister_File_System", 0)
    check("register", do("NU_Register_File_System", m.put("MINE"), OPS), 0)
    check("create", do("NU_Create_File_Device", m.put("disk"), DRIVER, 1), 0)
    check("create again", do("NU_Create_File_Device", m.put("disk"), DRIVER, 1), -3040)
    check("create second", do("NU_Create_File_Device", m.put("usb"), DRIVER, 2), 0)
    check("driver does not open", do("NU_Create_File_Device", m.put("bad"), DRIVER, 9), -5)
    for a, b in ((0, DRIVER), (m.put("bad"), 0)):
        do("NU_Create_File_Device", a, b, 1)
    k = 4 * r.randrange(5)
    uc.mem_write(ARG, bytes(uc.mem_read(DRIVER, 20)))
    uc.mem_write(ARG + k, bytes(4))
    check("driver without a function", do("NU_Create_File_Device", m.put("bad"), ARG, 1), -3002)
    if seed % 5 == 1:
        for i in range(40):                                     # fill the table
            do("NU_Create_File_Device", m.put(f"d{i}"), DRIVER, 2)
        for i in range(40):
            do("NU_Remove_File_Device", m.put(f"d{i}"))
    check("not a file user", do("NU_Check_File_User"), -3000)
    do("NU_Open", m.put("A:\\A.TXT"), 0, MODE)
    tasks = [0x70000000, 0x70001000, 0x70002000]
    for m.task in tasks[:2]:
        check("become", do("NU_Become_File_User"), 0)
    m.task = tasks[0]

    def mount(drive="A", dev="disk", system=None):
        m.put(drive, PATH2), m.put(dev, ARG)
        return do("NU_Mount_File_System", m.put(system or fs), PATH2, ARG, 0)

    check("mount", mount(), 0)
    check("mount again", mount(), -3043)
    check("mount second", mount("b", "usb", "MINE"), 0)
    check("create third", do("NU_Create_File_Device", m.put("third"), DRIVER, 2), 0)
    check("only one FAT drive", mount("C", "third"), -51)
    for d, dev, s in (("C", "none", None), ("C", "third", "none"), ("CC", "third", "MINE"), ("7", "third", "MINE")):
        check("wrong mount", mount(d, dev, s) < 0, True)
    check("remove third", do("NU_Remove_File_Device", m.put("third")), 0)
    if errors:                                                  # the original frees the current folders of drive A then
        mount("C", "disk")
    check("still mounted", do("NU_Unregister_File_System", m.put(fs)), -3037)
    check("still used", do("NU_Remove_File_Device", m.put("usb")) != 0, True)
    for m.task in tasks[:2]:
        check("open disk", do("NU_Open_Disk", m.put("A:")), 0)
        check("open disk", do("NU_Open_Disk", m.put("b:")), 0)
        check("open disk again", do("NU_Open_Disk", m.put("B:")), -51)
        check("default drive", do("NU_Set_Default_Drive", 0), 0)
    if errors:
        m.fail_io, m.fail_alloc = r.choice((0, 7, 31, 90)), r.choice((0, 0, 5, 17))
    stuck = 0                                                   # entries of the file table that are lost
    here = {tasks[0]: "", tasks[1]: ""}                         # current folders

    def full(name):
        """a path to a file, in one of the ways there are"""
        cur = here[m.task]
        ways = ["A:\\" + name, "\\" + name]
        if name.startswith(cur):
            ways += [name[len(cur):], "A:" + name[len(cur):]]
        return r.choice(ways)

    def parent(name):
        return "\\" not in name or name.rpartition("\\")[0] in files

    def read_all(path, piece):
        fd, got = do("NU_Open", m.put(path), 0, MODE), b""
        for _ in range(400) if fd >= 0 else ():
            k = m.call("NU_Read", fd, OUT, piece)
            got += bytes(uc.mem_read(OUT, k)) if 0 < k <= piece else b""
            if k <= 0:
                break
        log.append(got)
        return (got, do("NU_Close", fd)) if fd >= 0 else (None, fd)

    def find(pattern):
        out, rc = [], do("NU_Get_First", ENTRY, m.put(pattern))
        ok = rc == 0
        while rc == 0 and len(out) < 40:
            e = bytes(uc.mem_read(ENTRY, 0x134))
            out.append((e[13:269].split(b"\0")[0].decode("latin1"), e[0x10D], e[0x10E:0x124]))
            if len(out) == 1:
                do("FILE_Entry_Get_Drive", ENTRY, ARG)
            rc = m.call("NU_Get_Next", ENTRY)
        log.append((pattern, out, rc))
        if ok:
            do("NU_Done", ENTRY)
        return out

    ops = ("write",) * 8 + ("read",) * 5 + ("seek",) * 3 + ("delete", "delete", "rename", "rename", "mkdir", "mkdir", "rmdir", "cd", "cd", "find", "find",
                                                       "task", "space", "time", "odd", "mount", "drive", "user", "flags", "many", "truncate")
    for step in range(STEPS):
        op, name = r.choice(ops), r.choice(NAMES)
        what = f"step {step}: {op} {name}"
        if op == "write":
            flags = r.choice((O_RDWR | O_CREAT, O_RDWR | O_CREAT | O_APPEND, O_RDWR | O_CREAT | O_TRUNC, O_RDWR, O_RDWR | O_CREAT | O_EXCL))
            old = files.get(name)
            fd = do("NU_Open", m.put(full(name)), flags, MODE)
            can = parent(name) and not (flags & O_EXCL and old is not None) and (old is not None or bool(flags & O_CREAT))
            check(what, fd >= 0, can)
            if fd < 0:
                continue
            new = bytearray(b"" if flags & O_TRUNC else old or b"")
            pos = len(new) if flags & O_APPEND else 0
            for _ in range(r.choice((1, 1, 2, 4))):
                p = r.randbytes(r.choice((0, 1, r.randrange(600), 512, 1024, r.randrange(5000))))
                uc.mem_write(IN, p + b"\0")
                check(what, do("NU_Write", fd, IN, len(p)), len(p))
                new[pos:pos + len(p)] = p
                pos += len(p)
            if r.random() < 0.3:
                uc.mem_write(IN, b"some text\0")
                do("FILE_Write_String", fd, IN)
                new[pos:pos + 9] = b"some text"
            if r.random() < 0.3:
                check(what, do("NU_Flush", fd), 0)
            check(what, do("NU_Close", fd), 0)
            check(what + ", closed twice", do("NU_Close", fd) < 0, True)
            files[name] = bytes(new)
        elif op == "read":
            check(what, read_all(full(name), r.choice((100, 512, 2000, 20000)))[0], files.get(name))
            check("read B", read_all("B:\\X.DAT", 4096)[0], other["X.DAT"])
        elif op == "seek":
            d, fd = files.get(name) or b"", do("NU_Open", m.put(full(name)), 0, MODE)
            for _ in range(5) if fd >= 0 else ():
                to, whence = r.randrange(len(d) + 1), r.randrange(3)
                now = do("NU_Seek", fd, 0, 1)
                check(what, do("NU_Seek", fd, to - (0, now, len(d))[whence], whence), to)
                k = do("NU_Read", fd, OUT, 300)
                check(what, bytes(uc.mem_read(OUT, max(0, min(k, 300)))), d[to:to + 300])
            if fd >= 0:
                do("NU_Seek", fd, -5, 0), do("NU_Seek", fd, 0, 9), do("NU_Write", fd, IN, 5), do("NU_Close", fd)
        elif op == "truncate" and files.get(name):
            fd, n = do("NU_Open", m.put(full(name)), O_RDWR, MODE), r.randrange(len(files[name]))
            check(what, (do("NU_Truncate", fd, n), do("NU_Close", fd)), (0, 0))
            files[name] = files[name][:n]
        elif op == "delete":
            check(what, do("NU_Delete", m.put(full(name))) == 0, files.pop(name, None) is not None)
        elif op == "rename":
            new = r.choice(NAMES)
            if name.rpartition("\\")[0] != new.rpartition("\\")[0]:
                continue
            a, b = full(name), "A:\\" + new
            rc = do("NU_Rename", m.put(a), m.put(b, PATH2))
            check(what + f" to {new}", rc == 0, files.get(name) is not None and new not in files)
            if rc == 0 and name in files:
                files[new] = files.pop(name)
        elif op in ("mkdir", "rmdir"):
            name = r.choice(("DIR", "DIR\\SUB", "NEW", "DIR\\a new folder"))
            if op == "mkdir":
                check(what, do("NU_Make_Dir", m.put(full(name))) == 0, parent(name) and name not in files)
                if parent(name):
                    files.setdefault(name, None)
            elif name + "\\" not in here.values():
                empty = name in files and not any(f.startswith(name + "\\") for f in files)
                check(what, do("NU_Remove_Dir", m.put(full(name))) == 0, empty)
                if empty:
                    del files[name]
        elif op == "cd":
            name = r.choice(("", "DIR", "DIR\\SUB", "NEW", "nothing"))
            rc = do("NU_Set_Current_Dir", m.put("A:\\" + name))
            check(what + name, rc == 0, name in files or not name)
            if rc == 0:
                here[m.task] = name + "\\" if name else ""
            do("NU_Current_Dir", m.put(r.choice(("A", "A:", "b", "Q"))), OUT)
            log.append(m.text(OUT))
        elif op == "find":
            folder = r.choice(("", "DIR\\", "DIR\\SUB\\"))
            for p in ("*", "*.TXT", "A*"):
                got = find("A:\\" + folder + p)
                if p == "*" and (not folder or folder[:-1] in files):
                    want = [n[len(folder):] for n in files if n.startswith(folder) and "\\" not in n[len(folder):]]
                    check(what + " " + folder, sorted(g[0] for g in got if g[0][:1] != "."), sorted(want))
            find("B:*")
        elif op == "task":
            m.task = r.choice(tasks[:2])
        elif op == "space":
            uc.mem_write(ARG, b"\xEE" * 16)
            do("NU_FreeSpace", m.put(r.choice(("A:", "B:", "", "Q:"))), ARG, ARG + 4, ARG + 8, ARG + 12)
            log.append(bytes(uc.mem_read(ARG, 16)))
        elif op == "time" and files.get(name) is not None:
            uc.mem_write(ENTRY, bytes(0x134))
            if do("NU_Get_First", ENTRY, m.put("A:\\" + name)) == 0:
                day = lambda: r.choice((KEEP, KEEP, 0x5921, 0x5A3F, r.getrandbits(16), 0x5820))
                time = lambda: r.choice((KEEP, KEEP, 0x6000, 0xBF7D, r.getrandbits(16), 0x781E))
                for _ in range(4):
                    v = day(), time(), day(), time(), day(), time()
                    good = all(d == KEEP or d & 31 and 1 <= d >> 5 & 15 <= 12 for d in v[::2]) and \
                        all(t == KEEP or t & 31 < 30 and t >> 5 & 63 < 60 and t >> 11 < 24 for t in v[1::2])
                    check(what + f" {v}", do("NU_Utime", ENTRY, *v) == 0, good)
                do("NU_Done", ENTRY)
                do("NU_Done", ENTRY)
        elif op == "odd":
            do("NU_Open", 0, 0, 0), do("NU_Open", m.put("Q:\\A"), 0, 0), do("NU_Delete", 0), do("NU_Rename", m.put("A:\\A.TXT"), 0)
            do("NU_Rename", m.put("A:\\A.TXT"), m.put("B:\\A.TXT", PATH2))
            fd = do("NU_Open", m.put("A:\\A.TXT"), r.choice((0, 3, O_APPEND, O_EXCL, O_TRUNC, 0x1000)), r.choice((0, 0x80, 0x100, 7)))
            do("NU_Close", fd)
            for fd in (-1, 9, 10, 77):
                do("NU_Read", fd, OUT, 1), do("NU_Write", fd, OUT, 1), do("NU_Seek", fd, 0, 0), do("NU_Flush", fd), do("NU_Truncate", fd, 0)
            do("NU_Get_First", 0, NAME), do("NU_Get_Next", 0), do("NU_Done", 0), do("NU_Utime", 0, *[KEEP] * 6)
            do("FILE_User_Set_Error", -7), do("FILE_User_Get_Error")
            uc.mem_write(ARG, bytes(8))
            do("FILE_Dev_Find", m.put(r.choice(("usb", "disk", "none"))), ARG), do("FILE_Dev_Get_Name", r.randrange(4), ARG)
            log.append(bytes(uc.mem_read(ARG, 8)))
        elif op == "mount":                                     # with an open file and a search, which then are of no use
            fd, first = do("NU_Open", m.put("B:\\X.DAT"), 0, MODE), do("NU_Get_First", ENTRY, m.put("B:\\*"))
            if r.random() < 0.3:
                do("NU_Disk_Abort", m.put("B:"))
                check("file after abort", do("NU_Read", fd, OUT, 10) < 0, True)
                check("search after abort", do("NU_Get_Next", ENTRY) < 0, True)
                old = do("NU_Open", m.put("B:\\X.DAT"), 0, MODE)  # the drive still works, but what is opened now has no number
                do("NU_Read", old, OUT, 10), do("NU_Close", old)
                stuck = 0
            else:
                stuck += fd >= 0                                # a bug of the original: such a file can never be closed
            check("unmount", do("NU_Unmount_File_System", m.put("B")), 0)
            check("unmount again", do("NU_Unmount_File_System", m.put("B")) != 0, True)
            do("NU_Open", m.put("B:\\X.DAT"), 0, MODE)
            check("mount", mount("B", "usb", "MINE"), 0)
            check("old file", fd < 0 or do("NU_Read", fd, OUT, 10) < 0, True)
            do("NU_Close", fd), do("NU_Get_Next", ENTRY), do("NU_Done", ENTRY)
            old = m.task
            for m.task in tasks[:2]:
                do("NU_Open_Disk", m.put("B:"))
            m.task = old
        elif op == "drive":
            do("NU_Set_Default_Drive", r.choice((1, 5, 8, 30, -1, -32))), do("NU_Get_Default_Drive"), do("NU_Set_Default_Drive", 0), do("NU_Get_Default_Drive")
        elif op == "user":
            old, m.task = m.task, tasks[2]
            do("NU_Open", m.put("A:\\A.TXT"), 0, MODE), do("NU_Become_File_User"), do("NU_Become_File_User")
            do("NU_Open", m.put("A.TXT"), 0, MODE), do("NU_Get_Default_Drive"), do("NU_Open_Disk", m.put("A:")), do("NU_Release_File_User")
            do("NU_Close_Disk", m.put("A:")), do("NU_Release_File_User"), do("NU_Release_File_User"), do("NU_Check_File_User")
            m.task = old
        elif op == "flags":
            uc.mem_write(ARG, b"\xEE" * 4)
            do("FILE_Dev_Get_Flags", m.put("usb"), ARG), do("FILE_Dev_Set_Flags", NAME, 3), do("FILE_Dev_Get_Flags", NAME, ARG)
            log.append(bytes(uc.mem_read(ARG, 4)))
            log.append(errors and mount("D", "usb", "MINE")), do("FILE_Dev_Set_Flags", m.put("usb"), 1), do("FILE_Dev_Get_Flags", m.put("no"), ARG)
        elif op == "many":                                      # more files than the table can hold
            fds = [do("NU_Open", m.put("B:\\X.DAT"), 0, MODE) for _ in range(12)]
            check("open files", sum(f >= 0 for f in fds), 10 - stuck)
            for f in fds:
                do("NU_Close", f)
    m.fail_io = m.fail_alloc = 0
    m.task = tasks[0]
    for n in NAMES:
        check(f"at the end: read {n}", read_all("A:\\" + n, 20000)[0], files.get(n))
    for m.task in tasks[:2]:
        do("NU_Release_File_User"), do("NU_Close_Disk", m.put("A:")), do("NU_Close_Disk", m.put("B:"))
    do("NU_Unmount_File_System", m.put("A")), do("NU_Unmount_File_System", m.put("b"))
    for m.task in tasks[:2]:
        do("NU_Release_File_User")
    for n in ("disk", "usb", "none"):
        do("NU_Remove_File_Device", m.put(n))
    do("NU_Unregister_File_System", m.put(fs)), do("NU_Unregister_File_System", m.put("MINE"))
    if not errors:
        try:
            check("files on the disk", {n.upper(): d for n, d in read_fat(disks[1]).items()}, {n.upper(): d for n, d in files.items()})
        except ValueError as e:
            check("disk", str(e), None)
    return log, wrong


def difference(x, y):
    """where two results differ first"""
    if isinstance(x, dict) and isinstance(y, dict):
        for k in x:
            if x[k] != y.get(k):
                return f"[{k}]" + difference(x[k], y.get(k))
    if isinstance(x, (list, tuple)) and isinstance(y, (list, tuple)):
        for i, (p, q) in enumerate(zip(x, y)):
            if p != q:
                return f"[{i}]" + difference(p, q)
        return f" has {len(x)} and {len(y)} entries"
    if isinstance(x, bytes) and isinstance(y, bytes):
        i = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
        return f" byte {i}: {x[i:i + 8].hex()} and {y[i:i + 8].hex()}"
    return f" {x!r:.60} and {y!r:.60}"


def test(t, part, parts):
    """Every `parts`-th run. ({name: error}, runs)"""
    machines = FileMachine(t, False), FileMachine(t, True)
    bad, runs = {}, 0
    for seed in range(part, RUNS, parts):
        res = []
        for m in machines:
            try:
                log, wrong = work(m, seed)
            except (UcError, KeyError) as e:
                log, wrong = [f"crash: {e!r}"], f"run {seed}: crash, {e!r} after {m.log[-1:]}"
            res.append((log, m.end(), wrong))
        runs += 1
        x, y = res
        if x[:2] != y[:2]:
            bad.setdefault("NU_Mount_File_System", f"run {seed}: results differ at {difference(x[:2], y[:2])}")
        if x[2]:
            bad.setdefault("NU_Open", x[2])
    return bad, runs
