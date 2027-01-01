/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* SP805 watchdog. */

#include "watchdog.h"
#include "pool_table.h"
#include "pmu_client.h"

extern unsigned int g_wdog_state[];
extern unsigned int g_wdog_ctrl;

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
    pmu_cmd_periph_off(13u);
    return 0;
}

/* set up the watchdog with a timeout of four seconds of the AHB clock, and look up its memory pools. */
int wdog_sp805_init(unsigned char flag)
{
    volatile unsigned int *wdog = (volatile unsigned int *)0x90060000u;

    g_wdog_state[0] = pool_table_get(7u, 0u);
    g_wdog_state[1] = pool_table_get(8u, 1u);
    ((unsigned char *)g_wdog_state)[8] = flag;
    if (g_wdog_state[3] != 0u) {
        g_wdog_ctrl = 0u;
        ((unsigned char *)g_wdog_state)[8] = 0u;
    }
    if (!g_wdog_state[0])
        return -11;
    pmu_cmd_periph_on(13u);
    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0] = clock_get_ahb() << 2;
    wdog[2] = g_wdog_ctrl;
    wdog[0xC00 / 4] = 0u;
    return 0;
}
