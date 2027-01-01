#ifndef DMA_H
#define DMA_H

/* FTDMAC020 DMA controller. */

void dma_set_callback(int ch, void (*cb)(unsigned int flags, unsigned int arg), unsigned int arg);
void dma_ch_irq_handler(unsigned int ch);
void dma_hisr_delete(void);
int dma_hisr_init(void);
void dma_irq_dispatch(void);
void dma_hisr_trigger(void);
unsigned int dma_get_enabled(void);
unsigned int dma_is_busy(unsigned int ch);
void dma_start(unsigned int ch, unsigned int src, unsigned int dst, unsigned int len, void (*cb)(unsigned int flags, unsigned int arg), unsigned int arg);

#endif /* DMA_H */
