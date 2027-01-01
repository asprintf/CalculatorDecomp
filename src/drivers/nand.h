#ifndef NAND_H
#define NAND_H

/* Serial NAND Flash driver (8): setup and commands. */

int obj_init_402c(unsigned char *obj);
void thunk_delete_sem_add16(unsigned char *p);
void drv_release_40b8(unsigned char *drv);

#endif /* NAND_H */
