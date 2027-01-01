/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* efuse driver (17): chip ID and fuse values. */

#include "efuse.h"
#include "drv.h"
#include "pmu.h"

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

/* read the chip ID and the revision bits from the fuses. */
void efuse_read_id(unsigned int *out_hi, unsigned int *out_lo, unsigned char *out_rev)
{
    unsigned int hi = PMU->efuse0;
    unsigned int lo = PMU->efuse1;

    *out_hi = hi;
    *out_lo = lo & 0x000FFFFFu;
    *out_rev = (unsigned char)((lo >> 20) & 0x1Fu);
}

/* eFuse driver ioctl dispatch (1, 7, 100, 101, 1000). */
void efuse_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    int cmd = (int)req->cmd;
    (void)nu;
    req->status = 0;
    switch (cmd) {
    case 1:
    case 7:
    case 100:
    case 101:
        return;
    case 1000: {
        unsigned int *p = (unsigned int *)req->arg1;
        efuse_read_id(p + 1, p, (unsigned char *)(p + 2));
        return;
    }
    default:
        req->status = -6;
        return;
    }
}
