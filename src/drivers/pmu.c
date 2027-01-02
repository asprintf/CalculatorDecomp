/* CFLAGS: -Os -fstack-protector */
/* Aladdin PMU driver (15): clocks, sleep and wake-up. */

#include "pmu.h"
#include "pmu_priv.h"
#include "board.h"
#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "startup.h"
#include "sys_stubs.h"
#include "timer.h"
#include "vic.h"
#ifdef BOOTLOADER
#include "pmu_reset.h"
#include "usb_state.h"
#endif

/* The sleep code in ROM and the place in SRAM it runs from. */
extern const unsigned char g_sleep_code_rom[];
extern unsigned char g_sleep_code[], g_sleep_code_end[];


/* PLL setting of the lowest frequency step, 32 MHz. */
#define PMU_PLL_SLOWEST  0x04030003u

/* One object in the ROM: PLL rows directly follow the frequency rows. */
const struct PmuFreqTbl g_pmu_freq_tbl = {
    {
        { 0x01E84800u, 0x04030003u, 0x11u },
        { 0x05B8D800u, 0x08020103u, 0x22u },
        { 0x094C5F00u, 0x0D020203u, 0x33u },
        { 0x0CDFE600u, 0x12020303u, 0x33u },
        { 0x10736D00u, 0x17020303u, 0x44u },
        { 0x1406F400u, 0x1C020303u, 0x55u },
    },
    {
        { 0x01u, 0x21u, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x20u, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x1Fu, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x1Eu, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x1Du, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x1Cu, 0x02u, 0x00u, 0x00u },
        { 0x00u, 0x1Cu, 0x02u, 0x00u, 0x01u },
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u },
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u },
        { 0x01u, 0x1Cu, 0x02u, 0x00u, 0x00u },
        { 0x01u, 0x1Cu, 0x02u, 0x00u, 0x00u },
        { 0x00u, 0x1Cu, 0x02u, 0x00u, 0x01u },
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u },
        { 0x00u, 0x00u, 0x00u, 0x00u, 0x00u },
    },
};

unsigned int pmu_calc_pll_freq(unsigned int cfg)
{
    if (!(cfg & PMU_PLL_ENABLE))
        return 0;
    return PMU_PLL_MUL(cfg) * __aeabi_uidiv(24000000u, PMU_PLL_DIV(cfg));
}

/* clock frequency in Hz: 1 CPU, 2 AHB, 3 APB, 4 PLL. */
unsigned int pmu_get_clock_freq(unsigned int sel)
{
    unsigned int clk30 = PMU->pll_ctrl;
    unsigned int ctrl20 = PMU->ctrl;
    unsigned int base_clk = 0;
    unsigned int out;

    if (clk30 & PMU_PLL_ENABLE)
        base_clk = (24000000u / PMU_PLL_DIV(clk30)) * PMU_PLL_MUL(clk30);

    if (!(PMU->status & PMU_STATUS_PLL_USED)) {
        out = 48000000u;
    } else if (clk30 & PMU_PLL_BYPASS) {
        out = 24000000u;
    } else {
        out = base_clk / PMU_CTRL_CPU_DIV(ctrl20);
    }

    switch (sel) {
    case 1: return out;
    case 2: return out >> 1;
    case 3: return out >> 2;
    case 4: return base_clk;
    default: return 0u;
    }
}

void pmu_nop_1(void) {}

void pmu_nop_2(void) {}

/* return 1 if the bit of peripheral idx is clear, or if it has none. */
int pmu_periph_is_off(struct PmuPriv *pmu, int idx)
{
    unsigned char b = pmu->periph_bits[idx];

    if (b == 0xFFu)
        return 1;
    if (b & 0x80u) {
        unsigned int mask = 1u << (b & ~0x80u);
        if ((PMU->periph_en0 & mask) == 0)
            return 1;
        return 0;
    } else {
        unsigned int mask = 1u << b;
        if ((PMU->periph_en1 & mask) == 0)
            return 1;
        return 0;
    }
}

/* return 1 once rail 0 reports ready. */
int pmu_rail0_is_ready(void)
{
    if ((PMU->rail_status & PMU_RAIL0_READY) == PMU_RAIL0_READY)
        return 1;
    return 0;
}

/* return 1 once rail 1 reports ready. */
int pmu_rail1_is_ready(void)
{
    if ((PMU->rail_status & PMU_RAIL1_READY) == PMU_RAIL1_READY)
        return 1;
    return 0;
}

unsigned char pmu_get_rail_state(struct PmuPriv *pmu, int idx)
{
    return pmu->rail_state[idx];
}

/* first wake-up source that is pending (see g_pmu_wakeup_names), or PMU_WAKEUP_SOURCES. */
unsigned char pmu_find_wakeup_source(struct PmuPriv *pmu)
{
    unsigned int status = PMU->wakeup_status;
    unsigned int i = 0;

    while (i < PMU_WAKEUP_SOURCES) {
        unsigned char bit = pmu->wakeup_bits[i];
        unsigned int mask = 1u << bit;
        if (bit != 0xFFu && (status & mask) != 0)
            break;
        i++;
    }
    return (unsigned char)i;
}

/* acknowledge every wake-up source. */
void pmu_wakeup_ack_all(void)
{
    PMU->wakeup_status = 0xFFFFFFFFU;
}

/* level of the ON key: 0 while it is pressed. */
unsigned int pmu_get_on_key_level(void)
{
    return (PMU->status & PMU_STATUS_ON_KEY) >> 8;
}

/* find frequency band index for freq using g_pmu_freq_tbl. */
int pmu_find_freq_band(unsigned int freq)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (freq < g_pmu_freq_tbl.entries[i].min_freq)
            break;
    }
    return i - 1;
}

/* map clock frequency threshold to PMU code byte. */
unsigned int pmu_freq_to_code(unsigned int freq)
{
    if (freq > 0x13F7B1BFu) return 0x55u;
    if (freq > 0x0D1CEEFFu) return 0x44u;
    if (freq > 0x05F5E0FFu) return 0x33u;
    if (freq > 0x02FAF07Fu) return 0x22u;
    return 0x11u;
}

/* frequency code of a PLL table entry. */
unsigned int pmu_pll_idx_to_code(int idx)
{
    const struct PmuFreqTbl *t = &g_pmu_freq_tbl;

    if (t->pll[idx].bypass)
        return pmu_freq_to_code(24000000u);
    return pmu_freq_to_code(t->pll[idx].mul * (24000000u / t->pll[idx].div));
}

/* pack PLL table entry into control word. */
unsigned int pmu_pack_pll_cfg(int idx)
{
#ifdef BOOTLOADER
#define PLL g_pmu_pll_tbl[idx]
#else
    const struct PmuFreqTbl *t = &g_pmu_freq_tbl;
#define PLL t->pll[idx]
#endif
    return (PLL.enable & 1u) | (PLL.mul << 24) | 0x20300u | ((PLL.bypass & 1u) << 4);
#undef PLL
}

/* map clock frequency to a 2-bit code in bits 8-9 of cfg. */
unsigned int pmu_encode_clk_freq_code(unsigned int cfg)
{
    unsigned int v = pmu_calc_pll_freq(cfg);
    unsigned int code;

    if (v > 0x02FAF07Fu) {
        if (v > 0x05F5E0FFu) {
            if (v <= 0x0BEBC1FFu)
                code = 2;
            else
                code = 3;
        } else {
            code = 1;
        }
    } else {
        code = 0;
    }
    return (cfg & ~0x300u) | (code << 8);
}

/* increment v if v <= 32. */
unsigned int pmu_next_pll_mul(unsigned int v)
{
    if (v <= 32U)
        v++;
    return v;
}

/* decrement v if v > 3. */
unsigned int pmu_prev_pll_mul(unsigned int v)
{
    if (v > 3U)
        v--;
    return v;
}

/* read bit 0 of PMU reg 0x810. */
unsigned int pmu_get_810_bit0(void)
{
    return PMU->status & 1U;
}

/* update PMU+0x800 bits by mode id. */
void pmu_set_800_mode(unsigned int mode)
{
    unsigned int v = PMU->reg_800;

    switch (mode) {
    case 0: v |= 0x10u; break;
    case 2: v &= ~0x04u; break;
    case 3: v &= ~0x08u; break;
    case 7: v |= 0x20u; break;
    case 8: v |= 0x02u; break;
    default: break;
    }
    PMU->reg_800 = v;
}

/* inverse update of PMU+0x800 bits by mode id. */
void pmu_clr_800_mode(unsigned int mode)
{
    unsigned int v = PMU->reg_800;

    switch (mode) {
    case 0: v &= ~0x10u; break;
    case 2: v |= 0x04u; break;
    case 3: v |= 0x08u; break;
    case 7: v &= ~0x20u; break;
    case 8: v &= ~0x02u; break;
    default: break;
    }
    PMU->reg_800 = v;
}

/* set bit 8 of PMU reg 0x804. */
void pmu_set_804_bit8(void)
{
    PMU->reg_804 |= 0x100U;
}

/* clear bit 8 of PMU reg 0x804. */
void pmu_clear_804_bit8(void)
{
    PMU->reg_804 &= ~0x100U;
}

/* update bitfield in PMU+0x830 or PMU+0x834. */
void pmu_set_830_834_field(struct PmuPriv *pmu, int sel, const unsigned char *cfg)
{
    unsigned int b0 = cfg[0] & 3u;
    unsigned int b2 = cfg[2];

    (void)pmu;
    switch (sel) {
    case 1:
        PMU->reg_830 = (PMU->reg_830 & ~0x03000000u) | (b0 << 24);
        break;
    case 2:
        PMU->reg_830 = (PMU->reg_830 & ~0x0C000000u) | (b0 << 26);
        break;
    case 16:
        PMU->reg_834 = (PMU->reg_834 & ~0x000F0000u) | ((b0 | ((b2 & 3u) << 2)) << 16);
        break;
    default:
        break;
    }
}

/* unmask bit 27 on PMU reg 0x854 and set sleep ctrl bit 10. */
void pmu_prepare_sleep(void)
{
    PMU->reg_850 = 0xFFFFFFFFU;
    PMU->reg_854 = 0xFFFFFFFFU;
    PMU->reg_854 &= ~(1U << 27);
    PMU->ctrl |= (1U << 10);
    PMU->reg_850 = 0xFFFFFFFFU;
    PMU->reg_854 = 0xFFFFFFFFU;
}

int pmu_get_busy_level(struct PmuPriv *pmu)
{
    if (pmu->rail_state[0] && pmu->rail_state[1])
        return 0;
#ifdef BOOTLOADER
    return usb_is_active() ? 2 : 1;
#else
    return pmu_rails_busy_stub() != 0 ? 2 : 1;
#endif
}

/* clear the bit of peripheral idx, which the code does once it has finished with it. This fits a clock
   enable; Hackspire reads the same bits the other way round, as "disable bus access". */
void pmu_periph_off(struct PmuPriv *pmu, int idx)
{
    unsigned char b = pmu->periph_bits[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_bic_locked(&PMU->periph_en0, 1u << (b & ~0x80u));
    else
        mmio_bic_locked(&PMU->periph_en1, 1u << b);
}

/* stop source idx from waking the calculator up. */
void pmu_wakeup_disable(struct PmuPriv *pmu, int idx)
{
    unsigned int bit = pmu->wakeup_bits[idx];
    unsigned int v = (pmu->wakeup_enable & ~(1u << bit)) & 0xFFFF0000u;

    pmu->wakeup_enable = v;
    PMU->wakeup_enable = v;
#ifdef BOOTLOADER
    PMU->reg_c4 = pmu->wakeup_enable_c4;
#endif
    switch (idx) {
    case 6:
        mmio_bic_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE0);
        break;
    case 7:
        mmio_bic_locked(&PMU->power_ctrl, PMU_POWER_USB_WAKE1);
        break;
    }
}

/* set the bit of peripheral idx. The code does this before it touches the peripheral (watchdog, SHA-256).
   */
void pmu_periph_on(struct PmuPriv *pmu, int idx)
{
    unsigned char b = pmu->periph_bits[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_orr_locked(&PMU->periph_en0, 1u << (b & ~0x80u));
    else
        mmio_orr_locked(&PMU->periph_en1, 1u << b);
}

/* let source idx wake the calculator up. The two USB sources (6 and 7) need an extra bit. */
void pmu_wakeup_enable(struct PmuPriv *pmu, int idx)
{
    unsigned int bit = pmu->wakeup_bits[idx];
    unsigned int v = (pmu->wakeup_enable | (1u << bit)) & 0xFFFF0000u;

    pmu->wakeup_enable = v;
    PMU->wakeup_enable = v;
#ifdef BOOTLOADER
    PMU->reg_c4 = pmu->wakeup_enable_c4;
#endif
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

/* acknowledge one wake-up source. */
void pmu_wakeup_ack(struct PmuPriv *pmu, int idx)
{
    unsigned char bit = pmu->wakeup_bits[idx];
    mmio_orr_locked(&PMU->wakeup_status, 1u << bit);
}

/* clear/set bit 4 of PMU+0x818. */
void pmu_set_818_bit4(struct PmuPriv *pmu, int on)
{
    (void)pmu;
    if (on == 1)
        mmio_bic_locked(&PMU->reg_818, 0x10u);
    else
        mmio_orr_locked(&PMU->reg_818, 0x10u);
}

void pmu_rail0_off(void)
{
    volatile unsigned int *reg = &PMU->power_ctrl;
    mmio_bic_locked(reg, PMU_POWER_RAIL0);
    mmio_orr_locked(reg, PMU_POWER_UPDATE);
}

void pmu_rail1_off(void)
{
    volatile unsigned int *reg = &PMU->power_ctrl;
    mmio_bic_locked(reg, PMU_POWER_RAIL1);
    mmio_orr_locked(reg, PMU_POWER_UPDATE);
}

/* select a frequency step (0..8, applied later), or run the SRAM code for mode 12 (power off) or 13. */
void pmu_set_mode(struct PmuPriv *pmu, unsigned char mode)
{
    switch (mode) {
    case 12:
        sram_deep_sleep();
        break;
    case 13:
        sram_loop_forever();
        break;
    case 0: case 1: case 2: case 3: case 4:
    case 5: case 6: case 7: case 8:
        pmu->next_freq_step = mode;
        TCC_Task_Sleep(10);
        break;
    }
}

/* switch to PLL table entry idx with the code in SRAM. */
int pmu_select_pll_idx(struct PmuPriv *pmu, int idx)
{
    unsigned int cfg = pmu_pack_pll_cfg(idx);
    unsigned int code = pmu_pll_idx_to_code(idx);

    pmu->freq_step = (unsigned char)idx;
    return sram_set_clock_ddr_refresh((int)code, (int)cfg);
}

/* change the PLL multiplier by one step, or only the saved value while the clock is at its slowest. */
unsigned int pmu_step_clk_div(struct PmuPriv *pmu, int up)
{
    unsigned int cur = PMU->pll_ctrl;
    int saved_mode;
    unsigned int div;
    unsigned int next;

    if (cur == PMU_PLL_SLOWEST) {
        saved_mode = 1;
        cur = pmu->saved_pll;
    } else {
        saved_mode = 0;
    }
    div = cur >> 24;
    div = up ? pmu_next_pll_mul(div) : pmu_prev_pll_mul(div);
    next = pmu_encode_clk_freq_code((cur & 0x00FFFFFFu) | (div << 24));
    if (saved_mode) {
        pmu->saved_pll = next;
    } else {
        sram_set_clock(next, pmu_freq_to_code(pmu_calc_pll_freq(next)));
    }
    return next;
}

/* move one frequency step at a time to the wanted one, or switch to PLL table entry idx from entry 6 and up. */
void pmu_transition_band(struct PmuPriv *pmu, int idx)
{
    int up;

    if (pmu->freq_step > 5u) {
        if (pmu->freq_step == 14u) {
            unsigned int prev = 0u;
            unsigned int next;
            do {
                next = pmu_step_clk_div(pmu, 1);
                if (prev == next)
                    break;
                prev = next;
            } while (1);
            pmu->freq_step = 0u;
            goto step;
        } else {
            goto pll;
        }
    }
step:
    up = (pmu->freq_step > pmu->next_freq_step) ? 1 : 0;
    while (pmu->freq_step != pmu->next_freq_step) {
        pmu_step_clk_div(pmu, up);
        if (up)
            pmu->freq_step--;
        else
            pmu->freq_step++;
    }
    return;
pll:
    pmu_select_pll_idx(pmu, idx);
}

/* apply the frequency change asked for by pmu_set_mode, if there is one (14 = none). */
int pmu_apply_pending_freq(struct PmuPriv *pmu)
{
    unsigned char target = pmu->next_freq_step;

    if (target == 14u)
        return 0;
    switch (target) {
    case 0u:
    case 1u:
    case 2u:
    case 3u:
    case 4u:
    case 5u:
        pmu_transition_band(pmu, target);
        break;
    case 6u:
        pmu_select_pll_idx(pmu, 6);
        break;
    case 7u:
        pmu_step_clk_div(pmu, 1);
        break;
    case 8u:
        pmu_step_clk_div(pmu, 0);
        break;
    default:
        break;
    }
    pmu->next_freq_step = 14u;
    return 1;
}

/* lower the PLL step by step to its slowest setting, and remember the old one. */
void pmu_step_freq_down(struct PmuPriv *pmu)
{
    unsigned int cur = PMU->pll_ctrl;
    int band = pmu_find_freq_band(pmu_calc_pll_freq(cur));

    if (cur != PMU_PLL_SLOWEST) {
        int i;
        pmu->saved_pll = cur;
        for (i = band; i != 0; i--) {
            unsigned int val = g_pmu_freq_tbl.entries[i].pll_ctrl;
            sram_set_clock(val, pmu_freq_to_code(pmu_calc_pll_freq(val)));
        }
        sram_set_clock(PMU_PLL_SLOWEST, pmu_freq_to_code(pmu_calc_pll_freq(PMU_PLL_SLOWEST)));
    }
}

/* raise the PLL step by step to the frequency saved by pmu_step_freq_down. */
void pmu_step_freq_up(struct PmuPriv *pmu)
{
    unsigned int band = (unsigned int)pmu_find_freq_band(pmu_calc_pll_freq(pmu->saved_pll));
    unsigned int i;

    for (i = 1u; i <= band; i++) {
        unsigned int val = g_pmu_freq_tbl.entries[i].pll_ctrl;
        sram_set_clock(val, pmu_freq_to_code(pmu_calc_pll_freq(val)));
    }
    sram_set_clock(pmu->saved_pll,
                      pmu_freq_to_code(pmu_calc_pll_freq(pmu->saved_pll)));
}

void pmu_restore_clocks(struct PmuPriv *pmu)
{
    if (PMU->pll_ctrl == PMU_PLL_SLOWEST)
        pmu_step_freq_up(pmu);
}

/* sleep until an interrupt: 9 idle, 10 idle at the slowest clock, 11 the same with the SDRAM in self-refresh. */
unsigned int pmu_enter_sleep_mode(struct PmuPriv *pmu, unsigned int mode)
{
    switch (mode) {
    case 9u:
        sram_idle();
        return 9u;
    case 10u:
        if (pmu->freq_step != 6u)
            pmu_step_freq_down(pmu);
        sram_idle();
        return 10u;
    case 11u:
        if (pmu->freq_step != 6u)
            pmu_step_freq_down(pmu);
        sram_idle_ddr_refresh();
        return 11u;
    default:
        return pmu->freq_step;
    }
}

unsigned int pmu_rail0_on(void)
{
    mmio_orr_locked(&PMU->power_ctrl, PMU_POWER_UPDATE | PMU_POWER_RAIL0);
    return poll_until_timeout(pmu_rail0_is_ready, 0, 163);
}

unsigned int pmu_rail1_on(void)
{
    mmio_orr_locked(&PMU->power_ctrl, PMU_POWER_UPDATE | PMU_POWER_RAIL1);
    return poll_until_timeout(pmu_rail1_is_ready, 0, 163);
}

/* switch rail 0 or 1 on (state 0) or off (1 or 2). What the two rails feed is not known. */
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

void pmu_rails_off(struct PmuPriv *pmu)
{
    pmu_set_rail_state(pmu, 0, 2);
    pmu_set_rail_state(pmu, 1, 2);
}

/* PMU driver ioctl dispatcher (cmds 1, 7, 100..103, 1001..1038). */
void pmu_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    int cmd = (int)req->cmd;
    struct Driver *drv = (struct Driver *)nu->info;
    struct PmuPriv *pmu = (struct PmuPriv *)drv->priv;

    req->status = 0;
    switch (cmd) {
    case 1u:
        pmu->freq_step = (PMU->pll_ctrl & PMU_PLL_BYPASS) ? PMU_STEP_OSC : PMU_STEP_NONE;
        pmu->next_freq_step = PMU_STEP_NONE;
        pmu_install_sleep_code(g_sleep_code, g_sleep_code_end);
        pmu_set_rail_state(pmu, 0u, 2u);
        pmu_set_rail_state(pmu, 1u, 2u);
        rtos_set_idle_cb(idle_enter_cb);
        rtos_set_switch_cb(idle_exit_cb);
#ifdef BOOTLOADER
        PMU->reg_820 |= 0x100u;
        PMU->reg_828 |= 0x100u;
#endif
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
    case 7u:
        break;
    case 100u:
        vic_save_state();
        pmu->saved_int_enable = vic_get_intenable();
        vic_clear_all_irqs();
#ifdef BOOTLOADER
        pmu_clear_804_bit8();
#endif
        vic_select_irq(16);
        vic_enable_irq(16);
        break;
    case 101u:
#ifdef BOOTLOADER
        PMU->reg_820 |= 0x100u;
        PMU->reg_828 |= 0x100u;
#endif
        vic_restore_state();
        vic_disable_irq(16);
        vic_set_intenable(pmu->saved_int_enable);
        break;
    case 102u:
#ifdef BOOTLOADER
        pmu_clear_804_bit8();
#endif
        vic_enable_irq(16);
        break;
    case 103u:
        TCT_Protect(drv->lock);
        req->arg0 = (unsigned int)pmu_get_busy_level(pmu);
        TCT_Unprotect();
        break;
    case 1001u:
        pmu_periph_off(pmu, (unsigned char)req->arg0);
        break;
    case 1002u:
        pmu_periph_on(pmu, (unsigned char)req->arg0);
        break;
    case 1003u:
        req->arg0 = pmu_periph_is_off(pmu, (unsigned char)req->arg0);
        break;
    case 1004u:
        pmu_rails_off(pmu);
        break;
    case 1005u:
        pmu_wakeup_enable(pmu, (unsigned char)req->arg0);
        break;
    case 1006u:
        pmu_wakeup_disable(pmu, (unsigned char)req->arg0);
        break;
    case 1007u:
        req->arg0 = pmu_find_wakeup_source(pmu);
        break;
    case 1008u:
        pmu_wakeup_ack(pmu, (unsigned char)req->arg0);
        break;
    case 1010u:
        pmu_wakeup_ack_all();
        break;
    case 1011u:
    case 1012u:
    case 1015u:
    case 1016u:
        break;
    case 1018u:
        req->arg0 = pmu_get_clock_freq(1);
        break;
    case 1019u:
        req->arg0 = pmu_get_clock_freq(2);
        break;
    case 1020u:
        req->arg0 = pmu_get_clock_freq(3);
        break;
    case 1021u:
        req->arg0 = pmu_get_clock_freq(4);
        break;
    case 1022u:
        req->arg0 = PMU->pll_ctrl;
        break;
    case 1023u:
        pmu_set_818_bit4(pmu, (unsigned char)req->arg0);
        break;
    case 1024u:
        req->arg0 = pmu->freq_step;
        break;
    case 1025u:
        pmu_set_mode(pmu, (unsigned char)req->arg0);
        break;
    case 1026u:
        req->arg0 = pmu_apply_pending_freq(pmu);
        break;
    case 1027u:
        req->arg0 = pmu_enter_sleep_mode(pmu, (unsigned char)req->arg0);
        break;
    case 1028u:
        pmu_restore_clocks(pmu);
        break;
    case 1029u:
        req->arg0 = PMU_STEP_OSC;
        break;
    case 1030u:
        req->arg0 = PMU_STEP_LAST;
        break;
    case 1031u:
        req->arg0 = pmu_get_810_bit0();
        break;
    case 1032u:
        req->arg0 = (PMU->status & PMU_STATUS_PLL_USED) >> 4;
        break;
    case 1033u:
#ifdef BOOTLOADER
        pmu_hw_reset();
#else
        PMU->ctrl = PMU_CTRL_RESET;
#endif
        break;
    case 1034u:
        req->arg0 = pmu_get_on_key_level();
        break;
    case 1036u:
        pmu_set_804_bit8();
        break;
    case 1037u:
        pmu_clear_804_bit8();
        break;
    case 1035u:
        if (req->arg2 != 0u)
            pmu_set_800_mode((unsigned char)req->arg0);
        else
            pmu_clr_800_mode((unsigned char)req->arg0);
        break;
    case 1013u:
        TCT_Protect(drv->lock);
        pmu_set_rail_state(pmu, (unsigned char)req->arg0, (unsigned char)req->arg1);
        TCT_Unprotect();
        break;
    case 1014u:
        TCT_Protect(drv->lock);
        req->arg0 = (unsigned int)pmu_get_rail_state(pmu, (unsigned char)req->arg0);
        TCT_Unprotect();
        break;
    case 1038u:
        pmu_set_830_834_field(pmu, (unsigned char)req->arg0, (unsigned char *)req->arg1);
        break;
    case 1017u:
        pmu_prepare_sleep();
        break;
    default:
        req->status = -6;
        break;
    }
}

/* name of a wake-up source. */
unsigned int pmu_wakeup_source_name(unsigned int idx)
{
    if (idx <= PMU_WAKEUP_SOURCES - 1)
        return g_pmu_wakeup_names[idx];
    return (unsigned int)"**unknown**";
}

/* while set, clock_get_* read the registers directly. Used before the PMU driver is running. */
void pmu_set_direct_clock_reads(unsigned int val) { g_pmu_client.direct_reads = val; }

/* atomically clear mask bits in *reg under RTOS IRQ lock. */
void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    *reg &= ~mask;
    TCT_Control_Interrupts(old);
}

/* atomically set mask bits in *reg under RTOS IRQ lock. */
void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    *reg |= mask;
    TCT_Control_Interrupts(old);
}

/* copy the sleep code (src/platform/sleep.S) to SRAM, clean D-cache, drain WB, inv I-cache. */
void pmu_install_sleep_code(unsigned char *dst, unsigned char *end)
{
    unsigned int len = end - dst;
    unsigned int old;

    memcpy(dst, g_sleep_code_rom, len);
    old = TCT_Control_Interrupts(~0u);
    __asm__ volatile (
        "1: mrc p15, 0, r15, c7, c10, 3\n"
        "   bne 1b\n"
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c10, 4\n"
        "   ldr r0, [%0]\n"
        "   str r0, [%0]\n"
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c5, 0\n"
        :: "r"(g_sleep_code) : "r0", "cc", "memory"
    );
    TCT_Control_Interrupts(old);
}

unsigned int clock_read_apb(void) { return pmu_get_clock_freq(3); }

unsigned int clock_read_ahb(void) { return pmu_get_clock_freq(2); }

unsigned int clock_read_cpu(void) { return pmu_get_clock_freq(1); }
