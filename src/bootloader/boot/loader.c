/* CFLAGS: -Os -fstack-protector */
/* Boot loader: start-up, hooks for the shared boot code, and the choice of what to start. */

#include "loader.h"
#include "animation.h"
#include "auth_tables.h"
#include "battery.h"
#include "block_pool.h"
#include "boot.h"
#include "boot_image.h"
#include "boot_info.h"
#include "boot_monitor.h"
#include "charger.h"
#include "dev_unit.h"
#include "display.h"
#include "fatal_err.h"
#include "filesystem.h"
#include "image_show.h"
#include "keypad.h"
#include "keypad_irq.h"
#include "menu.h"
#include "mmu.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "os_data.h"
#include "pool_table.h"
#include "posix.h"
#include "power_wait.h"
#include "sdram.h"
#include "screen.h"
#include "serial_client.h"
#include "startup.h"
#include "uart.h"
#include "xmodem.h"

#define MB   0x100000

void boot_progress_nop(unsigned short percent)
{
    (void)percent;
}

int boot_return_0(void)
{
    return 0;
}

void boot_before_reboot_hook(void) {}

/* constructor: clear the boot info block, but keep why the last reboot was asked for. */
void boot_info_init(void)
{
    int mode = boot_info_get_last_mode();

    boot_info_reset();
    BOOT_INFO->reboot_mode = mode;
}

void boot_wait_and_reboot(void)
{
    TCC_Task_Sleep(3000);
    boot_reboot_or_poweroff(1, 1);
}

void boot_power_off_hook(void)
{
    display_cmd_off();
}

void boot_fatal_error_hook(const char *file)
{
    image_show(file);
}

void boot_stop_animation(void)
{
    anim_stop(&g_boot_animation);
    g_boot_state.animating = 0;
    BOOT_INFO->anim_frame = anim_get_frame(&g_boot_animation);
}

void boot_leave_hook(void)
{
    boot_stop_animation();
}

void boot_start_animation(void)
{
    anim_start(&g_boot_animation);
    g_boot_state.animating = 1;
}

void boot_set_progress(int val)
{
    BOOT_INFO->progress = val + 1500;
    if (g_boot_state.print_progress)
        console_printf("%d", BOOT_INFO->progress);
}

/* start the main thread. */
void boot_check_nand(void)
{
    pthread_attr_t attr;
    struct sched_param param;
    int rc;

    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 0xFE00);
    pthread_attr_setstackaddr(&attr, g_mmu_va_18000000);
    pthread_attr_setinheritsched(&attr, 0);
    param.sched_priority = 205;
    pthread_attr_setschedparam(&attr, &param);
    boot_set_progress(12);
    rc = pthread_create(&g_main_thread, &attr, boot_main_task, 0);
    if (rc != 0)
        fatal_error_handler(rc);
}

/* use the developer key if flash holds a certificate for this calculator. */
void boot_check_dev_cert(void)
{
    if (boot_info_is_dev_boot_unit())
        return;
    if (!dev_cert_matches_device())
        return;
    BOOT_INFO->has_dev_cert = 1;
    auth_use_dev_cert_key();
    if (auth_is_dev_boot_unit())
        auth_set_dev_mode();
}

void boot_show_dev_mode(void)
{
    if (auth_is_dev_boot_unit()) {
        image_show("devboot.ldf");
        console_printf("Configuring as a developer boot unit.\r\n");
    } else if (auth_is_dev_unit()) {
        image_show("devcert.ldf");
        console_printf("Configuring as a developer unit.\r\n");
    }
}

void *boot_main_task(void *arg)
{
    (void)arg;
    boot_read_wakeup();
    BOOT_INFO->loader_version = thunk_boot_get_version_u32();
    console_set_port((unsigned char)os_data_cmd_get_console_port());
    boot_set_progress(25);
    nand_print_info();
    boot_set_progress(27);
    boot_print_device_id();
    keypad_init();
    thunk_charger_init();
    boot_mon_start();
    boot_set_progress(29);
    if (filesystem_init(0) == 0)
        uprintf("Initialization of File System is a success.\n");
    else
        console_puts("Initialization of File System failed.\n");
    boot_set_progress(31);
    console_printf("\n\n\rInitializing graphics subsystem.\r\n");
    graphics_init();
    boot_wait_for_power();
    screen_clear_hide_cursor();
    image_show_background();
    boot_start_animation();
    display_cmd_on();
    boot_set_progress(32);
    fatal_set_hook0(boot_kernel_error);
    boot_set_progress(35);
    boot_check_dev_cert();
    boot_show_dev_mode();
    if (!keypad_chord_doc_enter_ee()) {
        switch (boot_choose_part()) {
        case BOOT_PART_OS:
            BOOT_INFO->flags &= ~1u;
            boot_load_and_exec_part(BOOT_PART_OS, "OS Loader", boot_progress_nop);
            os_data_cmd_set_boot_option(BOOT_OPTION_INSTALLER);
            BOOT_INFO->flags |= 1u;
            boot_reboot_or_poweroff(2, 0);
            break;
        case BOOT_PART_DIAGS:
            boot_load_and_exec_part(BOOT_PART_DIAGS, "DIAGS", boot_progress_nop);
            break;
        case BOOT_PART_INSTALLER:
            boot_load_and_exec_part(BOOT_PART_INSTALLER, "Installer", boot_progress_nop);
            boot_load_and_exec_part(BOOT_PART_INSTALLER_2, "Other Installer", boot_progress_nop);
            break;
        case BOOT_PART_INSTALLER_2:
            boot_load_and_exec_part(BOOT_PART_INSTALLER_2, "Other Installer", boot_progress_nop);
            boot_load_and_exec_part(BOOT_PART_INSTALLER, "Installer", boot_progress_nop);
            break;
        }
    }
    boot_stop_animation();
    boot_show_menu();
    boot_reboot_or_poweroff(3, 1);
    return 0;
}

/* three pools: general memory, uncached memory, and 128 byte blocks for the file systems. */
int sys_create_mem_pools(void *sysmem_base)
{
    void *blocks;
    unsigned int size;
    int rc;

    mmu_init_sdram_tables();
    boot_set_progress(10);
    size = g_sdram_base - (unsigned char *)sysmem_base + sdram_top_region_2();
    rc = DMC_Create_Memory_Pool(&g_sysmem_pool, "SYSMEM", sysmem_base, size, 1, 6);
    if (rc != 0)
        fatal_error_handler(rc);
    rc = DMC_Create_Memory_Pool(g_nocache_pool, "NOCACHE", (void *)sdram_top_region_1(), MB, 50, 6);
    if (rc != 0)
        fatal_error_handler(rc);
    rc = DMC_Allocate_Memory(&g_sysmem_pool, &blocks, MB, 0);
    if (rc != 0)
        fatal_error_handler(rc);
    rc = DMC_Create_Block_Pool(g_fbsys_pool, "FBSSYSM", blocks, MB, 128, 6);
    if (rc != 0)
        fatal_error_handler(rc);
    pool_table_set_default(0, &g_sysmem_pool);
    pool_table_set_default(1, g_nocache_pool);
    pool_table_set(1, &g_sysmem_pool);
    pool_table_set(2, g_nocache_pool);
    BOOT_INFO->load_addr = 0x11200000;
    BOOT_INFO->sysmem_end = (unsigned int)((unsigned char *)sysmem_base + size);
    g_sysmem_base = sysmem_base;
    boot_set_progress(11);
    rc = posix_init();
    if (rc != 0)
        fatal_error_handler(rc);
    return rc;
}
