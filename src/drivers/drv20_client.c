/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for driver 20, which is not in the driver table. */

#include "drv20_client.h"
#include "drv.h"

struct DrvObj *drv20_open(unsigned int arg) { return drv_open(20, arg); }

int drv20_cmd_410(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x410u;
    req.arg0 = arg;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

/* drv20 ioctl 0x406. */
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

int drv20_cmd_3fe(unsigned int idx)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

int drv20_cmd_3fd(unsigned int idx, unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.arg0 = a;
    req.arg3 = b;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

int drv20_cmd_3fc(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.arg0 = arg;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

/* drv20 ioctl 0x3F2. */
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

/* drv20 ioctl 0x3E9. */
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

/* drv20 ioctl 0x3E8. */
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

int drv20_cmd_407(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    req.arg1 = arg;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}
