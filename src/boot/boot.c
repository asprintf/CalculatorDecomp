/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Main boot flow: reboot, recovery, option keys, NAND check and memory pools. */

#include "boot.h"
#include "battery.h"
#include "board.h"
#include "boot_image.h"
#include "boot_info.h"
#include "fastboot.h"
#include "fatal_err.h"
#include "gpio.h"
#include "pool_table.h"
#include "keypad.h"
#include "mf_data.h"
#include "mmu.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "pmu.h"
#include "pmu_client.h"
#include "ptt_data.h"
#include "sdram.h"
#include "sdram_test.h"
#include "startup.h"
#include "uart.h"
#include "update.h"
#include "watchdog.h"
#include "xmodem.h"

extern unsigned int g_fastboot_cache_loaded[];
extern unsigned char g_boot_svc_table[]; /* linker constant: the address of svc_dispatch_table (early_boot.S), which
   later boot stages call through the boot info block */
extern unsigned char g_sysmem_pool[];
extern unsigned char g_dprmem_pool[];
extern unsigned char g_sram_base[];
extern unsigned char g_sdram_pool_base[];
extern unsigned char g_sdram_pool_size[];

void boot_fatal_error_hook(unsigned int a) { (void)a; }

/* report a failed check and enter the panic handler. */
void boot_assert_failed(const char *file, int line)
{
    console_printf("error at %s:%d\r\n", file, line);
    boot_fatal_error("Kernel error.", "panic.ldf");
}

/* print system error code and enter panic handler. */
void boot_kernel_error(int code)
{
    console_printf("system error: %d\r\n", code);
    boot_fatal_error("Kernel error.", "panic.ldf");
}

void thunk_wdog_disable_a(void) { wdog_disable(); }

void thunk_wdog_disable_b(void) { wdog_disable(); }

void boot_reboot(void)
{
    boot_reboot_or_poweroff(0, 0);
}

void boot_stop_until_on_key(void)
{
    wdog_disable();
    thunk_wait_on_key_reset();
}

/* set ship-mode GPIO pin 12 and log state. */
void boot_set_ship_mode(int on)
{
    gpio_set_direction(12u, 0u);
    if (on) {
        console_printf("setShipMode:  TRUE\r\n");
        gpio_set_output(12u, 0u);
    } else {
        console_printf("setShipMode:  FALSE\r\n");
        gpio_set_output(12u, 1u);
    }
}

/* disable watchdog, wait for ON key, clear ship mode, reset/sleep. */
int boot_wait_on_key_reset(void)
{
    unsigned short i = 10u;

    wdog_disable();
    while (i-- != 0u)
        TCC_Task_Sleep(100u);
    boot_set_ship_mode(1);
    while (on_key_is_pressed() == 0)
        TCC_Task_Sleep(5u);
    console_printf("On key pressed!\r\n");
    boot_set_ship_mode(0);
    return boot_reboot_or_poweroff(0, 0);
}

void boot_set_progress(int val)
{
    unsigned short *base = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[7] = (unsigned short)(val + 1000);
}

/* run boot ROM service 8: load preset `arg` into the register block at 0x90110B00 (see early_boot.S). */
void boot_set_lock_preset(unsigned int arg)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    unsigned int prev = mmu_map_boot_rom();
    sec_svc_call(8u, arg, 0u);
    mmu_restore_boot_rom(prev);
    TCT_Control_Interrupts(old);
}

/* print selected boot option based on keypad chords. */
void boot_print_option(void)
{
    const char *msg;
    console_printf("Boot option: ");
    if (keypad_chord_boot_loader())
        msg = "Download Boot Loader";
    else if (keypad_chord_mfg_data())
        msg = "Download Manufacturing Data";
    else if (keypad_chord_recovery())
        msg = "Recovery Mode";
    else if (!keypad_total_pressed())
        msg = "Normal";
    else {
        console_printf("Normal (%d keys pressed)", keypad_total_pressed());
        goto done;
    }
    console_printf(msg);
done:
    console_printf("\r\n");
}

/* print recovery banner, wait 60x100ms, enter recovery mode. */
void boot_enter_recovery(void)
{
    unsigned int i = 60u;

    console_printf("Entering Recovery Mode.\r\n");
    wdog_disable();
    while (i-- != 0u) {
        console_printf("Waiting to connect...\r\n");
        TCC_Task_Sleep(100u);
    }
    wdog_sp805_init(2u);
    thunk_wait_on_key_reset();
}

/* read the code block of the manufacturing data, if there is one, and run it. */
void boot_run_mf_code(void)
{
    unsigned int sz = mf_cmd_get_code_size();
    void *buf;

    if (sz != 0u) {
        if (DMC_Allocate_Memory(pool_table_get(3u, 0u), &buf, sz, 0u) == 0) {
            if (mf_cmd_read_code(buf) == 0)
                call_fn_ptr((void (*)(void))buf);
            DMC_Deallocate_Memory((void *)(buf));
        }
    }
}

/* hand the SDRAM init table from the manufacturing data to the SDRAM driver, start the SDRAM and map it. */
void boot_init_dram_table(void)
{
    unsigned int count = mf_cmd_get_dram_table_count();
    unsigned int bytes = count << 3;
    unsigned int size_mb;
    void *buf;

    if (bytes != 0u) {
        unsigned int pool = pool_table_get(3u, 0u);
        if (DMC_Allocate_Memory(
                pool, &buf, bytes, 0u) == 0) {
            if (mf_cmd_read_dram_table(buf) == 0)
                sdram_cmd_set_init_table(count, buf);
            DMC_Deallocate_Memory((void *)(buf));
            buf = 0;
        }
    }
    sdram_cmd_init(fastboot_header_valid() == 0 ? 1u : 0u);
    size_mb = sdram_cmd_get_size_mb();
    mmu_init_sdram_tables();
    console_printf("DRAM size: %d MB\r\n", size_mb);
}

/* run SDRAM memory test and print Pass/FAIL reason. */
int boot_sdram_memtest(void)
{
    int rc;

    console_printf("SDRAM memory test:   ");
    TMT_Retrieve_Clock();
    rc = (int)(signed char)(unsigned char)sdram_run_memtest();
    TMT_Retrieve_Clock();
    if (rc == 0) {
        console_printf("Pass");
        console_printf("\n\r");
        return 1;
    }
    console_printf("FAIL");
    switch (rc) {
    case -1: console_printf(" TI_B1_DATA_0"); break;
    case -2: console_printf(" TI_B1_DATA_1"); break;
    case -3: console_printf(" TI_B1_ADDRESS_0"); break;
    case -4: console_printf(" TI_B1_ADDRESS_1"); break;
    case -5: console_printf(" TI_B1_DATA_ARRAY"); break;
    default: break;
    }
    console_printf("\r\n");
    return 0;
}

/* read the first field of the boot data in flash, or 0 on error. */
unsigned short boot_read_bootdata(void)
{
    unsigned short v = 0;
    if (ptt_cmd_read_first_u16(&v) != 0) {
        v = 0;
        console_printf("\n\rRead of bootdata failed\n\r");
    }
    return v;
}

void boot_apply_bootdata(void)
{
    boot_set_lock_preset(boot_read_bootdata());
}

/* flush UART and download via XMODEM, reboot or enter error handler. */
void boot_xmodem_update_or_reboot(unsigned int a0, unsigned int a1)
{
    console_reset_and_flush();
    if (boot_xmodem_download(a0, a1, 0u, 0u) != 0)
        boot_countdown_reboot(5u, 3u, 0u);
    else
        thunk_wait_on_key_reset();
}

void boot_mfg_install_msg(void)
{
    wdog_disable();
    console_printf("\n\rKeypad request - installing Manufacturing Data software...\n\n\r");
    boot_xmodem_update_or_reboot(0, "Manufacturing Data");
}

void boot_check_nand(void)
{
    unsigned int *base;
    int old_irq;
    unsigned int wake;

    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    console_printf("Last boot progress: %d\r\n", ((unsigned short *)base)[7]);
    boot_set_progress(5);
    boot_keypad_init();
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[0] = thunk_boot_get_version_u32();
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[16] = pmu_cmd_get_on_key_level();
    boot_set_progress(10);
    console_printf("\r\nAvailable system memory: %d\r\n", 29692);
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[14] = (unsigned int)g_boot_svc_table;
    boot_set_progress(15);
    old_irq = TCT_Control_Interrupts(-1);
    sha256_clock_on();
    {
        unsigned int prev = mmu_map_boot_rom();
        sec_svc_call(9u, 0u, 0u);
        mmu_restore_boot_rom(prev);
    }
    TCT_Control_Interrupts(old_irq);
    boot_set_progress(20);
    console_printf("Checking for NAND: ");
    nand_print_info();
    boot_set_progress(25);
    boot_print_device_id();
    boot_set_progress(30);
    keypad_wait_release();
    if (keypad_chord_recovery() != 0) {
        boot_print_option();
        boot_enter_recovery();
    }
    if (keypad_chord_mfg_data() != 0 || mf_cmd_get_state() == 2)
        boot_mfg_install_msg();
    boot_set_progress(35);
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    keypad_copy_state((unsigned char *)base + 28);
    boot_run_mf_code();
    wake = TI_PMU_wakeupStatus();
    console_printf("Wakeup Status: %s\n\r", pmu_wakeup_source_name(wake));
    if (fastboot_header_valid() != 0 && wake == 1u) {
        console_printf("   Clearing fastboot due to HW reset!\n\r");
        fastboot_cache_clear();
    }
    boot_set_progress(40);
    boot_init_dram_table();
    boot_set_progress(45);
    boot_fastboot_resume();
    boot_set_progress(60);
    if (boot_sdram_memtest() == 0)
        boot_fatal_error("Stubbornly refusing to boot due to memory failure.", "panic.ldf");
    boot_set_progress(65);
    boot_clear_sdram((unsigned int *)0x11FDA800u, (unsigned int *)0x12000000u, 1u);
    boot_clear_sdram((unsigned int *)g_sdram_base, (unsigned int *)0x11F00000u, 8u);
    boot_set_progress(70);
    fatal_set_hook0((unsigned int)boot_kernel_error);
    boot_print_option();
    boot_apply_bootdata();
    if (keypad_chord_boot_loader() == 0) {
        console_printf("\n\rLoading from Boot Loader partition...\n\n\r");
        base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        ((unsigned short *)base)[7] = 1u;
        boot_load_and_exec_part(1, "Boot Loader", boot_print_percent);
        console_printf("\n\rError loading from Boot Loader partition, install new version.\n\r");
    }
    wdog_disable();
    console_printf("\n\rInstalling Boot Loader software...\n\n\r");
    boot_xmodem_update_or_reboot(1, "Boot Loader");
    thunk_wait_on_key_reset();
}

/* optionally start watchdog after boot timeout if CPU clock <= 60 MHz. */
void boot_maybe_start_wdog(void)
{
    struct FbCacheW {
        unsigned int pad[0x10C / 4];
        volatile unsigned int started;
    };
    struct FbCacheW *s = (struct FbCacheW *)g_fastboot_cache_loaded;

    if (s->started)
        return;
    if (clock_get_cpu() <= 0x03938700u) {
        if (TMT_Retrieve_Clock() <= 600u)
            return;
        wdog_disable();
        wdog_sp805_init(2u);
    }
    s->started = 1u;
}

void boot_print_percent(int pct)
{
    console_printf("\r%d%%", pct);
    if (pct == 100)
        console_printf("\r\n");
    boot_maybe_start_wdog();
}

/* create SYSMEM/DPRMEM pools, register in IRQ table, clear SDRAM tail. */
int sys_create_mem_pools(void *sysmem_base)
{
    int r = DMC_Create_Memory_Pool(g_sysmem_pool, "SYSMEM", sysmem_base, 29692u, 50u, 6u);

    if (r == 0)
        r = DMC_Create_Memory_Pool(g_dprmem_pool, "DPRMEM", g_sdram_pool_base, (unsigned int)g_sdram_pool_size, 50u, 6u);
    pool_table_set_default(0u, g_sysmem_pool);
    pool_table_set_default(1u, g_sysmem_pool);
    pool_table_set(3u, g_dprmem_pool);
    if (r == 0) {
        pmu_set_direct_clock_reads(1u);
        r = wdog_sp805_init(2u);
        pmu_set_direct_clock_reads(0u);
    }
    mmu_set_l1_section((unsigned int)g_sram_base, (((unsigned int)g_sram_base >> 20) << 20) | 0xC1Au);
    return r;
}
