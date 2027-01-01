#ifndef EFUSE_H
#define EFUSE_H

/* efuse driver (17): chip ID and fuse values. */

void *efuse_get_handle(void);
void efuse_get_id(unsigned int *a1, unsigned int *a2, unsigned char *a3);

#endif /* EFUSE_H */
