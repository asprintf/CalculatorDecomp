/* CFLAGS: -Os -fno-tree-ter -fno-tree-reassoc */
/* FTDMAC020 DMA controller. */

#include "dma.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"
#include "vic.h"

#define DMA_CH_REG(ch, off) (*(volatile unsigned int *)(0xBC000100u + (off) + (ch) * 0x20u))
#define DMA_CH_CSR(ch)  DMA_CH_REG(ch, 0x00u)
#define DMA_CH_CFG(ch)  DMA_CH_REG(ch, 0x04u)
#define DMA_CH_SRC(ch)  DMA_CH_REG(ch, 0x08u)
#define DMA_CH_DST(ch)  DMA_CH_REG(ch, 0x0Cu)
#define DMA_CH_SIZE(ch) DMA_CH_REG(ch, 0x14u)

struct DmaTbl {
    void (*cb[6])(unsigned int, unsigned int);
    unsigned int arg[6];
    unsigned int lock;
};

extern unsigned char g_dma_hisr_stack[];
extern unsigned int g_dma_hisr_obj[];

/* read the channel enable register. */
unsigned int dma_get_enabled(void)
{
    return *(volatile unsigned int *)0xBC00001Cu;
}

/* return 1 if channel ch is busy. */
unsigned int dma_is_busy(unsigned int ch)
{
    return (*(volatile unsigned int *)0xBC000020u >> ch) & 1u;
}

/* atomically store (a, b) into g_nu_ee4c under protection lock. */
void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b)
{
    volatile unsigned int *p = g_nu_ee4c;
    TCT_Protect((void *)(p + 12));
    p[idx + 6] = b;
    p[idx] = a;
    TCT_Unprotect();
}

/* start a 32-bit memory copy on channel ch; cb(flags, arg) runs when it ends. */
void dma_start(unsigned int ch, unsigned int src, unsigned int dst, unsigned int len,
               unsigned int cb, unsigned int arg)
{
    nu_set_pair_ee4c(ch, cb, arg);
    DMA_CH_CFG(ch) &= ~4u;
    DMA_CH_CFG(ch) &= ~2u;
    DMA_CH_CFG(ch) &= ~1u;
    DMA_CH_CSR(ch) |= 4u;
    DMA_CH_CSR(ch) |= 2u;
    DMA_CH_CSR(ch) |= 0x70000u;
    DMA_CH_CSR(ch) = (DMA_CH_CSR(ch) & ~0x3800u) | 0x1000u;
    DMA_CH_CSR(ch) = (DMA_CH_CSR(ch) & ~0x700u) | 0x200u;
    DMA_CH_CSR(ch) &= ~0x80u;
    DMA_CH_SRC(ch) = src;
    DMA_CH_DST(ch) = dst;
    DMA_CH_SIZE(ch) = len >> 2;
    DMA_CH_CSR(ch) |= 1u;
}

/* FTDMAC020 channel IRQ dispatcher (0xBC000000). */
void dma_ch_irq_handler(unsigned int ch)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    struct DmaTbl *tbl = (struct DmaTbl *)g_nu_ee4c;
    void (*cb)(unsigned int, unsigned int);
    unsigned int flags = 0;
    unsigned int arg = 0;
    unsigned int mask;

    TCT_Protect(&tbl->lock);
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
    TCT_Unprotect();
    if (cb)
        cb(flags, arg);
    mask = 1u << ch;
    dma[0x08 / 4] = mask | dma[0x08 / 4];
    dma[0x10 / 4] = (mask << 16) | dma[0x10 / 4];
    dma[0x10 / 4] = mask | dma[0x10 / 4];
}

/* DMA HISR init — disable DMA INT, create HISR, register IRQ 3. */
void dma_hisr_create(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int dummy;
    dma[0x24 / 4] &= ~1u;
    TCC_Delete_HISR(g_dma_hisr_obj);
    TCC_Register_LISR(vic_get_irq_bit(3u), 0, &dummy);
}

/* create DMA_HISR, register DMA LISR on IRQ 3, and unmask controller. */
int dma_hisr_init(void)
{
    unsigned int old;
    int rc;

    rc = TCC_Create_HISR((unsigned char *)g_dma_hisr_obj, "DMA_HISR", (unsigned int)dma_irq_dispatch,
                      1u, (unsigned int)g_dma_hisr_stack, 2048u);
    if (rc != 0)
        return rc;
    rc = TCC_Register_LISR((int)vic_get_irq_bit(3), (unsigned int)dma_hisr_trigger, &old);
    if (rc != 0)
        return rc;
    vic_select_irq(3);
    vic_enable_irq(3);
    *(volatile unsigned int *)0xBC000024u = 1u;
    return 0;
}

/* DMA IRQ dispatch — handle active channels 0..5, re-enable IRQ 3. */
void dma_irq_dispatch(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int status = dma[0];
    unsigned int ch;

    for (ch = 0; ch < 6; ch++) {
        unsigned int mask = 1u << ch;
        if (status & mask)
            dma_ch_irq_handler(ch & 0xFFu);
    }
    vic_enable_irq(3u);
}

/* mask DMA IRQ 3 and activate DMA_HISR. */
void dma_hisr_trigger(void)
{
    vic_disable_irq(3);
    TCT_Activate_HISR(g_dma_hisr_obj);
}
