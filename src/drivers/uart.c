/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* PL011 UART access: interrupts, FIFOs, line setup and formatted output. */

#include "uart.h"
#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "serial.h"
#include "serial_client.h"
#include "vic.h"

struct UartIrqSlot {
    unsigned int irq;
    struct {
        unsigned int created[3];
        unsigned int id;          /* nonzero once created */
        unsigned char rest[68];
    } hisr;                       /* +0x04 */
    unsigned int ch;              /* +0x58 */
    unsigned char stack[256];     /* +0x5C */
    unsigned int active;          /* +0x15C */
};

extern struct UartIrqSlot g_uart_irq_slots[];

void uart_restore_regs(struct SerialPriv *uart);
int uart_hw_configure(struct SerialPriv *uart);

/* interrupt handler: mask the UART's interrupt and start its HISR. */
void uart_irq_dispatch(unsigned int irq_bit)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (irq_bit == vic_get_irq_bit((unsigned char)g_uart_irq_slots[i].irq)) {
            vic_disable_irq((unsigned char)g_uart_irq_slots[i].irq);
            if (g_uart_irq_slots[i].hisr.id)
                TCT_Activate_HISR(&g_uart_irq_slots[i].hisr);
        }
    }
}

/* move received bytes into the receive buffer and count errors. */
void uart_rx_drain_fifo(struct SerialPriv *uart)
{
    volatile unsigned int *regs;
    struct RingBuf *rb;
    unsigned int fr, dr;

    regs = uart->regs; rb = &uart->rx;
    while (((fr = regs[UART_FR]) & UART_FR_RX_EMPTY) == 0u) {
        dr = uart->regs[UART_DR];
        if (dr & (UART_DR_PARITY | UART_DR_FRAMING)) {
            uart->parity_errors += (dr >> 9) & 1u;
            uart->framing_errors += (dr >> 8) & 1u;
        } else {
            uart->overruns += (fr >> 11) & 1u;
            if (RingBuf_Push(rb, (unsigned char)(dr & 0xFFu)) != 0)
                uart->rx_dropped++;
        }
        regs = uart->regs;
    }
}

/* move bytes from the transmit buffer into the hardware FIFO. */
void uart_tx_pump_fifo(struct SerialPriv *uart)
{
    int saved = TCT_Control_Interrupts(-1);
    struct RingBuf *rb = &uart->tx;

    while ((uart->regs[UART_FR] & UART_FR_TX_FULL) == 0u) {
        unsigned char ch;
        if (RingBuf_Pop(rb, &ch) != 0)
            break;
        uart->regs[UART_DR] = ch;
    }
    TCT_Control_Interrupts(saved);
}

/* UART HISR handler — service RX/TX FIFOs and re-enable VIC IRQ. */
void uart_hisr_handler(void)
{
    unsigned char *hisr = (unsigned char *)TCC_Current_HISR_Pointer();
    struct Driver *drv = serial_get_handle(hisr[84]);
    struct SerialPriv *uart;
    volatile unsigned int *regs;
    unsigned int mis;

    if (!drv)
        return;
    uart = (struct SerialPriv *)drv->priv;
    regs = uart->regs;
    mis = regs[UART_MIS];
    if (mis != 0u) {
        regs[UART_ICR] = mis;
        if (mis & (UART_INT_RX | UART_INT_RX_TIMEOUT))
            uart_rx_drain_fifo(uart);
        if (mis & UART_INT_TX)
            uart_tx_pump_fifo(uart);
    }
    vic_enable_irq((unsigned char)uart->irq);
}

/* initialize UART channel slot HISR and register VIC IRQ handler. */
int uart_slot_init_irq(unsigned int ch, unsigned int irq)
{
    int rc;
    int old_int;
    void (*prev)();
    char name[8];

    if (ch > 1u)
        return -51;
    if (g_uart_irq_slots[ch].active != 0u)
        return 0;
    old_int = TCT_Control_Interrupts(-1);
    g_uart_irq_slots[ch].irq = irq;
    snprintf_wrapper(name, 8u, "uart_%d", ch + 1u);
    TCC_Create_HISR(&g_uart_irq_slots[ch].hisr, name, uart_hisr_handler, 2u,
                    g_uart_irq_slots[ch].stack, 256u);
    g_uart_irq_slots[ch].ch = ch;
    vic_select_irq((unsigned char)irq);
    rc = TCC_Register_LISR((int)vic_get_irq_bit((unsigned char)irq), uart_irq_dispatch, &prev);
    g_uart_irq_slots[ch].active = 1u;
    TCT_Control_Interrupts(old_int);
    return rc;
}

/* format and send print request (cmd 1002) to channel handle. */
int console_vprintf_ch(unsigned int ch, const char *fmt, va_list ap)
{
    struct DrvReq req;
    char *buf = 0;
    struct Driver *drv = serial_get_handle(ch);

    if (drv == 0)
        return -6;
    req.cmd = 1002u;
    req.timeout = 0;
    if (DMC_Allocate_Memory(drv->pools[0], (void **)&buf, 1024u, 0u) != 0)
        buf = 0;
    if (buf != 0) {
        thunk_vsprintf_ext_0(buf, fmt, ap);
        req.buf = buf;
    } else {
        req.buf = (void *)fmt;
    }
    drv_ioctl(drv, &req);
    if (buf != 0)
        DMC_Deallocate_Memory(buf);
    return req.status;
}

/* formatted print to explicit channel via console_vprintf_ch. */
int console_printf_ch(unsigned int ch, const char *fmt, ...)
{
    va_list ap;
    int rc;

    va_start(ap, fmt);
    rc = console_vprintf_ch(ch, fmt, ap);
    va_end(ap);
    return rc;
}

/* formatted print to default channel via console_vprintf_ch. */
int console_printf(const char *fmt, ...)
{
    va_list ap;
    int rc;

    va_start(ap, fmt);
    rc = console_vprintf_ch(console_get_port(), fmt, ap);
    va_end(ap);
    return rc;
}

/* clear the error counters. */
void uart_clear_stats(struct SerialPriv *uart)
{
    uart->framing_errors = 0;
    uart->overruns = 0;
    uart->parity_errors = 0;
    uart->rx_dropped = 0;
    uart->stat_40 = 0;
}

void thunk_uart_restore_regs(struct SerialPriv *uart)
{
    uart_restore_regs(uart);
}

void uart_reset_stats_save(struct SerialPriv *uart)
{
    memset(&uart->saved_ibrd, 0, 16);
    uart_save_regs(uart);
}

void uart_deinit(struct SerialPriv *uart)
{
    SMC_Delete_Semaphore(uart->tx_sema);
    uart_irq_disable(uart);
}

int uart_tx_empty(struct SerialPriv *uart)
{
    return RingBuf_Status(&uart->tx) == 0;
}

int uart_rx_empty(struct SerialPriv *uart)
{
    return RingBuf_Status(&uart->rx) == 0;
}

int uart_rx_has_data(struct SerialPriv *uart)
{
    return uart_rx_empty(uart) == 0;
}

void uart_tx_unlock(struct SerialPriv *uart) { SMC_Release_Semaphore(uart->tx_sema); }

int uart_tx_lock(struct SerialPriv *uart) { return SMC_Obtain_Semaphore(uart->tx_sema, (unsigned int)-1); }

int uart_write_buf(struct SerialPriv *uart, const unsigned char *buf, unsigned int len) { return uart_tx_write_buf(uart, buf, len); }

int uart_write_byte(struct SerialPriv *uart, unsigned char b)
{
    return uart_write_buf(uart, &b, 1);
}

int uart_write_str(struct SerialPriv *uart, const char *s)
{
    unsigned int len = strlen(s);
    return uart_write_buf(uart, (const unsigned char *)s, len);
}

int uart_read_byte(struct SerialPriv *uart, unsigned char *out) { return RingBuf_Pop(&uart->rx, out); }

/* create the transmit lock, set the UART up and enable its interrupt. */
int uart_init(struct SerialPriv *uart)
{
    int rc;

    if (SMC_Create_Semaphore(uart->tx_sema, "uart_tx", 1u, 6) != 0)
        return -1;
    rc = uart_hw_configure(uart);
    if (rc != 0)
        return -4;
    uart_irq_enable(uart);
    return rc;
}

/* compute UART fractional baud dividers into regs[UART_IBRD]/regs[UART_FBRD]. */
int uart_set_baud_divisor(struct SerialPriv *uart)
{
    unsigned int n = uart->baud;
    unsigned int q1 = 12000000u / (n << 4);
    unsigned int rem = 12000000u % (n << 4);
    unsigned int q2 = (rem << 3) / n;

    uart->regs[UART_IBRD] = q1;
    uart->regs[UART_FBRD] = (q2 & 1u) + (q2 >> 1);
    return 0;
}

void uart_save_regs(struct SerialPriv *uart)
{
    volatile unsigned int *regs;
    if (!uart)
        return;
    regs = uart->regs;
    uart->saved_ibrd = regs[UART_IBRD];
    uart->saved_fbrd = regs[UART_FBRD];
    uart->saved_lcrh = regs[UART_LCRH];
    uart->saved_cr = regs[UART_CR];
}

/* put back the registers saved by uart_save_regs, with the UART disabled meanwhile. */
void uart_restore_regs(struct SerialPriv *uart)
{
    if (!uart)
        return;
    uart->regs[UART_CR] = 0;
    uart->regs[UART_IBRD] = uart->saved_ibrd;
    uart->regs[UART_FBRD] = uart->saved_fbrd;
    uart->regs[UART_LCRH] = uart->saved_lcrh;
    uart->regs[UART_CR] = uart->saved_cr;
}

/* queue byte to TX ringbuf and immediately kick TX FIFO if ready. */
int uart_tx_enqueue_byte(struct SerialPriv *uart, unsigned char ch)
{
    struct RingBuf *rb = &uart->tx;
    int rc = RingBuf_Push(rb, ch);
    volatile unsigned int *regs = uart->regs;

    if ((regs[UART_FR] & UART_FR_TX_FULL) == 0u) {
        int saved;
        RingBuf_Pop(rb, &ch);
        saved = TCT_Control_Interrupts(-1);
        regs = uart->regs;
        regs[UART_DR] = ch;
        TCT_Control_Interrupts(saved);
    }
    return rc;
}

/* acquire UART mutex and transmit buffer byte-by-byte with sleep backoff. */
int uart_tx_write_buf(struct SerialPriv *uart, const unsigned char *buf, unsigned int len)
{
    int rc;
    unsigned int i;
    int st;

    rc = uart_tx_lock(uart);
    if (rc == 0) {
        for (i = 0; i < len; i++) {
            st = uart_tx_enqueue_byte(uart, buf[i]);
            while (st != 0) {
                TCC_Task_Sleep(1u);
                st = uart_tx_enqueue_byte(uart, buf[i]);
            }
        }
        uart_tx_unlock(uart);
    }
    return rc;
}

/* configure UART baud/line/FIFO registers and enable TX/RX under IRQ lock. */
int uart_hw_configure(struct SerialPriv *uart)
{
    int saved = TCT_Control_Interrupts(-1);

    uart_set_baud_divisor(uart);
    uart->regs[UART_LCRH] = uart->line_84 | uart->word_len | uart->line_94 | UART_LCRH_FIFO;
    uart->regs[UART_ECR] = 0u;
    uart->regs[UART_IFLS] = 18u;
    uart->regs[UART_DR] = 0u;
    uart->regs[UART_CR] = UART_CR_RX | UART_CR_TX | UART_CR_ENABLE;
    TCT_Control_Interrupts(saved);
    return 0;
}

/* disable UART IRQ and clear interrupt mask/status regs. */
void uart_irq_disable(struct SerialPriv *uart)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    vic_disable_irq((unsigned char)uart->irq);
    uart->regs[UART_IMSC] = 0u;
    uart->regs[UART_ICR] = UART_INT_ALL;
    TCT_Control_Interrupts(old);
}

/* clear UART IRQ status, enable interrupt mask, enable VIC IRQ. */
void uart_irq_enable(struct SerialPriv *uart)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    uart->regs[UART_ICR] = UART_INT_ALL;
    uart->regs[UART_IMSC] = 0x7F0u;
    vic_enable_irq((unsigned char)uart->irq);
    TCT_Control_Interrupts(old);
}
