/* CFLAGS: -Os -fstack-protector */
/* Null driver (0) and its client wrappers. */

#include "null_drv.h"
#include "drv.h"

#define NULL_DRIVERS  2

struct NullResult {
    unsigned int pad_00;
    unsigned int value;
};

struct Driver *g_null_handles[NULL_DRIVERS] = { 0 };

void null_drv_read_value(struct DrvReq *req, const unsigned int *value)
{
    ((struct NullResult *)req->arg1)->value = value ? *value : 42;
    req->status = 0;
}

void null_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    unsigned int len;

    if (!nu || !req)
        return;
    drv = nu->info;
    if (!drv)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 100:
    case 101:
    case 1000:
        break;
    case 1001:
        null_drv_read_value(req, drv->priv);
        break;
    case 4:
        len = req->len;
        if (len) {
            req->status = -1;
            break;
        }
        req->status = 0;
        goto done;
    case 5:
        len = req->len;
        req->status = 0;
    done:
        req->done = len;
        break;
    default:
        req->status = -6;
        break;
    }
}

struct Driver *null_get_handle(unsigned int idx)
{
    if (idx >= NULL_DRIVERS)
        return 0;
    if (!g_null_handles[idx])
        g_null_handles[idx] = drv_open(0, idx);
    return g_null_handles[idx];
}

void null_cmd_nop(unsigned int idx)
{
    struct DrvReq req;
    struct Driver *drv = null_get_handle(idx);

    if (!drv)
        return;
    req.cmd = 1000;
    drv_ioctl(drv, &req);
}

unsigned int null_cmd_read_value(unsigned int idx)
{
    struct NullResult result;
    struct DrvReq req;
    struct Driver *drv = null_get_handle(idx);

    if (!drv)
        return 0;
    req.cmd = 1001;
    req.arg1 = (unsigned int)&result;
    if (drv_ioctl(drv, &req) != 0 || req.status != 0)
        return 0;
    return result.value;
}
