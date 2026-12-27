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

/* Prototypes for functions moved to src/ncs_bn.c. */
extern int bn_add(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw);
extern unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret_raw);
extern void bn_mont_ctx_free(unsigned int *ctx);
extern unsigned int bn_num_bits(unsigned int **bn);
extern void ncs_bn_ctx_free(unsigned int *ctx);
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

/* sha256_reset_153c moved to src/sha256.c. */

/* hisr_2d7c_trigger moved to src/isrmgr.c. */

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

    for (i = 0u; i < 9u; i++)
        total = (unsigned char)(total + popcount_u32(g_keypad_state[i]));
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

/* bit_acc_push_f0f0 moved to src/bit_acc.c. */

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



/* sha256_hw_read_digest moved to src/sha256.c. */







extern void ncs_bn_ctx_end(struct Stream8 *s);

/* gpio_restore_row_bytes moved to src/gpio.c. */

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


/* gpio_save_row_bytes / gpio_hw_init_isrmgr moved to src/gpio.c. */

/* isrmgr_hisr_handler moved to src/isrmgr.c. */

/* 0x00003B24: replay SDRAM init pairs from g_sdram_init_a618 and poll reg4 bit 8. */
void sdram_replay_init_table(int mode)
{
    unsigned int count = g_sdram_init_a618[1];
    unsigned int i = 0;

    if (!count || !g_sdram_init_a618[0])
        return;
    if (sdram_get_reg4_bit8(0))
        return;
    do {
        unsigned int *pair = (unsigned int *)g_sdram_init_a618[0];
        volatile unsigned int *reg = (volatile unsigned int *)*pair;
        g_sdram_init_a618[0] += 4u;
        {
            unsigned int val = *(unsigned int *)g_sdram_init_a618[0];
            g_sdram_init_a618[0] += 4u;
            *reg = val;
        }
        i++;
    } while (i != count);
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

/* nand_spare_scatter / nand_spare_gather moved to src/nand_rw.c. */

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
    unsigned int info;
    unsigned int used;

    g_nand_stats[0] = 0;
    nand_stats_flush(0, 1);
    nand_stats_flush(1, 2);
    nand_stats_flush(2, 3);
    nand_stats_flush(3, 4);
    nand_stats_flush(4, 5);
    nand_stats_flush(5, 6);
    nand_stats_flush(6, 7);
    nand_stats_flush(7, 8);
    nand_stats_flush(8, 9);
    nand_stats_flush(9, 10);
    nand_stats_flush(10, 11);
    nand_stats_flush(11, 12);
    nand_stats_flush(12, 13);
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
    unsigned short hdr;
    unsigned int kind;
    unsigned short h;
    unsigned int w;

    memcpy_thunk(&hdr, p, 2u);
    hdr = (unsigned short)((hdr >> 8) | (hdr << 8));
    kind = hdr & 0xFu;
    switch (kind) {
    case 13u:
        return p[2];
    case 14u:
        memcpy_thunk(&h, p + 2, 2u);
        return (((unsigned int)h << 8) & 0xFFFFu) | ((unsigned int)h >> 8);
    case 15u:
        memcpy_thunk(&w, p + 2, 4u);
        return (w >> 24) | ((w & 0x00FF0000u) >> 8) | ((w & 0x0000FF00u) << 8) | (w << 24);
    default:
        return kind;
    }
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
        started |= (d != 0u);
        if (started) {
            *p++ = (char)(d + '0');
            val -= d * div;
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









/* bit_acc_flush_u16 / bit_acc_feed_byte moved to src/bit_acc.c. */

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






/* 0x0000463C, 0x000046B0, 0x0000476C: moved to src/drv_clients2.c (struct SpiDesc by value). */

/* 0x00005634: scan all NAND blocks and print addresses of bad blocks. */
extern const char g_boot_100_msg[];

unsigned int nand_print_bad_blocks(unsigned int arg)
{
    unsigned int i;
    unsigned int count;
    unsigned int ch;

    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list --\r\n");
    i = 0u;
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
    unsigned int i;
    unsigned int val = 0u;

    for (i = 0u; i < strlen(s); i++) {
        if (!isdigit((unsigned char)s[i])) {
            s[i] = '\0';
            break;
        }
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
    int r;

    *(unsigned short *)(desc + 16) = a1;
    *(unsigned int *)(desc + 4) = a4;
    *(unsigned int *)(desc + 8) = a0;
    *(unsigned short *)(desc + 12) = a3;
    *(unsigned short *)(desc + 14) = a5;
    *(unsigned int *)(desc + 0) = a2;
    *(unsigned short *)(desc + 18) = 10u;
    desc[20] = 1u;
    return -(vtable89c4_call_fn2(desc) != 0);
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

    if (d == 2u || drv15_get_u32_402() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int t0, t1, res;

        gpio_pin28_clr();
        mode = g_var_ec1c;
        if (mode != 0u) {
            if (mode == 1u) {
                code = 9u;
            } else {
                if (d == 0u && mode == 2u)
                    d = 1u;
                if (d <= 1u)
                    code = lut[d];
                else
                    code = 9u;
            }
            t0 = timer2_read_inv16_thunk();
            gpio_pin27_set();
            res = drv15_xfer_u8_403((unsigned char)code);
            gpio_pin27_clr();
            t1 = timer2_read_inv16_thunk();
            switch (res) {
            case 9u:  g_stat_ec30 += (t1 - t0) & 0xFFFFu; break;
            case 10u: g_stat_ec38 += (t1 - t0) & 0xFFFFu; break;
            case 11u: g_stat_ec40 += (t1 - t0) & 0xFFFFu; break;
            default: break;
            }
        }
    }
    rtos_control_interrupts(saved);
}




/* 0x0001DC74: moved to src/misc_leaf5.c (same CFLAGS, avoids UID shift). */
extern void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);



/* nand_read_spare_pages moved to src/nand_rw.c. */

/* 0x000056D8: moved to src/drv_clients2.c (struct SpiDesc by value). */

/* 0x00005804: erase `count` consecutive NAND blocks via nand_erase_block. */
extern int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3);

/* 0x0000585C: moved to src/drv_clients2.c (struct SpiDesc by value). */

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
        p = tlv_next_entry(p, bound - (unsigned int)(p - buf));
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

    if (len <= 1u) {
        dst = 0;
    } else {
        int n = (int)(signed char)(unsigned char)device_id_format((char *)tmp, 53u);
        memset(dst, 0, len);
        memcpy_thunk(dst, tmp + (1 - (int)len + n), len - 1u);
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return dst;
}

/* 0x00013AF8 moved to src/printf_core.c (-O2). */

/* 0x000196C8: look up NCS entry via 0x0001A444 and mark flag if type == 0x102. */
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret);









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
    unsigned int v;

    if (!tag)
        return 0;
    p = asn1_skip_hdr_100c0((unsigned char *)tag);
    memcpy_thunk(&out[8], p, 4u);
    v = out[8];
    out[8] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    if (tlv_read_len(tag) > 4u) {
        p = asn1_skip_hdr_100c0((unsigned char *)tag) + 4u;
        memcpy_thunk(&out[9], p, 4u);
        v = out[9];
        out[9] = (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
    } else {
        out[9] = 0u;
    }
    return 1;
}

/* 0x00010620: parse version/flag/extra TLV tags 0x8020, 0x10, 0x8220. */
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, unsigned int *out)
{
    const unsigned char *tag = tlv_find_tag(data, len, 0x8020u);
    const unsigned char *next;

    if (tag) {
        const char *p = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag);
        unsigned int l = tlv_read_len(tag);
        unsigned int v = version_parse_dotted(p, l);
        out[18] = v;
        out[19] = v;
        next = tlv_next_entry(tag, len - (unsigned int)(tag - data));
        if (next) {
            const unsigned char *tag2 = tlv_find_tag(next, len - (unsigned int)(next - data), 0x8020u);
            if (tag2) {
                const char *p2 = (const char *)asn1_skip_hdr_100c0((unsigned char *)tag2);
                unsigned int l2 = tlv_read_len(tag2);
                out[19] = version_parse_dotted(p2, l2);
            }
        }
    }
    tag = tlv_find_tag(data, len, 0x10u);
    if (tag) {
        int r = tlv_read_uint(tag, &out[20]);
        if (!r)
            return 0;
    }
    tag = tlv_find_tag(data, len, 0x8220u);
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





extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int bn_cmp(const unsigned int *a, const unsigned int *b);
extern unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
extern int bn_usub(unsigned int *r, const unsigned int *a, const unsigned int *b);
extern int bn_gcd_binary(unsigned int *a, unsigned int *b);
extern unsigned int *rsa_d2i_priv_key(unsigned int **out, const unsigned char **pp, int len);
extern void rsa_free(unsigned int *obj);
extern int bn_sub_word(unsigned int *bn, unsigned int w);


#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)
#define NCS_BN_EXPAND(a, bits) (((((((bits) + 32) - 1) / 32)) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(((bits) / 32) + 1)))
#define NCS_BN_WEXPAND(a, words) (((words) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(words)))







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
                        unsigned int rem = *len_io;
                        unsigned int cert_rem = (unsigned int)buf - (unsigned int)cert + rem;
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
        if (tlv_next_entry((const unsigned char *)data, len)) {
            const unsigned char *end = tlv_next_entry((const unsigned char *)data, len);
            const unsigned char *sig_tlv = tlv_find_tag((const unsigned char *)data, len, 656u);
            if (sig_tlv) {
                unsigned short sig_len = (unsigned short)tlv_read_len(sig_tlv);
                if (tlv_next_entry(sig_tlv, len - ((unsigned int)sig_tlv - data)) != 0) {
                    const unsigned char *sig = asn1_skip_hdr_100c0((unsigned char *)sig_tlv);
                    const unsigned char *key;
                    if (stub_zero_df6c() == 0 && tag_val == 832) {
                        const unsigned char *inner = asn1_skip_hdr_100c0((unsigned char *)data);
                        unsigned short inner_len = (unsigned short)tlv_read_len((const unsigned char *)data);
                        const unsigned char *idx_tlv = tlv_find_tag(inner, inner_len, 624u);
                        unsigned int idx = 0u;
                        if (idx_tlv && tlv_read_len(idx_tlv) == 1u)
                            idx = *asn1_skip_hdr_100c0((unsigned char *)idx_tlv);
                        key = auth_get_entry(idx);
                        if (!key)
                            goto done;
                    } else {
                        key = auth_get_root_table();
                    }
                    {
                        unsigned short key_len = auth_entry_size();
                        sha256_reset_153c(ctx);
                        sha256_update(ctx, (const unsigned char *)data, (unsigned int)end - data);
                        sha256_final(ctx, hash, &hash_len);
                        ok = ((signed char)crypto_verify_sig_sizes((unsigned int)hash, (unsigned short)hash_len, (unsigned int)sig, sig_len, (unsigned int)key, key_len) >= 0);
                    }
                }
            }
        }
    }
done:
    if (guard != g_var_ec00)
        panic_code_16();
    return ok;
}




extern unsigned int g_ncs_sem1_fdf0;
extern void *Ncs_MontCtx_New(void);
extern int bn_mod_inverse(unsigned int *r, const unsigned int *a, const unsigned int *m, unsigned int *ctx);
extern int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
extern int oaep_unpad(unsigned char *to, int tlen, const unsigned char *from, int flen, int num,
                      const unsigned char *param, int plen);






/* 0x0000DA10: main boot stage (NAND check, wakeup, SDRAM memtest, load/install Boot Loader). */
extern void boot_set_delay_d4a8(int val);
extern void boot_keypad_init(void);
extern unsigned int thunk_fd64(void);
extern unsigned int drv15_get_u32_40a(void);
extern void boot_wrap_0298(unsigned int a, unsigned int b, unsigned int c);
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
    boot_wrap_0298(9u, 0u, 0u);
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

/* gpio_snapshot_rows moved to src/gpio.c. */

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


/* 0x0001B120: RSA private encrypt / sign with padding mode 1 or 3. */
extern int pkcs1_add_type1(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int copy_if_len_eq(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int bn_bn2bin(const unsigned int *bn, unsigned char *out);
extern void bn_clear_free(unsigned int *bn);


/* 0x0001B33C: RSA public encrypt with padding mode 1 (PKCS#1 type-2), 3 (raw), or 4 (OAEP). */
extern int pkcs1_add_type2(unsigned char *out, int out_len, const unsigned char *in, int in_len);


/* 0x0001D984: Montgomery reduction of bigint a using precomputed Montgomery context. */
extern unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int n, unsigned int w);
extern int bn_rshift(unsigned int *dst, const unsigned int *src, int bits);
extern int bn_usub(unsigned int *dst, const unsigned int *a, const unsigned int *b);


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


/* 0x0001D1DC: sliding-window modular exponentiation (NCS bigint). */
extern unsigned int g_ncs_sem3_fdc8[];
extern unsigned int g_ncs_fe48[];
extern int ncs_bn_recp_ctx_set_stub(void);
extern int ncs_bn_mod_mul_recp_stub(void);
extern int asn1_get_bit_1a128(const unsigned int *bn, int bit);


/* 0x000187C4: DER-decode 8-bigint RSA private key into NCS object. */
extern unsigned int *rsa_new(void);
extern int asn1_get_sequence_hdr(int *ctx, int *rem);
extern int asn1_const_check_len(int *ctx);


/* 0x0001C888: multi-precision bigint division and remainder (Knuth Algorithm D). */
extern unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);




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


