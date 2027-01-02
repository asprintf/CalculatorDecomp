#ifndef NOR_CLIENT_H
#define NOR_CLIENT_H

/* Client wrappers for the NOR flash driver (20). It is not in the device table, so these calls fail on this
   model. */

struct Driver;

struct Driver *nor_open(unsigned int arg);
int nor_cmd_erase(unsigned int idx);
int nor_cmd_write(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io);
int nor_cmd_1040(unsigned int idx, unsigned int arg);
int nor_cmd_1030(unsigned int idx, unsigned int in1, unsigned int *io);
int nor_cmd_1021(unsigned int idx, unsigned int a, unsigned int b);
int nor_cmd_erase_sector(unsigned int idx, unsigned int arg);
int nor_cmd_1001(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io);
int nor_cmd_1000(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io);
int nor_cmd_get_info(unsigned int idx, unsigned int arg);

#endif /* NOR_CLIENT_H */
