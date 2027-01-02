/* CFLAGS: -Os -fstack-protector */
/* PL011 UART set-up. */

#include "uart.h"
#include "nucleus/nucleus.h"
#include "serial.h"

int uart_hw_configure(struct SerialPriv *uart)
{
    int saved = TCT_Control_Interrupts(-1);

    uart_set_baud_divisor(uart);
    uart->regs[UART_LCRH] = uart->line_84 | uart->word_len | uart->line_94 | UART_LCRH_FIFO;
    uart->regs[UART_ECR] = 0u;
    uart->regs[UART_IFLS] = 18u;
    uart->regs[UART_DR] = 0u;
    uart->regs[UART_CR] = uart->cr_bits | UART_CR_RX | UART_CR_TX | UART_CR_ENABLE;
    TCT_Control_Interrupts(saved);
    return 0;
}
