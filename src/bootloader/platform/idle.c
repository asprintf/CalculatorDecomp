/* CFLAGS: -Os -fstack-protector */
/* Sleep while no task runs. */

#include "idle.h"
#include "board.h"
#include "drv.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "timer.h"

extern unsigned char g_idle_sleep_mode;
extern const unsigned char g_idle_sleep_modes[2];
extern unsigned long long g_idle_ticks_mode13, g_idle_ticks_mode14, g_idle_ticks_mode15;

/* idle task hook: sleep as deep as the drivers allow and add up the time spent in each mode. */
void idle_enter_cb(void)
{
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
    unsigned int busy = Drv_Query_Max_Busy();

    if (busy == 2u || pmu_cmd_apply_pending_freq() == 0u) {
        unsigned char mode = g_idle_sleep_mode;

        if (mode != 0u) {
            unsigned int code, start, now, res;

            if (mode == 1u) {
                code = 13u;
            } else {
                if (busy == 0u && mode == 2u)
                    busy = 1u;
                if (busy <= 1u)
                    code = g_idle_sleep_modes[busy];
                else
                    code = 13u;
            }
            start = timer2_read_inv16_thunk();
            res = pmu_cmd_enter_sleep((unsigned char)code);
            now = timer2_read_inv16_thunk();
            switch (res) {
            case 13u: g_idle_ticks_mode13 += (now - start) & 0xFFFFu; break;
            case 14u: g_idle_ticks_mode14 += (now - start) & 0xFFFFu; break;
            case 15u: g_idle_ticks_mode15 += (now - start) & 0xFFFFu; break;
            }
        }
    }
    TCT_Control_Interrupts(saved);
}

void idle_exit_cb(void)
{
    if (g_idle_sleep_mode)
        pmu_cmd_restore_clocks();
}

/* power off. */
void pmu_enter_mode_16(void)
{
    pmu_cmd_set_mode(16);
}
