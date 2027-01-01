/* CFLAGS: -Os -fno-strict-aliasing -fno-sched-interblock */
/* Serial Flash Controller driver (16): FIFO transfers and commands. */

#include "serial_flash.h"
#include "timer.h"

/* Driver context of the serial flash controller. */
struct SerialFlashCtx {
    volatile unsigned int *regs;  /* +0x00 */
    unsigned int pad[5];          /* +0x04..0x17 */
    int xip;                 /* +0x18 */
    unsigned int clk_mode;       /* +0x1C */
    unsigned int clk_div;     /* +0x20 */
};

struct SfcInfo {
    unsigned int revision;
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

void sfc_set_xip(struct SerialFlashCtx *ctx, int en)
{
    if (en == ctx->xip)
        return;
    if (en)
        ctx->regs[0x10 / 4] |= 0x100000u;
    else
        ctx->regs[0x10 / 4] &= ~0x100000u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
    ctx->xip = en;
}

/* return 1 if the receive FIFO has data. */
unsigned int sfc_rx_ready(struct SerialWrap *s)
{
    return (s->regs[6] >> 1) & 1U;
}

/* return 1 if the transmit FIFO has room. */
unsigned int sfc_tx_ready(struct SerialWrap *s)
{
    return s->regs[6] & 1U;
}

/* return 1 if the command has finished. */
unsigned int sfc_cmd_complete(struct SerialWrap *s)
{
    return s->regs[9] & 1U;
}

void sfc_read_info(struct SerialFlashCtx *ctx, struct SfcInfo *out)
{
    out->revision = ctx->regs[0x50 / 4];
    out->b31 = ctx->regs[0x54 / 4] >> 31;
    out->b29 = (ctx->regs[0x54 / 4] >> 29) & 1u;
    out->b24 = (ctx->regs[0x54 / 4] >> 24) & 1u;
    out->b30 = (ctx->regs[0x54 / 4] >> 30) & 1u;
    out->b25 = (ctx->regs[0x54 / 4] >> 25) & 1u;
    out->byte1 = (ctx->regs[0x54 / 4] >> 8) & 0xFFu;
    out->byte0 = ctx->regs[0x54 / 4] & 0xFFu;
}

void sfc_abort(struct SerialFlashCtx *ctx)
{
    ctx->regs[0x10 / 4] |= 0x100u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
}

void sfc_set_clk_mode(struct SerialFlashCtx *u)
{
    u->regs[4] &= ~0x10U;
    u->regs[4] |= (u->clk_mode & 1U) << 4;
}

void sfc_set_clk_div(struct SerialFlashCtx *u)
{
    u->regs[4] &= ~3U;
    u->regs[4] |= u->clk_div & 3U;
}

/* leave XIP mode, abort any command and set the clock up again. */
int sfc_reset(void *ctx)
{
    sfc_set_xip(ctx, 0);
    sfc_abort(ctx);
    sfc_set_clk_mode(ctx);
    sfc_set_clk_div(ctx);
    return 0;
}

unsigned int sfc_read_fifo(unsigned int **ctx, unsigned char *dst, unsigned int len)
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

unsigned int sfc_write_fifo(unsigned int **ctx, const unsigned char *src, unsigned int len)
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

int sfc_write_cmd_regs(volatile unsigned int * volatile *ctx, unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    ctx[0][0] = a;
    ctx[0][1] = b;
    ctx[0][2] = c;
    ctx[0][3] = d;
    return 0;
}

/* wait up to ms for the command to finish, then acknowledge it. */
int sfc_wait_cmd_complete(struct SerialFlashCtx *ctx, unsigned int ms)
{
    unsigned short timeout = (unsigned short)((ms << 15) / 1000u);

    if (poll_until_timeout(sfc_cmd_complete, ctx, timeout)) {
        ctx->regs[9] |= 1u;
        ctx->regs[8] &= ~2u;
        return 0;
    }
    return -50;
}

/* start a flash command; with wait_flag (in ms), also wait for it to finish. */
int sfc_start_cmd(unsigned int *ctx, struct SfcCmd cfg, unsigned int wait_flag)
{
    typedef void (*SfcWriteCmdFn)(void *, unsigned int, unsigned int, unsigned int, unsigned int);
    volatile unsigned int *regs;
    unsigned int w1, w2;

    sfc_set_xip(ctx, 0);

    w2 = (((unsigned int)cfg.continuous & 1u) << 28) | (((unsigned int)cfg.opcode_len & 3u) << 24) |
         ((unsigned int)cfg.dummy_cycles << 16) | (cfg.addr_len & 7u);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x24 / 4] |= 1u;
    w1 = ((unsigned int)cfg.opcode << 24) | ((unsigned int)cfg.continue_code << 16) |
         (((unsigned int)cfg.chip_select & 3u) << 8) | (((unsigned int)cfg.io_mode << 5) & 0xFFu) |
         (((unsigned int)cfg.dtr & 1u) << 4) | (((unsigned int)cfg.status_mode & 1u) << 3) |
         (((unsigned int)cfg.read_status & 1u) << 2) | (((unsigned int)cfg.write & 1u) << 1);

    ((SfcWriteCmdFn)ctx[3])(ctx, cfg.addr, w2, cfg.data_len, w1);
    regs = (volatile unsigned int *)ctx[0];
    regs[0x20 / 4] |= 2u;
    if (wait_flag)
        return sfc_wait_cmd_complete(ctx, wait_flag);
    return 0;
}

/* run a status command and return the flash status byte, or a negative error. */
int sfc_read_flash_status(unsigned int *ctx, struct SfcCmd cfg, unsigned int wait_flag)
{
    int rc = sfc_start_cmd(ctx, cfg, wait_flag);

    if (rc == 0) {
        volatile unsigned int *regs = (volatile unsigned int *)ctx[0];
        return (int)(regs[0x28 / 4] & 0xFFu);
    }
    return rc;
}

int sfc_wait_rx_ready(void *ctx)
{
    return poll_until_timeout(sfc_rx_ready, ctx, 0xA3u) ? 0 : -50;
}

/* run a read command and fetch count bytes; returns the number read. */
int sfc_read_data(unsigned int *ctx, struct SfcCmd cfg, unsigned int *buf,
                 unsigned int count, unsigned int flag)
{
    unsigned int rem = count;
    int rc;

    sfc_start_cmd(ctx, cfg, 0u);
    rc = -50;
    while ((int)rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = sfc_wait_rx_ready(ctx);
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
    if (rc == 0 && sfc_wait_cmd_complete(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}

int sfc_wait_tx_ready(void *ctx)
{
    return poll_until_timeout(sfc_tx_ready, ctx, 0xA3u) ? 0 : -50;
}

/* run a write command and send count bytes; returns the number written. Like the read side, it takes the
   FIFO size from bits 8-15. */
int sfc_write_data(unsigned int *ctx, struct SfcCmd cfg, unsigned int *buf,
                 unsigned int count, unsigned int flag)
{
    unsigned int rem = count;
    int rc;

    sfc_start_cmd(ctx, cfg, 0u);
    rc = -50;
    while ((int)rem > 0) {
        unsigned int fifo;
        unsigned int chunk;
        unsigned int n;
        volatile unsigned int *regs;

        rc = sfc_wait_tx_ready(ctx);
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
    if (rc == 0 && sfc_wait_cmd_complete(ctx, flag) != 0)
        rem = (int)count;
    return (int)count - rem;
}

/* commands of the serial flash controller. */
void sfc_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    unsigned int *wrap;

    req[2] = 0u;
    wrap = (unsigned int *)drv[7];
    switch (cmd) {
    case 1:
        sfc_reset((void *)wrap[19]);
        break;
    case 7:
        return;
    case 1000:
        sfc_read_info((void *)wrap[19], (void *)req[4]);
        break;
    case 1001: {
        int *p = (int *)req[4];

        req[2] = (unsigned int)sfc_start_cmd(
            (void *)wrap[19], *(const struct SfcCmd *)p, req[1]);
        break;
    }
    case 1002: {
        int *p = (int *)req[4];
        unsigned int n = (unsigned int)sfc_read_data(
            (void *)wrap[19], *(const struct SfcCmd *)p, (unsigned int *)req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
        break;
    }
    case 1003: {
        int *p = (int *)req[4];

        req[2] = (unsigned int)sfc_read_flash_status((void *)wrap[19], *(const struct SfcCmd *)p, req[1]);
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
        unsigned int n = (unsigned int)sfc_write_data(
            (void *)wrap[19], *(const struct SfcCmd *)p, (unsigned int *)req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
        break;
    }
    case 1005:
        sfc_set_xip((void *)wrap[19], 1);
        break;
    case 1006:
        sfc_set_xip((void *)wrap[19], 0);
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}
