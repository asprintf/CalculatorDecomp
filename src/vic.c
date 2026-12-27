/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* VIC interrupt controller helpers (0x00013308..0x00013424). */

#include "vic.h"

#define VIC_BASE       0xDC000000U
#define VIC_INTSELECT  (*(volatile unsigned int *)(VIC_BASE + 0x0CU))
#define VIC_INTENABLE  (*(volatile unsigned int *)(VIC_BASE + 0x10U))
#define VIC_INTENCLEAR (*(volatile unsigned int *)(VIC_BASE + 0x14U))

extern const unsigned int *g_vic_irq_map;

void vic_enable_irq(unsigned int idx)
{
    VIC_INTENABLE = 1U << g_vic_irq_map[idx];
}

void vic_select_irq(unsigned int idx)
{
    VIC_INTSELECT &= ~(1U << g_vic_irq_map[idx]);
}

void vic_disable_irq(unsigned int idx)
{
    VIC_INTENCLEAR = 1U << g_vic_irq_map[idx];
}

unsigned int vic_get_irq_bit(unsigned int idx)
{
    return g_vic_irq_map[idx];
}

unsigned int vic_get_intenable(void)
{
    return VIC_INTENABLE;
}

void vic_set_intenable(unsigned int mask)
{
    VIC_INTENABLE = mask;
}

void vic_clear_all_irqs(void)
{
    VIC_INTENCLEAR = 0xFFFFFFFFU;
}
