/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the I2C driver (21). */

#include "i2c.h"
#include "drv.h"

struct Driver *g_i2c_handle = 0;

struct Driver *i2c_get_handle(void)
{
    if (!g_i2c_handle)
        g_i2c_handle = drv_open(21, -1);
    return g_i2c_handle;
}

int i2c_ioctl(struct DrvReq *req)
{
    struct Driver *drv = i2c_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

int i2c_cmd_set_target(unsigned int target)
{
    struct DrvReq req;
    req.cmd = 1003;
    req.timeout = 0;
    req.arg0 = target;
    return i2c_ioctl(&req);
}

int i2c_cmd_disable(void)
{
    struct DrvReq req;
    req.cmd = 1002;
    req.timeout = 0;
    return i2c_ioctl(&req);
}

int i2c_cmd_enable(void)
{
    struct DrvReq req;
    req.cmd = 1001;
    req.timeout = 0;
    return i2c_ioctl(&req);
}

int i2c_cmd_write_byte(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 1006;
    req.timeout = 0;
    req.arg0 = val;
    return i2c_ioctl(&req);
}

int i2c_cmd_write_regs(unsigned int first, unsigned int last, const void *src)
{
    struct DrvReq req;
    req.cmd = 1005;
    req.timeout = 0;
    req.arg0 = (first << 8) | last;
    req.arg1 = (unsigned int)src;
    return i2c_ioctl(&req);
}

int i2c_cmd_read_regs(unsigned int first, unsigned int last, void *dst)
{
    struct DrvReq req;
    req.cmd = 1004;
    req.timeout = 0;
    req.arg0 = (first << 8) | last;
    req.arg1 = (unsigned int)dst;
    return i2c_ioctl(&req);
}

/* send a block command that has no data. */
int i2c_cmd_send(unsigned int cmd)
{
    struct DrvReq req;

    if (!i2c_block_cmd_valid(cmd))
        return -111;
    req.cmd = 1009;
    req.timeout = 0;
    req.arg0 = cmd;
    return i2c_ioctl(&req);
}

int i2c_cmd_write_block(unsigned int cmd, const void *src, unsigned int len)
{
    struct DrvReq req;

    if (!i2c_block_cmd_valid(cmd))
        return -111;
    if (!src)
        return -15;
    req.cmd = 1008;
    req.timeout = 0;
    req.arg0 = (cmd << 16) | len;
    req.arg1 = (unsigned int)src;
    return i2c_ioctl(&req);
}

int i2c_cmd_read_block(unsigned int cmd, void *dst, unsigned int len)
{
    struct DrvReq req;

    if (!i2c_block_cmd_valid(cmd))
        return -111;
    if (!dst)
        return -15;
    req.cmd = 1007;
    req.timeout = 0;
    req.arg0 = (cmd << 16) | len;
    req.arg1 = (unsigned int)dst;
    return i2c_ioctl(&req);
}
