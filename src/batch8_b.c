/* CFLAGS: -Os */
/* Clean-room batch 8b: neutral sub_0000XXXX reconstructions (PMU clock code,
 * UART baud setup, retry-poll helper). */

#include "pmu.h"

extern unsigned int clock_calc_5e24(unsigned int cfg);
extern unsigned int timer2_read_inv16(void);
extern void uart_set_loopback_en(void *ctx, int en);
extern void uart_trigger_reg10_bit8(void *ctx);
extern void uart_set_ctrl_bit4(void *ctx);
extern void uart_set_ctrl_bits01(void *ctx);

/* 0x00006124: map clock frequency to a 2-bit code in bits 8-9 of cfg. */
unsigned int sub_00006124(unsigned int cfg)
{
    unsigned int v = clock_calc_5e24(cfg);
    unsigned int code;

    if (v > 0x02FAF07Fu) {
        if (v > 0x05F5E0FFu) {
            if (v > 0x0BEBC1FFu)
                code = 3;
            else
                code = 2;
        } else {
            code = 1;
        }
    } else {
        code = 0;
    }
    return (cfg & ~0x300u) | (code << 8);
}

/* 0x000063C4: write masked freq halfword to block+60 and PMU+0x04, then
 * clear PMU+0x08 bit 3 (mode 6) or bit 5 (mode 7) under IRQ lock. */
void sub_000063C4(unsigned int base, int a2)
{
    unsigned int b = *(const unsigned char *)(base + a2 + 29);
    unsigned int w = *(const unsigned short *)(base + 62);
    unsigned int v = (~(1u << b)) & (w << 16);

    *(unsigned int *)(base + 60) = v;
    g_pmu.pad0[0] = v;
    if (a2 == 6)
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 8u);
    else if (a2 == 7)
        mmio_bic_locked((volatile unsigned int *)0x90140008u, 0x20u);
}

/* UART divisor context: regs pointer at +0x00, baud divisor at +0x8C. */
struct UartDivCtx {
    volatile unsigned int * volatile regs;  /* +0x00 */
    unsigned int pad[34];                   /* +0x04..0x8B */
    unsigned int divisor;                   /* +0x8C */
};

/* 0x0000888C: compute UART fractional baud dividers into regs[9]/regs[10]
 * from a 12 MHz clock and the divisor at ctx+0x8C. */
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

/* 0x00008CAC: reset UART after loopback off: reg10 trigger, then reapply
 * control bits from context. */
int sub_00008CAC(void *ctx)
{
    uart_set_loopback_en(ctx, 0);
    uart_trigger_reg10_bit8(ctx);
    uart_set_ctrl_bit4(ctx);
    uart_set_ctrl_bits01(ctx);
    return 0;
}

/* 0x0000960C: poll fn(arg) until it returns nonzero or the timer2-based
 * timeout expires; one final call after expiry. */
int sub_0000960C(int (*fn)(void *), void *arg, unsigned int timeout)
{
    unsigned int t0 = timer2_read_inv16();

    while (timeout > (unsigned short)(timer2_read_inv16() - t0)) {
        int r = fn(arg);
        if (r != 0)
            return r;
    }
    return fn(arg);
}
