/* CFLAGS: -Os -fstack-protector */
/* Aladdin PMU driver (15), the functions that were rewritten for the boot loader. */

#include "pmu.h"
#include "pmu_priv.h"
#include "pmu_reset.h"
#include "startup.h"
#include "wdog_reset.h"

const struct PmuTiming *pmu_find_timing(unsigned int freq)
{
    const struct PmuTiming *best = &g_pmu_timings[0];
    int i;

    for (i = 0; i < 5; i++) {
        if (freq < g_pmu_timings[i].max_freq)
            best = &g_pmu_timings[i];
    }
    return best;
}

const struct PmuTiming *pmu_pll_idx_to_timing(int idx)
{
    unsigned int freq;

    if (g_pmu_pll_tbl[idx].bypass)
        freq = 24000000u;
    else
        freq = g_pmu_pll_tbl[idx].mul * (24000000u / g_pmu_pll_tbl[idx].div);
    return pmu_find_timing(freq);
}

int pmu_select_pll_idx(struct PmuPriv *pmu, int idx)
{
    unsigned int pll = pmu_pack_pll_cfg(idx);
    const struct PmuTiming *timing = pmu_pll_idx_to_timing(idx);

    pmu->freq_step = idx;
    return g_sram_set_clock_ddr_refresh(timing->read_delay, pll, timing->refresh);
}

/* change the PLL multiplier by one step, or only the saved value while the clock is at its slowest. */
unsigned int pmu_step_clk_div(struct PmuPriv *pmu, int up)
{
    unsigned int cur = PMU->pll_ctrl;
    int slow = 0;
    unsigned int mul;

    if (g_sram_is_slowest()) {
        cur = pmu->saved_pll;
        slow = 1;
    }
    mul = cur >> 24;
    mul = up ? pmu_next_pll_mul(mul) : pmu_prev_pll_mul(mul);
    cur = pmu_encode_clk_freq_code((cur & 0x00FFFFFFu) | (mul << 24));
    if (slow) {
        pmu->saved_pll = cur;
    } else {
        const struct PmuTiming *timing = pmu_find_timing(pmu_calc_pll_freq(cur));
        g_sram_set_clock(cur, timing->read_delay, timing->refresh);
    }
    return cur;
}

/* move one frequency step at a time to the wanted one, or switch to step idx from step 10 and up. */
void pmu_transition_band(struct PmuPriv *pmu, int idx)
{
    unsigned int prev, next;
    int up;

    if (pmu->freq_step > 9) {
        if (pmu->freq_step != PMU_STEP_NONE)
            goto pll;
        prev = 0;
        for (;;) {
            next = pmu_step_clk_div(pmu, 1);
            if (prev == next)
                break;
            prev = next;
        }
        pmu->freq_step = 0;
    }
    up = pmu->freq_step + pmu->extra_steps > pmu->next_freq_step;
    while (pmu->freq_step + pmu->extra_steps != pmu->next_freq_step) {
        pmu_step_clk_div(pmu, up);
        if (up) {
            if (pmu->freq_step == 0)
                pmu->extra_steps--;
            else
                pmu->freq_step--;
        } else {
            if (pmu->freq_step <= 8)
                pmu->freq_step++;
            else
                pmu->extra_steps++;
        }
    }
    pmu->freq_step += pmu->extra_steps;
    pmu->extra_steps = 0;
    return;
pll:
    pmu_select_pll_idx(pmu, idx);
}

/* apply the frequency change asked for by pmu_set_mode, if there is one. */
int pmu_apply_pending_freq(struct PmuPriv *pmu)
{
    if (pmu->next_freq_step == PMU_STEP_NONE)
        return 0;
    switch (pmu->next_freq_step) {
    case 0: case 1: case 2: case 3: case 4:
    case 5: case 6: case 7: case 8: case 9:
        pmu_transition_band(pmu, pmu->next_freq_step);
        break;
    case PMU_STEP_OSC:
        pmu_select_pll_idx(pmu, PMU_STEP_OSC);
        break;
    case PMU_STEP_UP:
        if (pmu->freq_step + pmu->extra_steps != 0) {
            pmu_step_clk_div(pmu, 1);
            pmu->extra_steps--;
        }
        break;
    case PMU_STEP_DOWN:
        pmu_step_clk_div(pmu, 0);
        pmu->extra_steps++;
        break;
    }
    pmu->next_freq_step = PMU_STEP_NONE;
    return 1;
}

void pmu_restore_clocks(struct PmuPriv *pmu)
{
    if (g_sram_is_slowest()) {
        const struct PmuTiming *timing = pmu_find_timing(pmu_calc_pll_freq(pmu->saved_pll));
        g_sram_speed_up(pmu->saved_pll, timing->read_delay, timing->refresh);
    }
}

/* sleep until an interrupt: 13 idle, 14 idle at the slowest clock, 15 the same with the SDRAM in self-refresh. */
unsigned int pmu_enter_sleep_mode(struct PmuPriv *pmu, unsigned int mode)
{
    switch (mode) {
    case 13:
        g_sram_idle();
        break;
    case 14:
        if (pmu->freq_step == PMU_STEP_OSC)
            g_sram_idle();
        else if (!g_sram_is_slowest())
            g_sram_idle_slow();
        break;
    case 15:
        if (pmu->freq_step != PMU_STEP_OSC) {
            if (!g_sram_is_slowest())
                g_sram_idle_slow();
        } else {
            g_sram_idle_ddr_refresh();
        }
        break;
    default:
        return pmu->freq_step;
    }
    return mode;
}

/* ask for a frequency step (applied later), or run the SRAM code for modes 16 (power off) to 18. */
void pmu_set_mode(struct PmuPriv *pmu, unsigned char mode)
{
    switch (mode) {
    case 16:
        g_sram_power_off();
        break;
    case 17:
        g_sram_suspend();
        break;
    case 18:
        g_sram_loop_forever();
        break;
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
    case 7: case 8: case 9: case PMU_STEP_OSC: case PMU_STEP_UP: case PMU_STEP_DOWN:
        pmu->next_freq_step = mode;
        break;
    }
}

void pmu_hw_reset(void)
{
    wdog_reset();
}

