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

/* UART divisor context: regs pointer at +0x00, baud divisor at +0x8C. */
struct UartDivCtx {
    volatile unsigned int * volatile regs;  /* +0x00 */
    unsigned int pad[34];                   /* +0x04..0x8B */
    unsigned int divisor;                   /* +0x8C */
};

struct UartCtx {
    volatile unsigned int * volatile regs;  /* +0x00 */
    unsigned int pad0[38];        /* +0x04..0x9B */
    unsigned int saved_24;        /* +0x9C */
    unsigned int saved_28;        /* +0xA0 */
    unsigned int saved_2c;        /* +0xA4 */
    unsigned int saved_30;        /* +0xA8 */
};

struct UartIrqCtx {
    volatile unsigned int * volatile regs;
    unsigned char irq;
};

extern struct UartIrqSlot g_uart_irq_slots[];

void uart_restore_regs(struct UartCtx *u);
int uart_hw_configure(unsigned int *ctx);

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
void uart_rx_drain_fifo(unsigned int *ctx)
{
    volatile unsigned int *regs;
    unsigned int *rb;
    unsigned int fr, dr;

    regs = (volatile unsigned int *)ctx[0]; rb = ctx + (0x44 / 4);
    while (((fr = regs[UART_FR]) & UART_FR_RX_EMPTY) == 0u) {
        dr = ((volatile unsigned int *)ctx[0])[UART_DR];
        if (dr & (UART_DR_PARITY | UART_DR_FRAMING)) {
            ctx[0x30 / 4] += (dr >> 9) & 1u;
            ctx[0x34 / 4] += (dr >> 8) & 1u;
        } else {
            ctx[0x38 / 4] += (fr >> 11) & 1u;
            if (RingBuf_Push(rb, (unsigned char)(dr & 0xFFu)) != 0)
                ctx[0x3C / 4]++;
        }
        regs = (volatile unsigned int *)ctx[0];
    }
}

/* move bytes from the transmit buffer into the hardware FIFO. */
void uart_tx_pump_fifo(unsigned int *ctx)
{
    int saved = TCT_Control_Interrupts(-1);
    unsigned int *rb = ctx + (0x60 / 4);

    while ((((volatile unsigned int *)ctx[0])[UART_FR] & UART_FR_TX_FULL) == 0u) {
        unsigned char ch;
        if (RingBuf_Pop(rb, &ch) != 0)
            break;
        ((volatile unsigned int *)ctx[0])[UART_DR] = ch;
    }
    TCT_Control_Interrupts(saved);
}

/* UART HISR handler — service RX/TX FIFOs and re-enable VIC IRQ. */
void uart_hisr_handler(void)
{
    unsigned char *hisr = (unsigned char *)TCC_Current_HISR_Pointer();
    unsigned int *h = (unsigned int *)serial_get_handle(hisr[84]);
    unsigned int *ctx;
    volatile unsigned int *regs;
    unsigned int mis;

    if (!h)
        return;
    ctx = (unsigned int *)h[76 / 4];
    regs = (volatile unsigned int *)ctx[0];
    mis = regs[UART_MIS];
    if (mis != 0u) {
        regs[UART_ICR] = mis;
        if (mis & (UART_INT_RX | UART_INT_RX_TIMEOUT))
            uart_rx_drain_fifo(ctx);
        if (mis & UART_INT_TX)
            uart_tx_pump_fifo(ctx);
    }
    vic_enable_irq(((const unsigned char *)ctx)[4]);
}

/* initialize UART channel slot HISR and register VIC IRQ handler. */
int uart_slot_init_irq(unsigned int ch, unsigned int irq)
{
    int rc;
    int old_int;
    unsigned int prev;
    char name[8];

    if (ch > 1u)
        return -51;
    if (g_uart_irq_slots[ch].active != 0u)
        return 0;
    old_int = TCT_Control_Interrupts(-1);
    g_uart_irq_slots[ch].irq = irq;
    snprintf_wrapper(name, 8u, "uart_%d", ch + 1u);
    TCC_Create_HISR(&g_uart_irq_slots[ch].hisr, name, (void (*)(void))uart_hisr_handler, 2u,
                    g_uart_irq_slots[ch].stack, 256u);
    g_uart_irq_slots[ch].ch = ch;
    vic_select_irq((unsigned char)irq);
    rc = TCC_Register_LISR((int)vic_get_irq_bit((unsigned char)irq), (unsigned int)uart_irq_dispatch, &prev);
    g_uart_irq_slots[ch].active = 1u;
    TCT_Control_Interrupts(old_int);
    return rc;
}

/* format and send print request (cmd 1002) to channel handle. */
int console_vprintf_ch(unsigned int ch, const char *fmt, va_list ap)
{
    unsigned int req[10];
    char *buf = 0;
    void *dev = serial_get_handle(ch);

    if (dev == 0)
        return -6;
    req[0] = 1002u;
    req[1] = 0u;
    if (DMC_Allocate_Memory(*(unsigned int *)((unsigned char *)dev + 20), &buf, 1024u, 0u) != 0)
        buf = 0;
    if (buf != 0) {
        thunk_vsprintf_ext_0(buf, fmt, ap);
        req[9] = (unsigned int)buf;
    } else {
        req[9] = (unsigned int)fmt;
    }
    drv_ioctl(dev, req);
    if (buf != 0)
        DMC_Deallocate_Memory(buf);
    return (int)req[2];
}

/* formatted print to explicit channel via console_vprintf_ch. */
void console_printf_ch(unsigned int ch, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(ch, fmt, ap);
    va_end(ap);
}

/* formatted print to default channel via console_vprintf_ch. */
int console_printf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(console_get_port(), fmt, ap);
    va_end(ap);
}

/* clear the error counters. */
void uart_clear_stats(unsigned int *p)
{
    p[13] = 0;
    p[14] = 0;
    p[12] = 0;
    p[15] = 0;
    p[16] = 0;
}

void thunk_uart_restore_regs(void *ctx)
{
    uart_restore_regs(ctx);
}

void uart_reset_stats_save(unsigned char *ctx)
{
    memset(ctx + 0x9C, 0, 16);
    uart_save_regs(ctx);
}

void uart_deinit(unsigned char *ctx)
{
    SMC_Delete_Semaphore(ctx + 8);
    uart_irq_disable(ctx);
}

int uart_tx_empty(unsigned char *ctx)
{
    return RingBuf_Status(ctx + 0x60) == 0;
}

int uart_rx_empty(unsigned char *ctx)
{
    return RingBuf_Status(ctx + 0x44) == 0;
}

int uart_rx_has_data(unsigned char *ctx)
{
    return uart_rx_empty(ctx) == 0;
}

void uart_tx_unlock(unsigned char *p) { SMC_Release_Semaphore(p + 8); }

int uart_tx_lock(unsigned char *p) { return SMC_Obtain_Semaphore((unsigned int *)(p + 8), (unsigned int)-1); }

int uart_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len) { return uart_tx_write_buf(ctx, buf, len); }

int uart_write_byte(void *ctx, unsigned char b)
{
    return uart_write_buf(ctx, &b, 1);
}

int uart_write_str(void *ctx, const char *s)
{
    unsigned int len = strlen(s);
    return uart_write_buf(ctx, s, len);
}

int uart_read_byte(unsigned char *p, unsigned char *out) { return RingBuf_Pop((unsigned int *)(p + 0x44), out); }

/* create the transmit lock, set the UART up and enable its interrupt. */
int uart_init(unsigned char *ctx)
{
    int rc;

    if (SMC_Create_Semaphore(ctx + 8, "uart_tx", 1u, 6) != 0)
        return -1;
    rc = uart_hw_configure((unsigned int *)ctx);
    if (rc != 0)
        return -4;
    uart_irq_enable(ctx);
    return rc;
}

/* compute UART fractional baud dividers into regs[UART_IBRD]/regs[UART_FBRD]. */
int uart_set_baud_divisor(struct UartDivCtx *u)
{
    unsigned int n = u->divisor;
    unsigned int q1 = 12000000u / (n << 4);
    unsigned int rem = 12000000u % (n << 4);
    unsigned int q2 = (rem << 3) / n;

    u->regs[UART_IBRD] = q1;
    u->regs[UART_FBRD] = (q2 & 1u) + (q2 >> 1);
    return 0;
}

void uart_save_regs(struct UartCtx *u)
{
    volatile unsigned int *regs;
    if (!u)
        return;
    regs = u->regs;
    u->saved_24 = regs[UART_IBRD];
    u->saved_28 = regs[UART_FBRD];
    u->saved_2c = regs[UART_LCRH];
    u->saved_30 = regs[UART_CR];
}

/* put back the registers saved by uart_save_regs, with the UART disabled meanwhile. */
void uart_restore_regs(struct UartCtx *u)
{
    if (!u)
        return;
    u->regs[UART_CR] = 0;
    u->regs[UART_IBRD] = u->saved_24;
    u->regs[UART_FBRD] = u->saved_28;
    u->regs[UART_LCRH] = u->saved_2c;
    u->regs[UART_CR] = u->saved_30;
}

/* queue byte to TX ringbuf and immediately kick TX FIFO if ready. */
int uart_tx_enqueue_byte(unsigned int *ctx, unsigned char ch)
{
    unsigned int *rb = ctx + (0x60 / 4);
    int rc = RingBuf_Push(rb, ch);
    volatile unsigned int *regs = (volatile unsigned int *)ctx[0];

    if ((regs[UART_FR] & UART_FR_TX_FULL) == 0u) {
        int saved;
        RingBuf_Pop(rb, &ch);
        saved = TCT_Control_Interrupts(-1);
        regs = (volatile unsigned int *)ctx[0];
        regs[UART_DR] = ch;
        TCT_Control_Interrupts(saved);
    }
    return rc;
}

/* acquire UART mutex and transmit buffer byte-by-byte with sleep backoff. */
int uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len)
{
    int rc;
    unsigned int i;
    int st;

    rc = uart_tx_lock(ctx);
    if (rc == 0) {
        for (i = 0; i < len; i++) {
            st = uart_tx_enqueue_byte(ctx, buf[i]);
            while (st != 0) {
                TCC_Task_Sleep(1u);
                st = uart_tx_enqueue_byte(ctx, buf[i]);
            }
        }
        uart_tx_unlock(ctx);
    }
    return rc;
}

/* configure UART baud/line/FIFO registers and enable TX/RX under IRQ lock. */
int uart_hw_configure(unsigned int *ctx)
{
    int saved = TCT_Control_Interrupts(-1);

    uart_set_baud_divisor((struct UartDivCtx *)ctx);
    ((volatile unsigned int *)ctx[0])[UART_LCRH] = ctx[0x84 / 4] | ctx[0x90 / 4] | ctx[0x94 / 4] | UART_LCRH_FIFO;
    ((volatile unsigned int *)ctx[0])[UART_ECR] = 0u;
    ((volatile unsigned int *)ctx[0])[UART_IFLS] = 18u;
    ((volatile unsigned int *)ctx[0])[UART_DR] = 0u;
    ((volatile unsigned int *)ctx[0])[UART_CR] = UART_CR_RX | UART_CR_TX | UART_CR_ENABLE;
    TCT_Control_Interrupts(saved);
    return 0;
}

/* disable UART IRQ and clear interrupt mask/status regs. */
void uart_irq_disable(struct UartIrqCtx *u)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    vic_disable_irq(u->irq);
    u->regs[UART_IMSC] = 0u;
    u->regs[UART_ICR] = UART_INT_ALL;
    TCT_Control_Interrupts(old);
}

/* clear UART IRQ status, enable interrupt mask, enable VIC IRQ. */
void uart_irq_enable(struct UartIrqCtx *u)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    u->regs[UART_ICR] = UART_INT_ALL;
    u->regs[UART_IMSC] = 0x7F0u;
    vic_enable_irq(u->irq);
    TCT_Control_Interrupts(old);
}
