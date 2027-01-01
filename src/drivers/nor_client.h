#ifndef NOR_CLIENT_H
#define NOR_CLIENT_H

/* Client wrappers for the NOR flash driver (20). It is not in the device table, so these calls fail on this
   model. */

struct Driver;

struct Driver *nor_open(unsigned int arg);
int nor_cmd_erase(unsigned int idx);
int nor_cmd_write(unsigned int idx, unsigned int a, unsigned int in1, unsigned int *io);

#endif /* NOR_CLIENT_H */
