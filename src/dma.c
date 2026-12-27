/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing -fno-tree-ter -fno-tree-reassoc */
/* FTDMAC020 DMA channel IRQ dispatcher (0x00016864). */

#include "drv.h"
#include "nucleus/nucleus.h"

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
