/* CFLAGS: -Os -fno-sched-interblock */
/* UART/SPI word-FIFO transfer helpers (0x00008FD0, 0x000090E0). */

struct UartLineCfg {
    unsigned int f0;
    unsigned int f4;
    unsigned int f8;
    unsigned int fC;
    unsigned int f10;
};

extern void uart_configure_line_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int flag);
extern int uart_wait_tx_ready(unsigned int *ctx);
extern int uart_wait_rx_ready(unsigned int *ctx);
extern int uart_wait_reg9_bit0(unsigned int *ctx, unsigned int flag);

/* 0x00008FD0: configure controller and write count words via callback ctx[1]. */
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

/* 0x000090E0: configure controller and read count words via callback ctx[2]. */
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
