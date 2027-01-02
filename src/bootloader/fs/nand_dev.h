#ifndef NAND_DEV_H
#define NAND_DEV_H

/* A whole NAND partition as a device. Its blocks are the good ones of the flash. */

#include "file_device.h"
#include "flash_dev.h"

#define NAND_DEV_BLOCKS 256

struct NandDev {
    unsigned char nand_part;        /* +0x000 */
    unsigned short good[NAND_DEV_BLOCKS];   /* +0x002: numbers of the good blocks */
    unsigned int start;             /* +0x204: address of the partition */
    unsigned int pages;             /* +0x208 */
};

int nand_dev_check(unsigned short dev);
int nand_dev_ioctl(unsigned short dev, int cmd, void *arg);
int nand_dev_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading);
int nand_dev_close(unsigned short dev);
void nand_dev_find_good_blocks(struct NandDev *d);
int nand_dev_open(unsigned short dev, const char *name, const void *params);

#endif /* NAND_DEV_H */
