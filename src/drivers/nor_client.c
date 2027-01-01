/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the NOR flash driver (20). It is not in the device table, so these calls fail on this
   model. */

#include "nor_client.h"
#include "drv.h"

struct Driver *nor_open(unsigned int arg) { return drv_open(20, arg); }

int nor_cmd_1040(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x410u;
    req.arg0 = arg;
    drv_ioctl(nor_open(idx), &req);
    return req.status;
}

/* command 1030; *io is the length in and the result out. */
int nor_cmd_1030(unsigned int idx, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    req.len = *io;
    req.buf = (void *)in1;
    drv_ioctl(nor_open(idx), &req);
    *io = req.done;
    return req.status;
}

int nor_cmd_erase(unsigned int idx)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(nor_open(idx), &req);
    return req.status;
}

int nor_cmd_1021(unsigned int idx, unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.arg0 = a;
    req.len = b;
    drv_ioctl(nor_open(idx), &req);
    return req.status;
}

int nor_cmd_1020(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.arg0 = arg;
    drv_ioctl(nor_open(idx), &req);
    return req.status;
}

/* write *io bytes from in1 to the NOR flash at a; *io returns the number written. */
int nor_cmd_write(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    req.arg0 = a;
    req.len = *io;
    req.buf = (void *)in1;
    drv_ioctl(nor_open(idx), &req);
    *io = req.done;
    return req.status;
}

/* command 1001, with the same arguments as nor_cmd_write. */
int nor_cmd_1001(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = a;
    req.len = *io;
    req.buf = (void *)in1;
    drv_ioctl(nor_open(idx), &req);
    *io = req.done;
    return req.status;
}

/* command 1000, with the same arguments as nor_cmd_write. */
int nor_cmd_1000(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg0 = a;
    req.len = *io;
    req.buf = (void *)in1;
    drv_ioctl(nor_open(idx), &req);
    *io = req.done;
    return req.status;
}

int nor_cmd_1031(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    req.arg1 = arg;
    drv_ioctl(nor_open(idx), &req);
    return req.status;
}
