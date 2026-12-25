/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Clean-room batch: PMU clock/drv24, drv18/drv25/drv8/drv20, UART IRQ, delay_ms, ASN.1, NCS. */

#include "drv.h"
#include "libc.h"
#include "pmu.h"
#include "nucleus/nucleus.h"

extern const unsigned int g_asn1_len_lut[3];

extern int is_valid_slot_32(unsigned int slot);
extern int is_model_101(void);
extern int is_model_cx2(void);
extern unsigned int timer2_read_inv16(void);
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);
extern void vic_enable_irq(unsigned int idx);
extern void vic_disable_irq(unsigned int idx);
extern unsigned int pmu_freq_to_code(unsigned int freq);
extern unsigned int pmu_wait_c00_68f4(void);
extern unsigned int pmu_wait_3000_6924(void);
extern void pmu_setup_8_c00(void);
extern void pmu_setup_8_3000(void);
extern void *sub_00007FCC(void);
extern unsigned int sub_00012E24(void);
extern void sub_00000384(unsigned int a, unsigned int b, unsigned int c);
extern void sub_00011344(unsigned int addr, unsigned int val);
extern void *sub_0001A274(void);
extern void *sub_0001A5BC(void *dst, const void *src);
extern void sub_0001A208(void *p);
extern void sub_0001D8F0(void *p);

struct UartIrqCtx {
    volatile unsigned int * volatile regs;
    unsigned char irq;
};

/* 0x0000275C */
int drv18_cmd_3f4(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F4u;
    req.arg0 = slot;
    req.arg1 = 0;
    req.flags = 0;
    return drv_ioctl_18(&req);
}

/* 0x000027A0 */
int drv18_cmd_3f3(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F3u;
    req.arg0 = slot;
    req.arg1 = 0;
    req.flags = 0;
    return drv_ioctl_18(&req);
}

/* 0x000027E8 */
int drv18_cmd_3f2(unsigned int slot)
{
    struct DrvReq req;
    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3F2u;
    req.arg0 = slot;
    req.arg1 = 0;
    req.flags = 0;
    return drv_ioctl_18(&req);
}

/* 0x00005D64 */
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

/* 0x00005DA4 */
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

/* 0x00005DE4 */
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

/* 0x000060A8: compute PLL frequency code from table at 0x205CC+0x48. */
unsigned int pmu_pll_idx_to_code(int idx)
{
    const unsigned char *e = (const unsigned char *)g_pmu_freq_tbl + idx * 20;
    unsigned int bypass = *(const unsigned int *)(e + 0x58);
    if (bypass)
        return pmu_freq_to_code(0x016E3600u);
    {
        unsigned int div = *(const unsigned int *)(e + 0x50);
        unsigned int mul = *(const unsigned int *)(e + 0x4C);
        return pmu_freq_to_code(mul * __aeabi_uidiv(0x016E3600u, div));
    }
}

/* 0x00006954: toggle PMU rail state byte and invoke c00/3000 helper. */
void pmu_set_rail_state(unsigned char *obj, unsigned int rail, unsigned int state)
{
    if (rail > 1u || state > 2u)
        return;
    obj[rail + 0x56] = (unsigned char)state;
    if (state == 0) {
        if (rail == 1u)
            pmu_wait_3000_6924();
        else
            pmu_wait_c00_68f4();
    } else {
        if (rail == 1u)
            pmu_setup_8_3000();
        else
            pmu_setup_8_c00();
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

/* 0x00007890: drv25 write {u16 a, u16 b, u32 c} using caller cmd. */
int drv25_write_pkt(unsigned short a, unsigned short b, unsigned int c, unsigned int cmd)
{
    struct DrvReq req;
    struct {
        unsigned short a;
        unsigned short b;
        unsigned int c;
    } pkt;
    req.cmd = cmd;
    req.flags = 0;
    req.arg1 = (unsigned int)&pkt;
    pkt.a = a;
    pkt.b = b;
    pkt.c = c;
    drv_ioctl_25(&req);
    return req.arg0;
}

/* 0x000080E4: send cmd 0x3EE with in1=0 to handle from 0x7FCC. */
int drv_7fcc_cmd_3ee(void)
{
    struct DrvReq req;
    void *h = sub_00007FCC();
    if (!h)
        return -6;
    req.cmd = 0x3EEu;
    req.in1 = 0;
    req.flags = 0;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00008A98: disable UART IRQ and clear interrupt mask/status regs. */
void uart_irq_disable(struct UartIrqCtx *u)
{
    unsigned int old = rtos_control_interrupts(~0u);
    vic_disable_irq(u->irq);
    u->regs[0x38 / 4] = 0u;
    u->regs[0x44 / 4] = 0x7FFu;
    rtos_control_interrupts(old);
}

/* 0x00008ADC: clear UART IRQ status, enable interrupt mask, enable VIC IRQ. */
void uart_irq_enable(struct UartIrqCtx *u)
{
    unsigned int old = rtos_control_interrupts(~0u);
    u->regs[0x44 / 4] = 0x7FFu;
    u->regs[0x38 / 4] = 0x7F0u;
    vic_enable_irq(u->irq);
    rtos_control_interrupts(old);
}

/* 0x00009498: busy-wait delay using 32.768 kHz SP804 timer2. */
void delay_ms(unsigned int ms)
{
    unsigned int start = timer2_read_inv16();
    unsigned short ticks = (unsigned short)__aeabi_uidiv(ms << 15, 1000u);
    if (ticks == 0)
        return;
    while ((unsigned short)(timer2_read_inv16() - start) < ticks)
        ;
}

/* 0x00012DDC: remap CX II MMU region from model-specific SRAM+0x38. */
void mmu_remap_12ddc(unsigned int val)
{
    unsigned int *base = (unsigned int *)(!is_model_101() ? 0xA403F600u : 0xA4012EB0u);
    unsigned int addr = *(unsigned int *)((unsigned char *)base + 0x38);
    if (is_model_cx2())
        sub_00011344((addr >> 20) << 20, val);
}

/* 0x0000D4D8: update region 8 mapping under IRQ lock. */
void boot_d4d8(unsigned int arg)
{
    unsigned int old = rtos_control_interrupts(~0u);
    unsigned int prev = sub_00012E24();
    sub_00000384(8u, arg, 0u);
    mmu_remap_12ddc(prev);
    rtos_control_interrupts(old);
}

/* 0x0001007C: lookup ASN.1 header length delta for tag codes 13..15. */
unsigned int asn1_hdr_len_1007c(const void *p)
{
    unsigned short v;
    unsigned short code;
    memcpy_thunk(&v, p, 2u);
    code = (unsigned short)(((v >> 8) & 0xFu) - 13u);
    if (code <= 2u)
        return g_asn1_len_lut[code];
    return 0;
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
    drv_ioctl(call_11578_20(idx), &req);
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
    drv_ioctl(call_11578_20(idx), &req);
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
    drv_ioctl(call_11578_20(idx), &req);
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
    drv_ioctl(call_11578_20(idx), &req);
    *io = req.out0;
    return req.status;
}

/* 0x000191D8: compute DER/ASN.1 object encoded size. */
int asn1_object_size(int constructed, int length, int tag)
{
    int ret = length + 1;
    if (tag > 30) {
        do {
            ret++;
            tag >>= 7;
        } while (tag != 0);
    }
    if (constructed == 2 && length == 0)
        ret += 2;
    ret++;
    if (length > 127) {
        do {
            ret++;
            length >>= 8;
        } while (length != 0);
    }
    return ret;
}

/* 0x0001A630: allocate and copy object via 0x1A274/0x1A5BC, freeing on failure. */
void *obj_dup_1a630(const void *src)
{
    void *dst;
    void *res = 0;
    if (!src)
        return 0;
    dst = sub_0001A274();
    if (dst) {
        res = sub_0001A5BC(dst, src);
        if (!res)
            sub_0001A208(dst);
    }
    return res;
}
