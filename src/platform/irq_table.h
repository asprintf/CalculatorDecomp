#ifndef IRQ_TABLE_H
#define IRQ_TABLE_H

/* Interrupt handler table. */

void irq_table_set_default(unsigned int idx, unsigned int fn);
void irq_table_set_handler(unsigned int idx, unsigned int fn);
unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback);

#endif /* IRQ_TABLE_H */
