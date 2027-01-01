/* CFLAGS: -Os */
/* Aladdin PMU (0x90140000) additional helper functions. */

#include "drv.h"
#include "nucleus/nucleus.h"
#include "pmu.h"
#include "rom_misc.h"


/* 0x00005F10: check if peripheral bit described by map[idx] is disabled (1=disabled/none). */
int pmu_is_periph_disabled(const unsigned char *map, int idx)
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

/* 0x00005FA8 */
unsigned char pmu_get_tbl_byte_56(const unsigned char *base, int idx)
{
    return base[idx + 0x56];
}

/* 0x00005FB4: find first set wakeup status bit matching map[0..16]. */
unsigned char pmu_find_wakeup_bit(const unsigned char *map)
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

/* One object in the ROM: PLL rows directly follow the frequency rows (0x000205CC). */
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

/* 0x00006020: find frequency band index for freq using g_pmu_freq_tbl. */
int pmu_find_freq_band(unsigned int freq)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (freq < g_pmu_freq_tbl.entries[i].min_freq)
            break;
    }
    return i - 1;
}

/* 0x00006054: map clock frequency threshold to PMU code byte. */
unsigned int pmu_freq_to_code(unsigned int freq)
{
    if (freq > 0x13F7B1BFu) return 0x55u;
    if (freq > 0x0D1CEEFFu) return 0x44u;
    if (freq > 0x05F5E0FFu) return 0x33u;
    if (freq > 0x02FAF07Fu) return 0x22u;
    return 0x11u;
}

/* 0x000060EC: pack PLL table entry into control word. */
unsigned int pmu_pack_pll_cfg(int idx)
{
    const struct PmuFreqTbl *t = &g_pmu_freq_tbl;
    return (t->pll[idx].en & 1u) | (t->pll[idx].div << 24) | 0x20300u | ((t->pll[idx].flag & 1u) << 4);
}

/* 0x000061A4: update PMU+0x800 bits by mode id. */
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

/* 0x00006210: inverse update of PMU+0x800 bits by mode id. */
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

/* 0x000062AC: update bitfield in PMU+0x830 or PMU+0x834. */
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

/* 0x00006F48: lookup table string pointer or default string pointer. */
unsigned int pmu_get_table(unsigned int idx)
{
    if (idx <= 16u)
        return g_pmu_lut_6f48[idx];
    return (unsigned int)&g_pmu_default_6f48;
}

/* 0x00006F74: atomically clear mask bits in *reg under RTOS IRQ lock. */
void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    *reg &= ~mask;
    TCT_Control_Interrupts(old);
}

/* 0x00006F9C: atomically set mask bits in *reg under RTOS IRQ lock. */
void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    *reg |= mask;
    TCT_Control_Interrupts(old);
}

/* 0x0000638C: clear mapped peripheral disable bit atomically. */
void pmu_periph_enable_bit(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_bic_locked((volatile unsigned int *)0x90140050u, 1u << (b & ~0x80u));
    else
        mmio_bic_locked((volatile unsigned int *)0x90140060u, 1u << b);
}

/* 0x0000641C: set mapped peripheral disable bit atomically. */
void pmu_periph_disable_bit(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_orr_locked((volatile unsigned int *)0x90140050u, 1u << (b & ~0x80u));
    else
        mmio_orr_locked((volatile unsigned int *)0x90140060u, 1u << b);
}

/* 0x000064BC: set wakeup mask bit in PMU+0x00. */
void pmu_set_wakeup_mask_bit(const unsigned char *map, int idx)
{
    unsigned char bit = map[idx + 0x1D];
    mmio_orr_locked(&g_pmu.wakeup_reason, 1u << bit);
}

/* 0x000064D8: clear/set bit 4 of PMU+0x818. */
void pmu_set_818_bit4(int unused, int on)
{
    (void)unused;
    if (on == 1)
        mmio_bic_locked((volatile unsigned int *)0x90140818u, 0x10u);
    else
        mmio_orr_locked((volatile unsigned int *)0x90140818u, 0x10u);
}

/* 0x000064FC */

/* 0x00006124: map clock frequency to a 2-bit code in bits 8-9 of cfg. */
unsigned int pmu_encode_clk_freq_code(unsigned int cfg)
{
    unsigned int v = clock_calc_5e24(cfg);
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

/* 0x000063C4: write masked freq halfword to block+60 and PMU+0x04, then
 * clear PMU+0x08 bit 3 (mode 6) or bit 5 (mode 7) under IRQ lock. */
void pmu_clear_wakeup_mask_bit(unsigned int base, int a2)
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

/* 0x00006584: store PLL index at block+84 and apply PLL via SRAM hook. */
int pmu_select_pll_idx(unsigned int ctx, int idx)
{
    unsigned int cfg = pmu_pack_pll_cfg(idx);
    unsigned int code = pmu_pll_idx_to_code(idx);

    *(unsigned char *)(ctx + 84) = (unsigned char)idx;
    return sram_veneer_1fc50((int)code, (int)cfg);
}

/* 0x00005E54: query derived clock frequency by selector (1..4). */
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

/* 0x00006454: enable wakeup mask bit in base+60 and PMU+0x04, flag PMU+0x814, lock-orr PMU+0x08. */
void pmu_enable_wakeup_mask_bit(unsigned int base, int idx)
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

/* 0x000065B4: step PMU frequency divider up or down and apply via SRAM hook if active. */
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
        sram_veneer_1fc48(next, pmu_freq_to_code(clock_calc_5e24(next)));
    }
    return next;
}

/* 0x00006750: step PMU frequency down through g_pmu_freq_tbl to 0x04030003. */
void pmu_step_freq_down(unsigned int ctx)
{
    unsigned int cur = g_pmu.clk_trig;
    int band = pmu_find_freq_band(clock_calc_5e24(cur));

    if (cur != 0x04030003u) {
        int i;
        *(unsigned int *)(ctx + 80) = cur;
        for (i = band; i != 0; i--) {
            unsigned int val = g_pmu_freq_tbl.entries[i].pad1;
            sram_veneer_1fc48(val, pmu_freq_to_code(clock_calc_5e24(val)));
        }
        sram_veneer_1fc48(0x04030003u, pmu_freq_to_code(clock_calc_5e24(0x04030003u)));
    }
}

/* 0x000067E8: step PMU frequency up through g_pmu_freq_tbl to saved ctx+80. */
void pmu_step_freq_up(unsigned int ctx)
{
    unsigned int band = (unsigned int)pmu_find_freq_band(clock_calc_5e24(*(const unsigned int *)(ctx + 80)));
    unsigned int i;

    for (i = 1u; i <= band; i++) {
        unsigned int val = g_pmu_freq_tbl.entries[i].pad1;
        sram_veneer_1fc48(val, pmu_freq_to_code(clock_calc_5e24(val)));
    }
    sram_veneer_1fc48(*(const unsigned int *)(ctx + 80),
                      pmu_freq_to_code(clock_calc_5e24(*(const unsigned int *)(ctx + 80))));
}

/* 0x000075B8: TI_PMU_wakeupStatus — query drv15 cmd 0x3EF and return wakeup byte. */
unsigned char TI_PMU_wakeupStatus(void)
{
    unsigned int req[10];
    unsigned int name;

    req[0] = 0x3EFu;
    drv_ioctl((struct DrvObj *)drv_get_handle_15(), (struct DrvReq *)req);
    name = pmu_get_table(((unsigned char *)req)[12]);
    nop_ded8("../device/pmu/src/pmu.c", 171u, 0x0A000001u, 2u,
             "%s(): Woke up with %s.\r\n", "TI_PMU_wakeupStatus", name);
    return ((unsigned char *)req)[12];
}

struct PmuState {
    unsigned char pad[84];
    unsigned char cur;
    unsigned char target;
};

/* 0x00006630: step PMU band toward ctx+85 target, or select PLL idx if >= 6. */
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

/* 0x0000687C: execute PMU sleep/standby transition by mode (9, 10, 11). */
unsigned int pmu_enter_sleep_mode(unsigned int ctx, unsigned int mode)
{
    switch (mode) {
    case 9u:
        sram_veneer_1fc60();
        return 9u;
    case 10u:
        if (*(const unsigned char *)(ctx + 84) != 6u)
            pmu_step_freq_down(ctx);
        sram_veneer_1fc60();
        return 10u;
    case 11u:
        if (*(const unsigned char *)(ctx + 84) != 6u)
            pmu_step_freq_down(ctx);
        sram_veneer_1fc58();
        return 11u;
    default:
        return *(const unsigned char *)(ctx + 84);
    }
}

/* 0x000066C4: apply pending PMU frequency/PLL transition from ctx+85, clearing to 14. */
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

/* 0x00005F08 */
void pmu_nop_5f08(void) {}
/* 0x00005F0C */
void pmu_nop_5f0c(void) {}
