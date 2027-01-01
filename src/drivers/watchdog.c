/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* SP805 watchdog. */

#include "watchdog.h"
#include "pool_table.h"
#include "pmu_client.h"

/* Registers of the ARM SP805. */
struct WdogRegs {
    unsigned int load;              /* +0x00 */
    unsigned int value;             /* +0x04 */
    unsigned int control;           /* +0x08 */
    unsigned int int_clear;         /* +0x0C */
    unsigned int pad_10[764];
    unsigned int lock;              /* +0xC00: WDOG_UNLOCK allows writes, anything else forbids them */
};

#define WDOG ((volatile struct WdogRegs *)0x90060000u)

#define WDOG_UNLOCK  0x1ACCE551u

struct WdogState {
    void *pools[2];
    unsigned char flag;             /* argument of wdog_sp805_init */
    unsigned int keep_off;          /* not 0: wdog_sp805_init leaves the watchdog stopped */
};

extern struct WdogState g_wdog_state;
extern unsigned int g_wdog_ctrl;

/* unlock, clear, disable, and clock-gate SP805 watchdog timer. */
int wdog_disable(void)
{
    WDOG->lock = WDOG_UNLOCK;
    WDOG->int_clear = 1u;
    WDOG->lock = 0u;
    WDOG->lock = WDOG_UNLOCK;
    WDOG->control = 0u;
    WDOG->lock = 0u;
    pmu_cmd_periph_off(13u);
    return 0;
}

/* set up the watchdog with a timeout of four seconds of the AHB clock, and look up its memory pools. */
int wdog_sp805_init(unsigned char flag)
{
    g_wdog_state.pools[0] = pool_table_get(7u, 0u);
    g_wdog_state.pools[1] = pool_table_get(8u, 1u);
    g_wdog_state.flag = flag;
    if (g_wdog_state.keep_off != 0u) {
        g_wdog_ctrl = 0u;
        g_wdog_state.flag = 0u;
    }
    if (!g_wdog_state.pools[0])
        return -11;
    pmu_cmd_periph_on(13u);
    WDOG->lock = WDOG_UNLOCK;
    WDOG->load = clock_get_ahb() << 2;
    WDOG->control = g_wdog_ctrl;
    WDOG->lock = 0u;
    return 0;
}
