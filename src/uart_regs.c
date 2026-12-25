/* CFLAGS: -Os */
/* UART register save/control helpers (0x0000888C..0x00008CAC). */

extern void uart_set_loopback_en(void *ctx, int en);
extern void uart_trigger_reg10_bit8(void *ctx);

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

/* 0x0000888C: compute UART fractional baud dividers into regs[9]/regs[10]. */
int sub_0000888C(struct UartDivCtx *u)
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
int sub_00008CAC(void *ctx)
{
    uart_set_loopback_en(ctx, 0);
    uart_trigger_reg10_bit8(ctx);
    uart_set_ctrl_bit4((struct UartCtx *)ctx);
    uart_set_ctrl_bits01((struct UartCtx *)ctx);
    return 0;
}
