/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Main boot flow: reboot, recovery, resume from an image in RAM, option keys, NAND check, memory pools. */

#include "boot.h"
#include "battery.h"
#include "board.h"
#include "boot_image.h"
#include "boot_info.h"
#include "crc32.h"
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
#include "timer.h"
#include "update.h"
#include "vic.h"
#include "watchdog.h"
#include "xmodem.h"

/* A piece of the image left in RAM. */
struct FastbootSegment {
    const unsigned char *start;
    const unsigned char *end;
    unsigned int crc_seed;
    unsigned int crc;
};

/* Header at the start of Fastboot RAM, 256 bytes. */
struct FastbootHeader {
    unsigned int magic;                     /* +0x00: FASTBOOT_MAGIC */
    unsigned int version;                   /* +0x04: 1 */
    void (*resume)(void);                   /* +0x08 */
    unsigned int pad_0c[3];
    unsigned int segment_count;             /* +0x18: one more than the segments listed */
    unsigned int pad_1c[2];
    unsigned int crc_seed;                  /* +0x24 */
    unsigned int crc;                       /* +0x28: of these 256 bytes, with this field as 0 */
    struct FastbootSegment segments[13];    /* +0x2C */
    unsigned int pad_fc;
};

#define FASTBOOT_MAGIC  0xB1A7E3B1u

extern unsigned int g_fastboot_ram[];
extern unsigned char g_boot_svc_table[]; /* linker constant: the address of svc_dispatch_table (early_boot.S), which
   later boot stages call through the boot info block */
extern unsigned char g_dprmem_pool[];
extern unsigned char g_sram_base[];
extern unsigned char g_sdram_pool_base[];
extern unsigned char g_sdram_pool_size[];

/* Copy of the header in Fastboot RAM, and the result of checking it. */
unsigned int g_fastboot_cache_loaded = 0;
struct FastbootHeader g_fastboot_cache = { 0 };
unsigned int g_fastboot_checked = 0;
unsigned int g_fastboot_valid = 0;
unsigned int g_boot_wdog_checked = 0;

/* copy the header out of Fastboot RAM the first time it is needed. */
struct FastbootHeader *fastboot_cache_get(void)
{
    int i;

    if (!g_fastboot_cache_loaded) {
        for (i = 0; i < 64; i++)
            ((unsigned int *)&g_fastboot_cache)[i] = g_fastboot_ram[i];
        g_fastboot_cache_loaded = 1;
    }
    return &g_fastboot_cache;
}

/* clear the header in Fastboot RAM and forget the cached result. */
void fastboot_cache_clear(void)
{
    int i;

    g_fastboot_checked = 0;
    g_fastboot_valid = 0;
    for (i = 0; i < 64; i++)
        g_fastboot_ram[i] = 0;
}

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
    BOOT_INFO->progress = (unsigned short)(val + 1000);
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

/* return 1 if the header is valid. It is checked once, and its version is cleared so that it is used only once. */
unsigned int fastboot_header_valid(void)
{
    struct FastbootHeader *hdr = fastboot_cache_get();

    if (!g_fastboot_checked) {
        if (hdr->version == 1u && hdr->magic == FASTBOOT_MAGIC) {
            unsigned int expect = hdr->crc;
            unsigned int seed = hdr->crc_seed;
            unsigned int got;

            hdr->crc = 0u;
            got = crc32_buf_strided((const unsigned char *)hdr, sizeof(*hdr), seed);
            g_fastboot_ram[1] = 0u;
            if (got == expect)
                g_fastboot_valid = 1u;
        }
        g_fastboot_checked = 1u;
    }
    return g_fastboot_valid;
}

/* check the CRC of every segment; *bad_segment gets the number of the first wrong one, from 1. */
int fastboot_verify_segments_crc(unsigned int *bad_segment)
{
    const struct FastbootHeader *hdr = fastboot_cache_get();
    unsigned int i;

    for (i = 1u; i < hdr->segment_count; i++) {
        const struct FastbootSegment *seg = &hdr->segments[i - 1u];
        unsigned int crc = crc32_buf_strided(seg->start, seg->end - seg->start, seg->crc_seed);

        if (crc != seg->crc) {
            if (bad_segment)
                *bad_segment = i;
            return 0;
        }
    }
    return 1;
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

/* if an intact image was left in RAM, jump to its resume function. Otherwise clear its header. */
void boot_fastboot_resume(void)
{
    struct FastbootHeader *hdr = fastboot_cache_get();
    unsigned int bad_segment = 0;

    if (!fastboot_header_valid())
        return;
    if (fastboot_verify_segments_crc(&bad_segment)) {
        if (hdr->resume) {
            console_printf("Fastboot resuming\r\n");
            wdog_disable();
            vic_clear_all_irqs();
            TIMER2->int_clear1 = 1u;
            hdr->resume();
        } else {
            console_printf("No resume function, revert to normal boot\r\n");
            fastboot_cache_clear();
        }
    } else {
        console_printf("CRC mismatch for block: %d ...Going for normal boot\r\n", bad_segment);
        fastboot_cache_clear();
    }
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
    int old_irq;
    unsigned int wake;

    console_printf("Last boot progress: %d\r\n", BOOT_INFO->progress);
    boot_set_progress(5);
    boot_keypad_init();
    BOOT_INFO->version = thunk_boot_get_version_u32();
    BOOT_INFO->on_key_level = pmu_cmd_get_on_key_level();
    boot_set_progress(10);
    console_printf("\r\nAvailable system memory: %d\r\n", 29692);
    BOOT_INFO->svc_table = (unsigned int)g_boot_svc_table;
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
    keypad_copy_state(BOOT_INFO->keys);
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
        BOOT_INFO->progress = 1u;
        boot_load_and_exec_part(1, "Boot Loader", boot_print_percent);
        console_printf("\n\rError loading from Boot Loader partition, install new version.\n\r");
    }
    wdog_disable();
    console_printf("\n\rInstalling Boot Loader software...\n\n\r");
    boot_xmodem_update_or_reboot(1, "Boot Loader");
    thunk_wait_on_key_reset();
}

/* start the watchdog if the CPU runs at 60 MHz or less and booting takes longer than 600 ticks. */
void boot_maybe_start_wdog(void)
{
    if (!g_boot_wdog_checked) {
        if (clock_get_cpu() > 60000000u) {
            g_boot_wdog_checked = 1u;
        } else if (TMT_Retrieve_Clock() > 600u) {
            wdog_disable();
            wdog_sp805_init(2u);
            g_boot_wdog_checked = 1u;
        }
    }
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
    int r = DMC_Create_Memory_Pool(&g_sysmem_pool, "SYSMEM", sysmem_base, 29692u, 50u, 6u);

    if (r == 0)
        r = DMC_Create_Memory_Pool(g_dprmem_pool, "DPRMEM", g_sdram_pool_base, (unsigned int)g_sdram_pool_size, 50u, 6u);
    pool_table_set_default(0u, (unsigned int)&g_sysmem_pool);
    pool_table_set_default(1u, (unsigned int)&g_sysmem_pool);
    pool_table_set(3u, g_dprmem_pool);
    if (r == 0) {
        pmu_set_direct_clock_reads(1u);
        r = wdog_sp805_init(2u);
        pmu_set_direct_clock_reads(0u);
    }
    mmu_set_l1_section((unsigned int)g_sram_base, (((unsigned int)g_sram_base >> 20) << 20) | 0xC1Au);
    return r;
}
