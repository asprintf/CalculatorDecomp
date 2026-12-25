/* CFLAGS: -Os */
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
    unsigned int args[4];

    (void)a5;
    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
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
    unsigned int args[4];

    (void)a5;
    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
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
    unsigned int args[4];

    (void)a5;
    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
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
    unsigned int args[4];

    (void)a5;
    args[0] = a1;
    args[1] = a2;
    args[2] = a3;
    args[3] = a4;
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
