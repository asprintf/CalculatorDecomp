/* CFLAGS: -Os */
/* Clean-room batch 8c: SHA-256 digest bswap copy and drv17/drv18 client wrappers. */

#include "drv.h"

extern int is_valid_slot_32(unsigned int slot);

/* 0x000011AC: byte-swap 8 SHA-256 digest words from 0xCC000060..0xCC00007C into dst. */
void sub_000011AC(unsigned char *dst)
{
    volatile unsigned int *src = (volatile unsigned int *)0xCC000060u;

    while (src < (volatile unsigned int *)0xCC000080u) {
        unsigned int v = (*src >> 24)
                       | ((*src & 0xFF0000u) >> 8)
                       | ((*src & 0xFF00u) << 8)
                       | (*src << 24);
        *(unsigned int *)(dst + ((unsigned int)src - 0xCC000060u)) = v;
        src++;
    }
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
