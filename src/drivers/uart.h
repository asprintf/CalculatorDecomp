#ifndef UART_H
#define UART_H

/* PL011 UART access: interrupts, FIFOs, line setup and formatted output. */

#include <stdarg.h>

struct UartCtx;
struct UartIrqCtx;

void uart_hisr_handler(void);
int uart_slot_init_irq(unsigned int ch, unsigned int irq);
int console_vprintf_ch(unsigned int ch, const char *fmt, va_list ap);
int console_printf(const char *fmt, ...);
void clear_stats_48_64(unsigned int *p);
void uart_unlock_8778(unsigned char *ctx);
int uart_has_60(unsigned char *ctx);
int uart_not_has_44(unsigned char *ctx);
void thunk_release_sem_add8(unsigned char *p);
int thunk_obtain_sem_add8(unsigned char *p);
int thunk_uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len);
int uart_write_byte(void *ctx, unsigned char b);
int uart_write_str(void *ctx, const char *s);
int thunk_ringbuf_pop_add68(unsigned char *p, unsigned char *out);
int uart_tx_task(unsigned char *ctx);
void uart_save_regs(struct UartCtx *u);
int uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len);
void uart_irq_disable(struct UartIrqCtx *u);
void uart_irq_enable(struct UartIrqCtx *u);

#endif /* UART_H */
