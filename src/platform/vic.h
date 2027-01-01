#ifndef VIC_H
#define VIC_H

/* PL190 interrupt controller. */

/* VIC source for each logical interrupt (31 = unused): the table in use and both variants. */
struct VicIrqMap {
    const unsigned int *active;
    unsigned int old[30];
    unsigned int cx2[30];
};

extern struct VicIrqMap g_vic_irq_map;

void vic_save_state(void);
void vic_restore_state(void);
void vic_enable_irq(unsigned int idx);
void vic_select_irq(unsigned int idx);
void vic_disable_irq(unsigned int idx);
unsigned int vic_get_irq_bit(unsigned int idx);
unsigned int vic_get_intenable(void);
void vic_set_intenable(unsigned int mask);
void vic_clear_all_irqs(void);
void vic_choose_irq_map(void);
void vic_init_irq_map(void);
void vic_select_fiq(unsigned int idx);
void vic_softint_set(unsigned int idx);
void vic_softint_clear(unsigned int idx);
unsigned int vic_get_periph_id(void);
unsigned int vic_raw_pending(unsigned int idx);

#endif /* VIC_H */
