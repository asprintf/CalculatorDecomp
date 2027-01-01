/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the serial ports, and the console port built on them. */

#include "serial_client.h"
#include "console.h"
#include "drv.h"
#include "libc.h"
#include "model.h"

/* serial port the console uses (0 or 1). */
unsigned char console_get_port(void)
{
    return g_console.port;
}

/* lazily open and return driver class-7 handle for index 0 or 1. */
void *drv7_get_handle(unsigned int idx)
{
    if (idx > 1u)
        return 0;
    if (!g_console.handles[idx])
        g_console.handles[idx] = drv_open(7, idx);
    return g_console.handles[idx];
}

/* update 32-byte key/config in drv7 handle and invoke lifecycle callbacks. */
int drv7_set_config_32(unsigned int idx, const void *src)
{
    unsigned int *h = (unsigned int *)drv7_get_handle(idx);
    unsigned char *ctx;

    if (!src)
        return -1;
    if (!h)
        return -1;
    ctx = (unsigned char *)h[76 / 4];
    if (!ctx)
        return -1;
    ((void (*)(void *))h[1])(h);
    memcpy(ctx + 124, src, 32u);
    set_verbose_log(0);
    ((void (*)(void *, unsigned int, unsigned int))h[0])(h, h[5], h[6]);
    set_verbose_log(1);
    drv_cmd_6e_6f((struct DrvObj *)h, 1);
    return 0;
}

/* read 32-byte block at ctx+124 from drv7 handle. */
int drv7_get_config_32(unsigned int idx, void *dst)
{
    unsigned int *h = (unsigned int *)drv7_get_handle(idx);
    unsigned char *ctx;

    if (!dst)
        return -1;
    if (!h)
        return -1;
    ctx = (unsigned char *)h[76 / 4];
    if (!ctx)
        return -1;
    memcpy(dst, ctx + 124, 32u);
    return 0;
}

/* send cmd 0x3EE with in1=0 to handle from drv7_get_handle. */
int drv_7fcc_cmd_3ee(unsigned int idx)
{
    struct DrvReq req;
    void *h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status;
}

/* drv_7fcc_cmd_3ee on the active console port. */
int console_cmd_3ee(void)
{
    return drv_7fcc_cmd_3ee(g_console.port);
}

/* query drv7 cmd 0x3ED, returning 1 if status == 0 else 0 (or -6 if no handle). */
int drv7_cmd_3ed_check(unsigned int idx)
{
    struct DrvReq req;
    void *h = drv7_get_handle(idx);

    if (!h)
        return -6;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status == 0 ? 1 : 0;
}

int serial_rx_has_data(void)
{
    return drv7_cmd_3ed_check(g_console.port);
}

/* drv7 cmd 0x3EC with output buffer pointer. */
int drv7_cmd_3ec_read(unsigned int idx, void *out)
{
    struct DrvReq req;
    void *h;

    if (!out)
        return -1;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.in1 = (unsigned int)out;
    drv_ioctl(h, &req);
    return req.status;
}

void serial_rx_read(void *p)
{
    drv7_cmd_3ec_read(g_console.port, p);
}

/* send ioctl 0x3EB with byte argument to handle from drv7_get_handle(id). */
int drv_7fcc_cmd_3eb(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h;

    if (arg == 0)
        return 0;
    h = drv7_get_handle(id);
    if (!h)
        return -6;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.in1 = (unsigned int)&arg;
    drv_ioctl(h, &req);
    return req.status;
}

/* call drv_7fcc_cmd_3eb on the active console port. */
int serial_tx_write_byte(unsigned char arg)
{
    return drv_7fcc_cmd_3eb(g_console.port, arg);
}

/* drv7 cmd 0x3EA with non-empty C string. */
int drv7_cmd_3ea_write_str(unsigned int idx, const char *s)
{
    struct DrvReq req;
    void *h;

    if (!s)
        return -1;
    if (s[0] == '\0')
        return 0;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EAu;
    req.flags = 0;
    req.in1 = (unsigned int)s;
    drv_ioctl(h, &req);
    return req.status;
}

void console_puts(void *p)
{
    drv7_cmd_3ea_write_str(g_console.port, p);
}

/* drv7 cmd 0x3E9 with buffer and length. */
int drv7_cmd_3e9_write_buf(unsigned int idx, const unsigned char *buf, unsigned int len)
{
    struct DrvReq req;
    void *h;

    if (!buf)
        return -1;
    if (buf[0] == '\0' || len == 0u)
        return 0;
    h = drv7_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg3 = len;
    req.in1 = (unsigned int)buf;
    drv_ioctl(h, &req);
    return req.status;
}

/* write a buffer to the active console port. */
int console_write_buf(const unsigned char *buf, unsigned int len)
{
    return drv7_cmd_3e9_write_buf(g_console.port, buf, len);
}

/* choose the console serial port (0 or 1) and mirror it to model-specific SRAM+0x68. */
void console_set_port(unsigned int val)
{
    unsigned int *base;

    if (val > 1u)
        return;
    g_console.port = (unsigned char)val;
    base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(unsigned int *)((unsigned char *)base + 0x68) = val;
}
