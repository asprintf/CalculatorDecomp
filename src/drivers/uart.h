#ifndef UART_H
#define UART_H

/* PL011 UART access: interrupts, FIFOs, line setup and formatted output. */

#include <stdarg.h>

/* Registers of the ARM PL011, as word indexes. */
#define UART_DR    (0x00 / 4)    /* data, with UART_DR_* error bits */
#define UART_ECR   (0x04 / 4)    /* write to clear errors */
#define UART_FR    (0x18 / 4)    /* UART_FR_* */
#define UART_IBRD  (0x24 / 4)    /* baud rate divisor */
#define UART_FBRD  (0x28 / 4)    /* its fraction, in 1/64 */
#define UART_LCRH  (0x2C / 4)    /* line control */
#define UART_CR    (0x30 / 4)    /* control */
#define UART_IFLS  (0x34 / 4)    /* FIFO levels that raise an interrupt */
#define UART_IMSC  (0x38 / 4)    /* interrupt mask */
#define UART_MIS   (0x40 / 4)    /* masked interrupt status, UART_INT_* */
#define UART_ICR   (0x44 / 4)    /* interrupt clear */

#define UART_DR_FRAMING     0x100u
#define UART_DR_PARITY      0x200u

#define UART_FR_BUSY        0x08u
#define UART_FR_RX_EMPTY    0x10u
#define UART_FR_TX_FULL     0x20u

#define UART_LCRH_FIFO      0x10u
#define UART_LCRH_8BIT      0x60u

#define UART_CR_ENABLE      0x001u
#define UART_CR_TX          0x100u
#define UART_CR_RX          0x200u

#define UART_INT_RX         0x10u
#define UART_INT_TX         0x20u
#define UART_INT_RX_TIMEOUT 0x40u
#define UART_INT_ALL        0x7FFu

struct SerialPriv;

void uart_hisr_handler(void);
int uart_slot_init_irq(unsigned int ch, unsigned int irq);
int console_vprintf_ch(unsigned int ch, const char *fmt, va_list ap);
int console_printf(const char *fmt, ...);
void uart_clear_stats(struct SerialPriv *uart);
void uart_deinit(struct SerialPriv *uart);
int uart_tx_empty(struct SerialPriv *uart);
int uart_rx_has_data(struct SerialPriv *uart);
void uart_tx_unlock(struct SerialPriv *uart);
int uart_tx_lock(struct SerialPriv *uart);
int uart_write_buf(struct SerialPriv *uart, const unsigned char *buf, unsigned int len);
int uart_write_byte(struct SerialPriv *uart, unsigned char b);
int uart_write_str(struct SerialPriv *uart, const char *s);
int uart_read_byte(struct SerialPriv *uart, unsigned char *out);
int uart_init(struct SerialPriv *uart);
void uart_save_regs(struct SerialPriv *uart);
int uart_tx_write_buf(struct SerialPriv *uart, const unsigned char *buf, unsigned int len);
void uart_irq_disable(struct SerialPriv *uart);
void uart_irq_enable(struct SerialPriv *uart);
void uart_irq_dispatch(unsigned int irq_bit);
void uart_rx_drain_fifo(struct SerialPriv *uart);
void uart_tx_pump_fifo(struct SerialPriv *uart);
int console_printf_ch(unsigned int ch, const char *fmt, ...);
void thunk_uart_restore_regs(struct SerialPriv *uart);
void uart_reset_stats_save(struct SerialPriv *uart);
int uart_rx_empty(struct SerialPriv *uart);
int uart_set_baud_divisor(struct SerialPriv *uart);
void uart_restore_regs(struct SerialPriv *uart);
int uart_tx_enqueue_byte(struct SerialPriv *uart, unsigned char ch);
int uart_hw_configure(struct SerialPriv *uart);

#endif /* UART_H */
