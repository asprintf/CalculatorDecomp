/* CFLAGS: -Os */
/* VIC interrupt controller helpers (0x00013308..0x00013424). */

#include "vic.h"

#define VIC_BASE       0xDC000000U
#define VIC_INTSELECT  (*(volatile unsigned int *)(VIC_BASE + 0x0CU))
#define VIC_INTENABLE  (*(volatile unsigned int *)(VIC_BASE + 0x10U))
#define VIC_INTENCLEAR (*(volatile unsigned int *)(VIC_BASE + 0x14U))

extern const unsigned int *g_vic_irq_map;

/* 0x00013308: enable VIC interrupt line mapped by logical index idx. */
void vic_enable_irq(unsigned int idx)
{
    VIC_INTENABLE = 1U << g_vic_irq_map[idx];
}

/* 0x00013354: route VIC interrupt line idx to IRQ (clear FIQ select bit). */
void vic_select_irq(unsigned int idx)
{
    VIC_INTSELECT &= ~(1U << g_vic_irq_map[idx]);
}

/* 0x0001337C: disable VIC interrupt line mapped by logical index idx. */
void vic_disable_irq(unsigned int idx)
{
    VIC_INTENCLEAR = 1U << g_vic_irq_map[idx];
}

/* 0x000133E8: return hardware VIC bit number for logical index idx. */
unsigned int vic_get_irq_bit(unsigned int idx)
{
    return g_vic_irq_map[idx];
}

/* 0x000133FC: return current VIC INTENABLE bitmask. */
unsigned int vic_get_intenable(void)
{
    return VIC_INTENABLE;
}

/* 0x00013408: write VIC INTENABLE bitmask. */
void vic_set_intenable(unsigned int mask)
{
    VIC_INTENABLE = mask;
}

/* 0x00013414: mask all 32 VIC interrupt lines via INTENCLEAR. */
void vic_clear_all_irqs(void)
{
    VIC_INTENCLEAR = 0xFFFFFFFFU;
}
