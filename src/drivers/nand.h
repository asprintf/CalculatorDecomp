#ifndef NAND_H
#define NAND_H

/* Serial NAND Flash driver (8): setup and commands. */

struct Driver;

/* Private data of the driver. */
struct NandPriv {
    unsigned int probed;         /* +0x00 */
    unsigned int present;        /* +0x04: the flash chip was found */
    unsigned int quad;           /* +0x08: read and write over four data lines */
    unsigned int busy;           /* +0x0C */
    unsigned int sema[10];       /* +0x10: waiting tasks sleep here */
    unsigned int waiters;        /* +0x38 */
};

/* DrvReq.arg1 points to one of these. tag: see nand_spare_gather. */
struct NandPageReq {
    unsigned int tag;
    unsigned char *data;
    unsigned char *user;         /* user bytes of each spare area */
    unsigned char *spare;        /* whole spare areas (command 1008) */
    unsigned int addr;
    unsigned int user_len;       /* user bytes for each page */
    unsigned short count;        /* pages to transfer, then pages transferred */
};

struct NandSpareReq {
    unsigned int tag;
    unsigned int addr;
    unsigned char *spare;        /* whole spare areas, may be 0 */
    unsigned int pad_0c;
    unsigned char *user;         /* user bytes of each spare area, may be 0 */
    unsigned char user_len;      /* user bytes for each page */
    unsigned short count;        /* pages to transfer, then pages transferred */
};

struct NandBlockReq {
    unsigned int tag;
    unsigned int addr;
    unsigned int value;          /* blocks to erase (1006), or the wear state found (1011) */
};

int nand_ctx_init(struct NandPriv *nand);
void nand_ctx_deinit(struct NandPriv *nand);
void nand_drv_unlock(struct Driver *drv);
void nand_drv_lock(struct Driver *drv);

#endif /* NAND_H */
