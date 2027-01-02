/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the LCD controller driver (29). */

#include "lcd.h"
#include "drv.h"

struct Driver *g_lcd_handle = 0;

struct Driver *lcd_get_handle(void)
{
    if (!g_lcd_handle)
        g_lcd_handle = drv_open(29, -1);
    return g_lcd_handle;
}

int lcd_ioctl(struct DrvReq *req)
{
    struct Driver *drv = lcd_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

unsigned char lcd_cmd_get_panel(void)
{
    struct DrvReq req;
    req.cmd = 1008;
    req.timeout = 0;
    if (lcd_ioctl(&req) != 0)
        return 15;
    return (unsigned char)req.arg0;
}

int lcd_cmd_off(void)
{
    struct DrvReq req;
    req.cmd = 1007;
    req.timeout = 0;
    return lcd_ioctl(&req);
}

int lcd_cmd_get_info(struct LcdInfo *out)
{
    struct DrvReq req;

    if (!out)
        return -15;
    req.cmd = 1006;
    req.timeout = 0;
    req.buf = out;
    return lcd_ioctl(&req);
}

void *lcd_cmd_get_framebuffer(void)
{
    struct DrvReq req;
    req.cmd = 1005;
    req.timeout = 0;
    return lcd_ioctl(&req) == 0 ? (void *)req.arg0 : 0;
}

unsigned int lcd_cmd_get_width(void)
{
    struct DrvReq req;
    req.cmd = 1004;
    req.timeout = 0;
    return lcd_ioctl(&req) == 0 ? req.arg0 : 0u;
}

unsigned int lcd_cmd_get_height(void)
{
    struct DrvReq req;
    req.cmd = 1003;
    req.timeout = 0;
    return lcd_ioctl(&req) == 0 ? req.arg0 : 0u;
}

unsigned int lcd_cmd_is_on(void)
{
    struct DrvReq req;
    req.cmd = 1002;
    req.timeout = 0;
    return lcd_ioctl(&req) == 0 ? req.arg0 : 0u;
}

int lcd_cmd_on(void)
{
    struct DrvReq req;
    req.cmd = 1001;
    req.timeout = 0;
    return lcd_ioctl(&req);
}
