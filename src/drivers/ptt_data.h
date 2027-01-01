#ifndef PTT_DATA_H
#define PTT_DATA_H

/* PTT Data driver (25): boot data kept in the PTT area, with client wrappers. */

struct DrvReq;

void *drv_get_handle_25(void);
int drv_ioctl_25(struct DrvReq *req);
int drv25_read_u16_3eb(unsigned short *out);
void zero_pair_struct(unsigned int *p);

#endif /* PTT_DATA_H */
