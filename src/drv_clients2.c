/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Additional driver client ioctl wrappers (drv8, drv14, drv15, drv18, drv20, drv22, drv23, 0x11CB0). */

#include "drv.h"

extern void sub_00011CB0(struct DrvReq *req, int flag);
extern int is_valid_slot_32(unsigned int slot);
extern int rtos_control_interrupts(int mask);
extern void drv14_cmd_3ee(unsigned int arg);
extern void drv14_cmd_3ef(unsigned int arg);
extern void memcpy_thunk(void *dst, const void *src, unsigned int len);
extern void nop_12e7c(void);
extern unsigned int g_drv8_info_init_ec14;
extern int sha256_reset_153c(unsigned char *ctx);
extern int sub_00001388(unsigned char *ctx, const unsigned char *data, unsigned int len);
extern int sub_00001420(unsigned char *ctx, void *out, unsigned int *out_len);
extern void panic_code_16(void);
extern unsigned int g_var_ec00;
extern void *sub_00007FCC(unsigned int idx);
extern void set_var_8360(int val);
extern int sub_0000476C(unsigned int timeout);
extern unsigned int nand_div_page_size(unsigned int addr);
extern unsigned int nand_block_parity_4096(unsigned int addr);
extern void sub_000044D4(unsigned char *desc, unsigned char op, unsigned int arg0, unsigned int arg2);
extern unsigned int nand_geom_page_size(void);
extern unsigned int nand_geom_get_10(void);
extern unsigned int sub_0000463C(void);
extern void log_if_enabled_11974(void *h, const char *fmt, ...);

/* 0x00001350 */
void drv14_cmd_3ee(unsigned int arg)
{
    void *h = drv_get_handle_14();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        req.arg1 = arg;
        drv_ioctl(h, &req);
    }
}

/* 0x000013E8 */
void drv14_cmd_3ef(unsigned int arg)
{
    void *h = drv_get_handle_14();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        req.arg1 = arg;
        drv_ioctl(h, &req);
    }
}

/* 0x000026CC */
int drv18_cmd_3f6(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F6u;
    req.flags = 0;
    req.arg0 = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_18(&req);
}

/* 0x00002E64 */
int drv23_cmd_3fe(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3FEu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

/* 0x00002F04 */
int drv23_cmd_3fb(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    req.flags = 0;
    return drv_ioctl_23(&req);
}

/* 0x00002F94 */
int drv23_cmd_3f9(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F9u;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

/* 0x00002FD0 */
int drv23_cmd_3ee(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

/* 0x0000300C */
int drv23_cmd_3ed(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

/* 0x00003D44 */
unsigned int drv22_get_u32_3ed(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    return drv_ioctl_22(&req) != 0 ? 0u : req.arg0;
}

/* 0x00003D78 */
unsigned int drv22_get_3ed_shl20(void)
{
    return drv22_get_u32_3ed() << 20;
}

/* 0x00003DAC */
void drv22_set_arg1_3eb(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg1 = val;
    drv_ioctl_22(&req);
}

/* 0x00003DD4 */
unsigned int drv22_get_u32_3ea(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    return drv_ioctl_22(&req) != 0 ? 0u : req.arg0;
}

/* 0x00003E08 */
void drv22_set_pair_3e9(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = a;
    req.arg1 = b;
    drv_ioctl_22(&req);
}

/* 0x00007064 */
void drv15_cmd_40e(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    unsigned int tmp = b;
    req.cmd = 0x40Eu;
    req.arg0 = a;
    req.arg1 = (unsigned int)&tmp;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000070F4 */
void drv15_set_u32_3f7(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F7u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007120 */
unsigned char drv15_xfer_u8_3f6(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x00007150 */
void drv15_set_pair_3f5(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = a;
    req.arg1 = b;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007208 */
void drv15_set_40b(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x40Bu;
    req.arg0 = a;
    req.arg2 = b;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007238 */
void drv15_cmd_40d_409(void)
{
    struct DrvReq req;
    drv15_cmd_40d();
    req.cmd = 0x409u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007308 */
unsigned char drv15_xfer_u8_403(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x403u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x000073C8 */
void drv15_set_u32_401(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x401u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007420 */
void drv15_set_u32_3ff(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3FFu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x0000758C */
void drv15_set_u32_3f1(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F1u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x0000767C */
void drv15_set_u32_3ee(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000076A8 */
void drv15_set_u32_3ed(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000076FC */
unsigned int drv15_xfer_u32_3eb(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007780 */
void drv15_set_u32_3ea(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000077AC */
void drv15_set_u32_3e9(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00011D38 */
void drv_11cb0_cmd_82(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x82u;
    req.arg0 = arg;
    sub_00011CB0(&req, 0);
}

/* 0x00011D60 */
void drv_11cb0_cmd_6e_6f(int flag)
{
    struct DrvReq req;
    req.cmd = (flag == 0) ? 0x6Eu : 0x6Fu;
    sub_00011CB0(&req, 0);
}

/* 0x000120D4 */
unsigned char drv8_get_u8_3f5(void)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = 0;
    drv_ioctl(drv_get_handle_8(), &req);
    return (unsigned char)req.arg0;
}

/* 0x000121CC */
unsigned int drv8_cmd_3ef(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    unsigned int pair[2];
    pair[0] = a;
    pair[1] = b;
    req.cmd = 0x3EFu;
    req.arg1 = (unsigned int)pair;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.arg0;
}

/* 0x00012248 */
int drv8_cmd_3ed(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    unsigned int pair[2];
    pair[0] = a;
    pair[1] = b;
    req.cmd = 0x3EDu;
    req.arg1 = (unsigned int)pair;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x00012A60 */
int drv20_cmd_3fd(unsigned int idx, unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.arg0 = a;
    req.arg3 = b;
    drv_ioctl(call_11578_20(idx), &req);
    return req.status;
}

/* 0x00012B94 */
int drv20_cmd_407(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    req.arg1 = arg;
    drv_ioctl(call_11578_20(idx), &req);
    return req.status;
}

/* 0x0000166C */
int sub_0000166C(unsigned int *a1, unsigned int *a2, unsigned char *a3)
{
    void *h = drv_get_handle_17();
    struct DrvReq req;
    struct {
        unsigned int w0;
        unsigned int w1;
        unsigned char b;
    } out;
    int r = 0;

    if (h) {
        req.cmd = 1000u;
        req.arg1 = (unsigned int)&out;
        r = drv_ioctl(h, &req);
        *a1 = out.w1;
        *a2 = out.w0;
        *a3 = out.b;
    }
    return r;
}

/* 0x00002708 */
int sub_00002708(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return -113;
    req.cmd = 0x3F5u;
    req.arg0 = arg;
    req.arg1 = 0;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return -113;
    return (int)req.arg0;
}

/* 0x00002830 */
int sub_00002830(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F1u;
    req.flags = 0;
    req.arg0 = arg;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x00002880 */
int sub_00002880(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F0u;
    req.flags = 0;
    req.arg0 = arg;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x000028CC */
int sub_000028CC(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3EFu;
    req.flags = 0;
    req.arg0 = arg;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x0000291C */
int sub_0000291C(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* 0x00002968 */
int sub_00002968(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* 0x000029B4 */
int sub_000029B4(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* 0x000029FC */
int sub_000029FC(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* 0x00002A48 */
int sub_00002A48(unsigned int slot, unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(slot))
        return -113;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.arg0 = slot;
    req.arg1 = arg;
    return drv_ioctl_18(&req);
}

/* 0x000078D0 */
unsigned int sub_000078D0(unsigned short *a1, unsigned short *a2, unsigned int *a3)
{
    struct DrvReq req;
    struct {
        unsigned short w0;
        unsigned short w1;
        unsigned int w2;
    } out;

    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg1 = (unsigned int)&out;
    drv_ioctl_25(&req);
    *a1 = out.w0;
    *a2 = out.w1;
    *a3 = out.w2;
    return req.arg0;
}

/* 0x00012134 */
int sub_00012134(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short *a4)
{
    struct DrvReq req;
    struct {
        unsigned int pad0;
        unsigned int f04;
        unsigned int pad1;
        unsigned int f0c;
        unsigned int f10;
        unsigned int pad2;
        unsigned short f18;
    } p;

    req.cmd = 0x3F0u;
    p.f04 = a2;
    p.f0c = a3;
    req.arg1 = (unsigned int)&p;
    p.f10 = a1;
    p.f18 = *a4;
    drv_ioctl(drv_get_handle_8(), &req);
    *a4 = p.f18;
    return req.status;
}

/* 0x00012344 */
int sub_00012344(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
{
    struct DrvReq req;
    struct {
        unsigned int f00;
        unsigned int f04;
        unsigned int f08;
        unsigned int pad0;
        unsigned int f10;
        unsigned char f14;
        unsigned char pad1;
        unsigned short f16;
    } p;

    req.cmd = 0x3ECu;
    p.f00 = a1;
    p.f04 = a2;
    p.f08 = a3;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    req.arg1 = (unsigned int)&p;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x00012390 */
int sub_00012390(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
{
    struct DrvReq req;
    struct {
        unsigned int f00;
        unsigned int f04;
        unsigned int f08;
        unsigned int pad0;
        unsigned int f10;
        unsigned char f14;
        unsigned char pad1;
        unsigned short f16;
    } p;

    req.cmd = 0x3EBu;
    p.f00 = a1;
    p.f04 = a2;
    p.f08 = a3;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    req.arg1 = (unsigned int)&p;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x00012C84 */
int sub_00012C84(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                 unsigned int a5, unsigned char *a6, unsigned int a7)
{
    struct DrvReq req;
    unsigned int args[5];

    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
    args[4] = a5;
    req.cmd = 0x3EBu;
    req.flags = a7;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_16(), &req);
    *a6 = (unsigned char)req.arg0;
    return req.status;
}

/* 0x00012CDC */
int sub_00012CDC(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                 unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;
    unsigned int args[5];

    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
    args[4] = a5;
    req.cmd = 0x3EAu;
    req.flags = a8;
    req.arg1 = (unsigned int)args;
    req.arg3 = a7;
    req.in1 = a6;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012D38 */
int sub_00012D38(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                 unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;
    unsigned int args[5];

    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
    args[4] = a5;
    req.cmd = 0x3ECu;
    req.flags = a8;
    req.arg1 = (unsigned int)args;
    req.arg3 = a7;
    req.in1 = a6;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012D90 */
int sub_00012D90(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                 unsigned int a5, unsigned int a6)
{
    struct DrvReq req;
    unsigned int args[5];

    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
    args[4] = a5;
    req.cmd = 0x3E9u;
    req.flags = a6;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

static unsigned int sha_bswap32(unsigned int w)
{
    unsigned int b0 = w >> 24;
    unsigned int b1 = (w & 0x00FF0000u) >> 8;
    unsigned int b2 = (w & 0x0000FF00u) << 8;
    unsigned int b3 = w << 24;
    __asm__ volatile("" : "+r"(b0));
    return b0 | b3 | b1 | b2;
}

/* 0x00001218: submit 64-byte block to SHA-256 hardware engine (0xCC000000). */
int sub_00001218(unsigned char *ctx)
{
    int saved = rtos_control_interrupts(-1);
    unsigned int cmd = ctx[0x40] ? 10u : 14u;
    volatile unsigned int *hw = (volatile unsigned int *)0xCC000010u;
    unsigned int i;

    for (i = 0; i < 16u; i++) {
        unsigned int w = *(const unsigned int *)(ctx + i * 4u);
        hw[i] = sha_bswap32(w);
    }
    *(volatile unsigned int *)0xCC000000u = cmd;
    while (*(volatile unsigned int *)0xCC000000u & 0x800u)
        ;
    ctx[0x40] = 0;
    ctx[0x41] = 0;
    return rtos_control_interrupts(saved);
}

/* 0x00001388: append bytes to SHA-256 staging buffer, flushing full 64-byte blocks. */
int sub_00001388(unsigned char *ctx, const unsigned char *data, unsigned int len)
{
    unsigned int i;

    *(unsigned int *)(ctx + 0x44) += len;
    for (i = 0; i < len; i++) {
        unsigned char idx = ctx[0x41];
        ctx[idx] = data[i];
        idx = (unsigned char)(idx + 1u);
        ctx[0x41] = idx;
        if (idx == 64u)
            drv14_cmd_3ee((unsigned int)ctx);
    }
    return 0;
}

/* 0x00001420: pad and finalize SHA-256 hash into out (requires *out_len >= 32). */
int sub_00001420(unsigned char *ctx, void *out, unsigned int *out_len)
{
    volatile unsigned char *vctx = ctx;
    unsigned char tmp[32];
    unsigned int total;
    unsigned int bits_lo;
    unsigned int idx;

    if (*out_len < 32u) {
        nop_12e7c();
        return 0xFF;
    }
    *out_len = 32u;
    total = *(const unsigned int *)(ctx + 0x44);
    bits_lo = total << 3;
    idx = vctx[0x41];
    vctx[idx] = 0x80u;
    idx = (idx + 1u) & 0xFFu;
    vctx[0x41] = (unsigned char)idx;
    if (idx > 56u) {
        while (idx <= 63u) {
            vctx[idx] = 0;
            idx = (idx + 1u) & 0xFFu;
        }
        vctx[0x41] = (unsigned char)idx;
        drv14_cmd_3ee((unsigned int)ctx);
    }
    idx = vctx[0x41];
    while (idx <= 55u) {
        vctx[idx] = 0;
        idx = (idx + 1u) & 0xFFu;
    }
    vctx[0x41] = (unsigned char)idx;
    *(volatile unsigned int *)(ctx + idx) = (total >> 29) << 24;
    idx = (vctx[0x41] + 4u) & 0xFFu;
    vctx[0x41] = (unsigned char)idx;
    *(volatile unsigned int *)(ctx + idx) = sha_bswap32(bits_lo);
    vctx[0x41] = (unsigned char)(idx + 4u);
    drv14_cmd_3ee((unsigned int)ctx);
    drv14_cmd_3ef((unsigned int)tmp);
    memcpy_thunk(out, tmp, 32u);
    nop_12e7c();
    return 0;
}

/* 0x00012284 */
int sub_00012284(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    args[0] = a0;
    args[1] = a1;
    args[2] = 0;
    args[4] = a2;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    req.cmd = 0x3F2u;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

/* 0x000122E4 */
int sub_000122E4(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    args[0] = a0;
    args[1] = a1;
    args[2] = 0;
    args[4] = a2;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    req.cmd = 0x3F1u;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

/* 0x000123E0 */
int sub_000123E0(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[7];

    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    req.cmd = 0x3EAu;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

/* 0x00012440 */
int sub_00012440(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[7];

    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    req.cmd = 0x3E9u;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

/* 0x000124D0: lazily query drv8 cmd 0x3E8 into g_drv_info_8364. */
void sub_000124D0(void)
{
    struct DrvReq req;
    unsigned char buf[44];

    if (g_drv8_info_init_ec14)
        return;
    req.cmd = 0x3E8u;
    req.status = (int)0x80000001u;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(drv_get_handle_8(), &req);
    if (req.status == 0) {
        memcpy_thunk(&g_drv_info_8364, buf, 44u);
        g_drv8_info_init_ec14 = 1u;
    }
}

/* 0x00001574: one-shot SHA-256 hash over buffer in 32 KiB chunks with canary check. */
int sub_00001574(const unsigned char *data, unsigned int len, void *out, unsigned int out_len)
{
    unsigned int canary = g_var_ec00;
    unsigned char ctx[72];
    int rc;

    rc = sha256_reset_153c(ctx);
    while (rc == 0 && len != 0u) {
        unsigned int chunk = len < 0x8000u ? len : 0x8000u;
        rc = sub_00001388(ctx, data, chunk);
        data += chunk;
        len -= chunk;
    }
    if (rc == 0) {
        unsigned int olen = out_len;
        rc = sub_00001420(ctx, out, &olen);
    } else {
        nop_12e7c();
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00003240: simple one-shot SHA-256 hash with canary check. */
void sub_00003240(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len)
{
    unsigned int canary = g_var_ec00;
    unsigned char ctx[72];

    sha256_reset_153c(ctx);
    sub_00001388(ctx, data, len);
    sub_00001420(ctx, out, out_len);
    if (canary != g_var_ec00)
        panic_code_16();
}

/* 0x00008018: update 32-byte key/config in drv7 handle and invoke lifecycle callbacks. */
int sub_00008018(unsigned int idx, const void *src)
{
    unsigned int *h = (unsigned int *)sub_00007FCC(idx);
    unsigned char *ctx;

    if (!src || !h || !(ctx = (unsigned char *)h[76 / 4]))
        return -1;
    ((void (*)(void *))h[1])(h);
    memcpy_thunk(ctx + 124, src, 32u);
    set_var_8360(0);
    ((void (*)(void *, unsigned int, unsigned int))h[0])(h, h[5], h[6]);
    set_var_8360(1);
    drv_cmd_6e_6f((struct DrvObj *)h, 1);
    return 0;
}

/* 0x0000809C: read 32-byte block at ctx+124 from drv7 handle. */
int sub_0000809C(unsigned int idx, void *dst)
{
    unsigned int *h = (unsigned int *)sub_00007FCC(idx);
    unsigned char *ctx;

    if (!dst || !h || !(ctx = (unsigned char *)h[76 / 4]))
        return -1;
    memcpy_thunk(dst, ctx + 124, 32u);
    return 0;
}

/* 0x00008138: query drv7 cmd 0x3ED, returning 1 if status == 0 else 0 (or -6 if no handle). */
int sub_00008138(unsigned int idx)
{
    struct DrvReq req;
    void *h = sub_00007FCC(idx);

    if (!h)
        return -6;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.arg1 = 0;
    drv_ioctl(h, &req);
    return req.status == 0 ? 1 : 0;
}

/* 0x00008194: drv7 cmd 0x3EC with output buffer pointer. */
int sub_00008194(unsigned int idx, void *out)
{
    struct DrvReq req;
    void *h;

    if (!out)
        return -1;
    h = sub_00007FCC(idx);
    if (!h)
        return -6;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.in1 = (unsigned int)out;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00008264: drv7 cmd 0x3EA with non-empty C string. */
int sub_00008264(unsigned int idx, const char *s)
{
    struct DrvReq req;
    void *h;

    if (!s)
        return -1;
    if (s[0] == '\0')
        return 0;
    h = sub_00007FCC(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.in1 = (unsigned int)s;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x000082D8: drv7 cmd 0x3E9 with buffer and length. */
int sub_000082D8(unsigned int idx, const unsigned char *buf, unsigned int len)
{
    struct DrvReq req;
    void *h;

    if (!buf)
        return -1;
    if (buf[0] == '\0' || len == 0u)
        return 0;
    h = sub_00007FCC(idx);
    if (!h)
        return -6;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg3 = len;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00004A6C: SPI NAND page read (load page into cache, wait, read bytes). */
int sub_00004A6C(unsigned int addr, void *buf, unsigned int col, unsigned int len, int quad)
{
    unsigned int desc[5];
    int rc;

    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 19u, nand_div_page_size(addr), 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, quad ? 107u : 11u, nand_block_parity_4096(addr) | col, len);
    return sub_00012CDC(desc[0], desc[1], desc[2], desc[3], desc[4], (unsigned int)buf, len, 100u);
}

/* 0x00004C10: read full NAND page + spare area via sub_00004A6C. */
int sub_00004C10(unsigned int addr, void *buf, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_get_10());

    return sub_00004A6C(addr, buf, 0u, total, quad) == 0 ? 1 : 0;
}

/* 0x00004FC4: read full NAND page + spare and verify ECC status reg 0xC0. */
int sub_00004FC4(unsigned int addr, void *buf, unsigned int unused, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_get_10());
    int rc;

    (void)unused;
    rc = sub_00004A6C(addr, buf, 0u, total, quad);
    if (rc == 0) {
        rc = (int)sub_0000463C();
        if (rc != 0)
            log_if_enabled_11974(drv_get_handle_8(), (const char *)0x000204B9u, addr);
    } else {
        log_if_enabled_11974(drv_get_handle_8(),
                             "Read status error at location: 0x%x Error: %d\r\n", addr, rc);
    }
    return rc == 0 ? 1 : 0;
}

extern int sub_00012C84(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4,
                        unsigned int a5, unsigned char *out, unsigned int timeout);
extern unsigned int drv24_get_u32_3e9(unsigned int idx);
extern void rtos_protect(void *p);
extern void rtos_unprotect(void);
extern int sub_000099FC(void *p, int timeout);
extern int is_model_cx2(void);
extern int sub_00002A48(unsigned int slot, unsigned int arg);
extern int sub_0000291C(unsigned int slot, unsigned int arg);
extern void delay_ms_thunk(unsigned int ms);

/* 0x000031F4: wrapper calling 0x00011EF0 with drv24 offset + base. */
int sub_000031F4(unsigned int *ctx, unsigned int arg)
{
    unsigned int *sub = (unsigned int *)ctx[0];
    unsigned int base = sub[5];
    unsigned int off = drv24_get_u32_3e9(0u) + sub[6];
    int ok = ((int (*)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int))0x00011EF0u)(
        arg, base, off, 0u, 0u, 0u);

    return (ok & 0xFF) ? 0 : -104;
}

/* 0x0000406C: acquire driver refcount/lock under RTOS protection. */
void sub_0000406C(unsigned char *drv)
{
    unsigned int *ctx = *(unsigned int **)(drv + 76);
    unsigned int wait;

    rtos_protect(drv + 28);
    if (ctx[3] != 0u)
        ctx[56 / 4]++;
    wait = ctx[56 / 4];
    ctx[3] = 1u;
    rtos_unprotect();
    if (wait != 0u)
        sub_000099FC(ctx + 4, -1);
}

/* 0x00004474: one-time CX2 hardware probe via GPIO slot 29 and 0x00003F04. */
unsigned int sub_00004474(unsigned char *drv)
{
    unsigned int *ctx = *(unsigned int **)(drv + 76);

    if (is_model_cx2() && ctx[0] == 0u) {
        sub_00002A48(29u, 0u);
        sub_0000291C(29u, 0u);
        delay_ms_thunk(2u);
        if (((int (*)(void))0x00003F04u)() == 0)
            ctx[1] = 1u;
        ctx[0] = 1u;
    }
    return ctx[1];
}

/* 0x0000481C: program 128-byte NAND spare area and check status reg 0xC0. */
int sub_0000481C(unsigned int addr, unsigned char *buf, int quad, unsigned int tag)
{
    unsigned int col = nand_geom_page_size();
    unsigned int op = quad ? 0x32u : 0x02u;
    unsigned int desc[5];
    unsigned char st;
    int rc;

    if (tag == 0x20464658u)
        buf[55] = 15u;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 6u, 0u, 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, (unsigned char)op, nand_block_parity_4096(addr) | col, 128u);
    rc = sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], buf, 128u, 100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 16u, nand_div_page_size(addr), 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 15u, 0xC0u, 0u);
    rc = sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u);
    if (rc == 0 && (st & 8u))
        return (int)0x80000002u;
    return rc;
}

/* 0x00004C58: read 100 bytes from SPI NAND OTP page 1 with reg 0xB0 save/restore. */
int sub_00004C58(void *buf)
{
    unsigned int desc[5];
    unsigned char saved;
    unsigned char val;
    int rc;

    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 15u, 0xB0u, 0u);
    rc = sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &saved, 100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 0x1Fu, 0xB0u, 1u);
    val = 0x40u;
    rc = sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], &val, 1u, 100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 19u, 1u, 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc == 0) {
        rc = sub_0000476C(100u);
        if (rc == 0) {
            sub_000044D4((unsigned char *)desc, 11u, 0u, 100u);
            sub_00012CDC(desc[0], desc[1], desc[2], desc[3], desc[4], (unsigned int)buf, 100u, 100u);
        }
    }
    sub_000044D4((unsigned char *)desc, 0x1Fu, 0xB0u, 1u);
    val = saved;
    return sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], &val, 1u, 100u);
}

extern int memcmp(const void *a, const void *b, unsigned int n);
extern unsigned int drv24_get_u32_3e9(unsigned int idx);
extern unsigned int drv_align_down_12564(unsigned int addr);
extern unsigned int drv_get_shift_size(void);
extern unsigned int drv_get_total_size(void);
extern int warn_121cc(unsigned int addr);
extern int warn_12248(unsigned int addr);
extern void zero_pair_struct(void *p);
extern int sub_00009E48(void *p);
extern int sub_0000A360(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern unsigned int sub_0001379C(int size);
extern void call_9e48_if_ready(void *p);
extern int sub_0001273C(unsigned int addr, const void *buf, unsigned int len);
extern int sub_00012868(unsigned int addr, void *buf, unsigned int len);
extern void init_ec58_once(void);
extern void dma_hisr_init(void);
extern unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback);
extern void drv_11cb0_cmd_82(unsigned int arg);
extern void sub_0000FDF0(void);
extern void call_82c4_if_8360(const char *s);
extern unsigned int g_var_8360;

/* 0x000134BC: scan block from addr for first erased page (*buf == ~0U). */
int sub_000134BC(unsigned int addr)
{
    unsigned int start = drv_align_down_12564(addr);
    unsigned int end = start + drv_get_total_size();
    unsigned int *buf = (unsigned int *)sub_0001379C(2048);
    int ret = -1;

    if (!buf)
        return -1;
    while (addr < end) {
        unsigned int step = drv_get_shift_size();
        if (sub_00012868(addr, buf, step) == 0)
            break;
        if (*buf == 0xFFFFFFFFu) {
            ret = (int)addr;
            break;
        }
        addr += drv_get_shift_size();
    }
    call_9e48_if_ready(buf);
    return ret;
}

/* 0x00007968: read last 8-byte entry from NAND log block or zero out. */
void sub_00007968(void *out)
{
    unsigned int base = drv24_get_u32_3e9(2u);
    int cur = sub_000134BC(base);
    unsigned int pos;

    if (cur == -1) {
        pos = base + drv_get_total_size();
    } else if ((unsigned int)cur != base) {
        pos = (unsigned int)cur;
    } else {
        zero_pair_struct(out);
        return;
    }
    if (sub_00012868(pos - drv_get_shift_size(), out, 8u) == 0)
        zero_pair_struct(out);
}

/* 0x000079D0: append 8-byte entry to NAND log block if changed. */
int sub_000079D0(void *cur_entry, const void *new_entry)
{
    unsigned int base;
    int pos;

    if (memcmp(cur_entry, new_entry, 8u) == 0)
        return 1;
    base = drv24_get_u32_3e9(2u);
    pos = sub_000134BC(base);
    if (pos == -1) {
        if (warn_12248(base) != 0)
            return 0;
        pos = (int)base;
    }
    if (sub_0001273C((unsigned int)pos, new_entry, 8u) != 8)
        return 0;
    memcpy_thunk(cur_entry, new_entry, 8u);
    return 1;
}

/* 0x00007A50: dispatch ioctl requests (1, 7, 100..101, 1001..1004) for log driver. */
void sub_00007A50(const unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    unsigned short *state = *(unsigned short **)(drv[7] + 76u);
    unsigned short *arg = (unsigned short *)req[4];

    req[2] = 0u;
    if ((int)cmd > 101) {
        if (cmd == 1002u) {
            req[3] = (unsigned int)sub_000079D0(state, arg);
        } else if (cmd == 1001u) {
            req[3] = 0u;
            memcpy_thunk(arg, state, 8u);
        } else if (cmd == 1003u) {
            req[3] = 0u;
            *arg = *state;
        } else if (cmd == 1004u) {
            sub_00007968(state);
        } else {
            req[2] = (unsigned int)-6;
        }
    } else if ((int)cmd < 100) {
        if (cmd == 1u)
            sub_00007968(state);
        else if (cmd != 7u)
            req[2] = (unsigned int)-6;
    }
}

/* 0x00011DDC: probe and initialize all drivers in the registration table. */
void sub_00011DDC(void)
{
    unsigned int *tbl = (unsigned int *)get_var_8ba8_addr();
    int count = (int)get_init_table_count();
    int i;

    init_ec58_once();
    dma_hisr_init();
    for (i = 0; i < count; i++) {
        unsigned char *drv = (unsigned char *)tbl[i];
        if (*(unsigned int *)(drv + 16) == 0u
            && (*(int (**)(void *))(drv + 8))(drv) != 0) {
            unsigned int h0 = irq_table_get_handler(drv[96], 0u);
            unsigned int h1 = irq_table_get_handler(drv[97], 1u);
            (*(void (**)(void *, unsigned int, unsigned int))(drv + 0))(drv, h0, h1);
            drv_11cb0_cmd_82(*(unsigned int *)(drv + 100));
        }
    }
    if (g_var_8360 != 0u)
        sub_0000FDF0();
    call_82c4_if_8360("Driver initialization complete.\r\n");
}

/* 0x00012004: write buffer across NAND blocks skipping bad blocks. */
int sub_00012004(const unsigned char *buf, unsigned int len, unsigned int addr)
{
    while (len != 0u && addr < drv24_get_u32_3e9(13u)) {
        unsigned int blk = drv_align_down_12564(addr);
        if (addr == blk && warn_121cc(blk) != 0) {
            addr += drv_get_total_size();
        } else {
            int n = sub_0001273C(addr, buf, len);
            if (n > 0) {
                addr += (unsigned int)n;
                buf += n;
                len -= (unsigned int)n;
                drv_get_total_size();
            }
        }
    }
    return len == 0u;
}

extern unsigned int g_var_ec00;
extern void panic_code_16(void);
extern void *memset(void *s, int c, unsigned int n);
extern unsigned int nand_geom_page_align_down(unsigned int addr);
extern int sub_00004DB8(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode);
extern void sub_0000517C(void *dst, const void *src, unsigned int len);
extern void sub_00005310(const void *src, void *dst, unsigned int len);
extern void *drv_get_handle_8(void);
extern unsigned int drv_align_down_12540(unsigned int addr);
extern unsigned int drv_get_info_18(void);
extern unsigned int drv_span_units(unsigned int addr);
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

/* 0x00004980: program spare data across consecutive NAND pages. */
int sub_00004980(unsigned char *req, unsigned int flags)
{
    unsigned int guard = g_var_ec00;
    unsigned char *spare = *(unsigned char **)(req + 8);
    unsigned int addr = nand_geom_page_align_down(*(unsigned int *)(req + 4));
    unsigned int count = *(unsigned short *)(req + 22);
    unsigned int opt = *(unsigned int *)(req + 16);
    unsigned char tmp[128];
    int rc = -51;
    unsigned int i;

    if (!spare) {
        spare = tmp;
        memset(tmp, 0xFF, 128u);
    }
    if (opt == 0u)
        req[20] = 0u;
    for (i = 0u; i < count; i++, addr += nand_geom_page_size()) {
        rc = sub_0000481C(addr, spare, (int)flags, *(unsigned int *)req);
        if (rc != 0)
            break;
        if (spare == tmp)
            memset(spare, 0xFF, 128u);
        else
            spare += nand_geom_get_10();
    }
    *(unsigned short *)(req + 22) = (unsigned short)i;
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00005050: read pages and optional spare data with up to 5 retries per page. */
int sub_00005050(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                 unsigned short *count_io, unsigned int arg4)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf = 0;
    unsigned int i;
    int rc = -1;

    if (sub_0000A360(
            *(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return -1;
    for (i = 0u; i < *count_io; i++) {
        int tries, ok = 0;
        for (tries = 0; tries < 5; tries++) {
            if (sub_00004C10(cur, buf, (int)arg4)) {
                ok = 1;
                break;
            }
        }
        if (!ok) {
            rc = -1;
            break;
        }
        if (data_out)
            memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
        if (spare_out)
            memcpy_thunk(spare_out + i * nand_geom_get_10(), buf + nand_geom_page_size(), nand_geom_get_10());
        rc = 0;
        cur += nand_geom_page_size();
    }
    *count_io = (unsigned short)i;
    sub_00009E48((void *)(buf));
    return rc;
}

/* 0x0000520C: write pages with optional spare data via sub_00004DB8. */
int sub_0000520C(unsigned int flags, unsigned int addr, const unsigned char *data,
                 const unsigned char *spare, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    unsigned int guard = g_var_ec00;
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned short i;
    int rc = (int)0x80000001u;
    unsigned char tmp[128];

    if (!spare)
        spare_stride = 0u;
    for (i = 0u; i < *count_io; i++) {
        memset(tmp, 0xFF, 128u);
        sub_0000517C(tmp, spare, spare_stride);
        rc = sub_00004DB8(cur, (unsigned int)data, tmp, flags, (int)arg6);
        if (rc != 0) {
            log_if_enabled_11974(drv_get_handle_8(),
                                 "Write status error at location: 0x%x Error: %d\r\n", cur, rc);
            break;
        }
        spare += spare_stride;
        data += nand_geom_page_size();
        cur += nand_geom_page_size();
    }
    *count_io = i;
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00005480: read pages and extract spare data with up to 5 retries per page. */
int sub_00005480(unsigned int flags, unsigned int addr, unsigned char *data_out,
                 unsigned char *spare_out, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf = 0;
    unsigned short i;
    int ok = 0;

    if (!spare_out)
        spare_stride = 0u;
    if (sub_0000A360(
            *(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return 0;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        ok = 0;
        for (tries = 0; tries < 5; tries++) {
            ok = sub_00004FC4(cur, buf, flags, (int)arg6);
            if (ok)
                break;
        }
        if (!ok)
            break;
        memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
        sub_00005310(buf + nand_geom_page_size(), spare_out + spare_stride * i, spare_stride);
        cur += nand_geom_page_size();
    }
    sub_00009E48((void *)(buf));
    *count_io = i;
    return ok;
}

/* 0x00011EF0: read across NAND blocks skipping bad blocks with progress callback. */
int sub_00011EF0(unsigned char *dst, int len, unsigned int addr,
                 unsigned int pct_start, unsigned int pct_end,
                 void (*progress_cb)(unsigned short))
{
    unsigned int end = drv_get_total_size() * drv_get_info_18() - 1u;
    unsigned int acc = 0u;
    int rem = len;

    while (rem > 0 && addr < end) {
        unsigned int blk = drv_align_down_12564(addr);
        if (addr == blk && warn_121cc(blk) != 0) {
            addr += drv_get_total_size();
        } else {
            int n = sub_00012868(addr, dst, (unsigned int)rem);
            if (n <= 0)
                return 0;
            rem -= n;
            dst += n;
            addr += (unsigned int)n;
            if (progress_cb) {
                acc += (unsigned int)n;
                if (acc >= 0x8000u) {
                    unsigned short p = (unsigned short)__aeabi_uidiv(
                        (unsigned int)(len - rem) * (pct_end - pct_start), (unsigned int)len);
                    acc = 0u;
                    progress_cb((unsigned short)(p + pct_start));
                }
            }
        }
    }
    if (rem != 0)
        return 0;
    if (progress_cb)
        progress_cb((unsigned short)pct_end);
    return 1;
}

/* 0x0001273C: write NAND units, padding partial single-unit writes with 0xFF. */
int sub_0001273C(unsigned int addr, const void *src, unsigned int len)
{
    unsigned int aligned = drv_align_down_12540(addr);
    void *tmp = 0;
    const void *wbuf;
    unsigned short count;
    int rc;

    if (len >= drv_get_shift_size()) {
        unsigned int unit = drv_get_shift_size();
        unsigned int span = drv_span_units(aligned);
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > span)
            count = (unsigned short)span;
        wbuf = src;
        len = drv_get_shift_size() * count;
    } else {
        unsigned char *h = (unsigned char *)drv_get_handle_8();
        unsigned int unit = drv_get_shift_size();
        if (sub_0000A360(
                *(unsigned int *)(h + 20), &tmp, unit, 0u) != 0)
            return -1;
        memset(tmp, 0xFF, drv_get_shift_size());
        memcpy_thunk(tmp, src, len);
        wbuf = tmp;
        count = 1u;
    }
    rc = sub_000123E0(0x20525757u, aligned, (unsigned int)wbuf, 0u, 0u, &count);
    if (tmp)
        sub_00009E48((void *)(tmp));
    return rc != 0 ? -1 : (int)len;
}

extern int sub_00012440(unsigned int cmd, unsigned int arg1, unsigned int buf, unsigned int arg3, unsigned short arg4, unsigned short *count);

/* 0x00012868: read NAND units, buffering unaligned or sub-unit reads. */
int sub_00012868(unsigned int addr, void *dst, unsigned int len)
{
    unsigned int unit = drv_get_shift_size();
    unsigned int off = addr - __aeabi_uidiv(addr, unit) * unit;
    void *tmp = 0;
    unsigned int rbuf;
    unsigned short count;
    int rc;

    if (off != 0u || len < unit) {
        unsigned char *h = (unsigned char *)drv_get_handle_8();
        if (sub_0000A360(
                *(unsigned int *)(h + 20), &tmp, unit, 0u) != 0)
            return -1;
        count = 1u;
        rbuf = (unsigned int)tmp;
        if (off + len >= unit)
            len = unit - off;
    } else {
        unsigned int span = drv_span_units(addr);
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > span)
            count = (unsigned short)span;
        rbuf = (unsigned int)dst;
        len = unit * count;
    }
    rc = sub_00012440(0x20525757u, addr, rbuf, 0u, 0u, &count);
    if (tmp) {
        memcpy_thunk(dst, (const unsigned char *)tmp + off, len);
        sub_00009E48((void *)(tmp));
    }
    return rc != 0 ? -1 : (int)len;
}

/* 0x00004DB8: write NAND page and OOB area with retries and status check. */
extern int sub_00012D90(unsigned int d0, unsigned int d1, unsigned int d2, unsigned int d3, unsigned int d4, unsigned int timeout);
extern void log_if_enabled_11974(void *drv, const char *fmt, ...);

int sub_00004DB8(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode)
{
    unsigned int desc[5];
    unsigned char st;
    unsigned int page_size = nand_geom_page_size();
    unsigned char cmd_main = (mode != 0) ? 50u : 2u;
    unsigned char cmd_oob = (mode != 0) ? 52u : 132u;
    int rc;
    int retries;

    if (magic == 0x20464658u)
        oob[55] = 15u;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 6u, 0u, 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc;
    retries = 5;
    for (;;) {
        unsigned int col = nand_block_parity_4096(addr);

        retries--;
        sub_000044D4((unsigned char *)desc, cmd_main, col, page_size);
        rc = sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], data, page_size, 100u);
        if (rc == 0)
            break;
        log_if_enabled_11974(drv_get_handle_8(), "Write Load: 0x%x Error: %d\r\n", addr, rc);
        if (retries == 0)
            return rc;
    }
    if (retries != 4)
        log_if_enabled_11974(drv_get_handle_8(), "Write Load: 0x%x Success!\r\n", addr);
    sub_000044D4((unsigned char *)desc, cmd_oob, nand_block_parity_4096(addr) | page_size, 128u);
    rc = sub_00012D38(desc[0], desc[1], desc[2], desc[3], desc[4], (unsigned int)oob, 128u, 100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 16u, nand_div_page_size(addr), 0u);
    rc = sub_00012D90(desc[0], desc[1], desc[2], desc[3], desc[4], 100u);
    if (rc != 0)
        return rc;
    rc = sub_0000476C(100u);
    if (rc != 0)
        return rc;
    sub_000044D4((unsigned char *)desc, 15u, 192u, 0u);
    if (sub_00012C84(desc[0], desc[1], desc[2], desc[3], desc[4], &st, 100u) == 0) {
        rc = st & 8u;
        if (rc != 0)
            return -2147483646;
    }
    return rc;
}

/* 0x000040FC: NAND driver ioctl dispatcher (cmds 1, 7, 100..103, 130, 1000..1014). */
extern int sub_000053A0(unsigned int arg, unsigned int cs);
extern int sub_00005804(unsigned int a, unsigned int b, unsigned int c, unsigned int cs);
extern int sub_000056D8(unsigned int a, unsigned int b, unsigned int cs);
extern int sub_000055A4(unsigned int a, unsigned int b, unsigned int cs);
extern int nand_print_bad_blocks(unsigned int cs);
extern int sub_00004B7C(unsigned int a, unsigned int b, unsigned int *c, unsigned int cs);
extern void drv_release_40b8(unsigned int wrap);
extern const void *nand_geom_get(void);
extern unsigned int drv23_get_u32_3fc(void);
extern void thunk_add16_9ad0(void *ctx);
extern void obj_init_402c(void *ctx);

void sub_000040FC(unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    unsigned int wrap = drv[7];
    unsigned int *ctx = *(unsigned int **)(wrap + 76);
    unsigned int *p;

    req[2] = 0u;
    switch (cmd) {
    case 1u:
        obj_init_402c(ctx);
        break;
    case 7u:
        thunk_add16_9ad0(ctx);
        break;
    case 100u:
        sub_0000291C(0x1Du, 1);
        break;
    case 101u:
        break;
    case 103u:
        req[3] = (ctx[3] != 0u) ? 2u : 0u;
        break;
    case 130u:
        if (req[3] == 23u)
            ctx[2] = drv23_get_u32_3fc();
        break;
    case 1000u:
        memcpy_thunk((void *)req[4], nand_geom_get(), 44u);
        break;
    case 1001u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        if (sub_00005480(p[0], p[4], (unsigned char *)p[1], (unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1002u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        req[2] = (unsigned int)sub_0000520C(p[0], p[4], (const unsigned char *)p[1], (const unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1003u:
    case 1009u:
        sub_0000406C((unsigned char *)wrap);
        req[2] = (unsigned int)sub_000053A0(req[4], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1004u:
    case 1010u:
        sub_0000406C((unsigned char *)wrap);
        req[2] = (unsigned int)sub_00004980((unsigned char *)req[4], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1005u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        if (sub_000056D8(p[0], p[1], ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1006u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        if (sub_00005804(p[0], p[1], p[2], ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1007u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        req[3] = (unsigned int)sub_000055A4(p[0], p[1], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1008u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        req[2] = (unsigned int)sub_00005050(p[4], (unsigned char *)p[1], (unsigned char *)p[3], (unsigned short *)(p + 6), ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1011u:
        p = (unsigned int *)req[4];
        sub_0000406C((unsigned char *)wrap);
        req[2] = (unsigned int)sub_00004B7C(p[0], p[1], p + 2, ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1012u:
        ctx[2] = (req[3] == 2u) ? 1u : 0u;
        break;
    case 1013u:
        req[3] = (ctx[2] != 0u) ? 2u : 1u;
        break;
    case 1014u:
        sub_0000406C((unsigned char *)wrap);
        req[3] = (unsigned int)nand_print_bad_blocks(ctx[2]);
        drv_release_40b8(wrap);
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* 0x00001B20: GPIO driver ioctl dispatcher (cmds 1, 7, 100, 101, 1002..1014). */
extern int sub_0000175C(unsigned int base);
extern int sub_000017C8(unsigned int base);
extern int sub_00001A58(unsigned int *ctx);
extern int thunk_2b5c(void);
extern void sub_00001828(const unsigned char *src, unsigned char *dst);

static unsigned int gpio_row_off(unsigned int pin)
{
    if (pin > 31u)
        return 320u;
    if (pin > 23u)
        return 192u;
    if (pin > 15u)
        return 128u;
    if (pin > 7u)
        return 64u;
    return 0u;
}

int sub_00001B20(unsigned int *drv, unsigned int *req)
{
    unsigned int wrap = drv[7];
    unsigned int *ctx = *(unsigned int **)(wrap + 76);
    unsigned int cmd = req[0];
    unsigned int pin;
    unsigned int base;
    unsigned int off;
    unsigned char mask;

    req[2] = (unsigned int)-15;
    if (ctx == 0)
        return (int)req[2];
    pin = *(const unsigned char *)(ctx[0] + (req[3] & 0xFFu));
    base = ctx[1];
    req[2] = 0u;
    off = gpio_row_off(pin);
    mask = (unsigned char)(1u << (pin & 7u));

    switch (cmd) {
    case 1u:
        *(unsigned int *)(wrap + 80) = 0u;
        req[2] = (unsigned int)sub_00001A58(ctx);
        break;
    case 7u:
        req[2] = (unsigned int)thunk_2b5c();
        break;
    case 100u:
        return sub_0000175C(base);
    case 101u:
        return sub_000017C8(base);
    case 1002u: {
        volatile unsigned char *reg = (volatile unsigned char *)(base + 16u + off);

        if (((unsigned char)req[4]) == 1u)
            *reg = (unsigned char)(*reg | mask);
        else
            *reg = (unsigned char)(*reg & ~mask);
        break;
    }
    case 1003u: {
        volatile unsigned char *reg = (volatile unsigned char *)(base + 28u + off);

        if (((unsigned char)req[4]) == 1u)
            *reg = (unsigned char)(*reg | mask);
        else
            *reg = (unsigned char)(*reg & ~mask);
        break;
    }
    case 1004u: {
        volatile unsigned char *reg = (volatile unsigned char *)(base + 32u + off);

        if (((unsigned char)req[4]) == 1u)
            *reg = (unsigned char)(*reg | mask);
        else
            *reg = (unsigned char)(*reg & ~mask);
        break;
    }
    case 1005u: {
        volatile unsigned char *reg = (volatile unsigned char *)(base + 36u + off);

        if (((unsigned char)req[4]) == 1u)
            *reg = (unsigned char)(*reg | mask);
        else
            *reg = (unsigned char)(*reg & ~mask);
        break;
    }
    case 1006u: {
        volatile unsigned char *reg = (volatile unsigned char *)(base + 20u + off);

        if (((unsigned char)req[4]) == 0u)
            *reg = (unsigned char)(*reg & ~mask);
        else
            *reg = (unsigned char)(*reg | mask);
        break;
    }
    case 1007u:
        req[3] = ((*(volatile unsigned char *)(base + 24u + off)) >> (pin & 7u)) & 1u;
        break;
    case 1008u:
        req[3] = ((*(volatile unsigned char *)(base + off)) >> (pin & 7u)) & 1u;
        break;
    case 1009u:
        req[3] = ((*(volatile unsigned char *)(base + 4u + off)) >> (pin & 7u)) & 1u;
        break;
    case 1010u:
        *(volatile unsigned char *)(base + 4u + off) = mask;
        break;
    case 1011u:
        *(volatile unsigned char *)(base + 4u + off) = mask;
        *(volatile unsigned char *)(base + 8u + off) = mask;
        break;
    case 1012u:
        *(volatile unsigned char *)(base + 12u + off) = mask;
        *(volatile unsigned char *)(base + 4u + off) = mask;
        break;
    case 1013u:
        req[3] = pin;
        break;
    case 1014u:
        if (req[4] != 0u)
            sub_00001828((const unsigned char *)base, (unsigned char *)req[4]);
        else
            req[2] = (unsigned int)-15;
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
    return 0;
}

/* 0x000069BC: PMU driver ioctl dispatcher (cmds 1, 7, 100..103, 1001..1038). */
extern void pmu_prepare_sleep_6320(void);
extern void sub_00006454(void *ctx, unsigned char arg);
extern unsigned int pmu_find_wakeup_bit(void *ctx);
extern void sub_000063C4(void *ctx, unsigned char arg);
extern void pmu_set_wakeup_mask_bit(void *ctx, unsigned char arg);
extern void pmu_clear_wakeup(void);
extern int pmu_set_rail_state(void *ctx, unsigned char rail, unsigned char state);
extern int pmu_get_tbl_byte_56(void *ctx, unsigned char idx);
extern void sub_00006FC8(void *dst, unsigned int unused, unsigned int len);
extern void sub_00012F20(void);
extern void gpio_pin28_enable_if_flag(void);
extern void rtos_set_idle_cb(void (*cb)(void));
extern void rtos_set_switch_cb(void (*cb)(void));
extern void vic_restore_state(void);
extern void vic_disable_irq(int irq);
extern void vic_set_intenable(unsigned int mask);
extern unsigned int vic_save_state(void);
extern unsigned int vic_get_intenable(unsigned int st);
extern void vic_clear_all_irqs(void);
extern void vic_select_irq(int irq);
extern void vic_enable_irq(int irq);
extern void pmu_periph_disable_bit(void *ctx, unsigned char bit);
extern int pmu_pair_6954(void *ctx, unsigned char arg);
extern unsigned int pmu_is_periph_disabled(void *ctx, unsigned char bit);
extern void pmu_periph_enable_bit(void *ctx, unsigned char bit);
extern int pmu_check_flags_56_57(void *ctx);
extern void pmu_check_clk_685c(void *ctx);
extern unsigned int sub_00005E54(int id);
extern void pmu_mode_654c(void *ctx, unsigned char mode);
extern void pmu_set_818_bit4(void *ctx, unsigned char arg);
extern unsigned int sub_000066C4(void *ctx);
extern unsigned int sub_0000687C(void *ctx, unsigned char arg);
extern unsigned int pmu_get_810_bit0(void);
extern void pmu_set_804_bit8(void);
extern void pmu_clear_804_bit8(void);
extern void pmu_set_830_834_field(void *ctx, unsigned char idx, unsigned char *val);
extern unsigned int pmu_get_810_bit8(void);
extern void pmu_set_800_mode(unsigned char mode);
extern void pmu_clr_800_mode(unsigned char mode);
extern void rtos_protect(void *lock);
extern void rtos_unprotect(void);

void sub_000069BC(unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    unsigned int wrap = drv[7];
    unsigned char *ctx = *(unsigned char **)(wrap + 76);

    req[2] = 0u;
    switch (cmd) {
    case 1u:
        ctx[84] = ((*(volatile unsigned int *)0x90140030u & 0x10u) != 0u) ? 6u : 14u;
        ctx[85] = 14u;
        sub_00006FC8((void *)0xA4028BDCu, 0u, 0xA4029088u - 0xA4028BDCu);
        pmu_set_rail_state(ctx, 0u, 2u);
        pmu_set_rail_state(ctx, 1u, 2u);
        rtos_set_idle_cb(sub_00012F20);
        rtos_set_switch_cb(gpio_pin28_enable_if_flag);
        pmu_prepare_sleep_6320();
        *(volatile unsigned int *)0x9014083Cu = (*(volatile unsigned int *)0x9014083Cu & 0xF0FFFFFFu) | 0x04000000u;
        *(volatile unsigned int *)0x9014083Cu = (*(volatile unsigned int *)0x9014083Cu & 0x0FFFFFFFu) | 0x40000000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFFFF0u) | 0x00000004u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFFF0Fu) | 0x00000040u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFFF0FFu) | 0x00000400u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFFF0FFFu) | 0x00004000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFFF0FFFFu) | 0x00040000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xFF0FFFFFu) | 0x00400000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0xF0FFFFFFu) | 0x04000000u;
        *(volatile unsigned int *)0x90140840u = (*(volatile unsigned int *)0x90140840u & 0x0FFFFFFFu) | 0x40000000u;
        break;
    case 7u:
        break;
    case 100u:
        *(unsigned int *)(ctx + 56) = vic_get_intenable(vic_save_state());
        vic_clear_all_irqs();
        vic_select_irq(16);
        vic_enable_irq(16);
        break;
    case 101u:
        vic_restore_state();
        vic_disable_irq(16);
        vic_set_intenable(*(unsigned int *)(ctx + 56));
        break;
    case 102u:
        vic_enable_irq(16);
        break;
    case 103u:
        rtos_protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_check_flags_56_57(ctx);
        rtos_unprotect();
        break;
    case 1001u:
        pmu_periph_enable_bit(ctx, (unsigned char)req[3]);
        break;
    case 1002u:
        pmu_periph_disable_bit(ctx, (unsigned char)req[3]);
        break;
    case 1003u:
        req[3] = pmu_is_periph_disabled(ctx, (unsigned char)req[3]);
        break;
    case 1004u:
        pmu_pair_6954(ctx, (unsigned char)req[3]);
        break;
    case 1005u:
        sub_00006454(ctx, (unsigned char)req[3]);
        break;
    case 1006u:
        sub_000063C4(ctx, (unsigned char)req[3]);
        break;
    case 1007u:
        req[3] = pmu_find_wakeup_bit(ctx);
        break;
    case 1008u:
        pmu_set_wakeup_mask_bit(ctx, (unsigned char)req[3]);
        break;
    case 1010u:
        pmu_clear_wakeup();
        break;
    case 1011u:
    case 1012u:
    case 1015u:
    case 1016u:
        break;
    case 1013u:
        rtos_protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_set_rail_state(ctx, (unsigned char)req[3], (unsigned char)req[4]);
        rtos_unprotect();
        break;
    case 1014u:
        rtos_protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_get_tbl_byte_56(ctx, (unsigned char)req[3]);
        rtos_unprotect();
        break;
    case 1017u:
        pmu_prepare_sleep_6320();
        break;
    case 1018u:
        req[3] = sub_00005E54(1);
        break;
    case 1019u:
        req[3] = sub_00005E54(2);
        break;
    case 1020u:
        req[3] = sub_00005E54(3);
        break;
    case 1021u:
        req[3] = sub_00005E54(4);
        break;
    case 1022u:
        req[3] = *(volatile unsigned int *)0x90140030u;
        break;
    case 1023u:
        pmu_set_818_bit4(ctx, (unsigned char)req[3]);
        break;
    case 1024u:
        req[3] = ctx[84];
        break;
    case 1025u:
        pmu_mode_654c(ctx, (unsigned char)req[3]);
        break;
    case 1026u:
        req[3] = sub_000066C4(ctx);
        break;
    case 1027u:
        req[3] = sub_0000687C(ctx, (unsigned char)req[3]);
        break;
    case 1028u:
        pmu_check_clk_685c(ctx);
        break;
    case 1029u:
        req[3] = 6u;
        break;
    case 1030u:
        req[3] = 5u;
        break;
    case 1031u:
        req[3] = pmu_get_810_bit0();
        break;
    case 1032u:
        req[3] = ((*(volatile unsigned int *)0x90140810u & 0x10u) != 0u) ? 1u : 0u;
        break;
    case 1033u:
        *(volatile unsigned int *)0x90140020u = 128u;
        break;
    case 1034u:
        req[3] = pmu_get_810_bit8();
        break;
    case 1035u:
        if (req[6] != 0u)
            pmu_set_800_mode((unsigned char)req[3]);
        else
            pmu_clr_800_mode((unsigned char)req[3]);
        break;
    case 1036u:
        pmu_set_804_bit8();
        break;
    case 1037u:
        pmu_clear_804_bit8();
        break;
    case 1038u:
        pmu_set_830_834_field(ctx, (unsigned char)req[3], (unsigned char *)req[4]);
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}
