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

/* driver handle of serial port idx (0 or 1), opened on first use. */
void *serial_get_handle(unsigned int idx)
{
    if (idx > 1u)
        return 0;
    if (!g_console.handles[idx])
        g_console.handles[idx] = drv_open(7, idx);
    return g_console.handles[idx];
}

/* close a port, replace its 32 bytes of settings and open it again. */
int serial_set_config(unsigned int idx, const void *src)
{
    unsigned int *h = (unsigned int *)serial_get_handle(idx);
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
    drv_set_verbose((struct DrvObj *)h, 1);
    return 0;
}

/* copy out the 32 bytes of settings of a port (buffer sizes, baud rate, line format). */
int serial_get_config(unsigned int idx, void *dst)
{
    unsigned int *h = (unsigned int *)serial_get_handle(idx);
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

/* clear the error counters of a port. */
int serial_clear_stats(unsigned int idx)
{
    struct DrvReq req;
    void *h = serial_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status;
}

/* clear the error counters of the console port. */
int console_clear_stats(void)
{
    return serial_clear_stats(g_console.port);
}

/* return 1 if the port has received data, 0 if not, -6 without a driver. */
int serial_has_data(unsigned int idx)
{
    struct DrvReq req;
    void *h = serial_get_handle(idx);

    if (!h)
        return -6;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.in1 = 0;
    drv_ioctl(h, &req);
    return req.status == 0 ? 1 : 0;
}

int console_has_data(void)
{
    return serial_has_data(g_console.port);
}

/* read one received byte. */
int serial_read_byte(unsigned int idx, void *out)
{
    struct DrvReq req;
    void *h;

    if (!out)
        return -1;
    h = serial_get_handle(idx);
    if (!h)
        return -6;
    req.cmd = 0x3ECu;
    req.flags = 0;
    req.in1 = (unsigned int)out;
    drv_ioctl(h, &req);
    return req.status;
}

void console_read_into(void *p)
{
    serial_read_byte(g_console.port, p);
}

/* send one byte; zero bytes are dropped. */
int serial_write_byte(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h;

    if (arg == 0)
        return 0;
    h = serial_get_handle(id);
    if (!h)
        return -6;
    req.cmd = 0x3EBu;
    req.flags = 0;
    req.in1 = (unsigned int)&arg;
    drv_ioctl(h, &req);
    return req.status;
}

/* send one byte to the console port. */
int console_write_byte(unsigned char arg)
{
    return serial_write_byte(g_console.port, arg);
}

/* send a string. */
int serial_write_str(unsigned int idx, const char *s)
{
    struct DrvReq req;
    void *h;

    if (!s)
        return -1;
    if (s[0] == '\0')
        return 0;
    h = serial_get_handle(idx);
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
    serial_write_str(g_console.port, p);
}

/* send len bytes, unless the first one is zero. */
int serial_write_buf(unsigned int idx, const unsigned char *buf, unsigned int len)
{
    struct DrvReq req;
    void *h;

    if (!buf)
        return -1;
    if (buf[0] == '\0' || len == 0u)
        return 0;
    h = serial_get_handle(idx);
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
    return serial_write_buf(g_console.port, buf, len);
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
