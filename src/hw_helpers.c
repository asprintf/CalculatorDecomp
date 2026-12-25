/* CFLAGS: -Os */
/* Hardware helpers: UART, Fastboot RAM cache, Keypad, SDRAM bus test, PL190 VIC save/restore. */

#include "libc.h"
#include "nucleus/nucleus.h"

extern unsigned int g_init_tbl_start;
extern unsigned int g_init_tbl_end;
extern unsigned char g_keypad_state[];
extern unsigned int g_keypad_ptr;
extern unsigned int g_uart_ctx_8360;
extern unsigned char g_flag_a402a72c;
extern unsigned int g_var_a70c;
extern void uart_save_regs(void *ctx);
extern int sub_00007F3C(void *p);
extern void sub_00008138(unsigned char flag);
extern void sub_00008194(unsigned char flag, void *p);
extern void sub_00008264(unsigned char flag, void *p);
extern void thunk_89bc(void *ctx, const void *buf, unsigned int len);
extern void sub_00008A98(void *ctx);
extern void sub_00009AD0(void *p);
extern unsigned int timer2_read_inv16(void);
extern int sub_0000960C(int (*pred)(void *), void *arg, unsigned int timeout);
extern int serial_status_bit1(void *ctx);
extern int serial_status_bit0(void *ctx);
extern int serial_reg9_bit0(void *ctx);
extern unsigned int keypad_get_78(void);
extern int sub_0000E274(void);
extern void sub_0000E2C8(unsigned int addr);
extern unsigned int vic_get_irq_bit(int idx);
extern void vic_disable_irq(int idx);
extern void dma_hisr_create(void);
extern unsigned char g_keypad_hisr[];
extern unsigned char g_irq_slots_a738[];
extern int is_model_101(void);

struct UartCtx {
    volatile unsigned int *regs;
    unsigned int pad[5];
    int loopback;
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

/* 0x00008754 */
void uart_reset_stats_save(unsigned char *ctx)
{
    memset(ctx + 0x9C, 0, 16);
    uart_save_regs(ctx);
}

/* 0x00008778 */
void uart_unlock_8778(unsigned char *ctx)
{
    sub_00009AD0(ctx + 8);
    sub_00008A98(ctx);
}

/* 0x00008794 */
int uart_has_60(unsigned char *ctx)
{
    return sub_00007F3C(ctx + 0x60) == 0;
}

/* 0x000087AC */
int uart_has_44(unsigned char *ctx)
{
    return sub_00007F3C(ctx + 0x44) == 0;
}

/* 0x000087C4 */
int uart_not_has_44(unsigned char *ctx)
{
    return uart_has_44(ctx) == 0;
}

/* 0x000087F0 */
void uart_write_byte(void *ctx, unsigned char b)
{
    thunk_89bc(ctx, &b, 1);
}

/* 0x0000880C */
void uart_write_str(void *ctx, const char *s)
{
    unsigned int len = strlen(s);
    thunk_89bc(ctx, s, len);
}

/* 0x00008B20 */
void uart_set_loopback_en(struct UartCtx *ctx, int en)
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

/* 0x00008B98 */
void uart_read_status_regs(struct UartCtx *ctx, struct UartStatus *out)
{
    unsigned int v;

    out->reg50 = ctx->regs[0x50 / 4];
    v = ctx->regs[0x54 / 4];
    out->b31 = v >> 31;
    out->b29 = (v >> 29) & 1u;
    out->b24 = (v >> 24) & 1u;
    out->b30 = (v >> 30) & 1u;
    out->b25 = (v >> 25) & 1u;
    out->byte1 = (v >> 8) & 0xFFu;
    out->byte0 = v & 0xFFu;
}

/* 0x00008C2C */
void uart_trigger_reg10_bit8(struct UartCtx *ctx)
{
    ctx->regs[0x10 / 4] |= 0x100u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
}

/* 0x00008FA8 */
int uart_wait_tx_ready(void *ctx)
{
    return sub_0000960C(serial_status_bit1, ctx, 0xA3u) ? 0 : -50;
}

/* 0x000090B8 */
int uart_wait_rx_ready(void *ctx)
{
    return sub_0000960C(serial_status_bit0, ctx, 0xA3u) ? 0 : -50;
}

/* 0x00008184 */
void call_8138_flag(void)
{
    sub_00008138(g_flag_a402a72c);
}

/* 0x000081E0 */
void call_8194_flag(void *p)
{
    sub_00008194(g_flag_a402a72c, p);
}

/* 0x000082C4 */
void call_8264_flag(void *p)
{
    sub_00008264(g_flag_a402a72c, p);
}

/* 0x0000D4A8 */
void boot_set_delay_d4a8(int val)
{
    unsigned short *base = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[7] = (unsigned short)(val + 1000);
}

/* 0x0000E348 */
void keypad_get_4e(void)
{
    sub_0000E2C8(g_keypad_ptr + 0x4Eu);
}

/* 0x0000E35C */
void keypad_get_46(void)
{
    sub_0000E2C8(g_keypad_ptr + 0x46u);
}

/* 0x0000E384 */
void keypad_get_56(void)
{
    sub_0000E2C8(g_keypad_ptr + 0x56u);
}

/* 0x0000E48C */
void keypad_copy_state(void *dst)
{
    memcpy_thunk(dst, g_keypad_state, 18);
}

/* 0x0000E5B0 */
void keypad_irq_activate(void)
{
    vic_disable_irq(17);
    rtos_activate_hisr(g_keypad_hisr);
}

/* 0x0000E64C */
int keypad_wait_ready(void)
{
    sub_0000960C((int (*)(void *))keypad_get_78, 0, 0x666u);
    return sub_0000E274() != 0;
}

/* 0x0000E698 */
void call_fn_ptr(void (*fn)(void))
{
    fn();
}

/* 0x0000EBE4: 16-bit walking-1 / walking-0 SDRAM data bus test at 0x10000000. */
int sdram_data_bus_test(int walk_ones)
{
    volatile unsigned short *p = (volatile unsigned short *)0x10000000u;
    unsigned int bit = 1;
    int i;

    for (i = 0; i < 16; i++) {
        unsigned short pat = walk_ones ? (unsigned short)bit : (unsigned short)(~bit);
        *p = pat;
        if (*p != pat)
            return 0;
        bit <<= 1;
    }
    return 1;
}

/* 0x0000EC40: compute SDRAM address-line test address. */
unsigned int sdram_addr_pattern(int bit, int set_bit)
{
    unsigned int off = set_bit ? (1u << bit) : ~(1u << bit);
    return 0x10000000u + (off & 0x00FFFFFEu);
}

/* 0x00011550: count 4-byte entries in init table [0xA4028BA8..0xA4028BDC). */
int get_init_table_count(void)
{
    return (int)(&g_init_tbl_end - &g_init_tbl_start);
}

/* 0x0000960C: poll pred(arg) until nonzero or timer2-based timeout expires. */
int sub_0000960C(int (*pred)(void *), void *arg, unsigned int timeout)
{
    unsigned int t0 = timer2_read_inv16();

    while (timeout > (unsigned short)(timer2_read_inv16() - t0)) {
        int r = pred(arg);
        if (r != 0)
            return r;
    }
    return pred(arg);
}

/* 0x00006FC8: copy sleep stub from 0x00023718, clean D-cache, drain WB, inv I-cache. */
unsigned int sub_00006FC8(void *dst, unsigned int unused, unsigned int len)
{
    unsigned int old;
    volatile unsigned int *veneer = (volatile unsigned int *)0xA4028BDCu;

    (void)unused;
    memcpy_thunk(dst, (const void *)0x00023718u, len);
    old = rtos_control_interrupts(~0u);
    __asm__ volatile (
        "1: mrc p15, 0, r15, c7, c10, 3\n"
        "   bne 1b\n"
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c10, 4\n"
        ::: "r0", "cc", "memory"
    );
    *veneer = *veneer;
    __asm__ volatile (
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c5, 0\n"
        ::: "r0", "memory"
    );
    return rtos_control_interrupts(old);
}

/* 0x000083A0: mask matching IRQ slot and activate its HISR if armed. */
void sub_000083A0(unsigned int irq_bit)
{
    int i;

    for (i = 0; i < 2; i++) {
        unsigned char *entry = g_irq_slots_a738 + 352 * i;
        unsigned int idx = entry[0];

        if (irq_bit == vic_get_irq_bit((int)idx)) {
            vic_disable_irq((int)idx);
            if (*(unsigned int *)(entry + 16) != 0)
                rtos_activate_hisr(entry + 4);
        }
    }
}

/* 0x00008D9C: wait for serial reg9 bit0 within ms timeout, then update regs[9]/regs[8]. */
int sub_00008D9C(struct UartCtx *ctx, unsigned int ms)
{
    unsigned short timeout = (unsigned short)((ms << 15) / 1000u);

    if (!sub_0000960C(serial_reg9_bit0, ctx, timeout))
        return -50;
    ctx->regs[9] |= 1u;
    ctx->regs[8] &= ~2u;
    return 0;
}

/* 0x0000EDC4: copy 514-byte SDRAM pattern across [0x10000000..0x11000000) with stride. */
unsigned int sub_0000EDC4(int stride_mult)
{
    unsigned int addr = 0x10000000u;
    unsigned int step = (unsigned int)(514 * stride_mult);
    unsigned int chunk = 514u;
    unsigned int rem = 0x01000000u;

    while (addr < 0x11000000u) {
        if (chunk > rem)
            chunk = rem;
        memcpy_thunk((void *)addr, (const void *)0x00021088u, chunk);
        rem -= chunk;
        addr += step;
    }
    return addr;
}

/* 0x00011D90: invoke active init-table callbacks, then create DMA HISR. */
void sub_00011D90(void)
{
    void **tbl = (void **)get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        unsigned int *obj = (unsigned int *)tbl[i];
        if (obj[3] != 0)
            ((void (*)(void *))obj[1])(obj);
    }
    dma_hisr_create();
}
