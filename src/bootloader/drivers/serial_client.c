/* CFLAGS: -Os -fstack-protector */
/* Client wrapper for the serial port driver (7). */

#include "serial_client.h"
#include "drv.h"

int serial_write_byte(unsigned int id, unsigned char arg)
{
    struct DrvReq req;
    void *h = serial_get_handle(id);

    if (!h)
        return -6;
    req.cmd = 0x3EBu;
    req.timeout = 0;
    req.buf = &arg;
    drv_ioctl(h, &req);
    return req.status;
}
