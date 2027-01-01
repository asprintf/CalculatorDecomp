/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Aladdin PMU driver (15): clocks, sleep and wake-up. */

#include "pmu.h"
#include "board.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "startup.h"
#include "sys_stubs.h"
#include "timer.h"
#include "vic.h"

struct PmuState {
    unsigned char pad[84];
    unsigned char cur;
    unsigned char target;
};

extern unsigned int g_pmu_client;
extern unsigned int g_init_tbl_end;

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
    if (!(cfg & 1u))
        return 0;
    return (cfg >> 24) * __aeabi_uidiv(0x016E3600u, (cfg & 0x1F0000u) >> 16);
}

/* clock frequency in Hz: 1 CPU, 2 AHB, 3 APB, 4 PLL. */
unsigned int pmu_get_clock_freq(unsigned int sel)
{
    unsigned int clk30 = g_pmu.clk_trig;
    unsigned int ctrl20 = g_pmu.ctrl;
    unsigned int base_clk = 0;
    unsigned int out;

    if (clk30 & 1u)
        base_clk = (0x016E3600u / ((clk30 & 0x001F0000u) >> 16)) * (clk30 >> 24);

    if (!(g_pmu.reg_810 & 0x10u)) {
        out = 0x02DC6C00u;
    } else if (clk30 & 0x10u) {
        out = 0x016E3600u;
    } else {
        out = base_clk / (((ctrl20 & 0x00F00000u) >> 20) + 1u);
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
int pmu_periph_is_off(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return 1;
    if (b & 0x80u) {
        unsigned int mask = 1u << (b & ~0x80u);
        if ((*(volatile unsigned int *)0x90140050u & mask) == 0)
            return 1;
        return 0;
    } else {
        unsigned int mask = 1u << b;
        if ((*(volatile unsigned int *)0x90140060u & mask) == 0)
            return 1;
        return 0;
    }
}

/* return 1 once rail 0 reports ready. */
int pmu_rail0_is_ready(void)
{
    if ((g_pmu.reg_858 & 0x0CU) == 0x0CU)
        return 1;
    return 0;
}

/* return 1 once rail 1 reports ready. */
int pmu_rail1_is_ready(void)
{
    if ((g_pmu.reg_858 & 0x30U) == 0x30U)
        return 1;
    return 0;
}

unsigned char pmu_get_rail_state(const unsigned char *base, int idx)
{
    return base[idx + 0x56];
}

/* first wake-up source that is pending (see g_pmu_wakeup_names), or 17. */
unsigned char pmu_find_wakeup_source(const unsigned char *map)
{
    unsigned int status = g_pmu.wakeup_reason;
    const unsigned char *p = map + 0x1D;
    unsigned int i = 0;

    while (i < 17) {
        unsigned char bit = *p;
        unsigned int mask = 1u << bit;
        if (bit != 0xFFu && (status & mask) != 0)
            break;
        i++;
        p++;
    }
    return (unsigned char)i;
}

/* acknowledge every wake-up source. */
void pmu_wakeup_ack_all(void)
{
    g_pmu.wakeup_reason = 0xFFFFFFFFU;
}

/* level of the ON key: 0 while it is pressed. */
unsigned int pmu_get_on_key_level(void)
{
    return (g_pmu.reg_810 & 0x100U) >> 8;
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
    const unsigned char *e = (const unsigned char *)&g_pmu_freq_tbl + idx * 20;
    unsigned int bypass = *(const unsigned int *)(e + 0x58);
    if (bypass)
        return pmu_freq_to_code(0x016E3600u);
    {
        unsigned int div = *(const unsigned int *)(e + 0x50);
        unsigned int mul = *(const unsigned int *)(e + 0x4C);
        return pmu_freq_to_code(mul * (0x016E3600u / div));
    }
}

/* pack PLL table entry into control word. */
unsigned int pmu_pack_pll_cfg(int idx)
{
    const struct PmuFreqTbl *t = &g_pmu_freq_tbl;
    return (t->pll[idx].en & 1u) | (t->pll[idx].div << 24) | 0x20300u | ((t->pll[idx].flag & 1u) << 4);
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
unsigned int pmu_inc_clamp_32(unsigned int v)
{
    if (v <= 32U)
        v++;
    return v;
}

/* decrement v if v > 3. */
unsigned int pmu_dec_floor_3(unsigned int v)
{
    if (v > 3U)
        v--;
    return v;
}

/* read bit 0 of PMU reg 0x810. */
unsigned int pmu_get_810_bit0(void)
{
    return g_pmu.reg_810 & 1U;
}

/* update PMU+0x800 bits by mode id. */
void pmu_set_800_mode(unsigned int mode)
{
    unsigned int v = g_pmu.reg_800;

    switch (mode) {
    case 0: v |= 0x10u; break;
    case 2: v &= ~0x04u; break;
    case 3: v &= ~0x08u; break;
    case 7: v |= 0x20u; break;
    case 8: v |= 0x02u; break;
    default: break;
    }
    g_pmu.reg_800 = v;
}

/* inverse update of PMU+0x800 bits by mode id. */
void pmu_clr_800_mode(unsigned int mode)
{
    unsigned int v = g_pmu.reg_800;

    switch (mode) {
    case 0: v &= ~0x10u; break;
    case 2: v |= 0x04u; break;
    case 3: v |= 0x08u; break;
    case 7: v &= ~0x20u; break;
    case 8: v &= ~0x02u; break;
    default: break;
    }
    g_pmu.reg_800 = v;
}

/* set bit 8 of PMU reg 0x804. */
void pmu_set_804_bit8(void)
{
    g_pmu.reg_804 |= 0x100U;
}

/* clear bit 8 of PMU reg 0x804. */
void pmu_clear_804_bit8(void)
{
    g_pmu.reg_804 &= ~0x100U;
}

/* update bitfield in PMU+0x830 or PMU+0x834. */
void pmu_set_830_834_field(int unused, int sel, const unsigned char *cfg)
{
    unsigned int b0 = cfg[0] & 3u;
    unsigned int b2 = cfg[2];

    (void)unused;
    switch (sel) {
    case 1:
        g_pmu.reg_830 = (g_pmu.reg_830 & ~0x03000000u) | (b0 << 24);
        break;
    case 2:
        g_pmu.reg_830 = (g_pmu.reg_830 & ~0x0C000000u) | (b0 << 26);
        break;
    case 16:
        g_pmu.reg_834 = (g_pmu.reg_834 & ~0x000F0000u) | ((b0 | ((b2 & 3u) << 2)) << 16);
        break;
    default:
        break;
    }
}

/* unmask bit 27 on PMU reg 0x854 and set sleep ctrl bit 10. */
void pmu_prepare_sleep(void)
{
    g_pmu.reg_850 = 0xFFFFFFFFU;
    g_pmu.reg_854 = 0xFFFFFFFFU;
    g_pmu.reg_854 &= ~(1U << 27);
    g_pmu.ctrl |= (1U << 10);
    g_pmu.reg_850 = 0xFFFFFFFFU;
    g_pmu.reg_854 = 0xFFFFFFFFU;
}

int pmu_get_busy_level(const unsigned char *p)
{
    if (p[0x56] && p[0x57])
        return 0;
    return pmu_rails_busy_stub() != 0 ? 2 : 1;
}

/* clear the bit of peripheral idx, which the code does once it has finished with it. Hackspire calls these
   registers "disable bus access", which does not fit how this ROM uses them. */
void pmu_periph_off(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_bic_locked((volatile unsigned int *)0x90140050u, 1u << (b & ~0x80u));
    else
        mmio_bic_locked((volatile unsigned int *)0x90140060u, 1u << b);
}

/* write masked freq halfword to block+60 and PMU+0x04, then
 * clear PMU+0x08 bit 3 (mode 6) or bit 5 (mode 7) under IRQ lock. */
void pmu_wakeup_disable(unsigned int base, int a2)
{
    unsigned int *p = (unsigned int *)(base + 60);
    unsigned int bit = *(const unsigned char *)(base + a2 + 29);
    unsigned int v = (*p & ~(1u << bit)) & 0xFFFF0000u;

    *p = v;
    g_pmu.pad0[0] = v;
    switch (a2) {
    case 6:
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 8u);
        break;
    case 7:
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 0x20u);
        break;
    }
}

/* set the bit of peripheral idx. The code does this before it touches the peripheral (watchdog, SHA-256).
   */
void pmu_periph_on(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_orr_locked((volatile unsigned int *)0x90140050u, 1u << (b & ~0x80u));
    else
        mmio_orr_locked((volatile unsigned int *)0x90140060u, 1u << b);
}

/* let source idx wake the calculator up. The two USB sources (6 and 7) need an extra bit. */
void pmu_wakeup_enable(unsigned int base, int idx)
{
    unsigned int bit = *(const unsigned char *)(base + idx + 29);
    unsigned int v = (*(unsigned int *)(base + 60) | (1u << bit)) & 0xFFFF0000u;

    *(unsigned int *)(base + 60) = v;
    g_pmu.pad0[0] = v;
    g_pmu.pad6[0] |= 1u;
    switch (idx) {
    case 6:
        mmio_orr_locked((volatile unsigned int *)0x90140008u, 8u);
        break;
    case 7:
        mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x20u);
        break;
    }
}

/* acknowledge one wake-up source. */
void pmu_wakeup_ack(const unsigned char *map, int idx)
{
    unsigned char bit = map[idx + 0x1D];
    mmio_orr_locked(&g_pmu.wakeup_reason, 1u << bit);
}

/* clear/set bit 4 of PMU+0x818. */
void pmu_set_818_bit4(int unused, int on)
{
    (void)unused;
    if (on == 1)
        mmio_bic_locked((volatile unsigned int *)0x90140818u, 0x10u);
    else
        mmio_orr_locked((volatile unsigned int *)0x90140818u, 0x10u);
}

void pmu_rail0_off(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0xC00u);
    mmio_orr_locked(reg, 0x01000000u);
}

void pmu_rail1_off(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0x3000u);
    mmio_orr_locked(reg, 0x01000000u);
}

/* select a frequency step (0..8, applied later), or run the SRAM code for mode 12 (power off) or 13. */
void pmu_set_mode(unsigned char *obj, unsigned char mode)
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
        obj[0x55] = mode;
        TCC_Task_Sleep(10);
        break;
    }
}

/* switch to PLL table entry idx with the code in SRAM. */
int pmu_select_pll_idx(unsigned int ctx, int idx)
{
    unsigned int cfg = pmu_pack_pll_cfg(idx);
    unsigned int code = pmu_pll_idx_to_code(idx);

    *(unsigned char *)(ctx + 84) = (unsigned char)idx;
    return sram_set_clock_ddr_refresh((int)code, (int)cfg);
}

/* change the PLL multiplier by one step, or only the saved value while the clock is at its slowest. */
unsigned int pmu_step_clk_div(unsigned int ctx, int up)
{
    unsigned int cur = g_pmu.clk_trig;
    int saved_mode;
    unsigned int div;
    unsigned int next;

    if (cur == 0x04030003u) {
        saved_mode = 1;
        cur = *(const unsigned int *)(ctx + 80);
    } else {
        saved_mode = 0;
    }
    div = cur >> 24;
    div = up ? pmu_inc_clamp_32(div) : pmu_dec_floor_3(div);
    next = pmu_encode_clk_freq_code((cur & 0x00FFFFFFu) | (div << 24));
    if (saved_mode) {
        *(unsigned int *)(ctx + 80) = next;
    } else {
        sram_set_clock(next, pmu_freq_to_code(pmu_calc_pll_freq(next)));
    }
    return next;
}

/* move one frequency step at a time to the wanted one, or switch to PLL table entry idx from entry 6 and up. */
void pmu_transition_band(unsigned int ctx, int idx)
{
    struct PmuState *s = (struct PmuState *)ctx;
    int up;

    if (s->cur > 5u) {
        if (s->cur == 14u) {
            unsigned int prev = 0u;
            unsigned int next;
            do {
                next = pmu_step_clk_div(ctx, 1);
                if (prev == next)
                    break;
                prev = next;
            } while (1);
            s->cur = 0u;
            goto step;
        } else {
            goto pll;
        }
    }
step:
    up = (s->cur > s->target) ? 1 : 0;
    while (s->cur != s->target) {
        pmu_step_clk_div(ctx, up);
        if (up)
            s->cur--;
        else
            s->cur++;
    }
    return;
pll:
    pmu_select_pll_idx(ctx, idx);
}

/* apply the frequency change asked for by pmu_set_mode, if there is one (14 = none). */
int pmu_apply_pending_freq(unsigned int ctx)
{
    unsigned char target = *(const unsigned char *)(ctx + 85);

    if (target == 14u)
        return 0;
    switch (target) {
    case 0u:
    case 1u:
    case 2u:
    case 3u:
    case 4u:
    case 5u:
        pmu_transition_band(ctx, target);
        break;
    case 6u:
        pmu_select_pll_idx(ctx, 6);
        break;
    case 7u:
        pmu_step_clk_div(ctx, 1);
        break;
    case 8u:
        pmu_step_clk_div(ctx, 0);
        break;
    default:
        break;
    }
    *(unsigned char *)(ctx + 85) = 14u;
    return 1;
}

/* lower the PLL step by step to its slowest setting, and remember the old one. */
void pmu_step_freq_down(unsigned int ctx)
{
    unsigned int cur = g_pmu.clk_trig;
    int band = pmu_find_freq_band(pmu_calc_pll_freq(cur));

    if (cur != 0x04030003u) {
        int i;
        *(unsigned int *)(ctx + 80) = cur;
        for (i = band; i != 0; i--) {
            unsigned int val = g_pmu_freq_tbl.entries[i].pad1;
            sram_set_clock(val, pmu_freq_to_code(pmu_calc_pll_freq(val)));
        }
        sram_set_clock(0x04030003u, pmu_freq_to_code(pmu_calc_pll_freq(0x04030003u)));
    }
}

/* raise the PLL step by step to the frequency saved by pmu_step_freq_down. */
void pmu_step_freq_up(unsigned int ctx)
{
    unsigned int band = (unsigned int)pmu_find_freq_band(pmu_calc_pll_freq(*(const unsigned int *)(ctx + 80)));
    unsigned int i;

    for (i = 1u; i <= band; i++) {
        unsigned int val = g_pmu_freq_tbl.entries[i].pad1;
        sram_set_clock(val, pmu_freq_to_code(pmu_calc_pll_freq(val)));
    }
    sram_set_clock(*(const unsigned int *)(ctx + 80),
                      pmu_freq_to_code(pmu_calc_pll_freq(*(const unsigned int *)(ctx + 80))));
}

void pmu_restore_clocks(unsigned int ctx)
{
    if (g_pmu.clk_trig == 0x04030003u)
        pmu_step_freq_up(ctx);
}

/* sleep until an interrupt: 9 idle, 10 idle at the slowest clock, 11 the same with the SDRAM in self-refresh. */
unsigned int pmu_enter_sleep_mode(unsigned int ctx, unsigned int mode)
{
    switch (mode) {
    case 9u:
        sram_idle();
        return 9u;
    case 10u:
        if (*(const unsigned char *)(ctx + 84) != 6u)
            pmu_step_freq_down(ctx);
        sram_idle();
        return 10u;
    case 11u:
        if (*(const unsigned char *)(ctx + 84) != 6u)
            pmu_step_freq_down(ctx);
        sram_idle_ddr_refresh();
        return 11u;
    default:
        return *(const unsigned char *)(ctx + 84);
    }
}

unsigned int pmu_rail0_on(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01000C00u);
    return poll_until_timeout((volatile unsigned int *)pmu_rail0_is_ready, 0, 163);
}

unsigned int pmu_rail1_on(void)
{
    mmio_orr_locked((volatile unsigned int *)0x90140008u, 0x01003000u);
    return poll_until_timeout((volatile unsigned int *)pmu_rail1_is_ready, 0, 163);
}

/* switch rail 0 or 1 on (state 0) or off (1 or 2). What the two rails feed is not known. */
void pmu_set_rail_state(unsigned char *obj, unsigned int rail, unsigned int state)
{
    if (rail > 1u)
        return;
    if (state > 2u)
        return;
    obj[rail + 0x56] = (unsigned char)state;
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

void pmu_rails_off(unsigned char *ctx)
{
    pmu_set_rail_state(ctx, 0, 2);
    pmu_set_rail_state(ctx, 1, 2);
}

/* PMU driver ioctl dispatcher (cmds 1, 7, 100..103, 1001..1038). */
void pmu_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    unsigned int wrap = drv[7];
    unsigned char *ctx = *(unsigned char **)(wrap + 76);

    req[2] = 0u;
    switch (cmd) {
    case 1u:
        ctx[84] = ((*(volatile unsigned int *)0x90140030u & 0x10u) != 0u) ? 6u : 14u;
        ctx[85] = 14u;
        pmu_install_sleep_code((void *)0xA4028BDCu, (void *)0xA4029088u);
        pmu_set_rail_state(ctx, 0u, 2u);
        pmu_set_rail_state(ctx, 1u, 2u);
        rtos_set_idle_cb(idle_enter_cb);
        rtos_set_switch_cb(idle_exit_cb);
        pmu_prepare_sleep();
        *(volatile unsigned int *)0x9014083Cu = (*(volatile unsigned int *)0x9014083Cu & 0xF0FFFFFFu) | 0x04000000u;
        *(volatile unsigned int *)0x9014083Cu = (*(volatile unsigned int *)0x9014083Cu & 0x0FFFFFFFu) | 0x40000000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFFFF0u) | 0x00000004u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFFF0Fu) | 0x00000040u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFF0FFu) | 0x00000400u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFF0FFFu) | 0x00004000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFF0FFFFu) | 0x00040000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFF0FFFFFu) | 0x00400000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xF0FFFFFFu) | 0x04000000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0x0FFFFFFFu) | 0x40000000u;
        break;
    case 7u:
        break;
    case 100u:
        vic_save_state();
        *(unsigned int *)(ctx + 56) = vic_get_intenable();
        vic_clear_all_irqs();
        vic_select_irq(16);
        vic_enable_irq(16);
        break;
    case 101u:
        vic_restore_state();
        vic_disable_irq(16);
        vic_set_intenable(*(unsigned int *)(ctx + 56));
        break;
    case 102u:
        vic_enable_irq(16);
        break;
    case 103u:
        TCT_Protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_get_busy_level(ctx);
        TCT_Unprotect();
        break;
    case 1001u:
        pmu_periph_off(ctx, (unsigned char)req[3]);
        break;
    case 1002u:
        pmu_periph_on(ctx, (unsigned char)req[3]);
        break;
    case 1003u:
        req[3] = pmu_periph_is_off(ctx, (unsigned char)req[3]);
        break;
    case 1004u:
        pmu_rails_off(ctx);
        break;
    case 1005u:
        pmu_wakeup_enable(ctx, (unsigned char)req[3]);
        break;
    case 1006u:
        pmu_wakeup_disable(ctx, (unsigned char)req[3]);
        break;
    case 1007u:
        req[3] = pmu_find_wakeup_source(ctx);
        break;
    case 1008u:
        pmu_wakeup_ack(ctx, (unsigned char)req[3]);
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
        req[3] = pmu_get_clock_freq(1);
        break;
    case 1019u:
        req[3] = pmu_get_clock_freq(2);
        break;
    case 1020u:
        req[3] = pmu_get_clock_freq(3);
        break;
    case 1021u:
        req[3] = pmu_get_clock_freq(4);
        break;
    case 1022u:
        req[3] = *(volatile unsigned int *)0x90140030u;
        break;
    case 1023u:
        pmu_set_818_bit4(ctx, (unsigned char)req[3]);
        break;
    case 1024u:
        req[3] = ctx[84];
        break;
    case 1025u:
        pmu_set_mode(ctx, (unsigned char)req[3]);
        break;
    case 1026u:
        req[3] = pmu_apply_pending_freq(ctx);
        break;
    case 1027u:
        req[3] = pmu_enter_sleep_mode(ctx, (unsigned char)req[3]);
        break;
    case 1028u:
        pmu_restore_clocks(ctx);
        break;
    case 1029u:
        req[3] = 6u;
        break;
    case 1030u:
        req[3] = 5u;
        break;
    case 1031u:
        req[3] = pmu_get_810_bit0();
        break;
    case 1032u:
        req[3] = (*(volatile unsigned int *)0x90140810u & 0x10u) >> 4;
        break;
    case 1033u:
        *(volatile unsigned int *)0x90140020u = 128u;
        break;
    case 1034u:
        req[3] = pmu_get_on_key_level();
        break;
    case 1036u:
        pmu_set_804_bit8();
        break;
    case 1037u:
        pmu_clear_804_bit8();
        break;
    case 1035u:
        if (req[6] != 0u)
            pmu_set_800_mode((unsigned char)req[3]);
        else
            pmu_clr_800_mode((unsigned char)req[3]);
        break;
    case 1013u:
        TCT_Protect((void *)(wrap + 28u));
        pmu_set_rail_state(ctx, (unsigned char)req[3], (unsigned char)req[4]);
        TCT_Unprotect();
        break;
    case 1014u:
        TCT_Protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_get_rail_state(ctx, (unsigned char)req[3]);
        TCT_Unprotect();
        break;
    case 1038u:
        pmu_set_830_834_field(ctx, (unsigned char)req[3], (unsigned char *)req[4]);
        break;
    case 1017u:
        pmu_prepare_sleep();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* name of a wake-up source. */
unsigned int pmu_wakeup_source_name(unsigned int idx)
{
    if (idx <= 16u)
        return g_pmu_wakeup_names[idx];
    return (unsigned int)"**unknown**";
}

/* while set, clock_get_* read the registers directly. Used before the PMU driver is running. */
void pmu_set_direct_clock_reads(unsigned int val) { g_pmu_client = val; }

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
void pmu_install_sleep_code(void *dst, void *end)
{
    unsigned int len = (unsigned int)end - (unsigned int)dst;
    unsigned int old;

    memcpy(dst, (const void *)0x00023718u, len);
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
        :: "r"(&g_init_tbl_end) : "r0", "cc", "memory"
    );
    TCT_Control_Interrupts(old);
}

unsigned int clock_read_apb(void) { return pmu_get_clock_freq(3); }

unsigned int clock_read_ahb(void) { return pmu_get_clock_freq(2); }

unsigned int clock_read_cpu(void) { return pmu_get_clock_freq(1); }
