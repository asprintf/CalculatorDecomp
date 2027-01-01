#ifndef VIC_H
#define VIC_H

/* PL190 VIC interrupt controller helpers (src/platform/vic.c). */

void vic_enable_irq(unsigned int idx);
void vic_select_irq(unsigned int idx);
void vic_disable_irq(unsigned int idx);
unsigned int vic_get_irq_bit(unsigned int idx);
unsigned int vic_get_intenable(void);
void vic_set_intenable(unsigned int mask);
void vic_clear_all_irqs(void);

#endif /* VIC_H */
