#ifndef DMA_H
#define DMA_H

/* FTDMAC020 DMA controller. */

void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b);
void dma_ch_irq_handler(unsigned int ch);
void dma_hisr_create(void);
int dma_hisr_init(void);
void dma_irq_dispatch(void);
void dma_hisr_trigger(void);

#endif /* DMA_H */
