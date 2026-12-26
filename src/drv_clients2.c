/* CFLAGS: -Os -fno-strict-aliasing */
/* Additional driver client ioctl wrappers (drv8, drv14, drv15, drv18, drv20, drv22, drv23, 0x11CB0). */

#include "drv.h"

extern void Drv_Broadcast_Request(struct DrvReq *req, int flag);
extern int is_valid_slot_32(unsigned int slot);
extern int rtos_control_interrupts(int mask);
extern void drv14_cmd_3ee(unsigned int arg);
extern void drv14_cmd_3ef(unsigned int arg);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int len);
extern void nop_12e7c(void);
extern unsigned int g_drv8_info_init_ec14;
extern int sha256_reset_153c(unsigned char *ctx);
extern int sha256_update(unsigned char *ctx, const unsigned char *data, unsigned int len);
extern int sha256_final(unsigned char *ctx, void *out, unsigned int *out_len);
extern void panic_code_16(void) __attribute__((noreturn));
extern volatile unsigned int g_var_ec00;
extern void *drv7_get_handle(unsigned int idx);
extern void set_var_8360(int val);
extern int spi_nand_wait_ready(unsigned int timeout);
extern unsigned int nand_div_page_size(unsigned int addr);
extern unsigned int nand_block_parity_4096(unsigned int addr);
extern void spi_nand_build_cmd(unsigned char *desc, unsigned char op, unsigned int arg0, unsigned int arg2);
extern unsigned int nand_geom_page_size(void);
extern unsigned int nand_geom_get_10(void);
extern unsigned int spi_nand_read_status_ecc(void);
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
    Drv_Broadcast_Request(&req, 0);
}

/* 0x00011D60 */
void drv_11cb0_cmd_6e_6f(int flag)
{
    struct DrvReq req;
    req.cmd = flag ? 0x6Fu : 0x6Eu;
    Drv_Broadcast_Request(&req, 0);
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
void drv17_get_info_3e8(unsigned int *a1, unsigned int *a2, unsigned char *a3)
{
    void *h = drv_get_handle_17();
    struct DrvReq req;
    struct {
        unsigned int w0;
        unsigned int w1;
        unsigned char b;
    } out;

    if (!h)
        return;
    req.cmd = 1000u;
    req.arg1 = (unsigned int)&out;
    drv_ioctl(h, &req);
    *a1 = out.w1;
    *a2 = out.w0;
    *a3 = out.b;
}

/* 0x00002708 */
int drv18_cmd_3f5(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return -113;
    req.cmd = 0x3F5u;
    req.arg0 = arg;
    req.flags = 0;
    req.arg1 = 0;
    if (drv_ioctl_18(&req) != 0)
        return -113;
    return (int)req.arg0;
}

/* 0x00002830 */
int drv18_cmd_3f1(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F1u;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x00002880 */
int drv18_cmd_3f0(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3F0u;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x000028CC */
int drv18_cmd_3ef(unsigned int arg)
{
    struct DrvReq req;

    if (!is_valid_slot_32(arg))
        return 143;
    req.cmd = 0x3EFu;
    req.arg0 = arg;
    req.flags = 0;
    if (drv_ioctl_18(&req) != 0)
        return 0;
    return (unsigned char)req.arg0;
}

/* 0x0000291C */
int drv18_cmd_3ee(unsigned int slot, unsigned int arg)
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
int drv18_cmd_3ed(unsigned int slot, unsigned int arg)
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
int drv18_cmd_3ec(unsigned int slot, unsigned int arg)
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
int drv18_cmd_3eb(unsigned int slot, unsigned int arg)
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
int drv18_cmd_3ea(unsigned int slot, unsigned int arg)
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
unsigned int drv25_get_info_3e9(unsigned short *a1, unsigned short *a2, unsigned int *a3)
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
int drv8_cmd_3f0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short *a4)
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
int drv8_cmd_3ec(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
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
    p.f08 = a3;
    p.f04 = a2;
    req.arg1 = (unsigned int)&p;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x00012390 */
int drv8_cmd_3eb(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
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
    p.f08 = a3;
    p.f04 = a2;
    req.arg1 = (unsigned int)&p;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

struct SpiDesc {
    unsigned int w[5];
};

/* 0x00012C84 */
int drv16_cmd_3eb(struct SpiDesc desc, unsigned char *a6, unsigned int a7)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EBu;
    req.flags = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    *a6 = (unsigned char)req.arg0;
    return req.status;
}

/* 0x00012CDC */
int drv16_cmd_3ea(struct SpiDesc desc, unsigned int a6, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EAu;
    req.flags = a8;
    req.in1 = a6;
    req.arg3 = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012D38 */
int drv16_cmd_3ec(struct SpiDesc desc, unsigned int a6, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.cmd = 0x3ECu;
    req.arg1 = (unsigned int)&desc;
    req.flags = a8;
    req.in1 = a6;
    req.arg3 = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012D90 */
int drv16_cmd_3e9(struct SpiDesc desc, unsigned int a6)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3E9u;
    req.flags = a6;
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
int sha256_hw_process_block(unsigned char *ctx)
{
    int saved = rtos_control_interrupts(-1);
    unsigned int cmd = ctx[0x40] ? 10u : 14u;
    volatile unsigned int *hw = (volatile unsigned int *)0xCC000010u;
    unsigned int i;

    for (i = 0; i < 16u; i++) {
        unsigned int w = *(const unsigned int *)(ctx + i * 4u);
        hw[i] = (w >> 24) | (w << 24) | ((w & 0x00FF0000u) >> 8) | ((w & 0x0000FF00u) << 8);
    }
    *(volatile unsigned int *)0xCC000000u = cmd;
    while (*(volatile unsigned int *)0xCC000000u & 0x800u)
        ;
    ctx[0x41] = 0;
    ctx[0x40] = 0;
    return rtos_control_interrupts(saved);
}

/* 0x00001388: append bytes to SHA-256 staging buffer, flushing full 64-byte blocks. */
int sha256_update(unsigned char *ctx, const unsigned char *data, unsigned int len)
{
    unsigned int i;

    *(unsigned int *)(ctx + 0x44) += len;
    for (i = 0; i < len; i++) {
        unsigned int idx = ctx[0x41];
        unsigned char b = data[i];
        ctx[idx] = b;
        ctx[0x41] = (unsigned char)(idx + 1u);
        if (ctx[0x41] == 64u)
            drv14_cmd_3ee((unsigned int)ctx);
    }
    return 0;
}

/* 0x00001420: pad and finalize SHA-256 hash into out (requires *out_len >= 32). */
int sha256_final(unsigned char *ctx, void *out, unsigned int *out_len)
{
    unsigned char tmp[32];
    unsigned int total;
    unsigned int bits_lo;
    unsigned char idx;

    if (*out_len < 32u) {
        nop_12e7c();
        return 0xFF;
    }
    *out_len = 32u;
    total = *(const unsigned int *)(ctx + 0x44);
    idx = ctx[0x41];
    ctx[idx] = 0x80u;
    idx++;
    ctx[0x41] = idx;
    bits_lo = total << 3;
    if (idx > 56u) {
        idx = ctx[0x41];
        while (idx <= 63u) {
            ctx[idx] = 0;
            idx++;
        }
        ctx[0x41] = idx;
        drv14_cmd_3ee((unsigned int)ctx);
    }
    idx = ctx[0x41];
    while (idx <= 55u) {
        ctx[idx] = 0;
        idx++;
    }
    ctx[0x41] = idx;
    *(unsigned int *)(ctx + idx) = (total >> 29) << 24;
    idx = (unsigned char)(ctx[0x41] + 4u);
    ctx[0x41] = idx;
    *(unsigned int *)(ctx + idx) =
        (bits_lo >> 24) | (bits_lo << 24) |
        ((bits_lo & 0x00FF0000u) >> 8) | ((bits_lo & 0x0000FF00u) << 8);
    ctx[0x41] += 4u;
    drv14_cmd_3ee((unsigned int)ctx);
    drv14_cmd_3ef((unsigned int)tmp);
    memcpy_thunk(out, tmp, 32u);
    nop_12e7c();
    return 0;
}

/* 0x00012284 */
int drv8_cmd_3f2(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    req.cmd = 0x3F2u;
    req.arg1 = (unsigned int)args;
    args[4] = a2;
    args[1] = a1;
    args[2] = 0;
    args[0] = a0;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

/* 0x000122E4 */
int drv8_cmd_3f1(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    req.cmd = 0x3F1u;
    req.arg1 = (unsigned int)args;
    args[4] = a2;
    args[1] = a1;
    args[2] = 0;
    args[0] = a0;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

/* 0x000123E0 */
int drv8_cmd_3ea(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[7];

    req.cmd = 0x3EAu;
    req.arg1 = (unsigned int)args;
    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

/* 0x00012440 */
int drv8_cmd_3e9(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[7];

    req.cmd = 0x3E9u;
    req.arg1 = (unsigned int)args;
    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

/* 0x000124D0: lazily query drv8 cmd 0x3E8 into g_drv_info_8364. */
void drv8_init_info_3e8(void)
{
    struct DrvReq req;
    unsigned char buf[44];

    if (g_drv8_info_init_ec14)
        return;
    req.status = (int)0x80000001u;
    req.cmd = 0x3E8u;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(drv_get_handle_8(), &req);
    if (req.status == 0) {
        memcpy_thunk(&g_drv_info_8364, buf, 44u);
        g_drv8_info_init_ec14 = 1u;
    }
}

/* 0x00001574: one-shot SHA-256 hash over buffer in 32 KiB chunks with canary check. */
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len)
{
    volatile unsigned int canary = g_var_ec00;
    unsigned char ctx[72];
    int rc;

    rc = sha256_reset_153c(ctx);
    while (rc == 0 && len != 0u) {
        unsigned int chunk = len < 0x8000u ? len : 0x8000u;
        rc = sha256_update(ctx, data, chunk);
        data += chunk;
        len -= chunk;
    }
    if (rc == 0) {
        unsigned int olen = out_len;
        rc = sha256_final(ctx, out, &olen);
    } else {
        nop_12e7c();
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00003240: simple one-shot SHA-256 hash with canary check. */
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len)
{
    volatile unsigned int canary = g_var_ec00;
    unsigned char ctx[72];

    sha256_reset_153c(ctx);
    sha256_update(ctx, data, len);
    sha256_final(ctx, out, out_len);
    if (canary != g_var_ec00)
        panic_code_16();
}

/* 0x00008018: update 32-byte key/config in drv7 handle and invoke lifecycle callbacks. */
int drv7_set_config_32(unsigned int idx, const void *src)
{
    unsigned int *h = (unsigned int *)drv7_get_handle(idx);
    unsigned char *ctx;

    if (!src)
        return -1;
    if (!h)
        return -1;
    ctx = (unsigned char *)h[76 / 4];
    if (!ctx)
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
int drv7_get_config_32(unsigned int idx, void *dst)
{
    unsigned int *h = (unsigned int *)drv7_get_handle(idx);
    unsigned char *ctx;

    if (!dst)
        return -1;
    if (!h)
        return -1;
    ctx = (unsigned char *)h[76 / 4];
    if (!ctx)
        return -1;
    memcpy_thunk(dst, ctx + 124, 32u);
    return 0;
}

/* 0x00008138: query drv7 cmd 0x3ED, returning 1 if status == 0 else 0 (or -6 if no handle). */
int drv7_cmd_3ed_check(unsigned int idx)
{
    struct DrvReq req;
    void *h = drv7_get_handle(idx);

    if (!h)
        return -6;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status == 0 ? 1 : 0;
}

/* 0x00008194: drv7 cmd 0x3EC with output buffer pointer. */
int drv7_cmd_3ec_read(unsigned int idx, void *out)
{
    struct DrvReq req;
    void *h;

    if (!out)
        return -1;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.in1 = (unsigned int)out;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00008264: drv7 cmd 0x3EA with non-empty C string. */
int drv7_cmd_3ea_write_str(unsigned int idx, const char *s)
{
    struct DrvReq req;
    void *h;

    if (!s)
        return -1;
    if (s[0] == '\0')
        return 0;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.in1 = (unsigned int)s;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x000082D8: drv7 cmd 0x3E9 with buffer and length. */
int drv7_cmd_3e9_write_buf(unsigned int idx, const unsigned char *buf, unsigned int len)
{
    struct DrvReq req;
    void *h;

    if (!buf)
        return -1;
    if (buf[0] == '\0' || len == 0u)
        return 0;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg3 = len;
    req.in1 = (unsigned int)buf;
    drv_ioctl(h, &req);
    return req.status;
}

/* 0x00004A6C: SPI NAND page read (load page into cache, wait, read bytes). */
int spi_nand_read_page_bytes(unsigned int addr, void *buf, unsigned int col, unsigned int len, int quad)
{
    unsigned char op = !quad ? 11u : 107u;
    struct SpiDesc desc;
    int rc;

    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 19u, nand_div_page_size(addr), 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, op, nand_block_parity_4096(addr) | col, len);
    rc = drv16_cmd_3ea(desc, (unsigned int)buf, len, 100u);
out:
    return rc;
}

/* 0x00004C10: read full NAND page + spare area via spi_nand_read_page_bytes. */
int spi_nand_read_full_page(unsigned int addr, void *buf, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_get_10());

    return spi_nand_read_page_bytes(addr, buf, 0u, total, quad) == 0 ? 1 : 0;
}

/* 0x00004FC4: read full NAND page + spare and verify ECC status reg 0xC0. */
int spi_nand_read_page_ecc(unsigned int addr, void *buf, unsigned int unused, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_get_10());
    int rc;

    (void)unused;
    rc = spi_nand_read_page_bytes(addr, buf, 0u, total, quad);
    if (rc == 0) {
        rc = (int)spi_nand_read_status_ecc();
        if (rc != 0)
            log_if_enabled_11974(drv_get_handle_8(), (const char *)0x000204B9u, addr);
    } else {
        log_if_enabled_11974(drv_get_handle_8(),
                             "Read status error at location: 0x%x Error: %d\r\n", addr, rc);
    }
    return rc == 0 ? 1 : 0;
}

extern unsigned int drv24_get_u32_3e9(unsigned int idx);
extern void rtos_protect(void *p);
extern void rtos_unprotect(void);
extern int Sem_Obtain(void *p, int timeout);
extern int is_model_cx2(void);
extern int drv18_cmd_3ea(unsigned int slot, unsigned int arg);
extern int drv18_cmd_3ee(unsigned int slot, unsigned int arg);
extern void delay_ms_thunk(unsigned int ms);

/* 0x000031F4: wrapper calling 0x00011EF0 with drv24 offset + base. */
int boot_read_drv24_image(unsigned int *ctx, unsigned int arg)
{
    unsigned int *sub = (unsigned int *)ctx[0];
    unsigned int base = sub[5];
    unsigned int off = drv24_get_u32_3e9(0u) + sub[6];
    int ok = nand_read_skip_bad((unsigned char *)arg, (int)base, off, 0u, 0u, 0);

    return (ok & 0xFF) ? 0 : -104;
}

/* 0x0000406C: acquire driver refcount/lock under RTOS protection. */
void nand_drv_lock(unsigned char *drv)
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
        Sem_Obtain(ctx + 4, -1);
}

/* 0x00004474: one-time CX2 hardware probe via GPIO slot 29 and 0x00003F04. */
extern int nand_probe_otp_geom(void);

unsigned int cx2_nand_hw_probe(unsigned char *drv)
{
    unsigned int *ctx = *(unsigned int **)(drv + 76);

    if (is_model_cx2() && ctx[0] == 0u) {
        drv18_cmd_3ea(29u, 0u);
        drv18_cmd_3ee(29u, 0u);
        delay_ms_thunk(2u);
        if (nand_probe_otp_geom() == 0)
        ctx[1] = 1u;
    ctx[0] = 1u;
    }
    return ctx[1];
}

extern int nand_is_bad_block(unsigned int tag, unsigned int blk, unsigned int arg2);

/* 0x000056D8: erase one NAND block (skipping bad-block check when tag == "XFF "). */
int nand_erase_block(unsigned int tag, unsigned int addr, unsigned int arg2)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    struct SpiDesc desc;
    unsigned char st;
    int rc;

    if (tag != 0x20464658u && nand_is_bad_block(tag, blk, arg2) != 0)
        return 1;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 6u, 0u, 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 0xD8u, nand_div_page_size(blk), 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xC0u, 0u);
    if (drv16_cmd_3eb(desc, &st, 100u) == 0 && (st & 4u))
        rc = (int)0x80000003u;
out:
    return rc == 0 ? 1 : 0;
}

/* 0x0000481C: program 128-byte NAND spare area and check status reg 0xC0. */
int spi_nand_write_spare_page(unsigned int addr, unsigned char *buf, int quad, unsigned int tag)
{
    unsigned int col = nand_geom_page_size();
    unsigned int op = !quad ? 0x02u : 0x32u;
    struct SpiDesc desc;
    unsigned char st;
    int rc;

    if (tag == 0x20464658u)
        buf[55] = 15u;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 6u, 0u, 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, (unsigned char)op, nand_block_parity_4096(addr) | col, 128u);
    rc = drv16_cmd_3ec(desc, (unsigned int)buf, 128u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 16u, nand_div_page_size(addr), 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xC0u, 0u);
    if (drv16_cmd_3eb(desc, &st, 100u) == 0 && (st & 8u))
        rc = (int)0x80000002u;
out:
    return rc;
}

/* 0x0000463C: read SPI NAND feature reg 0xC0 and decode status bits [6:4]. */
unsigned int spi_nand_read_status_ecc(void)
{
    static const unsigned int tbl[3] = { 0u, 0u, 0xFFFFFFFFu };
    struct SpiDesc desc;
    unsigned char st;

    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xC0u, 0u);
    if (drv16_cmd_3eb(desc, &st, 100u) == 0) {
        unsigned int bits = (st & 0x70u) >> 4;
        if (bits <= 2u)
            return tbl[bits];
    }
    return 0x80000001u;
}

/* 0x000046B0: check SPI NAND block-lock feature reg 0xA0 and clear if set. */
int spi_nand_unlock_blocks(void)
{
    struct SpiDesc desc;
    unsigned char st = 0u;

    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xA0u, 0u);
    drv16_cmd_3eb(desc, &st, 100u);
    if ((st & 0x7Cu) == 0u)
        return (int)0x80000001u;
    spi_nand_build_cmd((unsigned char *)&desc, 31u, 0xA0u, 1u);
    st = 0u;
    return drv16_cmd_3ec(desc, (unsigned int)&st, 1u, 100u);
}

/* 0x0000585C: issue SPI NAND reset command (0xFF), sleep 2 ticks, wait ready. */
extern void nu_sleep_task(unsigned int ticks);
int spi_nand_reset(void)
{
    struct SpiDesc desc;
    int rc;

    spi_nand_build_cmd((unsigned char *)&desc, 0xFFu, 0u, 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    nu_sleep_task(2u);
    if (rc == 0) {
        rc = spi_nand_wait_ready(100u);
        if (rc == 0)
            return 0;
    }
    log_if_enabled_11974(drv_get_handle_8(), "Reset Device failed! Status: 0x%x\r\n", rc);
    return rc;
}

/* 0x0000476C: poll SPI NAND status register 0xC0 until OIP bit clears or timeout. */
extern unsigned int rtos_get_clock(void);
int spi_nand_wait_ready(unsigned int timeout)
{
    unsigned int start = rtos_get_clock();
    struct SpiDesc desc;
    unsigned char st;
    int err;

    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xC0u, 0u);
    do {
        if (drv16_cmd_3eb(desc, &st, 100u) != 0) {
            err = -5;
            break;
        }
        if ((rtos_get_clock() - start) > timeout) {
            err = -50;
            break;
        }
        err = st & 1u;
    } while (err != 0);
    drv16_cmd_3eb(desc, &st, 100u);
    return (st & 1u) ? err : 0;
}

/* 0x00004C58: read 100 bytes from SPI NAND OTP page 1 with reg 0xB0 save/restore. */
int spi_nand_read_otp_page1(void *buf)
{
    struct SpiDesc desc;
    unsigned char val;
    unsigned char saved;
    int rc;

    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 15u, 0xB0u, 0u);
    rc = drv16_cmd_3eb(desc, &saved, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 0x1Fu, 0xB0u, 1u);
    val = 0x40u;
    rc = drv16_cmd_3ec(desc, (unsigned int)&val, 1u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 19u, 1u, 0u);
    if (drv16_cmd_3e9(desc, 100u) == 0 && spi_nand_wait_ready(100u) == 0) {
        spi_nand_build_cmd((unsigned char *)&desc, 11u, 0u, 100u);
        drv16_cmd_3ea(desc, (unsigned int)buf, 100u, 100u);
    }
    spi_nand_build_cmd((unsigned char *)&desc, 0x1Fu, 0xB0u, 1u);
    val = saved;
    rc = drv16_cmd_3ec(desc, (unsigned int)&val, 1u, 100u);
out:
    return rc;
}

extern int memcmp(const void *a, const void *b, unsigned int n);
extern unsigned int drv24_get_u32_3e9(unsigned int idx);
extern unsigned int drv_align_down_12564(unsigned int addr);
extern unsigned int drv_get_shift_size(void);
extern unsigned int drv_get_total_size(void);
extern int warn_121cc(unsigned int addr);
extern int warn_12248(unsigned int addr);
extern void zero_pair_struct(void *p);
extern int Dyn_Deallocate(void *p);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern unsigned int pool_alloc_or_fallback(int size);
extern void call_9e48_if_ready(void *p);
extern int nand_write_units(unsigned int addr, const void *buf, unsigned int len);
extern int nand_read_units(unsigned int addr, void *buf, unsigned int len);
extern void init_ec58_once(void);
extern void dma_hisr_init(void);
extern unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback);
extern void drv_11cb0_cmd_82(unsigned int arg);
extern void boot_print_clocks(void);
extern void call_82c4_if_8360(const char *s);
extern unsigned int g_var_8360;

/* 0x000134BC: scan block from addr for first erased page (*buf == ~0U). */
int nand_find_erased_page(unsigned int addr)
{
    unsigned int start = drv_align_down_12564(addr);
    unsigned int end = start + drv_get_total_size();
    unsigned int *buf = (unsigned int *)pool_alloc_or_fallback(2048);

    if (buf) {
        while (addr < end) {
            unsigned int step = drv_get_shift_size();
            if (nand_read_units(addr, buf, step) == 0)
                break;
            if (*buf == 0xFFFFFFFFu) {
                call_9e48_if_ready(buf);
                goto out;
            }
            addr += drv_get_shift_size();
        }
        call_9e48_if_ready(buf);
    }
    addr = (unsigned int)-1;
out:
    return (int)addr;
}

/* 0x00007968: read last 8-byte entry from NAND log block or zero out. */
void nvlog_read_last(void *out)
{
    unsigned int base = drv24_get_u32_3e9(2u);
    int cur = nand_find_erased_page(base);
    unsigned int pos;

    if (cur == -1) {
        pos = base + drv_get_total_size() - drv_get_shift_size();
    } else if ((unsigned int)cur == base) {
        zero_pair_struct(out);
        return;
    } else {
        pos = (unsigned int)cur - drv_get_shift_size();
    }
    if (nand_read_units(pos, out, 8u) == 0)
        zero_pair_struct(out);
}

/* 0x000079D0: append 8-byte entry to NAND log block if changed. */
int nvlog_append_entry(void *cur_entry, const void *new_entry)
{
    unsigned int base;
    int pos;
    int r = memcmp(cur_entry, new_entry, 8u);

    if (r == 0)
        return r + 1;
    base = drv24_get_u32_3e9(2u);
    pos = nand_find_erased_page(base);
    if (pos == -1) {
        if (warn_12248(base) != 0)
            return 0;
        pos = (int)base;
    }
    if (nand_write_units((unsigned int)pos, new_entry, 8u) == 8) {
        memcpy_thunk(cur_entry, new_entry, 8u);
        return 1;
    }
    return 0;
}

/* 0x00007A50: dispatch ioctl requests (1, 7, 100..101, 1001..1004) for log driver. */
void nvlog_drv_ioctl(const unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    unsigned short *state = *(unsigned short **)(drv[7] + 76u);
    unsigned short *arg = (unsigned short *)req[4];

    req[2] = 0u;
    if ((int)cmd > 101) {
        if (cmd == 1002u) {
            req[3] = (unsigned int)nvlog_append_entry(state, arg);
        } else if (cmd == 1001u) {
            req[3] = 0u;
            memcpy_thunk(arg, state, 8u);
        } else if (cmd == 1003u) {
            req[3] = 0u;
            *arg = *state;
        } else if (cmd == 1004u) {
            nvlog_read_last(state);
        } else {
            req[2] = (unsigned int)-6;
        }
    } else if ((int)cmd < 100) {
        if (cmd == 1u)
            nvlog_read_last(state);
        else if (cmd != 7u)
            req[2] = (unsigned int)-6;
    }
}

/* 0x00011DDC: probe and initialize all drivers in the registration table. */
void drv_init_all(void)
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
        boot_print_clocks();
    call_82c4_if_8360("Driver initialization complete.\r\n");
}

/* 0x00012004: write buffer across NAND blocks skipping bad blocks. */
int nand_write_skip_bad(const unsigned char *buf, unsigned int len, unsigned int addr)
{
    while (len != 0u && addr < drv24_get_u32_3e9(13u)) {
        unsigned int blk = drv_align_down_12564(addr);
        if (addr == blk && warn_121cc(blk) != 0) {
            addr += drv_get_total_size();
        } else {
            int n = nand_write_units(addr, buf, len);
            if (n > 0) {
                buf += n;
                len -= (unsigned int)n;
                addr += (unsigned int)n;
                drv_get_total_size();
            }
        }
    }
    return len == 0u;
}

extern volatile unsigned int g_var_ec00;
extern void panic_code_16(void) __attribute__((noreturn));
extern void *memset(void *s, int c, unsigned int n);
extern unsigned int nand_geom_page_align_down(unsigned int addr);
extern int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode);
extern void nand_spare_scatter(void *dst, const void *src, unsigned int len);
extern void nand_spare_gather(const void *src, void *dst, unsigned int len);
extern void *drv_get_handle_8(void);
extern unsigned int drv_align_down_12540(unsigned int addr);
extern unsigned int drv_get_info_18(void);
extern unsigned int drv_span_units(unsigned int addr);
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

/* 0x00004980: program spare data across consecutive NAND pages. */
int nand_write_spare_pages(unsigned char *req, unsigned int flags)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned char *spare = *(unsigned char **)(req + 8);
    unsigned int addr;
    unsigned int count;
    unsigned int opt;
    unsigned char tmp[128];
    int rc;
    unsigned int i;

    addr = *(unsigned int *)(req + 4);
    count = *(unsigned short *)(req + 22);
    opt = *(unsigned int *)(req + 16);
    if (!spare) {
        spare = tmp;
        memset(tmp, 0xFF, 128u);
    }
    if (opt == 0u)
        req[20] = 0u;
    addr = nand_geom_page_align_down(addr);
    rc = -51;
    for (i = 0u; i < count; i++, addr += nand_geom_page_size()) {
        rc = spi_nand_write_spare_page(addr, spare, (int)flags, *(unsigned int *)req);
        if (rc != 0)
            break;
        if (spare != tmp)
            spare += nand_geom_get_10();
        else
            memset(spare, 0xFF, 128u);
    }
    *(unsigned short *)(req + 22) = (unsigned short)i;
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00005050: read pages and optional spare data with up to 5 retries per page. */
int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                 unsigned short *count_io, unsigned int arg4)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf = 0;
    unsigned int i;
    int rc = -1;

    if (Dyn_Allocate(
            *(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return -1;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        for (tries = 0; tries < 5; tries++) {
            if (spi_nand_read_full_page(cur, buf, (int)arg4))
                break;
        }
        if (tries == 5) {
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
    Dyn_Deallocate((void *)(buf));
    return rc;
}

/* 0x0000520C: write pages with optional spare data via spi_nand_program_page. */
int nand_write_pages_spare(unsigned int flags, unsigned int addr, const unsigned char *data,
                 const unsigned char *spare, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned short i;
    int rc = (int)0x80000001u;
    unsigned char tmp[128];

    if (!spare)
        spare_stride = 0u;
    for (i = 0u; i < *count_io; i++) {
        memset(tmp, 0xFF, 128u);
        nand_spare_scatter(tmp, spare, spare_stride);
        rc = spi_nand_program_page(cur, (unsigned int)data, tmp, flags, (int)arg6);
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
int nand_read_pages_spare_retry(unsigned int flags, unsigned int addr, unsigned char *data_out,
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
    if (Dyn_Allocate(
            *(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return 0;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        ok = 0;
        for (tries = 0; tries < 5; tries++) {
            ok = spi_nand_read_page_ecc(cur, buf, flags, (int)arg6);
            if (ok)
                break;
        }
        if (!ok)
            break;
        memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
        nand_spare_gather(buf + nand_geom_page_size(), spare_out + spare_stride * i, spare_stride);
        cur += nand_geom_page_size();
    }
    Dyn_Deallocate((void *)(buf));
    *count_io = i;
    return ok;
}

/* 0x00011EF0: read across NAND blocks skipping bad blocks with progress callback. */
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr,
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
            int n = nand_read_units(addr, dst, (unsigned int)rem);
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
int nand_write_units(unsigned int addr, const void *src, unsigned int len)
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
        if (Dyn_Allocate(
                *(unsigned int *)(h + 20), &tmp, unit, 0u) != 0)
            return -1;
        memset(tmp, 0xFF, drv_get_shift_size());
        memcpy_thunk(tmp, src, len);
        wbuf = tmp;
        count = 1u;
    }
    rc = drv8_cmd_3ea(0x20525757u, aligned, (unsigned int)wbuf, 0u, 0u, &count);
    if (tmp)
        Dyn_Deallocate((void *)(tmp));
    return rc != 0 ? -1 : (int)len;
}

extern int drv8_cmd_3e9(unsigned int cmd, unsigned int arg1, unsigned int buf, unsigned int arg3, unsigned short arg4, unsigned short *count);

/* 0x00012868: read NAND units, buffering unaligned or sub-unit reads. */
int nand_read_units(unsigned int addr, void *dst, unsigned int len)
{
    unsigned int unit = drv_get_shift_size();
    unsigned int off = addr - __aeabi_uidiv(addr, unit) * unit;
    void *tmp = 0;
    unsigned int rbuf;
    unsigned short count;
    int rc;

    if (off != 0u || len < unit) {
        unsigned char *h = (unsigned char *)drv_get_handle_8();
        if (Dyn_Allocate(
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
    rc = drv8_cmd_3e9(0x20525757u, addr, rbuf, 0u, 0u, &count);
    if (tmp) {
        memcpy_thunk(dst, (const unsigned char *)tmp + off, len);
        Dyn_Deallocate((void *)(tmp));
    }
    return rc != 0 ? -1 : (int)len;
}

/* 0x00004DB8: write NAND page and OOB area with retries and status check. */
extern void log_if_enabled_11974(void *drv, const char *fmt, ...);

int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode)
{
    struct SpiDesc desc;
    unsigned char st;
    unsigned int page_size = nand_geom_page_size();
    unsigned int cmd_main;
    unsigned int cmd_oob;
    int rc;
    int retries;

    if (mode == 0) {
        cmd_main = 2u;
        cmd_oob = 132u;
    } else {
        cmd_main = 50u;
        cmd_oob = 52u;
    }
    if (magic == 0x20464658u)
        oob[55] = 15u;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 6u, 0u, 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    retries = 5;
    do {
        unsigned int col = nand_block_parity_4096(addr);

        spi_nand_build_cmd((unsigned char *)&desc, (unsigned char)cmd_main, col, page_size);
        rc = drv16_cmd_3ec(desc, data, page_size, 100u);
        retries--;
        if (rc == 0) {
            if (retries != 4)
                log_if_enabled_11974(drv_get_handle_8(), "Write Load: 0x%x Success!\r\n", addr);
            break;
        }
        log_if_enabled_11974(drv_get_handle_8(), "Write Load: 0x%x Error: %d\r\n", addr, rc);
    } while (retries != 0);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, (unsigned char)cmd_oob, nand_block_parity_4096(addr) | page_size, 128u);
    rc = drv16_cmd_3ec(desc, (unsigned int)oob, 128u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 16u, nand_div_page_size(addr), 0u);
    rc = drv16_cmd_3e9(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd((unsigned char *)&desc, 15u, 192u, 0u);
    if (drv16_cmd_3eb(desc, &st, 100u) == 0 && (st & 8u))
        rc = (int)0x80000002u;
out:
    return rc;
}

/* 0x000040FC: NAND driver ioctl dispatcher (cmds 1, 7, 100..103, 130, 1000..1014). */
extern int nand_read_spare_pages(unsigned int arg, unsigned int cs);
extern int nand_erase_blocks(unsigned int a, unsigned int b, unsigned int c, unsigned int cs);
extern int nand_erase_block(unsigned int a, unsigned int b, unsigned int cs);
extern int nand_is_bad_block(unsigned int a, unsigned int b, unsigned int cs);
extern int nand_print_bad_blocks(unsigned int cs);
extern int nand_get_oob_wear_state(unsigned int a, unsigned int b, unsigned int *c, unsigned int cs);
extern void drv_release_40b8(unsigned int wrap);
extern const void *nand_geom_get(void);
extern unsigned int drv23_get_u32_3fc(void);
extern void thunk_add16_9ad0(void *ctx);
extern int obj_init_402c(void *ctx);

void nand_drv_ioctl(unsigned int *drv, unsigned int *req)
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
        drv18_cmd_3ee(0x1Du, 1);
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
        nand_drv_lock((unsigned char *)wrap);
        if (nand_read_pages_spare_retry(p[0], p[4], (unsigned char *)p[1], (unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1002u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        req[2] = (unsigned int)nand_write_pages_spare(p[0], p[4], (const unsigned char *)p[1], (const unsigned char *)p[2], p[5], (unsigned short *)(p + 6), ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1003u:
    case 1009u:
        nand_drv_lock((unsigned char *)wrap);
        req[2] = (unsigned int)nand_read_spare_pages(req[4], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1004u:
    case 1010u:
        nand_drv_lock((unsigned char *)wrap);
        req[2] = (unsigned int)nand_write_spare_pages((unsigned char *)req[4], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1005u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        if (nand_erase_block(p[0], p[1], ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1006u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        if (nand_erase_blocks(p[0], p[1], p[2], ctx[2]) == 0)
            req[2] = (unsigned int)-1;
        drv_release_40b8(wrap);
        break;
    case 1007u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        req[3] = (unsigned int)nand_is_bad_block(p[0], p[1], ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1008u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        req[2] = (unsigned int)nand_read_pages_retry(p[4], (unsigned char *)p[1], (unsigned char *)p[3], (unsigned short *)(p + 6), ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1011u:
        p = (unsigned int *)req[4];
        nand_drv_lock((unsigned char *)wrap);
        req[2] = (unsigned int)nand_get_oob_wear_state(p[0], p[1], p + 2, ctx[2]);
        drv_release_40b8(wrap);
        break;
    case 1012u:
        ctx[2] = (req[3] == 2u) ? 1u : 0u;
        break;
    case 1013u:
        req[3] = (ctx[2] != 0u) ? 2u : 1u;
        break;
    case 1014u:
        nand_drv_lock((unsigned char *)wrap);
        req[3] = (unsigned int)nand_print_bad_blocks(ctx[2]);
        drv_release_40b8(wrap);
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* 0x00001B20: GPIO driver ioctl dispatcher (cmds 1, 7, 100, 101, 1002..1014). */
extern int gpio_save_row_bytes(unsigned int base);
extern int gpio_restore_row_bytes(unsigned int base);
extern int gpio_hw_init_isrmgr(unsigned int *ctx);
extern int thunk_2b5c(void);
extern void gpio_snapshot_rows(const unsigned char *src, unsigned char *dst);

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

int gpio_drv_ioctl(unsigned int *drv, unsigned int *req)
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
        req[2] = (unsigned int)gpio_hw_init_isrmgr(ctx);
        break;
    case 7u:
        req[2] = (unsigned int)thunk_2b5c();
        break;
    case 100u:
        return gpio_save_row_bytes(base);
    case 101u:
        return gpio_restore_row_bytes(base);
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
            gpio_snapshot_rows((const unsigned char *)base, (unsigned char *)req[4]);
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
extern void pmu_enable_wakeup_mask_bit(void *ctx, unsigned char arg);
extern unsigned int pmu_find_wakeup_bit(void *ctx);
extern void pmu_clear_wakeup_mask_bit(void *ctx, unsigned char arg);
extern void pmu_set_wakeup_mask_bit(void *ctx, unsigned char arg);
extern void pmu_clear_wakeup(void);
extern int pmu_set_rail_state(void *ctx, unsigned char rail, unsigned char state);
extern int pmu_get_tbl_byte_56(void *ctx, unsigned char idx);
extern unsigned int pmu_install_sleep_stub(void *dst, unsigned int unused, unsigned int len);
extern void pmu_idle_measure_cb(void);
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
extern unsigned int pmu_get_clock_freq(int id);
extern void pmu_mode_654c(void *ctx, unsigned char mode);
extern void pmu_set_818_bit4(void *ctx, unsigned char arg);
extern unsigned int pmu_apply_pending_freq(void *ctx);
extern unsigned int pmu_enter_sleep_mode(void *ctx, unsigned char arg);
extern unsigned int pmu_get_810_bit0(void);
extern void pmu_set_804_bit8(void);
extern void pmu_clear_804_bit8(void);
extern void pmu_set_830_834_field(void *ctx, unsigned char idx, unsigned char *val);
extern unsigned int pmu_get_810_bit8(void);
extern void pmu_set_800_mode(unsigned char mode);
extern void pmu_clr_800_mode(unsigned char mode);
extern void rtos_protect(void *lock);
extern void rtos_unprotect(void);

void pmu_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    unsigned int wrap = drv[7];
    unsigned char *ctx = *(unsigned char **)(wrap + 76);

    req[2] = 0u;
    switch (cmd) {
    case 1u:
        ctx[84] = ((*(volatile unsigned int *)0x90140030u & 0x10u) != 0u) ? 6u : 14u;
        ctx[85] = 14u;
        pmu_install_sleep_stub((void *)0xA4028BDCu, 0u, 0xA4029088u - 0xA4028BDCu);
        pmu_set_rail_state(ctx, 0u, 2u);
        pmu_set_rail_state(ctx, 1u, 2u);
        rtos_set_idle_cb(pmu_idle_measure_cb);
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
        pmu_enable_wakeup_mask_bit(ctx, (unsigned char)req[3]);
        break;
    case 1006u:
        pmu_clear_wakeup_mask_bit(ctx, (unsigned char)req[3]);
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
    case 1018u:
        req[3] = pmu_get_clock_freq(1);
        break;
    case 1019u:
        req[3] = pmu_get_clock_freq(2);
        break;
    case 1020u:
        req[3] = pmu_get_clock_freq(3);
        break;
    case 1021u:
        req[3] = pmu_get_clock_freq(4);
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
        req[3] = pmu_apply_pending_freq(ctx);
        break;
    case 1027u:
        req[3] = pmu_enter_sleep_mode(ctx, (unsigned char)req[3]);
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
        req[3] = (*(volatile unsigned int *)0x90140810u & 0x10u) >> 4;
        break;
    case 1033u:
        *(volatile unsigned int *)0x90140020u = 128u;
        break;
    case 1034u:
        req[3] = pmu_get_810_bit8();
        break;
    case 1036u:
        pmu_set_804_bit8();
        break;
    case 1037u:
        pmu_clear_804_bit8();
        break;
    case 1035u:
        if (req[6] != 0u)
            pmu_set_800_mode((unsigned char)req[3]);
        else
            pmu_clr_800_mode((unsigned char)req[3]);
        break;
    case 1013u:
        rtos_protect((void *)(wrap + 28u));
        pmu_set_rail_state(ctx, (unsigned char)req[3], (unsigned char)req[4]);
        rtos_unprotect();
        break;
    case 1014u:
        rtos_protect((void *)(wrap + 28u));
        req[3] = (unsigned int)pmu_get_tbl_byte_56(ctx, (unsigned char)req[3]);
        rtos_unprotect();
        break;
    case 1038u:
        pmu_set_830_834_field(ctx, (unsigned char)req[3], (unsigned char *)req[4]);
        break;
    case 1017u:
        pmu_prepare_sleep_6320();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}
