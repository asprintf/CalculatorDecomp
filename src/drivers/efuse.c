/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* efuse driver (17): chip ID and fuse values. */

#include "efuse.h"
#include "drv.h"

void *efuse_get_handle(void)
{
    if (!g_efuse_handle)
        g_efuse_handle = drv_open(17, -1);
    return g_efuse_handle;
}

void efuse_get_id(unsigned int *a1, unsigned int *a2, unsigned char *a3)
{
    void *h = efuse_get_handle();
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

/* read eFuse chip ID (hi/lo) and revision bits from 0x90140808..80C. */
void efuse_read_id(unsigned int *out_hi, unsigned int *out_lo, unsigned char *out_rev)
{
    volatile unsigned int *base = (volatile unsigned int *)0x90140000u;
    unsigned int hi = base[0x808 / 4];
    unsigned int lo = base[0x80C / 4];
    *out_hi = hi;
    *out_lo = lo & 0x000FFFFFu;
    *out_rev = (unsigned char)((lo >> 20) & 0x1Fu);
}

/* eFuse driver ioctl dispatch (1, 7, 100, 101, 1000). */
void efuse_drv_ioctl(void *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    (void)drv;
    req[2] = 0u;
    switch (cmd) {
    case 1:
    case 7:
    case 100:
    case 101:
        return;
    case 1000: {
        unsigned int *p = (unsigned int *)req[4];
        efuse_read_id(p + 1, p, (unsigned char *)(p + 2));
        return;
    }
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}
