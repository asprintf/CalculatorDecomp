#ifndef EFUSE_H
#define EFUSE_H

/* efuse driver (17): chip ID and fuse values. */

struct Driver;

struct Driver *efuse_get_handle(void);
void efuse_get_id(unsigned int *a1, unsigned int *a2, unsigned char *a3);
void efuse_read_id(unsigned int *out_hi, unsigned int *out_lo, unsigned char *out_rev);

#endif /* EFUSE_H */
