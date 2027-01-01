#ifndef EFUSE_H
#define EFUSE_H

/* efuse driver (17): chip ID and fuse values. */

void *drv_get_handle_17(void);
void drv17_get_info_3e8(unsigned int *a1, unsigned int *a2, unsigned char *a3);

#endif /* EFUSE_H */
