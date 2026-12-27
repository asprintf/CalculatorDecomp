/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Dispatch/callback table helpers (0x0001357C..0x000135EC). */

struct IrqTable {
    unsigned int defaults[2];     /* +0x00..0x07 */
    unsigned int handlers[38];    /* +0x08..0x9F */
};

extern struct IrqTable g_irq_table;

void irq_table_set_default(unsigned int idx, unsigned int fn)
{
    if (idx <= 1U)
        g_irq_table.defaults[idx] = fn;
}

unsigned int irq_table_get_default(unsigned int idx)
{
    if (idx > 1U)
        return 0;
    return g_irq_table.defaults[idx];
}

void irq_table_set_handler(unsigned int idx, unsigned int fn)
{
    if (idx <= 37U)
        (*(struct IrqTable *)((unsigned char *)&g_irq_table + idx * 4U)).handlers[0] = fn;
}

unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback)
{
    unsigned int fn = 0;

    if (idx <= 37U)
        fn = (*(struct IrqTable *)((unsigned char *)&g_irq_table + idx * 4U)).handlers[0];
    if (fn == 0 && fallback <= 1U)
        fn = g_irq_table.defaults[fallback];
    return fn;
}
