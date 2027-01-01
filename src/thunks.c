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
extern unsigned int __stack_chk_guard;
extern unsigned int g_misc_id;
extern unsigned int g_var_a70c;
extern unsigned char g_var_ec1c;
extern unsigned int g_nand_map[];
extern unsigned int g_nand_stats[];

int thunk_isrmgr_deinit(void) { return isrmgr_deinit(); }

unsigned int get_table_3a40(unsigned int idx)
{
    if (idx <= 5u)
        return g_table_3a40[idx];
    return 0;
}

unsigned int model_init(void)
{
    if (is_model_cx2())
        return sdram_total_size();
    return 0;
}

void thunk_delete_sem_add16(unsigned char *p) { SMC_Delete_Semaphore(p + 16); }

unsigned int nand_div_page_size(unsigned int n)
{
    return n / nand_geom_page_size();
}

unsigned int nand_block_parity_4096(unsigned int n)
{
    return (__aeabi_uidiv(n, nand_geom_block_size()) & 1u) ? 0x1000u : 0u;
}

unsigned int nand_map_scaled(int idx)
{
    return g_nand_map[idx] * drv_get_total_size();
}

void nand_stats_add_scaled(int map_idx, int stat_idx)
{
    unsigned int prev = nand_stats_get(map_idx);
    g_nand_stats[stat_idx] = nand_map_scaled(map_idx) + prev;
}

void nand_stats_update_13(void)
{
    g_nand_stats[14] = g_nand_stats[13];
    g_nand_stats[13] = drv_get_info_18() * drv_get_total_size();
}

void nand_stats_flush(int a, int b)
{
    nand_stats_add_scaled(a, b);
    nand_skip_bad_blocks_stat(a, b);
    nand_stats_accum(b);
}

unsigned int clock_calc_5e24(unsigned int cfg)
{
    if (!(cfg & 1u))
        return 0;
    return (cfg >> 24) * __aeabi_uidiv(0x016E3600u, (cfg & 0x1F0000u) >> 16);
}

void thunk_release_sem_add8(unsigned char *p) { SMC_Release_Semaphore(p + 8); }

int thunk_obtain_sem_add8(unsigned char *p) { return SMC_Obtain_Semaphore((unsigned int *)(p + 8), (unsigned int)-1); }

int thunk_uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len) { return uart_tx_write_buf(ctx, buf, len); }

int thunk_ringbuf_pop_add68(unsigned char *p, unsigned char *out) { return RingBuf_Pop((unsigned int *)(p + 0x44), out); }

unsigned int timer2_read_inv16_thunk(void) { return timer2_read_inv16(); }

void delay_ms_thunk(unsigned int ms) { delay_ms(ms); }


void thunk_wdog_disable_a(void) { wdog_disable(); }

void thunk_wdog_disable_b(void) { wdog_disable(); }

void boot_d3d8(void)
{
    wdog_disable();
    thunk_wait_on_key_reset();
}

void boot_d990(void)
{
    boot_d4d8(read_u16_d958());
}

void boot_mfg_install_msg(void)
{
    wdog_disable();
    console_printf("\n\rKeypad request - installing Manufacturing Data software...\n\n\r");
    boot_xmodem_update_or_reboot(0, "Manufacturing Data");
}

void boot_print_pct_dd1c(int pct)
{
    console_printf("\r%d%%", pct);
    if (pct == 100)
        console_printf("\r\n");
    boot_maybe_start_wdog();
}

/* compiled-out log call. Empty parentheses, not `...`: a variadic definition
   would spill r0-r3, and the ROM has a single `bx lr`. */
void nop_ded8() {}

/* empty no-op callback. */
void nop_f120(void) {}

/* zero 160-byte BitAcc state and set output pointer field at +0x88. */
void zero_160_set_88(unsigned int *p, unsigned int val)
{
    memset(p, 0, 160);
    p[0x88 / 4] = val;
}

int batt_is_low(void)
{
    return stub_zero_de80(3) <= 0xBB7;
}

int batt_is_ok(void)
{
    return stub_zero_de80(3) > 0xBB8;
}

int pmu_flag_7180_is_zero(void)
{
    return drv15_get_u32_40a() == 0;
}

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

void thunk_wait_on_key_reset(void) { boot_wait_on_key_reset(); }

void boot_f3a0(unsigned int a, unsigned int b)
{
    console_printf("BOOT Error: %s \r\n", a);
    nop_d364(b);
    thunk_wait_on_key_reset();
}


unsigned char serial_rx_has_data_u8(void)
{
    return (unsigned char)serial_rx_has_data();
}

unsigned int xmodem_send_nak(void) { return thunk_serial_tx_write_byte(21); }

unsigned int xmodem_send_ack(void) { return thunk_serial_tx_write_byte(6); }

unsigned int xmodem_send_can(void) { return thunk_serial_tx_write_byte(24); }

unsigned char serial_rx_read_byte(void)
{
    unsigned char b;
    serial_rx_read(&b);
    return b;
}

void nop_f854(void) {}

void record_elapsed_f858(void)
{
    unsigned int t = nu_elapsed_ticks();
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(volatile unsigned int *)((unsigned char *)base + 0x64) = t;
}

unsigned char drv17_get_info_flag(void)
{
    int a, b;
    unsigned char c;
    drv17_get_info_3e8(&a, &b, &c);
    return c;
}

unsigned short thunk_drv23_get_u16_3ea(void) { return drv23_get_u16_3ea(); }

unsigned short thunk_drv23_get_u16_3eb(void) { return drv23_get_u16_3eb(); }

unsigned char div10_u8(unsigned int x)
{
    return (unsigned char)__aeabi_uidiv(x, 10);
}

unsigned char mod10_u8(unsigned int x)
{
    return (unsigned char)(x % 10u);
}

const char *get_build_date_str(void)
{
    return "Copyright (c) 2006-2018 Texas Instruments Incorporated";
}

unsigned int thunk_boot_get_version_u32(void) { return boot_get_version_u32(); }


unsigned int div_ceil_u32(unsigned int n, unsigned int d)
{
    unsigned int q = n / d;
    if (n % d != 0)
        q++;
    return q;
}


unsigned int div_ceil_64k(unsigned int n) { return div_ceil_u32(n, 0x10000u); }

unsigned int div_ceil_4k(unsigned int n) { return div_ceil_u32(n, 0x1000u); }

void __stack_chk_fail(void) { fatal_error_handler(16); }

void init_ec00_once(void)
{
    if (!__stack_chk_guard)
        __stack_chk_guard = (unsigned int)boot_seed_rand_chip_id();
}

int is_model_cx2(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x202u;
}

int is_model_101(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x101u;
}

int is_model_10(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x10u;
}

void console_puts_if_enabled(const unsigned char *obj, void *arg)
{
    if (obj && *(const unsigned int *)(obj + 0x50))
        console_puts(arg);
}

void console_puts_if_verbose(void *arg)
{
    if (g_verbose_log)
        console_puts(arg);
}

int warn_121cc(unsigned int arg) { return drv8_cmd_3ef(0x20524157u, arg); }

int warn_12248(unsigned int arg) { return drv8_cmd_3ed(0x20524157u, arg); }

struct DrvObj *drv20_open(unsigned int arg) { return drv_open(20, arg); }

void nop_12e7c(void) {}

void drv15_enable_10(void) { drv15_set_u32_3ea(10); }

void gpio_pin28_clr(void) { drv18_cmd_3ee(28, 0); }

void gpio_pin27_set(void) { drv18_cmd_3ee(27, 1); }

void gpio_pin27_clr(void) { drv18_cmd_3ee(27, 0); }

void gpio_pin28_set(void) { drv18_cmd_3ee(28, 1); }

void gpio_pin28_pulse(void)
{
    drv18_cmd_3ee(28, 0);
    drv18_cmd_3ea(28, 1);
}

void gpio_pin28_enable_if_flag(void)
{
    gpio_pin28_set();
    if (g_var_ec1c)
        drv15_cmd_404();
}

void gpio_pins_28_27_off(void)
{
    drv18_cmd_3ea(28, 0);
    drv18_cmd_3ea(27, 0);
}

void gpio_set_ec1c_mode(int on)
{
    gpio_pins_28_27_off();
    if (on)
        g_var_ec1c = 3;
    else
        g_var_ec1c = 0;
}

void gpio_pin28_reset_12(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(12);
    gpio_pins_28_27_off();
}

void thunk_vsprintf_ext_0(char *out, const char *fmt, va_list ap) { vsprintf_ext(out, fmt, ap, 0); }

void thunk_tmc_start_timer(unsigned int *node, unsigned int time) { TMC_Start_Timer(node, time); }

void BN_init(void *p) { memset(p, 0, 20); }

void BN_CTX_init(void *p) { memset(p, 0, 0x2C0); }

int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len)
{
    if (len != expected)
        return 0;
    memcpy(dst, src, len);
    return 1;
}

/* return which of the given bits are set in the SHA-256 block's register 0xCC000008. */
unsigned int sha256_hw_test_reg8(unsigned int mask)
{
    return *(volatile unsigned int *)0xCC000008u & mask;
}

/* set the GPIO mode flag and return the old value. */
unsigned char gpio_swap_ec1c_mode(unsigned char val)
{
    unsigned char old = g_var_ec1c;

    g_var_ec1c = val;
    return old;
}

void nop_12eb0(void) {}

void gpio_pin28_pulse_13(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(13);
}
