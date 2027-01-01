/* CFLAGS: -Os */
/* Aladdin PMU (Power Management Unit) helpers @ 0x90140000. */

#include "pmu.h"

/* return 1 if both bits 2 and 3 are set in PMU reg 0x858. */
int pmu_check_bits_2_3(void)
{
    if ((g_pmu.reg_858 & 0x0CU) == 0x0CU)
        return 1;
    return 0;
}

/* return 1 if both bits 4 and 5 are set in PMU reg 0x858. */
int pmu_check_bits_4_5(void)
{
    if ((g_pmu.reg_858 & 0x30U) == 0x30U)
        return 1;
    return 0;
}

/* clear all pending PMU wakeup reason bits. */
void pmu_clear_wakeup(void)
{
    g_pmu.wakeup_reason = 0xFFFFFFFFU;
}

/* read bit 8 of PMU reg 0x810. */
unsigned int pmu_get_810_bit8(void)
{
    return (g_pmu.reg_810 & 0x100U) >> 8;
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
