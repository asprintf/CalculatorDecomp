/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the Serial Flash Controller (16). */

#include "serial_flash_client.h"
#include "drv.h"
#include "spi_nand.h"

void *drv_get_handle_16(void)
{
    if (!g_drv_h_16)
        g_drv_h_16 = drv_open(16, -1);
    return g_drv_h_16;
}

int drv16_cmd_3ee(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

int drv16_cmd_3ed(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

int drv16_set_u32_3e8(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg1 = val;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

int drv16_cmd_3eb(struct SpiDesc desc, unsigned char *a6, unsigned int a7)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EBu;
    req.flags = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    *a6 = (unsigned char)req.arg0;
    return req.status;
}

int drv16_cmd_3ea(struct SpiDesc desc, void *buf, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3EAu;
    req.flags = a8;
    req.in1 = (unsigned int)buf;
    req.arg3 = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

int drv16_cmd_3ec(struct SpiDesc desc, const void *buf, unsigned int a7, unsigned int a8)
{
    struct DrvReq req;

    req.cmd = 0x3ECu;
    req.arg1 = (unsigned int)&desc;
    req.flags = a8;
    req.in1 = (unsigned int)buf;
    req.arg3 = a7;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

int drv16_cmd_3e9(struct SpiDesc desc, unsigned int a6)
{
    struct DrvReq req;

    req.arg1 = (unsigned int)&desc;
    req.cmd = 0x3E9u;
    req.flags = a6;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}
