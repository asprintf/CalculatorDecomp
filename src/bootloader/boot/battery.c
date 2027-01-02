/* CFLAGS: -Os -fstack-protector */
/* Power off. */

#include "battery.h"
#include "board.h"
#include "boot.h"
#include "device_tag.h"
#include "gpio.h"
#include "idle.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "uart.h"
#include "vic.h"

/* turn the device off: wait for the ON key to be released, allow the ON key and USB power to wake it, then
   deep sleep. */
void boot_power_off(void)
{
    console_printf("Turning device off\n\r");
    boot_power_off_hook();
    on_key_wait_release();
    pmu_cmd_wakeup_enable(15u);
    if (device_tag_is_1()) {
        pmu_cmd_wakeup_enable(6u);
    } else {
        gpio_set_direction(28, 1);
        pmu_cmd_wakeup_enable(17u);
    }
    TCT_Control_Interrupts((unsigned int)-1);
    drv_broadcast_suspend();
    vic_clear_all_irqs();
    vic_select_irq(16);
    vic_enable_irq(16);
    pmu_enter_mode_16();
}
