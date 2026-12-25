/* CFLAGS: -Os -fno-peephole2 */
/* Aladdin PMU (Power Management Unit) helpers @ 0x90140000 (0x00005F68..0x000062A8). */

#include "pmu.h"

int pmu_check_bits_2_3(void)
{
    if ((g_pmu.reg_858 & 0x0CU) == 0x0CU)
        return 1;
    return 0;
}

int pmu_check_bits_4_5(void)
{
    if ((g_pmu.reg_858 & 0x30U) == 0x30U)
        return 1;
    return 0;
}

void pmu_clear_wakeup(void)
{
    g_pmu.wakeup_reason = 0xFFFFFFFFU;
}

unsigned int pmu_get_810_bit8(void)
{
    return (g_pmu.reg_810 & 0x100U) >> 8;
}

unsigned int pmu_inc_clamp_32(unsigned int v)
{
    if (v <= 32U)
        v++;
    return v;
}

unsigned int pmu_dec_floor_3(unsigned int v)
{
    if (v > 3U)
        v--;
    return v;
}

unsigned int pmu_get_810_bit0(void)
{
    return g_pmu.reg_810 & 1U;
}

void pmu_set_804_bit8(void)
{
    g_pmu.reg_804 |= 0x100U;
}

void pmu_clear_804_bit8(void)
{
    g_pmu.reg_804 &= ~0x100U;
}

void pmu_prepare_sleep_6320(void)
{
    g_pmu.reg_850 = 0xFFFFFFFFU;
    g_pmu.reg_854 = 0xFFFFFFFFU;
    g_pmu.reg_854 &= ~(1U << 27);
    g_pmu.ctrl |= (1U << 10);
    g_pmu.reg_850 = 0xFFFFFFFFU;
    g_pmu.reg_854 = 0xFFFFFFFFU;
}
