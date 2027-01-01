/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* FTDMAC020 DMA controller. */

#include "dma.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"
#include "vic.h"

/* Registers of the Faraday FTDMAC020, a relative of the ARM PL080. Each bit is one channel. */
struct DmaChannel {
    unsigned int csr;               /* +0x00: DMA_CSR_* */
    unsigned int cfg;               /* +0x04: DMA_CFG_* */
    unsigned int src;               /* +0x08 */
    unsigned int dst;               /* +0x0C */
    unsigned int next;              /* +0x10: linked list, not used here */
    unsigned int size;              /* +0x14: in units of the source width */
    unsigned int pad_18[2];         /* +0x18 */
};

struct DmaRegs {
    unsigned int int_status;        /* +0x00 */
    unsigned int int_done;          /* +0x04: transfer finished */
    unsigned int int_done_clear;    /* +0x08 */
    unsigned int int_error;         /* +0x0C: errors in bits 0-7, aborts in bits 16-23 */
    unsigned int int_error_clear;   /* +0x10: the same layout */
    unsigned int raw_done;          /* +0x14 */
    unsigned int raw_error;         /* +0x18 */
    unsigned int enabled;           /* +0x1C */
    unsigned int busy;              /* +0x20 */
    unsigned int ctrl;              /* +0x24: bit 0 switches the controller on */
    unsigned int pad_28[54];
    struct DmaChannel ch[6];        /* +0x100 */
};

#define DMA ((volatile struct DmaRegs *)0xBC000000u)

/* One register of channel n. The ROM works out each address on its own, which DMA->ch[n].reg does not give. */
#define DMA_CH(n, reg) \
    (*(volatile unsigned int *)((unsigned int)&DMA->ch[0].reg + (n) * sizeof(struct DmaChannel)))

#define DMA_CSR_ENABLE         0x00000001u
#define DMA_CSR_DST_AHB1       0x00000002u
#define DMA_CSR_SRC_AHB1       0x00000004u
#define DMA_CSR_HANDSHAKE      0x00000080u    /* paced by a peripheral */
#define DMA_CSR_DST_WIDTH      0x00000700u
#define DMA_CSR_DST_WIDTH_32   0x00000200u
#define DMA_CSR_SRC_WIDTH      0x00003800u
#define DMA_CSR_SRC_WIDTH_32   0x00001000u
#define DMA_CSR_SRC_BURST      0x00070000u

#define DMA_CFG_MASK_DONE      0x1u
#define DMA_CFG_MASK_ERROR     0x2u
#define DMA_CFG_MASK_ABORT     0x4u

/* Bits passed to the callback of a channel. */
#define DMA_RESULT_DONE        0x00000001u
#define DMA_RESULT_ABORT       0x00000100u
#define DMA_RESULT_ERROR       0x00010000u

struct DmaTbl {
    void (*cb[6])(unsigned int, unsigned int);
    unsigned int arg[6];
    unsigned int lock;
};

struct DmaTbl g_dma_callbacks = {{0}};

/* read the channel enable register. */
unsigned int dma_get_enabled(void)
{
    return DMA->enabled;
}

/* return 1 if channel ch is busy. */
unsigned int dma_is_busy(unsigned int ch)
{
    return (DMA->busy >> ch) & 1u;
}

/* set the callback and its argument of a channel. */
void dma_set_callback(int ch, void (*cb)(unsigned int flags, unsigned int arg), unsigned int arg)
{
    TCT_Protect(&g_dma_callbacks.lock);
    g_dma_callbacks.cb[ch] = cb;
    g_dma_callbacks.arg[ch] = arg;
    TCT_Unprotect();
}

/* start a 32-bit memory copy on channel ch; cb(flags, arg) runs when it ends. */
void dma_start(unsigned int ch, unsigned int src, unsigned int dst, unsigned int len,
               void (*cb)(unsigned int flags, unsigned int arg), unsigned int arg)
{
    dma_set_callback(ch, cb, arg);
    DMA_CH(ch, cfg) &= ~DMA_CFG_MASK_ABORT;
    DMA_CH(ch, cfg) &= ~DMA_CFG_MASK_ERROR;
    DMA_CH(ch, cfg) &= ~DMA_CFG_MASK_DONE;
    DMA_CH(ch, csr) |= DMA_CSR_SRC_AHB1;
    DMA_CH(ch, csr) |= DMA_CSR_DST_AHB1;
    DMA_CH(ch, csr) |= DMA_CSR_SRC_BURST;
    DMA_CH(ch, csr) = (DMA_CH(ch, csr) & ~DMA_CSR_SRC_WIDTH) | DMA_CSR_SRC_WIDTH_32;
    DMA_CH(ch, csr) = (DMA_CH(ch, csr) & ~DMA_CSR_DST_WIDTH) | DMA_CSR_DST_WIDTH_32;
    DMA_CH(ch, csr) &= ~DMA_CSR_HANDSHAKE;
    DMA_CH(ch, src) = src;
    DMA_CH(ch, dst) = dst;
    DMA_CH(ch, size) = len >> 2;
    DMA_CH(ch, csr) |= DMA_CSR_ENABLE;
}

/* finish channel ch: run its callback with the result and clear its interrupts. */
void dma_ch_irq_handler(unsigned int ch)
{
    void (*cb)(unsigned int, unsigned int);
    unsigned int flags = 0;
    unsigned int arg = 0;
    unsigned int mask;

    TCT_Protect(&g_dma_callbacks.lock);
    cb = g_dma_callbacks.cb[ch];
    if (cb) {
        unsigned int done = DMA->int_done >> ch;
        unsigned int abort = DMA->int_error >> ch >> 16;
        unsigned int error = DMA->int_error >> ch;

        flags = (done & DMA_RESULT_DONE) | ((abort << 8) & DMA_RESULT_ABORT) | ((error << 16) & DMA_RESULT_ERROR);
        arg = g_dma_callbacks.arg[ch];
        g_dma_callbacks.cb[ch] = 0;
    }
    TCT_Unprotect();
    if (cb)
        cb(flags, arg);
    mask = 1u << ch;
    DMA->int_done_clear = mask | DMA->int_done_clear;
    DMA->int_error_clear = (mask << 16) | DMA->int_error_clear;
    DMA->int_error_clear = mask | DMA->int_error_clear;
}

/* disable the DMA controller and remove its interrupt handler. */
void dma_hisr_delete(void)
{
    void (*dummy)();
    DMA->ctrl &= ~1u;
    TCC_Delete_HISR(g_dma_hisr_obj);
    TCC_Register_LISR(vic_get_irq_bit(3u), 0, &dummy);
}

/* create DMA_HISR, register DMA LISR on IRQ 3, and unmask controller. */
int dma_hisr_init(void)
{
    void (*old)();
    int rc;

    rc = TCC_Create_HISR(g_dma_hisr_obj, "DMA_HISR", dma_irq_dispatch,
                      1u, g_dma_hisr_stack, 2048u);
    if (rc != 0)
        return rc;
    rc = TCC_Register_LISR((int)vic_get_irq_bit(3), dma_hisr_trigger, &old);
    if (rc != 0)
        return rc;
    vic_select_irq(3);
    vic_enable_irq(3);
    DMA->ctrl = 1u;
    return 0;
}

/* DMA IRQ dispatch — handle active channels 0..5, re-enable IRQ 3. */
void dma_irq_dispatch(void)
{
    unsigned int status = DMA->int_status;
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
