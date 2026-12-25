/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Additional small leaf helpers, thunks, and subsystem glue across the BootROM. */

#include <stdarg.h>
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
extern unsigned int g_irq_tbl_9438[];
extern unsigned int g_sdram_init_a618[];
extern unsigned int g_nand_map[];
extern void isrmgr_init(void);
extern int sub_00002880(unsigned int idx);
extern void drv18_cmd_3f4(unsigned int idx);
extern void drv18_cmd_3f2(unsigned int idx);
extern void vic_enable_irq(int idx);
extern int sdram_get_reg4_bit8(void *unused);
extern unsigned int nand_geom_page_align_down(unsigned int addr);
extern unsigned int nand_geom_align_down_block(unsigned int addr);
extern unsigned int nand_geom_block_size(void);
extern unsigned int nand_geom_get_10(void);
extern unsigned int nand_geom_get_flag24(void);
extern int nand_call_4a6c_page_off(unsigned int addr, void *buf, unsigned int off, unsigned int len, unsigned int arg);
extern void nand_stats_flush(int a, int b);
extern unsigned int nand_stats_get(int idx);
extern unsigned int drv_get_info_18(void);
extern unsigned int drv_align_down_12564(unsigned int addr);
extern int warn_12248(unsigned int addr);
extern const unsigned int g_crc32_table[];
extern char g_ver_buf_8320[];
extern void call_82c4_if_enabled(unsigned int ch, const char *s);
extern unsigned char hex_nibble(unsigned int n);
extern void panic_code_16(void);
extern unsigned int g_var_ec00;
extern unsigned int g_wdog_state_ec48[];
extern unsigned int g_var_8390;
extern unsigned int drv15_get_3fb_dispatch(void);
extern void drv15_set_u32_3ea(unsigned int val);
extern int isspace(int c);
extern int isdigit(int c);
extern unsigned int g_err_tbl_8490[];
extern unsigned int g_vtable_89c4[];
extern void *Dyn_Reallocate(void *ptr, unsigned int new_size);
extern int sub_0000166C(unsigned int *hi, unsigned int *lo, unsigned char *flag);
extern void thunk_13138_a(void);
extern void nu_sleep_task(unsigned int ticks);
extern int batt_is_low(void);
extern int stub_zero_df6c(void);
extern void boot_power_off(void);
extern unsigned int drv15_cmd_40d_409(unsigned int a);
extern unsigned char call_8184_u8(void);
extern unsigned char call_81e0_u8(void);
extern unsigned int g_rx_buf_d4e4[];
extern unsigned int g_range_tbl_ed80[];
extern int sub_00012C84(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned char *a6, unsigned int a7);
extern int sub_00012D38(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
extern unsigned int nand_geom_get_18(void);
extern int sub_000055A4(unsigned int unused, unsigned int addr, unsigned int arg2);
extern void sub_000118D8(unsigned int ch, unsigned int val);
extern unsigned int nand_map_scaled(int idx);
extern void nand_stats_update_13(void);
extern void nand_stats_latch(void);
extern void zero_160_set_88(void *s, unsigned int val);
extern void sub_0000F048(unsigned char *s, unsigned char byte);
extern void bit_acc_push_f0f0(unsigned char *ctx, unsigned int byte);
extern void nop_f120(void);
extern unsigned int g_enc_cnt_d4dc[];
extern int sub_000152C8(const char *s);
extern char *sub_0000FC30(void);
extern const char *boot_stage_banner(void);
extern const char *boot_print_banner(void);
extern const char *get_build_date_str(void);
extern int auth_is_dev_mode(void);
extern void call_8264_flag(const char *s);
extern int sub_00017D44(unsigned char *d);
extern void nand_map_set(int idx, unsigned int val);
extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern unsigned int read_be16_mask_100d8(const void *p);
extern unsigned int sub_0000FFD4(const unsigned char *p);
extern char *sub_000117E4(unsigned int val, char *dst);
extern int drv15_is_zero_407(void);
extern void drv16_cmd_3ed(void);
extern unsigned int sub_00011344(unsigned int va, unsigned int entry);
extern unsigned int Drv_Query_Max_Cmd67(void);
extern unsigned int drv15_get_u32_402(void);
extern void gpio_pin28_clr(void);
extern void gpio_pin27_set(void);
extern void gpio_pin27_clr(void);
extern unsigned int timer2_read_inv16_thunk(void);
extern unsigned int drv15_xfer_u8_403(unsigned char val);
extern unsigned char g_var_ec1c;
extern unsigned long long g_stat_ec30;
extern unsigned long long g_stat_ec38;
extern unsigned long long g_stat_ec40;
extern int sub_00019368(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
extern int sub_00019548(unsigned int *str, const char *src, int len);
extern int sub_00019FAC(const unsigned int *bn, unsigned char *out);
extern unsigned int sub_0001C108(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int sub_0001C2A4(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern void sub_0001C414(unsigned int *rp, const unsigned int *ap, int num);
extern unsigned int sub_0001C528(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
extern unsigned int sub_0001C618(unsigned int h, unsigned int l, unsigned int d);
extern void sub_00008644(unsigned int ch, const char *fmt, va_list ap);
extern unsigned int get_flag_a402a72c(void);
extern int sub_00012D90(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned int a6);
extern void log_if_enabled_11974(void *h, const char *fmt, ...);
extern void boot_f3a0(const char *msg, const char *file);
extern void sub_00002A48(unsigned int pin, unsigned int val);
extern void sub_0000291C(unsigned int pin, unsigned int val);
extern unsigned int g_fastboot_cache_loaded[];
extern unsigned int drv15_get_3fa_dispatch(void);
extern unsigned int drv15_get_3fc_dispatch(void);
extern void wdog_disable(void);
extern int sub_0001317C(unsigned char flag);
extern unsigned int keypad_get_56(void);
extern unsigned int keypad_get_46(void);
extern unsigned int keypad_get_4e(void);
extern unsigned int nand_div_page_size(unsigned int addr);
extern unsigned int sub_0000F8B0(const unsigned char *buf, unsigned int len, unsigned int stride);
extern void vic_clear_all_irqs(void);
extern unsigned int g_var_8360;
extern unsigned int g_misc_id[];
extern unsigned int *fastboot_cache_get(void);
extern void record_elapsed_f858(void);
extern void nop_f854(void);
extern void thunk_13138_b(void);
extern int batt_is_ok(void);
extern void boot_d3d8(void);
extern void wait_pmu_flag_7180(void);
extern void drv15_set_u32_3ed(unsigned int val);
extern void drv_11cb0_cmd_64(void);
extern void vic_select_irq(int idx);
extern void gpio_pin28_reset_12(void);
extern unsigned int crc32_init(void);
extern unsigned int crc32_finish(unsigned int crc);
extern int sub_0000FF44(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3,
                        unsigned int a4, unsigned short a5);
extern unsigned short hex_str_to_u16(const unsigned char *s, unsigned int len);
extern int Drv_Create(unsigned char *drv, const char *name, unsigned int assign_fn);
extern void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req);
extern int nu_invoke_cb_16aa0(unsigned int *obj, unsigned int arg);
extern int nu_delete_driver_16bbc(unsigned int *drv);
extern void call_82c4_if_8360(const char *s);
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
extern int sub_000046B0(void);
extern unsigned int drv24_get_u32_3ea(void);
extern unsigned int drv24_get_u32_3e9(unsigned int a);
extern void sub_000067E8(unsigned int ctx);
extern void pmu_set_rail_state(unsigned int a, unsigned int b, unsigned int c);
extern int drv25_read_u16_3eb(unsigned short *out);
extern void sub_00008708(const char *fmt, ...);
extern unsigned int sub_0000960C(volatile unsigned int *reg, unsigned int val, unsigned int mask);
extern void sub_00009814(int code);
extern int Sem_Create(void *obj, const void *name, unsigned int a, unsigned int b);
extern int Dyn_Deallocate(void *p);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int Sem_Obtain(void *sem, int timeout);
extern int Sem_Release(void *sem);
extern int sub_0000DD50(void *p);
extern int sub_0000E8BC(unsigned int a, unsigned int *b, unsigned int c);
extern void sub_0000EF94(unsigned char *s);
extern unsigned int nu_alloc_17af0(unsigned int size);
extern int sub_00019EE8(unsigned int x);

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

struct NcsMont {
    struct NcsBn rr;             /* +0x00 (mont[0..4]) */
    struct NcsBn n;              /* +0x14 (mont[5..9]) */
    struct NcsBn ni;             /* +0x28 (mont[10..14]) */
    unsigned int n0;             /* +0x3C (mont[15]) */
    unsigned int flags;          /* +0x40 (mont[16]) */
    int ri;                      /* +0x44 (mont[17]) */
};

struct NcsRsaMeth {
    unsigned int pad[4];         /* +0x00..0x0F */
    int (*crt_exp)(struct NcsBn *out, struct NcsBn *in, void *rsa); /* +0x10 */
    int (*bn_mod_exp)(struct NcsBn *r, const struct NcsBn *a,
                      const struct NcsBn *p, const struct NcsBn *m,
                      unsigned int *ctx, struct NcsMont *m_ctx);    /* +0x14 */
};

struct NcsRsa {
    unsigned int pad_00;         /* +0x00 */
    unsigned int version;        /* +0x04 */
    struct NcsRsaMeth *meth;     /* +0x08 (rsa[2]) */
    struct NcsBn *n;             /* +0x0C (rsa[3]) */
    struct NcsBn *e;             /* +0x10 (rsa[4]) */
    struct NcsBn *d;             /* +0x14 (rsa[5]) */
    struct NcsBn *p;             /* +0x18 (rsa[6]) */
    struct NcsBn *q;             /* +0x1C (rsa[7]) */
    struct NcsBn *dmp1;          /* +0x20 (rsa[8]) */
    struct NcsBn *dmq1;          /* +0x24 (rsa[9]) */
    struct NcsBn *iqmp;          /* +0x28 (rsa[10]) */
    unsigned int pad_2c;         /* +0x2C */
    unsigned int flags;          /* +0x30 (rsa[12]) */
    struct NcsMont *mont_n;      /* +0x34 (rsa[13]) */
    struct NcsMont *mont_p;      /* +0x38 (rsa[14]) */
    struct NcsMont *mont_q;      /* +0x3C (rsa[15]) */
};

/* Stream slot struct: +0x2BC holds an overflow flag past hist[12]. */
struct Stream8 {
    int val;                 /* +0x000 */
    struct NcsBn bns[32];    /* +0x004..0x283 (32 * 20 B) */
    unsigned int pad_284;    /* +0x284 */
    int count;               /* +0x288 */
    int hist[12];            /* +0x28C..0x2BB */
    int overflow;            /* +0x2BC */
};
extern int sub_00011E90(unsigned int a, unsigned int b);
extern void sub_00012004(unsigned int a, unsigned int b, unsigned int c);
extern int sub_00013A30(unsigned int addr);
extern int Ncs_Init_Sems(unsigned int h);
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
    *(unsigned int *)(ctx + 0x44) = 0u;
    ctx[0x41] = 0u;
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
    int r = Sem_Create(obj + 0x10, (const void *)0x0002045Bu, 0, 11);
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
    return stub_zero_ded0() != 0 ? 2 : 1;
}

/* 0x0000685C */
void pmu_check_clk_685c(unsigned int ctx)
{
    if (g_pmu.clk_trig == 0x04030003u)
        sub_000067E8(ctx);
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
    pmu_set_rail_state(a, 0, 2);
    pmu_set_rail_state(a, 1, 2);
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
    b = obj[6];
    a = obj[3];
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
    if (drv25_read_u16_3eb(&v) != 0) {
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
    sub_0000E8BC(drv24_get_u32_3e9(a), b, c);
}

/* 0x0000EB5C */
void drv_call_12004(unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int v = drv24_get_u32_3e9(a);
    sub_00012004(b, c, v);
}

/* 0x0000EB84 */
void drv_call_11e90(unsigned int a)
{
    unsigned int v = drv24_get_u32_3ea();
    sub_00011E90(drv24_get_u32_3e9(a), v);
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
    sub_0000EF94(ctx);
}

/* 0x0000FAD8: pack two nibble readings from 0xFAD0 and 0xFAD4. */
unsigned short pack_nibbles_fad8(void)
{
    unsigned int hi = thunk_30ac();
    unsigned int lo = thunk_3078() & 0xFu;
    return (unsigned short)((hi << 4) + lo);
}

/* 0x0000FF2C: pass IRQ 4 handler to 0x17B80. */
int irq4_dispatch_ff2c(void)
{
    return Ncs_Init_Sems(irq_table_get_handler(4u, 0u));
}

/* 0x000100C0: skip ASN.1 tag/length header. */
unsigned char *asn1_skip_hdr_100c0(unsigned char *p)
{
    return p + asn1_hdr_len_1007c(p) + 2;
}

/* 0x000100D8: read big-endian u16 masked with 0xFFF0. */
unsigned int read_be16_mask_100d8(const void *p)
{
    unsigned short v;
    memcpy_thunk(&v, p, 2u);
    return (unsigned int)(((v >> 8) | (v << 8)) & 0xFFF0u);
}

extern unsigned int get_cached_clamp127(void);

/* 0x00013480: one-time CX II pointer setup in g_var_ec58. */
void init_ec58_once(void)
{
    if (g_var_ec58)
        return;
    g_var_ec58 = 1u;
    if (is_model_cx2())
        g_vic_irq_map[0] = (unsigned int)g_vic_irq_map + 0x7Cu;
}

/* 0x00013764: call 0x9E48(p) if p and 0x13A30(p) are non-zero. */
void call_9e48_if_ready(void *p)
{
    if (p && sub_00013A30((unsigned int)p))
        Dyn_Deallocate(p);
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
        p[2] = 0;
        p[0] = 0;
        p[3] = 0;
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

/* 0x0001C728: push current val onto stream history if count <= 11 and increment count. */
void ncs_stream_push(struct NcsStream *s)
{
    if (s->count <= 11) {
        s->hist[s->count] = s->val;
    }
    s->count = ((volatile struct NcsStream *)s)->count + 1;
}

/* 0x0001C74C: reserve the next 20-byte stream slot (val <= 31, count <= 12). */
int *sub_0001C74C(struct Stream8 *s)
{
    if (s->count > 12 || s->val > 31) {
        if (s->overflow == 0)
            s->overflow = 1;
        return 0;
    }
    {
        char *r = (char *)s + (s->val * 20);
        s->val = s->val + 1;
        return (int *)(r + 4);
    }
}

extern void sub_0001C798(struct Stream8 *s);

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

/* 0x0000175C: snapshot 5 spaced bytes from base+8 into g_arr_9420[0..4]. */
void sub_0000175C(const unsigned char *base)
{
    unsigned int i;

    for (i = 0; i < 5u; i++) {
        unsigned int off = (i == 4u) ? 320u : (i * 64u);
        g_arr_9420[i] = base[8u + off];
    }
}

/* 0x00001A58: call optional callback, mark 5 spaced entries at +4/+12 with 0xFF, init ISRMGR. */
void sub_00001A58(unsigned int *obj)
{
    void (*cb)(void) = (void (*)(void))obj[2];
    unsigned char *base = (unsigned char *)obj[1];
    unsigned int i;

    if (cb)
        cb();
    for (i = 0; i < 5u; i++) {
        unsigned int off = (i == 4u) ? 320u : (i * 64u);
        base[12u + off] = 0xFFu;
        base[4u + off] = 0xFFu;
    }
    isrmgr_init();
}

/* 0x00002D98: run active IRQ slot handlers (0..32) and enable VIC IRQ 8. */
void sub_00002D98(void)
{
    unsigned int i;

    for (i = 0; i < 33u; i++) {
        if (sub_00002880(i) == 1) {
            void (*cb)(unsigned int) = (void (*)(unsigned int))g_irq_tbl_9438[2u * i + 2u];
            if (cb) {
                cb(i);
            } else {
                drv18_cmd_3f4(i);
                drv18_cmd_3f2(i);
            }
        }
    }
    vic_enable_irq(8);
}

/* 0x00003B24: replay SDRAM init pairs from g_sdram_init_a618 and poll reg4 bit 8. */
void sub_00003B24(int mode)
{
    unsigned int count = g_sdram_init_a618[1];
    unsigned int i;

    if (!count || !g_sdram_init_a618[0])
        return;
    if (sdram_get_reg4_bit8(0))
        return;
    for (i = 0; i < count; i++) {
        unsigned int *pair = (unsigned int *)g_sdram_init_a618[0];
        volatile unsigned int *reg = (volatile unsigned int *)*pair;
        g_sdram_init_a618[0] += 4u;
        {
            unsigned int val = *(unsigned int *)g_sdram_init_a618[0];
            g_sdram_init_a618[0] += 4u;
            *reg = val;
        }
    }
    *(volatile unsigned int *)0x90120004u = mode ? 1u : 0x01000000u;
    sub_0000960C((volatile unsigned int *)sdram_get_reg4_bit8, 0u, 0x147u);
}

/* 0x000044D4: populate 20-byte NAND/SPI command descriptor. */
void sub_000044D4(unsigned char *desc, unsigned char op, unsigned int arg0, unsigned int arg2)
{
    memset(desc, 0, 20u);
    desc[16] = 0;
    desc[17] = 1;
    desc[19] = op;
    desc[6] = 1;
    desc[12] = 0;
    desc[15] = 0;
    switch (op) {
    case 0x02:
    case 0x84:
        desc[12] = 1;
        *(unsigned int *)(desc + 8) = arg2;
        desc[4] = 2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x04:
    case 0x06:
    case 0xFF:
        desc[12] = 1;
        break;
    case 0x0B:
        desc[5] = 8;
        desc[4] = 2;
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x0F:
        desc[14] = 1;
        *(unsigned int *)desc = arg0;
        desc[4] = 1;
        desc[13] = 1;
        break;
    case 0x10:
    case 0x13:
    case 0xD8:
        desc[4] = 3;
        *(unsigned int *)desc = arg0;
        desc[12] = 1;
        break;
    case 0x1F:
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        desc[12] = 1;
        desc[4] = 1;
        break;
    case 0x32:
    case 0x34:
        desc[16] = 2;
        desc[12] = 1;
        *(unsigned int *)(desc + 8) = arg2;
        desc[4] = 2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x6B:
        desc[16] = 2;
        desc[5] = 8;
        desc[4] = 2;
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        break;
    default:
        break;
    }
}

/* 0x00004B7C: inspect NAND OOB status byte at offset 55 and classify wear/state. */
void sub_00004B7C(unsigned int unused, unsigned int addr, unsigned int *out, unsigned int arg3)
{
    unsigned char b;
    unsigned int aligned = nand_geom_page_align_down(addr);
    int rc;

    (void)unused;
    rc = nand_call_4a6c_page_off(aligned, &b, 55u, 1u, arg3);
    if (rc != 0) {
        *out = 0;
        return;
    }
    {
        unsigned int d = b ^ 0x0Fu;
        if (b == 0x0Fu || (d & (0u - d)) == d) {
            *out = 2;
            return;
        }
    }
    {
        unsigned int d = (~b) & 0xFFu;
        if (b == 0xFFu || (d & (0u - d)) == d) {
            *out = 4;
            return;
        }
    }
    *out = 0;
}

/* 0x0000517C: scatter copy user bytes into NAND spare buffer layout. */
void sub_0000517C(unsigned char *spare, const unsigned char *src, unsigned int len)
{
    if (!src)
        return;
    if (nand_geom_get_10() == 64u) {
        unsigned int i;
        spare += 4;
        for (i = 0; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(spare, src, n);
            len -= n;
            src += n;
            spare += 16;
        }
    } else {
        unsigned int max = nand_geom_get_flag24();
        unsigned char n = (unsigned char)(len <= max ? len : max);
        memcpy_thunk(spare + 32, src, n);
    }
}

/* 0x00005310: gather copy NAND spare buffer layout into user buffer. */
void sub_00005310(const unsigned char *spare, unsigned char *dst, unsigned int len)
{
    if (!dst)
        return;
    if (nand_geom_get_10() == 64u) {
        unsigned int i;
        spare += 4;
        for (i = 0; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(dst, spare, n);
            len -= n;
            dst += n;
            spare += 16;
        }
    } else {
        unsigned int max = nand_geom_get_flag24();
        unsigned char n = (unsigned char)(len <= max ? len : max);
        memcpy_thunk(dst, spare + 32, n);
    }
}

/* 0x000055A4: check NAND bad-block marker byte at page 0, page 1, and last page. */
int sub_000055A4(unsigned int unused, unsigned int addr, unsigned int arg2)
{
    unsigned int psz = (unsigned short)nand_geom_page_size();
    unsigned int blk = nand_geom_align_down_block(addr);
    int i;

    (void)unused;
    for (i = 0; i < 3; i++) {
        unsigned char b;
        unsigned int paddr;
        switch (i) {
        case 0:
            paddr = blk;
            break;
        case 1:
            paddr = blk + psz;
            break;
        default:
            paddr = blk + nand_geom_block_size() - psz;
            break;
        }
        if (nand_call_4a6c_page_off(paddr, &b, 0u, 1u, arg2) != 0 || b != 0xFFu)
            return 1;
    }
    return 0;
}

/* 0x00005A54: flush NAND stats slots 0..12 and record remaining blocks in g_nand_map[13]. */
void sub_00005A54(void)
{
    unsigned int i;
    unsigned int info;
    unsigned int used;

    g_nand_stats[0] = 0;
    for (i = 0; i < 13u; i++)
        nand_stats_flush((int)i, (int)(i + 1u));
    info = drv_get_info_18();
    used = nand_stats_get(13) / drv_get_total_size();
    g_nand_map[13] = info - used;
}

/* 0x00011E90: verify `count` consecutive blocks pass warn_121cc/warn_12248 checks. */
int sub_00011E90(unsigned int addr, unsigned int count)
{
    while (count != 0u) {
        if (addr == drv_align_down_12564(addr) && warn_121cc(addr) != 0) {
            addr += drv_get_total_size();
            continue;
        }
        if (warn_12248(addr) != 0)
            return 0;
        count--;
        addr += drv_get_total_size();
    }
    return 1;
}

/* 0x0000DF74: return ROM string "Boot ROM Stage  ". */
const char *boot_stage_banner(void)
{
    return (const char *)0x00020D24u;
}

/* 0x0000F91C: format 64-bit chip ID as 16 uppercase hex chars with model bit 31. */
int sub_0000F91C(char *out, unsigned int max_len)
{
    unsigned int hi, lo;
    unsigned char flag;

    if (max_len <= 32u)
        return -1;
    sub_0000166C(&lo, &hi, &flag);
    if (is_model_101())
        hi |= 0x80000000u;
    if (is_model_cx2())
        hi &= ~0x80000000u;
    u32_to_hex_str(hi, out, 8);
    u32_to_hex_str(lo, out + 8, 8);
    return 16;
}

/* 0x0000FB50: return ROM build timestamp banner string. */
const char *boot_print_banner(void)
{
    return (const char *)0x00021774u;
}

/* 0x0000FC30: lazily format boot version string "5.0.0.42" into g_ver_buf_8320. */
char *sub_0000FC30(void)
{
    static const char major[] = "5";
    static const char minor[] = "00";
    static const char build[] = "42";
    char *dst = g_ver_buf_8320;
    unsigned int pos = 0;
    unsigned int i, mlen;

    if (dst[0] != '\0')
        return dst;
    for (i = 0; i < strlen(major); i++)
        dst[pos++] = major[i];
    dst[pos++] = '.';
    mlen = strlen(minor);
    if (mlen <= 1u) {
        dst[pos++] = '0';
        i = 0;
    } else {
        for (i = 0; i < mlen - 1u; i++)
            dst[pos++] = minor[i];
    }
    dst[pos++] = '.';
    dst[pos++] = minor[i];
    dst[pos++] = '.';
    for (i = 0; i < strlen(build); i++)
        dst[pos++] = build[i];
    dst[pos] = '\0';
    return dst;
}

/* 0x0000FFD4: decode big-endian tag/length integer (13=u8, 14=u16, 15=u32). */
unsigned int sub_0000FFD4(const unsigned char *p)
{
    unsigned int hdr = ((unsigned int)p[0] << 8) | p[1];
    unsigned int kind = hdr & 0xFu;

    if (kind == 13u)
        return p[2];
    if (kind == 14u)
        return ((unsigned int)p[2] << 8) | p[3];
    if (kind == 15u)
        return ((unsigned int)p[2] << 24) | ((unsigned int)p[3] << 16) |
               ((unsigned int)p[4] << 8) | p[5];
    return kind;
}

/* 0x000117E4: format unsigned 32-bit integer as decimal string into dst. */
char *sub_000117E4(unsigned int val, char *dst)
{
    unsigned int div = 1000000000u;
    unsigned int started = 0;
    char *p = dst;
    unsigned int i;

    if (val == 0u) {
        dst[0] = '0';
        dst[1] = '\0';
        return dst;
    }
    for (i = 0; i < 10u; i++) {
        unsigned int d = val / div;
        if (d != 0u || started) {
            *p++ = (char)(d + '0');
            val -= d * div;
            started = 1u;
        }
        div /= 10u;
    }
    *p = '\0';
    return dst;
}

/* 0x000118D8: log 32-bit value formatted as "0xXXXXXXXX" with stack canary check. */
void sub_000118D8(unsigned int ch, unsigned int val)
{
    unsigned int canary = g_var_ec00;
    char buf[9];
    int i;

    call_82c4_if_enabled(ch, "0x");
    for (i = 7; i >= 0; i--) {
        buf[i] = (char)hex_nibble(val & 0xFu);
        val >>= 4;
    }
    buf[8] = '\0';
    call_82c4_if_enabled(ch, buf);
    if (canary != g_var_ec00)
        panic_code_16();
}

extern int sub_0001317C(unsigned char flag);

/* 0x000152C8: standard atoi (skip whitespace, optional +/- sign, decimal digits). */
int sub_000152C8(const char *s)
{
    int neg = 0;
    int val = 0;

    while (isspace((unsigned char)*s))
        s++;
    if (*s == '-') {
        neg = 1;
        s++;
    } else if (*s == '+') {
        s++;
    }
    while (isdigit((unsigned char)*s)) {
        val = val * 10 + (*s - '0');
        s++;
    }
    return neg ? -val : val;
}

/* 0x00015F14: look up key in g_err_tbl_8490 (12-byte entries) and copy string to dst. */
unsigned int sub_00015F14(unsigned int key, char *dst)
{
    const unsigned int *ent = g_err_tbl_8490;
    const char *src;
    unsigned int i = 0;

    while ((src = (const char *)ent[2]) != 0) {
        if (ent[0] == key) {
            while (src[i] != '\0') {
                dst[i] = src[i];
                i++;
            }
            return i;
        }
        ent += 3;
    }
    return 0u;
}

/* 0x00017CAC: validate descriptor and dispatch g_vtable_89c4[ch].fn1. */
int sub_00017CAC(unsigned char *d)
{
    unsigned short out_len;
    unsigned char ch;
    int rc;

    if (!d)
        return -5251;
    ch = d[20];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 4) || !*(unsigned short *)(d + 14) ||
        !*(unsigned int *)(d + 8) || !*(unsigned short *)(d + 16))
        return -5251;
    {
        typedef int (*Fn1)(unsigned int, unsigned int, unsigned int, void *,
                           void *, unsigned int, unsigned int);
        Fn1 fn = (Fn1)g_vtable_89c4[ch * 3u + 1u];
        rc = fn(*(unsigned short *)(d + 18), *(unsigned int *)(d + 8),
                *(unsigned short *)(d + 16), d,
                &out_len, *(unsigned int *)(d + 4), *(unsigned short *)(d + 14));
    }
    *(unsigned short *)(d + 12) = out_len;
    return rc;
}

/* 0x00017D44: validate descriptor and dispatch g_vtable_89c4[ch].fn2. */
int sub_00017D44(unsigned char *d)
{
    unsigned char ch;

    if (!d)
        return -5251;
    ch = d[20];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 4) || !*(unsigned short *)(d + 14) ||
        !*(unsigned int *)(d + 8) || !*(unsigned short *)(d + 16) ||
        !*(unsigned int *)d || !*(unsigned short *)(d + 12))
        return -5251;
    {
        typedef int (*Fn2)(unsigned int, unsigned int, unsigned int, unsigned int,
                           unsigned int, unsigned int, unsigned int);
        Fn2 fn = (Fn2)g_vtable_89c4[ch * 3u + 2u];
        return fn(*(unsigned short *)(d + 18), *(unsigned int *)(d + 8),
                  *(unsigned short *)(d + 16), *(unsigned int *)d,
                  *(unsigned short *)(d + 12), *(unsigned int *)(d + 4),
                  *(unsigned short *)(d + 14));
    }
}

/* 0x00018DE0..0x00018E34: indirect vtable dispatchers through arg3->vt[0,2,3,1]. */
typedef int (*Vt5Fn)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);

int sub_00018DE0(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[0])(a0, a1, a2, (unsigned int)a3, a4);
}

int sub_00018DFC(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[2])(a0, a1, a2, (unsigned int)a3, a4);
}

int sub_00018E18(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[3])(a0, a1, a2, (unsigned int)a3, a4);
}

int sub_00018E34(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[1])(a0, a1, a2, (unsigned int)a3, a4);
}

/* 0x00019218: validate ASN.1 node buffer/length constraints, setting error code at node+8. */
int sub_00019218(int *node)
{
    int ok = 1;

    if (node[3] == 33 && node[1] == 0) {
        if (!sub_00019088((unsigned char **)node, (unsigned int)node[6])) {
            node[2] = 9;
            return 0;
        }
    }
    if (node[6] != 0) {
        if ((node[3] & 1) == 0 || node[6] < 0) {
            node[2] = 8;
            ok = 0;
        }
    }
    return ok;
}

/* 0x00019548: assign/resize dynamic byte string struct {len, pad, ptr}. */
int sub_00019548(unsigned int *str, const char *src, int len)
{
    void *old;
    void *np;

    if (len < 0) {
        if (!src)
            return 0;
        len = (int)strlen(src);
    }
    if ((int)str[0] < len || str[2] == 0u) {
        old = (void *)str[2];
        if (!old)
            np = (void *)nu_alloc_17af0((unsigned int)(len + 1));
        else
            np = Dyn_Reallocate(old, (unsigned int)(len + 1));
        str[2] = (unsigned int)np;
        if (str[2] == 0u) {
            str[2] = (unsigned int)old;
            return 0;
        }
    }
    str[0] = (unsigned int)len;
    if (src) {
        memcpy_thunk((void *)str[2], src, (unsigned int)len);
        *(char *)(str[2] + (unsigned int)len) = '\0';
    }
    return 1;
}

/* 0x00019FAC: serialize little-endian limb bignum to big-endian byte array. */
int sub_00019FAC(const unsigned int *bn_raw, unsigned char *out)
{
    const struct NcsBn *bn = (const struct NcsBn *)bn_raw;
    int bits = bn_bitlen_19f3c((unsigned int **)bn);
    int nbytes = (bits + 7) / 8;
    const unsigned int *limbs = bn->d;
    int i;

    for (i = 0; i < nbytes; i++) {
        int pos = nbytes - 1 - i;
        out[i] = (unsigned char)(limbs[pos >> 2] >> ((pos & 3) * 8));
    }
    return nbytes;
}

/* 0x0001A008: compare two multi-precision unsigned integers (a vs b). */
int sub_0001A008(const unsigned int *a_raw, const unsigned int *b_raw)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int i = a->top;
    int d = i - b->top;
    const unsigned int *ap;
    const unsigned int *bp;

    if (d != 0)
        return d;
    ap = &a->d[i - 1];
    bp = &b->d[i - 1];
    for (i--; i >= 0; i--) {
        unsigned int t1 = *ap--;
        unsigned int t2 = *bp--;
        if (t1 != t2)
            return t1 > t2 ? 1 : -1;
    }
    return 0;
}

/* 0x0000EF94: flush bit accumulator in state struct into u16 output stream. */
void sub_0000EF94(unsigned char *s)
{
    for (;;) {
        unsigned short bits = *(unsigned short *)(s + 154);
        unsigned int acc = *(unsigned int *)(s + 156);
        unsigned int top_zero = (((acc >> (bits - 1u)) ^ 1u) & 1u);

        if (top_zero && bits > 6u) {
            unsigned int nbits = (bits - 7u) & 0xFFu;
            unsigned int idx = (acc >> nbits) & 0x3Fu;
            unsigned short *out = *(unsigned short **)(s + 136);
            *(unsigned short *)(s + 154) = (unsigned short)(bits - 7u);
            *out++ = *(const unsigned short *)(s + 8u + idx * 2u);
            *(unsigned short **)(s + 136) = out;
            continue;
        }
        if (bits > 16u) {
            unsigned int nbits = (bits - 17u) & 0xFFu;
            unsigned int val = ((acc >> nbits) & 0xFFFFu);
            unsigned short swapped = (unsigned short)((val >> 8) | (val << 8));
            unsigned short *out = *(unsigned short **)(s + 136);
            *(unsigned short *)(s + 154) = (unsigned short)(bits - 17u);
            *out++ = swapped;
            *(unsigned short **)(s + 136) = out;
            continue;
        }
        break;
    }
}

/* 0x0000F048: feed one byte into 4-byte header then 64-entry u16 block buffer. */
void sub_0000F048(unsigned char *s, unsigned char byte)
{
    unsigned int phase = *(unsigned int *)(s + 144);
    unsigned int bcnt = *(unsigned int *)(s + 148);

    if (phase == 0u) {
        *(unsigned int *)s = (*(unsigned int *)s << 8) + byte;
        bcnt++;
        *(unsigned int *)(s + 148) = bcnt;
        if (bcnt == 4u) {
            *(unsigned int *)(s + 148) = 0u;
            *(unsigned int *)(s + 144) = 1u;
        }
    } else {
        unsigned short idx = *(unsigned short *)(s + 152);
        unsigned short *slot = (unsigned short *)(s + (idx + 4u) * 2u);
        *slot = (unsigned short)((*slot << 8) + byte);
        bcnt++;
        *(unsigned int *)(s + 148) = bcnt;
        if (bcnt == 2u) {
            unsigned short v = *slot;
            *slot = (unsigned short)((v >> 8) | (v << 8));
            *(unsigned int *)(s + 148) = 0u;
            idx = (unsigned short)(idx + 1u);
            *(unsigned short *)(s + 152) = idx;
            if (idx == 64u)
                *(unsigned int *)(s + 140) = 1u;
        }
    }
}

/* 0x0000F2C4: record boot mode, check battery/off condition, disable IRQs, call drv15. */
unsigned int sub_0000F2C4(unsigned short mode, int check_batt)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;

    *(volatile unsigned short *)(base + 52u) = mode;
    thunk_13138_a();
    nu_sleep_task(10u);
    if ((check_batt && batt_is_low()) || (mode == 1u && stub_zero_df6c()))
        boot_power_off();
    return drv15_cmd_40d_409(rtos_control_interrupts((unsigned int)-1));
}

/* 0x0000F43C: read one byte from buffered serial RX or poll with timeout. */
int sub_0000F43C(unsigned char *out, unsigned int timeout_units)
{
    unsigned short *hdr = (unsigned short *)g_rx_buf_d4e4;
    unsigned char *buf = (unsigned char *)g_rx_buf_d4e4 + 4;
    unsigned int start;
    unsigned int limit = timeout_units * 100u;

    if (hdr[0] != hdr[1]) {
        *out = buf[hdr[0]];
        hdr[0] = (unsigned short)(hdr[0] + 1u);
        return 1;
    }
    start = rtos_get_clock();
    while ((rtos_get_clock() - start) < limit) {
        if (!call_8184_u8()) {
            nu_sleep_task(1u);
            continue;
        }
        *out = call_81e0_u8();
        hdr[0] = 0u;
        hdr[1] = 0u;
        while (call_8184_u8() && hdr[1] < 0x410u) {
            unsigned short n = hdr[1];
            buf[n] = call_81e0_u8();
            hdr[1] = (unsigned short)(n + 1u);
        }
        return 1;
    }
    return 0;
}

/* 0x0001389C: look up addr in g_range_tbl_ed80 and verify threshold min_val. */
int sub_0001389C(unsigned int addr, unsigned int min_val)
{
    int count = (int)g_range_tbl_ed80[0];
    int i;

    if (count == 0)
        return -9601;
    for (i = 0; i < count; i++) {
        const unsigned int *ent = &g_range_tbl_ed80[2 + i * 5];
        if (addr >= ent[0] && addr < ent[1])
            return ent[3] < min_val ? -9603 : 0;
    }
    return -9602;
}

/* 0x000190CC: encode ASN.1 DER tag and length into *pp. */
void sub_000190CC(unsigned char **pp, int constructed, int len, int tag, int tag_class)
{
    unsigned char *p = *pp;
    unsigned char hdr = (unsigned char)((constructed ? 0x20u : 0u) | (tag_class & 0xC0));

    if (tag <= 30) {
        *p++ = (unsigned char)(hdr | (tag & 0x1F));
    } else {
        int tmp = tag;
        int n = 0;
        int i;
        *p++ = (unsigned char)(hdr | 0x1F);
        do {
            tmp >>= 7;
            n++;
        } while (tmp != 0);
        for (i = n - 1; i >= 0; i--) {
            unsigned char b = (unsigned char)(tag & 0x7F);
            if (i != n - 1)
                b |= 0x80u;
            p[i] = b;
            tag >>= 7;
        }
        p += n;
    }
    if (len == 0 && constructed == 2) {
        *p++ = 0x80u;
    } else if (len <= 127) {
        *p++ = (unsigned char)len;
    } else {
        int tmp = len;
        int n = 0;
        int i;
        do {
            tmp >>= 8;
            n++;
        } while (tmp != 0);
        *p++ = (unsigned char)(n | 0x80u);
        for (i = n - 1; i >= 0; i--) {
            p[i] = (unsigned char)len;
            len >>= 8;
        }
        p += n;
    }
    *pp = p;
}

/* 0x00019368: decode ASN.1 DER tag and length from *pp (bounded by max_len). */
int sub_00019368(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len)
{
    unsigned char *p = *pp;
    unsigned char first;
    int tag;
    int len;
    int indef = 0;

    if (max_len == 0)
        goto err;
    first = *p;
    max_len--;
    tag = first & 0x1F;
    if (tag == 31) {
        if (max_len == 0)
            goto err;
        p++;
        tag = 0;
        for (;;) {
            unsigned char b = *p;
            tag = (tag << 7) | (b & 0x7F);
            if ((b & 0x80u) == 0u)
                break;
            max_len--;
            p++;
            if (max_len == 0)
                goto err;
        }
    } else if (max_len == 0) {
        goto err;
    }
    *out_tag = tag;
    *out_class = first & 0xC0;
    p++;
    if (max_len <= 0)
        goto err;
    {
        unsigned char lbyte = *p++;
        if (lbyte == 0x80u) {
            len = 0;
            indef = 1;
        } else if (lbyte & 0x80u) {
            int n = lbyte & 0x7F;
            if (n > 4)
                goto err;
            max_len--;
            if (max_len == 0)
                goto err;
            max_len--;
            len = 0;
            while (n > 0) {
                if (max_len == 0)
                    goto err;
                len = (len << 8) | *p++;
                n--;
                max_len--;
            }
            if (len < 0)
                goto err;
        } else {
            len = lbyte & 0x7F;
        }
    }
    *out_len = len;
    *pp = p;
    return indef | (first & 0x20);
err:
    ncs_set_5th_arg(13, 107, 120, (int)"src/ncs_asn1_lib.c", 160u);
    return 0x80;
}

/* 0x000197DC: assign signed 32-bit integer into ASN.1 INTEGER object. */
int sub_000197DC(int *obj, int val)
{
    unsigned char buf[4];
    int n = 0;
    int i;
    unsigned char *dst;

    obj[1] = 2;
    if (obj[0] <= 4) {
        if (obj[2])
            nu_set_fe44_on_9e48((void *)obj[2]);
        obj[2] = (int)nu_alloc_17af0(5u);
        if (obj[2])
            memset((void *)obj[2], 0, 5u);
    }
    dst = (unsigned char *)obj[2];
    if (!dst) {
        ncs_set_5th_arg(13, 111, 33, (int)"src/ncs_a_int.c", 0x1A9u);
        return 0;
    }
    if (val < 0) {
        val = -val;
        obj[1] = 0x102;
    }
    while (val != 0 && n < 4) {
        buf[n++] = (unsigned char)val;
        val >>= 8;
    }
    for (i = 0; i < n; i++)
        dst[i] = buf[n - 1 - i];
    obj[0] = n;
    return 1;
}

/* 0x0001A068: compare two signed multi-precision bignums (null-safe). */
int sub_0001A068(const unsigned int *a_raw, const unsigned int *b_raw)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int i, gt, lt;
    unsigned int t1, t2;

    if (!a || !b) {
        if (a)
            return -1;
        return b ? 1 : 0;
    }
    if (a->neg != b->neg) {
        if (a->neg == 0)
            return 1;
        return -1;
    }
    if (!a->neg) {
        gt = 1;
        lt = -1;
    } else {
        gt = -1;
        lt = 1;
    }
    if (a->top > b->top)
        return gt;
    if (a->top < b->top)
        return lt;
    for (i = a->top - 1; i >= 0; i--) {
        t1 = a->d[i];
        t2 = b->d[i];
        if (t1 > t2)
            return gt;
        if (t1 < t2)
            return lt;
    }
    return 0;
}

/* 0x0001B5B8: PKCS#1 v1.5 type-2 unpad with SSL rollback check. */
int sub_0001B5B8(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (flen <= 9 || num != flen + 1 || from[0] != 2)
        return -1;
    flen--;
    p = from + 1;
    for (i = 0; i < flen; i++) {
        unsigned char b = *p;
        p++;
        if (b == 0)
            break;
    }
    if (i == flen || i <= 7)
        return -1;
    {
        int j;
        for (j = -8; j < 0; j++) {
            if (p[j] != 3)
                break;
        }
        if (j == 0)
            return -1;
    }
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B660: PKCS#1 v1.5 type-2 unpad. */
int sub_0001B660(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (num != flen + 1 || from[0] != 2)
        return -1;
    p = from + 1;
    flen--;
    for (i = 0; i < flen; i++) {
        if (*p++ == 0)
            break;
    }
    if (i == flen)
        return -1;
    if (i <= 7)
        return -1;
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B6E0: PKCS#1 v1.5 type-1 unpad (0xFF padding). */
int sub_0001B6E0(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (num != flen + 1 || from[0] != 1)
        return -1;
    p = from + 1;
    flen--;
    for (i = 0; i < flen; i++) {
        unsigned char b = *p;
        if (b != 0xFFu) {
            if (b != 0u)
                return -1;
            p++;
            break;
        }
        p++;
    }
    if (i == flen)
        return -1;
    if (i < 8)
        return -1;
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B798: PKCS#1 v1.5 type-2 pad (random non-zero bytes via nu_stub_zero_183dc). */
int sub_0001B798(unsigned char *to, int tlen, const unsigned char *from, int flen)
{
    int (*rng_fn)(void *, int) = (int (*)(void *, int))(void *)nu_stub_zero_183dc;
    int pad_len;
    unsigned char *p;
    int i;

    if (tlen - 10 <= flen)
        return 0;
    p = to;
    *p++ = 0;
    *p++ = 2;
    pad_len = tlen - 3 - flen;
    if (rng_fn(p, pad_len) <= 0)
        return 0;
    for (i = 0; i < pad_len; i++) {
        while (*p == 0) {
            if (rng_fn(p, 1) <= 0)
                return 0;
        }
        p++;
    }
    *p++ = 0;
    memcpy_thunk(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B844: PKCS#1 v1.5 type-1 pad (0xFF bytes). */
int sub_0001B844(unsigned char *to, int tlen, const unsigned char *from, int flen)
{
    int pad_len;
    unsigned char *p;

    if (tlen - 10 <= flen)
        return 0;
    p = to;
    *p++ = 0;
    *p++ = 1;
    pad_len = tlen - 3 - flen;
    memset(p, 0xFF, (unsigned int)pad_len);
    p += pad_len;
    *p++ = 0;
    memcpy_thunk(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B908: MGF1 mask generation using digest stubs (18368/18370/18378). */
int sub_0001B908(unsigned char *mask, int len, const unsigned char *seed, int seedlen)
{
    void (*init_fn)(void *) = (void (*)(void *))(void *)nu_stub_zero_18368;
    void (*upd_fn)(void *, const void *, unsigned int) =
        (void (*)(void *, const void *, unsigned int))(void *)nu_stub_zero_18370;
    void (*fin_fn)(void *, void *) = (void (*)(void *, void *))(void *)nu_stub_zero_18378;
    unsigned char ctx[128];
    unsigned char md[20];
    unsigned char cnt[4];
    int i;
    int out = 0;

    for (i = 0; out < len; i++) {
        cnt[0] = (unsigned char)(i >> 24);
        cnt[1] = (unsigned char)(i >> 16);
        cnt[2] = (unsigned char)(i >> 8);
        cnt[3] = (unsigned char)i;
        init_fn(ctx);
        upd_fn(ctx, seed, (unsigned int)seedlen);
        upd_fn(ctx, cnt, 4u);
        if (out + 20 <= len) {
            fin_fn(ctx, mask + out);
            out += 20;
        } else {
            fin_fn(ctx, md);
            memcpy_thunk(mask + out, md, (unsigned int)(len - out));
            out = len;
        }
    }
    return 0;
}

/* 0x0001C108: multi-precision multiply-add (rp[i] += ap[i] * w), returning carry. */
unsigned int sub_0001C108(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int c = 0u;
    int i;

    for (i = 0; i < num; i++) {
        unsigned long long prod = (unsigned long long)ap[i] * (unsigned long long)w;
        unsigned long long sum = prod + (unsigned long long)rp[i] + (unsigned long long)c;
        rp[i] = (unsigned int)sum;
        c = (unsigned int)(sum >> 32);
    }
    return c;
}

/* 0x0001C2A4: multi-precision multiply (rp[i] = ap[i] * w), returning carry. */
unsigned int sub_0001C2A4(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int c = 0u;
    int i;

    for (i = 0; i < num; i++) {
        unsigned long long prod = (unsigned long long)ap[i] * (unsigned long long)w + (unsigned long long)c;
        rp[i] = (unsigned int)prod;
        c = (unsigned int)(prod >> 32);
    }
    return c;
}

/* 0x0001C414: multi-precision square words (rp[2*i..2*i+1] = ap[i]^2). */
void sub_0001C414(unsigned int *rp, const unsigned int *ap, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        unsigned long long sq = (unsigned long long)ap[i] * (unsigned long long)ap[i];
        rp[2 * i] = (unsigned int)sq;
        rp[2 * i + 1] = (unsigned int)(sq >> 32);
    }
}

/* 0x0001C528: multi-precision add words (rp[i] = ap[i] + bp[i]), returning carry. */
unsigned int sub_0001C528(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num)
{
    unsigned int c = 0u;
    int i;

    for (i = 0; i < num; i++) {
        unsigned long long sum = (unsigned long long)ap[i] + (unsigned long long)bp[i] + (unsigned long long)c;
        rp[i] = (unsigned int)sum;
        c = (unsigned int)(sum >> 32);
    }
    return c;
}

/* 0x0001C618: 64-by-32 unsigned division (Knuth normalized 16-bit limbs). */
unsigned int sub_0001C618(unsigned int h, unsigned int l, unsigned int d)
{
    unsigned int d0, d1, s, q, m, rem, r1, r2, t1, t2;
    unsigned int hi_q = 0u;
    int i;

    if (d == 0u)
        return 0xFFFFFFFFu;
    s = sub_00019EE8(d);
    if (h >= d)
        h -= d;
    if (s != 0u) {
        unsigned int sh = 32u - s;
        h = (h << sh) | (l >> s);
        l <<= sh;
        d <<= sh;
    }
    d1 = d >> 16;
    d0 = d & 0xFFFFu;
    for (i = 0; i < 2; i++) {
        if ((h >> 16) == d1)
            q = 0xFFFFu;
        else
            q = h / d1;
        m = q * d0;
        t1 = q * d1;
        r1 = h - t1;
        r2 = l >> 16;
        while ((r1 >> 16) == 0u && m > ((r1 << 16) | r2)) {
            q--;
            m -= d0;
            t1 -= d1;
            r1 += d1;
        }
        t2 = t1 + (m >> 16) + ((m << 16) > l ? 1u : 0u);
        if (h < t2) {
            h += d;
            q--;
        }
        if (i == 0) {
            l -= (m << 16);
            h -= t2;
            h = (h << 16) | (l >> 16);
            l <<= 16;
            hi_q = q << 16;
        } else {
            rem = q;
            return hi_q | rem;
        }
    }
    return 0u;
}

/* 0x0000463C: read SPI NAND feature reg 0xC0 and decode status bits [6:4]. */
unsigned int sub_0000463C(void)
{
    static const unsigned int tbl[3] = { 0u, 0u, 0xFFFFFFFFu };
    unsigned int desc[5];
    unsigned char st;

    sub_000044D4((unsigned char *)desc, 15u, 0xC0u, 0u);
    if (sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u) == 0) {
        unsigned int bits = (st & 0x70u) >> 4;
        if (bits <= 2u)
            return tbl[bits];
    }
    return 0x80000001u;
}

/* 0x000046B0: check SPI NAND block-lock feature reg 0xA0 and clear if set. */
int sub_000046B0(void)
{
    unsigned int desc[5];
    unsigned char st = 0u;

    sub_000044D4((unsigned char *)desc, 15u, 0xA0u, 0u);
    sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    if ((st & 0x7Cu) == 0u)
        return (int)0x80000001u;
    sub_000044D4((unsigned char *)desc, 31u, 0xA0u, 1u);
    st = 0u;
    return sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], (unsigned int)&st, 1u, 100u);
}

/* 0x0000476C: poll SPI NAND status register 0xC0 until OIP bit clears or timeout. */
int sub_0000476C(unsigned int timeout)
{
    unsigned int start = rtos_get_clock();
    unsigned int desc[5];
    unsigned char st;
    int err;

    sub_000044D4((unsigned char *)desc, 15u, 0xC0u, 0u);
    for (;;) {
        if (sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u) != 0) {
            err = -5;
            break;
        }
        if ((rtos_get_clock() - start) > timeout) {
            err = -50;
            break;
        }
        if ((st & 1u) == 0u)
            break;
    }
    sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    return (st & 1u) ? err : 0;
}

/* 0x00005634: scan all NAND blocks and print addresses of bad blocks. */
extern const char g_boot_100_msg[];

unsigned int nand_print_bad_blocks(unsigned int arg)
{
    unsigned int count;
    unsigned int i = 0u;
    unsigned int ch;

    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list --\r\n");
    count = 0u;
    while (i < nand_geom_get_18()) {
        if (sub_000055A4(0x20524157u, i * nand_geom_block_size(), arg) != 0) {
            ch = (unsigned int)drv_get_handle_8();
            count++;
            sub_000118D8(ch, i * nand_geom_block_size());
            call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
        }
        i++;
    }
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list end --\r\n");
    return count;
}

/* 0x00005B3C: NAND stats/map ioctl dispatcher. */
void sub_00005B3C(void *unused, unsigned int *req)
{
    int cmd = (int)req[0];

    (void)unused;
    req[2] = 0u;
    switch (cmd) {
    case 100:
    case 101:
    case 7:
        break;
    case 0x3E9:
        req[3] = nand_stats_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EA:
        req[3] = nand_map_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EB:
        req[3] = nand_map_scaled(((const unsigned char *)req)[12]);
        break;
    case 0x3EC:
    case 1:
        sub_00005A54();
        break;
    case 0x3ED:
        nand_map_set(((const unsigned char *)req)[12], req[7]);
        break;
    case 0x3EE:
        nand_stats_update_13();
        break;
    case 0x3EF:
        nand_stats_latch();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* 0x0000E7C0: compress/encode stream using sub_0000F048 + bit_acc_push_f0f0 with progress cb. */
void sub_0000E7C0(unsigned int *ctx, unsigned int pct_start, unsigned int pct_end,
                  void (*progress_cb)(unsigned short))
{
    unsigned char state[160];
    const unsigned char *p = (const unsigned char *)ctx[2];
    const unsigned char *end = p + ctx[3];

    zero_160_set_88(state, ctx[8]);
    while (*(const unsigned int *)(state + 140) == 0u) {
        sub_0000F048(state, *p++);
        g_enc_cnt_d4dc[0]++;
    }
    while (p < end) {
        bit_acc_push_f0f0(state, *p++);
        if (progress_cb) {
            g_enc_cnt_d4dc[1]++;
            g_enc_cnt_d4dc[0]++;
            if (g_enc_cnt_d4dc[1] > 16384u) {
                unsigned int pct = pct_start + (g_enc_cnt_d4dc[0] * (pct_end - pct_start)) / ctx[3];
                progress_cb((unsigned short)pct);
                g_enc_cnt_d4dc[1] = 0u;
            }
        }
    }
    nop_f120();
    ctx[4] = *(const unsigned int *)state;
    if (progress_cb)
        progress_cb((unsigned short)pct_end);
}

/* 0x0000FD64: parse ROM build number string at 0x000217CA into (5 << 24) | num. */
unsigned int sub_0000FD64(void)
{
    char *s = (char *)0x000217CAu;
    unsigned int i;
    unsigned int val = 0u;

    for (i = 0u; i < strlen((const char *)0x000217CAu); i++) {
        if (!isdigit((unsigned char)s[i])) {
            s[i] = '\0';
            break;
        }
    }
    if (strlen((const char *)0x000217CAu) != 0u)
        val = (unsigned int)sub_000152C8((const char *)0x000217CAu);
    return (val & 0xFFFFu) | 0x05000000u;
}

/* 0x0000FE58: print Boot ROM banner, version, build date, and key mode. */
void sub_0000FE58(void)
{
    call_8264_flag("\n\n\n\r");
    call_8264_flag(boot_stage_banner());
    call_8264_flag("(");
    call_8264_flag(sub_0000FC30());
    call_8264_flag(")\r\n");
    call_8264_flag(boot_print_banner());
    call_8264_flag("\r\n");
    call_8264_flag(get_build_date_str());
    call_8264_flag("\r\n\r\n");
    call_8264_flag(auth_is_dev_mode() ? "Using developer keys.\r\n" : "Using production keys.\r\n");
    call_8264_flag("\r\n");
}

/* 0x0000FF44: build 21-byte descriptor on stack and dispatch sub_00017D44. */
int sub_0000FF44(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3,
                 unsigned int a4, unsigned short a5)
{
    unsigned char desc[24];

    *(unsigned int *)(desc + 0) = a2;
    *(unsigned int *)(desc + 4) = a4;
    *(unsigned int *)(desc + 8) = a0;
    *(unsigned short *)(desc + 12) = a3;
    *(unsigned short *)(desc + 14) = a5;
    *(unsigned short *)(desc + 16) = a1;
    *(unsigned short *)(desc + 18) = 10u;
    desc[20] = 1u;
    return sub_00017D44(desc) == 0 ? 0 : -1;
}

/* 0x00010108: advance past current TLV entry if it stays within bound len. */
const unsigned char *sub_00010108(const unsigned char *p, unsigned int bound)
{
    unsigned int tag = read_be16_mask_100d8(p);
    unsigned int off;

    if (tag == 0xFFF0u)
        return 0;
    if (tag == 0x8000u || tag == 0x5000u || tag == 0x6000u)
        off = asn1_hdr_len_1007c(p) + 2u;
    else
        off = asn1_hdr_len_1007c(p) + sub_0000FFD4(p) + 2u;
    if (off >= bound)
        return 0;
    return p + off;
}

/* 0x00010250: decode 1/2/4-byte integer field from TLV entry into *out. */
int sub_00010250(const unsigned char *p, unsigned int *out)
{
    unsigned int len;

    if (!p || !out)
        return 0;
    len = sub_0000FFD4(p) & 0xFFu;
    if (len == 1u) {
        unsigned char b;
        memcpy_thunk(&b, asn1_skip_hdr_100c0((unsigned char *)p), 1u);
        *out = b;
        return 1;
    }
    if (len == 2u) {
        unsigned short h;
        memcpy_thunk(&h, asn1_skip_hdr_100c0((unsigned char *)p), 2u);
        *out = h;
        return 1;
    }
    if (len == 4u) {
        unsigned int w;
        memcpy_thunk(&w, asn1_skip_hdr_100c0((unsigned char *)p), 4u);
        *out = w;
        return 1;
    }
    return 0;
}

/* 0x0001072C: parse bounded ASCII decimal integer (len <= 99) with canary check. */
int sub_0001072C(const char *s, unsigned int len)
{
    unsigned int canary = g_var_ec00;
    char buf[100];
    int val = 0;

    if (len <= 99u) {
        memset(buf, 0, 100u);
        memcpy_thunk(buf, s, len);
        val = sub_000152C8(buf);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return val;
}

/* 0x00011888: log unsigned decimal integer with stack canary check. */
void sub_00011888(unsigned int ch, unsigned int val)
{
    unsigned int canary = g_var_ec00;
    char buf[32];

    call_82c4_if_enabled(ch, sub_000117E4(val, buf));
    if (canary != g_var_ec00)
        panic_code_16();
}

/* 0x00012E24: CX II remap saved section VA to cacheable/bufferable L1 entry. */
void sub_00012E24(void)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;
    unsigned int va = *(const unsigned int *)(base + 56u);

    if (!is_model_cx2())
        return;
    if (drv15_is_zero_407())
        drv16_cmd_3ed();
    va &= ~0xFFFFFu;
    sub_00011344(va, va | 0x812u);
}

/* 0x00012F20: measure GPIO/drv15 transition timing into 64-bit counters ec30/ec38/ec40. */
void sub_00012F20(void)
{
    static const unsigned char lut[2] = { 11u, 10u };
    unsigned int saved = rtos_control_interrupts((unsigned int)-1);
    unsigned int d = Drv_Query_Max_Cmd67();
    unsigned int idx = d;

    if (d == 2u || drv15_get_u32_402() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int t0, t1, res;

        gpio_pin28_clr();
        mode = g_var_ec1c;
        if (mode != 0u) {
            if (mode == 1u) {
                code = 9u;
            } else if (d == 0u && mode == 2u) {
                code = lut[1];
            } else if (d <= 1u) {
                code = lut[idx];
            } else {
                code = 9u;
            }
            t0 = timer2_read_inv16_thunk();
            gpio_pin27_set();
            res = drv15_xfer_u8_403((unsigned char)code);
            gpio_pin27_clr();
            t1 = timer2_read_inv16_thunk();
            if (res == 9u)
                g_stat_ec30 += (t1 - t0) & 0xFFFFu;
            else if (res == 10u)
                g_stat_ec38 += (t1 - t0) & 0xFFFFu;
            else if (res == 11u)
                g_stat_ec40 += (t1 - t0) & 0xFFFFu;
        }
    }
    rtos_control_interrupts(saved);
}

/* 0x000194A0: decode ASN.1 SEQUENCE header and track remaining buffer length. */
int sub_000194A0(int *ctx, int *rem)
{
    int start = ctx[0];
    int rc = sub_00019368((unsigned char **)ctx, ctx + 6, ctx + 4, ctx + 5, *rem);

    ctx[3] = rc;
    if (rc & 0x80) {
        ctx[2] = 6;
        return 0;
    }
    if (ctx[4] != 16) {
        ctx[2] = 7;
        return 0;
    }
    *rem += start - ctx[0];
    if (ctx[7] != 0 && *rem < 0) {
        ctx[2] = 8;
        return 0;
    }
    if (ctx[3] == 33)
        ctx[6] = *rem;
    ctx[1] = 0;
    return 1;
}

/* 0x000195F8: duplicate ASN.1 octet/string object. */
int *sub_000195F8(const int *src)
{
    int *dst;

    if (!src)
        return 0;
    dst = (int *)sub_00019304(src[1]);
    if (!dst)
        return 0;
    if (!sub_00019548((unsigned int *)dst, (const char *)src[2], src[0])) {
        nu_free_pair_192d4((void **)dst);
        return 0;
    }
    dst[3] = src[3];
    return dst;
}

/* 0x00019738: convert multi-precision bignum to ASN.1 INTEGER object. */
int *sub_00019738(const unsigned int *bn, int *dst)
{
    int bits;
    int sz;

    if (!dst) {
        dst = (int *)sub_00019304(2);
        if (!dst) {
            ncs_set_5th_arg(13, 122, 4, (int)"src/ncs_a_int.c", 492u);
            return 0;
        }
    }
    dst[1] = bn[3] ? 0x102 : 2;
    bits = bn_bitlen_19f3c((unsigned int **)bn);
    if (bits == 0)
        sz = 0;
    else
        sz = (bits + 7) / 8 + 1;
    dst[2] = (int)nu_alloc_17af0((unsigned int)(sz + 4));
    dst[0] = sub_00019FAC(bn, (unsigned char *)dst[2]);
    return dst;
}

/* 0x0001DC74: schoolbook multi-precision multiply (r = a[0..na-1] * b[0..nb-1]). */
void sub_0001DC74(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb)
{
    int i;

    if (na < nb) {
        int tn = na;
        const unsigned int *tp = a;
        na = nb;
        a = b;
        nb = tn;
        b = tp;
    }
    r[na] = sub_0001C2A4(r, a, na, b[0]);
    for (i = 1; i < nb; i++)
        r[na + i] = sub_0001C108(r + i, a, na, b[i]);
}

/* 0x0001E144: schoolbook multi-precision square (r = a[0..n-1]^2, using scratch tmp). */
void sub_0001E144(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp)
{
    int max = n * 2;
    int i;

    r[max - 1] = 0u;
    r[0] = 0u;
    if (n > 1)
        r[n] = sub_0001C2A4(r + 1, a + 1, n - 1, a[0]);
    for (i = 1; i < n - 1; i++)
        r[n + i] = sub_0001C108(r + 1 + 2 * i, a + 1 + i, n - 1 - i, a[i]);
    sub_0001C528(r, r, r, max);
    sub_0001C414(tmp, a, n);
    sub_0001C528(r, r, tmp, max);
}

/* 0x0001E588: divide multi-precision unsigned bignum by 32-bit word, returning remainder. */
unsigned int sub_0001E588(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    unsigned int rem = 0u;
    int top = bn->top;
    unsigned int *limbs = bn->d;
    int i;

    if (top == 0)
        return 0u;
    for (i = top - 1; i >= 0; i--) {
        unsigned int cur = limbs[i];
        unsigned int q = sub_0001C618(rem, cur, w);
        limbs[i] = q;
        rem = cur - q * w;
    }
    if (top > 0 && limbs[top - 1] == 0u)
        bn->top = top - 1;
    return rem;
}

/* 0x000053A0: read NAND spare bytes for `count` pages and gather via sub_00005310. */
int sub_000053A0(unsigned int *req, unsigned int arg1)
{
    unsigned int canary = g_var_ec00;
    unsigned char tmp[128];
    unsigned char *spare = (unsigned char *)req[2];
    unsigned int addr = nand_geom_page_align_down(req[1]);
    unsigned char *dst = (unsigned char *)req[4];
    unsigned short count = *(const unsigned short *)((const unsigned char *)req + 22);
    unsigned short i;
    int rc = -51;

    if (!spare)
        spare = tmp;
    if (!dst)
        ((unsigned char *)req)[20] = 0u;
    for (i = 0u; i < count; i++) {
        rc = nand_call_4a6c_page_off(addr, spare, 0u, (unsigned char)nand_geom_get_10(), arg1);
        if (rc != 0)
            break;
        {
            unsigned char n = ((const unsigned char *)req)[20];
            sub_00005310(spare, dst + i * n, n);
        }
        if (spare != tmp)
            spare += nand_geom_get_10();
        addr += nand_geom_page_size();
    }
    *(unsigned short *)((unsigned char *)req + 22) = i;
    if (canary != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x000056D8: erase one NAND block (skipping bad-block check when tag == "XFF "). */
int sub_000056D8(unsigned int tag, unsigned int addr, unsigned int arg2)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned int desc[5];
    unsigned char st;
    int rc;

    if (tag != 0x20464658u && sub_000055A4(tag, blk, arg2) != 0)
        return 1;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    sub_000044D4((unsigned char *)desc, 6u, 0u, 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    sub_000044D4((unsigned char *)desc, 0xD8u, nand_div_page_size(blk), 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    sub_000044D4((unsigned char *)desc, 15u, 0xC0u, 0u);
    rc = sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    if (rc == 0 && (st & 4u))
        rc = (int)0x80000003u;
    return rc == 0 ? 1 : 0;
}

/* 0x00005804: erase `count` consecutive NAND blocks via sub_000056D8. */
extern int sub_00005804(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3);

/* 0x0000585C: issue SPI NAND reset command (0xFF), sleep 2 ticks, wait ready. */
int sub_0000585C(void)
{
    unsigned int desc[5];
    int rc;

    sub_000044D4((unsigned char *)desc, 0xFFu, 0u, 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    nu_sleep_task(2u);
    if (rc == 0) {
        rc = sub_0000476C(100u);
        if (rc == 0)
            return 0;
    }
    log_if_enabled_11974(drv_get_handle_8(), "Reset Device failed! Status: 0x%x\r\n", rc);
    return rc;
}

/* 0x000086E0: formatted print to explicit channel via sub_00008644. */
void sub_000086E0(unsigned int ch, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    sub_00008644(ch, fmt, ap);
    va_end(ap);
}

/* 0x00008708: formatted print to default channel via sub_00008644. */
void sub_00008708(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    sub_00008644(get_flag_a402a72c(), fmt, ap);
    va_end(ap);
}

/* 0x0000D39C: print system error code and enter panic handler. */
void boot_kernel_error(void)
{
    sub_00008708("system error: %d\r\n");
    boot_f3a0("Kernel error.", "panic.ldf");
}

/* 0x0000D3E8: set ship-mode GPIO pin 12 and log state. */
void boot_set_ship_mode(int on)
{
    sub_00002A48(12u, 0u);
    if (on) {
        sub_00008708("setShipMode:  TRUE\r\n");
        sub_0000291C(12u, 0u);
    } else {
        sub_00008708("setShipMode:  FALSE\r\n");
        sub_0000291C(12u, 1u);
    }
}

/* 0x0000D550: print selected boot option based on keypad chords. */
void boot_print_option(void)
{
    sub_00008708("Boot option: ");
    if (keypad_get_56())
        sub_00008708("Download Boot Loader");
    else if (keypad_get_46())
        sub_00008708("Download Manufacturing Data");
    else if (keypad_get_4e())
        sub_00008708("Recovery Mode");
    else if (!keypad_total_pressed())
        sub_00008708("Normal");
    else
        sub_00008708("Normal (%d keys pressed)", keypad_total_pressed());
    sub_00008708("\r\n");
}

extern unsigned int sub_0000D67C(void);

/* 0x0000D6F8: verify CRC-32 for each fastboot segment descriptor. */
int sub_0000D6F8(unsigned int *bad_idx)
{
    const unsigned int *hdr = fastboot_cache_get();
    unsigned int count = hdr[6];
    unsigned int i;

    for (i = 1u; i < count; i++) {
        const unsigned int *seg = hdr + 11 + (i - 1u) * 4u;
        unsigned int crc = sub_0000F8B0((const unsigned char *)seg[0], seg[1] - seg[0], seg[2]);
        if (crc != seg[3]) {
            if (bad_idx)
                *bad_idx = i;
            return 0;
        }
    }
    return 1;
}

/* 0x0000DCCC: optionally start watchdog after boot timeout if CPU clock <= 60 MHz. */
void sub_0000DCCC(void)
{
    if (g_fastboot_cache_loaded[0x10C / 4])
        return;
    if (drv15_get_3fa_dispatch() <= 0x03938700u) {
        if (rtos_get_clock() <= 600u)
            return;
        wdog_disable();
        sub_0001317C(2u);
    }
    g_fastboot_cache_loaded[0x10C / 4] = 1u;
}

/* 0x0000E6A4: print boot timing summary, sleep, mask IRQs, and jump to image. */
void sub_0000E6A4(const char *hdr)
{
    sub_00008708("\r\nBOOT: loading complete (%d", nu_elapsed_ticks());
    if (hdr) {
        sub_00008708(" ticks), launching <%s> image.\r\n", hdr + 112);
    } else {
        sub_00008708(" ticks), launching image.\r\n");
    }
    record_elapsed_f858();
    nop_f854();
    nu_sleep_task(10u);
    rtos_control_interrupts((unsigned int)-1);
    thunk_13138_b();
}

/* 0x0000ED6C: clear SDRAM word range [start, end) with word stride, returning ticks. */
unsigned int boot_clear_sdram(unsigned int *start, unsigned int *end, unsigned int word_stride)
{
    unsigned int t0;
    unsigned int t1;

    sub_00008708("Clearing SDRAM...");
    t0 = rtos_get_clock();
    while (start < end) {
        *start = 0u;
        start += word_stride;
    }
    t1 = rtos_get_clock();
    sub_00008708("Done.\r\n");
    return t1 - t0;
}

/* 0x0000F1E0: block until battery level is OK. */
void boot_check_battery(void)
{
    sub_00008708("Checking battery level.\r\n");
    if (!batt_is_ok()) {
        sub_00008708("Battery is low - need to charge.\r\n");
        while (!batt_is_ok())
            nu_sleep_task(100u);
    }
    sub_00008708("Battery level is OK.\r\n");
}

/* 0x0000F274: shut down peripherals, configure wake IRQ 16, and trigger power-off. */
void boot_power_off(void)
{
    sub_00008708("Turning device off\n\r");
    boot_d3d8();
    wait_pmu_flag_7180();
    drv15_set_u32_3ed(15u);
    drv15_set_u32_3ed(6u);
    rtos_control_interrupts((unsigned int)-1);
    drv_11cb0_cmd_64();
    vic_clear_all_irqs();
    vic_select_irq(16);
    vic_enable_irq(16);
    gpio_pin28_reset_12();
}

/* 0x0000F338: count down seconds and invoke reboot sequence sub_0000F2C4. */
unsigned int sub_0000F338(unsigned char secs, unsigned short mode, int check_batt)
{
    sub_00008708(g_boot_100_msg);
    while (secs != 0u) {
        sub_00008708("\rRestarting in %d  ", secs);
        secs--;
        nu_sleep_task(100u);
    }
    sub_00008708("\rRestarting now.                           \r\n");
    return sub_0000F2C4(mode, check_batt);
}

/* 0x0000F8B0: compute CRC-32 over buffer with optional byte stride (0 treated as 1). */
unsigned int sub_0000F8B0(const unsigned char *buf, unsigned int len, unsigned int stride)
{
    unsigned int crc = crc32_init();
    unsigned int i;

    if (stride == 0u)
        stride = 1u;
    for (i = 0u; i < len; i += stride)
        crc = crc32_update_byte(crc, buf[i]);
    return crc32_finish(crc);
}

/* 0x0000FDF0: print CPU/AHB/APB clock frequencies in MHz. */
void sub_0000FDF0(void)
{
    unsigned int cpu = drv15_get_3fa_dispatch() / 1000000u;
    unsigned int ahb = drv15_get_3fb_dispatch() / 1000000u;
    unsigned int apb = drv15_get_3fc_dispatch() / 1000000u;

    sub_00008708("Clocks:  CPU = %d MHz AHB = %d MHz APB = %d MHz\r\n\r\n", cpu, ahb, apb);
}

/* 0x0000FF90: validate expected buffer sizes (32, 256, 270) and dispatch sub_0000FF44. */
int sub_0000FF90(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned short a5)
{
    if (a5 != 0x10Eu || a3 != 256u || a1 != 32u)
        return -1;
    return sub_0000FF44(a0, 32u, a2, 256u, a4, 0x10Eu);
}

/* 0x00010178: scan TLV stream for target tag within bound length. */
const unsigned char *sub_00010178(const unsigned char *buf, unsigned int bound, unsigned int target)
{
    const unsigned char *p = buf;

    while (read_be16_mask_100d8(p) != target) {
        if (read_be16_mask_100d8(p) == 0xFFF0u)
            return 0;
        p = sub_00010108(p, (unsigned int)(buf + bound - p));
        if (!p)
            return 0;
    }
    return p;
}

/* 0x000101DC: locate sub-TLV tag 0x2A0 inside bounded container and return payload pointer. */
const unsigned char *sub_000101DC(const unsigned char *buf, unsigned int bound, unsigned short *out_len)
{
    const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)buf);
    unsigned int hlen = asn1_hdr_len_1007c(buf);
    unsigned short vlen = (unsigned short)sub_0000FFD4(buf);
    const unsigned char *found;

    if (vlen > (unsigned short)(bound - hlen))
        return 0;
    found = sub_00010178(payload, bound, 0x2A0u);
    if (!found)
        return 0;
    *out_len = (unsigned short)sub_0000FFD4(found);
    return asn1_skip_hdr_100c0((unsigned char *)found);
}

/* 0x000103F0: find TLV tag 0x80E0 and copy up to 4 bytes into out+96 (len at out+92). */
int sub_000103F0(const unsigned char *buf, unsigned int bound, unsigned char *out)
{
    const unsigned char *found = sub_00010178(buf, bound, 0x80E0u);

    if (found) {
        const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)found);
        unsigned int n = sub_0000FFD4(found);
        if (n >= 4u)
            n = 4u;
        memcpy_thunk(out + 96, payload, n);
        *(unsigned int *)(out + 92) = n;
        return 1;
    } else {
        *(unsigned int *)(out + 92) = 0u;
        return 0;
    }
}

/* 0x00010538: parse dotted version string "a.b.c" into (a<<24)|(b<<16)|c. */
unsigned int sub_00010538(const char *s, unsigned int len)
{
    unsigned int canary = g_var_ec00;
    char buf[100];
    char *dot1, *dot2;
    unsigned int v = 0u;

    if (len <= 99u) {
        memset(buf, 0, 100u);
        memcpy_thunk(buf, s, len);
        dot1 = (char *)memchr_nz((const unsigned char *)buf, 100u, '.');
        if (dot1) {
            unsigned int a, b, c;
            *dot1++ = '\0';
            a = (unsigned int)sub_000152C8(buf);
            dot2 = (char *)memchr_nz((const unsigned char *)dot1, (unsigned int)(buf + 100 - dot1), '.');
            if (dot2) {
                *dot2++ = '\0';
                b = (unsigned int)sub_000152C8(dot1);
                c = (unsigned int)sub_000152C8(dot2);
                v = (a << 24) | ((b & 0xFFu) << 16) | (c & 0xFFFFu);
            }
        }
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return v;
}

/* 0x00010C30: collect hex u16 entries for all TLV tags 0x8010 into out[104..]. */
int sub_00010C30(const unsigned char *buf, unsigned int bound, unsigned char *out)
{
    const unsigned char *p = buf;
    unsigned int rem = bound;

    *(unsigned int *)(out + 100) = 0u;
    for (;;) {
        const unsigned char *found = sub_00010178(p, rem, 0x8010u);
        unsigned int idx;
        if (!found)
            break;
        rem = (unsigned int)(buf + bound - found);
        idx = *(unsigned int *)(out + 100);
        *(unsigned short *)(out + 104 + idx * 2u) =
            hex_str_to_u16(asn1_skip_hdr_100c0((unsigned char *)found), sub_0000FFD4(found));
        *(unsigned int *)(out + 100) = idx + 1u;
        p = sub_00010108(found, rem);
        if (!p)
            break;
    }
    return 1;
}

/* 0x00011B28: register and initialize a driver descriptor, logging OK/FAIL. */
int sub_00011B28(unsigned int *drv, unsigned int arg1, unsigned int arg2)
{
    unsigned int req[10];
    int rc;

    if (!drv)
        return -4;
    if (!drv[0x6C / 4] || !drv[0x70 / 4])
        return -6;
    if (drv[3] != 0u)
        return 0;
    rc = Drv_Create((unsigned char *)(drv + 9), (const char *)drv[0x6C / 4],
                      (unsigned int)Drv_Common_Ioctl);
    if (rc != 0)
        return rc;
    drv[0x40 / 4] = (unsigned int)drv;
    drv[5] = arg1;
    drv[6] = arg2;
    drv[0x50 / 4] = g_var_8360;
    drv[0x58 / 4] = g_misc_id[2];
    req[1] = 0u;
    req[7] = arg1;
    req[0] = 1u;
    req[4] = arg2;
    nu_invoke_cb_16aa0(drv + 9, (unsigned int)req);
    rc = (int)req[2];
    if (rc == 0) {
        drv[3] = 1u;
        call_82c4_if_8360("  OK         ");
    } else {
        nu_delete_driver_16bbc(drv + 9);
        call_82c4_if_8360("  FAIL       ");
    }
    call_82c4_if_8360((const char *)drv[0x6C / 4]);
    call_82c4_if_8360(g_boot_100_msg);
    return rc;
}

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe44;
extern int asn1_object_size(unsigned int a0, unsigned int len, unsigned int tag);
extern unsigned int sub_00019CE8(const unsigned int *obj, unsigned char **pp);
extern void *sub_0001A348(unsigned int *bn, unsigned int words);

/* 0x0000FA40: format 53-byte output via 0x0000F99C and copy tail len-1 bytes into dst. */
void *sub_0000FA40(void *dst, unsigned int len)
{
    unsigned int canary = g_var_ec00;
    unsigned char tmp[56];
    void *ret = dst;

    if (len <= 1u) {
        ret = 0;
    } else {
        int n = (int)(signed char)sub_0000F99C((char *)tmp, 53u);
        memset(dst, 0, len);
        memcpy_thunk(dst, tmp + (1 - (int)len + n), len - 1u);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return ret;
}

/* 0x00013AF8: wrapper forwarding buffer + length to 0x000144D4. */
extern int sub_000144D4(unsigned char *dst, unsigned int len, unsigned int *p0, unsigned int max, unsigned int *p1);

int sub_00013AF8(unsigned char *dst, unsigned int len, unsigned int arg2, unsigned int arg3)
{
    unsigned char tmp;

    if (len == 0u)
        return sub_000144D4(&tmp, arg2, &arg3, 1u, &arg3);
    if (!dst)
        return -1;
    return sub_000144D4(dst, arg2, &arg3, len, &arg3);
}

/* 0x000196C8: look up NCS entry via 0x0001A444 and mark flag if type == 0x102. */
unsigned int *sub_0001A444(const unsigned char *s, int len, unsigned int *ret);

unsigned int *sub_000196C8(unsigned int *ctx, unsigned int key)
{
    unsigned int *entry = sub_0001A444((const unsigned char *)ctx[2], (int)ctx[0], (unsigned int *)key);

    if (!entry) {
        ncs_set_5th_arg(13u, 112u, 107u, (int)"src/ncs_a_int.c", 0x202u);
    } else if (ctx[1] == 0x102u) {
        entry[3] = 1u;
    }
    return entry;
}

/* 0x00019E44: compute ASN.1 encoded size and optionally encode obj into out. */
unsigned int sub_00019E44(const void *obj, unsigned char *out)
{
    unsigned int len;
    unsigned int total;

    if (!obj)
        return 0u;
    len = sub_00019CE8(obj, 0);
    total = (unsigned int)asn1_object_size(0u, len, 2u);
    if (out) {
        sub_000190CC(out, 0u, len, 2u, 0u);
        sub_00019CE8(obj, (unsigned char **)out);
    }
    return total;
}

/* 0x0001A208: free NCS bigint buffer/struct according to ownership flags. */
void sub_0001A208(unsigned int *bn)
{
    if (!bn)
        return;
    if (bn[0] != 0u && !(bn[4] & 2u)) {
        if (Dyn_Deallocate((void *)bn[0]) != 0)
            g_ncs_fe44 = 2u;
    }
    bn[4] |= 0x8000u;
    if (bn[4] & 1u) {
        if (Dyn_Deallocate(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001A274: allocate and initialize a 20-byte NCS bigint header (flags = 1). */
unsigned int *sub_0001A274(void)
{
    unsigned int *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 20u, 0u) == 0) {
        p[4] = 1u;
        p[1] = 0u;
        p[3] = 0u;
        p[2] = 0u;
        p[0] = 0u;
    }
    return p;
}

/* 0x0001A2D4: allocate and clone an NCS bigint word array to (words + 1) words. */
void *sub_0001A2D4(unsigned int *bn_raw, int words)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    void *p;
    void *res = 0;
    unsigned int bytes;

    if (words < 0x1000000 && !(bn->flags & 2)) {
        bytes = (unsigned int)(words + 1) << 2;
        if (Dyn_Allocate(g_ncs_fe40, &p, bytes, 0u) == 0) {
            res = p;
            memset(res, 0, bytes);
            memcpy_thunk(p, bn->d, (unsigned int)bn->top << 2);
        }
    }
    return res;
}

/* 0x0001A560: assign a single 32-bit word value to an NCS bigint. */
int sub_0001A560(unsigned int *bn, unsigned int val)
{
    if ((int)bn[2] <= 0 && !sub_0001A348(bn, 2u))
        return 0;
    bn[1] = 0u;
    bn[3] = 0u;
    *(unsigned int *)bn[0] = val;
    if (*(unsigned int *)bn[0] != 0u) {
        bn[1] = 1u;
        return 1;
    }
    return 1;
}

/* 0x0001A5BC: copy NCS bigint src into dst, growing dst if needed. */
unsigned int *sub_0001A5BC(unsigned int *dst_raw, const unsigned int *src_raw)
{
    struct NcsBn *dst = (struct NcsBn *)dst_raw;
    const struct NcsBn *src = (const struct NcsBn *)src_raw;

    if (dst == src)
        return (unsigned int *)dst;
    if (src->top > dst->dmax && !sub_0001A348((unsigned int *)dst, (unsigned int)src->top))
        return 0;
    memcpy_thunk(dst->d, src->d, (unsigned int)(src->top * 4));
    dst->top = src->top;
    if (dst->top == 0 && dst->d != 0)
        dst->d[0] = 0u;
    dst->neg = src->neg;
    return (unsigned int *)dst;
}

/* 0x0001A67C: zero-wipe and free an NCS bigint buffer and struct. */
void sub_0001A67C(unsigned int *bn)
{
    unsigned int dyn;

    if (!bn)
        return;
    if (bn[0] != 0u) {
        memset((void *)bn[0], 0, bn[2] << 2);
        if (!(bn[4] & 2u)) {
            if (Dyn_Deallocate((void *)bn[0]) != 0)
                g_ncs_fe44 = 2u;
        }
    }
    dyn = bn[4] & 1u;
    memset(bn, 0, 20u);
    if (dyn) {
        if (Dyn_Deallocate(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

extern unsigned int g_nu_caa8[];
extern unsigned int g_nu_f70c;
extern unsigned int g_pool_8488;
extern void run_init_array(void);
extern void sub_00011DDC(void);
extern void init_ec00_once(void);
extern void boot_check_nand(void);
extern void sub_0001A208(unsigned int *bn);
extern unsigned int *Ncs_BnCtx_New(void);
extern int sub_0001C888(void *unused, unsigned int *r, unsigned int *a, unsigned int *b, unsigned int *ctx);
extern int sub_0001BF58(unsigned int *r, unsigned int *a, unsigned int *b);
extern int sub_0001BE50(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int sub_0001BD10(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int sub_0001A008(const unsigned int *a, const unsigned int *b);
extern int ncs_add_lock(int *cnt, int delta, int mode);
extern int asn1_decode_80a0(unsigned int data, unsigned int len, void *out);
extern void sub_00010498(unsigned int data, unsigned int len, unsigned char *out);
extern int Part_Allocate(unsigned int pool, unsigned int *out, unsigned int flags);
extern int Part_Deallocate(void *ptr);
extern volatile unsigned int *get_var_cc5c_addr(void);
extern void *sub_0001A348(unsigned int *bn, unsigned int words);

/* 0x0000977C: run init array, IRQ init, driver init, and boot NAND check. */
void sub_0000977C(void)
{
    run_init_array();
    int r = irq4_dispatch_ff2c();
    if (r != 0)
        sub_00009814(r);
    sub_00011DDC();
    init_ec00_once();
    boot_check_nand();
}

/* 0x00003AAC: reallocate SDRAM init table array and copy count 8-byte pairs. */
void sub_00003AAC(const unsigned int *ctx, unsigned int count, const void *src)
{
    if (g_sdram_init_a618[0] != 0u) {
        Dyn_Deallocate((void *)(g_sdram_init_a618[0]));
        g_sdram_init_a618[0] = 0u;
    }
    g_sdram_init_a618[1] = 0u;
    if (count != 0u) {
        unsigned int bytes = count << 3;
        Dyn_Allocate(
            ctx[5], &g_sdram_init_a618[0], bytes, 0u);
        if (g_sdram_init_a618[0] != 0u) {
            g_sdram_init_a618[1] = count;
            memcpy_thunk((void *)g_sdram_init_a618[0], src, bytes);
        }
    }
}

/* 0x0001033C: parse big-endian u32 pair from TLV tag 0x8080. */
int sub_0001033C(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = sub_00010178((const unsigned char *)data, len, 0x8080u);
    const unsigned char *p;

    if (!tag)
        return 0;
    p = asn1_skip_hdr_100c0((unsigned char *)tag);
    out[8] = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
           | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
    if (sub_0000FFD4(tag) <= 4u) {
        out[9] = 0u;
    } else {
        p = asn1_skip_hdr_100c0((unsigned char *)tag) + 4u;
        out[9] = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
               | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
    }
    return 1;
}

/* 0x00010620: parse version/flag/extra TLV tags 0x8020, 0x10, 0x8220. */
int sub_00010620(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = sub_00010178((const unsigned char *)data, len, 0x8020u);
    const unsigned char *next;

    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = sub_0000FFD4(tag);
        unsigned int v = sub_00010538(p, l);
        out[18] = v;
        out[19] = v;
        next = sub_00010108(tag, data - (unsigned int)tag + len);
        if (next) {
            const unsigned char *tag2 = sub_00010178(next, data - (unsigned int)next + len, 0x8020u);
            if (tag2) {
                const char *p2 = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag2);
                unsigned int l2 = sub_0000FFD4(tag2);
                out[19] = sub_00010538(p2, l2);
            }
        }
    }
    tag = sub_00010178((const unsigned char *)data, len, 0x10u);
    if (tag) {
        int r = sub_00010250(tag, &out[20]);
        if (!r)
            return 0;
    }
    tag = sub_00010178((const unsigned char *)data, len, 0x8220u);
    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = sub_0000FFD4(tag);
        out[21] = sub_00010538(p, l);
    }
    return 1;
}

/* 0x00010CBC: initialize and populate 132-byte TLV descriptor struct. */
int sub_00010CBC(unsigned int data, unsigned int len, unsigned int *out)
{
    int rc = 0;

    memset(out, 0, 132u);
    out[10] = data;
    out[11] = len;
    sub_00010498(data, len, (unsigned char *)out);
    if (sub_0001033C(data, len, out)
        && asn1_decode_80a0(data, len, out)
        && sub_00010620(data, len, out)
        && sub_00010C30((const unsigned char *)data, len, (unsigned char *)out)) {
        sub_000103F0((const unsigned char *)data, len, (unsigned char *)out);
        rc = 1;
    }
    return rc;
}

/* 0x000139B0: allocate from first matching pool in g_range_tbl_ed80. */
unsigned int sub_000139B0(unsigned int size)
{
    int count = (int)g_range_tbl_ed80[0];
    int i;
    unsigned int out;

    if (count <= 0)
        return 0u;
    for (i = 0; i < count; i++) {
        const unsigned int *ent = &g_range_tbl_ed80[1 + i * 5];
        if (size <= ent[4] && Part_Allocate(ent[0], &out, 0u) == 0)
            return out;
    }
    return 0u;
}

/* 0x0001379C: allocate bytes from pool table or fallback pool g_pool_8488. */
unsigned int sub_0001379C(int size)
{
    unsigned int p;
    int r;

    if (size <= 0)
        return 0u;
    p = sub_000139B0((unsigned int)size);
    if (p != 0u)
        return p;
    r = Dyn_Allocate(
        g_pool_8488, &p, (unsigned int)size, 0u);
    if (r == 0)
        return p;
    if (r == -22 || r == -32)
        *get_var_cc5c_addr() = 12u;
    else
        sub_00009814(r);
    return 0u;
}

/* 0x00013A30: look up addr in g_range_tbl_ed80 and invoke Part_Deallocate. */
int sub_00013A30(unsigned int addr)
{
    int count = (int)g_range_tbl_ed80[0];
    int i;

    if (count == 0)
        return -9601;
    for (i = 0; i < count; i++) {
        const unsigned int *ent = &g_range_tbl_ed80[2 + i * 5];
        if (ent[0] <= addr && addr < ent[1]) {
            Part_Deallocate((void *)addr);
            return 0;
        }
    }
    return -9602;
}

/* 0x00018E70: release refcounted NCS object and its 8 child bigints. */
int sub_00018E70(unsigned int *obj)
{
    int i, r;

    if (!obj)
        return 0;
    r = ncs_add_lock((int *)&obj[11], -1, 2);
    if (r > 0)
        return r;
    if (obj[2]) {
        int (*cleanup)(unsigned int *) = *(int (**)(unsigned int *))(obj[2] + 28u);
        if (cleanup) {
            r = cleanup(obj);
            if (!r)
                return 0;
        }
    }
    for (i = 3; i <= 10; i++) {
        if (obj[i])
            sub_0001A67C((unsigned int *)obj[i]);
    }
    if (obj[16]) {
        if (Dyn_Deallocate((void *)(obj[16])) != 0)
            g_ncs_fe44 = 2u;
    }
    r = Dyn_Deallocate((void *)(obj));
    if (r != 0)
        g_ncs_fe44 = 2u;
    return r;
}

/* 0x00018F74: allocate and initialize a 68-byte NCS object with vtable 0x22310. */
unsigned int *sub_00018F74(void)
{
    unsigned int *obj = 0;
    int (*init)(unsigned int *);

    if (Dyn_Allocate(
            g_ncs_fe40, &obj, 68u, 0u) == 0) {
        obj[2] = 0x00022310u;
        obj[0] = 0u;
        obj[1] = 0u;
        obj[3] = 0u;
        obj[4] = 0u;
        obj[5] = 0u;
        obj[6] = 0u;
        obj[7] = 0u;
        obj[8] = 0u;
        obj[9] = 0u;
        obj[10] = 0u;
        obj[11] = 1u;
        obj[13] = 0u;
        obj[14] = 0u;
        obj[15] = 0u;
        obj[16] = 0u;
        obj[12] = *(const unsigned int *)(obj[2] + 32u);
        init = *(int (**)(unsigned int *))(obj[2] + 24u);
        if (init && init(obj) == 0) {
            if (Dyn_Deallocate((void *)(obj)) != 0)
                g_ncs_fe44 = 2u;
            obj = 0;
        }
    }
    return obj;
}

/* 0x0001A348: grow NCS bigint word array to new_words if larger. */
void *sub_0001A348(unsigned int *bn_raw, unsigned int words)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    struct NcsBn *ret = bn;

    if ((int)words > bn->dmax) {
        void *np = sub_0001A2D4(bn_raw, (int)words);
        if (np) {
            if (bn->d != 0 && Dyn_Deallocate(bn->d) != 0)
                g_ncs_fe44 = 2u;
            bn->d = (unsigned int *)np;
            bn->dmax = (int)words;
        } else {
            ret = 0;
        }
    }
    return ret;
}

/* 0x0001C050: signed NCS bigint add (a + b). */
int sub_0001C050(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    int sa = a->neg;

    if (sa == b->neg) {
        if (sub_0001BE50(r_raw, a_raw, b_raw)) {
            r->neg = sa ? 1 : 0;
            return 1;
        }
        return 0;
    }
    if (sa != 0) {
        struct NcsBn *t = a;
        a = b;
        b = t;
    }
    if (sub_0001A008((const unsigned int *)a, (const unsigned int *)b) < 0) {
        if (sub_0001BD10(r_raw, (const unsigned int *)b, (const unsigned int *)a)) {
            r->neg = 1;
            return 1;
        }
        return 0;
    }
    if (sub_0001BD10(r_raw, (const unsigned int *)a, (const unsigned int *)b)) {
        r->neg = 0;
        return 1;
    }
    return 0;
}

/* 0x0001C7DC: free 32 NCS bigints at offset +4 (stride 20) and optionally struct. */
void sub_0001C7DC(unsigned int *ctx)
{
    struct Stream8 *s = (struct Stream8 *)ctx;
    int i;

    if (!s)
        return;
    for (i = 0; i < 32; i++)
        sub_0001A67C((unsigned int *)&s->bns[i]);
    if (ctx[161] & 1u) {
        if (Dyn_Deallocate(ctx) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001D5EC: multiply a*b mod ctx and adjust negative sign by adding m. */
int sub_0001D5EC(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx)
{
    if (!sub_0001C888(0, r, a, m, ctx))
        return 0;
    if (r[3] == 0u)
        return 1;
    if (m[3] != 0u)
        return sub_0001BF58(r, r, m);
    return sub_0001C050(r, r, m);
}

/* 0x0001D8F0: free 3 NCS bigints inside ctx and optionally free ctx. */
void sub_0001D8F0(unsigned int *ctx)
{
    if (!ctx)
        return;
    sub_0001A208(&ctx[0]);
    sub_0001A208(&ctx[5]);
    sub_0001A208(&ctx[10]);
    if (ctx[16] & 1u) {
        if (Dyn_Deallocate((void *)(ctx)) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001E350: multiply NCS bigint by single 32-bit word. */
int sub_0001E350(unsigned int *bn, unsigned int w)
{
    unsigned int carry;

    if (bn[1] != 0u) {
        if (w == 0u)
            return sub_0001A560(bn, 0u) != 0;
        carry = sub_0001C2A4((unsigned int *)bn[0], (const unsigned int *)bn[0], (int)bn[1], w);
        if (carry != 0u) {
            if ((int)bn[1] >= (int)bn[2] && !sub_0001A348(bn, bn[1] + 1u))
                return 0;
            {
                unsigned int *d = (unsigned int *)bn[0];
                int top = (int)bn[1];
                d[top] = carry;
                bn[1] = (unsigned int)(top + 1);
            }
        }
    }
    return 1;
}

/* 0x0001E610: compute a^w? (sub_0001C888(a, w) -> bitlen/val via sub_00019F68). */
int sub_0001E610(unsigned int *a, unsigned int w)
{
    unsigned int tmp1[5], tmp2[5];
    unsigned int *ctx;
    int res = 0;

    zero_20_bytes(tmp1);
    zero_20_bytes(tmp2);
    ctx = Ncs_BnCtx_New();
    if (ctx) {
        if (sub_0001A560(tmp1, w) && sub_0001C888(0, tmp2, a, tmp1, ctx))
            res = sub_00019F68((unsigned int **)tmp2);
        sub_0001C7DC(ctx);
    }
    sub_0001A208(tmp1);
    sub_0001A208(tmp2);
    return res;
}

extern void *sub_00019A48(void *out, const char **p, unsigned int len);
extern int sub_0001DD48(unsigned int *r, const unsigned int *a, const unsigned int *b, struct Stream8 *ctx);
extern int sub_0001E21C(unsigned int *r, const unsigned int *a, struct Stream8 *ctx);
extern int sub_0001D984(unsigned int *r, int a, unsigned int *m, unsigned int *ctx);

/* 0x00010498: extract and right-trim ASCII field from TLV tag 0x8040. */
void sub_00010498(unsigned int data, unsigned int len, unsigned char *out)
{
    unsigned char *dst = out + 112u;
    const unsigned char *tag;

    memset(dst, 0, 17u);
    tag = sub_00010178((const unsigned char *)data, len, 0x8040u);
    if (tag) {
        unsigned int n = sub_0000FFD4(tag);
        if (n > 16u)
            n = 16u;
        memcpy_thunk(dst, asn1_skip_hdr_100c0((unsigned char *)tag), n);
        while (n != 0u) {
            n--;
            if (dst[n] != ' ')
                break;
            dst[n] = 0u;
        }
    } else {
        dst[0] = '?';
    }
}

/* 0x00019C50: decode ASN.1 integer tag and delegate to sub_00019A48. */
void *sub_00019C50(void *out, const char **pp, unsigned int max)
{
    const char *p = *pp;
    int len, tag, xclass;
    void *res;

    if (sub_00019368((unsigned char **)&p, &len, &tag, &xclass, (int)max) & 0x80) {
        ncs_set_5th_arg(13, 128, 101, (int)"src/ncs_a_int.c", 0u);
        return 0;
    }
    if (tag != 2) {
        ncs_set_5th_arg(13, 128, 113, (int)"src/ncs_a_int.c", 0u);
        return 0;
    }
    res = sub_00019A48(out, &p, (unsigned int)len);
    if (res)
        *pp = p;
    return res;
}

/* 0x0001A3A4: set bit index bit_idx in NCS bigint word array, growing as needed. */
int sub_0001A3A4(unsigned int *bn_raw, int bit_idx)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int word = bit_idx / 32;

    if (bn->top <= word) {
        int i;
        if (word >= bn->dmax && !sub_0001A348((unsigned int *)bn, (unsigned int)(word + 1)))
            return 0;
        for (i = bn->top; i < word + 1; i++)
            bn->d[i] = 0u;
        bn->top = word + 1;
    }
    bn->d[word] |= (1u << (bit_idx % 32));
    return 1;
}

/* 0x0001D66C: compute bigint op on ctx stack and apply sub_0001D5EC. */
int sub_0001D66C(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = sub_0001C74C((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = sub_0001E21C((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = sub_0001DD48((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && sub_0001D5EC(r, (unsigned int *)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    sub_0001C798((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001DBE0: compute bigint op on ctx stack and apply sub_0001D984. */
int sub_0001DBE0(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = sub_0001C74C((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = sub_0001E21C((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = sub_0001DD48((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && sub_0001D984(r, (int)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    sub_0001C798((struct Stream8 *)ctx);
    return ok;
}

extern int sub_0001A008(const unsigned int *a, const unsigned int *b);
extern int sub_0001A068(const unsigned int *a, const unsigned int *b);
extern unsigned int sub_0001C528(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
extern int sub_0001BD10(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int sub_0001ECDC(unsigned int *a, unsigned int *b);
extern unsigned int *sub_000187C4(unsigned int **out, const unsigned char **pp, int len);
extern int sub_00018E70(unsigned int *obj);
extern int sub_0001E4A8(unsigned int *bn, unsigned int w);

/* 0x00018074: parse key, allocate output buffer, run sub_00018DFC, free key. */
int sub_00018074(unsigned int err, unsigned int a1, unsigned int a2,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    void *buf = 0;
    int rc;

    g_ncs_fe44 = err;
    sub_000187C4(&key, key_data, key_len);
    if (key) {
        unsigned int sz = (unsigned int)asn1_bitlen_bytes_18e50((unsigned int *)key) + 1u;
        rc = Dyn_Allocate(
            g_ncs_fe40, &buf, sz, 0u);
        if (rc == 0) {
            int n = sub_00018DFC(a2, a1, (unsigned int)buf, (unsigned int *)key, 1u);
            if (n > 0) {
                *out_buf = buf;
                *out_len = n;
                sub_00018E70((unsigned int *)key);
                return 0;
            }
            goto cleanup;
        }
    } else {
        rc = -5255;
    }
cleanup:
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        sub_00018E70((unsigned int *)key);
    return rc;
}

/* 0x0001A444: decode big-endian byte string into NCS bigint. */
unsigned int *sub_0001A444(const unsigned char *s, int len, unsigned int *ret)
{
    struct NcsBn *bn = ret ? (struct NcsBn *)ret : (struct NcsBn *)sub_0001A274();

    if (!bn)
        return 0;
    if (len == 0) {
        bn->top = 0;
        return (unsigned int *)bn;
    }
    if (bn->dmax < ((8 * (len + 6) - 1) >> 5)) {
        if (!sub_0001A348((unsigned int *)bn, (unsigned int)(((8 * (len + 2)) >> 5) + 1)))
            return 0;
    }
    {
        unsigned int words = ((unsigned int)(len - 1) >> 2) + 1u;
        int m = (len - 1) & 3;
        unsigned int acc = 0u;
        int i;

        bn->top = (int)words;
        bn->neg = 0;
        for (i = 0; i < len; i++) {
            acc = (acc << 8) | s[i];
            if (m == 0) {
                words--;
                bn->d[words] = acc;
                acc = 0u;
                m = 3;
            } else {
                m--;
            }
        }
        while (bn->top > 0 && bn->d[bn->top - 1] == 0u)
            bn->top--;
    }
    return (unsigned int *)bn;
}

/* 0x0001BE50: unsigned NCS bigint addition (r = |a| + |b|). */
int sub_0001BE50(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int max_top, min_top, i;
    unsigned int carry;
    unsigned int *rp;
    const unsigned int *ap;

    if (a->top < b->top) {
        const struct NcsBn *t = a;
        a = b;
        b = t;
    }
    max_top = a->top;
    min_top = b->top;
    if (max_top >= r->dmax && !sub_0001A348(r_raw, (unsigned int)(max_top + 1)))
        return 0;
    r->top = max_top;
    carry = sub_0001C528(r->d, a->d, b->d, min_top);
    ap = a->d + min_top;
    rp = r->d + min_top;
    i = min_top;
    if (carry != 0u) {
        while (i < max_top) {
            unsigned int v = *ap++;
            i++;
            *rp++ = v + 1u;
            if (v + 1u >= v) {
                carry = 0u;
                break;
            }
        }
        if (carry != 0u && i >= max_top) {
            *rp++ = 1u;
            r->top++;
        }
    }
    if (rp != ap) {
        while (i < max_top) {
            *rp++ = *ap++;
            i++;
        }
    }
    r->neg = 0;
    return 1;
}

/* 0x0001BF58: signed NCS bigint subtraction (r = a - b). */
int sub_0001BF58(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    int neg = a->neg;
    int max_top;

    if (neg != b->neg) {
        if (sub_0001BE50(r_raw, a_raw, b_raw)) {
            r->neg = neg;
            return 1;
        }
        return 0;
    }
    if (neg) {
        struct NcsBn *t = a;
        a = b;
        b = t;
    }
    max_top = a->top < b->top ? b->top : a->top;
    if (max_top > r->dmax && !sub_0001A348(r_raw, (unsigned int)max_top))
        return 0;
    if (sub_0001A008((const unsigned int *)a, (const unsigned int *)b) >= 0) {
        if (sub_0001BD10(r_raw, (const unsigned int *)a, (const unsigned int *)b)) {
            r->neg = 0;
            return 1;
        }
        return 0;
    }
    if (sub_0001BD10(r_raw, (const unsigned int *)b, (const unsigned int *)a)) {
        r->neg = 1;
        return 1;
    }
    return 0;
}

/* 0x0001E3D4: add single u32 word to signed NCS bigint. */
int sub_0001E3D4(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i = 0;

    if (bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = sub_0001E4A8(bn_raw, w);
        if (!((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0))
            bn->neg = !bn->neg;
        return r;
    }
    if (bn->top >= bn->dmax && !sub_0001A348(bn_raw, (unsigned int)(bn->top + 1)))
        return 0;
    for (;;) {
        unsigned int v = (i < bn->top) ? (bn->d[i] + w) : w;
        bn->d[i] = v;
        if (w <= v)
            break;
        w = 1u;
        i++;
    }
    if (i >= bn->top)
        bn->top++;
    return 1;
}

/* 0x0001E4A8: subtract single u32 word from signed NCS bigint. */
int sub_0001E4A8(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int is_zero = (bn->top == 0) || (bn->top == 1 && bn->d[0] == 0u);
    int i;

    if (is_zero || bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = sub_0001E3D4(bn_raw, w);
        bn->neg = 1;
        return r;
    }
    if (bn->top == 1 && bn->d[0] < w) {
        bn->d[0] = w - bn->d[0];
        bn->neg = 1;
        return 1;
    }
    for (i = 0; ; i++) {
        unsigned int v = bn->d[i];
        bn->d[i] = v - w;
        if (v >= w)
            break;
        w = 1u;
    }
    if (bn->d[i] == 0u && i == bn->top - 1)
        bn->top = i;
    return 1;
}

/* 0x0001EE20: compute GCD of two NCS bigints via sub_0001ECDC. */
int sub_0001EE20(unsigned int *r_raw, const unsigned int *a, const unsigned int *b, struct Stream8 *ctx)
{
    struct NcsBn *t1, *t2;
    void *g;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    t1 = (struct NcsBn *)sub_0001C74C(ctx);
    t2 = (struct NcsBn *)sub_0001C74C(ctx);
    if (t1 && t2 && sub_0001A5BC(t1, a) && sub_0001A5BC(t2, b)) {
        t1->neg = 0;
        t2->neg = 0;
        if (sub_0001A068((const unsigned int *)t1, (const unsigned int *)t2) < 0) {
            struct NcsBn *tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        g = sub_0001ECDC((unsigned int *)t1, (unsigned int *)t2);
        if (g && sub_0001A5BC(r_raw, g))
            ok = 1;
    }
    sub_0001C798(ctx);
    return ok;
}

extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern void nu_set_fe44_on_9e48(void *p);
extern int nu_stub_zero_18380(void);
extern int nu_stub_zero_183dc(void);
extern int sub_0001DE7C(unsigned int *r, const unsigned int *a, int n);
extern int sub_0001DFE0(unsigned int *r, const unsigned int *a, int n);

/* 0x00010D74: parse full TLV header descriptor via sub_00010CBC and sub-tags. */
int sub_00010D74(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag;

    if (!sub_00010CBC(data, len, out))
        return 0;
    tag = sub_00010178((const unsigned char *)data, len, 0x8000u);
    if (!tag)
        return 0;
    out[0] = asn1_hdr_len_1007c(tag) + sub_0000FFD4(tag) + 2u;
    tag = sub_00010178((const unsigned char *)data, len, 0x8200u);
    if (tag) {
        out[6] = sub_0000FFD4(tag);
        out[5] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    } else {
        out[6] = 0u;
        out[5] = 0u;
    }
    tag = sub_00010178((const unsigned char *)data, len, 0x8210u);
    if (tag) {
        const unsigned char *p = asn1_skip_hdr_100c0((unsigned char *)tag);
        out[7] = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
               | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
    } else {
        out[7] = 0u;
    }
    if (out[6] != 0u) {
        unsigned int off = out[6] + out[5] + 6u;
        out[3] = out[0] - off;
        out[1] = off;
    } else {
        tag = sub_00010178((const unsigned char *)data, len, 0x8070u);
        if (!tag)
            return 0;
        out[3] = sub_0000FFD4(tag);
        out[1] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    }
    out[10] = data;
    out[11] = out[6] != 0u ? out[5] : out[1];
    return 1;
}

/* 0x00018654: measure and DER-encode a 2-bigint SEQUENCE (p, q). */
int sub_00018654(const unsigned int *obj, unsigned char **pp)
{
    unsigned int *pair[2];
    int i, max_len = 0, body_len = 0, total;

    if (!obj)
        return 0;
    pair[0] = (unsigned int *)obj[3];
    pair[1] = (unsigned int *)obj[4];
    for (i = 0; i < 2; i++) {
        int bits = sub_00019F3C(pair[i]);
        int bytes = bits ? (bits / 8 + 1) : 0;
        int tag = pair[i][3] ? 258 : 2;
        if (bytes > max_len)
            max_len = bytes;
        body_len += asn1_object_size(0u, (unsigned int)bytes, (unsigned int)tag);
    }
    total = asn1_object_size(1u, (unsigned int)body_len, 16u);
    if (pp) {
        unsigned char *cur = *pp;
        unsigned char *tmp = 0;
        unsigned int item[2];
        sub_000190CC(&cur, 1, body_len, 16, 0);
        item[1] = 2u;
        if (Dyn_Allocate(
                g_ncs_fe40, &tmp, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        item[0] = (unsigned int)sub_00019FAC(pair[0], tmp);
        sub_00019E44(item, 0);
        item[0] = (unsigned int)sub_00019FAC(pair[1], tmp);
        sub_00019E44(item, 0);
        if (Dyn_Deallocate((void *)(tmp)) != 0)
            g_ncs_fe44 = 2u;
        *pp = cur;
    }
    return total;
}

/* 0x000198E8: decode DER INTEGER into ASN.1 string struct. */
unsigned int *sub_000198E8(unsigned int **out_pp, char **pp, int max_len)
{
    unsigned int *obj;
    char *p;
    int len, tag, xclass;
    unsigned char *buf;

    if (!out_pp || !(obj = *out_pp)) {
        obj = (unsigned int *)sub_00019304(2);
        if (!obj)
            return 0;
        obj[1] = 2u;
    }
    p = *pp;
    if (sub_00019368((unsigned char **)&p, &len, &tag, &xclass, max_len) & 0x80) {
        ncs_set_5th_arg(13, 280, 101, (int)"src/ncs_a_int.c", 0u);
        if (!out_pp || *out_pp != obj)
            nu_free_pair_192d4(obj);
        return 0;
    }
    if (tag != 2) {
        ncs_set_5th_arg(13, 280, 113, (int)"src/ncs_a_int.c", 0u);
        if (!out_pp || *out_pp != obj)
            nu_free_pair_192d4(obj);
        return 0;
    }
    buf = (unsigned char *)nu_alloc_17af0((unsigned int)(len + 1));
    if (!buf) {
        ncs_set_5th_arg(13, 280, 33, (int)"src/ncs_a_int.c", 0u);
        if (!out_pp || *out_pp != obj)
            nu_free_pair_192d4(obj);
        return 0;
    }
    obj[1] = 2u;
    if (len != 0) {
        if (*p == 0 && len != 1) {
            p++;
            len--;
        }
        memcpy_thunk(buf, p, (unsigned int)len);
        p += len;
    }
    if (obj[2])
        nu_set_fe44_on_9e48((void *)obj[2]);
    obj[2] = (unsigned int)buf;
    obj[0] = (unsigned int)len;
    if (out_pp)
        *out_pp = obj;
    *pp = p;
    return obj;
}

/* 0x00019CE8: encode ASN.1 INTEGER value bytes (two's complement if negative). */
unsigned int sub_00019CE8(const unsigned int *obj, unsigned char **pp)
{
    const unsigned char *data;
    int len, neg, pad, total;

    if (!obj)
        return 0u;
    data = (const unsigned char *)obj[2];
    if (!data)
        return 0u;
    len = (int)obj[0];
    neg = (int)(obj[1] & 0x100u);
    if (len == 0) {
        if (pp) {
            *(*pp)++ = 0u;
        }
        return 1u;
    }
    if (!neg && data[0] > 0x7Fu) {
        pad = 1;
    } else if (neg && (data[0] > 0x80u || (data[0] == 0x80u && len > 1))) {
        int all_zero = 1;
        if (data[0] == 0x80u) {
            int i;
            for (i = 1; i < len; i++) {
                if (data[i] != 0u) {
                    all_zero = 0;
                    break;
                }
            }
        } else {
            all_zero = 0;
        }
        pad = all_zero ? 0 : 1;
    } else {
        pad = 0;
    }
    total = len + pad;
    if (pp) {
        unsigned char *dst = *pp;
        if (pad)
            *dst++ = neg ? 0xFFu : 0x00u;
        if (neg) {
            int rem = len;
            unsigned char *d = dst + len - 1;
            const unsigned char *s = data + len - 1;
            while (rem > 0 && *s == 0u) {
                *d-- = 0u;
                s--;
                rem--;
            }
            if (rem > 0) {
                *d-- = (unsigned char)(-(int)*s--);
                rem--;
                while (rem-- > 0)
                    *d-- = (unsigned char)(~*s--);
            }
        } else {
            memcpy_thunk(dst, data, (unsigned int)len);
        }
        *pp += total;
    }
    return (unsigned int)total;
}

/* 0x0001BBA4: RSA-OAEP encode message into em[0..em_len-1]. */
int sub_0001BBA4(unsigned char *em, int em_len, const unsigned char *msg, int msg_len)
{
    int db_len, i, pad_end;
    unsigned char *mask = 0;
    unsigned char seed_mask[20];

    if (em_len - 41 <= msg_len || em_len - 1 <= 40)
        return 0;
    db_len = em_len - 21;
    if (Dyn_Allocate(
            g_ncs_fe40, &mask, (unsigned int)db_len, 0u) != 0)
        return 0;
    em[0] = 0u;
    if (nu_stub_zero_18380() == 0)
        return 0;
    pad_end = em_len - 1 - msg_len;
    memset(em + 41, 0, (unsigned int)(pad_end - 41));
    em[pad_end] = 1u;
    memcpy_thunk(em + 21 + db_len - msg_len, msg, (unsigned int)msg_len);
    if (nu_stub_zero_183dc() <= 0)
        return 0;
    sub_0001B908(mask, db_len, em + 1, 20);
    for (i = 0; i < db_len; i++)
        em[21 + i] ^= mask[i];
    sub_0001B908(seed_mask, 20, em + 21, db_len);
    for (i = 0; i < 20; i++)
        em[1 + i] ^= seed_mask[i];
    if (Dyn_Deallocate((void *)(mask)) != 0)
        g_ncs_fe44 = 2u;
    return 1;
}

/* 0x0001BD10: unsigned NCS bigint subtraction (r = a - b, requires |a| >= |b|). */
int sub_0001BD10(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int max_top = a->top;
    int min_top = b->top;
    unsigned int *rp;
    const unsigned int *ap, *bp;
    int borrow = 0, i;

    if (max_top < min_top)
        return 0;
    if (max_top > r->dmax && !sub_0001A348(r_raw, (unsigned int)max_top))
        return 0;
    ap = a->d;
    bp = b->d;
    rp = r->d;
    for (i = 0; i < min_top; i++) {
        unsigned int av = ap[i], bv = bp[i];
        if (!borrow) {
            rp[i] = av - bv;
            borrow = av < bv;
        } else {
            rp[i] = av - 1u - bv;
            borrow = av <= bv;
        }
    }
    if (borrow) {
        while (i < max_top) {
            unsigned int av = ap[i];
            rp[i] = av - 1u;
            i++;
            if (av != 0u)
                break;
        }
    }
    if (i < max_top)
        memcpy_thunk(&rp[i], &ap[i], (unsigned int)(4 * (max_top - i)));
    r->top = max_top;
    r->neg = 0;
    while (r->top > 0 && rp[r->top - 1] == 0u)
        r->top--;
    return 1;
}

/* 0x0001DD48: signed NCS bigint multiplication (r = a * b). */
int sub_0001DD48(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw, struct Stream8 *ctx)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    struct NcsBn *dst;
    int na = a->top;
    int nb = b->top;
    int ok = 0;

    if (na == 0 || nb == 0)
        return sub_0001A560(r_raw, 0u) != 0;
    ncs_stream_push((struct NcsStream *)ctx);
    if (r_raw == a_raw || r_raw == b_raw) {
        dst = (struct NcsBn *)sub_0001C74C(ctx);
        if (!dst)
            goto done;
    } else {
        dst = (struct NcsBn *)r_raw;
    }
    dst->neg = a->neg ^ b->neg;
    if (na + nb > dst->dmax && !sub_0001A348((unsigned int *)dst, (unsigned int)(na + nb)))
        goto done;
    dst->top = na + nb;
    sub_0001DC74(dst->d, a->d, na, b->d, nb);
    while (dst->top > 0 && dst->d[dst->top - 1] == 0u)
        dst->top--;
    if ((unsigned int *)dst == r_raw || sub_0001A5BC(r_raw, dst))
        ok = 1;
done:
    sub_0001C798(ctx);
    return ok;
}

/* 0x0001DE7C: right-shift NCS bigint by n bits. */
int sub_0001DE7C(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int nw = n >> 5;
    int nb = n & 31;
    int na = a->top;
    int out_n, i;
    const unsigned int *ap;
    unsigned int *rp;

    if (nw > na || na == 0)
        return sub_0001A560(r_raw, 0u) != 0;
    if (r_raw == a_raw) {
        if (n == 0)
            return 1;
    } else {
        r->neg = a->neg;
        if (na - nw >= r->dmax && !sub_0001A348(r_raw, (unsigned int)(na - nw + 1)))
            return 0;
    }
    out_n = na - nw;
    r->top = out_n;
    ap = a->d + nw;
    rp = r->d;
    if (nb != 0) {
        unsigned int cur = ap[0];
        for (i = 1; i < out_n; i++) {
            unsigned int next = ap[i];
            rp[i - 1] = (cur >> nb) | (next << (32 - nb));
            cur = next;
        }
        rp[out_n - 1] = cur >> nb;
        rp[out_n] = 0u;
    } else {
        for (i = 0; i <= out_n; i++)
            rp[i] = ap[i];
        rp[out_n + 1] = 0u;
    }
    while (r->top > 0 && rp[r->top - 1] == 0u)
        r->top--;
    return 1;
}

/* 0x0001DFE0: left-shift NCS bigint by n bits. */
int sub_0001DFE0(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int nw = n >> 5;
    int nb = n & 31;
    int na = a->top;
    int i;
    const unsigned int *ap;
    unsigned int *rp;

    r->neg = a->neg;
    if (nw + na >= r->dmax && !sub_0001A348(r_raw, (unsigned int)(nw + na + 1)))
        return 0;
    ap = a->d;
    rp = r->d;
    rp[nw + na] = 0u;
    if (nb != 0) {
        for (i = na - 1; i >= 0; i--) {
            unsigned int v = ap[i];
            rp[i + nw + 1] |= v >> (32 - nb);
            rp[i + nw] = v << nb;
        }
    } else {
        for (i = na - 1; i >= 0; i--)
            rp[i + nw] = ap[i];
    }
    memset(rp, 0, (unsigned int)(4 * nw));
    r->top = na + nw + 1;
    while (r->top > 0 && rp[r->top - 1] == 0u)
        r->top--;
    return 1;
}

/* 0x0001E21C: square NCS bigint (r = a^2). */
int sub_0001E21C(unsigned int *r_raw, const unsigned int *a_raw, struct Stream8 *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int n = a->top;
    struct NcsBn *dst, *tmp_bn;
    unsigned int stack_tmp[16];
    unsigned int *tmp_buf;
    int ok = 0;

    if (n <= 0) {
        r->top = 0;
        return 1;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    dst = (a_raw == r_raw) ? (struct NcsBn *)sub_0001C74C(ctx) : r;
    tmp_bn = (struct NcsBn *)sub_0001C74C(ctx);
    if (!dst || !tmp_bn)
        goto done;
    if (2 * n >= dst->dmax && !sub_0001A348((unsigned int *)dst, (unsigned int)(2 * n + 1)))
        goto done;
    if (n == 4 || n == 8) {
        tmp_buf = stack_tmp;
    } else {
        if (2 * n > tmp_bn->dmax && !sub_0001A348((unsigned int *)tmp_bn, (unsigned int)(2 * n)))
            goto done;
        tmp_buf = tmp_bn->d;
    }
    sub_0001E144(dst->d, a->d, n, tmp_buf);
    dst->top = 2 * n;
    dst->neg = 0;
    if (dst->d[2 * n - 1] == 0u)
        dst->top = 2 * n - 1;
    if (dst == r || sub_0001A5BC(r_raw, dst))
        ok = 1;
done:
    sub_0001C798(ctx);
    return ok;
}

/* 0x0001ECDC: binary GCD of two positive NCS bigints (a, b). */
int sub_0001ECDC(unsigned int *a, unsigned int *b)
{
    int shift = 0;

    for (;;) {
        int bzero = (b[1] == 0u) || (b[1] == 1u && ((unsigned int *)b[0])[0] == 0u);
        if (bzero)
            break;
        if ((int)a[1] > 0 && (((unsigned int *)a[0])[0] & 1u)) {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!sub_0001BF58(a, a, b))
                    return 0;
                if (!sub_0001DE7C(a, a, 1))
                    return 0;
            } else {
                if (!sub_0001DE7C(b, b, 1))
                    return 0;
            }
            if (sub_0001A068(a, b) < 0) {
                unsigned int *t = a;
                a = b;
                b = t;
            }
        } else {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!sub_0001DE7C(a, a, 1))
                    return 0;
                if (sub_0001A068(a, b) < 0) {
                    unsigned int *t = a;
                    a = b;
                    b = t;
                }
            } else {
                if (!sub_0001DE7C(a, a, 1) || !sub_0001DE7C(b, b, 1))
                    return 0;
                shift++;
            }
        }
    }
    if (shift != 0 && !sub_0001DFE0(a, a, shift))
        return 0;
    return (int)a;
}

extern int sub_00003240(const void *data, unsigned int len, void *out, unsigned int *out_len);
extern unsigned char *(*g_cb_a5dc)(unsigned int data, unsigned int len);
extern unsigned char *(*g_cb_a5e0)(unsigned int data, unsigned int len);
extern int sub_000107A4(int expected_tag, unsigned int data, unsigned int len);
extern const unsigned char *auth_get_root_table(void);
extern const unsigned char *auth_get_entry(unsigned int idx);
extern unsigned short auth_entry_size(void);
extern int sha256_reset_153c(unsigned char *ctx);
extern int sub_00001388(unsigned char *ctx, const unsigned char *data, unsigned int len);
extern int sub_00001420(unsigned char *ctx, void *out, unsigned int *out_len);
extern unsigned int *sub_00018C1C(unsigned int **out_pp, const unsigned char **pp, int max_len);
extern int memcmp(const void *a, const void *b, unsigned int n);

/* 0x000032B0: verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
int sub_000032B0(unsigned char *buf, unsigned int *len_io)
{
    unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask_100d8(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len_1007c(buf) + sub_0000FFD4(buf) + 2u;
        if (total <= *len_io) {
            sub_00003240(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_cb_a5dc((unsigned int)buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_cb_a5e0((unsigned int)buf, *len_io);
                    if (cert) {
                        unsigned int cert_rem = (unsigned int)buf - (unsigned int)cert + *len_io;
                        if (sub_000107A4(832, (unsigned int)cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr_100c0(sig_tlv);
                            if (sig && sub_0000FFD4(sig_tlv) == 256u) {
                                unsigned short key_len = 0u;
                                const unsigned char *key = sub_000101DC(cert, cert_rem, &key_len);
                                if (key && (unsigned char)sub_0000FF90((unsigned int)hash, (unsigned short)hash_len,
                                                                       (unsigned int)sig, 256u, (unsigned int)key, key_len) == 0u) {
                                    memset(buf + total, 0xFF, *len_io - total);
                                    *len_io = total;
                                    ok = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (guard != g_var_ec00)
        panic_code_16();
    return ok;
}

/* 0x000107A4: verify signed TLV certificate/header with SHA-256 and RSA key table. */
int sub_000107A4(int expected_tag, unsigned int data, unsigned int len)
{
    unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char ctx[72];
    unsigned char hash[32];
    int ok = 0;
    int tag_val = (int)read_be16_mask_100d8((const unsigned char *)data);

    if (tag_val == expected_tag) {
        const unsigned char *end = sub_00010108((const unsigned char *)data, len);
        if (end) {
            const unsigned char *sig_tlv = sub_00010178((const unsigned char *)data, len, 656u);
            if (sig_tlv) {
                unsigned short sig_len = (unsigned short)sub_0000FFD4(sig_tlv);
                if (sub_00010108(sig_tlv, len - ((unsigned int)sig_tlv - data)) != 0) {
                    const unsigned char *sig = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
                    const unsigned char *key;
                    if (stub_zero_df6c() != 0 || tag_val != 832) {
                        key = auth_get_root_table();
                    } else {
                        const unsigned char *inner = asn1_skip_hdr_100c0((unsigned char *)data);
                        unsigned short inner_len = (unsigned short)sub_0000FFD4((const unsigned char *)data);
                        const unsigned char *idx_tlv = sub_00010178(inner, inner_len, 624u);
                        unsigned int idx = 0u;
                        if (idx_tlv && sub_0000FFD4(idx_tlv) == 1u)
                            idx = *asn1_skip_hdr_100c0((unsigned char *)idx_tlv);
                        key = auth_get_entry(idx);
                    }
                    if (key) {
                        unsigned short key_len = auth_entry_size();
                        sha256_reset_153c(ctx);
                        sub_00001388(ctx, (const unsigned char *)data, (unsigned int)end - data);
                        sub_00001420(ctx, hash, &hash_len);
                        ok = (sub_0000FF90((unsigned int)hash, (unsigned short)hash_len, (unsigned int)sig, sig_len, (unsigned int)key, key_len) & 0x80) == 0;
                    }
                }
            }
        }
    }
    if (guard != g_var_ec00)
        panic_code_16();
    return ok;
}

/* 0x00017EF8: verify RSA PKCS#1 v1.5 signature digest against expected algorithm/digest. */
int sub_00017EF8(int nid, const unsigned char *digest, int digest_len,
                 unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *buf = 0;
    void **seq;
    int rc = -5255;

    sub_00018C1C((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key && sig_len == (unsigned int)asn1_bitlen_bytes_18e50((unsigned int *)key)
        && Dyn_Allocate(
               g_ncs_fe40, &buf, sig_len, 0u) == 0) {
        int n = sub_00018E34(sig_len, sig, (unsigned int)buf, (unsigned int *)key, 1u);
        if (n > 0) {
            unsigned char *p = buf;
            void **(*volatile d4_fn)(int, unsigned char **, int) = (void *)(unsigned int)nu_stub_zero_183d4;
            int (*volatile f4_fn)(void *) = (void *)(unsigned int)nu_stub_zero_18404;
            void (*volatile nop_fn)(void *) = (void *)(unsigned int)nu_nop_183c8;
            seq = d4_fn(0, &p, n);
            if (seq) {
                int alg = f4_fn(*(void **)seq[0]);
                if (alg == nid || (nid == 10 && alg == 8) || (nid == 1012 && alg == 1013)) {
                    const unsigned int *os = (const unsigned int *)seq[1];
                    if ((int)os[0] == digest_len && memcmp(digest, (const void *)os[2], (unsigned int)digest_len) == 0)
                        rc = 0;
                    else
                        rc = -5257;
                }
                nop_fn(seq);
            }
        }
    }
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        sub_00018E70((unsigned int *)key);
    return rc;
}

/* 0x00018160: DER-wrap digest in DigestInfo and sign with RSA private key. */
int sub_00018160(int nid, const void *digest, int digest_len,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *buf = 0;
    int rc = -5255;

    sub_000187C4(&key, key_data, key_len);
    if (key) {
        unsigned int alg_info[4];
        unsigned int os[4];
        unsigned int param[2];
        unsigned int di[2];
        unsigned int (*volatile fc_fn)(int) = (void *)(unsigned int)nu_stub_zero_183fc;
        int (*volatile cc_fn)(void *, unsigned char **) = (void *)(unsigned int)nu_stub_zero_183cc;
        alg_info[0] = fc_fn(nid);
        if (alg_info[0] && *(unsigned int *)(alg_info[0] + 12u) != 0u) {
            int der_len, ksz;
            param[0] = 5u;
            param[1] = 0u;
            *(unsigned int *)(alg_info[0] + 4u) = (unsigned int)param;
            di[0] = (unsigned int)alg_info;
            di[1] = (unsigned int)os;
            os[0] = (unsigned int)digest_len;
            os[2] = (unsigned int)digest;
            der_len = cc_fn(di, 0);
            ksz = asn1_bitlen_bytes_18e50((unsigned int *)key);
            if (ksz - 10 > der_len) {
                rc = Dyn_Allocate(
                    g_ncs_fe40, &buf, (unsigned int)(ksz + 1), 0u);
                if (rc == 0) {
                    unsigned char *p = buf;
                    int n;
                    cc_fn(di, &p);
                    n = sub_00018DFC((unsigned int)der_len, (unsigned int)buf, (unsigned int)buf, (unsigned int *)key, 1u);
                    if (n > 0) {
                        *out_buf = buf;
                        *out_len = n;
                        sub_00018E70((unsigned int *)key);
                        return 0;
                    }
                }
            }
        }
    }
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        sub_00018E70((unsigned int *)key);
    return rc;
}

/* 0x00018488: measure and DER-encode an RSA private key SEQUENCE (version + 8 bigints). */
int sub_00018488(const unsigned int *obj, unsigned char **pp)
{
    unsigned int *fields[8];
    unsigned int item[2];
    unsigned char ver;
    int i, max_len = 0, body_len, total;

    if (!obj)
        return 0;
    for (i = 0; i < 8; i++)
        fields[i] = (unsigned int *)obj[3 + i];
    ver = (unsigned char)(obj[1] & 0x7Fu);
    item[0] = 1u;
    item[1] = 2u;
    body_len = (int)sub_00019E44(item, 0);
    for (i = 0; i < 8; i++) {
        int bits = sub_00019F3C(fields[i]);
        int bytes = bits ? (bits / 8 + 1) : 0;
        int tag = fields[i][3] ? 258 : 2;
        if (bytes > max_len)
            max_len = bytes;
        body_len += asn1_object_size(0u, (unsigned int)bytes, (unsigned int)tag);
    }
    total = asn1_object_size(1u, (unsigned int)body_len, 16u);
    if (pp) {
        unsigned char *cur = *pp;
        unsigned char *tmp = (unsigned char *)&ver;
        sub_000190CC(&cur, 1, body_len, 16, 0);
        sub_00019E44(item, 0);
        if (Dyn_Allocate(
                g_ncs_fe40, &tmp, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 8; i++) {
            item[0] = (unsigned int)sub_00019FAC(fields[i], tmp);
            sub_00019E44(item, 0);
        }
        if (Dyn_Deallocate((void *)(tmp)) != 0)
            g_ncs_fe44 = 2u;
        *pp = cur;
    }
    return total;
}

extern unsigned int g_ncs_sem1_fdf0;
extern void *Ncs_MontCtx_New(void);
extern int sub_0001E6B4(unsigned int *r, const unsigned int *a, const unsigned int *m, unsigned int *ctx);
extern int sub_0001D72C(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
extern int sub_0001B9D0(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);

/* 0x00018C1C: DER-decode RSA public key (n, e) SEQUENCE. */
unsigned int *sub_00018C1C(unsigned int **out_pp, const unsigned char **pp, int max_len)
{
    unsigned int *rsa;
    int ctx[8];
    unsigned int *os = 0;
    int rem = max_len;
    const unsigned char *start;

    ctx[2] = -1;
    ctx[6] = (int)(*pp + max_len);
    ctx[0] = (int)*pp;
    ctx[4] = 0;
    if (!out_pp || !(rsa = *out_pp)) {
        rsa = sub_00018F74();
        if (!rsa)
            return 0;
    }
    if (!sub_000194A0(ctx, &rem))
        goto err;
    start = (const unsigned char *)ctx[0];
    if (!sub_00019C50(&os, (const char **)&ctx[0], (unsigned int)ctx[6]))
        goto err;
    ctx[6] = (int)((start + ctx[6]) - (const unsigned char *)ctx[0]);
    rsa[3] = (unsigned int)sub_0001A444((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    start = (const unsigned char *)ctx[0];
    if (!sub_00019C50(&os, (const char **)&ctx[0], (unsigned int)ctx[6]))
        goto err;
    ctx[6] = (int)((start + ctx[6]) - (const unsigned char *)ctx[0]);
    rsa[4] = (unsigned int)sub_0001A444((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    nu_free_pair_192d4((void **)os);
    os = 0;
    if (!sub_00019218(ctx))
        goto err;
    *pp = (const unsigned char *)ctx[0];
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (!out_pp || *out_pp != rsa)
        sub_00018E70(rsa);
    if (os)
        nu_free_pair_192d4((void **)os);
    return 0;
}

/* 0x0001ACC4: RSA public encrypt / pad (PKCS#1 v1.5 or no-padding). */
int sub_0001ACC4(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1;

    zero_20_bytes(bn_in);
    zero_20_bytes(bn_out);
    ctx = Ncs_BnCtx_New();
    if (!ctx)
        goto done;
    ksz = (sub_00019F3C((void *)rsa[3]) + 7) >> 3;
    if (Dyn_Allocate(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !sub_0001A444(from, flen, bn_in))
        goto cleanup;
    if (sub_0001A008(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if (rsa[13] == 0u && (rsa[12] & 2u)) {
        unsigned int *mont = (unsigned int *)Ncs_MontCtx_New();
        if (!mont)
            goto cleanup;
        if (!sub_0001D72C(mont, (unsigned int *)rsa[3], ctx)) {
            sub_0001D8F0(mont);
            goto cleanup;
        }
        if (rsa[13] == 0u) {
            if (Sem_Obtain(&g_ncs_sem1_fdf0, -1) != 0)
                return -1;
            if (rsa[13] == 0u) {
                rsa[13] = (unsigned int)mont;
                mont = 0;
            }
            if (Sem_Release(&g_ncs_sem1_fdf0) != 0)
                return -1;
        }
        if (mont)
            sub_0001D8F0(mont);
    }
    {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        if (!mod_exp(bn_out, bn_in, rsa[4], rsa[3], ctx, rsa[13]))
            goto cleanup;
    }
    {
        int n = sub_00019FAC(bn_out, buf);
        if (pad == 1)
            rc = sub_0001B6E0(to, ksz, buf, n, ksz);
        else if (pad == 3)
            rc = sub_0001B8B0(to, ksz, buf, n, (unsigned int)ksz);
    }
cleanup:
    sub_0001C7DC(ctx);
done:
    sub_0001A67C(bn_in);
    sub_0001A67C(bn_out);
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001AEF0: RSA private decrypt / unpad (PKCS#1, SSLv23, raw, OAEP). */
int sub_0001AEF0(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1, ok;

    zero_20_bytes(bn_in);
    zero_20_bytes(bn_out);
    ctx = Ncs_BnCtx_New();
    if (!ctx)
        goto done;
    ksz = (sub_00019F3C((void *)rsa[3]) + 7) >> 3;
    if (Dyn_Allocate(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !sub_0001A444(from, flen, bn_in))
        goto cleanup;
    if (sub_0001A008(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if ((rsa[12] & 0x20u) == 0u
        && (!rsa[6] || !rsa[7] || !rsa[8] || !rsa[9] || !rsa[10])) {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        ok = mod_exp(bn_out, bn_in, rsa[5], rsa[3], ctx, 0u);
    } else {
        int (*crt_exp)(unsigned int *, unsigned int *, unsigned int *) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int *))(rsa[2] + 16u);
        ok = crt_exp(bn_out, bn_in, rsa);
    }
    if (ok) {
        int n = sub_00019FAC(bn_out, buf);
        switch (pad) {
        case 1: rc = sub_0001B660(to, ksz, buf, n, ksz); break;
        case 2: rc = sub_0001B5B8(to, ksz, buf, n, ksz); break;
        case 3: rc = sub_0001B8B0(to, ksz, buf, n, (unsigned int)ksz); break;
        case 4: rc = sub_0001B9D0(to, ksz, buf, n, ksz); break;
        default: break;
        }
    }
cleanup:
    sub_0001C7DC(ctx);
done:
    sub_0001A67C(bn_in);
    sub_0001A67C(bn_out);
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001B9D0: RSA-OAEP unpad message from em[0..em_len-1] into out[0..out_len-1]. */
int sub_0001B9D0(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num)
{
    int db_len, pad_off, i, bad = 0;
    unsigned char *db = 0;
    unsigned char seed[20];
    unsigned char hash[20];

    if (num - 1 <= 40)
        return -1;
    pad_off = num - 1 - em_len;
    if (pad_off < 0) {
        pad_off = 0;
        bad = 1;
    }
    db_len = num - 21;
    if (Dyn_Allocate(
            g_ncs_fe40, &db, (unsigned int)db_len, 0u) != 0)
        return -1;
    sub_0001B908(seed, 20, em + 20 - pad_off, db_len);
    for (i = 0; pad_off + i < 20; i++)
        seed[pad_off + i] ^= em[i];
    sub_0001B908(db, db_len, seed, 20);
    for (i = 0; i < db_len; i++)
        db[i] ^= em[20 - pad_off + i];
    if (nu_stub_zero_18380() == 0)
        return -1;
    if (memcmp(db, hash, 20u) == 0 && !bad) {
        for (i = 20; i < db_len && db[i] == 0u; i++)
            ;
        if (i < db_len && db[i] == 1u) {
            int msg_len = db_len - (i + 1);
            if (out_len >= msg_len)
                memcpy_thunk(out, db + i + 1, (unsigned int)msg_len);
            else
                msg_len = -1;
            if (Dyn_Deallocate((void *)(db)) != 0)
                g_ncs_fe44 = 2u;
            return msg_len;
        }
    }
    if (db && Dyn_Deallocate((void *)(db)) != 0)
        g_ncs_fe44 = 2u;
    return -1;
}

/* 0x0001D72C: compute Montgomery context (R^2 mod n, n0 = -n^-1 mod 2^32). */
int sub_0001D72C(unsigned int *mont, const unsigned int *mod, unsigned int *ctx)
{
    unsigned int tmod_words[2];
    unsigned int tmod[4];
    unsigned int tmp[5];
    int bits;

    zero_20_bytes(tmp);
    if (!sub_0001A5BC(&mont[5], mod))
        return 0;
    mont[8] = 0u;
    bits = (int)bn_bitlen_19f3c((unsigned int **)mod);
    mont[17] = (unsigned int)((bits + 31) / 32 * 32);
    if (!sub_0001A560(&mont[0], 0u) || !sub_0001A3A4(&mont[0], 32))
        return 0;
    tmod_words[0] = ((const unsigned int *)mod[0])[0];
    tmod_words[1] = 0u;
    tmod[0] = (unsigned int)tmod_words;
    tmod[1] = 1u;
    tmod[2] = 2u;
    tmod[3] = 0u;
    if (!sub_0001E6B4(tmp, &mont[0], tmod, ctx) || !sub_0001DFE0(tmp, tmp, 32))
        return 0;
    if (tmp[1] != 0u && !(tmp[1] == 1u && ((unsigned int *)tmp[0])[0] == 0u)) {
        if (!sub_0001E4A8(tmp, 1u))
            return 0;
    } else {
        if (!sub_0001A560(tmp, (unsigned int)-1))
            return 0;
    }
    if (!sub_0001C888(tmp, 0, tmp, tmod, ctx))
        return 0;
    mont[15] = ((int)tmp[1] > 0) ? ((unsigned int *)tmp[0])[0] : 0u;
    sub_0001A208(tmp);
    if (!sub_0001A560(&mont[0], 0u) || !sub_0001A3A4(&mont[0], (int)(2u * mont[17])))
        return 0;
    if (!sub_0001C888(0, &mont[0], &mont[0], &mont[5], ctx))
        return 0;
    return 1;
}

/* 0x0000DEDC: seed PRNG from 64-bit hardware ID CRC32 + timer2 and return 32-bit random word. */
extern unsigned int timer2_read_inv16_thunk(void);
extern void srand(unsigned int seed);
extern int rand(void);

unsigned int sub_0000DEDC(void)
{
    unsigned int a;
    unsigned int b;
    unsigned char c;
    unsigned int crc;
    unsigned int hi;

    sub_0000166C(&b, &a, &c);
    crc = 0x37A52D19u;
    crc = crc32_update_byte(crc, (unsigned char)(b & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 24) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)(a & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 24) & 0xFFu));
    crc = crc32_finish(crc);
    srand(timer2_read_inv16_thunk() + crc);
    hi = (unsigned int)rand() << 16;
    return hi | (unsigned int)rand();
}

/* 0x0000DA10: main boot stage (NAND check, wakeup, SDRAM memtest, load/install Boot Loader). */
extern void boot_set_delay_d4a8(int val);
extern void boot_keypad_init(void);
extern unsigned int thunk_fd64(void);
extern unsigned int drv15_get_u32_40a(void);
extern void sub_00000384(unsigned int a, unsigned int b, unsigned int c);
extern void mmu_remap_12ddc(void);
extern void nand_print_info_eba8(void);
extern void sub_0000F144(void);
extern void keypad_wait_release(void);
extern void boot_print_option(void);
extern void boot_enter_recovery(void);
extern int drv23_get_u8_3fa(void);
extern void boot_mfg_install_msg(void);
extern void keypad_copy_state(void *dst);
extern void sub_0000D624(void);
extern unsigned int TI_PMU_wakeupStatus(void);
extern void fastboot_cache_clear(void);
extern void sub_0000D760(void);
extern void boot_fastboot_resume(void);
extern int boot_sdram_memtest(void);
extern void boot_f3a0(const char *msg, const char *file);
extern void sub_000097A4(unsigned int cb);
extern void boot_d990(void);
extern void sub_0000E708(int part, const char *name, void (*cb)(int));
extern void boot_print_pct_dd1c(int pct);
extern void sub_0000D9A0(int part, const char *name);
extern void thunk_d438(void);

void boot_check_nand(void)
{
    unsigned int *base;
    int old_irq;
    unsigned int wake;

    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    sub_00008708("Last boot progress: %d\r\n", ((unsigned short *)base)[7]);
    boot_set_delay_d4a8(5);
    boot_keypad_init();
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[0] = thunk_fd64();
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[16] = drv15_get_u32_40a();
    boot_set_delay_d4a8(10);
    sub_00008708("\r\nAvailable system memory: %d\r\n", 29692);
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[14] = 0x100u;
    boot_set_delay_d4a8(15);
    old_irq = rtos_control_interrupts(-1);
    call_7780_10();
    sub_00012E24();
    sub_00000384(9u, 0u, 0u);
    mmu_remap_12ddc();
    rtos_control_interrupts(old_irq);
    boot_set_delay_d4a8(20);
    sub_00008708("Checking for NAND: ");
    nand_print_info_eba8();
    boot_set_delay_d4a8(25);
    sub_0000F144();
    boot_set_delay_d4a8(30);
    keypad_wait_release();
    if (keypad_get_4e() != 0) {
        boot_print_option();
        boot_enter_recovery();
    }
    if (keypad_get_46() != 0 || drv23_get_u8_3fa() == 2)
        boot_mfg_install_msg();
    boot_set_delay_d4a8(35);
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    keypad_copy_state((unsigned char *)base + 28);
    sub_0000D624();
    wake = TI_PMU_wakeupStatus();
    sub_00008708("Wakeup Status: %s\n\r", pmu_get_table_6f48(wake));
    if (sub_0000D67C() != 0 && wake == 1u) {
        sub_00008708("   Clearing fastboot due to HW reset!\n\r");
        fastboot_cache_clear();
    }
    boot_set_delay_d4a8(40);
    sub_0000D760();
    boot_set_delay_d4a8(45);
    boot_fastboot_resume();
    boot_set_delay_d4a8(60);
    if (boot_sdram_memtest() == 0)
        boot_f3a0("Stubbornly refusing to boot due to memory failure.", "panic.ldf");
    boot_set_delay_d4a8(65);
    boot_clear_sdram((unsigned int *)0x11FDA800u, (unsigned int *)0x12000000u, 1u);
    boot_clear_sdram((unsigned int *)0x10000000u, (unsigned int *)0x11F00000u, 8u);
    boot_set_delay_d4a8(70);
    sub_000097A4((unsigned int)boot_kernel_error);
    boot_print_option();
    boot_d990();
    if (keypad_get_56() == 0) {
        sub_00008708("\n\rLoading from Boot Loader partition...\n\n\r");
        base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
        ((unsigned short *)base)[7] = 1u;
        sub_0000E708(1, "Boot Loader", boot_print_pct_dd1c);
        sub_00008708("\n\rError loading from Boot Loader partition, install new version.\n\r");
    }
    wdog_disable();
    sub_00008708("\n\rInstalling Boot Loader software...\n\n\r");
    sub_0000D9A0(1, "Boot Loader");
    thunk_d438();
}

/* 0x00001828: snapshot 5x9 bytes (skipping col 3) from strided register rows. */
void sub_00001828(const unsigned char *src, unsigned char *dst)
{
    static const unsigned short row_off[5] = { 0u, 64u, 128u, 192u, 320u };
    int r;

    for (r = 0; r < 5; r++) {
        const unsigned char *row = src + row_off[r];

        dst[0] = row[0];
        dst[1] = row[4];
        dst[2] = row[8];
        dst[4] = row[16];
        dst[5] = row[20];
        dst[6] = row[24];
        dst[7] = row[28];
        dst[8] = row[32];
        dst[9] = row[36];
        dst += 10;
    }
}

/* 0x0000E8BC: verify and load signed firmware image into SDRAM. */
struct ImgVerifyCtx {
    unsigned int w[32];
};

extern int sub_00011EF0(unsigned int dst, unsigned int len, unsigned int src,
                        unsigned int pct_start, unsigned int pct_end,
                        unsigned int progress_cb);
extern int sub_00010D74(unsigned int buf, unsigned int len, unsigned int *hdr);
extern int stub_zero_df6c(void);
extern int sub_00010958(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, struct ImgVerifyCtx ctx);

int sub_0000E8BC(unsigned int src, unsigned int *hdr, unsigned int cb)
{
    unsigned int ctx[32];
    unsigned int max_addr;
    unsigned int max_size;
    unsigned int load_addr;
    const unsigned char *tlv;
    unsigned int tlv_off;

    ctx[0] = 0u;
    ctx[1] = 0u;
    if (sub_00011EF0(0x10000000u, 0x4000u, src, 0u, 0u, 0u) == 0)
        return 0;
    if (sub_00010D74(0x10000000u, 0x4000u, hdr) == 0)
        return 0;
    if (stub_zero_df6c() != 0) {
        max_addr = 0x13E00000u;
        max_size = 0xA402FCACu;
    } else {
        max_addr = 0x11E00000u;
        max_size = 0x00C00000u;
    }
    load_addr = hdr[8];
    if (load_addr < 0x10000000u || load_addr > max_addr)
        return 0;
    if (hdr[13] + hdr[3] > max_size)
        return 0;
    if (hdr[1] > 0x4000u)
        return 0;
    if (sub_00010450(hdr) == 0)
        return 0;
    hdr[12] = hdr[3] + 0x10000000u;
    hdr[13] = 2048u;
    hdr[10] = hdr[3] + 0x10000C00u;
    hdr[2] = 0x10000000u;
    memcpy_thunk((void *)hdr[10], (const void *)0x10000000u, hdr[11]);
    memset((void *)0x10000000u, 0, 0x4000u);
    ctx[0] = 20u;
    ctx[1] = cb;
    if (sub_00011EF0(hdr[2], hdr[13] + hdr[3], src + hdr[1], 0u, 20u, cb) == 0)
        return 0;
    tlv = sub_00010178((const unsigned char *)hdr[12], hdr[13], 832u);
    if (tlv == 0)
        return 0;
    tlv_off = (unsigned int)tlv - hdr[12];
    if (sub_000107A4(832, (unsigned int)tlv, hdr[13] - tlv_off) == 0)
        return 0;
    hdr[15] = (unsigned int)sub_000101DC(tlv, (unsigned short)(((unsigned short *)hdr)[26] - tlv_off), (unsigned short *)(hdr + 16));
    ctx[29] = 20u;
    ctx[30] = ((hdr[9] & 5u) != 0u) ? 60u : 100u;
    ctx[31] = cb;
    memcpy_thunk(ctx, hdr + 4, 116u);
    if (sub_00010958(hdr[0], hdr[1], hdr[2], hdr[3], *(struct ImgVerifyCtx *)ctx) != 0) {
        if ((hdr[9] & 4u) == 0u) {
            if ((hdr[9] & 1u) != 0u)
                sub_0000E7C0(hdr, 60u, 100u, (void (*)(unsigned short))cb);
            else
                memcpy_thunk((void *)hdr[8], (const void *)hdr[2], hdr[3]);
        }
        memset((void *)hdr[2], 0, hdr[3]);
        return 1;
    }
    memset((void *)hdr[2], 0, hdr[3]);
    memset((void *)hdr[10], 0, hdr[11]);
    memset((void *)hdr[12], 0, hdr[13]);
    return 0;
}

/* 0x00019A48: DER-decode ASN.1 INTEGER (two's complement) into NCS object. */
void *sub_00019A48(void *out_v, const char **pp, unsigned int len)
{
    unsigned int **out = (unsigned int **)out_v;
    unsigned int *obj;
    const unsigned char *src;
    unsigned char *dst;
    unsigned int out_len;

    if (out == 0 || (obj = *out) == 0) {
        obj = (unsigned int *)sub_00019304(2);
        if (obj == 0)
            return 0;
        obj[1] = 2u;
    }
    src = (const unsigned char *)*pp;
    dst = (unsigned char *)nu_alloc_17af0(len + 1u);
    if (dst == 0) {
        ncs_set_5th_arg(13, 128, 33, (int)"src/ncs_a_int.c", 0);
        if (out != 0 && *out == obj)
            return 0;
        nu_free_pair_192d4((void **)obj);
        return 0;
    }
    if (len == 0u) {
        obj[1] = 2u;
        out_len = 0u;
    } else if ((signed char)src[0] >= 0) {
        obj[1] = 2u;
        if (len != 1u && src[0] == 0u) {
            out_len = len - 1u;
            memcpy_thunk(dst, src + 1, out_len);
        } else {
            out_len = len;
            memcpy_thunk(dst, src, out_len);
        }
    } else {
        int strip = (len != 1u && src[0] == 0xFFu) ? 1 : 0;
        const unsigned char *in = strip ? (src + 1) : src;
        int rem;
        int idx;

        obj[1] = 258u;
        out_len = strip ? (len - 1u) : len;
        rem = (int)out_len;
        idx = rem - 1;
        while (rem > 0 && in[idx] == 0u) {
            dst[idx] = 0u;
            rem--;
            idx--;
        }
        if (rem != 0) {
            dst[idx] = (unsigned char)(0u - in[idx]);
            while (idx > 0) {
                idx--;
                dst[idx] = (unsigned char)(~in[idx]);
            }
        } else {
            dst[0] = 1u;
            dst[out_len++] = 0u;
        }
    }
    if (obj[2] != 0u)
        nu_set_fe44_on_9e48((void *)obj[2]);
    obj[2] = (unsigned int)dst;
    obj[0] = out_len;
    if (out != 0)
        *out = obj;
    *pp = (const char *)(src + len);
    return obj;
}

/* 0x0001B120: RSA private encrypt / sign with padding mode 1 or 3. */
extern int sub_0001B844(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int copy_if_len_eq(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int sub_0001A008(const unsigned int *a, const unsigned int *b);
extern int sub_00019FAC(const unsigned int *bn, unsigned char *out);
extern void sub_0001A67C(unsigned int *bn);

int sub_0001B120(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int r[5];
    unsigned int f[5];
    unsigned char *buf = 0;
    unsigned int *ctx;
    int mod_len = -1;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx != 0) {
        int plen;
        int ok;

        mod_len = ((int)bn_bitlen_19f3c((unsigned int **)rsa[3]) + 7) / 8;
        if (Dyn_Allocate(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
            goto err;
        if (pad == 1)
            plen = sub_0001B844(buf, mod_len, in, in_len);
        else if (pad == 3)
            plen = copy_if_len_eq(buf, mod_len, in, in_len);
        else
            goto err;
        if (plen <= 0 || sub_0001A444(buf, (unsigned int)mod_len, f) == 0 || sub_0001A008(f, (const unsigned int *)rsa[3]) >= 0)
            goto err;
        if (((rsa[12] & 0x20u) != 0u) ||
            (rsa[6] != 0u && rsa[7] != 0u && rsa[8] != 0u && rsa[9] != 0u && rsa[10] != 0u)) {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int *))(*(unsigned int *)(rsa[2] + 16)))(r, f, rsa);
        } else {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
                r, f, rsa[5], rsa[3], ctx, 0u);
        }
        if (ok != 0) {
            int rbytes = ((int)bn_bitlen_19f3c((unsigned int **)r) + 7) / 8;
            int wrote = sub_00019FAC(r, out + mod_len - rbytes);
            int i;

            for (i = 0; i < mod_len - wrote; i++)
                out[i] = 0u;
            goto done;
        }
    err:
        mod_len = -1;
    done:
        sub_0001C7DC(ctx);
    }
    sub_0001A67C(r);
    sub_0001A67C(f);
    if (buf != 0 && Dyn_Deallocate(buf) != 0)
        g_ncs_fe44 = 2u;
    return mod_len;
}

/* 0x0001B33C: RSA public encrypt with padding mode 1, 3, or 4 (OAEP). */
extern int sub_0001B798(unsigned char *out, int out_len, const unsigned char *in, int in_len);

int sub_0001B33C(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int r[5];
    unsigned int f[5];
    unsigned char *buf = 0;
    unsigned int *ctx;
    int mod_len = -1;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx != 0) {
        int plen;

        mod_len = ((int)bn_bitlen_19f3c((unsigned int **)rsa[3]) + 7) / 8;
        if (Dyn_Allocate(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
            goto err;
        switch (pad) {
        case 3:
            plen = copy_if_len_eq(buf, mod_len, in, in_len);
            break;
        case 4:
            plen = sub_0001BBA4(buf, mod_len, in, in_len);
            break;
        case 1:
            plen = sub_0001B798(buf, mod_len, in, in_len);
            break;
        default:
            goto err;
        }
        if (plen <= 0 || sub_0001A444(buf, (unsigned int)mod_len, f) == 0 || sub_0001A008(f, (const unsigned int *)rsa[3]) >= 0)
            goto err;
        if (rsa[13] == 0u && (rsa[12] & 2u) != 0u) {
            unsigned int *mont = Ncs_MontCtx_New();

            if (mont == 0)
                goto err;
            if (sub_0001D72C(mont, (unsigned int *)rsa[3], ctx) == 0) {
                sub_0001D8F0(mont);
                goto err;
            }
            if (rsa[13] == 0u) {
                if (Sem_Obtain(&g_ncs_sem1_fdf0, -1) != 0)
                    return -1;
                if (rsa[13] == 0u) {
                    rsa[13] = (unsigned int)mont;
                    mont = 0;
                }
                if (Sem_Release(&g_ncs_sem1_fdf0) != 0)
                    return -1;
            }
            if (mont != 0)
                sub_0001D8F0(mont);
        }
        if (((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
                r, f, rsa[4], rsa[3], ctx, rsa[13]) != 0) {
            int rbytes = ((int)bn_bitlen_19f3c((unsigned int **)r) + 7) / 8;
            int wrote = sub_00019FAC(r, out + mod_len - rbytes);
            int i;

            for (i = 0; i < mod_len - wrote; i++)
                out[i] = 0u;
            goto done;
        }
    err:
        mod_len = -1;
    done:
        sub_0001C7DC(ctx);
    }
    sub_0001A67C(r);
    sub_0001A67C(f);
    if (buf != 0 && Dyn_Deallocate(buf) != 0)
        g_ncs_fe44 = 2u;
    return mod_len;
}

/* 0x0001D984: Montgomery reduction of bigint a using precomputed Montgomery context. */
extern unsigned int sub_0001C108(unsigned int *rp, const unsigned int *ap, int n, unsigned int w);
extern int sub_0001DE7C(unsigned int *dst, const unsigned int *src, int bits);
extern int sub_0001BD10(unsigned int *dst, const unsigned int *a, const unsigned int *b);

int sub_0001D984(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx)
{
    struct NcsBn *dst = (struct NcsBn *)dst_raw;
    const struct NcsBn *src = (const struct NcsBn *)src_addr;
    struct NcsMont *mont = (struct NcsMont *)mont_raw;
    struct NcsBn *t;
    int nl;
    int ri_words;
    int total;
    int i;
    unsigned int *rp;
    unsigned int *mp;
    unsigned int n0;
    const unsigned int *np;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    t = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    if (t == 0 || sub_0001A5BC((unsigned int *)t, (const unsigned int *)src) == 0)
        goto err;
    nl = mont->n.top;
    ri_words = mont->ri / 32;
    if (nl == 0 || ri_words == 0) {
        t->top = 0;
        return 1;
    }
    total = nl + 1 + ri_words;
    if ((total > t->dmax && sub_0001A348((unsigned int *)t, (unsigned int)total) == 0) ||
        (total > dst->dmax && sub_0001A348((unsigned int *)dst, (unsigned int)total) == 0))
        goto err;
    t->neg = mont->n.neg ^ src->neg;
    rp = t->d;
    for (i = t->top; i < total; i++)
        rp[i] = 0u;
    t->top = total;
    n0 = mont->n0;
    np = mont->n.d;
    mp = rp + nl;
    for (i = 0; i < nl; i++) {
        unsigned int c = sub_0001C108(rp, np, nl, rp[0] * n0);
        unsigned int v = c + mp[0];

        mp[0] = v;
        if (v < c) {
            unsigned int *q = mp + 1;

            while (++(*q) == 0u)
                q++;
        }
        rp++;
        mp++;
    }
    while (t->top > 0 && t->d[t->top - 1] == 0u)
        t->top--;
    if (sub_0001DE7C((unsigned int *)dst, (unsigned int *)t, mont->ri) != 0) {
        if (sub_0001A008((const unsigned int *)dst, (const unsigned int *)&mont->n) < 0 ||
            sub_0001BD10((unsigned int *)dst, (const unsigned int *)dst, (const unsigned int *)&mont->n) != 0)
            ok = 1;
    }
err:
    sub_0001C798((struct Stream8 *)ctx);
    return ok;
}

/* 0x00010958: verify signed firmware image hash and RSA signature against TLV table. */
int sub_00010958(unsigned int a0, unsigned int a1, unsigned int data, unsigned int data_len, struct ImgVerifyCtx ctx)
{
    unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char sha_ctx[72];
    unsigned char hash[32];
    unsigned int buf1 = ctx.w[6];
    unsigned int len1 = ctx.w[7];
    unsigned int tlv_buf = ctx.w[8];
    unsigned int tlv_len = ctx.w[9];
    unsigned int preset_hash = ctx.w[10];
    unsigned int key = ctx.w[11];
    unsigned short key_len = (unsigned short)ctx.w[12];
    unsigned char pct_start = (unsigned char)ctx.w[29];
    unsigned char pct_end = (unsigned char)ctx.w[30];
    void (*progress_cb)(unsigned short) = (void (*)(unsigned short))ctx.w[31];
    const unsigned char *sig_tlv;
    unsigned short sig_len;
    const unsigned char *sig_ptr;
    unsigned int use_key;
    unsigned short use_key_len;
    int rc = 0;

    (void)a0;
    (void)a1;
    sig_tlv = sub_00010178((const unsigned char *)tlv_buf, tlv_len, 656u);
    if (sig_tlv == 0 || sub_00010108(sig_tlv, tlv_buf + tlv_len - (unsigned int)sig_tlv) == 0)
        goto out;
    sig_len = (unsigned short)sub_0000FFD4(sig_tlv);
    sig_ptr = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
    if (key == 0u)
        goto out;
    if (stub_zero_df6c() != 0) {
        use_key = key;
        use_key_len = key_len;
    } else {
        const unsigned char *ktlv = sub_00010178((const unsigned char *)tlv_buf, tlv_len, 832u);
        unsigned int rem;

        if (ktlv == 0)
            goto out;
        rem = tlv_len - ((unsigned int)ktlv - tlv_buf);
        if (sub_000107A4(832, (unsigned int)ktlv, rem) == 0)
            goto out;
        use_key = (unsigned int)sub_000101DC(ktlv, (unsigned short)rem, &use_key_len);
    }
    if (preset_hash != 0u) {
        memcpy_thunk(hash, (const void *)preset_hash, hash_len);
        if (progress_cb != 0)
            progress_cb(pct_end);
        rc = ((int)sub_0000FF90((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    } else {
        unsigned int rem = data_len;
        unsigned int ptr = data;
        int sh_rc;

        sha256_reset_153c(sha_ctx);
        sh_rc = sub_00001388(sha_ctx, (const unsigned char *)buf1, len1);
        while (sh_rc == 0 && rem != 0u) {
            unsigned short chunk = (rem >= 0x8000u) ? 0x8000u : (unsigned short)rem;

            rem -= chunk;
            sh_rc = sub_00001388(sha_ctx, (const unsigned char *)ptr, chunk);
            if (progress_cb != 0) {
                unsigned short p = (unsigned short)(((data_len - rem) * (unsigned int)(pct_end - pct_start)) / data_len);

                progress_cb((unsigned short)(p + pct_start));
            }
            ptr += chunk;
        }
        if (sh_rc == 0 && sub_00001420(sha_ctx, hash, &hash_len) == 0)
            rc = ((int)sub_0000FF90((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    }
out:
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x0001A938: RSA CRT modular exponentiation using p, q, dmp1, dmq1, iqmp. */
extern int sub_0001A068(const unsigned int *a, const unsigned int *b);

int sub_0001A938(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw)
{
    struct NcsBn *out = (struct NcsBn *)out_raw;
    struct NcsBn *in = (struct NcsBn *)in_raw;
    struct NcsRsa *rsa = (struct NcsRsa *)rsa_raw;
    unsigned int r1[5];
    unsigned int m1[5];
    unsigned int prf[5];
    unsigned int *ctx;
    int ok = 0;

    zero_20_bytes(m1);
    zero_20_bytes(r1);
    zero_20_bytes(prf);
    ctx = Ncs_BnCtx_New();
    if (ctx == 0)
        goto out;
    if ((rsa->flags & 4u) != 0u) {
        if (rsa->mont_p == 0) {
            struct NcsMont *mont = (struct NcsMont *)Ncs_MontCtx_New();

            if (mont == 0)
                goto out;
            if (sub_0001D72C((unsigned int *)mont, (unsigned int *)rsa->p, ctx) == 0) {
                sub_0001D8F0((unsigned int *)mont);
                goto out;
            }
            if (rsa->mont_p == 0) {
                if (Sem_Obtain(&g_ncs_sem1_fdf0, -1) != 0)
                    return 0;
                if (rsa->mont_p == 0) {
                    rsa->mont_p = mont;
                    mont = 0;
                }
                if (Sem_Release(&g_ncs_sem1_fdf0) != 0)
                    return 0;
            }
            if (mont != 0)
                sub_0001D8F0((unsigned int *)mont);
        }
        if (rsa->mont_q == 0) {
            struct NcsMont *mont = (struct NcsMont *)Ncs_MontCtx_New();

            if (mont == 0)
                goto out;
            if (sub_0001D72C((unsigned int *)mont, (unsigned int *)rsa->q, ctx) == 0) {
                sub_0001D8F0((unsigned int *)mont);
                goto out;
            }
            if (rsa->mont_q == 0) {
                if (Sem_Obtain(&g_ncs_sem1_fdf0, -1) != 0)
                    return 0;
                if (rsa->mont_q == 0) {
                    rsa->mont_q = mont;
                    mont = 0;
                }
                if (Sem_Release(&g_ncs_sem1_fdf0) != 0)
                    return 0;
            }
            if (mont != 0)
                sub_0001D8F0((unsigned int *)mont);
        }
    }
    if (sub_0001C888(0, r1, (unsigned int *)in, (unsigned int *)rsa->q, ctx) != 0 &&
        rsa->meth->bn_mod_exp((struct NcsBn *)m1, (struct NcsBn *)r1, rsa->dmq1, rsa->q, ctx, rsa->mont_q) != 0 &&
        sub_0001C888(0, r1, (unsigned int *)in, (unsigned int *)rsa->p, ctx) != 0 &&
        rsa->meth->bn_mod_exp(out, (struct NcsBn *)r1, rsa->dmp1, rsa->p, ctx, rsa->mont_p) != 0 &&
        sub_0001BF58((unsigned int *)out, (unsigned int *)out, m1) != 0 &&
        (out->neg == 0 || sub_0001C050((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        sub_0001DD48(r1, (const unsigned int *)out, (const unsigned int *)rsa->iqmp, (struct Stream8 *)ctx) != 0 &&
        sub_0001C888(0, (unsigned int *)out, r1, (unsigned int *)rsa->p, ctx) != 0 &&
        (out->neg == 0 || sub_0001C050((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        sub_0001DD48(r1, (const unsigned int *)out, (const unsigned int *)rsa->q, (struct Stream8 *)ctx) != 0 &&
        sub_0001C050((unsigned int *)out, r1, m1) != 0) {
        if (rsa->e == 0 || rsa->n == 0) {
            ok = 1;
        } else if (rsa->meth->bn_mod_exp((struct NcsBn *)prf, out, rsa->e, rsa->n, ctx, 0) != 0) {
            if (sub_0001A068((const unsigned int *)in, prf) == 0 ||
                rsa->meth->bn_mod_exp(out, in, rsa->d, rsa->n, ctx, 0) != 0)
                ok = 1;
        }
    }
out:
    sub_0001A67C(m1);
    sub_0001A67C(r1);
    sub_0001A67C(prf);
    sub_0001C7DC(ctx);
    return ok;
}

/* 0x0001D1DC: sliding-window modular exponentiation (NCS bigint). */
extern unsigned int g_ncs_sem3_fdc8[];
extern unsigned int g_ncs_fe48[];
extern int nu_stub_zero_183ec(void);
extern int nu_stub_zero_183f4(void);
extern int asn1_get_bit_1a128(const unsigned int *bn, int bit);

int sub_0001D1DC(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *m = (const struct NcsBn *)m_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int bits = (int)bn_bitlen_19f3c((unsigned int **)p);
    struct NcsBn *t;
    int res = 0;
    int w;
    int ts = 0;

    if (bits == 0)
        return sub_0001A560((unsigned int *)r, 1u);
    ncs_stream_push((struct NcsStream *)ctx);
    t = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    if (t == 0)
        goto err_unlock;
    if (m->neg != 0) {
        if (sub_0001A5BC((unsigned int *)t, (const unsigned int *)m) == 0)
            goto err_unlock;
        t->neg = 0;
    }
    if (nu_stub_zero_183ec() <= 0)
        goto err_unlock;
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err_unlock;
    }
    zero_20_bytes(&val[0]);
    if (sub_0001D5EC((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx) == 0) {
        ts = 1;
        goto err_release;
    }
    if (val[0].top == 0 || (val[0].top == 1 && val[0].d[0] == 0u)) {
        res = sub_0001A560((unsigned int *)r, 0u);
        ts = 1;
        goto err_release;
    }
    if (bits >= 672)
        w = 6;
    else if (bits > 239)
        w = 5;
    else if (bits > 79)
        w = 4;
    else if (bits > 23)
        w = 3;
    else
        w = 1;
    ts = 1;
    if (w > 1) {
        if (nu_stub_zero_183f4() == 0)
            goto err_release;
        while (ts < (1 << (w - 1))) {
            zero_20_bytes(&val[ts]);
            if (nu_stub_zero_183f4() == 0)
                goto err_release;
            ts++;
        }
    }
    if (sub_0001A560((unsigned int *)r, 1u) != 0) {
        int i = bits - 1;
        int start = 1;

        for (;;) {
            int j;
            int wval;
            int wend;

            while (asn1_get_bit_1a128(p, i) == 0) {
                if (!start && nu_stub_zero_183f4() == 0)
                    goto err_release;
                if (i == 0) {
                    res = 1;
                    goto err_release;
                }
                i--;
            }
            wval = 1;
            wend = 0;
            for (j = 1; j < w && i - j >= 0; j++) {
                if (asn1_get_bit_1a128(p, i - j) != 0) {
                    wval = (wval << (j - wend)) | 1;
                    wend = j;
                }
            }
            if (!start) {
                int k;

                for (k = 0; k <= wend; k++) {
                    if (nu_stub_zero_183f4() == 0)
                        goto err_release;
                }
            }
            start = 0;
            if (nu_stub_zero_183f4() == 0)
                goto err_release;
            i -= (wend + 1);
            if (i < 0) {
                res = 1;
                break;
            }
        }
    }
err_release:
    sub_0001C798((struct Stream8 *)ctx);
    {
        int k;

        for (k = 0; k < ts; k++)
            sub_0001A67C((unsigned int *)&val[k]);
    }
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return res;
err_unlock:
    sub_0001C798((struct Stream8 *)ctx);
    return 0;
}

/* 0x000187C4: DER-decode 8-bigint RSA private key into NCS object. */
extern unsigned int *sub_00018F74(void);
extern int sub_000194A0(int *ctx, int *rem);
extern int sub_00019218(int *ctx);

unsigned int *sub_000187C4(unsigned int **out, const unsigned char **pp, int len)
{
    unsigned int *obj;
    unsigned int *tmp = 0;
    int ctx[8];
    int rem = len;
    const unsigned char *start;
    int i;

    if (out == 0 || (obj = *out) == 0) {
        obj = sub_00018F74();
        if (obj == 0)
            return 0;
    }
    ctx[0] = (int)*pp;
    ctx[2] = -1;
    ctx[7] = (len != 0) ? ((int)*pp + len) : 0;
    if (sub_000194A0(ctx, &rem) == 0)
        goto err;
    start = (const unsigned char *)ctx[0];
    if (sub_00019C50((void **)&tmp, (const char **)&ctx[0], (unsigned int)ctx[6]) == 0)
        goto err;
    ctx[6] = (int)(start + ctx[6] - (const unsigned char *)ctx[0]);
    obj[1] = (tmp[0] != 0u) ? ((unsigned char *)tmp[2])[0] : 0u;
    for (i = 3; i <= 10; i++) {
        start = (const unsigned char *)ctx[0];
        if (sub_00019C50((void **)&tmp, (const char **)&ctx[0], (unsigned int)ctx[6]) == 0)
            goto err;
        ctx[6] = (int)(start + ctx[6] - (const unsigned char *)ctx[0]);
        obj[i] = (unsigned int)sub_0001A444((const unsigned char *)tmp[2], tmp[0], (unsigned int *)obj[i]);
        if (obj[i] == 0u)
            goto err;
    }
    nu_free_pair_192d4((void **)tmp);
    tmp = 0;
    if (sub_00019218(ctx) == 0)
        goto err;
    *pp = (const unsigned char *)ctx[0];
    if (out != 0)
        *out = obj;
    return obj;
err:
    if (out == 0 || *out != obj)
        sub_00018E70(obj);
    if (tmp != 0)
        nu_free_pair_192d4((void **)tmp);
    return 0;
}

/* 0x0001C888: multi-precision bigint division and remainder (Knuth Algorithm D). */
extern unsigned int sub_0001C2A4(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int sub_0001C618(unsigned int h, unsigned int l, unsigned int d);

int sub_0001C888(void *dv_v, unsigned int *rem_raw, unsigned int *num_raw, unsigned int *div_raw, unsigned int *ctx)
{
    struct NcsBn *dv = (struct NcsBn *)dv_v;
    struct NcsBn *rem = (struct NcsBn *)rem_raw;
    struct NcsBn *num = (struct NcsBn *)num_raw;
    struct NcsBn *div = (struct NcsBn *)div_raw;
    struct NcsBn *tmp;
    struct NcsBn *snum;
    struct NcsBn *sdiv;
    int norm_shift;
    int num_n;
    int div_n;
    int loop;
    int i;
    int ok = 0;
    unsigned int d0;
    unsigned int d1;
    unsigned int d1_hi;
    unsigned int *np;
    unsigned int *dp;
    struct NcsBn wnum;

    if (div->top == 0 || (div->top == 1 && div->d[0] == 0u))
        return 0;
    if (sub_0001A008((const unsigned int *)num, (const unsigned int *)div) < 0) {
        if (rem != 0 && sub_0001A5BC((unsigned int *)rem, (const unsigned int *)num) == 0)
            return 0;
        if (dv != 0 && sub_0001A560((unsigned int *)dv, 0u) == 0)
            return 0;
        return 1;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    tmp = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    snum = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    sdiv = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    if (dv == 0)
        dv = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    if (tmp == 0 || snum == 0 || sdiv == 0 || dv == 0)
        goto out;
    tmp->neg = 0;
    norm_shift = 32 - ((int)bn_bitlen_19f3c((unsigned int **)div) % 32);
    if (sub_0001DFE0((unsigned int *)sdiv, (unsigned int *)div, norm_shift) == 0)
        goto out;
    sdiv->neg = 0;
    if (sub_0001DFE0((unsigned int *)snum, (unsigned int *)num, norm_shift + 32) == 0)
        goto out;
    snum->neg = 0;
    div_n = sdiv->top;
    num_n = snum->top;
    loop = num_n - div_n;
    wnum.neg = 0;
    wnum.dmax = 0;
    wnum.d = snum->d + loop;
    wnum.top = div_n;
    wnum.flags = 0;
    dp = sdiv->d;
    d0 = dp[div_n - 1];
    d1 = (div_n == 1) ? 0u : dp[div_n - 2];
    dv->neg = num->neg ^ div->neg;
    if (loop >= dv->dmax && sub_0001A348((unsigned int *)dv, (unsigned int)(loop + 1)) == 0)
        goto out;
    dv->top = loop;
    if (div_n >= tmp->dmax && sub_0001A348((unsigned int *)tmp, (unsigned int)(div_n + 1)) == 0)
        goto out;
    if (sub_0001A008((const unsigned int *)&wnum, (const unsigned int *)sdiv) >= 0) {
        if (sub_0001BD10((unsigned int *)&wnum, (const unsigned int *)&wnum, (const unsigned int *)sdiv) == 0)
            goto out;
        dv->d[loop - 1] = 1u;
    } else {
        dv->top--;
    }
    if (dv->top == 0)
        dv->neg = 0;
    np = snum->d + num_n - 1;
    d1_hi = d1 >> 16;
    for (i = 0; i < loop - 1; i++) {
        unsigned int q;
        unsigned int n0 = np[0];
        unsigned int n1 = np[-1];
        unsigned int n2 = np[-2];
        unsigned int carry;
        int j;

        if (n0 == d0) {
            q = 0xFFFFFFFFu;
        } else {
            unsigned int rem_q;
            unsigned int t1l, t1h;
            unsigned int prod_lo, prod_hi;
            unsigned int ql, qh, rl, rh;
            unsigned int m1, m2, m3;

            q = sub_0001C618(n0, n1, d0);
            rem_q = n1 - q * d0;
            ql = q & 0xFFFFu;
            qh = q >> 16;
            rl = d1 & 0xFFFFu;
            rh = d1_hi;
            m1 = ql * rh;
            m2 = rl * qh;
            m3 = m1 + m2;
            prod_hi = qh * rh;
            if (m3 < m1)
                prod_hi += 0x10000u;
            prod_hi += m3 >> 16;
            t1l = m3 << 16;
            t1h = ql * rl;
            prod_lo = t1l + t1h;
            if (prod_lo < t1l)
                prod_hi++;
            for (;;) {
                if (prod_hi < rem_q || (prod_hi == rem_q && prod_lo <= n2))
                    break;
                q--;
                if (rem_q + d0 < d0)
                    break;
                rem_q += d0;
                if (prod_lo < d1)
                    prod_hi--;
                prod_lo -= d1;
            }
        }
        carry = sub_0001C2A4(tmp->d, dp, div_n, q);
        tmp->d[div_n] = carry;
        wnum.d--;
        wnum.top++;
        j = div_n + 1;
        while (j > 0 && tmp->d[j - 1] == 0u)
            j--;
        tmp->top = j;
        if (sub_0001BF58((unsigned int *)&wnum, (unsigned int *)&wnum, (unsigned int *)tmp) == 0)
            goto out;
        if (wnum.neg != 0) {
            if (sub_0001C050((unsigned int *)&wnum, (const unsigned int *)&wnum, (const unsigned int *)sdiv) == 0)
                goto out;
            q--;
        }
        dv->d[loop - 2 - i] = q;
        np--;
    }
    if (rem != 0) {
        int neg = num->neg;

        if (sub_0001DE7C((unsigned int *)rem, (unsigned int *)snum, norm_shift + 32) == 0) {
            sub_0001C798((struct Stream8 *)ctx);
            return 0;
        }
        if (!(rem->top == 0 || (rem->top == 1 && rem->d[0] == 0u)))
            rem->neg = neg;
    }
    ok = 1;
out:
    sub_0001C798((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001CD88: Montgomery sliding-window modular exponentiation (NCS bigint). */
int sub_0001CD88(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *m = (struct NcsBn *)m_raw;
    struct NcsMont *mont_in = (struct NcsMont *)mont_in_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int bits;
    struct NcsBn *aa;
    struct NcsBn *rr;
    struct NcsMont *mont = 0;
    int res = 0;
    int w;
    int ts = 0;

    if ((m->d[0] & 1u) == 0u)
        return 0;
    bits = (int)bn_bitlen_19f3c((unsigned int **)p);
    if (bits == 0)
        return sub_0001A560((unsigned int *)r, 1u);
    ncs_stream_push((struct NcsStream *)ctx);
    aa = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    rr = (struct NcsBn *)sub_0001C74C((struct Stream8 *)ctx);
    if (aa == 0 || rr == 0)
        goto err_done;
    if (mont_in != 0) {
        mont = mont_in;
    } else {
        mont = (struct NcsMont *)Ncs_MontCtx_New();
        if (mont == 0 || sub_0001D72C((unsigned int *)mont, (unsigned int *)m, ctx) == 0)
            goto err_done;
    }
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err_done;
    }
    zero_20_bytes(&val[0]);
    if (a->neg != 0 || sub_0001A008((const unsigned int *)a, (const unsigned int *)m) >= 0) {
        if (sub_0001D5EC((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx) == 0) {
            ts = 1;
            goto err_done;
        }
        aa = &val[0];
    } else {
        aa = a;
    }
    if (aa->top == 0 || (aa->top == 1 && aa->d[0] == 0u)) {
        res = sub_0001A560((unsigned int *)r, 0u);
        ts = 1;
        goto err_done;
    }
    if (sub_0001DBE0((unsigned int *)&val[0], (int)aa, (int)&mont->rr, (unsigned int *)mont, ctx) == 0) {
        ts = 1;
        goto err_done;
    }
    if (bits >= 672)
        w = 6;
    else if (bits > 239)
        w = 5;
    else if (bits > 79)
        w = 4;
    else if (bits > 23)
        w = 3;
    else
        w = 1;
    ts = 1;
    if (w > 1) {
        if (sub_0001DBE0((unsigned int *)aa, (int)&val[0], (int)&val[0], (unsigned int *)mont, ctx) == 0)
            goto err_done;
        while (ts < (1 << (w - 1))) {
            zero_20_bytes(&val[ts]);
            if (sub_0001DBE0((unsigned int *)&val[ts], (int)&val[ts - 1], (int)aa, (unsigned int *)mont, ctx) == 0)
                goto err_done;
            ts++;
        }
    }
    if (sub_0001DBE0((unsigned int *)rr, (int)get_var_89f4_addr(), (int)&mont->rr, (unsigned int *)mont, ctx) != 0) {
        int i = bits - 1;
        int start = 1;

        for (;;) {
            int j;
            int wval;
            int wend;

            while (asn1_get_bit_1a128(p, i) == 0) {
                if (!start && sub_0001DBE0((unsigned int *)rr, (int)rr, (int)rr, (unsigned int *)mont, ctx) == 0)
                    goto err_done;
                if (i == 0)
                    goto finish;
                i--;
            }
            wval = 1;
            wend = 0;
            for (j = 1; j < w && i - j >= 0; j++) {
                if (asn1_get_bit_1a128(p, i - j) != 0) {
                    wval = (wval << (j - wend)) | 1;
                    wend = j;
                }
            }
            if (!start) {
                int k;

                for (k = 0; k <= wend; k++) {
                    if (sub_0001DBE0((unsigned int *)rr, (int)rr, (int)rr, (unsigned int *)mont, ctx) == 0)
                        goto err_done;
                }
            }
            if (sub_0001DBE0((unsigned int *)rr, (int)rr, (int)&val[wval >> 1], (unsigned int *)mont, ctx) == 0)
                goto err_done;
            i -= (wend + 1);
            if (i < 0)
                break;
            start = 0;
        }
    finish:
        if (sub_0001D984((unsigned int *)r, (int)rr, (unsigned int *)mont, ctx) != 0)
            res = 1;
    }
err_done:
    if (mont != 0 && mont_in == 0)
        sub_0001D8F0((unsigned int *)mont);
    sub_0001C798((struct Stream8 *)ctx);
    {
        int k;

        for (k = 0; k < ts; k++)
            sub_0001A67C((unsigned int *)&val[k]);
    }
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return res;
}

/* 0x0001E6B4: compute modular inverse a^-1 mod n (NCS bigint). */
int sub_0001E6B4(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx)
{
    unsigned int *A, *B, *X, *Y, *M, *D, *T;
    unsigned int *R;
    unsigned int *res = 0;
    int sign;

    ncs_stream_push((struct NcsStream *)ctx);
    A = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    B = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    X = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    Y = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    M = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    D = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    T = (unsigned int *)sub_0001C74C((struct Stream8 *)ctx);
    if (T == 0) {
        R = 0;
        goto err;
    }
    if (out != 0) {
        R = out;
    } else {
        R = sub_0001A274();
        if (R == 0)
            goto err;
    }
    if (sub_0001A560(X, 1u) == 0 || sub_0001A560(D, 0u) == 0 ||
        sub_0001A5BC(B, a) == 0 || sub_0001A5BC(A, n) == 0)
        goto err;
    A[3] = 0u;
    if ((B[3] != 0u || sub_0001A008(B, A) >= 0) && sub_0001D5EC(B, B, A, ctx) == 0)
        goto err;
    if ((int)n[1] > 0 && (((unsigned int *)n[0])[0] & 1u) != 0u && (int)bn_bitlen_19f3c((unsigned int **)n) <= 2048) {
        /* Binary extended Euclidean for odd modulus <= 2048 bits */
        while (!(B[1] == 0u || (B[1] == 1u && ((unsigned int *)B[0])[0] == 0u))) {
            int k = 0;
            int j = 0;

            while (asn1_get_bit_1a128(B, k) == 0) {
                k++;
                if ((int)X[1] > 0 && (((unsigned int *)X[0])[0] & 1u) != 0u && sub_0001BE50(X, X, n) == 0)
                    goto err;
                if (sub_0001DE7C(X, X, 1) == 0)
                    goto err;
            }
            if (k != 0 && sub_0001DE7C(B, B, k) == 0)
                goto err;
            while (asn1_get_bit_1a128(A, j) == 0) {
                j++;
                if ((int)D[1] > 0 && (((unsigned int *)D[0])[0] & 1u) != 0u && sub_0001BE50(D, D, n) == 0)
                    goto err;
                if (sub_0001DE7C(D, D, 1) == 0)
                    goto err;
            }
            if (j != 0 && sub_0001DE7C(A, A, j) == 0)
                goto err;
            if (sub_0001A008(B, A) < 0) {
                if (sub_0001BE50(D, D, X) == 0 || sub_0001BD10(A, A, B) == 0)
                    goto err;
            } else {
                if (sub_0001BE50(X, X, D) == 0 || sub_0001BD10(B, B, A) == 0)
                    goto err;
            }
        }
        sign = 1;
    } else {
        sign = -1;
        while (!(B[1] == 0u || (B[1] == 1u && ((unsigned int *)B[0])[0] == 0u))) {
            int ba = (int)bn_bitlen_19f3c((unsigned int **)A);
            int bb = (int)bn_bitlen_19f3c((unsigned int **)B);

            if (ba == bb) {
                if (sub_0001A560(Y, 1u) == 0 || sub_0001BF58(M, A, B) == 0)
                    goto err;
            } else if (ba == bb + 1) {
                if (sub_0001DFE0(T, B, 1) == 0)
                    goto err;
                if (sub_0001A008(A, T) < 0) {
                    if (sub_0001A560(Y, 1u) == 0 || sub_0001BF58(M, A, B) == 0)
                        goto err;
                } else {
                    if (sub_0001BF58(M, A, T) == 0 || sub_0001C050(Y, T, B) == 0)
                        goto err;
                    if (sub_0001A008(A, Y) < 0) {
                        if (sub_0001A560(Y, 2u) == 0)
                            goto err;
                    } else {
                        if (sub_0001A560(Y, 3u) == 0 || sub_0001BF58(M, M, B) == 0)
                            goto err;
                    }
                }
            } else {
                if (sub_0001C888(Y, M, A, B, ctx) == 0)
                    goto err;
            }
            if (Y[1] == 1u && Y[3] == 0u && ((unsigned int *)Y[0])[0] == 1u) {
                if (sub_0001C050(A, X, D) == 0)
                    goto err;
            } else {
                if (Y[1] == 1u && Y[3] == 0u && ((unsigned int *)Y[0])[0] == 2u) {
                    if (sub_0001DFE0(A, X, 1) == 0)
                        goto err;
                } else if (Y[1] == 1u && Y[3] == 0u && ((unsigned int *)Y[0])[0] == 4u) {
                    if (sub_0001DFE0(A, X, 2) == 0)
                        goto err;
                } else if (Y[1] == 1u) {
                    if (sub_0001A5BC(A, X) == 0 || sub_0001E350(A, ((unsigned int *)Y[0])[0]) == 0)
                        goto err;
                } else {
                    if (sub_0001DD48(A, Y, X, (struct Stream8 *)ctx) == 0)
                        goto err;
                }
                if (sub_0001C050(A, A, D) == 0)
                    goto err;
            }
            {
                unsigned int *swp = B;

                B = M;
                M = D;
                D = X;
                X = A;
                A = swp;
            }
            sign = -sign;
        }
    }
    if (sign == -1 && sub_0001BF58(D, n, D) == 0)
        goto err;
    if (A[1] == 1u && ((unsigned int *)A[0])[0] == 1u && A[3] == 0u) {
        int ok;

        if (D[3] != 0u || sub_0001A008(D, n) >= 0)
            ok = sub_0001D5EC(R, D, n, ctx);
        else
            ok = (sub_0001A5BC(R, D) != 0);
        if (ok != 0)
            res = R;
    }
err:
    if (res == 0 && out == 0)
        sub_0001A208(R);
    sub_0001C798((struct Stream8 *)ctx);
    return (int)res;
}

/* --------------------------------------------------------------------------
 * Non-Nucleus (-Os) helpers moved out of src/nucleus/nucleus_helpers.c
 * -------------------------------------------------------------------------- */
extern unsigned int g_dma_hisr_obj[];
extern unsigned char g_dma_hisr_stack_eedc[];
extern void dma_irq_dispatch(void);
extern void dma_hisr_trigger(void);
extern unsigned int vic_get_irq_bit(int irq);
extern void vic_enable_irq(int irq);
extern void zero_704_bytes(void *p);
extern int Lisr_Register(int vec, unsigned int fn, unsigned int *old);
extern int Hisr_Create(unsigned char *hisr, const char *name, unsigned int entry,
                        unsigned char prio, unsigned int stack, unsigned int stack_size);

/* 0x000096B4 */
unsigned int nu_elapsed_ticks(void)
{
    return rtos_get_clock() - g_nu_tick_start;
}

/* 0x0001695C: create DMA_HISR, register DMA LISR on IRQ 3, and unmask controller. */
int dma_hisr_init(void)
{
    unsigned int old;
    int rc;

    rc = Hisr_Create((unsigned char *)g_dma_hisr_obj, "DMA_HISR", (unsigned int)dma_irq_dispatch,
                      1u, (unsigned int)g_dma_hisr_stack_eedc, 2048u);
    if (rc != 0)
        return rc;
    rc = Lisr_Register((int)vic_get_irq_bit(3), (unsigned int)dma_hisr_trigger, &old);
    if (rc != 0)
        return rc;
    vic_select_irq(3);
    vic_enable_irq(3);
    *(volatile unsigned int *)0xBC000024u = 1u;
    return 0;
}

/* 0x0001C840: allocate and zero 704-byte NCS context with refcount=1 at +0x284. */
unsigned int *Ncs_BnCtx_New(void)
{
    unsigned int *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 704u, 0u) == 0) {
        zero_704_bytes(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}

/* 0x0001D93C: allocate and zero 72-byte NCS context with refcount=1 at +0x40. */
void *Ncs_MontCtx_New(void)
{
    void *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 72u, 0u) == 0) {
        zero_3x20_1d700((unsigned char *)p);
        *(unsigned int *)((unsigned char *)p + 64) = 1u;
    }
    return p;
}
