/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* SP805 watchdog. */

#include "watchdog.h"
#include "irq_table.h"
#include "pmu_client.h"

extern unsigned int g_wdog_state[];
extern unsigned int g_var_8390;

/* unlock, clear, disable, and clock-gate SP805 watchdog timer. */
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

/* initialize SP805 watchdog timer (0x90060000) and IRQ handlers. */
int wdog_sp805_init(unsigned char flag)
{
    volatile unsigned int *wdog = (volatile unsigned int *)0x90060000u;

    g_wdog_state[0] = irq_table_get_handler(7u, 0u);
    g_wdog_state[1] = irq_table_get_handler(8u, 1u);
    ((unsigned char *)g_wdog_state)[8] = flag;
    if (g_wdog_state[3] != 0u) {
        g_var_8390 = 0u;
        ((unsigned char *)g_wdog_state)[8] = 0u;
    }
    if (!g_wdog_state[0])
        return -11;
    drv15_set_u32_3ea(13u);
    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0] = drv15_get_3fb_dispatch() << 2;
    wdog[2] = g_var_8390;
    wdog[0xC00 / 4] = 0u;
    return 0;
}
