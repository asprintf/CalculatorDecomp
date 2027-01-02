/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the backlight driver (27). */

#include "backlight.h"
#include "drv.h"

struct Driver *g_backlight_handle = 0;

struct Driver *backlight_get_handle(void)
{
    if (!g_backlight_handle)
        g_backlight_handle = drv_open(27, -1);
    return g_backlight_handle;
}

int backlight_ioctl(struct DrvReq *req)
{
    struct Driver *drv = backlight_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

/* fade to just below the darkest level. Returns the level from before, which stays the chosen one. */
unsigned int backlight_cmd_dim(void)
{
    struct DrvReq req;
    req.cmd = 1008;
    req.timeout = 0;
    if (backlight_ioctl(&req) != 0)
        return 0;
    return req.arg0;
}

int backlight_cmd_set_default_level(void)
{
    struct DrvReq req;
    req.cmd = 1003;
    req.timeout = 0;
    return backlight_ioctl(&req);
}

int backlight_cmd_set_level(unsigned int level)
{
    struct DrvReq req;
    req.cmd = 1005;
    req.timeout = 0;
    req.arg0 = level;
    return backlight_ioctl(&req);
}

unsigned int backlight_cmd_get_level(void)
{
    struct DrvReq req;
    req.cmd = 1004;
    req.timeout = 0;
    if (backlight_ioctl(&req) != 0)
        return 0;
    return req.arg0;
}

/* one step darker. Returns the new level. */
unsigned int backlight_cmd_darker(void)
{
    struct DrvReq req;
    req.cmd = 1007;
    req.timeout = 0;
    if (backlight_ioctl(&req) != 0)
        return 0;
    return req.arg0;
}

/* one step brighter. Returns the new level. */
unsigned int backlight_cmd_brighter(void)
{
    struct DrvReq req;
    req.cmd = 1006;
    req.timeout = 0;
    if (backlight_ioctl(&req) != 0)
        return 0;
    return req.arg0;
}

int backlight_cmd_on(void)
{
    struct DrvReq req;
    req.cmd = 1002;
    req.timeout = 0;
    return backlight_ioctl(&req);
}

int backlight_cmd_off(void)
{
    struct DrvReq req;
    req.cmd = 1001;
    req.timeout = 0;
    return backlight_ioctl(&req);
}
