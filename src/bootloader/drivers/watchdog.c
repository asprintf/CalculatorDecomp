/* CFLAGS: -Os -fstack-protector */
/* Reset by watchdog. */

#include "watchdog.h"
#include "wdog_reset.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "uart.h"

void wdog_reset(void)
{
    wdog_disable();
    pmu_cmd_periph_on(13);
    WDOG->lock = WDOG_UNLOCK;
    WDOG->control = 0;
    WDOG->load = 3;
    WDOG->int_clear = 1;
    WDOG->control |= 3;
    for (;;) {
        console_printf(".");
        TCC_Task_Sleep(10);
    }
}
