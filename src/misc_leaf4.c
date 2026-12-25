/* CFLAGS: -Os */
/* Additional small leaf helpers, thunks, and subsystem glue across the BootROM. */

#include "drv.h"
#include "libc.h"
#include "pmu.h"
#include "nucleus/nucleus.h"

extern unsigned int g_hisr_9570;
extern unsigned int g_var_89f4;
extern unsigned int g_vic_irq_map[];
extern volatile unsigned int g_var_dc00;
extern unsigned int g_var_ec58;
extern unsigned int g_var_a9f8;
extern unsigned char g_flag_a402a72c;
extern unsigned short g_keypad_state[];
extern unsigned int g_nand_stats[];
extern volatile unsigned int g_sdram_ctrl[];
extern const unsigned int g_nand_geom[];
extern unsigned int g_arr_9420[];
extern unsigned int g_nu_tick_start;
extern unsigned int g_var_cc5c;
extern const char g_boot_d98c_msg[];
extern const char g_boot_ebdc_msg[];

extern void vic_disable_irq(int idx);
extern unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback);
extern unsigned int get_table_3a40(unsigned int idx);
extern unsigned int nand_geom_page_size(void);
extern unsigned int nand_map_get(int idx);
extern int is_model_101(void);
extern int is_model_cx2(void);
extern int stub_zero_ded0(void);
extern void sub_000046B0(void);
extern unsigned int sub_00005D64(void);
extern unsigned int sub_00005DE4(unsigned int a);
extern void sub_000067E8(void);
extern void sub_00006954(unsigned int a, unsigned int b, unsigned int c);
extern int sub_00007848(unsigned short *out);
extern void sub_00008708(const char *fmt, ...);
extern unsigned int sub_0000960C(volatile unsigned int *reg, unsigned int val, unsigned int mask);
extern void sub_00009814(int code);
extern int sub_0000992C(void *obj, const void *name, unsigned int a, unsigned int b);
extern void sub_00009E48(void *p);
extern int sub_0000DD50(void *p);
extern void sub_0000E8BC(unsigned int a, unsigned int b, unsigned int c);
extern void sub_0000EF94(void *obj, unsigned int val);
extern unsigned int nu_alloc_17af0(unsigned int size);
extern int sub_00019EE8(unsigned int x);

/* Stream slot struct: +0x2BC holds an overflow flag past hist[12]. */
struct Stream8 {
    unsigned int val;        /* +0x000 */
    unsigned int pad[161];   /* +0x004..0x287 */
    unsigned int count;      /* +0x288 */
    unsigned int hist[12];   /* +0x28C..0x2BB */
    unsigned int overflow;   /* +0x2BC */
};
extern unsigned int sub_0001007C(const void *p);
extern void sub_00011E90(unsigned int a, unsigned int b);
extern void sub_00012004(unsigned int a, unsigned int b, unsigned int c);
extern int sub_00013A30(void);
extern void sub_00017B80(unsigned int h);
extern int sub_00019F3C(void *p);
extern void zero_20_bytes(void *p);
extern unsigned short thunk_30ac(void);
extern unsigned short thunk_3078(void);
extern unsigned int sub_00005E54(unsigned int id);
extern void call_7780_10(void);
extern unsigned int model_init_3e34(void);
extern int warn_121cc(unsigned int arg);

/* 0x0000153C: SHA-256 reset and state clear. */
int sha256_reset_153c(unsigned char *ctx)
{
    volatile unsigned int *sha = (volatile unsigned int *)0xCC000000u;
    call_7780_10();
    sha[0] = 16u;
    sha[0] = 0u;
    ctx[0x40] = 1u;
    ctx[0x41] = 0u;
    *(unsigned int *)(ctx + 0x44) = 0u;
    return 0;
}

/* 0x00002D7C: mask IRQ 8 and activate HISR at 0xA4029570. */
void hisr_2d7c_trigger(void)
{
    vic_disable_irq(8);
    rtos_activate_hisr(&g_hisr_9570);
}

/* 0x00003100: copy 52-byte descriptor and set state byte to 2. */
void desc_copy_3100(void **d)
{
    memcpy_thunk(d[0], d[1], 52u);
    ((unsigned char *)d)[8] = 2u;
}

/* 0x00003A58: compute total SDRAM size from FTDDR3030 reg +0x10. */
unsigned int sdram_total_size(void)
{
    unsigned int reg = g_sdram_ctrl[4];
    unsigned int sz = get_table_3a40(reg & 7u);
    if (reg & 0x10000u)
        sz += get_table_3a40((reg & 0x700u) >> 8);
    return sz;
}

/* 0x00003EB8: NAND block size = page_size * pages_per_block. */
unsigned int nand_geom_block_size(void)
{
    return nand_geom_page_size() * g_nand_geom[5];
}

/* 0x0000402C: init object at +0x10 and clear +0x38. */
int obj_init_402c(unsigned char *obj)
{
    int r = sub_0000992C(obj + 0x10, (const void *)0x0002045Bu, 0, 11);
    *(unsigned int *)(obj + 0x38) = 0;
    sub_000046B0();
    return r;
}

/* 0x000059F4: accumulate total size while warn_121cc returns non-zero. */
void nand_stats_accum_59f4(int idx)
{
    while (warn_121cc(g_nand_stats[idx]) != 0)
        g_nand_stats[idx] += drv_get_total_size();
}

/* 0x00006358 */
int pmu_check_flags_56_57(const unsigned char *p)
{
    if (p[0x56] && p[0x57])
        return 0;
    return stub_zero_ded0() == 0 ? 1 : 2;
}

/* 0x0000685C */
void pmu_check_clk_685c(void)
{
    if (g_pmu.clk_trig == 0x04030003u)
        sub_000067E8();
}

/* 0x000068F4 */
unsigned int pmu_wait_c00_68f4(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01000C00u);
    return sub_0000960C((volatile unsigned int *)0x00005F68u, 0, 163);
}

/* 0x00006924 */
unsigned int pmu_wait_3000_6924(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01003000u);
    return sub_0000960C((volatile unsigned int *)0x00005F88u, 0, 163);
}

/* 0x00006994 */
void pmu_pair_6954(unsigned int a)
{
    sub_00006954(a, 0, 2);
    sub_00006954(a, 1, 2);
}

/* 0x00007018 */
unsigned int clk_get_3(void) { return sub_00005E54(3); }

/* 0x00007020 */
unsigned int clk_get_2(void) { return sub_00005E54(2); }

/* 0x00007028 */
unsigned int clk_get_1(void) { return sub_00005E54(1); }

/* 0x00007F3C: compare lock-protected counters at +0x0C and +0x18. */
int nu_cmp_counts_7f3c(unsigned int *obj)
{
    unsigned int a, b;
    int res = 0;

    rtos_protect(obj);
    a = obj[3];
    b = obj[6];
    if (b == a)
        res = 2;
    else if (b != 0)
        res = 1;
    rtos_unprotect();
    return res;
}

/* 0x00008360: store flag byte and mirror to model-specific SRAM+0x68. */
void set_flag_8360(unsigned int val)
{
    unsigned int *base;

    if (val > 1u)
        return;
    g_flag_a402a72c = (unsigned char)val;
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(unsigned int *)((unsigned char *)base + 0x68) = val;
}

/* 0x0000968C: probe entry in table at 0xA402A9F8 and abort on error. */
void probe_table_968c(unsigned int unused0, unsigned int unused1, unsigned int unused2, unsigned int off)
{
    int r;
    (void)unused0;
    (void)unused1;
    (void)unused2;
    r = sub_0000DD50(*(void **)((unsigned char *)&g_nu_tick_start + off));
    if (r != 0)
        sub_00009814(r);
}

/* 0x0000D958: read u16 from 0x7848, returning 0 on error. */
unsigned short read_u16_d958(void)
{
    unsigned short v = 0;
    if (sub_00007848(&v) != 0) {
        v = 0;
        sub_00008708((const char *)0x00020B62u);
    }
    return v;
}

/* 0x0000E274: sum popcounts across 9 keypad halfwords. */
unsigned char keypad_total_pressed(void)
{
    unsigned char total = 0;
    unsigned int i;

    for (i = 0; i < 9u; i++)
        total = (unsigned char)(total + popcount_u32(g_keypad_state[i]));
    return total;
}

/* 0x0000EB3C */
void drv_call_e8bc(unsigned int a, unsigned int b, unsigned int c)
{
    sub_0000E8BC(sub_00005DE4(a), b, c);
}

/* 0x0000EB5C */
void drv_call_12004(unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int v = sub_00005DE4(a);
    sub_00012004(b, c, v);
}

/* 0x0000EB84 */
void drv_call_11e90(unsigned int a)
{
    unsigned int v = sub_00005D64();
    sub_00011E90(sub_00005DE4(a), v);
}

/* 0x0000EBA8: print NAND geometry info. */
void nand_print_info_eba8(void)
{
    unsigned int total = drv_get_total_size();
    unsigned int count = drv_get_info_18();
    unsigned int f28 = drv_get_info_28();
    sub_00008708((const char *)0x0002106Bu, f28, ((total >> 10) * count) >> 10);
}

/* 0x0000F0F0: push byte into bit accumulator struct and flush via 0xEF94. */
void bit_acc_push_f0f0(unsigned char *ctx, unsigned int byte)
{
    unsigned int val = (*(unsigned int *)(ctx + 0x9C) << 8) + byte;
    *(unsigned int *)(ctx + 4) += 1u;
    *(unsigned short *)(ctx + 0x9A) = (unsigned short)(*(unsigned short *)(ctx + 0x9A) + 8u);
    *(unsigned int *)(ctx + 0x9C) = val;
    sub_0000EF94(ctx, val);
}

/* 0x0000FAD8: pack two nibble readings from 0xFAD0 and 0xFAD4. */
unsigned short pack_nibbles_fad8(void)
{
    unsigned int hi = thunk_30ac();
    unsigned int lo = thunk_3078() & 0xFu;
    return (unsigned short)((hi << 4) + lo);
}

/* 0x0000FF2C: pass IRQ 4 handler to 0x17B80. */
void irq4_dispatch_ff2c(void)
{
    sub_00017B80(irq_table_get_handler(4u, 0u));
}

/* 0x000100C0: skip ASN.1 tag/length header. */
unsigned char *asn1_skip_hdr_100c0(unsigned char *p)
{
    return p + sub_0001007C(p) + 2;
}

/* 0x000100D8: read big-endian u16 masked with 0xFFF0. */
unsigned int read_be16_mask_100d8(const void *p)
{
    unsigned short v;
    memcpy_thunk(&v, p, 2u);
    return (unsigned int)(((v >> 8) | (v << 8)) & 0xFFF0u);
}

/* 0x00010FD4: cache model_init_3e34() clamped to 127 in g_var_dc00. */
unsigned int get_cached_clamp127(void)
{
    if (!g_var_dc00) {
        unsigned int v = model_init_3e34();
        g_var_dc00 = v;
        if (v > 127u)
            g_var_dc00 = 127u;
    }
    return g_var_dc00;
}

/* 0x00013480: one-time CX II pointer setup in g_var_ec58. */
void init_ec58_once(void)
{
    if (g_var_ec58)
        return;
    g_var_ec58 = 1u;
    if (is_model_cx2())
        g_vic_irq_map[0] = (unsigned int)g_vic_irq_map + 0x7Cu;
}

/* 0x00013764: call 0x9E48(p) if p and 0x13A30() are non-zero. */
void call_9e48_if_ready(void *p)
{
    if (p && sub_00013A30())
        sub_00009E48(p);
}

/* 0x000183C8 */
void nu_nop_183c8(void) {}
/* 0x000183E4 */
void nu_nop_183e4(void) {}
/* 0x000183E8 */
void nu_nop_183e8(void) {}

/* 0x00018E50: rounded-up byte count from ASN.1 bit length. */
unsigned int bn_bitlen_19f3c(unsigned int **bn);

int asn1_bitlen_bytes_18e50(unsigned int *obj)
{
    return ((int)bn_bitlen_19f3c((unsigned int **)obj[3]) + 7) / 8;
}

/* 0x000192D4: free child at +8 (if any) then free obj via 0x17A90. */
void nu_free_pair_192d4(void **obj)
{
    if (!obj)
        return;
    if (obj[2])
        nu_set_fe44_on_9e48(obj[2]);
    obj[2] = 0;
    nu_set_fe44_on_9e48(obj);
}

/* 0x00019EB4 */
void *get_var_89f4_addr(void) { return &g_var_89f4; }

/* 0x00019EC0: highest set bit index (1..8) of byte, or 0. */
int highest_bit_u8_19ec0(int x)
{
    int i;
    for (i = 7; i >= 0; i--) {
        if ((x >> i) & 1)
            return i + 1;
    }
    return 0;
}

/* 0x00019F3C: bit length of bignum array. */
unsigned int bn_bitlen_19f3c(unsigned int **bn)
{
    unsigned int n = (unsigned int)bn[1];
    if (n == 0)
        return 0;
    n--;
    return sub_00019EE8((unsigned int)bn[0][n]) + (n << 5);
}

/* 0x0001D700: zero 3x20-byte blocks and header/tail fields at +0x40/+0x44. */
void zero_3x20_1d700(unsigned char *p)
{
    *(unsigned int *)(p + 0x44) = 0u;
    zero_20_bytes(p);
    zero_20_bytes(p + 0x14);
    zero_20_bytes(p + 0x28);
    *(unsigned int *)(p + 0x40) = 0u;
}

/* 0x000011AC: byte-swap 8 SHA-256 digest words from 0xCC000060..0xCC00007C into dst. */
void sub_000011AC(unsigned char *dst)
{
    volatile unsigned int *src = (volatile unsigned int *)0xCC000060u;

    while (src < (volatile unsigned int *)0xCC000080u) {
        unsigned int v = (*src >> 24)
                       | ((*src & 0xFF0000u) >> 8)
                       | ((*src & 0xFF00u) << 8)
                       | (*src << 24);
        *(unsigned int *)(dst + ((unsigned int)src - 0xCC000060u)) = v;
        src++;
    }
}

/* 0x00019088: consume a two-zero-byte "empty" marker from *pp when n > 1. */
int sub_00019088(unsigned char **pp, int n)
{
    if (n <= 0)
        return 1;
    if (n != 1) {
        unsigned char *s = *pp;
        if (s[0] == 0 && s[1] == 0) {
            *pp = s + 2;
            return 1;
        }
    }
    return 0;
}

/* 0x00019304: allocate a 16-byte ASN.1 object; on alloc failure record arg 0x1A2. */
void *sub_00019304(int a1)
{
    unsigned int *p = (unsigned int *)nu_alloc_17af0(16);
    if (!p) {
        ncs_set_5th_arg(13, 116, 33, (int)"src/ncs_asn1_lib.c", 0x1a2);
    } else {
        p[1] = (unsigned int)a1;
        p[3] = 0;
        p[0] = 0;
        p[2] = 0;
    }
    return p;
}

/* 0x00019EE8: bit position of the highest non-zero byte of a 32-bit word (+24/16/8/0). */
int sub_00019EE8(unsigned int x)
{
    if (x >> 16) {
        if (x & 0xFF000000u)
            return highest_bit_u8_19ec0((int)(x >> 24)) + 24;
        return highest_bit_u8_19ec0((int)(x >> 16)) + 16;
    }
    if (x & 0xFF00u)
        return highest_bit_u8_19ec0((int)(x >> 8)) + 8;
    return highest_bit_u8_19ec0((int)x);
}

/* 0x00019F68: last word of a bignum array, or -1 when its bit length exceeds 32. */
int sub_00019F68(unsigned int **bn)
{
    if ((int)bn_bitlen_19f3c(bn) > 32)
        return -1;
    {
        int n = (int)bn[1];
        int off = 4 * (n - 1);
        int res = 0;
        while (--n >= 0) {
            res = *(int *)((char *)bn[0] + off);
            off -= 4;
        }
        return res;
    }
}

/* 0x0001C74C: reserve the next 20-byte stream slot (val <= 31, count <= 12). */
int *sub_0001C74C(struct Stream8 *s)
{
    if ((int)s->count > 12 || (int)s->val > 31) {
        if (s->overflow == 0)
            s->overflow = 1;
        return 0;
    }
    {
        int *r = (int *)((char *)s + 4 + 20 * (int)s->val);
        s->val = s->val + 1;
        return r;
    }
}

/* 0x0001C798: pop the last pushed stream value back into val, clearing overflow. */
void sub_0001C798(struct Stream8 *s)
{
    if (s) {
        int nv;
        if (s->count == 0)
            ncs_stream_push((struct NcsStream *)s);
        nv = (int)s->count - 1;
        s->overflow = 0;
        s->count = (unsigned int)nv;
        if (nv <= 11)
            s->val = s->hist[nv];
    }
}

/* 0x000017C8: copy 5 low bytes from g_arr_9420 into dst[8 + {0,64,128,192,320}]. */
unsigned char *sub_000017C8(unsigned char *dst)
{
    unsigned int v1 = 0;
    unsigned int off = 0;

    for (;;) {
        unsigned char b = (unsigned char)g_arr_9420[v1 >> 3];
        v1 = (unsigned short)(v1 + 8u);
        dst[8 + off] = b;
        if (v1 == 40u)
            break;
        if (v1 <= 15u)
            off = 64u;
        else if (v1 <= 23u)
            off = 128u;
        else if (v1 <= 31u)
            off = 192u;
        else
            off = 320u;
    }
    return dst;
}

/* 0x00005994: walk blocks skipping bad ones while accumulating skipped size in stats[idx2]. */
unsigned int sub_00005994(int idx1, int idx2)
{
    unsigned int addr = g_nand_stats[idx1];
    unsigned int need = nand_map_get(idx1);
    unsigned int good = 0;

    while (good < need) {
        if (warn_121cc(addr) != 0)
            g_nand_stats[idx2] += drv_get_total_size();
        else
            good++;
        addr += drv_get_total_size();
    }
    return addr;
}

/* 0x00010450: check whether thunk_30ac() matches any entry at ctx[104 + 2*i]. */
int sub_00010450(const unsigned char *ctx)
{
    unsigned int v = thunk_30ac();
    unsigned int count = *(const unsigned int *)(ctx + 100);
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (v == ctx[104 + 2 * i])
            return 1;
    }
    return 0;
}

/* 0x00015BD4: read 8-byte aligned double from cursor; if negative, negate *out and return 1. */
int sub_00015BD4(unsigned int *ap, double *out)
{
    unsigned int p = (*ap + 7u) & ~7u;
    double val;

    *ap = p + 8u;
    val = *(const double *)p;
    *out = val;
    if (val < 0.0) {
        *out = -val;
        return 1;
    }
    return 0;
}

/* 0x0001B8B0: right-align src into zero-padded dst, recording err_val in g_ncs_fe44. */
int sub_0001B8B0(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val)
{
    g_ncs_fe44 = err_val;
    if (src_len > dst_len)
        return -1;
    memset(dst, 0, (unsigned int)(dst_len - src_len));
    memcpy_thunk(dst + (dst_len - src_len), src, (unsigned int)src_len);
    return dst_len;
}
