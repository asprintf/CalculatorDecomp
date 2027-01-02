#ifndef LOGFS_DEV_H
#define LOGFS_DEV_H

/* A part of a NAND partition as a device for LOGFS. The blocks that LOGFS uses can be anywhere in the flash: the header
   in the first page of each block holds its number. LOGFS does not see the page with the header. */

#include "file_device.h"
#include "flash_dev.h"
#include "logfs.h"

/* Blocks of the whole partition and blocks as LOGFS counts them. */
#define LOGFS_DEV_BLOCKS 256

/* State of a block in the flash. Less: the number that LOGFS has for it. */
enum {
    BLOCK_USED = 256,                       /* not stored, see logfs_dev_get_block_state */
    BLOCK_DIRTY = 257,                      /* has to be erased */
    BLOCK_BUSY = 258,
    BLOCK_FREE = 259,                       /* also in flash_block: LOGFS does not use this number */
    BLOCK_OUTSIDE = 260,                    /* belongs to another device */
    BLOCK_BAD = 261
};

struct LogfsDev {
    struct FlashDevPart part;               /* +0x000 */
    unsigned short dev;                     /* +0x020: the device that it is a part of */
    unsigned short flash_block[LOGFS_DEV_BLOCKS];   /* +0x022: where the blocks of LOGFS are */
    unsigned short state[LOGFS_DEV_BLOCKS]; /* +0x222 */
    unsigned short next;                    /* +0x422: where to look for a free block */
    unsigned char *buffer;                  /* +0x424: for a page */
};

int logfs_dev_check(unsigned short dev);
int logfs_dev_erase_block(struct LogfsDev *d, unsigned int block);
int logfs_dev_find_free(struct LogfsDev *d);
int logfs_dev_free(struct LogfsDev *d, const struct LogfsBlock *b);
int logfs_dev_alloc(struct LogfsDev *d, const struct LogfsBlock *b);
int logfs_dev_move(struct LogfsDev *d, unsigned int from, unsigned int blocks);
int logfs_dev_set_size(struct LogfsDev *d, const struct FlashDevSize *size);
int logfs_dev_read_header(struct LogfsDev *d, struct LogfsBlock *b);
int logfs_dev_io_block(struct LogfsDev *d, unsigned int *sector, unsigned char **buf, unsigned short *count,
                       int reading);
int logfs_dev_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading);
int logfs_dev_get_block_state(struct LogfsDev *d, unsigned int block, unsigned short *number);
int logfs_dev_scan(struct LogfsDev *d);
int logfs_dev_ioctl(unsigned short dev, int cmd, void *arg);
int logfs_dev_close(unsigned short dev);
int logfs_dev_open(unsigned short dev, const char *name, const void *params);

#endif /* LOGFS_DEV_H */
