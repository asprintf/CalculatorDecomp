/* CFLAGS: -Os */
/* Additional driver client ioctl wrappers (drv8, drv14, drv15, drv18, drv20, drv22, drv23, 0x11CB0). */

#include "drv.h"

extern void sub_00011CB0(struct DrvReq *req, int flag);
extern int is_valid_slot_32(unsigned int slot);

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
