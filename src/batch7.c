/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Clean-room batch 7: 0x81F4/0x8250/0xF40C chain, Nucleus task/obj wrappers,
 * hex/MMU/log/watchdog/FTDMAC020 DMA IRQ/cleanup helpers. */

#include <stdarg.h>

#include "drv.h"
#include "nucleus/nucleus.h"

extern unsigned char g_flag_a402a72c;

extern void *sub_00007FCC(unsigned int id);
extern void sub_00008644(unsigned char flag, const char *fmt, va_list ap);
extern void sub_000098B4(void *p);
extern void sub_00011344(unsigned int va, unsigned int val);
extern void sub_0001D8F0(void *p);
extern unsigned char get_flag_a402a72c(void);
extern unsigned char hex_char_to_nibble(int c);
extern unsigned int mmu_get_l1_entry(unsigned int va);
extern void drv15_set_u32_3e9(unsigned int val);

/* 0x000040B8: decrement refcount under lock, clearing flag on 0 or notifying. */
void drv_release_40b8(unsigned char *drv)
{
    unsigned char *ctx = *(unsigned char **)(drv + 0x4C);
    unsigned int count;

    rtos_protect(drv + 0x1C);
    count = *(unsigned int *)(ctx + 0x38);
    if (count != 0) {
        *(unsigned int *)(ctx + 0x38) = count - 1;
        count = 1;
    } else {
        *(unsigned int *)(ctx + 0x0C) = 0;
    }
    rtos_unprotect();
    if (count)
        sub_000098B4(ctx + 0x10);
}

/* 0x000081F4: send ioctl 0x3EB with byte argument to handle from 0x7FCC(id). */
int drv_7fcc_cmd_3eb(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h;

    if (arg == 0)
        return 0;
    h = sub_00007FCC(id);
    if (!h)
        return -6;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.in1 = (unsigned int)&arg;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00008250: call drv_7fcc_cmd_3eb using cached flag g_flag_a402a72c. */
int call_81f4_flag(unsigned char arg)
{
    return drv_7fcc_cmd_3eb(g_flag_a402a72c, arg);
}

/* 0x0000F40C: tail-call thunk to call_81f4_flag. */
int thunk_8250(unsigned char arg)
{
    return call_81f4_flag(arg);
}

/* 0x00010BEC: parse len hex characters into a 16-bit unsigned integer. */
unsigned short hex_str_to_u16(const char *s, unsigned int len)
{
    unsigned int acc = 0;
    unsigned int i = 0;

    while (i < len) {
        acc = ((acc << 4) & 0xFFFFu) + hex_char_to_nibble((unsigned char)s[i]);
        i++;
        acc &= 0xFFFFu;
    }
    return (unsigned short)acc;
}

/* 0x00011060: unmap all L1 MMU section entries with AP == 0. */
void mmu_unmap_ap0_sections(void)
{
    unsigned int i;

    for (i = 0; i < 4096u; i++) {
        unsigned int va = i << 20;
        unsigned int entry = mmu_get_l1_entry(va);
        if ((entry & 3u) == 2u && ((entry >> 10) & 3u) == 0u)
            sub_00011344(va, 0u);
    }
}

/* 0x00011974: variadic log call gated on obj->field_50. */
void log_if_enabled_11974(const unsigned char *obj, const char *fmt, ...)
{
    va_list ap;

    if (obj && *(const unsigned int *)(obj + 0x50)) {
        va_start(ap, fmt);
        sub_00008644(get_flag_a402a72c(), fmt, ap);
        va_end(ap);
    }
}

/* 0x00013138 (IDA split at +4: 0x0001313C): unlock, clear, disable, and clock-gate SP805 watchdog timer. */
int wdog_disable(void)
{
    volatile unsigned int *wdog = (volatile unsigned int *)0x90060000u;

    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0x00C / 4] = 1u;
    wdog[0xC00 / 4] = 0u;
    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0x008 / 4] = 0u;
    wdog[0xC00 / 4] = 0u;
    drv15_set_u32_3e9(13u);
    return 0;
}

/* 0x00016864: FTDMAC020 channel IRQ dispatcher (0xBC000000). */
void dma_ch_irq_handler(unsigned int ch)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int *tbl = g_nu_ee4c;
    void (*cb)(unsigned int, unsigned int);
    unsigned int flags = 0;
    unsigned int arg = 0;
    unsigned int mask;

    rtos_protect(tbl + 12);
    cb = (void (*)(unsigned int, unsigned int))tbl[ch];
    if (cb) {
        unsigned int tc = dma[0x04 / 4];
        unsigned int err_a = dma[0x0C / 4];
        unsigned int err_b = dma[0x0C / 4];
        flags = (((err_b >> ch) & 1u) << 16)
              | ((tc >> ch) & 1u)
              | (((err_a >> ch) >> 8) & 0x100u);
        arg = tbl[ch + 6];
        tbl[ch] = 0;
    }
    rtos_unprotect();
    if (cb)
        cb(flags, arg);
    mask = 1u << ch;
    dma[0x08 / 4] |= mask;
    dma[0x10 / 4] |= mask << 16;
    dma[0x10 / 4] |= mask;
}

/* 0x0001A8F8: free three optional pointer fields (+0x34/+0x38/+0x3C). */
int obj_free_fields_1a8f8(unsigned int *obj)
{
    if (obj[0x34 / 4])
        sub_0001D8F0((void *)obj[0x34 / 4]);
    if (obj[0x38 / 4])
        sub_0001D8F0((void *)obj[0x38 / 4]);
    if (obj[0x3C / 4])
        sub_0001D8F0((void *)obj[0x3C / 4]);
    return 1;
}
