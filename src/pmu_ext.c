/* CFLAGS: -Os */
/* Aladdin PMU (0x90140000) additional helper functions. */

#include "nucleus/nucleus.h"
#include "pmu.h"

extern unsigned int clock_calc_5e24(unsigned int cfg);
extern unsigned int pmu_pll_idx_to_code(int idx);
extern int sram_veneer_1fc50(int a, int b);

/* 0x00005F10: check if peripheral bit described by map[idx] is disabled (1=disabled/none). */
int pmu_is_periph_disabled(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return 1;
    if (b & 0x80u)
        return (g_pmu.periph_disable & (1u << (b & 0x7Fu))) == 0;
    return (g_pmu.periph_dis2 & (1u << b)) == 0;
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
    unsigned int i;

    for (i = 0; i < 17; i++) {
        unsigned char bit = map[i + 0x1D];
        if (bit != 0xFFu && (status & (1u << bit)) != 0)
            break;
    }
    return (unsigned char)i;
}

/* 0x00006020: find frequency band index for freq using g_pmu_freq_tbl. */
int pmu_find_freq_band(unsigned int freq)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (freq < g_pmu_freq_tbl[i].min_freq)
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
    return freq > 0x02FAF07Fu ? 0x22u : 0x11u;
}

/* 0x000060EC: pack PLL table entry into control word. */
unsigned int pmu_pack_pll_cfg(int idx)
{
    const struct PmuPllEntry *e = (const struct PmuPllEntry *)((const unsigned char *)g_pmu_freq_tbl + 0x48) + idx;
    return (e->en & 1u) | (e->div << 24) | 0x20300u | ((e->flag & 1u) << 4);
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
unsigned int pmu_get_table_6f48(unsigned int idx)
{
    if (idx <= 16u)
        return g_pmu_lut_6f48[idx];
    return (unsigned int)&g_pmu_default_6f48;
}

/* 0x00006F74: atomically clear mask bits in *reg under RTOS IRQ lock. */
void mmio_bic_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = rtos_control_interrupts(~0u);
    *reg &= ~mask;
    rtos_control_interrupts(old);
}

/* 0x00006F9C: atomically set mask bits in *reg under RTOS IRQ lock. */
void mmio_orr_locked(volatile unsigned int *reg, unsigned int mask)
{
    unsigned int old = rtos_control_interrupts(~0u);
    *reg |= mask;
    rtos_control_interrupts(old);
}

/* 0x0000638C: clear mapped peripheral disable bit atomically. */
void pmu_periph_enable_bit(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_bic_locked(&g_pmu.periph_disable, 1u << (b & 0x7Fu));
    else
        mmio_bic_locked(&g_pmu.periph_dis2, 1u << b);
}

/* 0x0000641C: set mapped peripheral disable bit atomically. */
void pmu_periph_disable_bit(const unsigned char *map, int idx)
{
    unsigned char b = map[idx];

    if (b == 0xFFu)
        return;
    if (b & 0x80u)
        mmio_orr_locked(&g_pmu.periph_disable, 1u << (b & 0x7Fu));
    else
        mmio_orr_locked(&g_pmu.periph_dis2, 1u << b);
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
void pmu_setup_8_c00(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0xC00u);
    mmio_orr_locked(reg, 0x01000000u);
}

/* 0x00006524 */
void pmu_setup_8_3000(void)
{
    volatile unsigned int *reg = (volatile unsigned int *)0x90140008u;
    mmio_bic_locked(reg, 0x3000u);
    mmio_orr_locked(reg, 0x01000000u);
}

/* 0x00006124: map clock frequency to a 2-bit code in bits 8-9 of cfg. */
unsigned int sub_00006124(unsigned int cfg)
{
    unsigned int v = clock_calc_5e24(cfg);
    unsigned int code;

    if (v > 0x02FAF07Fu) {
        if (v > 0x05F5E0FFu) {
            if (v > 0x0BEBC1FFu)
                code = 3;
            else
                code = 2;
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
void sub_000063C4(unsigned int base, int a2)
{
    unsigned int b = *(const unsigned char *)(base + a2 + 29);
    unsigned int w = *(const unsigned short *)(base + 62);
    unsigned int v = (~(1u << b)) & (w << 16);

    *(unsigned int *)(base + 60) = v;
    g_pmu.pad0[0] = v;
    if (a2 == 6)
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 8u);
    else if (a2 == 7)
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 0x20u);
}

/* 0x00006584: store PLL index at block+84 and apply PLL via SRAM hook. */
int sub_00006584(unsigned int ctx, int idx)
{
    unsigned int cfg = pmu_pack_pll_cfg(idx);
    unsigned int code = pmu_pll_idx_to_code(idx);

    *(unsigned char *)(ctx + 84) = (unsigned char)idx;
    return sram_veneer_1fc50((int)code, (int)cfg);
}
