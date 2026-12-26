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
extern int drv18_cmd_3f0(unsigned int idx);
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
extern void panic_code_16(void) __attribute__((noreturn));
extern volatile unsigned int g_var_ec00;
extern unsigned int g_wdog_state_ec48[];
extern unsigned int g_var_8390;
extern unsigned int drv15_get_3fb_dispatch(void);
extern void drv15_set_u32_3ea(unsigned int val);
extern int isspace(int c);
extern int isdigit(int c);
extern unsigned int g_err_tbl_8490[];
extern unsigned int g_vtable_89c4[];
extern void *Dyn_Reallocate(void *ptr, unsigned int new_size);
extern int drv17_get_info_3e8(unsigned int *hi, unsigned int *lo, unsigned char *flag);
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
extern int drv16_cmd_3eb(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned char *a6, unsigned int a7);
extern int drv16_cmd_3ec(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);
extern unsigned int nand_geom_get_18(void);
extern int nand_is_bad_block(unsigned int unused, unsigned int addr, unsigned int arg2);
extern void log_u32_hex(unsigned int ch, unsigned int val);
extern unsigned int nand_map_scaled(int idx);
extern void nand_stats_update_13(void);
extern void nand_stats_latch(void);
extern void zero_160_set_88(void *s, unsigned int val);
extern void bit_acc_feed_byte(unsigned char *s, unsigned char byte);
extern void bit_acc_push_f0f0(unsigned char *ctx, unsigned int byte);
extern void nop_f120(void);
extern unsigned int g_enc_cnt_d4dc[];
extern int atoi_simple(const char *s);
extern char *boot_get_version_str(void);
extern const char *boot_stage_banner(void);
extern const char *boot_print_banner(void);
extern const char *get_build_date_str(void);
extern int auth_is_dev_mode(void);
extern void call_8264_flag(const char *s);
extern int vtable89c4_call_fn2(unsigned char *d);
extern void nand_map_set(int idx, unsigned int val);
extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern unsigned int read_be16_mask_100d8(const void *p);
extern unsigned int tlv_read_len(const unsigned char *p);
extern char *u32_to_dec_str(unsigned int val, char *dst);
extern int drv15_is_zero_407(void);
extern void drv16_cmd_3ed(void);
extern unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry);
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
extern int asn1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
extern int asn1_string_set(unsigned int *str, const char *src, int len);
extern int bn_bn2bin(const unsigned int *bn, unsigned char *out);
extern unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num);
extern unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
extern unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);
extern void console_vprintf_ch(unsigned int ch, const char *fmt, va_list ap);
extern unsigned int get_flag_a402a72c(void);
extern int drv16_cmd_3e9(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned int a6);
extern void log_if_enabled_11974(void *h, const char *fmt, ...);
extern void boot_f3a0(const char *msg, const char *file);
extern void drv18_cmd_3ea(unsigned int pin, unsigned int val);
extern void drv18_cmd_3ee(unsigned int pin, unsigned int val);
extern unsigned int g_fastboot_cache_loaded[];
extern unsigned int drv15_get_3fa_dispatch(void);
extern unsigned int drv15_get_3fc_dispatch(void);
extern void wdog_disable(void);
extern int wdog_sp805_init(unsigned char flag);
extern unsigned int keypad_get_56(void);
extern unsigned int keypad_get_46(void);
extern unsigned int keypad_get_4e(void);
extern unsigned int nand_div_page_size(unsigned int addr);
extern unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride);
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
extern int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3,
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
extern int spi_nand_unlock_blocks(void);
extern unsigned int drv24_get_u32_3ea(void);
extern unsigned int drv24_get_u32_3e9(unsigned int a);
extern void pmu_step_freq_up(unsigned int ctx);
extern void pmu_set_rail_state(unsigned int a, unsigned int b, unsigned int c);
extern int drv25_read_u16_3eb(unsigned short *out);
extern void console_printf(const char *fmt, ...);
extern unsigned int poll_until_timeout(volatile unsigned int *reg, unsigned int val, unsigned int mask);
extern void fatal_error_handler(int code);
extern int Sem_Create(void *obj, const void *name, unsigned int a, unsigned int b);
extern int Dyn_Deallocate(void *p);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int Sem_Obtain(void *sem, int timeout);
extern int Sem_Release(void *sem);
extern int sys_create_mem_pools(void *p);
extern int boot_load_nand_image(unsigned int a, unsigned int *b, unsigned int c);
extern void bit_acc_flush_u16(unsigned char *s);
extern unsigned int ncs_crypto_malloc(unsigned int size);
extern int bn_num_bits_word(unsigned int x);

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
extern int nand_check_erase_blocks(unsigned int a, unsigned int b);
extern void nand_write_skip_bad(unsigned int a, unsigned int b, unsigned int c);
extern int pool_free_by_range(unsigned int addr);
extern int Ncs_Init_Sems(unsigned int h);
extern void zero_20_bytes(void *p);
extern unsigned short thunk_30ac(void);
extern unsigned short thunk_3078(void);
extern unsigned int pmu_get_clock_freq(unsigned int id);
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
    spi_nand_unlock_blocks();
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
        pmu_step_freq_up(ctx);
}

/* 0x000068F4 */
unsigned int pmu_wait_c00_68f4(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01000C00u);
    return poll_until_timeout((volatile unsigned int *)0x00005F68u, 0, 163);
}

/* 0x00006924 */
unsigned int pmu_wait_3000_6924(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01003000u);
    return poll_until_timeout((volatile unsigned int *)0x00005F88u, 0, 163);
}

/* 0x00006994 */
void pmu_pair_6954(unsigned int a)
{
    pmu_set_rail_state(a, 0, 2);
    pmu_set_rail_state(a, 1, 2);
}

/* 0x00007018 */
unsigned int clk_get_3(void) { return pmu_get_clock_freq(3); }

/* 0x00007020 */
unsigned int clk_get_2(void) { return pmu_get_clock_freq(2); }

/* 0x00007028 */
unsigned int clk_get_1(void) { return pmu_get_clock_freq(1); }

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

/* 0x0000968C: moved to src/nucleus/nucleus_helpers.c (-O2 -fno-tree-ter). */

/* 0x0000D958: read u16 from 0x7848, returning 0 on error. */
unsigned short read_u16_d958(void)
{
    unsigned short v = 0;
    if (drv25_read_u16_3eb(&v) != 0) {
        v = 0;
        console_printf((const char *)0x00020B62u);
    }
    return v;
}

/* 0x0000E274: sum popcounts across 9 keypad halfwords. */
unsigned char keypad_total_pressed(void)
{
    unsigned char total = 0;
    unsigned int i;

    for (i = 0; i < 18u; i += 2u)
        total = (unsigned char)(total + popcount_u32(*(const unsigned short *)((const unsigned char *)g_keypad_state + i)));
    return total;
}

/* 0x0000EB3C */
void drv_call_e8bc(unsigned int a, unsigned int b, unsigned int c)
{
    boot_load_nand_image(drv24_get_u32_3e9(a), b, c);
}

/* 0x0000EB5C */
void drv_call_12004(unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int v = drv24_get_u32_3e9(a);
    nand_write_skip_bad(b, c, v);
}

/* 0x0000EB84 */
void drv_call_11e90(unsigned int a)
{
    unsigned int v = drv24_get_u32_3ea();
    nand_check_erase_blocks(drv24_get_u32_3e9(a), v);
}

/* 0x0000EBA8: print NAND geometry info. */
void nand_print_info_eba8(void)
{
    unsigned int total = drv_get_total_size();
    unsigned int count = drv_get_info_18();
    unsigned int f28 = drv_get_info_28();
    console_printf((const char *)0x0002106Bu, f28, ((total >> 10) * count) >> 10);
}

/* 0x0000F0F0: push byte into bit accumulator struct and flush via 0xEF94. */
void bit_acc_push_f0f0(unsigned char *ctx, unsigned int byte)
{
    unsigned short bits = (unsigned short)(*(unsigned short *)(ctx + 0x9A) + 8u);
    unsigned int cnt = *(unsigned int *)(ctx + 4) + 1u;
    unsigned int val = (*(unsigned int *)(ctx + 0x9C) << 8) + byte;
    *(unsigned int *)(ctx + 4) = cnt;
    *(unsigned short *)(ctx + 0x9A) = bits;
    *(unsigned int *)(ctx + 0x9C) = val;
    bit_acc_flush_u16(ctx);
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
    if (p && pool_free_by_range((unsigned int)p))
        Dyn_Deallocate(p);
}

/* 0x000183C8, 0x000183E4, 0x000183E8: moved to src/misc_leaf2.c to prevent inlining. */
extern void ncs_x509_sig_free_nop(void *p);
extern void ncs_bn_recp_ctx_init_nop(void);
extern void ncs_bn_recp_ctx_free_nop(void);

/* 0x00018E50: rounded-up byte count from ASN.1 bit length. */
unsigned int bn_num_bits(unsigned int **bn);

int rsa_size(unsigned int *obj)
{
    return ((int)bn_num_bits((unsigned int **)obj[3]) + 7) / 8;
}

/* 0x000192D4: free child at +8 (if any) then free obj via 0x17A90. */
void nu_free_pair_192d4(void **obj)
{
    if (!obj)
        return;
    if (obj[2])
        ncs_crypto_free(obj[2]);
    obj[2] = 0;
    ncs_crypto_free(obj);
}

/* 0x00019EB4: moved to src/misc_leaf2.c to prevent inlining. */
extern void *get_var_89f4_addr(void);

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
unsigned int bn_num_bits(unsigned int **bn)
{
    unsigned int n = (unsigned int)bn[1];
    if (n == 0)
        return 0;
    n--;
    return bn_num_bits_word((unsigned int)bn[0][n]) + (n << 5);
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
void sha256_hw_read_digest(unsigned char *dst)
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
int asn1_check_eoc(unsigned char **pp, int n)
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
void *asn1_string_new_type(int a1)
{
    unsigned int *p = (unsigned int *)ncs_crypto_malloc(16);
    if (!p) {
        ncs_err_put_error(13, 116, 33, (int)"src/ncs_asn1_lib.c", 0x1a2);
    } else {
        p[0] = 0;
        p[1] = (unsigned int)a1;
        p[2] = 0;
        p[3] = 0;
    }
    return p;
}

/* 0x00019EE8: bit position of the highest non-zero byte of a 32-bit word (+24/16/8/0). */
int bn_num_bits_word(unsigned int x)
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
int bn_get_word_signed(unsigned int **bn)
{
    if ((int)bn_num_bits(bn) > 32)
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
int *ncs_bn_ctx_get(struct Stream8 *s)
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

extern void ncs_bn_ctx_end(struct Stream8 *s);

/* 0x000017C8: copy 5 low bytes from g_arr_9420 into dst[8 + {0,64,128,192,320}]. */
unsigned char *gpio_restore_row_bytes(unsigned char *dst)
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
unsigned int nand_skip_bad_blocks_stat(int idx1, int idx2)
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
int tlv_match_model_id(const unsigned char *ctx)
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

/* 0x00015BD4 moved to src/libc.c (-O2 -funroll-loops). */

/* 0x0001B8B0: right-align src into zero-padded dst, recording err_val in g_ncs_fe44. */
int rsa_pad_none_right_align(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val)
{
    g_ncs_fe44 = err_val;
    if (src_len > dst_len)
        return -1;
    memset(dst, 0, (unsigned int)(dst_len - src_len));
    memcpy_thunk(dst + (dst_len - src_len), src, (unsigned int)src_len);
    return dst_len;
}

/* 0x0000175C: snapshot 5 spaced bytes from base+8 into g_arr_9420[0..4]. */
void gpio_save_row_bytes(const unsigned char *base)
{
    unsigned int i;

    for (i = 0; i < 5u; i++) {
        unsigned int off = (i == 4u) ? 320u : (i * 64u);
        g_arr_9420[i] = base[8u + off];
    }
}

/* 0x00001A58: call optional callback, mark 5 spaced entries at +4/+12 with 0xFF, init ISRMGR. */
void gpio_hw_init_isrmgr(unsigned int *obj)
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
void isrmgr_hisr_handler(void)
{
    unsigned char i;

    for (i = 0; i < 33u; i++) {
        if (drv18_cmd_3f0(i) == 1) {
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
void sdram_replay_init_table(int mode)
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
    poll_until_timeout((volatile unsigned int *)sdram_get_reg4_bit8, 0u, 0x147u);
}

/* 0x000044D4: populate 20-byte NAND/SPI command descriptor. */
void spi_nand_build_cmd(unsigned char *desc, unsigned char op, unsigned int arg0, unsigned int arg2)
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
void nand_get_oob_wear_state(unsigned int unused, unsigned int addr, unsigned int *out, unsigned int arg3)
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
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len)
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
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len)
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
int nand_is_bad_block(unsigned int unused, unsigned int addr, unsigned int arg2)
{
    unsigned int psz = (unsigned short)nand_geom_page_size();
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned char i;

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
void nand_stats_flush_all(void)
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
int nand_check_erase_blocks(unsigned int addr, unsigned int count)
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
signed char device_id_format_chip_hex(char *out, unsigned int max_len)
{
    unsigned int lo, hi;
    unsigned char flag;

    if (max_len <= 32u)
        return -1;
    drv17_get_info_3e8(&lo, &hi, &flag);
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
char *boot_get_version_str(void)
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
unsigned int tlv_read_len(const unsigned char *p)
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
char *u32_to_dec_str(unsigned int val, char *dst)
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
void log_u32_hex(unsigned int ch, unsigned int val)
{
    volatile unsigned int canary = g_var_ec00;
    char buf[9];
    char *p = buf + 7;

    call_82c4_if_enabled(ch, "0x");
    while (p >= buf) {
        *p-- = (char)hex_nibble(val & 0xFu);
        val >>= 4;
    }
    buf[8] = '\0';
    call_82c4_if_enabled(ch, buf);
    if (canary != g_var_ec00)
        panic_code_16();
}

extern int wdog_sp805_init(unsigned char flag);

/* 0x000152C8: standard atoi (skip whitespace, optional +/- sign, decimal digits). */
int atoi_simple(const char *s)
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

/* 0x00015F14: moved to src/printf_fmt.c (-O2 -fno-strict-aliasing). */

/* 0x00017CAC: validate descriptor and dispatch g_vtable_89c4[ch].fn1. */
int vtable89c4_call_fn1(unsigned char *d)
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
int vtable89c4_call_fn2(unsigned char *d)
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

int rsa_pub_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[0])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_priv_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[2])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_priv_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[3])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_pub_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[1])(a0, a1, a2, (unsigned int)a3, a4);
}

/* 0x00019218: validate ASN.1 node buffer/length constraints, setting error code at node+8. */
int asn1_const_check_len(int *node)
{
    int ok = 1;

    if (node[3] == 33 && node[1] == 0) {
        if (!asn1_check_eoc((unsigned char **)node, (unsigned int)node[6])) {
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
int asn1_string_set(unsigned int *str, const char *src, int len)
{
    void *old;

    if (len < 0) {
        if (!src)
            return 0;
        len = (int)strlen(src);
    }
    if ((int)str[0] < len || str[2] == 0u) {
        old = (void *)str[2];
        if (!old)
            str[2] = ncs_crypto_malloc((unsigned int)(len + 1));
        else
            str[2] = (unsigned int)Dyn_Reallocate(old, (unsigned int)(len + 1));
        if (str[2] == 0u) {
            str[2] = (unsigned int)old;
            return 0;
        }
    }
    str[0] = (unsigned int)len;
    if (src) {
        memcpy_thunk((void *)str[2], src, (unsigned int)len);
        ((unsigned char **)str)[2][len] = '\0';
    }
    return 1;
}

/* 0x00019FAC: serialize little-endian limb bignum to big-endian byte array. */
int bn_bn2bin(const unsigned int *bn_raw, unsigned char *out)
{
    const struct NcsBn *bn = (const struct NcsBn *)bn_raw;
    int n = ((int)bn_num_bits((unsigned int **)bn) + 7) / 8;
    int i = n;

    while (i-- > 0) {
        unsigned int l = bn->d[i / 4];
        *out++ = (unsigned char)(l >> (8 * (i % 4)));
    }
    return n;
}

/* 0x0001A008: compare two multi-precision unsigned integers (a vs b). */
int bn_ucmp(const unsigned int *a_raw, const unsigned int *b_raw)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int i = a->top - b->top;
    const unsigned int *ap;
    const unsigned int *bp;

    if (i != 0)
        return i;
    ap = a->d;
    bp = b->d;
    for (i = a->top - 1; i >= 0; i--) {
        unsigned int t1 = ap[i];
        unsigned int t2 = bp[i];
        if (t1 != t2)
            return t1 > t2 ? 1 : -1;
    }
    return 0;
}

/* 0x0000EF94: flush bit accumulator in state struct into u16 output stream. */
void bit_acc_flush_u16(unsigned char *s)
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
void bit_acc_feed_byte(unsigned char *s, unsigned char byte)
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
unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt)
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
int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout_units)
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
int pool_check_range_min(unsigned int addr, unsigned int min_val)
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
void asn1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class)
{
    unsigned char *p = *pp;
    int i, ttag;

    i = constructed ? 0x20 : 0;
    i |= (tag_class & 0xC0);
    if (tag < 31) {
        *p++ = (unsigned char)(i | (tag & 0x1F));
    } else {
        *p++ = (unsigned char)(i | 0x1F);
        for (i = 0, ttag = tag; ttag > 0; i++)
            ttag >>= 7;
        ttag = i;
        while (i-- > 0) {
            p[i] = (unsigned char)(tag & 0x7F);
            if (i != (ttag - 1))
                p[i] |= 0x80u;
            tag >>= 7;
        }
        p += ttag;
    }
    if ((constructed == 2) && (len == 0)) {
        *p++ = 0x80u;
    } else {
        int l;
        if (len <= 127) {
            *p++ = (unsigned char)len;
        } else {
            l = len;
            for (i = 0; l > 0; i++)
                l >>= 8;
            *p++ = (unsigned char)(i | 0x80);
            l = i;
            while (i-- > 0) {
                p[i] = (unsigned char)(len & 0xFF);
                len >>= 8;
            }
            p += l;
        }
    }
    *pp = p;
}

/* 0x00019368: decode ASN.1 DER tag and length from *pp (bounded by max_len). */
int asn1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len)
{
    int i, ret;
    int l;
    unsigned char *p = *pp;
    int tag, xclass, inf;
    int max = max_len;

    if (!max)
        goto err;
    ret = *p & 0x20;
    xclass = *p & 0xC0;
    i = *p & 0x1F;
    if (i == 0x1F) {
        p++;
        if (--max == 0)
            goto err;
        l = 0;
        while (*p & 0x80) {
            l <<= 7;
            l |= *(p++) & 0x7F;
            if (--max == 0)
                goto err;
        }
        l <<= 7;
        l |= *(p++) & 0x7F;
        tag = l;
        if (--max == 0)
            goto err;
    } else {
        tag = i;
        p++;
        if (--max == 0)
            goto err;
    }
    *out_tag = tag;
    *out_class = xclass;
    if (*p == 0x80) {
        inf = 1;
        l = 0;
        p++;
    } else {
        inf = 0;
        i = *p & 0x7F;
        if (*p & 0x80) {
            if (i > 4)
                goto err;
            if (max-- == 0)
                goto err;
            p++;
            l = 0;
            while (i-- > 0) {
                if (max-- == 0)
                    goto err;
                l <<= 8;
                l |= *(p++);
            }
            if (l < 0)
                goto err;
        } else {
            l = i;
            p++;
        }
    }
    *out_len = l;
    *pp = p;
    return ret | inf;
err:
    ncs_err_put_error(13, 107, 120, (int)"src/ncs_asn1_lib.c", 160u);
    return 0x80;
}

/* 0x000197DC: assign signed 32-bit integer into ASN.1 INTEGER object. */
int asn1_int_set_long(int *obj, int val)
{
    int j, k;
    unsigned int i;
    unsigned char buf[5];
    int d;

    buf[0] = 0;
    obj[1] = 2;
    if (obj[0] < 5) {
        void *s;
        if (obj[2])
            ncs_crypto_free((void *)obj[2]);
        s = (void *)ncs_crypto_malloc(5u);
        obj[2] = (int)s;
        if (s)
            memset(s, 0, 5u);
    }
    if (!obj[2]) {
        ncs_err_put_error(13, 111, 33, (int)"src/ncs_a_int.c", 0x1A9u);
        return 0;
    }
    d = val;
    if (d < 0) {
        d = -d;
        obj[1] = 0x102;
    }
    for (i = 0; i < 4; i++) {
        if (d == 0)
            break;
        buf[i] = (unsigned char)(d & 0xFF);
        d >>= 8;
    }
    k = (int)i - 1;
    for (j = 0; j != (int)i; j++)
        ((unsigned char *)obj[2])[j] = buf[k--];
    obj[0] = j;
    return 1;
}

/* 0x0001A068: compare two signed multi-precision bignums (null-safe). */
int bn_cmp(const unsigned int *a_raw, const unsigned int *b_raw)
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
int pkcs1_check_type2_sslv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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
int pkcs1_check_type2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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
int pkcs1_check_type1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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

/* 0x0001B798: PKCS#1 v1.5 type-2 pad (random non-zero bytes via ncs_rand_bytes_stub). */
int pkcs1_add_type2(unsigned char *to, int tlen, const unsigned char *from, int flen)
{
    int pad_len;
    unsigned char *p;
    int i;

    if (tlen - 10 <= flen)
        return 0;
    p = to;
    *p++ = 0;
    *p++ = 2;
    pad_len = tlen - 3 - flen;
    if (ncs_rand_bytes_stub(p, pad_len) <= 0)
        return 0;
    for (i = 0; i < pad_len; i++) {
        if (*p == '\0')
            do {
                if (ncs_rand_bytes_stub(p, 1) <= 0)
                    return 0;
            } while (*p == '\0');
        p++;
    }
    *p++ = 0;
    memcpy_thunk(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B844: PKCS#1 v1.5 type-1 pad (0xFF bytes). */
int pkcs1_add_type1(unsigned char *to, int tlen, const unsigned char *from, int flen)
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
int oaep_mgf1(unsigned char *mask, int len, const unsigned char *seed, int seedlen)
{
    unsigned char ctx[128];
    unsigned char md[20];
    unsigned char cnt[4];
    int i;
    int out = 0;

    for (i = 0; out < len; i++) {
        cnt[0] = (unsigned char)((i >> 24) & 255);
        cnt[1] = (unsigned char)((i >> 16) & 255);
        cnt[2] = (unsigned char)((i >> 8) & 255);
        cnt[3] = (unsigned char)(i & 255);
        ncs_sha1_init_stub(ctx);
        ncs_sha1_update_stub(ctx, seed, (unsigned int)seedlen);
        ncs_sha1_update_stub(ctx, cnt, 4u);
        if (out + 20 <= len) {
            ncs_sha1_final_stub(ctx, mask + out);
            out += 20;
        } else {
            ncs_sha1_final_stub(ctx, md);
            memcpy_thunk(mask + out, md, (unsigned int)(len - out));
            out = len;
        }
    }
    return 0;
}

#define NCS_LO(a) ((a) & 0xFFFFu)
#define NCS_HI(a) (((a) & 0xFFFF0000u) >> 16)
#define NCS_L2H(a) (((a) << 16) & 0xFFFF0000u)

#define NCS_MUL64(l, h, bl, bh) do { \
    unsigned int m, m1, lt, ht; \
    lt = (l); ht = (h); \
    m = (bh) * lt; \
    lt = (bl) * lt; \
    m1 = (bl) * ht; \
    ht = (bh) * ht; \
    m = m + m1; if (m < m1) ht += 0x10000u; \
    ht += NCS_HI(m); \
    m1 = NCS_L2H(m); \
    lt = lt + m1; if (lt < m1) ht++; \
    (l) = lt; (h) = ht; \
} while (0)

#define NCS_MUL_ADD_STEP(r, a, bl, bh, c) do { \
    unsigned int l, h; \
    h = (a); l = NCS_LO(h); h = NCS_HI(h); \
    NCS_MUL64(l, h, (bl), (bh)); \
    l = l + (c); if (l < (c)) h++; \
    (c) = (r); \
    l = l + (c); if (l < (c)) h++; \
    (c) = h; (r) = l; \
} while (0)

#define NCS_MUL_STEP(r, a, bl, bh, c) do { \
    unsigned int l, h; \
    h = (a); l = NCS_LO(h); h = NCS_HI(h); \
    NCS_MUL64(l, h, (bl), (bh)); \
    l += (c); if (l < (c)) h++; \
    (c) = h; (r) = l; \
} while (0)

#define NCS_SQR64(lo, ho, in) do { \
    unsigned int l, h, m; \
    h = (in); l = NCS_LO(h); h = NCS_HI(h); \
    m = l * h; \
    l *= l; \
    h *= h; \
    h += (m & 0xFFFF8000u) >> 15; \
    m = (m & 0xFFFFu) << 17; \
    l = l + m; if (l < m) h++; \
    (lo) = l; (ho) = h; \
} while (0)

/* 0x0001C108: multi-precision multiply-add (rp[i] += ap[i] * w), returning carry. */
unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int c = 0u;
    unsigned int bl, bh;

    if (num <= 0)
        return 0u;
    bl = NCS_LO(w);
    bh = NCS_HI(w);
    for (;;) {
        NCS_MUL_ADD_STEP(rp[0], ap[0], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[1], ap[1], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[2], ap[2], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[3], ap[3], bl, bh, c);
        if (--num == 0) break;
        ap += 4;
        rp += 4;
    }
    return c;
}

/* 0x0001C2A4: multi-precision multiply (rp[i] = ap[i] * w), returning carry. */
unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int carry = 0u;
    unsigned int bl, bh;

    if (num <= 0)
        return 0u;
    bl = NCS_LO(w);
    bh = NCS_HI(w);
    for (;;) {
        NCS_MUL_STEP(rp[0], ap[0], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[1], ap[1], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[2], ap[2], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[3], ap[3], bl, bh, carry);
        if (--num == 0) break;
        ap += 4;
        rp += 4;
    }
    return carry;
}

/* 0x0001C414: multi-precision square words (rp[2*i..2*i+1] = ap[i]^2). */
void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num)
{
    if (num <= 0)
        return;
    for (;;) {
        NCS_SQR64(rp[0], rp[1], ap[0]);
        if (--num == 0) break;
        NCS_SQR64(rp[2], rp[3], ap[1]);
        if (--num == 0) break;
        NCS_SQR64(rp[4], rp[5], ap[2]);
        if (--num == 0) break;
        NCS_SQR64(rp[6], rp[7], ap[3]);
        if (--num == 0) break;
        ap += 4;
        rp += 8;
    }
}

/* 0x0001C528: multi-precision add words (rp[i] = ap[i] + bp[i]), returning carry. */
unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num)
{
    unsigned int c, l, t;

    if (num <= 0)
        return 0u;
    c = 0u;
    for (;;) {
        t = ap[0]; t += c; c = (t < c); l = t + bp[0]; c += (l < t); rp[0] = l;
        if (--num <= 0) break;
        t = ap[1]; t += c; c = (t < c); l = t + bp[1]; c += (l < t); rp[1] = l;
        if (--num <= 0) break;
        t = ap[2]; t += c; c = (t < c); l = t + bp[2]; c += (l < t); rp[2] = l;
        if (--num <= 0) break;
        t = ap[3]; t += c; c = (t < c); l = t + bp[3]; c += (l < t); rp[3] = l;
        if (--num <= 0) break;
        ap += 4;
        bp += 4;
        rp += 4;
    }
    return c;
}

/* 0x0001C618: 64-by-32 unsigned division (Knuth normalized 16-bit limbs). */
unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d)
{
    unsigned int dh, dl, q, ret = 0u, th, tl, t;
    int i, count = 2;

    if (d == 0u)
        return 0xFFFFFFFFu;
    i = bn_num_bits_word(d);
    i = 32 - i;
    if (h >= d)
        h -= d;
    if (i) {
        d <<= i;
        h = (h << i) | (l >> (32 - i));
        l <<= i;
    }
    dh = (d & 0xFFFF0000u) >> 16;
    dl = d & 0xFFFFu;
    for (;;) {
        if ((h >> 16) == dh)
            q = 0xFFFFu;
        else
            q = h / dh;
        th = q * dh;
        tl = dl * q;
        for (;;) {
            t = h - th;
            if ((t & 0xFFFF0000u) ||
                (tl <= ((t << 16) | ((l & 0xFFFF0000u) >> 16))))
                break;
            q--;
            th -= dh;
            tl -= dl;
        }
        t = tl >> 16;
        tl = (tl << 16) & 0xFFFF0000u;
        th += t;
        if (l < tl)
            th++;
        l -= tl;
        if (h < th) {
            h += d;
            q--;
        }
        h -= th;
        if (--count == 0)
            break;
        ret = q << 16;
        h = (h << 16) | (l >> 16);
        l = (l & 0xFFFFu) << 16;
    }
    ret |= q;
    return ret;
}

/* 0x0000463C: read SPI NAND feature reg 0xC0 and decode status bits [6:4]. */
unsigned int spi_nand_read_status_ecc(void)
{
    static const unsigned int tbl[3] = { 0u, 0u, 0xFFFFFFFFu };
    unsigned int desc[5];
    unsigned char st;

    spi_nand_build_cmd((unsigned char *)desc, 15u, 0xC0u, 0u);
    if (drv16_cmd_3eb(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u) == 0) {
        unsigned int bits = (st & 0x70u) >> 4;
        if (bits <= 2u)
            return tbl[bits];
    }
    return 0x80000001u;
}

/* 0x000046B0: check SPI NAND block-lock feature reg 0xA0 and clear if set. */
int spi_nand_unlock_blocks(void)
{
    unsigned int desc[5];
    unsigned char st = 0u;

    spi_nand_build_cmd((unsigned char *)desc, 15u, 0xA0u, 0u);
    drv16_cmd_3eb(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    if ((st & 0x7Cu) == 0u)
        return (int)0x80000001u;
    spi_nand_build_cmd((unsigned char *)desc, 31u, 0xA0u, 1u);
    st = 0u;
    return drv16_cmd_3ec(desc[0], desc[1], desc[2], desc[3], desc[4], (unsigned int)&st, 1u, 100u);
}

/* 0x0000476C: poll SPI NAND status register 0xC0 until OIP bit clears or timeout. */
int spi_nand_wait_ready(unsigned int timeout)
{
    unsigned int start = rtos_get_clock();
    unsigned int desc[5];
    unsigned char st;
    int err;

    spi_nand_build_cmd((unsigned char *)desc, 15u, 0xC0u, 0u);
    for (;;) {
        if (drv16_cmd_3eb(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u) != 0) {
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
    drv16_cmd_3eb(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    return (st & 1u) ? err : 0;
}

/* 0x00005634: scan all NAND blocks and print addresses of bad blocks. */
extern const char g_boot_100_msg[];

unsigned int nand_print_bad_blocks(unsigned int arg)
{
    unsigned int i;
    unsigned int count;
    unsigned int ch;

    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
    i = 0u;
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list --\r\n");
    count = 0u;
    while (i < nand_geom_get_18()) {
        if (nand_is_bad_block(0x20524157u, i * nand_geom_block_size(), arg) != 0) {
            ch = (unsigned int)drv_get_handle_8();
            count++;
            log_u32_hex(ch, i * nand_geom_block_size());
            call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
        }
        i++;
    }
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list end --\r\n");
    return count;
}

/* 0x00005B3C: NAND stats/map ioctl dispatcher. */
void nand_stats_drv_ioctl(void *unused, unsigned int *req)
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
        nand_stats_flush_all();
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

/* 0x0000E7C0: compress/encode stream using bit_acc_feed_byte + bit_acc_push_f0f0 with progress cb. */
void bit_encode_stream(unsigned int *ctx, unsigned int pct_start, unsigned int pct_end,
                  void (*progress_cb)(unsigned short))
{
    unsigned char state[160];
    const unsigned char *p = (const unsigned char *)ctx[2];
    const unsigned char *end = p + ctx[3];

    zero_160_set_88(state, ctx[8]);
    while (*(const unsigned int *)(state + 140) == 0u) {
        bit_acc_feed_byte(state, *p++);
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
unsigned int boot_get_version_u32(void)
{
    char *s = (char *)0x000217CAu;
    unsigned int i = 0u;
    unsigned int val = 0u;

    while (i < strlen(s)) {
        if (!isdigit((unsigned char)s[i])) {
            s[i] = '\0';
            break;
        }
        i++;
    }
    if (strlen(s) != 0u)
        val = (unsigned int)atoi_simple(s);
    return (val & 0xFFFFu) | 0x05000000u;
}

/* 0x0000FE58: moved to src/misc_leaf5.c (separate TU prevents inlining banner helpers). */

/* 0x0000FF44: build 21-byte descriptor on stack and dispatch vtable89c4_call_fn2. */
int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3,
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
    return vtable89c4_call_fn2(desc) == 0 ? 0 : -1;
}

/* 0x00010108: advance past current TLV entry if it stays within bound len. */
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound)
{
    unsigned int tag = read_be16_mask_100d8(p);
    unsigned int off;

    if (tag == 0xFFF0u)
        return 0;
    if (tag == 0x8000u || tag == 0x5000u || tag == 0x6000u)
        off = asn1_hdr_len_1007c(p) + 2u;
    else
        off = asn1_hdr_len_1007c(p) + tlv_read_len(p) + 2u;
    if (off >= bound)
        return 0;
    return p + off;
}

/* 0x00010250: decode 1/2/4-byte integer field from TLV entry into *out. */
int tlv_read_uint(const unsigned char *p, unsigned int *out)
{
    unsigned int len;
    unsigned char b;
    unsigned short h;
    unsigned int w;

    if (!p || !out)
        return 0;
    len = tlv_read_len(p) & 0xFFu;
    switch (len) {
    case 1u:
        memcpy_thunk(&b, asn1_skip_hdr_100c0((unsigned char *)p), 1u);
        *out = b;
        break;
    case 2u:
        memcpy_thunk(&h, asn1_skip_hdr_100c0((unsigned char *)p), 2u);
        *out = h;
        break;
    case 4u:
        memcpy_thunk(&w, asn1_skip_hdr_100c0((unsigned char *)p), 4u);
        *out = w;
        break;
    default:
        return 0;
    }
    return 1;
}

/* 0x0001072C: parse bounded ASCII decimal integer (len <= 99) with canary check. */
int ascii_parse_uint_bounded(const char *s, unsigned int len)
{
    volatile unsigned int canary = g_var_ec00;
    char buf[100];
    int val;

    if (len > 99u) {
        val = 0;
    } else {
        memset(buf, 0, 100u);
        memcpy_thunk(buf, s, len);
        val = atoi_simple(buf);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return val;
}

/* 0x00011888: log unsigned decimal integer with stack canary check. */
void log_u32_dec(unsigned int ch, unsigned int val)
{
    volatile unsigned int canary = g_var_ec00;
    char buf[32];

    call_82c4_if_enabled(ch, u32_to_dec_str(val, buf));
    if (canary != g_var_ec00)
        panic_code_16();
}

/* 0x00012E24: CX II remap saved section VA to cacheable/bufferable L1 entry. */
void cx2_mmu_remap_cached(void)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;
    unsigned int va = *(const unsigned int *)(base + 56u);

    if (!is_model_cx2())
        return;
    if (drv15_is_zero_407())
        drv16_cmd_3ed();
    va &= ~0xFFFFFu;
    mmu_set_l1_section(va, va | 0x812u);
}

/* 0x00012F20: measure GPIO/drv15 transition timing into 64-bit counters ec30/ec38/ec40. */
void pmu_idle_measure_cb(void)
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
int asn1_get_sequence_hdr(int *ctx, int *rem)
{
    int start = ctx[0];
    int rc = asn1_get_object((unsigned char **)ctx, ctx + 6, ctx + 4, ctx + 5, *rem);

    ctx[3] = rc;
    if (rc & 0x80) {
        ctx[2] = 6;
        return 0;
    }
    if (ctx[4] != 16) {
        ctx[2] = 7;
        return 0;
    }
    *rem -= (unsigned int)(ctx[0] - start);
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
int *asn1_string_dup(const int *src)
{
    int *dst;

    if (!src)
        return 0;
    dst = (int *)asn1_string_new_type(src[1]);
    if (!dst)
        return 0;
    if (!asn1_string_set((unsigned int *)dst, (const char *)src[2], src[0])) {
        nu_free_pair_192d4((void **)dst);
        return 0;
    }
    dst[3] = src[3];
    return dst;
}

/* 0x00019738: convert multi-precision bignum to ASN.1 INTEGER object. */
int *bn_to_asn1_int(const unsigned int *bn, int *dst)
{
    int bits;
    int sz;

    if (!dst) {
        dst = (int *)asn1_string_new_type(2);
        if (!dst) {
            ncs_err_put_error(13, 122, 4, (int)"src/ncs_a_int.c", 492u);
            return 0;
        }
    }
    if (bn[3])
        dst[1] = 0x102;
    else
        dst[1] = 2;
    bits = bn_num_bits((unsigned int **)bn);
    sz = (bits == 0) ? 0 : ((bits / 8) + 1);
    dst[2] = (int)ncs_crypto_malloc((unsigned int)(sz + 4));
    dst[0] = bn_bn2bin(bn, (unsigned char *)dst[2]);
    return dst;
}

/* 0x0001DC74: schoolbook multi-precision multiply (r = a[0..na-1] * b[0..nb-1]). */
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb)
{
    unsigned int *rr;

    if (na < nb) {
        int itmp = na;
        const unsigned int *ltmp = a;
        na = nb;
        a = b;
        nb = itmp;
        b = ltmp;
    }
    rr = &r[na];
    rr[0] = bn_mul_words(r, a, na, b[0]);
    for (;;) {
        if (--nb <= 0) return;
        rr[1] = bn_mul_add_words(&r[1], a, na, b[1]);
        if (--nb <= 0) return;
        rr[2] = bn_mul_add_words(&r[2], a, na, b[2]);
        if (--nb <= 0) return;
        rr[3] = bn_mul_add_words(&r[3], a, na, b[3]);
        if (--nb <= 0) return;
        rr[4] = bn_mul_add_words(&r[4], a, na, b[4]);
        rr += 4;
        r += 4;
        b += 4;
    }
}

/* 0x0001E144: schoolbook multi-precision square (r = a[0..n-1]^2, using scratch tmp). */
void bn_sqr_normal(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp)
{
    int i, j, max;
    const unsigned int *ap;
    unsigned int *rp;

    max = n * 2;
    ap = a;
    rp = r;
    rp[0] = rp[max - 1] = 0u;
    rp++;
    j = n;
    if (--j > 0) {
        ap++;
        rp[j] = bn_mul_words(rp, ap, j, ap[-1]);
        rp += 2;
    }
    for (i = n - 2; i > 0; i--) {
        j--;
        ap++;
        rp[j] = bn_mul_add_words(rp, ap, j, ap[-1]);
        rp += 2;
    }
    bn_add_words(r, r, r, max);
    bn_sqr_words(tmp, a, n);
    bn_add_words(r, r, tmp, max);
}

/* 0x0001E588: divide multi-precision unsigned bignum by 32-bit word, returning remainder. */
unsigned int bn_div_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    unsigned int ret;
    int i;

    if (bn->top == 0)
        return 0u;
    ret = 0u;
    for (i = bn->top - 1; i >= 0; i--) {
        unsigned int l = bn->d[i];
        unsigned int d = bn_div_words(ret, l, w);
        ret = l - d * w;
        bn->d[i] = d;
    }
    if (bn->top > 0 && bn->d[bn->top - 1] == 0u)
        bn->top--;
    return ret;
}

/* 0x000053A0: read NAND spare bytes for `count` pages and gather via nand_spare_gather. */
int nand_read_spare_pages(unsigned int *req, unsigned int arg1)
{
    volatile unsigned int canary = g_var_ec00;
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
            nand_spare_gather(spare, dst + i * n, n);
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
int nand_erase_block(unsigned int tag, unsigned int addr, unsigned int arg2)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned int desc[5];
    unsigned char st;
    int rc;

    if (tag != 0x20464658u && nand_is_bad_block(tag, blk, arg2) != 0)
        return 1;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    spi_nand_build_cmd((unsigned char *)desc, 6u, 0u, 0u);
    rc = drv16_cmd_3e9(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    spi_nand_build_cmd((unsigned char *)desc, 0xD8u, nand_div_page_size(blk), 0u);
    rc = drv16_cmd_3e9(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        return rc == 0 ? 1 : 0;
    spi_nand_build_cmd((unsigned char *)desc, 15u, 0xC0u, 0u);
    rc = drv16_cmd_3eb(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    if (rc == 0 && (st & 4u))
        rc = (int)0x80000003u;
    return rc == 0 ? 1 : 0;
}

/* 0x00005804: erase `count` consecutive NAND blocks via nand_erase_block. */
extern int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3);

/* 0x0000585C: issue SPI NAND reset command (0xFF), sleep 2 ticks, wait ready. */
int spi_nand_reset(void)
{
    unsigned int desc[5];
    int rc;

    spi_nand_build_cmd((unsigned char *)desc, 0xFFu, 0u, 0u);
    rc = drv16_cmd_3e9(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    nu_sleep_task(2u);
    if (rc == 0) {
        rc = spi_nand_wait_ready(100u);
        if (rc == 0)
            return 0;
    }
    log_if_enabled_11974(drv_get_handle_8(), "Reset Device failed! Status: 0x%x\r\n", rc);
    return rc;
}

/* 0x000086E0: formatted print to explicit channel via console_vprintf_ch. */
void console_printf_ch(unsigned int ch, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(ch, fmt, ap);
    va_end(ap);
}

/* 0x00008708: formatted print to default channel via console_vprintf_ch. */
void console_printf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(get_flag_a402a72c(), fmt, ap);
    va_end(ap);
}

/* 0x0000D39C: print system error code and enter panic handler. */
void boot_kernel_error(void)
{
    console_printf("system error: %d\r\n");
    boot_f3a0("Kernel error.", "panic.ldf");
}

/* 0x0000D3E8: set ship-mode GPIO pin 12 and log state. */
void boot_set_ship_mode(int on)
{
    drv18_cmd_3ea(12u, 0u);
    if (on) {
        console_printf("setShipMode:  TRUE\r\n");
        drv18_cmd_3ee(12u, 0u);
    } else {
        console_printf("setShipMode:  FALSE\r\n");
        drv18_cmd_3ee(12u, 1u);
    }
}

/* 0x0000D550: print selected boot option based on keypad chords. */
void boot_print_option(void)
{
    const char *msg;
    console_printf("Boot option: ");
    if (keypad_get_56())
        msg = "Download Boot Loader";
    else if (keypad_get_46())
        msg = "Download Manufacturing Data";
    else if (keypad_get_4e())
        msg = "Recovery Mode";
    else if (!keypad_total_pressed())
        msg = "Normal";
    else {
        console_printf("Normal (%d keys pressed)", keypad_total_pressed());
        goto done;
    }
    console_printf(msg);
done:
    console_printf(g_boot_100_msg);
}

extern unsigned int fastboot_header_valid(void);

/* 0x0000D6F8: verify CRC-32 for each fastboot segment descriptor. */
int fastboot_verify_segments_crc(unsigned int *bad_idx)
{
    const unsigned int *hdr = fastboot_cache_get();
    unsigned int i;

    for (i = 1u; i < hdr[6]; i++) {
        const unsigned int *seg = hdr + 11 + (i - 1u) * 4u;
        unsigned int crc = crc32_buf_strided((const unsigned char *)seg[0], seg[1] - seg[0], seg[2]);
        if (crc != seg[3]) {
            if (bad_idx)
                *bad_idx = i;
            return 0;
        }
    }
    return 1;
}

/* 0x0000DCCC: optionally start watchdog after boot timeout if CPU clock <= 60 MHz. */
void boot_maybe_start_wdog(void)
{
    if (g_fastboot_cache_loaded[0x10C / 4])
        return;
    if (drv15_get_3fa_dispatch() <= 0x03938700u) {
        if (rtos_get_clock() <= 600u)
            return;
        wdog_disable();
        wdog_sp805_init(2u);
    }
    g_fastboot_cache_loaded[0x10C / 4] = 1u;
}

/* 0x0000E6A4: print boot timing summary, sleep, mask IRQs, and jump to image. */
void boot_jump_to_image(const char *hdr)
{
    console_printf("\r\nBOOT: loading complete (%d", nu_elapsed_ticks());
    if (hdr) {
        console_printf(" ticks), launching <%s> image.\r\n", hdr + 112);
    } else {
        console_printf(" ticks), launching image.\r\n");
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

    console_printf("Clearing SDRAM...");
    t0 = rtos_get_clock();
    while (start < end) {
        *start = 0u;
        start += word_stride;
    }
    t1 = rtos_get_clock();
    console_printf("Done.\r\n");
    return t1 - t0;
}

/* 0x0000F1E0: block until battery level is OK. */
void boot_check_battery(void)
{
    console_printf("Checking battery level.\r\n");
    if (!batt_is_ok()) {
        console_printf("Battery is low - need to charge.\r\n");
        while (!batt_is_ok())
            nu_sleep_task(100u);
    }
    console_printf("Battery level is OK.\r\n");
}

/* 0x0000F274: shut down peripherals, configure wake IRQ 16, and trigger power-off. */
void boot_power_off(void)
{
    console_printf("Turning device off\n\r");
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

/* 0x0000F338: count down seconds and invoke reboot sequence boot_reboot_or_poweroff. */
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt)
{
    console_printf(g_boot_100_msg);
    while (secs != 0u) {
        console_printf("\rRestarting in %d  ", secs);
        secs--;
        nu_sleep_task(100u);
    }
    console_printf("\rRestarting now.                           \r\n");
    return boot_reboot_or_poweroff(mode, check_batt);
}

/* 0x0000F8B0: compute CRC-32 over buffer with optional byte stride (0 treated as 1). */
unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride)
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
void boot_print_clocks(void)
{
    unsigned int cpu = drv15_get_3fa_dispatch() / 1000000u;
    unsigned int ahb = drv15_get_3fb_dispatch() / 1000000u;
    unsigned int apb = drv15_get_3fc_dispatch() / 1000000u;

    console_printf("Clocks:  CPU = %d MHz AHB = %d MHz APB = %d MHz\r\n\r\n", cpu, ahb, apb);
}

/* 0x0000FF90: validate expected buffer sizes (32, 256, 270) and dispatch crypto_dispatch_desc21. */
int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned short a5)
{
    if (a3 == 256u && a5 == 0x10Eu && a1 == 32u)
        return crypto_dispatch_desc21(a0, 32u, a2, 256u, a4, 0x10Eu);
    return -1;
}

/* 0x00010178: scan TLV stream for target tag within bound length. */
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target)
{
    const unsigned char *p = buf;

    while (read_be16_mask_100d8(p) != target) {
        if (read_be16_mask_100d8(p) == 0xFFF0u)
            return 0;
        p = tlv_next_entry(p, (unsigned int)(buf + bound - p));
        if (!p)
            return 0;
    }
    return p;
}

/* 0x000101DC: locate sub-TLV tag 0x2A0 inside bounded container and return payload pointer. */
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len)
{
    const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)buf);
    unsigned int hlen = asn1_hdr_len_1007c(buf);
    unsigned short vlen = (unsigned short)tlv_read_len(buf);
    const unsigned char *found;

    if (vlen > (unsigned short)(bound - hlen))
        return 0;
    found = tlv_find_tag(payload, vlen, 0x2A0u);
    if (!found)
        return 0;
    *out_len = (unsigned short)tlv_read_len(found);
    return asn1_skip_hdr_100c0((unsigned char *)found);
}

/* 0x000103F0: find TLV tag 0x80E0 and copy up to 4 bytes into out+96 (len at out+92). */
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, unsigned char *out)
{
    const unsigned char *found = tlv_find_tag(buf, bound, 0x80E0u);

    if (found) {
        const unsigned char *payload = asn1_skip_hdr_100c0((unsigned char *)found);
        unsigned int n = tlv_read_len(found);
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
unsigned int version_parse_dotted(const char *s, unsigned int len)
{
    volatile unsigned int canary = g_var_ec00;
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
            a = (unsigned int)atoi_simple(buf);
            dot2 = (char *)memchr_nz((const unsigned char *)dot1, 100u - (unsigned int)(dot1 - buf), '.');
            if (dot2) {
                unsigned char b8;
                unsigned short c16;
                *dot2++ = '\0';
                v = a << 24;
                b8 = (unsigned char)atoi_simple(dot1);
                c16 = (unsigned short)atoi_simple(dot2);
                v = (v + c16) + ((unsigned int)b8 << 16);
            }
        }
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return v;
}

/* 0x00010C30: collect hex u16 entries for all TLV tags 0x8010 into out[104..]. */
int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, unsigned char *out)
{
    const unsigned char *p = buf;
    unsigned int rem = bound;

    *(unsigned int *)(out + 100) = 0u;
    for (;;) {
        const unsigned char *found = tlv_find_tag(p, rem, 0x8010u);
        unsigned int idx;
        if (!found)
            break;
        rem = (unsigned int)(buf + bound - found);
        idx = *(unsigned int *)(out + 100);
        *(unsigned short *)(out + 104 + idx * 2u) =
            hex_str_to_u16(asn1_skip_hdr_100c0((unsigned char *)found), tlv_read_len(found));
        *(unsigned int *)(out + 100) = idx + 1u;
        p = tlv_next_entry(found, rem);
        if (!p)
            break;
    }
    return 1;
}

/* 0x00011B28: register and initialize a driver descriptor, logging OK/FAIL. */
int drv_register_and_init(unsigned int *drv, unsigned int arg1, unsigned int arg2)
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
extern unsigned int asn1_i2c_int(const unsigned int *obj, unsigned char **pp);
extern void *bn_expand2(unsigned int *bn, unsigned int words);

/* 0x0000FA40: format 53-byte output via 0x0000F99C and copy tail len-1 bytes into dst. */
void *device_id_get_tail(void *dst, unsigned int len)
{
    volatile unsigned int canary = g_var_ec00;
    unsigned char tmp[56];
    void *ret = dst;

    if (len <= 1u) {
        ret = 0;
    } else {
        int n = (int)(signed char)device_id_format((char *)tmp, 53u);
        memset(dst, 0, len);
        memcpy_thunk(dst, tmp + (1 - (int)len + n), len - 1u);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return ret;
}

/* 0x00013AF8: wrapper forwarding buffer + length to 0x000144D4. */
extern int vsnprintf_bounded(unsigned char *dst, unsigned int len, unsigned int *p0, unsigned int max, unsigned int *p1);

int snprintf_wrapper(unsigned char *dst, unsigned int len, unsigned int arg2, unsigned int arg3)
{
    unsigned char tmp;

    if (len == 0u)
        return vsnprintf_bounded(&tmp, arg2, &arg3, 1u, &arg3);
    if (!dst)
        return -1;
    return vsnprintf_bounded(dst, arg2, &arg3, len, &arg3);
}

/* 0x000196C8: look up NCS entry via 0x0001A444 and mark flag if type == 0x102. */
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret);

unsigned int *asn1_int_to_bn(unsigned int *ctx, unsigned int key)
{
    unsigned int *entry = bn_bin2bn((const unsigned char *)ctx[2], (int)ctx[0], (unsigned int *)key);

    if (!entry) {
        ncs_err_put_error(13u, 112u, 107u, (int)"src/ncs_a_int.c", 0x202u);
    } else if (ctx[1] == 0x102u) {
        entry[3] = 1u;
    }
    return entry;
}

/* 0x00019E44: compute ASN.1 encoded size and optionally encode obj into out. */
unsigned int asn1_i2d_int(const void *obj, unsigned char *out)
{
    unsigned int len;
    unsigned int total;

    if (!obj)
        return 0u;
    len = asn1_i2c_int(obj, 0);
    total = (unsigned int)asn1_object_size(0u, len, 2u);
    if (out) {
        asn1_put_object(out, 0u, len, 2u, 0u);
        asn1_i2c_int(obj, (unsigned char **)out);
    }
    return total;
}

/* 0x0001A208: free NCS bigint buffer/struct according to ownership flags. */
void bn_free(unsigned int *bn)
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
unsigned int *bn_new(void)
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
void *bn_expand_clone(unsigned int *bn_raw, int words)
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
int bn_set_word(unsigned int *bn, unsigned int val)
{
    if ((int)bn[2] <= 0 && !bn_expand2(bn, 2u))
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
unsigned int *bn_copy(unsigned int *dst_raw, const unsigned int *src_raw)
{
    struct NcsBn *dst = (struct NcsBn *)dst_raw;
    const struct NcsBn *src = (const struct NcsBn *)src_raw;

    if (dst == src)
        return (unsigned int *)dst;
    if (src->top > dst->dmax && !bn_expand2((unsigned int *)dst, (unsigned int)src->top))
        return 0;
    memcpy_thunk(dst->d, src->d, (unsigned int)(src->top * 4));
    dst->top = src->top;
    if (dst->top == 0 && dst->d != 0)
        dst->d[0] = 0u;
    dst->neg = src->neg;
    return (unsigned int *)dst;
}

/* 0x0001A67C: zero-wipe and free an NCS bigint buffer and struct. */
void bn_clear_free(unsigned int *bn)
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
extern void drv_init_all(void);
extern void init_ec00_once(void);
extern void boot_check_nand(void);
extern void bn_free(unsigned int *bn);
extern unsigned int *Ncs_BnCtx_New(void);
extern int bn_div(void *unused, unsigned int *r, unsigned int *a, unsigned int *b, unsigned int *ctx);
extern int bn_sub(unsigned int *r, unsigned int *a, unsigned int *b);
extern int bn_uadd(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int bn_usub(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int ncs_add_lock(int *cnt, int delta, int mode);
extern int asn1_decode_80a0(unsigned int data, unsigned int len, void *out);
extern void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out);
extern int Part_Allocate(unsigned int pool, unsigned int *out, unsigned int flags);
extern int Part_Deallocate(void *ptr);
extern volatile unsigned int *get_var_cc5c_addr(void);
extern void *bn_expand2(unsigned int *bn, unsigned int words);

/* 0x0000977C: run init array, IRQ init, driver init, and boot NAND check. */
void boot_stage1_init(void)
{
    run_init_array();
    int r = irq4_dispatch_ff2c();
    if (r != 0)
        fatal_error_handler(r);
    drv_init_all();
    init_ec00_once();
    boot_check_nand();
}

/* 0x00003AAC: reallocate SDRAM init table array and copy count 8-byte pairs. */
void sdram_set_init_table(const unsigned int *ctx, unsigned int count, const void *src)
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
int tlv_parse_u32_pair_8080(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = tlv_find_tag((const unsigned char *)data, len, 0x8080u);
    const unsigned char *p;

    if (!tag)
        return 0;
    p = asn1_skip_hdr_100c0((unsigned char *)tag);
    out[8] = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
           | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
    if (tlv_read_len(tag) <= 4u) {
        out[9] = 0u;
    } else {
        p = asn1_skip_hdr_100c0((unsigned char *)tag) + 4u;
        out[9] = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
               | ((unsigned int)p[2] << 8) | (unsigned int)p[3];
    }
    return 1;
}

/* 0x00010620: parse version/flag/extra TLV tags 0x8020, 0x10, 0x8220. */
int tlv_parse_version_flags(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = tlv_find_tag((const unsigned char *)data, len, 0x8020u);
    const unsigned char *next;

    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = tlv_read_len(tag);
        unsigned int v = version_parse_dotted(p, l);
        out[18] = v;
        out[19] = v;
        next = tlv_next_entry(tag, len - ((unsigned int)tag - data));
        if (next) {
            const unsigned char *tag2 = tlv_find_tag(next, len - ((unsigned int)next - data), 0x8020u);
            if (tag2) {
                const char *p2 = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag2);
                unsigned int l2 = tlv_read_len(tag2);
                out[19] = version_parse_dotted(p2, l2);
            }
        }
    }
    tag = tlv_find_tag((const unsigned char *)data, len, 0x10u);
    if (tag) {
        int r = tlv_read_uint(tag, &out[20]);
        if (!r)
            return 0;
    }
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8220u);
    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = tlv_read_len(tag);
        out[21] = version_parse_dotted(p, l);
    }
    return 1;
}

/* 0x00010CBC: initialize and populate 132-byte TLV descriptor struct. */
int tlv_init_header_desc(unsigned int data, unsigned int len, unsigned int *out)
{
    int rc = 0;

    memset(out, 0, 132u);
    out[10] = data;
    out[11] = len;
    tlv_read_str_8040(data, len, (unsigned char *)out);
    if (tlv_parse_u32_pair_8080(data, len, out)
        && asn1_decode_80a0(data, len, out)
        && tlv_parse_version_flags(data, len, out)
        && tlv_collect_tags_8010((const unsigned char *)data, len, (unsigned char *)out)) {
        tlv_read_tag_80e0((const unsigned char *)data, len, (unsigned char *)out);
        rc = 1;
    }
    return rc;
}

/* 0x000139B0: allocate from first matching pool in g_range_tbl_ed80. */
unsigned int pool_alloc_from_ranges(unsigned int size)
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
unsigned int pool_alloc_or_fallback(int size)
{
    unsigned int p;
    int r;

    if (size <= 0)
        return 0u;
    p = pool_alloc_from_ranges((unsigned int)size);
    if (p != 0u)
        return p;
    r = Dyn_Allocate(
        g_pool_8488, &p, (unsigned int)size, 0u);
    if (r == 0)
        return p;
    if (r == -22 || r == -32)
        *get_var_cc5c_addr() = 12u;
    else
        fatal_error_handler(r);
    return 0u;
}

/* 0x00013A30: look up addr in g_range_tbl_ed80 and invoke Part_Deallocate. */
int pool_free_by_range(unsigned int addr)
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
void rsa_free(unsigned int *obj)
{
    int r;

    if (!obj)
        return;
    r = ncs_add_lock((int *)&obj[11], -1, 2);
    if (r > 0)
        return;
    {
        int (*cleanup)(unsigned int *) = *(int (**)(unsigned int *))(obj[2] + 28u);
        if (cleanup) {
            if (!cleanup(obj))
                return;
        }
    }
    if (obj[3]) bn_clear_free((unsigned int *)obj[3]);
    if (obj[4]) bn_clear_free((unsigned int *)obj[4]);
    if (obj[5]) bn_clear_free((unsigned int *)obj[5]);
    if (obj[6]) bn_clear_free((unsigned int *)obj[6]);
    if (obj[7]) bn_clear_free((unsigned int *)obj[7]);
    if (obj[8]) bn_clear_free((unsigned int *)obj[8]);
    if (obj[9]) bn_clear_free((unsigned int *)obj[9]);
    if (obj[10]) bn_clear_free((unsigned int *)obj[10]);
    if (obj[16]) {
        if (Dyn_Deallocate((void *)(obj[16])) != 0)
            g_ncs_fe44 = 2u;
    }
    if (Dyn_Deallocate((void *)(obj)) != 0)
        g_ncs_fe44 = 2u;
}

/* 0x00018F74: allocate and initialize a 68-byte NCS object with vtable 0x22310. */
unsigned int *rsa_new(void)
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
void *bn_expand2(unsigned int *bn_raw, unsigned int words)
{
    if ((int)words > (int)((struct NcsBn *)bn_raw)->dmax) {
        void *np = bn_expand_clone(bn_raw, (int)words);
        if (np) {
            if (((struct NcsBn *)bn_raw)->d != 0 && Dyn_Deallocate(((struct NcsBn *)bn_raw)->d) != 0)
                g_ncs_fe44 = 2u;
            ((struct NcsBn *)bn_raw)->d = (unsigned int *)np;
            ((struct NcsBn *)bn_raw)->dmax = (int)words;
        } else {
            bn_raw = 0;
        }
    }
    return bn_raw;
}

/* 0x0001C050: signed NCS bigint add (a + b). */
int bn_add(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    const struct NcsBn *tmp;
    int a_neg = a->neg, ret;

    if (a_neg ^ b->neg) {
        if (a_neg) {
            tmp = a; a = b; b = (struct NcsBn *)tmp;
        }
        if (bn_ucmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
            if (!bn_usub(r_raw, (const unsigned int *)b, (const unsigned int *)a))
                return 0;
            r->neg = 1;
        } else {
            if (!bn_usub(r_raw, (const unsigned int *)a, (const unsigned int *)b))
                return 0;
            r->neg = 0;
        }
        return 1;
    }
    if (!bn_uadd(r_raw, (const unsigned int *)a, (const unsigned int *)b))
        return 0;
    if (a_neg)
        r->neg = 1;
    else
        r->neg = 0;
    return 1;
}

/* 0x0001C7DC: free 32 NCS bigints at offset +4 (stride 20) and optionally struct. */
void ncs_bn_ctx_free(unsigned int *ctx)
{
    int i;

    if (!ctx)
        return;
    for (i = 0; i < 32; i++)
        bn_clear_free((unsigned int *)((unsigned char *)ctx + i * 20 + 4));
    if (ctx[161] & 1u) {
        if (Dyn_Deallocate(ctx) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001D5EC: multiply a*b mod ctx and adjust negative sign by adding m. */
int bn_mod_norm(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx)
{
    if (!bn_div(0, r, a, m, ctx))
        return 0;
    if (r[3] == 0u)
        return 1;
    if (m[3] != 0u)
        return bn_sub(r, r, m);
    return bn_add(r, r, m);
}

/* 0x0001D8F0: free 3 NCS bigints inside ctx and optionally free ctx. */
void bn_mont_ctx_free(unsigned int *ctx)
{
    if (!ctx)
        return;
    bn_free(&ctx[0]);
    bn_free(&ctx[5]);
    bn_free(&ctx[10]);
    if (ctx[16] & 1u) {
        if (Dyn_Deallocate((void *)(ctx)) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001E350: multiply NCS bigint by single 32-bit word. */
int bn_mul_word(unsigned int *bn, unsigned int w)
{
    unsigned int carry;

    if (bn[1] != 0u) {
        if (w == 0u)
            return bn_set_word(bn, 0u) != 0;
        carry = bn_mul_words((unsigned int *)bn[0], (const unsigned int *)bn[0], (int)bn[1], w);
        if (carry != 0u) {
            if ((int)bn[1] >= (int)bn[2] && !bn_expand2(bn, bn[1] + 1u))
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

/* 0x0001E610: compute a^w? (bn_div(a, w) -> bitlen/val via bn_get_word_signed). */
int bn_mod_word_via_div(unsigned int *a, unsigned int w)
{
    unsigned int tmp1[5], tmp2[5];
    unsigned int *ctx;
    int res = 0;

    zero_20_bytes(tmp1);
    zero_20_bytes(tmp2);
    ctx = Ncs_BnCtx_New();
    if (ctx) {
        if (bn_set_word(tmp1, w) && bn_div(0, tmp2, a, tmp1, ctx))
            res = bn_get_word_signed((unsigned int **)tmp2);
        ncs_bn_ctx_free(ctx);
    }
    bn_free(tmp1);
    bn_free(tmp2);
    return res;
}

extern void *asn1_c2i_int(void *out, const char **p, unsigned int len);
extern int bn_mul(unsigned int *r, const unsigned int *a, const unsigned int *b, struct Stream8 *ctx);
extern int bn_sqr(unsigned int *r, const unsigned int *a, struct Stream8 *ctx);
extern int bn_from_montgomery(unsigned int *r, int a, unsigned int *m, unsigned int *ctx);

/* 0x00010498: extract and right-trim ASCII field from TLV tag 0x8040. */
void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out)
{
    unsigned char *dst = out + 112u;
    const unsigned char *tag;

    memset(dst, 0, 17u);
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8040u);
    if (tag) {
        unsigned int n = tlv_read_len(tag);
        if (n > 16u)
            n = 16u;
        memcpy_thunk(dst, asn1_skip_hdr_100c0((unsigned char *)tag), n);
        {
            unsigned char *p = out + 112u + n;
            while (n-- != 0u) {
                if (p[-1] != ' ')
                    break;
                *--p = 0u;
            }
        }
    } else {
        dst[0] = '?';
    }
}

/* 0x00019C50: decode ASN.1 integer tag and delegate to asn1_c2i_int. */
void *asn1_d2i_int(void *out, const char **pp, unsigned int max)
{
    const char *p = *pp;
    int len, tag, xclass, i;
    void *res;

    if (asn1_get_object((unsigned char **)&p, &len, &tag, &xclass, (int)max) & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    res = asn1_c2i_int(out, &p, (unsigned int)len);
    if (res)
        *pp = p;
    return res;
err:
    ncs_err_put_error(13, 128, i, (int)"src/ncs_a_int.c", 0xF4u);
    return 0;
}

/* 0x0001A3A4: set bit index bit_idx in NCS bigint word array, growing as needed. */
int bn_set_bit(unsigned int *bn_raw, int bit_idx)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int word = bit_idx / 32;

    if (bn->top <= word) {
        int i;
        if (word >= bn->dmax && !bn_expand2((unsigned int *)bn, (unsigned int)(word + 1)))
            return 0;
        for (i = bn->top; i < word + 1; i++)
            bn->d[i] = 0u;
        bn->top = word + 1;
    }
    bn->d[word] |= (1u << (bit_idx % 32));
    return 1;
}

/* 0x0001D66C: compute bigint op on ctx stack and apply bn_mod_norm. */
int bn_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = bn_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = bn_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && bn_mod_norm(r, (unsigned int *)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001DBE0: compute bigint op on ctx stack and apply bn_from_montgomery. */
int bn_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = bn_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = bn_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && bn_from_montgomery(r, (int)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int bn_cmp(const unsigned int *a, const unsigned int *b);
extern unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
extern int bn_usub(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int bn_gcd_binary(unsigned int *a, unsigned int *b);
extern unsigned int *rsa_d2i_priv_key(unsigned int **out, const unsigned char **pp, int len);
extern void rsa_free(unsigned int *obj);
extern int bn_sub_word(unsigned int *bn, unsigned int w);

/* 0x00018074: parse key, allocate output buffer, run rsa_priv_encrypt_vt, free key. */
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    void *buf = 0;
    int rc;

    g_ncs_fe44 = err;
    rsa_d2i_priv_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        unsigned int sz = (unsigned int)rsa_size((unsigned int *)key) + 1u;
        rc = Dyn_Allocate(
            g_ncs_fe40, &buf, sz, 0u);
        if (rc == 0) {
            int n = rsa_priv_encrypt_vt(a2, a1, (unsigned int)buf, (unsigned int *)key, 1u);
            if (n > 0) {
                *out_buf = buf;
                *out_len = n;
            }
            goto free_key;
        }
    } else {
        rc = -5255;
    }
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
free_key:
    if (key)
        rsa_free((unsigned int *)key);
    return rc;
}

#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)
#define NCS_BN_EXPAND(a, bits) (((((((bits) + 32) - 1) / 32)) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(((bits) / 32) + 1)))
#define NCS_BN_WEXPAND(a, words) (((words) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(words)))

/* 0x0001A444: decode big-endian byte string into NCS bigint. */
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret)
{
    struct NcsBn *bn;
    unsigned int i, m, n, l;

    if (!ret)
        ret = bn_new();
    if (!ret)
        return 0;
    bn = (struct NcsBn *)ret;
    l = 0u;
    n = (unsigned int)len;
    if (n == 0u) {
        bn->top = 0;
        return ret;
    }
    if (NCS_BN_EXPAND(bn, (int)(n + 2) * 8) == 0)
        return 0;
    i = ((n - 1u) / 4u) + 1u;
    m = (n - 1u) % 4u;
    bn->top = (int)i;
    bn->neg = 0;
    while (n-- > 0u) {
        l = (l << 8) | *(s++);
        if (m-- == 0u) {
            bn->d[--i] = l;
            l = 0u;
            m = 3u;
        }
    }
    NCS_BN_FIX_TOP(bn);
    return ret;
}

/* 0x0001BE50: unsigned NCS bigint addition (r = |a| + |b|). */
int bn_uadd(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int i;
    int max, min;
    unsigned int *rp;
    const unsigned int *ap, *bp;
    unsigned int carry, t1;
    const struct NcsBn *tmp;

    if (a->top < b->top) {
        tmp = a; a = b; b = tmp;
    }
    max = a->top;
    min = b->top;
    if (max >= r->dmax && !bn_expand2(r_raw, (unsigned int)(max + 1)))
        return 0;
    r->top = max;
    ap = a->d;
    bp = b->d;
    rp = r->d;
    carry = bn_add_words(rp, ap, bp, min);
    rp += min;
    ap += min;
    bp += min;
    i = min;
    if (carry) {
        while (i < max) {
            i++;
            t1 = *ap++;
            if ((*rp++ = t1 + 1u) >= t1) {
                carry = 0u;
                break;
            }
        }
        if ((i >= max) && carry) {
            *rp++ = 1u;
            r->top++;
        }
    }
    if (rp != ap) {
        for (; i < max; i++)
            *rp++ = *ap++;
    }
    r->neg = 0;
    return 1;
}

/* 0x0001BF58: signed NCS bigint subtraction (r = a - b). */
int bn_sub(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    int max;
    int add = 0, neg = 0;
    struct NcsBn *tmp;

    if (a->neg) {
        if (b->neg) {
            tmp = a; a = b; b = tmp;
        } else {
            add = 1; neg = 1;
        }
    } else {
        if (b->neg) {
            add = 1; neg = 0;
        }
    }
    if (add) {
        if (!bn_uadd(r_raw, (const unsigned int *)a, (const unsigned int *)b))
            return 0;
        r->neg = neg;
        return 1;
    }
    max = (a->top > b->top) ? a->top : b->top;
    if (max > r->dmax && !bn_expand2(r_raw, (unsigned int)max))
        return 0;
    if (bn_ucmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
        if (!bn_usub(r_raw, (const unsigned int *)b, (const unsigned int *)a))
            return 0;
        r->neg = 1;
    } else {
        if (!bn_usub(r_raw, (const unsigned int *)a, (const unsigned int *)b))
            return 0;
        r->neg = 0;
    }
    return 1;
}

/* 0x0001E3D4: add single u32 word to signed NCS bigint. */
int bn_add_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i = 0;

    if (bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = bn_sub_word(bn_raw, w);
        if (!((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0))
            bn->neg = !bn->neg;
        return r;
    }
    if (bn->top >= bn->dmax && !bn_expand2(bn_raw, (unsigned int)(bn->top + 1)))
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
int bn_sub_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i;

    if ((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0 || bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = bn_add_word(bn_raw, w);
        bn->neg = 1;
        return r;
    }
    if (bn->top == 1 && bn->d[0] < w) {
        bn->d[0] = w - bn->d[0];
        bn->neg = 1;
        return 1;
    }
    for (i = 0; ; ) {
        if (bn->d[i] >= w) {
            bn->d[i] -= w;
            break;
        } else {
            bn->d[i] = bn->d[i] - w;
            i++;
            w = 1u;
        }
    }
    if (bn->d[i] == 0u && i == bn->top - 1)
        bn->top--;
    return 1;
}

/* 0x0001EE20: compute GCD of two NCS bigints via bn_gcd_binary. */
int bn_gcd(unsigned int *r_raw, const unsigned int *a_in, const unsigned int *b_in, struct Stream8 *ctx)
{
    struct NcsBn *a, *b, *t;
    int ret = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    a = (struct NcsBn *)ncs_bn_ctx_get(ctx);
    b = (struct NcsBn *)ncs_bn_ctx_get(ctx);
    if (a == 0 || b == 0)
        goto err;
    if (bn_copy(a, a_in) == 0)
        goto err;
    if (bn_copy(b, b_in) == 0)
        goto err;
    a->neg = 0;
    b->neg = 0;
    if (bn_cmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
        struct NcsBn *tmp = a; a = b; b = tmp;
    }
    t = (struct NcsBn *)bn_gcd_binary((unsigned int *)a, (unsigned int *)b);
    if (t == 0)
        goto err;
    if (bn_copy(r_raw, t) == 0)
        goto err;
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern void ncs_crypto_free(void *p);
extern int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md);
extern int ncs_rand_bytes_stub(unsigned char *buf, int num);
extern int bn_rshift(unsigned int *r, const unsigned int *a, int n);
extern int bn_lshift(unsigned int *r, const unsigned int *a, int n);

/* 0x00010D74: parse full TLV header descriptor via tlv_init_header_desc and sub-tags. */
int tlv_parse_header_desc(unsigned int data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag;

    if (!tlv_init_header_desc(data, len, out))
        return 0;
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8000u);
    if (!tag)
        return 0;
    out[0] = asn1_hdr_len_1007c(tag) + tlv_read_len(tag) + 2u;
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8200u);
    if (tag) {
        out[6] = tlv_read_len(tag);
        out[5] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    } else {
        out[5] = 0u;
        out[6] = 0u;
    }
    tag = tlv_find_tag((const unsigned char *)data, len, 0x8210u);
    if (tag) {
        const unsigned char *p = asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int v;
        memcpy_thunk(&out[7], p, 4u);
        v = out[7];
        out[7] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    } else {
        out[7] = 0u;
    }
    if (out[6] == 0u) {
        tag = tlv_find_tag((const unsigned char *)data, len, 0x8070u);
        if (!tag)
            return 0;
        out[3] = tlv_read_len(tag);
        out[1] = (unsigned int)asn1_skip_hdr_100c0((unsigned char *)tag) - data;
    } else {
        unsigned int off = out[6] + out[5] + 6u;
        out[3] = out[0] - off;
        out[1] = off;
    }
    out[10] = data;
    out[11] = out[6] == 0u ? out[1] : out[5];
    return 1;
}

/* 0x00018654: measure and DER-encode a 2-bigint SEQUENCE (p, q). */
int rsa_i2d_pub_key_seq(const unsigned int *obj, unsigned char **pp)
{
    unsigned int *pair[2];
    int i, max_len = 0, body_len = 0, total;

    if (!obj)
        return 0;
    pair[0] = (unsigned int *)obj[3];
    pair[1] = (unsigned int *)obj[4];
    for (i = 0; i < 2; i++) {
        int bits = bn_num_bits(pair[i]);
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
        asn1_put_object(&cur, 1, body_len, 16, 0);
        item[1] = 2u;
        if (Dyn_Allocate(
                g_ncs_fe40, &tmp, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        item[0] = (unsigned int)bn_bn2bin(pair[0], tmp);
        asn1_i2d_int(item, 0);
        item[0] = (unsigned int)bn_bn2bin(pair[1], tmp);
        asn1_i2d_int(item, 0);
        if (Dyn_Deallocate((void *)(tmp)) != 0)
            g_ncs_fe44 = 2u;
        *pp = cur;
    }
    return total;
}

/* 0x000198E8: decode DER INTEGER into ASN.1 string struct. */
unsigned int *asn1_d2i_int_str(unsigned int **out_pp, char **pp, int max_len)
{
    unsigned int *obj;
    const unsigned char *p;
    unsigned char *s;
    int len;
    int inf, tag, xclass;
    int i;

    if (!out_pp || !(obj = *out_pp)) {
        if (!(obj = (unsigned int *)asn1_string_new_type(2)))
            return 0;
        obj[1] = 2u;
    } else {
        obj = *out_pp;
    }
    p = (const unsigned char *)*pp;
    inf = asn1_get_object((unsigned char **)&p, &len, &tag, &xclass, max_len);
    if (inf & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    s = (unsigned char *)ncs_crypto_malloc((unsigned int)(len + 1));
    if (!s) {
        i = 33;
        goto err;
    }
    obj[1] = 2u;
    if (len) {
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy_thunk(s, p, (unsigned int)len);
        p += len;
    }
    if (obj[2]) {
        ncs_crypto_free((void *)obj[2]);
        obj[2] = (unsigned int)s;
    } else {
        obj[2] = (unsigned int)s;
    }
    obj[0] = (unsigned int)len;
    if (out_pp)
        *out_pp = obj;
    *pp = (char *)p;
    return obj;
err:
    ncs_err_put_error(13, 280, i, (int)"src/ncs_a_int.c", 401u);
    if (!out_pp || *out_pp != obj)
        nu_free_pair_192d4(obj);
    obj = 0;
    return obj;
}

/* 0x00019CE8: encode ASN.1 INTEGER value bytes (two's complement if negative). */
unsigned int asn1_i2c_int(const unsigned int *obj, unsigned char **pp)
{
    int pad = 0, ret, i, neg;
    unsigned char *p, pb = 0;
    const unsigned char *n;
    const unsigned char *data;
    int len;

    if (!obj || !obj[2])
        return 0u;
    data = (const unsigned char *)obj[2];
    len = (int)obj[0];
    neg = (int)(obj[1] & 0x100u);
    if (len == 0) {
        ret = 1;
    } else {
        ret = len;
        i = data[0];
        if (!neg && (i > 127)) {
            pad = 1;
            pb = 0;
        } else if (neg) {
            if (i > 128) {
                pad = 1;
                pb = 0xFFu;
            } else if (i == 128) {
                for (i = 1; i < len; i++) {
                    if (data[i]) {
                        pad = 1;
                        pb = 0xFFu;
                        break;
                    }
                }
            }
        }
        ret += pad;
    }
    if (!pp)
        return (unsigned int)ret;
    p = *pp;
    if (pad)
        *p++ = pb;
    if (len == 0) {
        *p++ = 0;
    } else if (!neg) {
        memcpy_thunk(p, data, (unsigned int)len);
    } else {
        n = data + len - 1;
        p += len - 1;
        i = len;
        while (!*n) {
            *p-- = 0;
            n--;
            i--;
        }
        *p-- = (unsigned char)(((*n--) ^ 0xFFu) + 1u);
        i--;
        for (; i > 0; i--)
            *p-- = (unsigned char)(*n-- ^ 0xFFu);
    }
    *pp += ret;
    return (unsigned int)ret;
}

/* 0x0001BBA4: RSA-OAEP encode message into em[0..em_len-1]. */
int oaep_pad(unsigned char *to, int tlen, const unsigned char *from, int flen,
             const unsigned char *param, int plen)
{
    int i, emlen = tlen - 1;
    unsigned char *db, *seed;
    unsigned char *dbmask, seedmask[20];

    if (flen > emlen - 41)
        return 0;
    if (emlen < 41)
        return 0;
    if (Dyn_Allocate(g_ncs_fe40, &dbmask, (unsigned int)(emlen - 20), 0u) != 0)
        return 0;
    to[0] = 0;
    seed = to + 1;
    db = to + 21;
    if (ncs_sha1_stub(param, (unsigned int)plen, db) == 0)
        return 0;
    memset(db + 20, 0, (unsigned int)(emlen - flen - 41));
    db[emlen - flen - 21] = 1;
    memcpy_thunk(db + emlen - flen - 20, from, (unsigned int)flen);
    if (ncs_rand_bytes_stub(seed, 20) <= 0)
        return 0;
    oaep_mgf1(dbmask, emlen - 20, seed, 20);
    for (i = 0; i < emlen - 20; i++)
        db[i] ^= dbmask[i];
    oaep_mgf1(seedmask, 20, db, emlen - 20);
    for (i = 0; i < 20; i++)
        seed[i] ^= seedmask[i];
    if (Dyn_Deallocate(dbmask) != 0)
        g_ncs_fe44 = 2u;
    return 1;
}

/* 0x0001BD10: unsigned NCS bigint subtraction (r = a - b, requires |a| >= |b|). */
int bn_usub(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    const unsigned int *ap;
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int max, min;
    unsigned int t1, t2, *rp;
    const unsigned int *bp;
    int i, carry;

    if (a->top < b->top)
        return 0;
    max = a->top;
    min = b->top;
    if (max > r->dmax && !bn_expand2(r_raw, (unsigned int)max))
        return 0;
    ap = a->d;
    bp = b->d;
    rp = r->d;
    carry = 0;
    for (i = 0; i < min; i++) {
        t1 = *ap++;
        t2 = *bp++;
        if (carry) {
            carry = (t1 <= t2);
            t1 = t1 - t2 - 1u;
        } else {
            carry = (t1 < t2);
            t1 = t1 - t2;
        }
        *rp++ = t1;
    }
    if (carry) {
        while (i < max) {
            i++;
            t1 = *ap++;
            t2 = t1 - 1u;
            *rp++ = t2;
            if (t1 > t2)
                break;
        }
    }
    memcpy_thunk(rp, ap, sizeof(*rp) * (unsigned int)(max - i));
    r->top = max;
    r->neg = 0;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001DD48: signed NCS bigint multiplication (r = a * b). */
int bn_mul(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw, struct Stream8 *ctx)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    struct NcsBn *rr;
    int top, al, bl;
    int ret = 0;

    al = a->top;
    bl = b->top;
    if ((al == 0) || (bl == 0)) {
        if (!bn_set_word(r_raw, 0u))
            goto err;
        return 1;
    }
    top = al + bl;
    ncs_stream_push((struct NcsStream *)ctx);
    if ((r_raw == a_raw) || (r_raw == b_raw)) {
        if ((rr = (struct NcsBn *)ncs_bn_ctx_get(ctx)) == 0)
            goto err;
    } else {
        rr = (struct NcsBn *)r_raw;
    }
    rr->neg = a->neg ^ b->neg;
    if (NCS_BN_WEXPAND(rr, top) == 0)
        goto err;
    rr->top = top;
    bn_mul_normal(rr->d, a->d, al, b->d, bl);
    NCS_BN_FIX_TOP(rr);
    if (r_raw != (unsigned int *)rr) {
        if (!bn_copy(r_raw, rr))
            goto err;
    }
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001DE7C: right-shift NCS bigint by n bits. */
int bn_rshift(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int i, j, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l, tmp;

    nw = n / 32;
    rb = n % 32;
    lb = 32 - rb;
    if (nw > a->top || a->top == 0)
        return bn_set_word(r_raw, 0u);
    if (r_raw != a_raw) {
        r->neg = a->neg;
        if (NCS_BN_WEXPAND(r, a->top - nw + 1) == 0)
            return 0;
    } else {
        if (n == 0)
            return 1;
    }
    f = &a->d[nw];
    t = r->d;
    j = a->top - nw;
    r->top = j;
    if (rb == 0) {
        for (i = j + 1; i > 0; i--)
            *t++ = *f++;
    } else {
        l = *f++;
        for (i = 1; i < j; i++) {
            tmp = l >> rb;
            l = *f++;
            *t++ = tmp | (l << lb);
        }
        *t++ = l >> rb;
    }
    *t = 0u;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001DFE0: left-shift NCS bigint by n bits. */
int bn_lshift(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int i, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l;

    r->neg = a->neg;
    if (a->top + (n / 32) >= r->dmax && !bn_expand2(r_raw, (unsigned int)(a->top + (n / 32) + 1)))
        return 0;
    nw = n / 32;
    lb = n % 32;
    rb = 32 - lb;
    f = a->d;
    t = r->d;
    t[a->top + nw] = 0u;
    if (lb == 0) {
        for (i = a->top - 1; i >= 0; i--)
            t[nw + i] = f[i];
    } else {
        for (i = a->top - 1; i >= 0; i--) {
            l = f[i];
            t[nw + i + 1] |= l >> rb;
            t[nw + i] = l << lb;
        }
    }
    memset(t, 0, (unsigned int)nw * sizeof(t[0]));
    r->top = a->top + nw + 1;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001E21C: square NCS bigint (r = a^2). */
int bn_sqr(unsigned int *r_raw, const unsigned int *a_raw, struct Stream8 *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int max, al;
    int ret = 0;
    struct NcsBn *tmp, *rr;

    al = a->top;
    if (al <= 0) {
        r->top = 0;
        return 1;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    rr = (a_raw != r_raw) ? r : (struct NcsBn *)ncs_bn_ctx_get(ctx);
    tmp = (struct NcsBn *)ncs_bn_ctx_get(ctx);
    if (tmp == 0)
        goto err;
    max = al + al;
    if (NCS_BN_WEXPAND(rr, max + 1) == 0)
        goto err;
    if (al == 4) {
        unsigned int t[8];
        bn_sqr_normal(rr->d, a->d, 4, t);
    } else if (al == 8) {
        unsigned int t[16];
        bn_sqr_normal(rr->d, a->d, 8, t);
    } else {
        if (NCS_BN_WEXPAND(tmp, max) == 0)
            goto err;
        bn_sqr_normal(rr->d, a->d, al, tmp->d);
    }
    rr->top = max;
    rr->neg = 0;
    if ((max > 0) && (rr->d[max - 1] == 0u))
        rr->top--;
    if (rr != r && !bn_copy(r_raw, rr))
        goto err;
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001ECDC: binary GCD of two positive NCS bigints (a, b). */
int bn_gcd_binary(unsigned int *a, unsigned int *b)
{
    unsigned int *t;
    int shifts = 0;

    while (!((b[1] == 1u && ((unsigned int *)b[0])[0] == 0u) || b[1] == 0u)) {
        if ((int)a[1] > 0 && (((unsigned int *)a[0])[0] & 1u)) {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!bn_sub(a, a, b)) goto err;
                if (!bn_rshift(a, a, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            } else {
                if (!bn_rshift(b, b, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            }
        } else {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!bn_rshift(a, a, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            } else {
                if (!bn_rshift(a, a, 1)) goto err;
                if (!bn_rshift(b, b, 1)) goto err;
                shifts++;
            }
        }
    }
    if (shifts) {
        if (!bn_lshift(a, a, shifts))
            goto err;
    }
done:
    return (int)a;
err:
    a = 0;
    goto done;
}

extern int sha256_hash(const void *data, unsigned int len, void *out, unsigned int *out_len);
extern unsigned char *(*g_cb_a5dc)(unsigned int data, unsigned int len);
extern unsigned char *(*g_cb_a5e0)(unsigned int data, unsigned int len);
extern int tlv_verify_cert_header(int expected_tag, unsigned int data, unsigned int len);
extern const unsigned char *auth_get_root_table(void);
extern const unsigned char *auth_get_entry(unsigned int idx);
extern unsigned short auth_entry_size(void);
extern int sha256_reset_153c(unsigned char *ctx);
extern int sha256_update(unsigned char *ctx, const unsigned char *data, unsigned int len);
extern int sha256_final(unsigned char *ctx, void *out, unsigned int *out_len);
extern unsigned int *rsa_d2i_pub_key(unsigned int **out_pp, const unsigned char **pp, int max_len);
extern int memcmp(const void *a, const void *b, unsigned int n);

/* 0x000032B0: verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask_100d8(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len_1007c(buf) + tlv_read_len(buf) + 2u;
        if (total <= *len_io) {
            sha256_hash(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_cb_a5dc((unsigned int)buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_cb_a5e0((unsigned int)buf, *len_io);
                    if (cert) {
                        unsigned int cert_rem = (unsigned int)buf - (unsigned int)cert + *len_io;
                        if (tlv_verify_cert_header(832, (unsigned int)cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr_100c0(sig_tlv);
                            if (sig && tlv_read_len(sig_tlv) == 256u) {
                                unsigned short key_len = 0u;
                                const unsigned char *key = tlv_find_subtag_2a0(cert, cert_rem, &key_len);
                                if (key && (unsigned char)crypto_verify_sig_sizes((unsigned int)hash, (unsigned short)hash_len,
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

extern unsigned char g_ncs_init_f6e0;
extern unsigned int g_ncs_sem1_fdf0;
extern unsigned char g_ncs_sem2_fe18[];
extern unsigned int g_ncs_sem3_fdc8[];
extern unsigned int g_nu_fc68;
extern int Dyn_Allocate_Aligned(unsigned int *pool, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend);

/* 0x00017B80: initialize NCS allocator handle and create NCS_SEM1..3 once. */
int Ncs_Init_Sems(unsigned int alloc_handle)
{
    int rc;

    if (g_ncs_init_f6e0 == 1u)
        return 0;
    if (alloc_handle == 0u)
        return -5251;
    g_ncs_fe40 = alloc_handle;
    rc = Sem_Create(&g_ncs_sem1_fdf0, "NCS_SEM1", 1u, 6);
    if (rc == 0) {
        rc = Sem_Create(g_ncs_sem2_fe18, "NCS_SEM2", 1u, 6);
        if (rc == 0)
            rc = Sem_Create(g_ncs_sem3_fdc8, "NCS_SEM3", 1u, 6);
    }
    g_ncs_init_f6e0 = 1u;
    return rc;
}

/* 0x0001A890: allocate and create an "SSL" semaphore with initial count. */
void *Ncs_Create_Ssl_Sem(unsigned int init_count)
{
    unsigned char *sem = (unsigned char *)ncs_crypto_malloc(40u);
    void *ret = 0;

    if (sem) {
        memset(sem, 0, 40u);
        if (Sem_Create(sem, "SSL", init_count, 6) == 0)
            ret = sem;
    }
    return ret;
}

/* 0x000112DC: allocate aligned count u32 words (no suspend) from pool g_nu_fc68 and zero them. */
void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align)
{
    void *p;

    if (Dyn_Allocate_Aligned(&g_nu_fc68, (unsigned int *)&p, count << 2, align, 0u) != 0)
        return 0;
    zero_u32_array(p, count);
    return p;
}

/* 0x000107A4: verify signed TLV certificate/header with SHA-256 and RSA key table. */
int tlv_verify_cert_header(int expected_tag, unsigned int data, unsigned int len)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int hash_len = 32u;
    unsigned char ctx[72];
    unsigned char hash[32];
    int ok = 0;
    int tag_val = (int)read_be16_mask_100d8((const unsigned char *)data);

    if (tag_val == expected_tag) {
        const unsigned char *end = tlv_next_entry((const unsigned char *)data, len);
        if (end) {
            const unsigned char *sig_tlv = tlv_find_tag((const unsigned char *)data, len, 656u);
            if (sig_tlv) {
                unsigned short sig_len = (unsigned short)tlv_read_len(sig_tlv);
                if (tlv_next_entry(sig_tlv, len - ((unsigned int)sig_tlv - data)) != 0) {
                    const unsigned char *sig = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
                    const unsigned char *key;
                    if (stub_zero_df6c() != 0 || tag_val != 832) {
                        key = auth_get_root_table();
                    } else {
                        const unsigned char *inner = asn1_skip_hdr_100c0((unsigned char *)data);
                        unsigned short inner_len = (unsigned short)tlv_read_len((const unsigned char *)data);
                        const unsigned char *idx_tlv = tlv_find_tag(inner, inner_len, 624u);
                        unsigned int idx = 0u;
                        if (idx_tlv && tlv_read_len(idx_tlv) == 1u)
                            idx = *asn1_skip_hdr_100c0((unsigned char *)idx_tlv);
                        key = auth_get_entry(idx);
                    }
                    if (key) {
                        unsigned short key_len = auth_entry_size();
                        sha256_reset_153c(ctx);
                        sha256_update(ctx, (const unsigned char *)data, (unsigned int)end - data);
                        sha256_final(ctx, hash, &hash_len);
                        ok = (crypto_verify_sig_sizes((unsigned int)hash, (unsigned short)hash_len, (unsigned int)sig, sig_len, (unsigned int)key, key_len) & 0x80) == 0;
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
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len,
                 unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *buf = 0;
    void **seq;
    int rc = -5255;

    rsa_d2i_pub_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key && sig_len == (unsigned int)rsa_size((unsigned int *)key)
        && Dyn_Allocate(
               g_ncs_fe40, &buf, sig_len, 0u) == 0) {
        int n = rsa_pub_decrypt_vt(sig_len, sig, (unsigned int)buf, (unsigned int *)key, 1u);
        if (n > 0) {
            unsigned char *p = buf;
            seq = ncs_d2i_x509_sig_stub(0, &p, n);
            if (seq) {
                int alg = ncs_obj_obj2nid_stub(*(void **)seq[0]);
                if (alg == nid || (alg == 8 && nid == 10) || (alg == 1013 && nid == 1012)) {
                    const unsigned int *os = (const unsigned int *)seq[1];
                    if ((int)os[0] == digest_len && memcmp(digest, (const void *)os[2], (unsigned int)digest_len) == 0)
                        rc = 0;
                    else
                        rc = -5257;
                } else {
                    rc = -5257;
                }
                ncs_x509_sig_free_nop(seq);
            }
        }
    }
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        rsa_free((unsigned int *)key);
    return rc;
}

/* 0x00018160: DER-wrap digest in DigestInfo and sign with RSA private key. */
int rsa_sign_digest_info(int nid, const void *digest, int digest_len,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *buf = 0;
    int rc = -5255;

    rsa_d2i_priv_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        unsigned int alg_info[4];
        unsigned int os[4];
        unsigned int param[2];
        unsigned int di[2];
        di[0] = (unsigned int)alg_info;
        alg_info[0] = ncs_obj_nid2obj_stub(nid);
        if (*(unsigned int *)di[0] && *(unsigned int *)(*(unsigned int *)di[0] + 12u) != 0u) {
            int der_len, ksz;
            param[0] = 5u;
            param[1] = 0u;
            *(unsigned int *)(alg_info[0] + 4u) = (unsigned int)param;
            di[1] = (unsigned int)os;
            os[0] = (unsigned int)digest_len;
            os[2] = (unsigned int)digest;
            der_len = ncs_i2d_x509_sig_stub(di, 0);
            ksz = rsa_size((unsigned int *)key);
            if (ksz - 10 > der_len) {
                rc = Dyn_Allocate(
                    g_ncs_fe40, &buf, (unsigned int)(ksz + 1), 0u);
                if (rc == 0) {
                    unsigned char *p = buf;
                    int n;
                    ncs_i2d_x509_sig_stub(di, &p);
                    n = rsa_priv_encrypt_vt((unsigned int)der_len, (unsigned int)buf, (unsigned int)buf, (unsigned int *)key, 1u);
                    if (n > 0) {
                        *out_buf = buf;
                        *out_len = n;
                        buf = 0;
                    }
                }
            }
        }
    }
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        rsa_free((unsigned int *)key);
    return rc;
}

/* 0x00018488: measure and DER-encode an RSA private key SEQUENCE (version + 8 bigints). */
int rsa_i2d_priv_key(const unsigned int *obj, unsigned char **pp)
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
    body_len = (int)asn1_i2d_int(item, 0);
    for (i = 0; i < 8; i++) {
        int bits = bn_num_bits(fields[i]);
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
        asn1_put_object(&cur, 1, body_len, 16, 0);
        asn1_i2d_int(item, 0);
        if (Dyn_Allocate(
                g_ncs_fe40, &tmp, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 8; i++) {
            item[0] = (unsigned int)bn_bn2bin(fields[i], tmp);
            asn1_i2d_int(item, 0);
        }
        if (Dyn_Deallocate((void *)(tmp)) != 0)
            g_ncs_fe44 = 2u;
        *pp = cur;
    }
    return total;
}

extern unsigned int g_ncs_sem1_fdf0;
extern void *Ncs_MontCtx_New(void);
extern int bn_mod_inverse(unsigned int *r, const unsigned int *a, const unsigned int *m, unsigned int *ctx);
extern int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
extern int oaep_unpad(unsigned char *to, int tlen, const unsigned char *from, int flen, int num,
                      const unsigned char *param, int plen);

/* 0x00018C1C: DER-decode RSA public key (n, e) SEQUENCE. */
unsigned int *rsa_d2i_pub_key(unsigned int **out_pp, const unsigned char **pp, int max_len)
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
        rsa = rsa_new();
        if (!rsa)
            return 0;
    }
    if (!asn1_get_sequence_hdr(ctx, &rem))
        goto err;
    start = (const unsigned char *)ctx[0];
    if (!asn1_d2i_int(&os, (const char **)&ctx[0], (unsigned int)ctx[6]))
        goto err;
    ctx[6] = (int)((start + ctx[6]) - (const unsigned char *)ctx[0]);
    rsa[3] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    start = (const unsigned char *)ctx[0];
    if (!asn1_d2i_int(&os, (const char **)&ctx[0], (unsigned int)ctx[6]))
        goto err;
    ctx[6] = (int)((start + ctx[6]) - (const unsigned char *)ctx[0]);
    rsa[4] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    nu_free_pair_192d4((void **)os);
    os = 0;
    if (!asn1_const_check_len(ctx))
        goto err;
    *pp = (const unsigned char *)ctx[0];
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (!out_pp || *out_pp != rsa)
        rsa_free(rsa);
    if (os)
        nu_free_pair_192d4((void **)os);
    return 0;
}

/* 0x0001ACC4: RSA public decrypt / unpad (PKCS#1 v1.5 type-1 or no-padding). */
int rsa_pub_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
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
    ksz = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (Dyn_Allocate(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !bn_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (bn_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if (rsa[13] == 0u && (rsa[12] & 2u)) {
        unsigned int *mont = (unsigned int *)Ncs_MontCtx_New();
        if (!mont)
            goto cleanup;
        if (!bn_mont_ctx_set(mont, (unsigned int *)rsa[3], ctx)) {
            bn_mont_ctx_free(mont);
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
            bn_mont_ctx_free(mont);
    }
    {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        if (!mod_exp(bn_out, bn_in, rsa[4], rsa[3], ctx, rsa[13]))
            goto cleanup;
    }
    {
        int n = bn_bn2bin(bn_out, buf);
        switch (pad) {
        case 1:
            rc = pkcs1_check_type1(to, ksz, buf, n, ksz);
            break;
        case 3:
            rc = rsa_pad_none_right_align(to, ksz, buf, n, (unsigned int)ksz);
            break;
        default:
            break;
        }
    }
cleanup:
    ncs_bn_ctx_free(ctx);
done:
    bn_clear_free(bn_in);
    bn_clear_free(bn_out);
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001AEF0: RSA private decrypt / unpad (PKCS#1, SSLv23, raw, OAEP). */
int rsa_priv_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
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
    ksz = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (Dyn_Allocate(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !bn_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (bn_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if ((rsa[12] & 0x20u) != 0u
        || (rsa[6] && rsa[7] && rsa[8] && rsa[9] && rsa[10])) {
        int (*crt_exp)(unsigned int *, unsigned int *, unsigned int *) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int *))(rsa[2] + 16u);
        ok = crt_exp(bn_out, bn_in, rsa);
    } else {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        ok = mod_exp(bn_out, bn_in, rsa[5], rsa[3], ctx, 0u);
    }
    if (ok) {
        int n = bn_bn2bin(bn_out, buf);
        switch (pad) {
        case 1: rc = pkcs1_check_type2(to, ksz, buf, n, ksz); goto cleanup;
        case 4: rc = oaep_unpad(to, ksz, buf, n, ksz, 0, 0); goto cleanup;
        case 2: rc = pkcs1_check_type2_sslv23(to, ksz, buf, n, ksz); goto cleanup;
        case 3: rc = rsa_pad_none_right_align(to, ksz, buf, n, (unsigned int)ksz); break;
        default: rc = -1; break;
        }
    }
cleanup:
    ncs_bn_ctx_free(ctx);
done:
    bn_clear_free(bn_in);
    bn_clear_free(bn_out);
    if (buf && Dyn_Deallocate((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001B9D0: RSA-OAEP unpad message from em[0..em_len-1] into out[0..out_len-1]. */
int oaep_unpad(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num,
               const unsigned char *param, int plen)
{
    int i, dblen, mlen = -1;
    const unsigned char *maskeddb;
    int lzero;
    unsigned char *db = 0, seed[20], phash[20];
    int bad = 0;

    if (--num < 41)
        goto decoding_err;
    lzero = num - em_len;
    if (lzero < 0) {
        bad = 1;
        lzero = 0;
    }
    maskeddb = em - lzero + 20;
    dblen = num - 20;
    if (Dyn_Allocate(g_ncs_fe40, &db, (unsigned int)dblen, 0u) != 0)
        return -1;
    oaep_mgf1(seed, 20, maskeddb, dblen);
    for (i = lzero; i < 20; i++)
        seed[i] ^= em[i - lzero];
    oaep_mgf1(db, dblen, seed, 20);
    for (i = 0; i < dblen; i++)
        db[i] ^= maskeddb[i];
    if (ncs_sha1_stub(param, (unsigned int)plen, phash) == 0)
        return -1;
    if (memcmp(db, phash, 20u) != 0 || bad)
        goto decoding_err;
    else {
        for (i = 20; i < dblen; i++)
            if (db[i] != 0)
                break;
        if (db[i] != 1 || i >= dblen)
            goto decoding_err;
        else {
            i++;
            mlen = dblen - i;
            if (out_len < mlen)
                mlen = -1;
            else
                memcpy_thunk(out, db + i, (unsigned int)mlen);
        }
    }
    if (Dyn_Deallocate(db) != 0)
        g_ncs_fe44 = 2u;
    return mlen;
decoding_err:
    if (db && Dyn_Deallocate(db) != 0)
        g_ncs_fe44 = 2u;
    return -1;
}

/* 0x0001D72C: compute Montgomery context (R^2 mod n, n0 = -n^-1 mod 2^32). */
int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx)
{
    unsigned int Ri[5];
    unsigned int *R;
    unsigned int tmod[5];
    unsigned int buf[2];

    zero_20_bytes(Ri);
    R = &mont[0];
    if (!bn_copy(&mont[5], mod)) goto err;
    mont[8] = 0u;
    mont[17] = (unsigned int)(((int)bn_num_bits((unsigned int **)mod) + 31) / 32 * 32);
    if (!bn_set_word(R, 0u)) goto err;
    if (!bn_set_bit(R, 32)) goto err;
    buf[0] = ((const unsigned int *)mod[0])[0];
    buf[1] = 0u;
    tmod[0] = (unsigned int)buf;
    tmod[1] = 1u;
    tmod[2] = 2u;
    tmod[3] = 0u;
    if (bn_mod_inverse(Ri, R, tmod, ctx) == 0) goto err;
    if (!bn_lshift(Ri, Ri, 32)) goto err;
    if (!((Ri[1] == 1u && ((unsigned int *)Ri[0])[0] == 0u) || Ri[1] == 0u)) {
        if (!bn_sub_word(Ri, 1u)) goto err;
    } else {
        if (!bn_set_word(Ri, 0xFFFFFFFFu)) goto err;
    }
    if (!bn_div(Ri, 0, Ri, tmod, ctx)) goto err;
    mont[15] = ((int)Ri[1] > 0) ? ((unsigned int *)Ri[0])[0] : 0u;
    bn_free(Ri);
    if (!bn_set_word(R, 0u)) goto err;
    if (!bn_set_bit(R, (int)(mont[17] * 2u))) goto err;
    if (!bn_div(0, R, R, &mont[5], ctx)) goto err;
    return 1;
err:
    return 0;
}

/* 0x0000DEDC: seed PRNG from 64-bit hardware ID CRC32 + timer2 and return 32-bit random word. */
extern unsigned int timer2_read_inv16_thunk(void);
extern void srand(unsigned int seed);
extern int rand(void);

unsigned int boot_seed_rand_chip_id(void)
{
    unsigned int a;
    unsigned int b;
    unsigned char c;
    unsigned int crc;
    unsigned int hi;

    drv17_get_info_3e8(&b, &a, &c);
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
extern void boot_print_device_id(void);
extern void keypad_wait_release(void);
extern void boot_print_option(void);
extern void boot_enter_recovery(void);
extern int drv23_get_u8_3fa(void);
extern void boot_mfg_install_msg(void);
extern void keypad_copy_state(void *dst);
extern void boot_run_drv23_exec(void);
extern unsigned int TI_PMU_wakeupStatus(void);
extern void fastboot_cache_clear(void);
extern void boot_init_dram_table(void);
extern void boot_fastboot_resume(void);
extern int boot_sdram_memtest(void);
extern void boot_f3a0(const char *msg, const char *file);
extern void fatal_set_hook0(unsigned int cb);
extern void boot_d990(void);
extern void boot_load_and_exec_part(int part, const char *name, void (*cb)(int));
extern void boot_print_pct_dd1c(int pct);
extern void boot_xmodem_update_or_reboot(int part, const char *name);
extern void thunk_d438(void);

void boot_check_nand(void)
{
    unsigned int *base;
    int old_irq;
    unsigned int wake;

    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    console_printf("Last boot progress: %d\r\n", ((unsigned short *)base)[7]);
    boot_set_delay_d4a8(5);
    boot_keypad_init();
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[0] = thunk_fd64();
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[16] = drv15_get_u32_40a();
    boot_set_delay_d4a8(10);
    console_printf("\r\nAvailable system memory: %d\r\n", 29692);
    base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    base[14] = 0x100u;
    boot_set_delay_d4a8(15);
    old_irq = rtos_control_interrupts(-1);
    call_7780_10();
    cx2_mmu_remap_cached();
    sub_00000384(9u, 0u, 0u);
    mmu_remap_12ddc();
    rtos_control_interrupts(old_irq);
    boot_set_delay_d4a8(20);
    console_printf("Checking for NAND: ");
    nand_print_info_eba8();
    boot_set_delay_d4a8(25);
    boot_print_device_id();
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
    boot_run_drv23_exec();
    wake = TI_PMU_wakeupStatus();
    console_printf("Wakeup Status: %s\n\r", pmu_get_table_6f48(wake));
    if (fastboot_header_valid() != 0 && wake == 1u) {
        console_printf("   Clearing fastboot due to HW reset!\n\r");
        fastboot_cache_clear();
    }
    boot_set_delay_d4a8(40);
    boot_init_dram_table();
    boot_set_delay_d4a8(45);
    boot_fastboot_resume();
    boot_set_delay_d4a8(60);
    if (boot_sdram_memtest() == 0)
        boot_f3a0("Stubbornly refusing to boot due to memory failure.", "panic.ldf");
    boot_set_delay_d4a8(65);
    boot_clear_sdram((unsigned int *)0x11FDA800u, (unsigned int *)0x12000000u, 1u);
    boot_clear_sdram((unsigned int *)0x10000000u, (unsigned int *)0x11F00000u, 8u);
    boot_set_delay_d4a8(70);
    fatal_set_hook0((unsigned int)boot_kernel_error);
    boot_print_option();
    boot_d990();
    if (keypad_get_56() == 0) {
        console_printf("\n\rLoading from Boot Loader partition...\n\n\r");
        base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
        ((unsigned short *)base)[7] = 1u;
        boot_load_and_exec_part(1, "Boot Loader", boot_print_pct_dd1c);
        console_printf("\n\rError loading from Boot Loader partition, install new version.\n\r");
    }
    wdog_disable();
    console_printf("\n\rInstalling Boot Loader software...\n\n\r");
    boot_xmodem_update_or_reboot(1, "Boot Loader");
    thunk_d438();
}

/* 0x00001828: snapshot 5x9 bytes (skipping col 3) from strided register rows. */
void gpio_snapshot_rows(const unsigned char *src, unsigned char *dst)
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

extern int nand_read_skip_bad(unsigned int dst, unsigned int len, unsigned int src,
                        unsigned int pct_start, unsigned int pct_end,
                        unsigned int progress_cb);
extern int tlv_parse_header_desc(unsigned int buf, unsigned int len, unsigned int *hdr);
extern int stub_zero_df6c(void);
extern int tlv_verify_signed_image(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, struct ImgVerifyCtx ctx);

int boot_load_nand_image(unsigned int src, unsigned int *hdr, unsigned int cb)
{
    unsigned int ctx[32];
    unsigned int max_addr;
    unsigned int max_size;
    unsigned int load_addr;
    const unsigned char *tlv;
    unsigned int tlv_off;

    ctx[0] = 0u;
    ctx[1] = 0u;
    if (nand_read_skip_bad(0x10000000u, 0x4000u, src, 0u, 0u, 0u) == 0)
        return 0;
    if (tlv_parse_header_desc(0x10000000u, 0x4000u, hdr) == 0)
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
    if (tlv_match_model_id(hdr) == 0)
        return 0;
    hdr[12] = hdr[3] + 0x10000000u;
    hdr[13] = 2048u;
    hdr[10] = hdr[3] + 0x10000C00u;
    hdr[2] = 0x10000000u;
    memcpy_thunk((void *)hdr[10], (const void *)0x10000000u, hdr[11]);
    memset((void *)0x10000000u, 0, 0x4000u);
    ctx[0] = 20u;
    ctx[1] = cb;
    if (nand_read_skip_bad(hdr[2], hdr[13] + hdr[3], src + hdr[1], 0u, 20u, cb) == 0)
        return 0;
    tlv = tlv_find_tag((const unsigned char *)hdr[12], hdr[13], 832u);
    if (tlv == 0)
        return 0;
    tlv_off = (unsigned int)tlv - hdr[12];
    if (tlv_verify_cert_header(832, (unsigned int)tlv, hdr[13] - tlv_off) == 0)
        return 0;
    hdr[15] = (unsigned int)tlv_find_subtag_2a0(tlv, (unsigned short)(((unsigned short *)hdr)[26] - tlv_off), (unsigned short *)(hdr + 16));
    ctx[29] = 20u;
    ctx[30] = ((hdr[9] & 5u) != 0u) ? 60u : 100u;
    ctx[31] = cb;
    memcpy_thunk(ctx, hdr + 4, 116u);
    if (tlv_verify_signed_image(hdr[0], hdr[1], hdr[2], hdr[3], *(struct ImgVerifyCtx *)ctx) != 0) {
        if ((hdr[9] & 4u) == 0u) {
            if ((hdr[9] & 1u) != 0u)
                bit_encode_stream(hdr, 60u, 100u, (void (*)(unsigned short))cb);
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
void *asn1_c2i_int(void *out_v, const char **pp, unsigned int len_u)
{
    unsigned int **out = (unsigned int **)out_v;
    unsigned int *ret = 0;
    const unsigned char *p, *pend;
    unsigned char *to, *s;
    int len = (int)len_u;
    int i;

    if ((out == 0) || (*out == 0)) {
        if ((ret = (unsigned int *)asn1_string_new_type(2)) == 0)
            return 0;
        ret[1] = 2u;
    } else {
        ret = *out;
    }
    p = (const unsigned char *)*pp;
    pend = p + len;
    s = (unsigned char *)ncs_crypto_malloc((unsigned int)(len + 1));
    if (s == 0) {
        i = 33;
        goto err;
    }
    to = s;
    if (!len) {
        ret[1] = 2u;
    } else if (*p & 0x80) {
        ret[1] = 0x102u;
        if ((*p == 0xFF) && (len != 1)) {
            p++;
            len--;
        }
        i = len;
        p += i - 1;
        to += i - 1;
        while ((!*p) && i) {
            *(to--) = 0;
            i--;
            p--;
        }
        if (!i) {
            *s = 1;
            s[len] = 0;
            len++;
        } else {
            *(to--) = (unsigned char)((*(p--) ^ 0xFF) + 1);
            i--;
            for (; i > 0; i--)
                *(to--) = (unsigned char)(*(p--) ^ 0xFF);
        }
    } else {
        ret[1] = 2u;
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy_thunk(s, p, (unsigned int)len);
    }
    if (ret[2] != 0u) {
        ncs_crypto_free((void *)ret[2]);
        ret[2] = (unsigned int)s;
    } else {
        ret[2] = (unsigned int)s;
    }
    ret[0] = (unsigned int)len;
    if (out != 0)
        *out = ret;
    *pp = (const char *)pend;
    return ret;
err:
    ncs_err_put_error(13, 128, i, (int)"src/ncs_a_int.c", 332);
    if ((out == 0) || (*out != ret))
        nu_free_pair_192d4((void **)ret);
    ret = 0;
    return ret;
}

/* 0x0001B120: RSA private encrypt / sign with padding mode 1 or 3. */
extern int pkcs1_add_type1(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int copy_if_len_eq(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int bn_bn2bin(const unsigned int *bn, unsigned char *out);
extern void bn_clear_free(unsigned int *bn);

int rsa_priv_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    unsigned char *buf = 0;
    unsigned int *ctx;
    int mod_len = -1;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx != 0) {
        int plen;
        int ok;

        mod_len = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
        if (Dyn_Allocate(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
            goto err;
        switch (pad) {
        case 1:
            plen = pkcs1_add_type1(buf, mod_len, in, in_len);
            break;
        case 3:
            plen = copy_if_len_eq(buf, mod_len, in, in_len);
            break;
        default:
            goto err;
        }
        if (plen <= 0 || bn_bin2bn(buf, (unsigned int)mod_len, f) == 0 || bn_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
            goto err;
        if (((rsa[12] & 0x20u) != 0u) ||
            (rsa[6] != 0u && rsa[7] != 0u && rsa[8] != 0u && rsa[9] != 0u && rsa[10] != 0u)) {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int *))(*(unsigned int *)(rsa[2] + 16)))(r, f, rsa);
        } else {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
                r, f, rsa[5], rsa[3], ctx, 0u);
        }
        if (ok != 0) {
            int rbytes = ((int)bn_num_bits((unsigned int **)r) + 7) / 8;
            int wrote = bn_bn2bin(r, out + mod_len - rbytes);
            int i;

            for (i = 0; i < mod_len - wrote; i++)
                out[i] = 0u;
            goto done;
        }
    err:
        mod_len = -1;
    done:
        ncs_bn_ctx_free(ctx);
    }
    bn_clear_free(r);
    bn_clear_free(f);
    if (buf != 0 && Dyn_Deallocate(buf) != 0)
        g_ncs_fe44 = 2u;
    return mod_len;
}

/* 0x0001B33C: RSA public encrypt with padding mode 1 (PKCS#1 type-2), 3 (raw), or 4 (OAEP). */
extern int pkcs1_add_type2(unsigned char *out, int out_len, const unsigned char *in, int in_len);

int rsa_pub_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    int i, j, k, mod_len = 0, ret = -1;
    unsigned char *buf = 0;
    unsigned int *ctx;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx == 0)
        goto err;
    mod_len = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (Dyn_Allocate(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
        goto err;
    switch (pad) {
    case 1:
        i = pkcs1_add_type2(buf, mod_len, in, in_len);
        break;
    case 4:
        i = oaep_pad(buf, mod_len, in, in_len, 0, 0);
        break;
    case 3:
        i = copy_if_len_eq(buf, mod_len, in, in_len);
        break;
    default:
        goto err;
    }
    if (i <= 0 || bn_bin2bn(buf, (unsigned int)mod_len, f) == 0 || bn_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
        goto err;
    if (rsa[13] == 0u && (rsa[12] & 2u) != 0u) {
        unsigned int *mont = Ncs_MontCtx_New();

        if (mont == 0)
            goto err;
        if (bn_mont_ctx_set(mont, (unsigned int *)rsa[3], ctx) == 0) {
            bn_mont_ctx_free(mont);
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
            bn_mont_ctx_free(mont);
    }
    if (((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
            r, f, rsa[4], rsa[3], ctx, rsa[13]) == 0)
        goto err;
    j = ((int)bn_num_bits((unsigned int **)r) + 7) / 8;
    i = bn_bn2bin(r, out + mod_len - j);
    for (k = 0; k < mod_len - i; k++)
        out[k] = 0u;
    ret = mod_len;
err:
    if (ctx != 0)
        ncs_bn_ctx_free(ctx);
    bn_clear_free(f);
    bn_clear_free(r);
    if (buf != 0 && Dyn_Deallocate(buf) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

/* 0x0001D984: Montgomery reduction of bigint a using precomputed Montgomery context. */
extern unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int n, unsigned int w);
extern int bn_rshift(unsigned int *dst, const unsigned int *src, int bits);
extern int bn_usub(unsigned int *dst, const unsigned int *a, const unsigned int *b);

int bn_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx)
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
    t = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (t == 0 || bn_copy((unsigned int *)t, (const unsigned int *)src) == 0)
        goto err;
    nl = mont->n.top;
    ri_words = mont->ri / 32;
    if (nl == 0 || ri_words == 0) {
        t->top = 0;
        return 1;
    }
    total = nl + 1 + ri_words;
    if ((total > t->dmax && bn_expand2((unsigned int *)t, (unsigned int)total) == 0) ||
        (total > dst->dmax && bn_expand2((unsigned int *)dst, (unsigned int)total) == 0))
        goto err;
    t->neg = src->neg ^ mont->n.neg;
    np = mont->n.d;
    rp = t->d;
    mp = &t->d[nl];
    for (i = t->top; i < total; i++)
        t->d[i] = 0u;
    t->top = total;
    n0 = mont->n0;
    for (i = 0; i < nl; i++) {
        unsigned int v = bn_mul_add_words(rp, np, nl, rp[0] * n0);
        mp++;
        rp++;
        if ((mp[-1] += v) >= v)
            continue;
        else {
            int x;
            if ((++mp[0]) != 0u) continue;
            if ((++mp[1]) != 0u) continue;
            for (x = 2; (++mp[x]) == 0u; x++) ;
        }
    }
    NCS_BN_FIX_TOP(t);
    if (bn_rshift((unsigned int *)dst, (unsigned int *)t, mont->ri) != 0) {
        if (bn_ucmp((const unsigned int *)dst, (const unsigned int *)&mont->n) >= 0) {
            if (!bn_usub((unsigned int *)dst, (const unsigned int *)dst, (const unsigned int *)&mont->n))
                goto err;
        }
        ok = 1;
    }
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x00010958: verify signed firmware image hash and RSA signature against TLV table. */
int tlv_verify_signed_image(unsigned int a0, unsigned int a1, unsigned int data, unsigned int data_len, struct ImgVerifyCtx ctx)
{
    volatile unsigned int guard = g_var_ec00;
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
    sig_tlv = tlv_find_tag((const unsigned char *)tlv_buf, tlv_len, 656u);
    if (sig_tlv == 0 || tlv_next_entry(sig_tlv, tlv_buf + tlv_len - (unsigned int)sig_tlv) == 0)
        goto out;
    sig_len = (unsigned short)tlv_read_len(sig_tlv);
    sig_ptr = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
    if (key == 0u)
        goto out;
    if (stub_zero_df6c() != 0) {
        use_key = key;
        use_key_len = key_len;
    } else {
        const unsigned char *ktlv = tlv_find_tag((const unsigned char *)tlv_buf, tlv_len, 832u);
        unsigned int rem;

        if (ktlv == 0)
            goto out;
        rem = tlv_len - ((unsigned int)ktlv - tlv_buf);
        if (tlv_verify_cert_header(832, (unsigned int)ktlv, rem) == 0)
            goto out;
        use_key = (unsigned int)tlv_find_subtag_2a0(ktlv, (unsigned short)rem, &use_key_len);
    }
    if (preset_hash != 0u) {
        memcpy_thunk(hash, (const void *)preset_hash, hash_len);
        if (progress_cb != 0)
            progress_cb(pct_end);
        rc = ((int)crypto_verify_sig_sizes((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    } else {
        unsigned int rem = data_len;
        unsigned int ptr = data;
        int sh_rc;

        sha256_reset_153c(sha_ctx);
        sh_rc = sha256_update(sha_ctx, (const unsigned char *)buf1, len1);
        while (sh_rc == 0 && rem != 0u) {
            unsigned short chunk = (rem >= 0x8000u) ? 0x8000u : (unsigned short)rem;

            rem -= chunk;
            sh_rc = sha256_update(sha_ctx, (const unsigned char *)ptr, chunk);
            if (progress_cb != 0) {
                unsigned short p = (unsigned short)(((data_len - rem) * (unsigned int)(pct_end - pct_start)) / data_len);

                progress_cb((unsigned short)(p + pct_start));
            }
            ptr += chunk;
        }
        if (sh_rc == 0 && sha256_final(sha_ctx, hash, &hash_len) == 0)
            rc = ((int)crypto_verify_sig_sizes((unsigned char *)hash, (unsigned short)hash_len, (unsigned char *)sig_ptr, sig_len, (unsigned char *)use_key, use_key_len) >= 0);
    }
out:
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x0001A938: RSA CRT modular exponentiation using p, q, dmp1, dmq1, iqmp. */
extern int bn_cmp(const unsigned int *a, const unsigned int *b);

int rsa_crt_mod_exp(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw)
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
            if (bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)rsa->p, ctx) == 0) {
                bn_mont_ctx_free((unsigned int *)mont);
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
                bn_mont_ctx_free((unsigned int *)mont);
        }
        if (rsa->mont_q == 0) {
            struct NcsMont *mont = (struct NcsMont *)Ncs_MontCtx_New();

            if (mont == 0)
                goto out;
            if (bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)rsa->q, ctx) == 0) {
                bn_mont_ctx_free((unsigned int *)mont);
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
                bn_mont_ctx_free((unsigned int *)mont);
        }
    }
    if (bn_div(0, r1, (unsigned int *)in, (unsigned int *)rsa->q, ctx) != 0 &&
        rsa->meth->bn_mod_exp((struct NcsBn *)m1, (struct NcsBn *)r1, rsa->dmq1, rsa->q, ctx, rsa->mont_q) != 0 &&
        bn_div(0, r1, (unsigned int *)in, (unsigned int *)rsa->p, ctx) != 0 &&
        rsa->meth->bn_mod_exp(out, (struct NcsBn *)r1, rsa->dmp1, rsa->p, ctx, rsa->mont_p) != 0 &&
        bn_sub((unsigned int *)out, (unsigned int *)out, m1) != 0 &&
        (out->neg == 0 || bn_add((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        bn_mul(r1, (const unsigned int *)out, (const unsigned int *)rsa->iqmp, (struct Stream8 *)ctx) != 0 &&
        bn_div(0, (unsigned int *)out, r1, (unsigned int *)rsa->p, ctx) != 0 &&
        (out->neg == 0 || bn_add((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        bn_mul(r1, (const unsigned int *)out, (const unsigned int *)rsa->q, (struct Stream8 *)ctx) != 0 &&
        bn_add((unsigned int *)out, r1, m1) != 0) {
        if (rsa->e == 0 || rsa->n == 0) {
            ok = 1;
        } else if (rsa->meth->bn_mod_exp((struct NcsBn *)prf, out, rsa->e, rsa->n, ctx, 0) != 0) {
            if (bn_cmp((const unsigned int *)in, prf) == 0 ||
                rsa->meth->bn_mod_exp(out, in, rsa->d, rsa->n, ctx, 0) != 0)
                ok = 1;
        }
    }
out:
    bn_clear_free(m1);
    bn_clear_free(r1);
    bn_clear_free(prf);
    ncs_bn_ctx_free(ctx);
    return ok;
}

/* 0x0001D1DC: sliding-window modular exponentiation (NCS bigint). */
extern unsigned int g_ncs_sem3_fdc8[];
extern unsigned int g_ncs_fe48[];
extern int ncs_bn_recp_ctx_set_stub(void);
extern int ncs_bn_mod_mul_recp_stub(void);
extern int asn1_get_bit_1a128(const unsigned int *bn, int bit);

int bn_mod_exp_simple(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *m = (const struct NcsBn *)m_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int i, j, bits, ret = 0, wstart, wend, window, wvalue;
    int start = 1, ts = 0;
    struct NcsBn *aa;

    bits = (int)bn_num_bits((unsigned int **)p);
    if (bits == 0)
        return bn_set_word((unsigned int *)r, 1u);
    ncs_stream_push((struct NcsStream *)ctx);
    if ((aa = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx)) == 0)
        goto err_unlock;
    if (m->neg) {
        if (!bn_copy((unsigned int *)aa, (const unsigned int *)m))
            goto err_unlock;
        aa->neg = 0;
        if (ncs_bn_recp_ctx_set_stub() <= 0)
            goto err_unlock;
    } else {
        if (ncs_bn_recp_ctx_set_stub() <= 0)
            goto err_unlock;
    }
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err_unlock;
    }
    zero_20_bytes(&val[0]);
    ts = 1;
    if (!bn_mod_norm((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx))
        goto err;
    if ((val[0].top == 1 && val[0].d[0] == 0u) || val[0].top == 0) {
        ret = bn_set_word((unsigned int *)r, 0u);
        goto err;
    }
    if (bits >= 672)
        window = 6;
    else if (bits > 239)
        window = 5;
    else if (bits > 79)
        window = 4;
    else if (bits > 23)
        window = 3;
    else
        window = 1;
    if (window > 1) {
        if (!ncs_bn_mod_mul_recp_stub())
            goto err;
        j = 1 << (window - 1);
        for (i = 1; i < j; i++) {
            zero_20_bytes(&val[i]);
            if (!ncs_bn_mod_mul_recp_stub())
                goto err;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!bn_set_word((unsigned int *)r, 1u))
        goto err;
    for (;;) {
        if (asn1_get_bit_1a128(p, wstart) == 0) {
            if (!start) {
                if (!ncs_bn_mod_mul_recp_stub())
                    goto err;
            }
            if (wstart == 0)
                break;
            wstart--;
            continue;
        }
        j = wstart;
        wvalue = 1;
        wend = 0;
        for (i = 1; i < window; i++) {
            if (wstart - i < 0)
                break;
            if (asn1_get_bit_1a128(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!ncs_bn_mod_mul_recp_stub())
                    goto err;
            }
        }
        if (!ncs_bn_mod_mul_recp_stub())
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    ret = 1;
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        bn_clear_free((unsigned int *)&val[i]);
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return ret;
err_unlock:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 0;
}

/* 0x000187C4: DER-decode 8-bigint RSA private key into NCS object. */
extern unsigned int *rsa_new(void);
extern int asn1_get_sequence_hdr(int *ctx, int *rem);
extern int asn1_const_check_len(int *ctx);

unsigned int *rsa_d2i_priv_key(unsigned int **out, const unsigned char **pp, int len)
{
    unsigned int *obj;
    unsigned int *tmp = 0;
    int ctx[8];
    int rem = len;
    const unsigned char *start;
    int i;

    if (out == 0 || (obj = *out) == 0) {
        obj = rsa_new();
        if (obj == 0)
            return 0;
    }
    ctx[0] = (int)*pp;
    ctx[2] = -1;
    ctx[7] = (len != 0) ? ((int)*pp + len) : 0;
    if (asn1_get_sequence_hdr(ctx, &rem) == 0)
        goto err;
    start = (const unsigned char *)ctx[0];
    if (asn1_d2i_int((void **)&tmp, (const char **)&ctx[0], (unsigned int)ctx[6]) == 0)
        goto err;
    ctx[6] = (int)(start + ctx[6] - (const unsigned char *)ctx[0]);
    obj[1] = (tmp[0] != 0u) ? ((unsigned char *)tmp[2])[0] : 0u;
    for (i = 3; i <= 10; i++) {
        start = (const unsigned char *)ctx[0];
        if (asn1_d2i_int((void **)&tmp, (const char **)&ctx[0], (unsigned int)ctx[6]) == 0)
            goto err;
        ctx[6] = (int)(start + ctx[6] - (const unsigned char *)ctx[0]);
        obj[i] = (unsigned int)bn_bin2bn((const unsigned char *)tmp[2], tmp[0], (unsigned int *)obj[i]);
        if (obj[i] == 0u)
            goto err;
    }
    nu_free_pair_192d4((void **)tmp);
    tmp = 0;
    if (asn1_const_check_len(ctx) == 0)
        goto err;
    *pp = (const unsigned char *)ctx[0];
    if (out != 0)
        *out = obj;
    return obj;
err:
    if (out == 0 || *out != obj)
        rsa_free(obj);
    if (tmp != 0)
        nu_free_pair_192d4((void **)tmp);
    return 0;
}

/* 0x0001C888: multi-precision bigint division and remainder (Knuth Algorithm D). */
extern unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);

int bn_div(void *dv_v, unsigned int *rem_raw, unsigned int *num_raw, unsigned int *div_raw, unsigned int *ctx)
{
    struct NcsBn *dv = (struct NcsBn *)dv_v;
    struct NcsBn *rm = (struct NcsBn *)rem_raw;
    struct NcsBn *num = (struct NcsBn *)num_raw;
    struct NcsBn *divisor = (struct NcsBn *)div_raw;
    int norm_shift, i, j, loop;
    struct NcsBn *tmp, wnum, *snum, *sdiv, *res;
    unsigned int *resp, *wnump;
    unsigned int d0, d1;
    int num_n, div_n;

    if ((divisor->top == 1 && divisor->d[0] == 0u) || divisor->top == 0)
        return 0;
    if (bn_ucmp((const unsigned int *)num, (const unsigned int *)divisor) < 0) {
        if (rm != 0) {
            if (bn_copy((unsigned int *)rm, (const unsigned int *)num) == 0)
                return 0;
        }
        if (dv != 0)
            bn_set_word((unsigned int *)dv, 0u);
        return 1;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    tmp = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    snum = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    sdiv = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (dv == 0)
        res = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    else
        res = dv;
    if (sdiv == 0 || res == 0)
        goto err;
    tmp->neg = 0;
    norm_shift = 32 - ((int)bn_num_bits((unsigned int **)divisor) % 32);
    if (!bn_lshift((unsigned int *)sdiv, (unsigned int *)divisor, norm_shift))
        goto err;
    sdiv->neg = 0;
    norm_shift += 32;
    if (!bn_lshift((unsigned int *)snum, (unsigned int *)num, norm_shift))
        goto err;
    snum->neg = 0;
    div_n = sdiv->top;
    num_n = snum->top;
    loop = num_n - div_n;
    zero_20_bytes(&wnum);
    wnum.d = &(snum->d[loop]);
    wnum.top = div_n;
    wnum.dmax = snum->dmax + 1;
    d0 = sdiv->d[div_n - 1];
    d1 = (div_n == 1) ? 0u : sdiv->d[div_n - 2];
    wnump = &(snum->d[num_n - 1]);
    res->neg = num->neg ^ divisor->neg;
    if (!NCS_BN_WEXPAND(res, loop + 1))
        goto err;
    res->top = loop;
    resp = &(res->d[loop - 1]);
    if (!NCS_BN_WEXPAND(tmp, div_n + 1))
        goto err;
    if (bn_ucmp((const unsigned int *)&wnum, (const unsigned int *)sdiv) >= 0) {
        if (!bn_usub((unsigned int *)&wnum, (const unsigned int *)&wnum, (const unsigned int *)sdiv))
            goto err;
        *resp = 1u;
        res->d[res->top - 1] = 1u;
    } else {
        res->top--;
    }
    if (res->top == 0)
        res->neg = 0;
    resp--;
    for (i = 0; i < loop - 1; i++) {
        unsigned int q, l0;
        unsigned int n0 = wnump[0];
        unsigned int n1 = wnump[-1];

        if (n0 == d0) {
            q = 0xFFFFFFFFu;
        } else {
            unsigned int rem = 0u;
            unsigned int t2l, t2h, ql, qh;

            q = bn_div_words(n0, n1, d0);
            rem = n1 - q * d0;
            t2l = NCS_LO(d1);
            t2h = NCS_HI(d1);
            ql = NCS_LO(q);
            qh = NCS_HI(q);
            NCS_MUL64(t2l, t2h, ql, qh);
            for (;;) {
                if ((t2h < rem) || ((t2h == rem) && (t2l <= wnump[-2])))
                    break;
                q--;
                rem += d0;
                if (rem < d0)
                    break;
                if (t2l < d1)
                    t2h--;
                t2l -= d1;
            }
        }
        l0 = bn_mul_words(tmp->d, sdiv->d, div_n, q);
        wnum.d--;
        wnum.top++;
        tmp->d[div_n] = l0;
        for (j = div_n + 1; j > 0; j--) {
            if (tmp->d[j - 1])
                break;
        }
        tmp->top = j;
        j = wnum.top;
        if (!bn_sub((unsigned int *)&wnum, (unsigned int *)&wnum, (unsigned int *)tmp))
            goto err;
        snum->top = snum->top + wnum.top - j;
        if (wnum.neg) {
            q--;
            j = wnum.top;
            if (!bn_add((unsigned int *)&wnum, (unsigned int *)&wnum, (unsigned int *)sdiv))
                goto err;
            snum->top += wnum.top - j;
        }
        *(resp--) = q;
        wnump--;
    }
    if (rm != 0) {
        int neg = num->neg;

        if (!bn_rshift((unsigned int *)rm, (unsigned int *)snum, norm_shift))
            goto err;
        if (!((rm->top == 1 && rm->d[0] == 0u) || rm->top == 0))
            rm->neg = neg;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 1;
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 0;
}

/* 0x0001CD88: Montgomery sliding-window modular exponentiation (NCS bigint). */
int bn_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw)
{
    struct NcsBn *rr = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *m = (struct NcsBn *)m_raw;
    struct NcsMont *in_mont = (struct NcsMont *)mont_in_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int i, j, bits, ret = 0, wstart, wend, window, wvalue;
    int start = 1, ts = 0;
    struct NcsBn *d, *r, *aa;
    struct NcsMont *mont = 0;

    if ((m->d[0] & 1u) == 0u)
        return 0;
    bits = (int)bn_num_bits((unsigned int **)p);
    if (bits == 0) {
        ret = bn_set_word((unsigned int *)rr, 1u);
        return ret;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    d = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    r = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (d == 0 || r == 0)
        goto err;
    if (in_mont != 0)
        mont = in_mont;
    else {
        if ((mont = (struct NcsMont *)Ncs_MontCtx_New()) == 0)
            goto err;
        if (!bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)m, ctx))
            goto err;
    }
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err;
    }
    zero_20_bytes(&val[0]);
    ts = 1;
    if (a->neg || bn_ucmp((const unsigned int *)a, (const unsigned int *)m) >= 0) {
        if (!bn_mod_norm((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx))
            goto err;
        aa = &val[0];
    } else {
        aa = a;
    }
    if ((aa->top == 1 && aa->d[0] == 0u) || aa->top == 0) {
        ret = bn_set_word((unsigned int *)rr, 0u);
        goto err;
    }
    if (!bn_mod_mul_montgomery((unsigned int *)&val[0], (int)aa, (int)&mont->rr, (unsigned int *)mont, ctx))
        goto err;
    if (bits >= 672)
        window = 6;
    else if (bits > 239)
        window = 5;
    else if (bits > 79)
        window = 4;
    else if (bits > 23)
        window = 3;
    else
        window = 1;
    if (window > 1) {
        if (!bn_mod_mul_montgomery((unsigned int *)d, (int)&val[0], (int)&val[0], (unsigned int *)mont, ctx))
            goto err;
        j = 1 << (window - 1);
        for (i = 1; i < j; i++) {
            zero_20_bytes(&val[i]);
            if (!bn_mod_mul_montgomery((unsigned int *)&val[i], (int)&val[i - 1], (int)d, (unsigned int *)mont, ctx))
                goto err;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!bn_mod_mul_montgomery((unsigned int *)r, (int)get_var_89f4_addr(), (int)&mont->rr, (unsigned int *)mont, ctx))
        goto err;
    for (;;) {
        if (asn1_get_bit_1a128(p, wstart) == 0) {
            if (!start) {
                if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
                    goto err;
            }
            if (wstart == 0)
                break;
            wstart--;
            continue;
        }
        j = wstart;
        wvalue = 1;
        wend = 0;
        for (i = 1; i < window; i++) {
            if (wstart - i < 0)
                break;
            if (asn1_get_bit_1a128(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
                    goto err;
            }
        }
        if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)&val[wvalue >> 1], (unsigned int *)mont, ctx))
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    if (!bn_from_montgomery((unsigned int *)rr, (int)r, (unsigned int *)mont, ctx))
        goto err;
    ret = 1;
err:
    if (in_mont == 0 && mont != 0)
        bn_mont_ctx_free((unsigned int *)mont);
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        bn_clear_free((unsigned int *)&val[i]);
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

/* 0x0001E6B4: compute modular inverse a^-1 mod n (NCS bigint). */
int bn_mod_inverse(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx)
{
    struct NcsBn *A, *B, *X, *Y, *M, *D, *T, *R = 0;
    struct NcsBn *ret = 0;
    int sign;

    ncs_stream_push((struct NcsStream *)ctx);
    A = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    B = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    X = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    D = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    M = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    Y = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    T = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (T == 0)
        goto err;
    if (out == 0)
        R = (struct NcsBn *)bn_new();
    else
        R = (struct NcsBn *)out;
    if (R == 0)
        goto err;
    if (!bn_set_word((unsigned int *)X, 1u))
        goto err;
    if (!bn_set_word((unsigned int *)Y, 0u))
        goto err;
    if (bn_copy((unsigned int *)B, a) == 0)
        goto err;
    if (bn_copy((unsigned int *)A, n) == 0)
        goto err;
    A->neg = 0;
    if (B->neg || bn_ucmp((const unsigned int *)B, (const unsigned int *)A) >= 0) {
        if (!bn_mod_norm((unsigned int *)B, (unsigned int *)B, (unsigned int *)A, ctx))
            goto err;
    }
    sign = -1;
    if (((const struct NcsBn *)n)->top > 0 && (((const struct NcsBn *)n)->d[0] & 1u)
        && ((int)bn_num_bits((unsigned int **)n) <= 2048)) {
        int shift;

        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            shift = 0;
            while (!asn1_get_bit_1a128((const unsigned int *)B, shift)) {
                shift++;
                if (X->top > 0 && (X->d[0] & 1u)) {
                    if (!bn_uadd((unsigned int *)X, (const unsigned int *)X, n))
                        goto err;
                }
                if (!bn_rshift((unsigned int *)X, (const unsigned int *)X, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift((unsigned int *)B, (const unsigned int *)B, shift))
                    goto err;
            }
            shift = 0;
            while (!asn1_get_bit_1a128((const unsigned int *)A, shift)) {
                shift++;
                if (Y->top > 0 && (Y->d[0] & 1u)) {
                    if (!bn_uadd((unsigned int *)Y, (const unsigned int *)Y, n))
                        goto err;
                }
                if (!bn_rshift((unsigned int *)Y, (const unsigned int *)Y, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift((unsigned int *)A, (const unsigned int *)A, shift))
                    goto err;
            }
            if (bn_ucmp((const unsigned int *)B, (const unsigned int *)A) >= 0) {
                if (!bn_uadd((unsigned int *)X, (const unsigned int *)X, (const unsigned int *)Y))
                    goto err;
                if (!bn_usub((unsigned int *)B, (const unsigned int *)B, (const unsigned int *)A))
                    goto err;
            } else {
                if (!bn_uadd((unsigned int *)Y, (const unsigned int *)Y, (const unsigned int *)X))
                    goto err;
                if (!bn_usub((unsigned int *)A, (const unsigned int *)A, (const unsigned int *)B))
                    goto err;
            }
        }
    } else {
        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            struct NcsBn *tmp;

            if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B)) {
                if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)B)) goto err;
            } else if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B) + 1) {
                if (!bn_lshift((unsigned int *)T, (const unsigned int *)B, 1)) goto err;
                if (bn_ucmp((const unsigned int *)A, (const unsigned int *)T) < 0) {
                    if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                    if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)B)) goto err;
                } else {
                    if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)T)) goto err;
                    if (!bn_add((unsigned int *)D, (unsigned int *)T, (unsigned int *)B)) goto err;
                    if (bn_ucmp((const unsigned int *)A, (const unsigned int *)D) < 0) {
                        if (!bn_set_word((unsigned int *)D, 2u)) goto err;
                    } else {
                        if (!bn_set_word((unsigned int *)D, 3u)) goto err;
                        if (!bn_sub((unsigned int *)M, (unsigned int *)M, (unsigned int *)B)) goto err;
                    }
                }
            } else {
                if (!bn_div(D, (unsigned int *)M, (unsigned int *)A, (unsigned int *)B, ctx)) goto err;
            }
            tmp = A;
            A = B;
            B = M;
            if (D->top == 1 && D->d[0] == 1u && !D->neg) {
                if (!bn_add((unsigned int *)tmp, (unsigned int *)X, (unsigned int *)Y)) goto err;
            } else {
                if (D->top == 1 && D->d[0] == 2u && !D->neg) {
                    if (!bn_lshift((unsigned int *)tmp, (const unsigned int *)X, 1)) goto err;
                } else if (D->top == 1 && D->d[0] == 4u && !D->neg) {
                    if (!bn_lshift((unsigned int *)tmp, (const unsigned int *)X, 2)) goto err;
                } else if (D->top == 1) {
                    if (!bn_copy((unsigned int *)tmp, (const unsigned int *)X)) goto err;
                    if (!bn_mul_word((unsigned int *)tmp, D->d[0])) goto err;
                } else {
                    if (!bn_mul((unsigned int *)tmp, (const unsigned int *)D, (const unsigned int *)X, (struct Stream8 *)ctx)) goto err;
                }
                if (!bn_add((unsigned int *)tmp, (unsigned int *)tmp, (unsigned int *)Y)) goto err;
            }
            M = Y;
            Y = X;
            X = tmp;
            sign = -sign;
        }
    }
    if (sign < 0) {
        if (!bn_sub((unsigned int *)Y, (unsigned int *)n, (unsigned int *)Y))
            goto err;
    }
    if (A->top == 1 && A->d[0] == 1u && !A->neg) {
        if (!Y->neg && bn_ucmp((const unsigned int *)Y, n) < 0) {
            if (!bn_copy((unsigned int *)R, (const unsigned int *)Y))
                goto err;
        } else {
            if (!bn_mod_norm((unsigned int *)R, (unsigned int *)Y, (unsigned int *)n, ctx))
                goto err;
        }
    } else {
        goto err;
    }
    ret = R;
err:
    if (ret == 0 && out == 0)
        bn_free((unsigned int *)R);
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return (int)ret;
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
