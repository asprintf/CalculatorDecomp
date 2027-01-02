/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the SPI driver (10). */

#include "spi.h"
#include "drv.h"

#define SPI_PORTS  2

struct Driver *g_spi_handles[SPI_PORTS] = { 0 };

struct Driver *spi_get_handle(unsigned char port)
{
    if (port >= SPI_PORTS)
        return 0;
    if (!g_spi_handles[port])
        g_spi_handles[port] = drv_open(10, port);
    return g_spi_handles[port];
}

int spi_ioctl(struct DrvReq *req, int port)
{
    struct Driver *drv = spi_get_handle(port);

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

int spi_cmd_print_config(unsigned char port)
{
    struct DrvReq req;
    req.cmd = 1009;
    req.timeout = 0;
    return spi_ioctl(&req, port);
}

/* forget the configuration; transfers fail until there is a new one. */
int spi_cmd_clear_config(unsigned char port)
{
    struct DrvReq req;
    req.cmd = 1007;
    req.timeout = 0;
    return spi_ioctl(&req, port);
}

int spi_cmd_get_default_config(struct SpiConfig *out, unsigned char port)
{
    struct DrvReq req;

    if (!out)
        return -15;
    req.cmd = 1008;
    req.timeout = 0;
    req.buf = out;
    return spi_ioctl(&req, port);
}

/* send len words and receive as many. */
int spi_cmd_transfer(const unsigned short *tx, unsigned short *rx, int len, unsigned char port)
{
    struct DrvReq req;

    if (!tx || !rx)
        return -15;
    if (len <= 0)
        return -102;
    req.cmd = 1005;
    req.timeout = 0;
    req.arg1 = (unsigned int)rx;
    req.buf = (void *)tx;
    req.len = len;
    return spi_ioctl(&req, port);
}

/* read the configuration from the hardware. */
int spi_cmd_read_config(struct SpiConfig *out, unsigned char port)
{
    struct DrvReq req;

    if (!out)
        return -15;
    req.cmd = 1006;
    req.timeout = 0;
    req.buf = out;
    return spi_ioctl(&req, port);
}

int spi_cmd_get_config(struct SpiConfig *out, unsigned char port)
{
    struct DrvReq req;

    if (!out)
        return -15;
    req.cmd = 1002;
    req.timeout = 0;
    req.buf = out;
    return spi_ioctl(&req, port);
}

/* set the configuration for the transfers that follow. */
int spi_cmd_set_config(struct SpiConfig *config, unsigned char port)
{
    struct DrvReq req;

    if (!config)
        return -15;
    req.cmd = 1001;
    req.timeout = 0;
    req.buf = config;
    return spi_ioctl(&req, port);
}
