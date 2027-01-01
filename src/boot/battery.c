/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Battery checks and power off. */

#include "battery.h"
#include "board.h"
#include "boot.h"
#include "device_id.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "sys_stubs.h"
#include "timer.h"
#include "uart.h"
#include "vic.h"

/* empty no-op callback. */
void nop_f120(void) {}

/* zero 160-byte BitAcc state and set output pointer field at +0x88. */
void zero_160_set_88(unsigned int *p, unsigned int val)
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
    return stub_zero_de80(3) <= 0xBB7;
}

int batt_is_ok(void)
{
    return stub_zero_de80(3) > 0xBB8;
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

/* shut down peripherals, configure wake IRQ 16, and trigger power-off. */
void boot_power_off(void)
{
    console_printf("Turning device off\n\r");
    boot_d3d8();
    on_key_wait_release();
    pmu_cmd_wakeup_enable(15u);
    pmu_cmd_wakeup_enable(6u);
    TCT_Control_Interrupts((unsigned int)-1);
    drv_broadcast_suspend();
    vic_clear_all_irqs();
    vic_select_irq(16);
    vic_enable_irq(16);
    gpio_pin28_reset_12();
}
