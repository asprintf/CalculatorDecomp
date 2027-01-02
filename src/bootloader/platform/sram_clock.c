/* CFLAGS: -Os -fstack-protector */
/* Clock changes in small steps, with the SDRAM in self-refresh. This runs from SRAM, next to sleep.S. */

#include "sram_clock.h"
#include "pmu.h"
#include "timer.h"

struct VicRegs {
    unsigned int pad_00[4];
    unsigned int enable;            /* +0x10 */
    unsigned int enable_clear;      /* +0x14 */
};

struct SdramRegs {
    unsigned int pad_00;
    unsigned int command;           /* +0x04: SDRAM_*, a bit stays set until it is done */
    unsigned int pad_08[5];
    unsigned int refresh;           /* +0x1C */
    unsigned int pad_20[21];
    unsigned int read_delay;        /* +0x74 */
};

#define VIC    ((volatile struct VicRegs *)0xDC000000u)
#define SDRAM  ((volatile struct SdramRegs *)0x90120000u)

#define VIC_PMU                 0x00008000u

#define SDRAM_SELF_REFRESH      0x00000004u
#define SDRAM_LEAVE_REFRESH     0x00000008u
#define SDRAM_IN_SELF_REFRESH   0x00000400u

#define PMU_CTRL_APPLY_PLL      0x10000100u

#define OSC_HZ                  24000000u
#define TIMER_HZ_SHIFT          15          /* 32768 Hz */
#define CLOCK_STEPS             6
#define SETTLE_US               550

/* timing values for the slowest step */
#define SLOWEST_PLL             0x04030003u
#define SLOWEST_READ_DELAY      0x11u
#define SLOWEST_REFRESH         0x502u

/* CPU clock of a PLL setting in Hz, 0 if the PLL is off. */
unsigned int sram_pll_to_hz(unsigned int pll)
{
    if (!(pll & PMU_PLL_ENABLE))
        return 0;
    return OSC_HZ / PMU_PLL_DIV(pll) * PMU_PLL_MUL(pll);
}

/* 32768 Hz ticks, counting up. */
unsigned short sram_read_ticks(void)
{
    return ~TIMER2->value2;
}

void sram_delay_us(unsigned int us)
{
    unsigned short start = sram_read_ticks();
    unsigned short ticks = (us << TIMER_HZ_SHIFT) / 1000000u;

    ticks++;
    while ((unsigned short)(sram_read_ticks() - start) < ticks)
        ;
}

/* the last step that is not faster than hz. */
unsigned int sram_find_clock_step(unsigned int hz)
{
    unsigned int i;

    for (i = 0; i < CLOCK_STEPS; i++)
        if (hz < g_sram_clock_steps[i].hz)
            break;
    return i - 1;
}

int sram_clock_is_slowest(void)
{
    return PMU->pll_ctrl == SLOWEST_PLL;
}

void sram_enter_self_refresh(void)
{
    pwr_drain_wb();
    if (SDRAM->command & SDRAM_IN_SELF_REFRESH)
        return;
    SDRAM->command = SDRAM_SELF_REFRESH;
    while (SDRAM->command & SDRAM_SELF_REFRESH)
        ;
}

/* The PMU interrupt ends the wait when the new setting is in use. */
void sram_apply_pll(unsigned int pll)
{
    unsigned int enabled = VIC->enable;

    PMU->pll_ctrl = pll;
    VIC->enable_clear = 0xFFFFFFFFu;
    VIC->enable = VIC_PMU;
    PMU->ctrl = PMU_CTRL_APPLY_PLL;
    pwr_idle();
    PMU->int_status = PMU->int_status;
    VIC->enable_clear = 0xFFFFFFFFu;
    VIC->enable = enabled;
}

void sram_leave_self_refresh(void)
{
    if (SDRAM->command & SDRAM_IN_SELF_REFRESH) {
        SDRAM->command = SDRAM_LEAVE_REFRESH;
        while (SDRAM->command & SDRAM_LEAVE_REFRESH)
            ;
    }
    pwr_delay();
}

/* go from the slowest step up to pll. */
void sram_speed_up(unsigned int pll, unsigned int read_delay, unsigned int refresh)
{
    unsigned int last = sram_find_clock_step(sram_pll_to_hz(pll));
    unsigned int i;

    sram_enter_self_refresh();
    for (i = 1; i <= last; i++)
        sram_apply_pll(g_sram_clock_steps[i].pll);
    sram_apply_pll(pll);
    SDRAM->read_delay = read_delay;
    SDRAM->refresh = refresh;
    sram_delay_us(SETTLE_US);
    sram_leave_self_refresh();
}

/* go down to the slowest step. Returns the PLL setting from before. */
unsigned int sram_slow_down(void)
{
    unsigned int pll = PMU->pll_ctrl;
    unsigned int step = sram_find_clock_step(sram_pll_to_hz(pll));
    unsigned int i;

    if (pll != SLOWEST_PLL) {
        sram_enter_self_refresh();
        for (i = step; i != 0; i--)
            sram_apply_pll(g_sram_clock_steps[i].pll);
        sram_apply_pll(SLOWEST_PLL);
        SDRAM->read_delay = SLOWEST_READ_DELAY;
        SDRAM->refresh = SLOWEST_REFRESH;
        sram_delay_us(SETTLE_US);
        sram_leave_self_refresh();
    }
    return pll;
}

/* wait for an interrupt at the slowest step, then go back to the old one. */
void sram_idle_slow(void)
{
    unsigned int pll = PMU->pll_ctrl;
    unsigned int read_delay = SDRAM->read_delay;
    unsigned int step = sram_find_clock_step(sram_pll_to_hz(pll));
    unsigned int i;

    sram_enter_self_refresh();
    for (i = step; i != 0; i--)
        sram_apply_pll(g_sram_clock_steps[i].pll);
    sram_apply_pll(SLOWEST_PLL);
    pwr_idle();
    for (i = 1; i <= step; i++)
        sram_apply_pll(g_sram_clock_steps[i].pll);
    sram_apply_pll(pll);
    SDRAM->read_delay = read_delay;
    SDRAM->refresh = SLOWEST_REFRESH;
    sram_delay_us(SETTLE_US);
    sram_leave_self_refresh();
}
