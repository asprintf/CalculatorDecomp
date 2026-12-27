/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern unsigned char g_var_ec1c;
extern unsigned long long g_stat_ec30;
extern unsigned long long g_stat_ec38;
extern unsigned long long g_stat_ec40;

/* 0x000060A8: compute PLL frequency code from table at 0x205CC+0x48. */
unsigned int pmu_pll_idx_to_code(int idx)
{
    const unsigned char *e = (const unsigned char *)g_pmu_freq_tbl + idx * 20;
    unsigned int bypass = *(const unsigned int *)(e + 0x58);
    if (bypass)
        return pmu_freq_to_code(0x016E3600u);
    {
        unsigned int div = *(const unsigned int *)(e + 0x50);
        unsigned int mul = *(const unsigned int *)(e + 0x4C);
        return pmu_freq_to_code(mul * (0x016E3600u / div));
    }
}


/* 0x00006954: toggle PMU rail state byte and invoke c00/3000 helper. */
void pmu_set_rail_state(unsigned char *obj, unsigned int rail, unsigned int state)
{
    if (rail > 1u)
        return;
    if (state > 2u)
        return;
    obj[rail + 0x56] = (unsigned char)state;
    if (state == 0) {
        if (rail != 1u)
            pmu_wait_c00_68f4();
        else
            pmu_wait_3000_6924();
    } else {
        if (rail != 1u)
            pmu_setup_8_c00();
        else
            pmu_setup_8_3000();
    }
}


/* 0x00006358 */
int pmu_check_flags_56_57(const unsigned char *p)
{
    if (p[0x56] && p[0x57])
        return 0;
    return stub_zero_ded0() != 0 ? 2 : 1;
}


/* 0x0000685C */
void pmu_check_clk_685c(unsigned int ctx)
{
    if (g_pmu.clk_trig == 0x04030003u)
        pmu_step_freq_up(ctx);
}


/* 0x000068F4 */
unsigned int pmu_wait_c00_68f4(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01000C00u);
    return poll_until_timeout((volatile unsigned int *)0x00005F68u, 0, 163);
}


/* 0x00006924 */
unsigned int pmu_wait_3000_6924(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01003000u);
    return poll_until_timeout((volatile unsigned int *)0x00005F88u, 0, 163);
}


/* 0x00006994 */
void pmu_pair_6954(unsigned int a)
{
    pmu_set_rail_state(a, 0, 2);
    pmu_set_rail_state(a, 1, 2);
}


/* 0x00007018 */
unsigned int clk_get_3(void) { return pmu_get_clock_freq(3); }


/* 0x00007020 */
unsigned int clk_get_2(void) { return pmu_get_clock_freq(2); }


/* 0x00007028 */
unsigned int clk_get_1(void) { return pmu_get_clock_freq(1); }


/* 0x00012F20: measure GPIO/drv15 transition timing into 64-bit counters ec30/ec38/ec40. */
void pmu_idle_measure_cb(void)
{
    static const unsigned char lut[2] = { 11u, 10u };
    unsigned int saved = rtos_control_interrupts((unsigned int)-1);
    unsigned int d = Drv_Query_Max_Cmd67();

    if (d == 2u || drv15_get_u32_402() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int t0, t1, res;

        gpio_pin28_clr();
        mode = g_var_ec1c;
        if (mode != 0u) {
            if (mode == 1u) {
                code = 9u;
            } else {
                if (d == 0u && mode == 2u)
                    d = 1u;
                if (d <= 1u)
                    code = lut[d];
                else
                    code = 9u;
            }
            t0 = timer2_read_inv16_thunk();
            gpio_pin27_set();
            res = drv15_xfer_u8_403((unsigned char)code);
            gpio_pin27_clr();
            t1 = timer2_read_inv16_thunk();
            switch (res) {
            case 9u:  g_stat_ec30 += (t1 - t0) & 0xFFFFu; break;
            case 10u: g_stat_ec38 += (t1 - t0) & 0xFFFFu; break;
            case 11u: g_stat_ec40 += (t1 - t0) & 0xFFFFu; break;
            default: break;
            }
        }
    }
    rtos_control_interrupts(saved);
}


/* 0x0000654C: PMU mode dispatch. */
void pmu_mode_654c(unsigned char *obj, unsigned char mode)
{
    switch (mode) {
    case 12:
        sram_veneer_1fc40();
        break;
    case 13:
        sram_veneer_1fc68();
        break;
    case 0: case 1: case 2: case 3: case 4:
    case 5: case 6: case 7: case 8:
        obj[0x55] = mode;
        nu_sleep_task(10);
        break;
    }
}

