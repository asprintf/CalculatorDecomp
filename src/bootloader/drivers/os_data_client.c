/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the OS Data driver (28). */

#include "os_data.h"
#include "drv.h"

void os_data_clear_handle(void)
{
    g_os_data_handle = 0;
}

struct Driver *os_data_get_handle(void)
{
    if (!g_os_data_handle)
        g_os_data_handle = drv_open(28, -1);
    return g_os_data_handle;
}

int os_data_ioctl(struct DrvReq *req)
{
    struct Driver *drv = os_data_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

const char *os_data_cmd_get_time_name(unsigned int stage)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    req.timeout = 0;
    req.arg0 = stage;
    if (os_data_ioctl(&req) != 0)
        return "Error getting Name";
    return (const char *)req.arg1;
}

int os_data_cmd_clear_times(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.timeout = 0;
    return os_data_ioctl(&req);
}

int os_data_cmd_set_time(unsigned int stage, unsigned int ticks)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.timeout = 0;
    req.arg0 = stage;
    req.arg1 = ticks;
    return os_data_ioctl(&req);
}

int os_data_cmd_set_dev_cert_level(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F9u;
    req.timeout = 0;
    req.arg0 = val;
    return os_data_ioctl(&req);
}

unsigned char os_data_cmd_get_dev_cert_level(void)
{
    struct DrvReq req;
    req.cmd = 0x3F8u;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

int os_data_cmd_set_os_fs_blocks(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F7u;
    req.timeout = 0;
    req.arg0 = val;
    return os_data_ioctl(&req);
}

unsigned int os_data_cmd_get_os_fs_blocks(void)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

int os_data_cmd_set_console_port(unsigned int port)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    req.timeout = 0;
    req.arg0 = port;
    return os_data_ioctl(&req);
}

unsigned int os_data_cmd_get_console_port(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

int os_data_cmd_reset_min_os_version(void)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.timeout = 0;
    return os_data_ioctl(&req);
}

int os_data_cmd_raise_min_os_version(unsigned int version)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.timeout = 0;
    req.arg0 = version;
    return os_data_ioctl(&req);
}

unsigned int os_data_cmd_get_min_os_version(void)
{
    struct DrvReq req;
    req.cmd = 0x3F3u;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

const char *os_data_cmd_get_event_name(unsigned int event)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    req.timeout = 0;
    req.arg0 = event;
    if (os_data_ioctl(&req) != 0)
        return "Error getting Name";
    return (const char *)req.arg1;
}

int os_data_cmd_clear_events(void)
{
    struct DrvReq req;
    req.cmd = 0x3F1u;
    req.timeout = 0;
    return os_data_ioctl(&req);
}

int os_data_cmd_count_event(unsigned int event)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.timeout = 0;
    req.arg0 = event;
    return os_data_ioctl(&req);
}

int os_data_count_fs_format(void)
{
    return os_data_cmd_count_event(EVENT_FS_AUTO_FORMAT);
}

/* copy the event counters and stage times (1 KB). */
int os_data_cmd_read_log(void *buf)
{
    struct DrvReq req;

    if (!buf)
        return -15;
    req.cmd = 0x3EFu;
    req.timeout = 0;
    req.arg1 = (unsigned int)buf;
    return os_data_ioctl(&req);
}

int os_data_read_log(void *buf)
{
    return os_data_cmd_read_log(buf);
}

int os_data_cmd_set_other_installer(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.timeout = 0;
    req.arg0 = val;
    return os_data_ioctl(&req);
}

unsigned char os_data_cmd_get_other_installer(void)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

int os_data_cmd_set_boot_option(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.timeout = 0;
    req.arg0 = val;
    return os_data_ioctl(&req);
}

unsigned char os_data_cmd_get_boot_option(void)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.timeout = 0;
    os_data_ioctl(&req);
    return req.arg0;
}

int os_data_cmd_save(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    req.timeout = 0;
    return os_data_ioctl(&req);
}

int os_data_cmd_load(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    req.timeout = 0;
    return os_data_ioctl(&req);
}
