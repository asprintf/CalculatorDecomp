/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing -fno-tree-ter -fno-tree-reassoc */
/* FTDMAC020 DMA channel IRQ dispatcher (0x00016864). */

#include "rom_misc.h"
#include "drv.h"
#include "nucleus/nucleus.h"

extern unsigned char g_dma_hisr_stack_eedc[];
extern unsigned int g_dma_hisr_obj[];

struct DmaTbl {
    void (*cb[6])(unsigned int, unsigned int);
    unsigned int arg[6];
    unsigned int lock;
};

/* 0x00016864: FTDMAC020 channel IRQ dispatcher (0xBC000000). */
void dma_ch_irq_handler(unsigned int ch)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    struct DmaTbl *tbl = (struct DmaTbl *)g_nu_ee4c;
    void (*cb)(unsigned int, unsigned int);
    unsigned int flags = 0;
    unsigned int arg = 0;
    unsigned int mask;

    rtos_protect(&tbl->lock);
    cb = tbl->cb[ch];
    if (cb) {
        unsigned int tc = dma[0x04 / 4];
        unsigned int err_a = dma[0x0C / 4];
        unsigned int err_b = dma[0x0C / 4];
        flags = (((err_b >> ch) << 16) & 0x10000u)
              | ((tc >> ch) & 1u)
              | (((err_a >> ch) >> 8) & 0x100u);
        arg = tbl->arg[ch];
        tbl->cb[ch] = 0;
    }
    rtos_unprotect();
    if (cb)
        cb(flags, arg);
    mask = 1u << ch;
    dma[0x08 / 4] = mask | dma[0x08 / 4];
    dma[0x10 / 4] = (mask << 16) | dma[0x10 / 4];
    dma[0x10 / 4] = mask | dma[0x10 / 4];
}

/* 0x0001695C: create DMA_HISR, register DMA LISR on IRQ 3, and unmask controller. */
int dma_hisr_init(void)
{
    unsigned int old;
    int rc;

    rc = Hisr_Create((unsigned char *)g_dma_hisr_obj, "DMA_HISR", (unsigned int)dma_irq_dispatch,
                      1u, (unsigned int)g_dma_hisr_stack_eedc, 2048u);
    if (rc != 0)
        return rc;
    rc = Lisr_Register((int)vic_get_irq_bit(3), (unsigned int)dma_hisr_trigger, &old);
    if (rc != 0)
        return rc;
    vic_select_irq(3);
    vic_enable_irq(3);
    *(volatile unsigned int *)0xBC000024u = 1u;
    return 0;
}


/* 0x00016924: DMA HISR init — disable DMA INT, create HISR, register IRQ 3. */
void dma_hisr_create(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int dummy;
    dma[0x24 / 4] &= ~1u;
    nu_delete_obj_b478(g_dma_hisr_obj);
    Lisr_Register(vic_get_irq_bit(3u), 0, &dummy);
}


/* 0x000169E4: DMA IRQ dispatch — handle active channels 0..5, re-enable IRQ 3. */
void dma_irq_dispatch(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int status = dma[0];
    unsigned int ch;

    for (ch = 0; ch < 6; ch++) {
        unsigned int mask = 1u << ch;
        if (status & mask)
            dma_ch_irq_handler((unsigned char)ch);
    }
    vic_enable_irq(3u);
}

