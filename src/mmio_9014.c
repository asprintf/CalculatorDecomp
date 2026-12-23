/* CFLAGS: -Os */
/* MMIO 0x90140000 controller helpers (0x00005F68..0x000062A8). */

struct Mmio9014 {
    unsigned int pad0[512];   /* +0x000..0x7FF */
    unsigned int reg_800;     /* +0x800 */
    unsigned int reg_804;     /* +0x804 */
    unsigned int reg_808;     /* +0x808 */
    unsigned int reg_80c;     /* +0x80C */
    unsigned int reg_810;     /* +0x810 */
    unsigned int pad1[17];    /* +0x814..0x857 */
    unsigned int reg_858;     /* +0x858 */
};

extern volatile struct Mmio9014 g_mmio_9014;

int mmio_9014_check_bits_2_3(void)
{
    if ((g_mmio_9014.reg_858 & 0x0CU) == 0x0CU)
        return 1;
    return 0;
}

int mmio_9014_check_bits_4_5(void)
{
    if ((g_mmio_9014.reg_858 & 0x30U) == 0x30U)
        return 1;
    return 0;
}

void mmio_9014_clear_0(void)
{
    (*(volatile unsigned int *)(&g_mmio_9014)) = 0xFFFFFFFFU;
}

unsigned int mmio_9014_get_810_bit8(void)
{
    return (g_mmio_9014.reg_810 & 0x100U) >> 8;
}

unsigned int mmio_9014_inc_clamp_32(unsigned int v)
{
    if (v <= 32U)
        v++;
    return v;
}

unsigned int mmio_9014_dec_floor_3(unsigned int v)
{
    if (v > 3U)
        v--;
    return v;
}

unsigned int mmio_9014_get_810_bit0(void)
{
    return g_mmio_9014.reg_810 & 1U;
}

void mmio_9014_set_804_bit8(void)
{
    g_mmio_9014.reg_804 |= 0x100U;
}

void mmio_9014_clear_804_bit8(void)
{
    g_mmio_9014.reg_804 &= ~0x100U;
}
