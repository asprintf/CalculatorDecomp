/* CFLAGS: -Os -fstack-protector */
/* Aladdin PMU driver (15), the parts that the boot loader has a newer version of. */

#include "pmu.h"
#include "pmu_priv.h"
#include "pmu_reset.h"
#include "board.h"
#include "drv.h"
#include "startup.h"
#include "sys_stubs.h"
#include "timer.h"
#include "usb_state.h"
#include "vic.h"
#include "wdog_reset.h"

extern unsigned char g_sleep_code[], g_sleep_code_end[];

unsigned char pmu_get_rail_state(struct PmuPriv *pmu, int idx)
{
    return pmu->rail_state[idx];
}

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

/* value for PMU->pll_ctrl. */
unsigned int pmu_pack_pll_cfg(int idx)
{
    return (g_pmu_pll_tbl[idx].enable & 1u) | (g_pmu_pll_tbl[idx].mul << 24) | 0x20300u | ((g_pmu_pll_tbl[idx].bypass & 1u) << 4);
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

int pmu_get_busy_level(struct PmuPriv *pmu)
{
    if (pmu->rail_state[0] && pmu->rail_state[1])
        return 0;
    return usb_is_active() ? 2 : 1;
}

/* stop source idx from waking the calculator up. */
void pmu_wakeup_disable(struct PmuPriv *pmu, int idx)
{
    unsigned int v = (pmu->wakeup_enable & ~(1u << pmu->wakeup_bits[idx])) & 0xFFFF0000u;

    pmu->wakeup_enable = v;
    PMU->wakeup_enable = v;
    PMU->reg_c4 = pmu->wakeup_enable_c4;
    switch (idx) {
    case 6:
        mmio_bic_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE0);
        break;
    case 7:
        mmio_bic_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE1);
        break;
    }
}

/* let source idx wake the calculator up. The two USB sources (6 and 7) need an extra bit. */
void pmu_wakeup_enable(struct PmuPriv *pmu, int idx)
{
    unsigned int v = (pmu->wakeup_enable | (1u << pmu->wakeup_bits[idx])) & 0xFFFF0000u;

    pmu->wakeup_enable = v;
    PMU->wakeup_enable = v;
    PMU->reg_c4 = pmu->wakeup_enable_c4;
    PMU->reg_814 |= 1u;
    switch (idx) {
    case 6:
        mmio_orr_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE0);
        break;
    case 7:
        mmio_orr_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE1);
        break;
    }
}

/* switch rail 0 or 1 on (state 0) or off (1 or 2). */
void pmu_set_rail_state(struct PmuPriv *pmu, unsigned int rail, unsigned int state)
{
    if (rail > 1u)
        return;
    if (state > 2u)
        return;
    pmu->rail_state[rail] = (unsigned char)state;
    if (state == 0) {
        if (rail != 1u)
            pmu_rail0_on();
        else
            pmu_rail1_on();
    } else {
        if (rail != 1u)
            pmu_rail0_off();
        else
            pmu_rail1_off();
    }
}

void pmu_hw_reset(void)
{
    wdog_reset();
}

void pmu_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    int cmd = (int)req->cmd;
    struct Driver *drv = (struct Driver *)nu->info;
    struct PmuPriv *pmu = (struct PmuPriv *)drv->priv;

    req->status = 0;
    switch (cmd) {
    case 1:
        pmu->freq_step = (PMU->pll_ctrl & PMU_PLL_BYPASS) ? PMU_STEP_OSC : PMU_STEP_NONE;
        pmu->next_freq_step = PMU_STEP_NONE;
        pmu_install_sleep_code(g_sleep_code, g_sleep_code_end);
        pmu_set_rail_state(pmu, 0u, 2u);
        pmu_set_rail_state(pmu, 1u, 2u);
        rtos_set_idle_cb(idle_enter_cb);
        rtos_set_switch_cb(idle_exit_cb);
        PMU->reg_820 |= 0x100u;
        PMU->reg_828 |= 0x100u;
        pmu_prepare_sleep();
        PMU->reg_83c = (PMU->reg_83c & 0xF0FFFFFFu) | 0x04000000u;
        PMU->reg_83c = (PMU->reg_83c & 0x0FFFFFFFu) | 0x40000000u;
        PMU->reg_840 = (PMU->reg_840 & 0xFFFFFFF0u) | 0x00000004u;
        PMU->reg_840 = (PMU->reg_840 & 0xFFFFFF0Fu) | 0x00000040u;
        PMU->reg_840 = (PMU->reg_840 & 0xFFFFF0FFu) | 0x00000400u;
        PMU->reg_840 = (PMU->reg_840 & 0xFFFF0FFFu) | 0x00004000u;
        PMU->reg_840 = (PMU->reg_840 & 0xFFF0FFFFu) | 0x00040000u;
        PMU->reg_840 = (PMU->reg_840 & 0xFF0FFFFFu) | 0x00400000u;
        PMU->reg_840 = (PMU->reg_840 & 0xF0FFFFFFu) | 0x04000000u;
        PMU->reg_840 = (PMU->reg_840 & 0x0FFFFFFFu) | 0x40000000u;
        break;
    case 7:
        break;
    case 100:
        vic_save_state();
        pmu->saved_int_enable = vic_get_intenable();
        vic_clear_all_irqs();
        pmu_clear_804_bit8();
        vic_select_irq(16);
        vic_enable_irq(16);
        break;
    case 101:
        PMU->reg_820 |= 0x100u;
        PMU->reg_828 |= 0x100u;
        vic_restore_state();
        vic_disable_irq(16);
        vic_set_intenable(pmu->saved_int_enable);
        break;
    case 102:
        pmu_clear_804_bit8();
        vic_enable_irq(16);
        break;
    case 103:
        TCT_Protect(drv->lock);
        req->arg0 = (unsigned int)pmu_get_busy_level(pmu);
        TCT_Unprotect();
        break;
    case 1001:
        pmu_periph_off(pmu, (unsigned char)req->arg0);
        break;
    case 1002:
        pmu_periph_on(pmu, (unsigned char)req->arg0);
        break;
    case 1003:
        req->arg0 = pmu_periph_is_off(pmu, (unsigned char)req->arg0);
        break;
    case 1004:
        pmu_rails_off(pmu);
        break;
    case 1005:
        pmu_wakeup_enable(pmu, (unsigned char)req->arg0);
        break;
    case 1006:
        pmu_wakeup_disable(pmu, (unsigned char)req->arg0);
        break;
    case 1007:
        req->arg0 = pmu_find_wakeup_source(pmu);
        break;
    case 1008:
        pmu_wakeup_ack(pmu, (unsigned char)req->arg0);
        break;
    case 1010:
        pmu_wakeup_ack_all();
        break;
    case 1011:
    case 1012:
    case 1015:
    case 1016:
        break;
    case 1018:
        req->arg0 = pmu_get_clock_freq(1);
        break;
    case 1019:
        req->arg0 = pmu_get_clock_freq(2);
        break;
    case 1020:
        req->arg0 = pmu_get_clock_freq(3);
        break;
    case 1021:
        req->arg0 = pmu_get_clock_freq(4);
        break;
    case 1022:
        req->arg0 = PMU->pll_ctrl;
        break;
    case 1023:
        pmu_set_818_bit4(pmu, (unsigned char)req->arg0);
        break;
    case 1024:
        req->arg0 = pmu->freq_step;
        break;
    case 1025:
        pmu_set_mode(pmu, (unsigned char)req->arg0);
        break;
    case 1026:
        req->arg0 = pmu_apply_pending_freq(pmu);
        break;
    case 1027:
        req->arg0 = pmu_enter_sleep_mode(pmu, (unsigned char)req->arg0);
        break;
    case 1028:
        pmu_restore_clocks(pmu);
        break;
    case 1029:
        req->arg0 = 10;
        break;
    case 1030:
        req->arg0 = 9;
        break;
    case 1031:
        req->arg0 = pmu_get_810_bit0();
        break;
    case 1032:
        req->arg0 = (PMU->status & PMU_STATUS_PLL_USED) >> 4;
        break;
    case 1033:
        pmu_hw_reset();
        break;
    case 1034:
        req->arg0 = pmu_get_on_key_level();
        break;
    case 1036:
        pmu_set_804_bit8();
        break;
    case 1037:
        pmu_clear_804_bit8();
        break;
    case 1035:
        if (req->arg2 != 0u)
            pmu_set_800_mode((unsigned char)req->arg0);
        else
            pmu_clr_800_mode((unsigned char)req->arg0);
        break;
    case 1013:
        TCT_Protect(drv->lock);
        pmu_set_rail_state(pmu, (unsigned char)req->arg0, (unsigned char)req->arg1);
        TCT_Unprotect();
        break;
    case 1014:
        TCT_Protect(drv->lock);
        req->arg0 = pmu_get_rail_state(pmu, (unsigned char)req->arg0);
        TCT_Unprotect();
        break;
    case 1038:
        pmu_set_830_834_field(pmu, (unsigned char)req->arg0, (const unsigned char *)req->arg1);
        break;
    case 1017:
        pmu_prepare_sleep();
        break;
    default:
        req->status = -6;
        break;
    }
}
