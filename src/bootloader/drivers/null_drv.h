#ifndef NULL_DRV_H
#define NULL_DRV_H

/* Null driver (0), in two copies: an example that does nothing but return a number. */

struct DrvReq;
struct NuDriver;
struct Driver;

void null_drv_read_value(struct DrvReq *req, const unsigned int *value);
void null_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);
struct Driver *null_get_handle(unsigned int idx);
void null_cmd_nop(unsigned int idx);
unsigned int null_cmd_read_value(unsigned int idx);

#endif /* NULL_DRV_H */
