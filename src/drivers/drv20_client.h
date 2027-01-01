#ifndef DRV20_CLIENT_H
#define DRV20_CLIENT_H

/* Client wrappers for driver 20, which is not in the driver table. */

struct DrvObj;

struct DrvObj *drv20_open(unsigned int arg);
int drv20_cmd_3fe(unsigned int idx);
int drv20_cmd_3f2(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io);

#endif /* DRV20_CLIENT_H */
