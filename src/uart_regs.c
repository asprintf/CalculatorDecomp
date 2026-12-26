/* CFLAGS: -Os */
/* UART register save/control helpers (0x0000888C..0x00008CAC). */

extern void uart_set_loopback_en(void *ctx, int en);
extern void uart_trigger_reg10_bit8(void *ctx);
extern int rtos_control_interrupts(int mask);
extern int uart_wait_reg9_bit0(void *ctx, unsigned int flag);
extern int RingBuf_Pop(unsigned int *rb, unsigned char *out);
extern int RingBuf_Push(unsigned int *rb, unsigned char byte);
extern int Sem_Create(unsigned char *sem, const char *name, unsigned int init_count, int suspend_type);
extern void uart_irq_enable(void *ctx);
extern void *nu_current_hisr(void);
extern void *drv7_get_handle(unsigned int idx);
extern void vic_enable_irq(int idx);
extern int thunk_add8_99fc_neg1(void *ctx);
extern void thunk_add8_98b4(void *ctx);
extern void nu_sleep_task(unsigned int ticks);

/* UART divisor context: regs pointer at +0x00, baud divisor at +0x8C. */
struct UartDivCtx {
    volatile unsigned int * volatile regs;  /* +0x00 */
    unsigned int pad[34];                   /* +0x04..0x8B */
    unsigned int divisor;                   /* +0x8C */
};

struct UartCtx {
    volatile unsigned int * volatile regs;  /* +0x00 */
    unsigned int pad0[6];         /* +0x04..0x1B */
    unsigned int ctrl_bit4;       /* +0x1C */
    unsigned int ctrl_bits01;     /* +0x20 */
    unsigned int pad1[30];        /* +0x24..0x9B */
    unsigned int saved_24;        /* +0x9C */
    unsigned int saved_28;        /* +0xA0 */
    unsigned int saved_2c;        /* +0xA4 */
    unsigned int saved_30;        /* +0xA8 */
};

void uart_save_regs(struct UartCtx *u)
{
    volatile unsigned int *regs;
    if (!u)
        return;
    regs = u->regs;
    u->saved_24 = regs[9];
    u->saved_28 = regs[10];
    u->saved_2c = regs[11];
    u->saved_30 = regs[12];
}

void uart_set_ctrl_bit4(struct UartCtx *u)
{
    u->regs[4] &= ~0x10U;
    u->regs[4] |= (u->ctrl_bit4 & 1U) << 4;
}

void uart_set_ctrl_bits01(struct UartCtx *u)
{
    u->regs[4] &= ~3U;
    u->regs[4] |= u->ctrl_bits01 & 3U;
}

/* 0x0000888C: compute UART fractional baud dividers into regs[9]/regs[10]. */
int uart_set_baud_divisor(struct UartDivCtx *u)
{
    unsigned int n = u->divisor;
    unsigned int q1 = 12000000u / (n << 4);
    unsigned int rem = 12000000u % (n << 4);
    unsigned int q2 = (rem << 3) / n;

    u->regs[9] = q1;
    u->regs[10] = (q2 & 1u) + (q2 >> 1);
    return 0;
}

/* 0x00008CAC: reset UART after loopback off. */
int uart_reset_after_loopback(void *ctx)
{
    uart_set_loopback_en(ctx, 0);
    uart_trigger_reg10_bit8(ctx);
    uart_set_ctrl_bit4((struct UartCtx *)ctx);
    uart_set_ctrl_bits01((struct UartCtx *)ctx);
    return 0;
}

/* 0x00008A1C: configure UART baud/line/FIFO registers and enable TX/RX under IRQ lock. */
int uart_hw_configure(unsigned int *ctx)
{
    int saved = rtos_control_interrupts(-1);
    volatile unsigned int *regs;

    uart_set_baud_divisor((struct UartDivCtx *)ctx);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x2C / 4] = ctx[0x84 / 4] | ctx[0x90 / 4] | ctx[0x94 / 4] | 0x10u;
    regs[0x04 / 4] = 0u;
    regs[0x34 / 4] = 18u;
    regs[0x00 / 4] = 0u;
    regs[0x30 / 4] = 0x301u;
    rtos_control_interrupts(saved);
    return 0;
}

/* 0x00008DFC: configure UART line/FIFO parameters, invoke ctx->fn_0c, optionally wait. */
int uart_configure_line_fifo(unsigned int *ctx, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned int a5, unsigned int wait_flag)
{
    typedef void (*UartCfgFn)(void *, unsigned int, unsigned int, unsigned int, unsigned int);
    volatile unsigned int *regs;
    unsigned int w1, w2;

    uart_set_loopback_en(ctx, 0);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x24 / 4] |= 1u;

    w2 = (a2 & 7u) | (((a2 >> 8) & 0xFFu) << 16) |
         (((a2 >> 16) & 3u) << 24) | (((a2 >> 24) & 1u) << 28);
    w1 = (((a5 >> 24) & 0xFFu) << 24) | (((a5 >> 16) & 0xFFu) << 16) |
         (((a5 >> 8) & 3u) << 8) | (((a5 & 0xFFu) << 5) & 0xFFu) |
         (((a4 >> 24) & 1u) << 4) | (((a4 >> 16) & 1u) << 3) |
         (((a4 >> 8) & 1u) << 2) | ((a4 & 1u) << 1);

    ((UartCfgFn)ctx[3])(ctx, a1, w2, a3, w1);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x20 / 4] |= 2u;
    if (wait_flag)
        return uart_wait_reg9_bit0(ctx, wait_flag);
    return 0;
}

/* 0x00008404: drain UART RX FIFO into ringbuf at ctx+0x44, tallying error counters. */
void uart_rx_drain_fifo(unsigned int *ctx)
{
    unsigned int *rb = ctx + (0x44 / 4);
    volatile unsigned int *regs = (volatile unsigned int *)ctx[0];

    while ((regs[0x18 / 4] & 0x10u) == 0u) {
        unsigned int dr = regs[0];
        if (dr & 0x300u) {
            ctx[0x30 / 4] += (dr >> 9) & 1u;
            ctx[0x34 / 4] += (dr >> 8) & 1u;
        } else {
            ctx[0x38 / 4] += (dr >> 11) & 1u;
            if (RingBuf_Push(rb, (unsigned char)(dr & 0xFFu)) != 0)
                ctx[0x3C / 4]++;
        }
        regs = (volatile unsigned int *)ctx[0];
    }
}

/* 0x0000848C: pump UART TX ringbuf at ctx+0x60 into hardware FIFO under IRQ lock. */
void uart_tx_pump_fifo(unsigned int *ctx)
{
    int saved = rtos_control_interrupts(-1);
    unsigned int *rb = ctx + (0x60 / 4);

    while ((((volatile unsigned int *)ctx[0])[0x18 / 4] & 0x20u) == 0u) {
        unsigned char ch;
        if (RingBuf_Pop(rb, &ch) != 0)
            break;
        ((volatile unsigned int *)ctx[0])[0] = ch;
    }
    rtos_control_interrupts(saved);
}

/* 0x0000883C: initialize uart_tx semaphore, configure regs, and enable IRQ. */
int uart_tx_task(unsigned char *ctx)
{
    int rc = 0;

    if (Sem_Create(ctx + 8, "uart_tx", 1u, 6) != 0) {
        rc = -1;
        goto out;
    }
    if (uart_hw_configure((unsigned int *)ctx) != 0) {
        rc = -4;
        goto out;
    }
    uart_irq_enable(ctx);
out:
    return rc;
}

/* 0x00008960: queue byte to TX ringbuf and immediately kick TX FIFO if ready. */
int uart_tx_enqueue_byte(unsigned int *ctx, unsigned char ch)
{
    unsigned int *rb = ctx + (0x60 / 4);
    unsigned char out = ch;
    int rc = RingBuf_Push(rb, out);
    volatile unsigned int *regs = (volatile unsigned int *)ctx[0];

    if ((regs[0x18 / 4] & 0x20u) == 0u) {
        int saved;
        RingBuf_Pop(rb, &out);
        saved = rtos_control_interrupts(-1);
        regs = (volatile unsigned int *)ctx[0];
        regs[0] = out;
        rtos_control_interrupts(saved);
    }
    return rc;
}

/* 0x00008F50: configure UART via uart_configure_line_fifo and return hardware reg+0x28 byte on success. */
int uart_configure_and_read_28(unsigned int *ctx, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned int a5, unsigned int wait_flag)
{
    int rc = uart_configure_line_fifo(ctx, a1, a2, a3, a4, a5, wait_flag);

    if (rc == 0) {
        volatile unsigned int *regs = (volatile unsigned int *)ctx[0];
        return (int)(regs[0x28 / 4] & 0xFFu);
    }
    return rc;
}

/* 0x000084E4: UART HISR handler — service RX/TX FIFOs and re-enable VIC IRQ. */
void uart_hisr_handler(void)
{
    unsigned char *hisr = (unsigned char *)nu_current_hisr();
    unsigned int *h = (unsigned int *)drv7_get_handle(hisr[84]);
    unsigned int *ctx;
    volatile unsigned int *regs;
    unsigned int mis;

    if (!h)
        return;
    ctx = (unsigned int *)h[76 / 4];
    regs = (volatile unsigned int *)ctx[0];
    mis = regs[0x40 / 4];
    if (mis != 0u) {
        regs[0x44 / 4] = mis;
        if (mis & 0x50u)
            uart_rx_drain_fifo(ctx);
        if (mis & 0x20u)
            uart_tx_pump_fifo(ctx);
    }
    vic_enable_irq(((const unsigned char *)ctx)[4]);
}

/* 0x000089BC: acquire UART mutex and transmit buffer byte-by-byte with sleep backoff. */
int uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len)
{
    int rc = thunk_add8_99fc_neg1(ctx);
    unsigned int i;

    if (rc != 0)
        return rc;
    for (i = 0u; i < len; i++) {
        while (uart_tx_enqueue_byte(ctx, buf[i]) != 0)
            nu_sleep_task(1u);
    }
    thunk_add8_98b4(ctx);
    return 0;
}

extern int uart_wait_tx_ready(unsigned int *ctx);
extern int uart_wait_rx_ready(unsigned int *ctx);

/* 0x00008FD0: configure controller and write count words via callback ctx[1]. */
int uart_write_words_fifo(unsigned int *ctx, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned int a5, unsigned int *buf, unsigned int count,
                 unsigned int flag)
{
    int rem = (int)count;
    int rc;

    uart_configure_line_fifo(ctx, a1, a2, a3, a4, a5, 0u);
    rc = -50;
    while (rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = uart_wait_tx_ready(ctx);
        if (rc != 0)
            break;
        regs = (volatile unsigned int *)ctx[0];
        fifo = (regs[0x54 / 4] >> 8) & 0xFFu;
        chunk = ((unsigned int)rem >= fifo) ? fifo : (unsigned int)rem;
        n = chunk;
        while (n != 0u) {
            n = ((unsigned int (*)(unsigned int *, unsigned int *))ctx[1])(ctx, buf);
            buf++;
        }
        rem -= (int)chunk;
    }
    if (rc == 0 && uart_wait_reg9_bit0(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}

/* 0x000090E0: configure controller and read count words via callback ctx[2]. */
int uart_read_words_fifo(unsigned int *ctx, unsigned int a1, unsigned int a2, unsigned int a3,
                 unsigned int a4, unsigned int a5, unsigned int *buf, unsigned int count,
                 unsigned int flag)
{
    int rem = (int)count;
    int rc;

    uart_configure_line_fifo(ctx, a1, a2, a3, a4, a5, 0u);
    rc = -50;
    while (rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = uart_wait_rx_ready(ctx);
        if (rc != 0)
            break;
        regs = (volatile unsigned int *)ctx[0];
        fifo = (regs[0x54 / 4] >> 8) & 0xFFu;
        chunk = ((unsigned int)rem >= fifo) ? fifo : (unsigned int)rem;
        n = chunk;
        while (n != 0u) {
            n = ((unsigned int (*)(unsigned int *, unsigned int *))ctx[2])(ctx, buf);
            buf++;
        }
        rem -= (int)chunk;
    }
    if (rc == 0 && uart_wait_reg9_bit0(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}
