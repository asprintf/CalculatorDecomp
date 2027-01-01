/* CFLAGS: -Os */
/* VIC interrupt controller helpers. */

#include "vic.h"

#define VIC_BASE       0xDC000000U
#define VIC_INTSELECT  (*(volatile unsigned int *)(VIC_BASE + 0x0CU))
#define VIC_INTENABLE  (*(volatile unsigned int *)(VIC_BASE + 0x10U))
#define VIC_INTENCLEAR (*(volatile unsigned int *)(VIC_BASE + 0x14U))

#define VIC_RAWINTR    (*(volatile unsigned int *)(VIC_BASE + 0x08U))
#define VIC_SOFTINT    (*(volatile unsigned int *)(VIC_BASE + 0x18U))
#define VIC_SOFTINTCLR (*(volatile unsigned int *)(VIC_BASE + 0x1CU))
#define VIC_PERIPHID   ((volatile unsigned int *)(VIC_BASE + 0xFE0U))

extern const unsigned int *g_vic_irq_map;

/* enable VIC interrupt line mapped by logical index idx. */
void vic_enable_irq(unsigned int idx)
{
    VIC_INTENABLE = 1U << g_vic_irq_map[idx];
}

/* route VIC interrupt line idx to IRQ (clear FIQ select bit). */
void vic_select_irq(unsigned int idx)
{
    VIC_INTSELECT &= ~(1U << g_vic_irq_map[idx]);
}

/* disable VIC interrupt line mapped by logical index idx. */
void vic_disable_irq(unsigned int idx)
{
    VIC_INTENCLEAR = 1U << g_vic_irq_map[idx];
}

/* return hardware VIC bit number for logical index idx. */
unsigned int vic_get_irq_bit(unsigned int idx)
{
    return g_vic_irq_map[idx];
}

/* return current VIC INTENABLE bitmask. */
unsigned int vic_get_intenable(void)
{
    return VIC_INTENABLE;
}

/* write VIC INTENABLE bitmask. */
void vic_set_intenable(unsigned int mask)
{
    VIC_INTENABLE = mask;
}

/* mask all 32 VIC interrupt lines via INTENCLEAR. */
void vic_clear_all_irqs(void)
{
    VIC_INTENCLEAR = 0xFFFFFFFFU;
}

/* route VIC interrupt line idx to FIQ. */
void vic_select_fiq(unsigned int idx)
{
    VIC_INTSELECT |= 1U << g_vic_irq_map[idx];
}

/* raise interrupt line idx from software. */
void vic_softint_set(unsigned int idx)
{
    VIC_SOFTINT = 1U << g_vic_irq_map[idx];
}

/* clear a software interrupt on line idx. */
void vic_softint_clear(unsigned int idx)
{
    VIC_SOFTINTCLR = 1U << g_vic_irq_map[idx];
}

/* read the PL190 peripheral ID from its four byte registers. */
unsigned int vic_get_periph_id(void)
{
    unsigned int id3 = VIC_PERIPHID[3];
    unsigned int id2 = VIC_PERIPHID[2];
    unsigned int id1 = VIC_PERIPHID[1];
    unsigned int id0 = VIC_PERIPHID[0];

    return (id0 & 0xFFU) | (id3 << 24) | ((id2 & 0xFFU) << 16) | ((id1 & 0xFFU) << 8);
}

/* return the raw interrupt state bit of line idx, before masking. */
unsigned int vic_raw_pending(unsigned int idx)
{
    return VIC_RAWINTR & (1U << g_vic_irq_map[idx]);
}
