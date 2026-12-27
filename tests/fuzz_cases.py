"""Deterministic high-volume fuzz cases for tests/difftest.py.

Yields (name, rom_addr, args, mem_init, check_mem, cmp_ret) tuples with a fixed
RNG seed so JOBS-parallel sharding produces the exact same sequence every run.
"""
import random
import struct

ROM_BASE = 0x00000000
BUF_BASE = 0x50000000

EDGE_U32 = (
    0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 15, 16, 17, 23, 24, 31, 32, 33,
    63, 64, 65, 127, 128, 255, 256, 511, 512, 1000, 1024, 4095, 4096, 4097,
    0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x10000, 0x10001, 0xFFFFFF,
    0x55555555, 0xAAAAAAAA, 0x7FFFFFFF, 0x80000000, 0x80000001,
    0xFFFFFFFE, 0xFFFFFFFF,
)


def _u32(r):
    return r.choice(EDGE_U32) if r.random() < 0.25 else r.getrandbits(32)


def _rand_bytes(r, n):
    return r.randbytes(n)


def iter_fuzz_cases(seed=20261225):
    r = random.Random(seed)
    B = BUF_BASE
    B2 = BUF_BASE + 0x1000

    # --- Exhaustive ctype / byte-level sweeps ---
    for name, off in (
        ("isdigit", 0x00013704),
        ("isxdigit", 0x00013718),
        ("toupper", 0x00013754),
        ("isspace", 0x000157D0),
        ("hex_nibble", 0x000117D0),
        ("hex_char_to_nibble", 0x00010F1C),
        ("highest_bit_u8_19ec0", 0x00019EC0),
        ("div10_u8", 0x0000FAFC),
        ("mod10_u8", 0x0000FB10),
    ):
        for x in range(256):
            yield (name, ROM_BASE + off, (x,), {}, (), True)
        for _ in range(768):
            yield (name, ROM_BASE + off, (_u32(r),), {}, (), True)

    # --- Pure 1-arg 32-bit integer / bit / math / PMU / clock functions ---
    pure_u32 = (
        ("popcount_u32", 0x0000E24C, 4000),
        ("bit_length_u32", 0x0000EC6C, 4000),
        ("bn_num_bits_word", 0x00019EE8, 4000),
        ("crc32_finish", 0x0000F890, 2000),
        ("is_valid_slot_32", 0x0000174C, 1500),
        ("pmu_inc_clamp_32", 0x00006178, 1500),
        ("pmu_dec_floor_3", 0x00006184, 1500),
        ("pmu_find_freq_band", 0x00006020, 2000),
        ("pmu_freq_to_code", 0x00006054, 2000),
        ("pmu_get_table_6f48", 0x00006F48, 1000),
        ("div_ceil_64k", 0x00010F88, 2000),
        ("div_ceil_4k", 0x00010F90, 2000),
        ("drv_align_down_12540", 0x00012540, 2000),
        ("drv_align_down_12564", 0x00012564, 2000),
        ("get_table_3a40", 0x00003A40, 500),
        ("pmu_pll_idx_to_code", 0x000060A8, 500),
        ("pmu_pack_pll_cfg", 0x000060EC, 500),
    )
    for name, off, cnt in pure_u32:
        for i in range(cnt):
            x = EDGE_U32[i] if i < len(EDGE_U32) else _u32(r)
            if name in ("pmu_pll_idx_to_code", "pmu_pack_pll_cfg"):
                x = i % 4
            elif name == "get_table_3a40":
                x = i % 8
            elif name == "pmu_get_table_6f48":
                x = r.randint(0, 31) if r.random() < 0.8 else x
            elif name in ("pmu_find_freq_band", "pmu_freq_to_code") and r.random() < 0.5:
                x = r.randint(0, 500_000_000)
            yield (name, ROM_BASE + off, (x,), {}, (), True)

    # pmu_encode_clk_freq_code (PLL cfg decode)
    for _ in range(1500):
        cfg = _u32(r)
        if r.random() < 0.5:
            cfg = (r.randint(0, 15) << 24) | (r.randint(0, 3) << 16) | (r.randint(0, 1))
        yield ("pmu_encode_clk_freq_code", ROM_BASE + 0x00006124, (cfg,), {}, (), True)

    # clock_calc_5e24
    for _ in range(1500):
        cfg = (r.randint(0, 63) << 24) | (r.randint(1, 15) << 16) | r.randint(0, 1)
        yield ("clock_calc_5e24", ROM_BASE + 0x00005E24, (cfg,), {}, (), True)

    # div_ceil_u32 (divisor >= 1)
    for _ in range(2500):
        n = _u32(r)
        d = r.choice((1, 2, 3, 4, 7, 8, 10, 16, 64, 512, 1000, 4096, 65536)) if r.random() < 0.5 else (r.getrandbits(16) or 1)
        yield ("div_ceil_u32", ROM_BASE + 0x00010F58, (n, d), {}, (), True)

    # crc32_update_byte
    for _ in range(2500):
        yield ("crc32_update_byte", ROM_BASE + 0x0000F898, (_u32(r), r.getrandbits(8)), {}, (), True)

    # sdram_addr_pattern
    for _ in range(1000):
        yield ("sdram_addr_pattern", ROM_BASE + 0x0000EC40, (r.randint(0, 31), r.randint(0, 1)), {}, (), True)

    # PRNG: rand & srand
    for _ in range(2000):
        s = _u32(r)
        yield ("rand", ROM_BASE + 0x00015350, (), {0xA402848C: struct.pack("<I", s)}, ((0xA402848C, 4),), True)
    for _ in range(500):
        yield ("srand", ROM_BASE + 0x000153EC, (_u32(r),), {}, ((0xA402848C, 4),), False)

    # --- Auth tables ---
    for _ in range(1000):
        auth = struct.pack(
            "<6I",
            r.randint(0, 2), r.randint(0, 3),
            _u32(r), _u32(r), _u32(r), _u32(r),
        )
        yield ("auth_get_root_table", ROM_BASE + 0x00001050, (), {0xA4029400: auth}, (), True)
        idx = r.randint(0, 35) if r.random() < 0.8 else _u32(r)
        yield ("auth_get_entry", ROM_BASE + 0x0000107C, (idx,), {0xA4029400: auth}, (), True)
        yield ("auth_toggle_dev_mode", ROM_BASE + 0x000010D0, (), {0xA4029400: auth}, ((0xA4029400, 24),), False)
        yield ("auth_set_prod_tables", ROM_BASE + 0x00001000, (_u32(r), _u32(r)), {0xA4029400: auth}, ((0xA4029400, 24),), False)
        yield ("auth_set_dev_tables", ROM_BASE + 0x00001028, (_u32(r), _u32(r)), {0xA4029400: auth}, ((0xA4029400, 24),), False)

    # --- NAND geometry & stats ---
    for _ in range(1500):
        geom = struct.pack(
            "<9IB",
            r.getrandbits(16), r.getrandbits(16), r.getrandbits(16),
            r.randint(0, 24),
            _u32(r), r.randint(1, 256), _u32(r), 0, 0, r.getrandbits(8),
        )
        addr = _u32(r)
        gm = {0xA402A624: geom}
        yield ("nand_geom_page_size", ROM_BASE + 0x00003E58, (), gm, (), True)
        yield ("nand_geom_page_align_down", ROM_BASE + 0x00003E80, (addr,), gm, (), True)
        yield ("nand_geom_align_down_block", ROM_BASE + 0x00003E98, (addr,), gm, (), True)
        yield ("nand_geom_block_size", ROM_BASE + 0x00003EB8, (), gm, (), True)

    for _ in range(1000):
        info = struct.pack("<11I", 0, 0, 0, r.randint(0, 16), 0, r.randint(1, 256), r.randint(1, 256), 0, 0, 0, 0)
        yield ("nand_div_page_size", ROM_BASE + 0x00004620, (_u32(r),), {0xA4028364: info}, (), True)
        yield ("nand_block_parity_4096", ROM_BASE + 0x00004748, (_u32(r),), {0xA4028364: info}, (), True)
        yield ("drv_span_units", ROM_BASE + 0x00012670, (_u32(r), r.randint(0, 0x100000)), {0xA4028364: info}, (), True)

    # --- PMU register helpers ---
    for _ in range(1000):
        m = r.randint(0, 15)
        init = struct.pack("<I", _u32(r))
        yield ("pmu_set_800_mode", ROM_BASE + 0x000061A4, (m,), {0x90140800: init}, ((0x90140800, 4),), False)
        yield ("pmu_clr_800_mode", ROM_BASE + 0x00006210, (m,), {0x90140800: init}, ((0x90140800, 4),), False)
        yield ("pmu_get_810_bit8", ROM_BASE + 0x00006008, (), {0x90140810: init}, (), True)
        yield ("pmu_get_810_bit0", ROM_BASE + 0x00006190, (), {0x90140810: init}, (), True)
        yield ("pmu_check_bits_2_3", ROM_BASE + 0x00005F68, (), {0x90140858: init}, (), True)
        yield ("pmu_check_bits_4_5", ROM_BASE + 0x00005F88, (), {0x90140858: init}, (), True)

    # --- libc / string / buffer fuzz ---
    for _ in range(3000):
        align = r.randint(0, 7)
        val = r.getrandbits(8)
        n = r.randint(0, 180)
        yield ("memset", ROM_BASE + 0x00015498, (B + align, val, n), {B: _rand_bytes(r, 192)}, ((B, 192),), False)

    for _ in range(2500):
        a1 = r.randint(0, 7)
        a2 = r.randint(0, 7)
        n = r.randint(0, 160)
        b1 = bytearray(_rand_bytes(r, 176))
        b2 = bytearray(b1)
        if r.random() < 0.7 and n > 0:
            pos = r.randint(0, n - 1)
            b2[a2 + pos] ^= r.randint(1, 255)
        yield ("memcmp", ROM_BASE + 0x000153FC, (B + a1, B2 + a2, n), {B: bytes(b1), B2: bytes(b2)}, (), True)

    for _ in range(2000):
        n = r.randint(0, 64)
        s = bytes(r.randint(1, 255) for _ in range(n)) + b"\x00" + _rand_bytes(r, 16)
        a1 = r.randint(0, 3)
        lim = r.randint(0, 72)
        yield ("strlen", ROM_BASE + 0x000155FC, (B + a1,), {B + a1: s}, (), True)
        yield ("strncpy", ROM_BASE + 0x00015624, (B, B2 + a1, lim), {B: b"\xAA" * 80, B2 + a1: s}, ((B, 80),), False)

    for _ in range(1500):
        s = _rand_bytes(r, 32)
        yield ("sum8_checksum", ROM_BASE + 0x0000F3C8, (B, r.randint(0, 32)), {B: s}, (), True)
        yield ("memchr_nz", ROM_BASE + 0x0000FEE0, (B, r.randint(0, 32), r.getrandbits(8)), {B: s}, (), True)
        yield ("reverse_bytes", ROM_BASE + 0x000157E8, (B, r.randint(0, 32)), {B: s}, ((B, 32),), False)

    for _ in range(1500):
        n = r.randint(0, 32)
        src = bytes(r.randint(1, 255) for _ in range(n)) + b"\x00"
        yield ("strcpy_inline", ROM_BASE + 0x00015F80, (B, B2), {B: b"\xCC" * 40, B2: src}, ((B, 40),), False)

    for _ in range(2000):
        v = _u32(r)
        w = r.randint(0, 12)
        yield ("u32_to_hex_str", ROM_BASE + 0x00010ED4, (v, B, w), {B: b"\xAA" * 16}, ((B, 16),), True)

    for _ in range(2000):
        n = r.randint(0, 12)
        chars = bytes(r.choice(b"0123456789abcdefABCDEFgGzZ ") for _ in range(n)) + b"\x00"
        yield ("hex_str_to_u16", ROM_BASE + 0x00010BEC, (B, n), {B: chars}, (), True)

    for _ in range(1000):
        n = r.randint(0, 24)
        yield ("zero_u32_array", ROM_BASE + 0x000112B8, (B, n), {B: b"\x55" * 100}, ((B, 100),), False)

    for _ in range(1000):
        dl = r.randint(0, 24)
        sl = r.randint(0, 28)
        src = _rand_bytes(r, 32)
        mem = {B: b"\xAA" * 32, B2: src}
        yield ("copy_if_len_eq", ROM_BASE + 0x0001B774, (B, dl, B2, sl), mem, ((B, 32),), True)
        yield ("rsa_pad_none_right_align", ROM_BASE + 0x0001B8B0, (B, dl, B2, sl, _u32(r)), mem, ((B, 32), (0xA402FE44, 4)), True)

    # --- ASN.1 / bignum / stream / double helpers ---
    for _ in range(2000):
        yield ("asn1_hdr_len_1007c", ROM_BASE + 0x0001007C, (B,), {B: _rand_bytes(r, 8)}, (), True)
        yield ("read_be16_mask_100d8", ROM_BASE + 0x000100D8, (B,), {B: _rand_bytes(r, 4)}, (), True)

    for _ in range(2000):
        n = r.randint(-2, 4)
        b0 = r.getrandbits(8) if r.random() < 0.5 else 0
        b1 = r.getrandbits(8) if r.random() < 0.5 else 0
        mem = {B: struct.pack("<I", B + 0x20), B + 0x20: bytes((b0, b1, 0xAA, 0xBB))}
        yield ("asn1_check_eoc", ROM_BASE + 0x00019088, (B, n), mem, ((B, 4),), True)

    for _ in range(2000):
        nwords = r.randint(0, 6)
        words = struct.pack(f"<{max(1, nwords)}I", *([_u32(r) for _ in range(max(1, nwords))]))
        mem = {B: struct.pack("<2I", B + 0x20, nwords), B + 0x20: words}
        yield ("bn_num_bits", ROM_BASE + 0x00019F3C, (B,), mem, (), True)
        yield ("bn_get_word_signed", ROM_BASE + 0x00019F68, (B,), mem, (), True)
        if nwords > 0:
            bit = r.randint(-2, nwords * 32 + 2)
            yield ("asn1_get_bit_1a128", ROM_BASE + 0x0001A128, (B, bit), mem, (), True)

    for _ in range(1500):
        off = r.choice((0, 4, 8, 12, 16, 20, 24))
        cur = B + 0x10 + off
        aligned = (cur + 7) & ~7
        # cover normals, subnormals, -0.0, +0.0, negatives, inf, nan
        raw = r.choice((
            b"\x00" * 8,
            b"\x00\x00\x00\x00\x00\x00\x00\x80",
            struct.pack("<d", -1.5),
            struct.pack("<d", 3.25),
            struct.pack("<d", float("-inf")),
            struct.pack("<d", float("inf")),
            struct.pack("<d", float("nan")),
            _rand_bytes(r, 8),
        ))
        yield ("va_arg_double_abs", ROM_BASE + 0x00015BD4, (B, B + 0x60),
               {B: struct.pack("<I", cur), aligned: raw}, ((B, 4), (B + 0x60, 8)), True)

    for _ in range(1500):
        val = r.randint(0, 35)
        cnt = r.randint(0, 15)
        ov = r.randint(0, 2)
        hist = struct.pack("<12I", *[_u32(r) for _ in range(12)])
        mem = {B: struct.pack("<I", val), B + 0x288: struct.pack("<I", cnt) + hist + struct.pack("<I", ov)}
        yield ("ncs_bn_ctx_get", ROM_BASE + 0x0001C74C, (B,), mem, ((B, 4), (B + 0x2BC, 4)), True)
        if cnt > 0:
            yield ("ncs_bn_ctx_end", ROM_BASE + 0x0001C798, (B,), mem, ((B, 4), (B + 0x288, 4), (B + 0x2BC, 4)), False)
        yield ("ncs_stream_push", ROM_BASE + 0x0001C728, (B,), mem, ((B + 0x288, 52),), False)

    # --- Batch 8 & 9 pure/struct/driver/list helpers ---
    for _ in range(1000):
        yield ("sha256_hw_read_digest", ROM_BASE + 0x000011AC, (B,), {0xCC000060: _rand_bytes(r, 32)}, ((B, 32),), False)
        yield ("gpio_restore_row_bytes", ROM_BASE + 0x000017C8, (B,), {0xA4029420: _rand_bytes(r, 20), B: b"\xAA" * 0x160}, ((B, 0x160),), False)

    for _ in range(1000):
        div = r.randint(1, 0x10000)
        yield ("uart_set_baud_divisor", ROM_BASE + 0x0000888C, (B,),
               {B: struct.pack("<I", B + 0x100), B + 0x8C: struct.pack("<I", div)}, ((B + 0x124, 8),), True)

    for _ in range(1000):
        yield ("uart_read_status_regs", ROM_BASE + 0x00008B98, (B, B + 0x40),
               {B: struct.pack("<I", B + 0x100), B + 0x150: _rand_bytes(r, 8)}, ((B + 0x40, 32),), False)
        yield ("uart_set_ctrl_bit4", ROM_BASE + 0x00008C54, (B,),
               {B: struct.pack("<I", B + 0x100), B + 0x1C: struct.pack("<I", _u32(r)), B + 0x110: struct.pack("<I", _u32(r))}, ((B + 0x110, 4),), False)
        yield ("uart_set_ctrl_bits01", ROM_BASE + 0x00008C80, (B,),
               {B: struct.pack("<I", B + 0x100), B + 0x20: struct.pack("<I", _u32(r)), B + 0x110: struct.pack("<I", _u32(r))}, ((B + 0x110, 4),), False)

    for _ in range(1500):
        kp = _rand_bytes(r, 18)
        row = r.randint(0, 8)
        col = r.randint(0, 15)
        yield ("keypad_is_key_pressed", ROM_BASE + 0x0000E2AC, (row, col), {0xA402CC60: kp}, (), True)
        yield ("keypad_total_pressed", ROM_BASE + 0x0000E274, (), {0xA402CC60: kp}, (), True)

    for _ in range(1500):
        # CSC_Priority_Place_On_List with 0..3 existing nodes and random priorities
        cnt = r.randint(0, 3)
        prios = sorted(r.getrandbits(8) for _ in range(cnt))
        mem = {}
        nodes = [B + 0x10 + 0x10 * i for i in range(cnt)]
        new_node = B + 0x60
        if cnt == 0:
            mem[B] = struct.pack("<I", 0)
        else:
            mem[B] = struct.pack("<I", nodes[0])
            for i in range(cnt):
                prv = nodes[(i - 1) % cnt]
                nxt = nodes[(i + 1) % cnt]
                mem[nodes[i]] = struct.pack("<3I", prv, nxt, prios[i])
        mem[new_node] = struct.pack("<3I", 0, 0, r.getrandbits(8))
        yield ("CSC_Priority_Place_On_List", ROM_BASE + 0x0000A5A0, (B, new_node), mem, ((B, 0x80),), False)

    for _ in range(1000):
        yield ("RingBuf_Init", ROM_BASE + 0x00007F70, (B, _u32(r), _u32(r)),
               {B: b"\xFF" * 28, 0xA402FB98: struct.pack("<I", 0)}, ((B, 28),), True)

    for _ in range(1000):
        cnt = r.randint(0, 4)
        mx = r.randint(0, 6)
        mem = {0xA402FB98: struct.pack("<I", 0)}
        nodes = [B + 0x100 + 0x10 * i for i in range(cnt)]
        for i in range(cnt):
            mem[nodes[i]] = struct.pack("<2I", nodes[(i - 1) % cnt], nodes[(i + 1) % cnt])
        head = nodes[0] if cnt else 0
        yield ("DMF_Memory_Pool_Pointers", ROM_BASE + 0x0000A770, (B, mx), {**mem, 0xA402F724: struct.pack("<I", head)}, ((B, 24),), True)
        yield ("IOF_Driver_Pointers", ROM_BASE + 0x00016CCC, (B, mx), {**mem, 0xA402FCC4: struct.pack("<I", head)}, ((B, 24),), True)

    # --- Invalid/boundary slot checks + valid ioctl paths for drv18 ---
    for name, off, two_args in (
        ("drv18_cmd_3f5", 0x00002708, False),
        ("drv18_cmd_3f1", 0x00002830, False),
        ("drv18_cmd_3f0", 0x00002880, False),
        ("drv18_cmd_3ef", 0x000028CC, False),
        ("drv18_cmd_3ee", 0x0000291C, True),
        ("drv18_cmd_3ed", 0x00002968, True),
        ("drv18_cmd_3ec", 0x000029B4, True),
        ("drv18_cmd_3eb", 0x000029FC, True),
        ("drv18_cmd_3ea", 0x00002A48, True),
    ):
        for _ in range(500):
            slot = r.randint(33, 0xFFFFFFFF)
            args = (slot, _u32(r)) if two_args else (slot,)
            yield (name, ROM_BASE + off, args, {}, (), True)

    # --- VIC & IRQ table ---
    for _ in range(1000):
        idx = r.randint(0, 7)
        val = _u32(r)
        fb = _u32(r)
        tbl = {0xA402ECE0 + 4 * i: struct.pack("<I", _u32(r)) for i in range(64)}
        yield ("irq_table_get_handler", ROM_BASE + 0x000135C0, (idx, fb), tbl, (), True)
        yield ("irq_table_set_handler", ROM_BASE + 0x000135A8, (idx, val), {}, ((0xA402ECE0, 256),), False)
        yield ("irq_table_get_default", ROM_BASE + 0x00013590, (idx,), tbl, (), True)
        yield ("irq_table_set_default", ROM_BASE + 0x0001357C, (idx, val), {}, ((0xA402ECE0, 256),), False)
