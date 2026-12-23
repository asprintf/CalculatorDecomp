/* CFLAGS: -Os */
/* UART register save/control helpers (0x000088E8..0x00008CAC). */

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
    if (!u)
        return;
    u->saved_24 = u->regs[9];
    u->saved_28 = u->regs[10];
    u->saved_2c = u->regs[11];
    u->saved_30 = u->regs[12];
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
