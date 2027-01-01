/* CFLAGS: -Os -fno-strict-aliasing */
/* UART register save/control helpers (0x0000888C..0x00008CAC). */

#include "vic.h"
#include "uart.h"
#include "nucleus/nucleus.h"
#include "drv.h"
#include "rom_misc.h"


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

/* 0x00008918: put back the registers saved by uart_save_regs, with the UART disabled meanwhile. */
void uart_restore_regs(struct UartCtx *u)
{
    if (!u)
        return;
    u->regs[12] = 0;
    u->regs[9] = u->saved_24;
    u->regs[10] = u->saved_28;
    u->regs[11] = u->saved_2c;
    u->regs[12] = u->saved_30;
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
    int saved = TCT_Control_Interrupts(-1);

    uart_set_baud_divisor((struct UartDivCtx *)ctx);
    ((volatile unsigned int *)ctx[0])[0x2C / 4] = ctx[0x84 / 4] | ctx[0x90 / 4] | ctx[0x94 / 4] | 0x10u;
    ((volatile unsigned int *)ctx[0])[0x04 / 4] = 0u;
    ((volatile unsigned int *)ctx[0])[0x34 / 4] = 18u;
    ((volatile unsigned int *)ctx[0])[0x00 / 4] = 0u;
    ((volatile unsigned int *)ctx[0])[0x30 / 4] = 0x301u;
    TCT_Control_Interrupts(saved);
    return 0;
}

/* 0x00008DFC: configure UART line/FIFO parameters, invoke ctx->fn_0c, optionally wait. */
int uart_configure_line_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag)
{
    typedef void (*UartCfgFn)(void *, unsigned int, unsigned int, unsigned int, unsigned int);
    volatile unsigned int *regs;
    unsigned int w1, w2;

    uart_set_loopback_en(ctx, 0);

    w2 = (((unsigned int)cfg.a2_3 & 1u) << 28) | (((unsigned int)cfg.a2_2 & 3u) << 24) |
         ((unsigned int)cfg.a2_1 << 16) | (cfg.a2_0 & 7u);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x24 / 4] |= 1u;
    w1 = ((unsigned int)cfg.a5_3 << 24) | ((unsigned int)cfg.a5_2 << 16) |
         (((unsigned int)cfg.a5_1 & 3u) << 8) | (((unsigned int)cfg.a5_0 << 5) & 0xFFu) |
         (((unsigned int)cfg.a4_3 & 1u) << 4) | (((unsigned int)cfg.a4_2 & 1u) << 3) |
         (((unsigned int)cfg.a4_1 & 1u) << 2) | (((unsigned int)cfg.a4_0 & 1u) << 1);

    ((UartCfgFn)ctx[3])(ctx, cfg.a1, w2, cfg.a3, w1);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x20 / 4] |= 2u;
    if (wait_flag)
        return uart_wait_reg9_bit0(ctx, wait_flag);
    return 0;
}

/* 0x00008404: drain UART RX FIFO into ringbuf at ctx+0x44, tallying error counters. */
void uart_rx_drain_fifo(unsigned int *ctx)
{
    volatile unsigned int *regs;
    unsigned int *rb;
    unsigned int fr, dr;

    regs = (volatile unsigned int *)ctx[0]; rb = ctx + (0x44 / 4);
    while (((fr = regs[0x18 / 4]) & 0x10u) == 0u) {
        dr = ((volatile unsigned int *)ctx[0])[0];
        if (dr & 0x300u) {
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

/* 0x0000848C: pump UART TX ringbuf at ctx+0x60 into hardware FIFO under IRQ lock. */
void uart_tx_pump_fifo(unsigned int *ctx)
{
    int saved = TCT_Control_Interrupts(-1);
    unsigned int *rb = ctx + (0x60 / 4);

    while ((((volatile unsigned int *)ctx[0])[0x18 / 4] & 0x20u) == 0u) {
        unsigned char ch;
        if (RingBuf_Pop(rb, &ch) != 0)
            break;
        ((volatile unsigned int *)ctx[0])[0] = ch;
    }
    TCT_Control_Interrupts(saved);
}

/* 0x0000883C: initialize uart_tx semaphore, configure regs, and enable IRQ. */
int uart_tx_task(unsigned char *ctx)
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

/* 0x00008960: queue byte to TX ringbuf and immediately kick TX FIFO if ready. */
int uart_tx_enqueue_byte(unsigned int *ctx, unsigned char ch)
{
    unsigned int *rb = ctx + (0x60 / 4);
    int rc = RingBuf_Push(rb, ch);
    volatile unsigned int *regs = (volatile unsigned int *)ctx[0];

    if ((regs[0x18 / 4] & 0x20u) == 0u) {
        int saved;
        RingBuf_Pop(rb, &ch);
        saved = TCT_Control_Interrupts(-1);
        regs = (volatile unsigned int *)ctx[0];
        regs[0] = ch;
        TCT_Control_Interrupts(saved);
    }
    return rc;
}

/* 0x00008F50: configure UART via uart_configure_line_fifo and return hardware reg+0x28 byte on success. */
int uart_configure_and_read_28(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag)
{
    int rc = uart_configure_line_fifo(ctx, cfg, wait_flag);

    if (rc == 0) {
        volatile unsigned int *regs = (volatile unsigned int *)ctx[0];
        return (int)(regs[0x28 / 4] & 0xFFu);
    }
    return rc;
}

/* 0x000084E4: UART HISR handler — service RX/TX FIFOs and re-enable VIC IRQ. */
void uart_hisr_handler(void)
{
    unsigned char *hisr = (unsigned char *)TCC_Current_HISR_Pointer();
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
    int rc;
    unsigned int i;
    int st;

    rc = thunk_obtain_sem_add8(ctx);
    if (rc == 0) {
        for (i = 0; i < len; i++) {
            st = uart_tx_enqueue_byte(ctx, buf[i]);
            while (st != 0) {
                TCC_Task_Sleep(1u);
                st = uart_tx_enqueue_byte(ctx, buf[i]);
            }
        }
        thunk_release_sem_add8(ctx);
    }
    return rc;
}
