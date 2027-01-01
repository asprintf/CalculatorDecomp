/* CFLAGS: -Os */
/* Small thunks, lookup stubs, and empty hooks across the BootROM. */

#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand_geom.h"
#include "nucleus/nucleus.h"
#include "ncs_bn.h"
#include "tlv.h"
#include "nand.h"
#include "rom_misc.h"
#include "uart.h"

extern const unsigned int g_table_3a40[6];
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);
extern unsigned int __aeabi_uidivmod(unsigned int n, unsigned int d);
extern unsigned int g_verbose_log;
extern const char g_build_date_str[];
extern const char g_boot_mfg_msg[];
extern const char g_boot_mfg_arg[];
extern const char g_boot_pct_msg[];
extern const char g_boot_100_msg[];
extern const char g_boot_f3a0_msg[];
extern unsigned int __stack_chk_guard;
extern unsigned int g_misc_id;
extern unsigned int g_var_a70c;
extern unsigned char g_var_ec1c;
extern unsigned int g_nand_map[];
extern unsigned int g_nand_stats[];

/* 0x00001B1C */
int thunk_isrmgr_deinit(void) { return isrmgr_deinit(); }

/* 0x00003A40 */
unsigned int get_table_3a40(unsigned int idx)
{
    if (idx <= 5u)
        return g_table_3a40[idx];
    return 0;
}

/* 0x00003E34 */
unsigned int model_init(void)
{
    if (is_model_cx2())
        return sdram_total_size();
    return 0;
}

/* 0x00004064 */
void thunk_delete_sem_add16(unsigned char *p) { SMC_Delete_Semaphore(p + 16); }

/* 0x00004620 */
unsigned int nand_div_page_size(unsigned int n)
{
    return n / nand_geom_page_size();
}

/* 0x00004748 */
unsigned int nand_block_parity_4096(unsigned int n)
{
    return (__aeabi_uidiv(n, nand_geom_block_size()) & 1u) ? 0x1000u : 0u;
}

/* 0x0000591C */
unsigned int nand_map_scaled(int idx)
{
    return g_nand_map[idx] * drv_get_total_size();
}

/* 0x00005938 */
void nand_stats_add_scaled(int map_idx, int stat_idx)
{
    unsigned int prev = nand_stats_get(map_idx);
    g_nand_stats[stat_idx] = nand_map_scaled(map_idx) + prev;
}

/* 0x00005968 */
void nand_stats_update_13(void)
{
    g_nand_stats[14] = g_nand_stats[13];
    g_nand_stats[13] = drv_get_info_18() * drv_get_total_size();
}

/* 0x00005A2C */
void nand_stats_flush(int a, int b)
{
    nand_stats_add_scaled(a, b);
    nand_skip_bad_blocks_stat(a, b);
    nand_stats_accum(b);
}

/* 0x00005E24 */
unsigned int clock_calc_5e24(unsigned int cfg)
{
    if (!(cfg & 1u))
        return 0;
    return (cfg >> 24) * __aeabi_uidiv(0x016E3600u, (cfg & 0x1F0000u) >> 16);
}

/* 0x000087D8 */
void thunk_release_sem_add8(unsigned char *p) { SMC_Release_Semaphore(p + 8); }

/* 0x000087E0 */
int thunk_obtain_sem_add8(unsigned char *p) { return SMC_Obtain_Semaphore((unsigned int *)(p + 8), (unsigned int)-1); }

/* 0x000087EC */
int thunk_uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len) { return uart_tx_write_buf(ctx, buf, len); }

/* 0x00008834 */
int thunk_ringbuf_pop_add68(unsigned char *p, unsigned char *out) { return RingBuf_Pop((unsigned int *)(p + 0x44), out); }

/* 0x00009494 */
unsigned int timer2_read_inv16_thunk(void) { return timer2_read_inv16(); }

/* 0x000094D8 */
void delay_ms_thunk(unsigned int ms) { delay_ms(ms); }

/* 0x0000D364 */

/* 0x0000D3C4 */
void thunk_wdog_disable_a(void) { wdog_disable(); }

/* 0x0000D3C8 */
void thunk_wdog_disable_b(void) { wdog_disable(); }

/* 0x0000D3D8 */
void boot_d3d8(void)
{
    wdog_disable();
    thunk_wait_on_key_reset();
}

/* 0x0000D990 */
void boot_d990(void)
{
    boot_d4d8(read_u16_d958());
}

/* 0x0000D9E8 */
void boot_mfg_install_msg(void)
{
    wdog_disable();
    console_printf(g_boot_mfg_msg);
    boot_xmodem_update_or_reboot(0, g_boot_mfg_arg);
}

/* 0x0000DD1C */
void boot_print_pct_dd1c(int pct)
{
    console_printf(g_boot_pct_msg, pct);
    if (pct == 100)
        console_printf(g_boot_100_msg);
    boot_maybe_start_wdog();
}

/* 0x0000DED8: compiled-out log call. Empty parentheses, not `...`: a variadic definition
   would spill r0-r3, and the ROM has a single `bx lr`. */
void nop_ded8() {}

/* 0x0000F120: empty no-op callback. */
void nop_f120(void) {}

/* 0x0000F124: zero 160-byte BitAcc state and set output pointer field at +0x88. */
void zero_160_set_88(unsigned int *p, unsigned int val)
{
    memset(p, 0, 160);
    p[0x88 / 4] = val;
}

/* 0x0000F198 */
int batt_is_low(void)
{
    return stub_zero_de80(3) <= 0xBB7;
}

/* 0x0000F1BC */
int batt_is_ok(void)
{
    return stub_zero_de80(3) > 0xBB8;
}

/* 0x0000F230 */
int pmu_flag_7180_is_zero(void)
{
    return drv15_get_u32_40a() == 0;
}

/* 0x0000F244 */
void wait_pmu_flag_7180(void)
{
    int i = 0;

    while (pmu_flag_7180_is_zero()) {
        delay_ms_thunk(10);
        i++;
        if (i == 200)
            break;
    }
}

/* 0x0000F39C */
void thunk_wait_on_key_reset(void) { boot_wait_on_key_reset(); }

/* 0x0000F3A0 */
void boot_f3a0(unsigned int a, unsigned int b)
{
    console_printf(g_boot_f3a0_msg, a);
    nop_d364(b);
    thunk_wait_on_key_reset();
}

/* 0x0000D364 moved to src/misc_leaf2.c so boot_f3a0 emits bl nop_d364. */

/* 0x0000F3FC */
unsigned char serial_rx_has_data_u8(void)
{
    return (unsigned char)serial_rx_has_data();
}

/* 0x0000F410 */
unsigned int xmodem_send_nak(void) { return thunk_serial_tx_write_byte(21); }

/* 0x0000F418 */
unsigned int xmodem_send_ack(void) { return thunk_serial_tx_write_byte(6); }

/* 0x0000F420 */
unsigned int xmodem_send_can(void) { return thunk_serial_tx_write_byte(24); }

/* 0x0000F428 */
unsigned char serial_rx_read_byte(void)
{
    unsigned char b;
    serial_rx_read(&b);
    return b;
}

/* 0x0000F854 */
void nop_f854(void) {}

/* 0x0000F858 */
void record_elapsed_f858(void)
{
    unsigned int t = nu_elapsed_ticks();
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(volatile unsigned int *)((unsigned char *)base + 0x64) = t;
}

/* 0x0000F8FC */
unsigned char drv17_get_info_flag(void)
{
    int a, b;
    unsigned char c;
    drv17_get_info_3e8(&a, &b, &c);
    return c;
}

/* 0x0000FAD0 */
unsigned short thunk_drv23_get_u16_3ea(void) { return drv23_get_u16_3ea(); }

/* 0x0000FAD4 */
unsigned short thunk_drv23_get_u16_3eb(void) { return drv23_get_u16_3eb(); }

/* 0x0000FAFC */
unsigned char div10_u8(unsigned int x)
{
    return (unsigned char)__aeabi_uidiv(x, 10);
}

/* 0x0000FB10 */
unsigned char mod10_u8(unsigned int x)
{
    return (unsigned char)(x % 10u);
}

/* 0x0000FB5C */
const char *get_build_date_str(void)
{
    return g_build_date_str;
}

/* 0x0000FDCC */
unsigned int thunk_boot_get_version_u32(void) { return boot_get_version_u32(); }

/* 0x0000FDD0 */

/* 0x00010F58 */
unsigned int div_ceil_u32(unsigned int n, unsigned int d)
{
    unsigned int q = n / d;
    if (n % d != 0)
        q++;
    return q;
}


/* 0x00010F88 */
unsigned int div_ceil_64k(unsigned int n) { return div_ceil_u32(n, 0x10000u); }

/* 0x00010F90 */
unsigned int div_ceil_4k(unsigned int n) { return div_ceil_u32(n, 0x1000u); }

/* 0x000113A8 */
void __stack_chk_fail(void) { fatal_error_handler(16); }

/* 0x000113B0 */
void init_ec00_once(void)
{
    if (!__stack_chk_guard)
        __stack_chk_guard = (unsigned int)boot_seed_rand_chip_id();
}

/* 0x00011708 */
int is_model_cx2(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x202u;
}

/* 0x00011734 */
int is_model_101(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x101u;
}

/* 0x00011760 */
int is_model_10(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x10u;
}

/* 0x0001186C */
void console_puts_if_enabled(const unsigned char *obj, void *arg)
{
    if (obj && *(const unsigned int *)(obj + 0x50))
        console_puts(arg);
}

/* 0x0001195C */
void console_puts_if_verbose(void *arg)
{
    if (g_verbose_log)
        console_puts(arg);
}

/* 0x000126D0 */
int warn_121cc(unsigned int arg) { return drv8_cmd_3ef(0x20524157u, arg); }

/* 0x000126F4 */
int warn_12248(unsigned int arg) { return drv8_cmd_3ed(0x20524157u, arg); }

/* 0x000129B4 */
struct DrvObj *drv20_open(unsigned int arg) { return drv_open(20, arg); }

/* 0x00012E7C */
void nop_12e7c(void) {}

/* 0x00012E90 */
void drv15_enable_10(void) { drv15_set_u32_3ea(10); }

/* 0x00012EFC */
void gpio_pin28_clr(void) { drv18_cmd_3ee(28, 0); }

/* 0x00012F08 */
void gpio_pin27_set(void) { drv18_cmd_3ee(27, 1); }

/* 0x00012F14 */
void gpio_pin27_clr(void) { drv18_cmd_3ee(27, 0); }

/* 0x00013030 */
void gpio_pin28_set(void) { drv18_cmd_3ee(28, 1); }

/* 0x0001303C */
void gpio_pin28_pulse(void)
{
    drv18_cmd_3ee(28, 0);
    drv18_cmd_3ea(28, 1);
}

/* 0x0001305C */
void gpio_pin28_enable_if_flag(void)
{
    gpio_pin28_set();
    if (g_var_ec1c)
        drv15_cmd_404();
}

/* 0x00012EB4 */
void gpio_pins_28_27_off(void)
{
    drv18_cmd_3ea(28, 0);
    drv18_cmd_3ea(27, 0);
}

/* 0x00012ED4 */
void gpio_set_ec1c_mode(int on)
{
    gpio_pins_28_27_off();
    if (on)
        g_var_ec1c = 3;
    else
        g_var_ec1c = 0;
}

/* 0x00013094 */
void gpio_pin28_reset_12(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(12);
    gpio_pins_28_27_off();
}

/* 0x00013B48 */
void thunk_vsprintf_ext_0(char *out, const char *fmt, va_list ap) { vsprintf_ext(out, fmt, ap, 0); }

/* 0x000175D0 */
void thunk_tmc_start_timer(unsigned int *node, unsigned int time) { TMC_Start_Timer(node, time); }

/* 0x0001A670 */
void BN_init(void *p) { memset(p, 0, 20); }

/* 0x0001C834 */
void BN_CTX_init(void *p) { memset(p, 0, 0x2C0); }

/* 0x0001B774 */
int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len)
{
    if (len != expected)
        return 0;
    memcpy(dst, src, len);
    return 1;
}

/* 0x00012E80: return which of the given bits are set in the SHA-256 block's register 0xCC000008. */
unsigned int sha256_hw_test_reg8(unsigned int mask)
{
    return *(volatile unsigned int *)0xCC000008u & mask;
}

/* 0x00012E98: set the GPIO mode flag and return the old value. */
unsigned char gpio_swap_ec1c_mode(unsigned char val)
{
    unsigned char old = g_var_ec1c;

    g_var_ec1c = val;
    return old;
}

/* 0x00012EB0 */
void nop_12eb0(void) {}

/* 0x00013080 */
void gpio_pin28_pulse_13(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(13);
}
