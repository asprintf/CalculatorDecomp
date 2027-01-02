/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the serial ports, and the console port built on them. */

#include "serial_client.h"
#include "boot_info.h"
#include "console.h"
#include "drv.h"
#include "libc.h"
#include "model.h"
#include "serial.h"

/* serial port the console uses (0 or 1). */
unsigned char console_get_port(void)
{
    return g_console.port;
}

/* driver handle of serial port idx (0 or 1), opened on first use. */
struct Driver *serial_get_handle(unsigned int idx)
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
    struct Driver *h = serial_get_handle(idx);
    struct SerialPriv *uart;

    if (!src)
        return -1;
    if (!h)
        return -1;
    uart = h->priv;
    if (!uart)
        return -1;
    h->close(h);
    memcpy(&uart->tx_size, src, 32u);
    set_verbose_log(0);
    h->init(h, h->pools[0], h->pools[1]);
    set_verbose_log(1);
    drv_set_verbose(h, 1);
    return 0;
}

/* copy out the 32 bytes of settings of a port (buffer sizes, baud rate, line format). */
int serial_get_config(unsigned int idx, void *dst)
{
    struct Driver *h = serial_get_handle(idx);
    struct SerialPriv *uart;

    if (!dst)
        return -1;
    if (!h)
        return -1;
    uart = h->priv;
    if (!uart)
        return -1;
    memcpy(dst, &uart->tx_size, 32u);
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
    req.timeout = 0;
    req.buf = 0;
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
    req.timeout = 0;
    req.buf = 0;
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
    req.timeout = 0;
    req.buf = out;
    drv_ioctl(h, &req);
    return req.status;
}

void console_read_into(void *p)
{
    serial_read_byte(g_console.port, p);
}

/* send one byte; the boot ROM drops zero bytes. */
int serial_write_byte(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h;

#ifndef BOOTLOADER
    if (arg == 0)
        return 0;
#endif
    h = serial_get_handle(id);
    if (!h)
        return -6;
    req.cmd = 0x3EBu;
    req.timeout = 0;
    req.buf = &arg;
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
    req.timeout = 0;
    req.buf = (void *)s;
    drv_ioctl(h, &req);
    return req.status;
}

void console_puts(const char *s)
{
    serial_write_str(g_console.port, s);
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
    req.timeout = 0;
    req.len = len;
    req.buf = (void *)buf;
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
    if (val > 1u)
        return;
    g_console.port = (unsigned char)val;
    BOOT_INFO->console_port = val;
}
