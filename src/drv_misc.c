/* CFLAGS: -Os -fno-strict-aliasing */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern unsigned char g_flag_a402a72c;
extern unsigned int g_var_a70c;
extern unsigned int g_var_cc5c;
extern unsigned int g_var_8ba8;
extern unsigned int g_verbose_log;
extern unsigned int g_var_89f4;
extern unsigned int g_var_8830;
extern unsigned int g_var_8878;

struct NamedObj {
    unsigned char pad0[0x24];  /* +0x00..0x23 */
    unsigned char inline_name[0x50]; /* +0x24..0x73 */
    unsigned int use_ptr;      /* +0x74 */
    unsigned int pad1[2];      /* +0x78..0x7F */
    unsigned char *name_ptr;   /* +0x80 */
};

/* 0x000040B8: decrement refcount under lock, clearing flag on 0 or notifying. */
void drv_release_40b8(unsigned char *drv)
{
    unsigned char *ctx = *(unsigned char **)(drv + 0x4C);
    int notify = 0;

    TCT_Protect(drv + 0x1C);
    if (*(unsigned int *)(ctx + 0x38) != 0) {
        (*(unsigned int *)(ctx + 0x38))--;
        notify = 1;
    } else {
        *(unsigned int *)(ctx + 0x0C) = 0;
    }
    TCT_Unprotect();
    if (notify)
        SMC_Release_Semaphore(ctx + 0x10);
}

/* 0x00006F64: store value into g_var_a70c (PMU sleep/table state). */
void set_var_a70c(unsigned int val) { g_var_a70c = val; }
/* 0x0000DE48: return address of g_var_cc5c. */
unsigned int *get_var_cc5c_addr(void) { return &g_var_cc5c; }
/* 0x0000DE80: no-op stub returning 0. */
int stub_zero_de80(int a) { (void)a; return 0; }
/* 0x0000DED0: no-op stub returning 0. */
int stub_zero_ded0(void) { return 0; }
/* 0x0000DF6C: no-op stub returning 0 (checked on reboot mode 1). */
int stub_zero_df6c(void) { return 0; }
/* 0x0001156C: return address of driver list head pointer g_var_8ba8. */
struct DrvObj **get_var_8ba8_addr(void) { return (struct DrvObj **)&g_var_8ba8; }
/* 0x00011694: store value into g_verbose_log (logging/debug enable flag). */
void set_verbose_log(unsigned int val) { g_verbose_log = val; }
/* 0x000116B4: return object inline name or external name pointer. */
void *obj_get_name(struct DrvObj *drv)
{
    struct NamedObj *o = (struct NamedObj *)drv;
    if (!o)
        return 0;
    if (o->use_ptr)
        return o->name_ptr;
    return o->inline_name;
}
/* 0x00019EB4: return address of g_var_89f4. */
void *get_var_89f4_addr(void) { return &g_var_89f4; }
/* 0x0001652C: return address of g_var_8830. */
unsigned int *get_var_8830_addr(void) { return &g_var_8830; }
/* 0x00016538: return address of g_var_8878. */
unsigned int *get_var_8878_addr(void) { return &g_var_8878; }

struct UartIrqCtx {
    volatile unsigned int * volatile regs;
    unsigned char irq;
};

/* 0x0000275C: drv18 ioctl 0x3F4 for IRQ slot 0..32. */
int drv18_cmd_3f4(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F4u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}


/* 0x000027A0: drv18 ioctl 0x3F3 for IRQ slot 0..32. */
int drv18_cmd_3f3(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F3u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}


/* 0x000027E8: drv18 ioctl 0x3F2 for IRQ slot 0..32. */
int drv18_cmd_3f2(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F2u;
    req.arg0 = slot;
    req.flags = 0;
    req.arg1 = 0;
    return drv_ioctl_18(&req);
}


/* 0x00005D64: drv24 ioctl 0x3EA returning u32 result. */
unsigned int drv24_get_u32_3ea(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3EAu;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}


/* 0x00005DA4: drv24 ioctl 0x3EB returning u32 result. */
unsigned int drv24_get_u32_3eb(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3EBu;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}


/* 0x00005DE4: drv24 ioctl 0x3E9 returning u32 result. */
unsigned int drv24_get_u32_3e9(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3E9u;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}


/* 0x00007848: drv25 read u16 (cmd 0x3EB). */
int drv25_read_u16_3eb(unsigned short *out)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } tmp;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.arg1 = (unsigned int)&tmp;
    drv_ioctl_25(&req);
    *out = tmp.a;
    return req.arg0;
}


/* 0x0000788C: drv25 write {u16 a, u16 b, u32 c} (cmd 0x3EA). */
int drv25_write_pkt(unsigned short a, unsigned short b, unsigned int c)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } pkt;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.arg1 = (unsigned int)&pkt;
    pkt.a = a;
    pkt.b = b;
    pkt.c = c;
    drv_ioctl_25(&req);
    return req.arg0;
}


/* 0x000080E4: send cmd 0x3EE with in1=0 to handle from 0x7FCC. */
int drv_7fcc_cmd_3ee(unsigned int idx)
{
    struct DrvReq req;
    void *h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status;
}


/* 0x00008A98: disable UART IRQ and clear interrupt mask/status regs. */
void uart_irq_disable(struct UartIrqCtx *u)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    vic_disable_irq(u->irq);
    u->regs[0x38 / 4] = 0u;
    u->regs[0x44 / 4] = 0x7FFu;
    TCT_Control_Interrupts(old);
}


/* 0x00008ADC: clear UART IRQ status, enable interrupt mask, enable VIC IRQ. */
void uart_irq_enable(struct UartIrqCtx *u)
{
    unsigned int old = TCT_Control_Interrupts(~0u);
    u->regs[0x44 / 4] = 0x7FFu;
    u->regs[0x38 / 4] = 0x7F0u;
    vic_enable_irq(u->irq);
    TCT_Control_Interrupts(old);
}


/* 0x00012184: drv8 ioctl 0x3F3 with 3-word buffer, returning status and *out. */
int drv8_cmd_3f3(unsigned int a, unsigned int b, unsigned int *out)
{
    struct DrvReq req;
    unsigned int buf[3];
    req.cmd = 0x3F3u;
    buf[0] = a;
    buf[1] = b;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(drv_get_handle_8(), &req);
    *out = buf[2];
    return req.status;
}


/* 0x000129EC: drv20 ioctl 0x406. */
int drv20_cmd_406(unsigned int idx, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    req.arg3 = *io;
    req.in1 = in1;
    drv_ioctl(drv20_open(idx), &req);
    *io = req.out0;
    return req.status;
}


/* 0x00012AC0: drv20 ioctl 0x3F2. */
int drv20_cmd_3f2(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    req.arg0 = a;
    req.arg3 = *io;
    req.in1 = in1;
    drv_ioctl(drv20_open(idx), &req);
    *io = req.out0;
    return req.status;
}


/* 0x00012B08: drv20 ioctl 0x3E9. */
int drv20_cmd_3e9(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = a;
    req.arg3 = *io;
    req.in1 = in1;
    drv_ioctl(drv20_open(idx), &req);
    *io = req.out0;
    return req.status;
}


/* 0x00012B50: drv20 ioctl 0x3E8. */
int drv20_cmd_3e8(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg0 = a;
    req.arg3 = *io;
    req.in1 = in1;
    drv_ioctl(drv20_open(idx), &req);
    *io = req.out0;
    return req.status;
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
int serial_tx_write_byte(unsigned char arg)
{
    return drv_7fcc_cmd_3eb(g_flag_a402a72c, arg);
}


/* 0x0000F40C: tail-call thunk to serial_tx_write_byte. */
int thunk_serial_tx_write_byte(unsigned char arg)
{
    return serial_tx_write_byte(arg);
}


/* 0x00007F3C: compare lock-protected counters at +0x0C and +0x18. */
int nu_cmp_counts_7f3c(unsigned int *obj)
{
    unsigned int a, b;
    int res = 0;

    TCT_Protect(obj);
    b = obj[6];
    a = obj[3];
    if (b == a)
        res = 2;
    else if (b != 0)
        res = 1;
    TCT_Unprotect();
    return res;
}


/* 0x00008360: store flag byte and mirror to model-specific SRAM+0x68. */
void set_verbose_log_flag(unsigned int val)
{
    unsigned int *base;

    if (val > 1u)
        return;
    g_flag_a402a72c = (unsigned char)val;
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(unsigned int *)((unsigned char *)base + 0x68) = val;
}


/* 0x00013764: call 0x9E48(p) if p and 0x13A30(p) are non-zero. */
void dmc_free_if_in_pool(void *p)
{
    if (p && pool_free_by_range((unsigned int)p))
        DMC_Deallocate_Memory(p);
}


/* 0x000096B4: return Nucleus clock ticks elapsed since g_nu_tick_start. */
unsigned int nu_elapsed_ticks(void)
{
    return TMT_Retrieve_Clock() - g_nu_tick_start;
}


/* 0x00002A94: drv18 ioctl 0x3E9 with non-NULL ptr check. */
int drv18_cmd_3e9(unsigned int a, void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg0 = a;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_18(&req);
}


/* 0x00005CF4: drv24 ioctl 0x3ED with arg0/arg3. */
void drv24_cmd_3ed(unsigned int a, unsigned int b)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EDu;
        req.arg0 = a;
        req.arg3 = b;
        drv_ioctl(h, &req);
    }
}


/* 0x00012208: drv8 ioctl 0x3EE with 3-word stack arg. */
int drv8_cmd_3ee(unsigned int a, unsigned int b, unsigned int c)
{
    struct DrvReq req;
    unsigned int args[3];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    req.cmd = 0x3EEu;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x00008128: drv_7fcc_cmd_3ee on the active console port. */
int console_cmd_3ee(void)
{
    return drv_7fcc_cmd_3ee(g_flag_a402a72c);
}
