/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the Serial Flash Controller (16). */

#include "serial_flash_client.h"
#include "drv.h"

void *sfc_get_handle(void)
{
    if (!g_sfc_handle)
        g_sfc_handle = drv_open(16, -1);
    return g_sfc_handle;
}

int sfc_cmd_xip_off(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_xip_on(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_read_info(struct SfcInfo *out)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg1 = (unsigned int)out;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_read_flash_status(struct SfcCmd cmd, unsigned char *status, unsigned int ms)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&cmd;
    req.cmd = 0x3EBu;
    req.timeout = ms;
    drv_ioctl(sfc_get_handle(), &req);
    *status = (unsigned char)req.arg0;
    return req.status;
}

int sfc_cmd_read_data(struct SfcCmd cmd, void *buf, unsigned int len, unsigned int ms)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&cmd;
    req.cmd = 0x3EAu;
    req.timeout = ms;
    req.buf = buf;
    req.len = len;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_write_data(struct SfcCmd cmd, const void *buf, unsigned int len, unsigned int ms)
{
    struct DrvReq req;

    req.cmd = 0x3ECu;
    req.arg1 = (unsigned int)&cmd;
    req.timeout = ms;
    req.buf = (void *)buf;
    req.len = len;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_start(struct SfcCmd cmd, unsigned int ms)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&cmd;
    req.cmd = 0x3E9u;
    req.timeout = ms;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}
