#ifndef NAND_H
#define NAND_H

/* Serial NAND Flash driver (8): setup and commands. */

int nand_ctx_init(unsigned char *obj);
void nand_ctx_deinit(unsigned char *p);
void nand_drv_unlock(unsigned char *drv);

#endif /* NAND_H */
