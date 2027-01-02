/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the display driver (31). */

#include "display.h"
#include "drv.h"

struct Driver *g_display_handle = 0;

struct Driver *display_get_handle(void)
{
    if (!g_display_handle)
        g_display_handle = drv_open(31, -1);
    return g_display_handle;
}

int display_ioctl(struct DrvReq *req)
{
    struct Driver *drv = display_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

/* copy the picture to the capture buffer. */
int display_cmd_capture(void)
{
    struct DrvReq req;
    req.cmd = 1006;
    req.timeout = 0;
    return display_ioctl(&req);
}

int display_cmd_set_capture_buffer(void *buf)
{
    struct DrvReq req;
    req.cmd = 1005;
    req.timeout = 0;
    req.arg1 = (unsigned int)buf;
    return display_ioctl(&req);
}

/* where to draw: the picture in memory, or the LCD's own memory. */
void *display_cmd_get_buffer(void)
{
    struct DrvReq req;
    req.cmd = 1004;
    req.timeout = 0;
    display_ioctl(&req);
    return (void *)req.arg1;
}

int display_cmd_set_buffered(int on)
{
    struct DrvReq req;
    req.cmd = 1003;
    req.timeout = 0;
    req.arg0 = on;
    return display_ioctl(&req);
}

int display_cmd_off(void)
{
    struct DrvReq req;
    req.cmd = 1002;
    req.timeout = 0;
    return display_ioctl(&req);
}

int display_cmd_on(void)
{
    struct DrvReq req;
    req.cmd = 1001;
    req.timeout = 0;
    return display_ioctl(&req);
}
