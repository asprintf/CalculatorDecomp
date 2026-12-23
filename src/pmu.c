/* CFLAGS: -Os */
/* Aladdin PMU (Power Management Unit) helpers @ 0x90140000 (0x00005F68..0x000062A8). */

struct AladdinPmu {
    unsigned int wakeup_reason;  /* +0x000: R/W1C wakeup reason */
    unsigned int pad0[7];        /* +0x004..0x01F */
    unsigned int ctrl;           /* +0x020: bit 1 = sleep & reset at 0x0 */
    unsigned int pad1[3];        /* +0x024..0x02F */
    unsigned int clk_trig;       /* +0x030: clocks? triggers interrupt */
    unsigned int pad2[7];        /* +0x034..0x04F */
    unsigned int periph_disable; /* +0x050: disable bus access to peripherals */
    unsigned int pad3[3];        /* +0x054..0x05F */
    unsigned int periph_dis2;    /* +0x060: secondary disable register? */
    unsigned int pad4[24];       /* +0x064..0x0C3 */
    unsigned int reg_0c4;        /* +0x0C4: unknown (W) */
    unsigned int pad5[462];      /* +0x0C8..0x7FF */
    unsigned int reg_800;        /* +0x800: unknown (R/W) */
    unsigned int reg_804;        /* +0x804: unknown (R/W) */
    unsigned int efuse0;         /* +0x808: efuse value (R) */
    unsigned int efuse1;         /* +0x80C: efuse value (R) */
    unsigned int reg_810;        /* +0x810 */
    unsigned int pad6[15];       /* +0x814..0x84F */
    unsigned int reg_850;        /* +0x850 */
    unsigned int reg_854;        /* +0x854 */
    unsigned int reg_858;        /* +0x858 */
};

extern volatile struct AladdinPmu g_pmu;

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
