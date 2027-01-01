/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the Serial Flash Controller (16). */

#include "serial_flash_client.h"
#include "drv.h"
#include "spi_nand.h"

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

int sfc_cmd_read_info(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg1 = val;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_read_flash_status(struct SpiDesc desc, unsigned char *a6, unsigned int a7)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EBu;
    req.flags = a7;
    drv_ioctl(sfc_get_handle(), &req);
    *a6 = (unsigned char)req.arg0;
    return req.status;
}

int sfc_cmd_read_data(struct SpiDesc desc, void *buf, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EAu;
    req.flags = a8;
    req.in1 = (unsigned int)buf;
    req.arg3 = a7;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_write_data(struct SpiDesc desc, const void *buf, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.cmd = 0x3ECu;
    req.arg1 = (unsigned int)&desc;
    req.flags = a8;
    req.in1 = (unsigned int)buf;
    req.arg3 = a7;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}

int sfc_cmd_start(struct SpiDesc desc, unsigned int a6)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3E9u;
    req.flags = a6;
    drv_ioctl(sfc_get_handle(), &req);
    return req.status;
}
