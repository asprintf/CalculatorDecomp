/* CFLAGS: -Os -fstack-protector */
/* Battery checks and power off. */

#include "battery.h"
#include "board.h"
#include "boot.h"
#include "device_id.h"
#include "gpio.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "sys_stubs.h"
#include "timer.h"
#include "uart.h"
#include "vic.h"

/* called after the last byte of an image; does nothing in this build. */
void decomp_finish(void) {}

/* clear a DecompState (decompress.c) and set its output pointer. */
void decomp_init(unsigned int *p, unsigned int val)
{
    memset(p, 0, 160);
    p[0x88 / 4] = val;
}

/* format and print device ID string. */
void boot_print_device_id(void)
{
    char buf[53];

    device_id_format(buf, 53u);
    console_printf("Device ID: %s\n", buf);
}

int batt_is_low(void)
{
    return adc_read(3) <= 0xBB7;
}

int batt_is_ok(void)
{
    return adc_read(3) > 0xBB8;
}

/* block until battery level is OK. */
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

int on_key_is_pressed(void)
{
    return pmu_cmd_get_on_key_level() == 0;
}

void on_key_wait_release(void)
{
    int i = 0;

    while (on_key_is_pressed()) {
        delay_ms_thunk(10);
        i++;
        if (i == 200)
            break;
    }
}

/* turn the device off: wait for the ON key to be released, allow the ON key and USB power to wake it, then
   deep sleep. */
void boot_power_off(void)
{
    console_printf("Turning device off\n\r");
    boot_power_off_hook();
    on_key_wait_release();
    pmu_cmd_wakeup_enable(15u);
#ifdef BOOTLOADER
    if (device_tag_is_1()) {
        pmu_cmd_wakeup_enable(6u);
    } else {
        gpio_set_direction(28, 1);
        pmu_cmd_wakeup_enable(17u);
    }
#else
    pmu_cmd_wakeup_enable(6u);
#endif
    TCT_Control_Interrupts((unsigned int)-1);
    drv_broadcast_suspend();
    vic_clear_all_irqs();
    vic_select_irq(16);
    vic_enable_irq(16);
    board_power_off();
}
