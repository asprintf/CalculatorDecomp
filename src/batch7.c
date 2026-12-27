/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing -fno-tree-dominator-opts */
/* Clean-room batch 7: 0x81F4/0x8250/0xF40C chain, Nucleus task/obj wrappers,
 * hex/MMU/log/watchdog/FTDMAC020 DMA IRQ/cleanup helpers. */

#include <stdarg.h>

#include "drv.h"
#include "nucleus/nucleus.h"

extern unsigned char g_flag_a402a72c;

extern void *drv7_get_handle(unsigned int id);
extern void console_vprintf_ch(unsigned char flag, const char *fmt, va_list ap);
extern void Sem_Release(void *p);
extern void mmu_set_l1_section(unsigned int va, unsigned int val);
extern void bn_mont_ctx_free(void *p);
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
        Sem_Release(ctx + 0x10);
}

/* 0x000081F4: send ioctl 0x3EB with byte argument to handle from 0x7FCC(id). */
int drv_7fcc_cmd_3eb(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h;

    if (arg == 0)
        return 0;
    h = drv7_get_handle(id);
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

extern unsigned short hex_str_to_u16(const char *s, unsigned int len);

/* 0x00011060: unmap all L1 MMU section entries with AP == 0. */
void mmu_unmap_ap0_sections(void)
{
    unsigned int i;

    for (i = 0; i < 4096u; i++) {
        unsigned int va = i << 20;
        unsigned int entry = mmu_get_l1_entry(va);
        if ((entry & 3u) == 2u && ((entry >> 10) & 3u) == 0u)
            mmu_set_l1_section(va, 0u);
    }
}

/* 0x00011974: variadic log call gated on obj->field_50. */
void log_if_enabled_11974(const unsigned char *obj, const char *fmt, ...)
{
    va_list ap;

    if (obj && *(const unsigned int *)(obj + 0x50)) {
        va_start(ap, fmt);
        console_vprintf_ch(get_flag_a402a72c(), fmt, ap);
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

/* 0x0001A8F8: free three optional pointer fields (+0x34/+0x38/+0x3C). */
int obj_free_fields_1a8f8(unsigned int *obj)
{
    if (obj[0x34 / 4])
        bn_mont_ctx_free((void *)obj[0x34 / 4]);
    if (obj[0x38 / 4])
        bn_mont_ctx_free((void *)obj[0x38 / 4]);
    if (obj[0x3C / 4])
        bn_mont_ctx_free((void *)obj[0x3C / 4]);
    return 1;
}
