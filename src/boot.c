/* CFLAGS: -Os */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern struct MiscIdCache g_misc_id;
extern volatile unsigned int g_mmio_misc;
extern unsigned int g_var_ec58;
extern unsigned int g_vic_irq_map[];
extern unsigned int g_vtable_89c4[];
extern const char g_boot_100_msg[];
extern const char g_boot_d98c_msg[];
extern const char g_boot_ebdc_msg[];
extern unsigned int g_fastboot_cache_loaded[];
extern unsigned int g_wdog_state[];
extern unsigned int g_var_dc00;
extern volatile unsigned int __stack_chk_guard;
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
    unsigned int field_08;
};

extern unsigned char g_sdram_base[];
extern unsigned char g_sdram_image[];   /* same address, separate linker symbol in the ROM */
extern unsigned char g_boot_info_word14[]; /* linker constant; its address is the value */

/* 0x0000D4D8: update region 8 mapping under IRQ lock. */
void boot_d4d8(unsigned int arg)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    unsigned int prev = cx2_mmu_remap_cached();
    sec_svc_call(8u, arg, 0u);
    mmu_remap(prev);
    TCT_Control_Interrupts(old);
}


/* 0x00013138 (IDA split at +4: 0x0001313C): unlock, clear, disable, and clock-gate SP805 watchdog timer. */
int wdog_disable(void)
{
    volatile unsigned int *wdog = (volatile unsigned int *)0x90060000u;

    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0x00C / 4] = 1u;
    wdog[0xC00 / 4] = 0u;
    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0x008 / 4] = 0u;
    wdog[0xC00 / 4] = 0u;
    drv15_set_u32_3e9(13u);
    return 0;
}


void misc_cache_chip_id(void)
{
    if (g_misc_id.id)
        return;
    g_misc_id.id = g_mmio_misc & 0x00FFFFFFU;
    g_misc_id.tag = (unsigned char)(g_mmio_misc >> 24);
}


/* 0x0000D364 */
void nop_d364(unsigned int a) { (void)a; }


/* 0x00009498: busy-wait delay using 32.768 kHz SP804 timer2. */
void delay_ms(unsigned int ms)
{
    unsigned int start = timer2_read_inv16();
    unsigned short ticks = (unsigned short)__aeabi_uidiv(ms << 15, 1000u);
    if (ticks == 0)
        return;
    while ((unsigned short)(timer2_read_inv16() - start) < ticks)
        ;
}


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


/* 0x0000EB3C */
int nand_part_load_image(unsigned int a, unsigned int b, unsigned int c)
{
    return boot_load_nand_image(drv24_get_u32_3e9(a), (unsigned int *)b, c);
}


/* 0x0000EB5C */
int nand_part_write(unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int v = drv24_get_u32_3e9(a);
    return nand_write_skip_bad((const unsigned char *)b, c, v);
}


/* 0x0000EB84 */
int nand_part_erase(unsigned int a)
{
    unsigned int v = drv24_get_u32_3ea(a);
    return nand_check_erase_blocks(drv24_get_u32_3e9(a), v);
}


/* 0x0000FAD8: pack two nibble readings from 0xFAD0 and 0xFAD4. */
unsigned short pack_nibbles_fad8(void)
{
    unsigned int hi = thunk_drv23_get_u16_3ea();
    unsigned int lo = thunk_drv23_get_u16_3eb() & 0xFu;
    return (unsigned short)((hi << 4) + lo);
}


/* 0x0000FF2C: pass IRQ 4 handler to 0x17B80. */
int irq4_dispatch_ff2c(void)
{
    return Ncs_Init_Sems(irq_table_get_handler(4u, 0u));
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


/* 0x00017CAC: validate descriptor and dispatch g_vtable_89c4[ch].fn1. */
int vtable89c4_call_fn1(unsigned char *d)
{
    unsigned int out_len;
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
        Fn1 fn = (Fn1)((unsigned int (*)[3])g_vtable_89c4)[ch][1];
        rc = fn(*(unsigned short *)(d + 18), *(unsigned int *)(d + 8),
                *(unsigned short *)(d + 16), d,
                &out_len, *(unsigned int *)(d + 4), *(unsigned short *)(d + 14));
    }
    *(unsigned short *)(d + 12) = (unsigned short)out_len;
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


/* 0x0000D398: print system error code and enter panic handler. */
void boot_kernel_error(int code)
{
    console_printf("system error: %d\r\n", code);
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


/* 0x0000DCCC: optionally start watchdog after boot timeout if CPU clock <= 60 MHz. */
void boot_maybe_start_wdog(void)
{
    struct FbCacheW {
        unsigned int pad[0x10C / 4];
        volatile unsigned int started;
    };
    struct FbCacheW *s = (struct FbCacheW *)g_fastboot_cache_loaded;

    if (s->started)
        return;
    if (drv15_get_3fa_dispatch() <= 0x03938700u) {
        if (TMT_Retrieve_Clock() <= 600u)
            return;
        wdog_disable();
        wdog_sp805_init(2u);
    }
    s->started = 1u;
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
    TCC_Task_Sleep(10u);
    TCT_Control_Interrupts((unsigned int)-1);
    thunk_wdog_disable_b();
}


/* 0x0000ED6C: clear SDRAM word range [start, end) with word stride, returning ticks. */
unsigned int boot_clear_sdram(unsigned int *start, unsigned int *end, unsigned int word_stride)
{
    unsigned int t0;
    unsigned int t1;

    console_printf("Clearing SDRAM...");
    t0 = TMT_Retrieve_Clock();
    while (start < end) {
        *start = 0u;
        start += word_stride;
    }
    t1 = TMT_Retrieve_Clock();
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
            TCC_Task_Sleep(100u);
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
    TCT_Control_Interrupts((unsigned int)-1);
    drv_11cb0_cmd_64();
    vic_clear_all_irqs();
    vic_select_irq(16);
    vic_enable_irq(16);
    gpio_pin28_reset_12();
}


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


void boot_check_nand(void)
{
    unsigned int *base;
    int old_irq;
    unsigned int wake;

    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    console_printf("Last boot progress: %d\r\n", ((unsigned short *)base)[7]);
    boot_set_delay_d4a8(5);
    boot_keypad_init();
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[0] = thunk_boot_get_version_u32();
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[16] = drv15_get_u32_40a();
    boot_set_delay_d4a8(10);
    console_printf("\r\nAvailable system memory: %d\r\n", 29692);
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[14] = (unsigned int)g_boot_info_word14;
    boot_set_delay_d4a8(15);
    old_irq = TCT_Control_Interrupts(-1);
    drv15_enable_10();
    {
        unsigned int prev = cx2_mmu_remap_cached();
        sec_svc_call(9u, 0u, 0u);
        mmu_remap(prev);
    }
    TCT_Control_Interrupts(old_irq);
    boot_set_delay_d4a8(20);
    console_printf("Checking for NAND: ");
    nand_print_info();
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
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    keypad_copy_state((unsigned char *)base + 28);
    boot_run_drv23_exec();
    wake = TI_PMU_wakeupStatus();
    console_printf("Wakeup Status: %s\n\r", pmu_get_table(wake));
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
    boot_clear_sdram((unsigned int *)g_sdram_base, (unsigned int *)0x11F00000u, 8u);
    boot_set_delay_d4a8(70);
    fatal_set_hook0((unsigned int)boot_kernel_error);
    boot_print_option();
    boot_d990();
    if (keypad_get_56() == 0) {
        console_printf("\n\rLoading from Boot Loader partition...\n\n\r");
        base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        ((unsigned short *)base)[7] = 1u;
        boot_load_and_exec_part(1, "Boot Loader", boot_print_pct_dd1c);
        console_printf("\n\rError loading from Boot Loader partition, install new version.\n\r");
    }
    wdog_disable();
    console_printf("\n\rInstalling Boot Loader software...\n\n\r");
    boot_xmodem_update_or_reboot(1, "Boot Loader");
    thunk_wait_on_key_reset();
}


int boot_load_nand_image(unsigned int src, unsigned int *hdr_out, unsigned int cb)
{
    struct FwImgHdr *hdr = (struct FwImgHdr *)hdr_out;
    unsigned int max_addr;
    unsigned int max_size;
    const unsigned char *cert;
    unsigned int off;

    if (nand_read_skip_bad((unsigned int)g_sdram_image, 0x4000u, src, 0u, 0u, 0u) == 0)
        return 0;
    if (tlv_parse_header_desc((unsigned int)g_sdram_image, 0x4000u, (unsigned int *)hdr) == 0)
        return 0;
    if (stub_zero_df6c() != 0) {
        max_addr = 0x13E00000u;
        max_size = 0xA402FCACu;
    } else {
        max_addr = 0x11E00000u;
        max_size = 0x00C00000u;
    }
    if (hdr->load_addr < (unsigned int)g_sdram_base || hdr->load_addr > max_addr)
        return 0;
    if (hdr->data_len + hdr->certs_len > max_size)
        return 0;
    if (hdr->payload_off > 0x4000u)
        return 0;
    if (tlv_match_model_id((const unsigned char *)hdr) == 0)
        return 0;
    hdr->certs_len = 2048u;
    hdr->certs = g_sdram_base + hdr->data_len;
    hdr->prefix = g_sdram_base + hdr->data_len + 3072u;
    hdr->data = g_sdram_base;
    memcpy((void *)hdr->prefix, g_sdram_base, hdr->prefix_len);
    memset(g_sdram_base, 0, 0x4000u);
    if (nand_read_skip_bad((unsigned int)hdr->data, hdr->data_len + hdr->certs_len, src + hdr->payload_off, 0u, 20u, cb) == 0)
        return 0;
    cert = tlv_find_tag(hdr->certs, hdr->certs_len, 832u);
    if (cert == 0)
        return 0;
    off = (unsigned int)(cert - hdr->certs);
    if (tlv_verify_cert_header(832, cert, hdr->certs_len - off) == 0)
        return 0;
    hdr->key = tlv_find_subtag_2a0(cert, (unsigned short)(hdr->certs_len - off), (unsigned short *)&hdr->key_len);
    if (tlv_verify_signed_image(*hdr, 20u, (hdr->flags & 5u) ? 60u : 100u, (void (*)(unsigned short))cb) == 0) {
        memset((void *)hdr->data, 0, hdr->data_len);
        memset((void *)hdr->prefix, 0, hdr->prefix_len);
        memset((void *)hdr->certs, 0, hdr->certs_len);
        return 0;
    }
    if (hdr->flags & 4u) {
        memset((void *)hdr->data, 0, hdr->data_len);
    } else if (hdr->flags & 1u) {
        bit_encode_stream(hdr, 60u, 100u, (void (*)(unsigned short))cb);
        memset((void *)hdr->data, 0, hdr->data_len);
    } else {
        memcpy((void *)hdr->load_addr, hdr->data, hdr->data_len);
        memset((void *)hdr->data, 0, hdr->data_len);
    }
    return 1;
}


unsigned int boot_seed_rand_chip_id(void)
{
    unsigned int a;
    unsigned int b;
    unsigned int crc;
    unsigned char c;

    drv17_get_info_3e8(&a, &b, &c);
    crc = 0x37A52D19u;
    crc = crc32_update_byte(crc, (unsigned char)(a & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 24) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)(b & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 24) & 0xFFu));
    crc = crc32_finish(crc);
    srand(timer2_read_inv16_thunk() + crc);
    {
        unsigned int hi = (unsigned int)rand();
        hi <<= 16;
        hi |= (unsigned int)rand();
        return hi;
    }
}

/* 0x0000D368: report a failed check and enter the panic handler. */
void boot_assert_failed(const char *file, int line)
{
    console_printf("error at %s:%d\r\n", file, line);
    boot_f3a0("Kernel error.", "panic.ldf");
}

/* 0x0000D3CC */
void boot_reboot(void)
{
    boot_reboot_or_poweroff(0, 0);
}

/* 0x00013228: point the VIC map at the IRQ number table that follows it. */
void vic_init_irq_map(void)
{
    g_var_ec58 = 0;
    g_vic_irq_map[0] = (unsigned int)&g_vic_irq_map[1];
}

/* 0x00017C30: validate descriptor and dispatch g_vtable_89c4[ch].fn0. */
int vtable89c4_call_fn0(unsigned char *d)
{
    unsigned char ch;
    int rc;

    if (!d)
        return -5251;
    ch = d[15];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 8) || !*(unsigned int *)(d + 4) ||
        !d[14] || !*(unsigned short *)(d + 12))
        return -5251;
    {
        typedef int (*Fn0)(unsigned int, unsigned int, unsigned int, unsigned int *);
        Fn0 fn = (Fn0)((unsigned int (*)[3])g_vtable_89c4)[ch][0];
        rc = fn(*(unsigned short *)(d + 12), *(unsigned int *)(d + 4), d[14],
                *(unsigned int **)(d + 8));
    }
    *(unsigned int *)d = **(unsigned int **)(d + 8);
    return rc;
}

/* 0x000113D4: override the cached chip ID. */
void misc_set_chip_id(unsigned int id, unsigned char tag)
{
    g_misc_id.id = id;
    g_misc_id.tag = tag;
}

/* 0x00011684 */
void misc_set_field_8(unsigned int val)
{
    g_misc_id.field_08 = val;
}
