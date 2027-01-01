/* CFLAGS: -Os -fno-strict-aliasing -fno-sched-interblock */
/* Serial Flash Controller driver (16): FIFO transfers and commands. */

#include "serial_flash.h"
#include "timer.h"

/* Driver context of the serial flash controller. */
struct SerialFlashCtx {
    volatile unsigned int *regs;  /* +0x00 */
    unsigned int pad[5];          /* +0x04..0x17 */
    int loopback;                 /* +0x18 */
    unsigned int ctrl_bit4;       /* +0x1C */
    unsigned int ctrl_bits01;     /* +0x20 */
};

struct UartStatus {
    unsigned int reg50;
    unsigned int b31;
    unsigned int b30;
    unsigned int b29;
    unsigned int b25;
    unsigned int b24;
    unsigned int byte1;
    unsigned int byte0;
};

struct SerialWrap {
    volatile unsigned int *regs;
};

void uart_set_loopback_en(struct SerialFlashCtx *ctx, int en)
{
    if (en == ctx->loopback)
        return;
    if (en)
        ctx->regs[0x10 / 4] |= 0x100000u;
    else
        ctx->regs[0x10 / 4] &= ~0x100000u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
    ctx->loopback = en;
}

/* read bit 1 of serial status register +0x18. */
unsigned int serial_status_bit1(struct SerialWrap *s)
{
    return (s->regs[6] >> 1) & 1U;
}

/* read bit 0 of serial status register +0x18. */
unsigned int serial_status_bit0(struct SerialWrap *s)
{
    return s->regs[6] & 1U;
}

/* read bit 0 of serial register +0x24. */
unsigned int serial_reg9_bit0(struct SerialWrap *s)
{
    return s->regs[9] & 1U;
}

void uart_read_status_regs(struct SerialFlashCtx *ctx, struct UartStatus *out)
{
    out->reg50 = ctx->regs[0x50 / 4];
    out->b31 = ctx->regs[0x54 / 4] >> 31;
    out->b29 = (ctx->regs[0x54 / 4] >> 29) & 1u;
    out->b24 = (ctx->regs[0x54 / 4] >> 24) & 1u;
    out->b30 = (ctx->regs[0x54 / 4] >> 30) & 1u;
    out->b25 = (ctx->regs[0x54 / 4] >> 25) & 1u;
    out->byte1 = (ctx->regs[0x54 / 4] >> 8) & 0xFFu;
    out->byte0 = ctx->regs[0x54 / 4] & 0xFFu;
}

void uart_trigger_reg10_bit8(struct SerialFlashCtx *ctx)
{
    ctx->regs[0x10 / 4] |= 0x100u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
}

void uart_set_ctrl_bit4(struct SerialFlashCtx *u)
{
    u->regs[4] &= ~0x10U;
    u->regs[4] |= (u->ctrl_bit4 & 1U) << 4;
}

void uart_set_ctrl_bits01(struct SerialFlashCtx *u)
{
    u->regs[4] &= ~3U;
    u->regs[4] |= u->ctrl_bits01 & 3U;
}

/* reset UART after loopback off. */
int uart_reset_after_loopback(void *ctx)
{
    uart_set_loopback_en(ctx, 0);
    uart_trigger_reg10_bit8(ctx);
    uart_set_ctrl_bit4(ctx);
    uart_set_ctrl_bits01(ctx);
    return 0;
}

unsigned int uart_read_fifo_cb(unsigned int **ctx, unsigned char *dst, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            dst[i++] = *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100);
            len--;
        }
    } else {
        *(unsigned int *)dst = *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100);
        len -= 4u;
    }
    return len;
}

unsigned int uart_write_fifo_cb(unsigned int **ctx, const unsigned char *src, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            unsigned char b = src[i];
            len--;
            i++;
            *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100) = b;
        }
    } else {
        *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100) = *(const unsigned int *)src;
        len -= 4u;
    }
    return len;
}

int uart_set_regs_cb(volatile unsigned int * volatile *ctx, unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    ctx[0][0] = a;
    ctx[0][1] = b;
    ctx[0][2] = c;
    ctx[0][3] = d;
    return 0;
}

/* wait for serial reg9 bit0 within ms timeout, then update regs[9]/regs[8]. */
int uart_wait_reg9_bit0(struct SerialFlashCtx *ctx, unsigned int ms)
{
    unsigned short timeout = (unsigned short)((ms << 15) / 1000u);

    if (poll_until_timeout(serial_reg9_bit0, ctx, timeout)) {
        ctx->regs[9] |= 1u;
        ctx->regs[8] &= ~2u;
        return 0;
    }
    return -50;
}

/* configure UART line/FIFO parameters, invoke ctx->fn_0c, optionally wait. */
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

/* configure UART via uart_configure_line_fifo and return hardware reg+0x28 byte on success. */
int uart_configure_and_read_28(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag)
{
    int rc = uart_configure_line_fifo(ctx, cfg, wait_flag);

    if (rc == 0) {
        volatile unsigned int *regs = (volatile unsigned int *)ctx[0];
        return (int)(regs[0x28 / 4] & 0xFFu);
    }
    return rc;
}

int uart_wait_tx_ready(void *ctx)
{
    return poll_until_timeout(serial_status_bit1, ctx, 0xA3u) ? 0 : -50;
}

/* configure controller and write count words via callback ctx[1]. */
int uart_write_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf,
                 unsigned int count, unsigned int flag)
{
    unsigned int rem = count;
    int rc;

    uart_configure_line_fifo(ctx, cfg, 0u);
    rc = -50;
    while ((int)rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = uart_wait_tx_ready(ctx);
        if (rc != 0)
            break;
        regs = (volatile unsigned int *)ctx[0];
        fifo = (regs[0x54 / 4] >> 8) & 0xFFu;
        chunk = ((unsigned int)rem >= fifo) ? ((regs[0x54 / 4] >> 8) & 0xFFu) : (unsigned int)rem;
        n = chunk;
        while (n != 0u) {
            n = ((unsigned int (*)(unsigned int *, unsigned int *, unsigned int))ctx[1])(ctx, buf, n);
            buf++;
        }
        rem -= (int)chunk;
    }
    if (rc == 0 && uart_wait_reg9_bit0(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}

int uart_wait_rx_ready(void *ctx)
{
    return poll_until_timeout(serial_status_bit0, ctx, 0xA3u) ? 0 : -50;
}

/* configure controller and read count words via callback ctx[2]. */
int uart_read_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf,
                 unsigned int count, unsigned int flag)
{
    unsigned int rem = count;
    int rc;

    uart_configure_line_fifo(ctx, cfg, 0u);
    rc = -50;
    while ((int)rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = uart_wait_rx_ready(ctx);
        if (rc != 0)
            break;
        regs = (volatile unsigned int *)ctx[0];
        fifo = (regs[0x54 / 4] >> 8) & 0xFFu;
        chunk = ((unsigned int)rem >= fifo) ? ((regs[0x54 / 4] >> 8) & 0xFFu) : (unsigned int)rem;
        n = chunk;
        while (n != 0u) {
            n = ((unsigned int (*)(unsigned int *, unsigned int *, unsigned int))ctx[2])(ctx, buf, n);
            buf++;
        }
        rem -= (int)chunk;
    }
    if (rc == 0 && uart_wait_reg9_bit0(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}

/* UART driver ioctl dispatcher (cmds 1, 7, 1000..1006). */
void uart_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    unsigned int *wrap;

    req[2] = 0u;
    wrap = (unsigned int *)drv[7];
    switch (cmd) {
    case 1:
        uart_reset_after_loopback((void *)wrap[19]);
        break;
    case 7:
        return;
    case 1000:
        uart_read_status_regs((void *)wrap[19], (void *)req[4]);
        break;
    case 1001: {
        int *p = (int *)req[4];

        req[2] = (unsigned int)uart_configure_line_fifo(
            (void *)wrap[19], *(const struct UartLineCfg *)p, req[1]);
        break;
    }
    case 1002: {
        int *p = (int *)req[4];
        unsigned int n = (unsigned int)uart_write_words_fifo(
            (void *)wrap[19], *(const struct UartLineCfg *)p, (unsigned int *)req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
        break;
    }
    case 1003: {
        int *p = (int *)req[4];

        req[2] = (unsigned int)uart_configure_and_read_28((void *)wrap[19], *(const struct UartLineCfg *)p, req[1]);
        if ((int)req[2] >= 0) {
            req[3] = req[2];
            req[2] = 0u;
        } else {
            req[3] = 0u;
        }
        break;
    }
    case 1004: {
        int *p = (int *)req[4];
        unsigned int n = (unsigned int)uart_read_words_fifo(
            (void *)wrap[19], *(const struct UartLineCfg *)p, (unsigned int *)req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
        break;
    }
    case 1005:
        uart_set_loopback_en((void *)wrap[19], 1);
        break;
    case 1006:
        uart_set_loopback_en((void *)wrap[19], 0);
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}
