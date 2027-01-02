#ifndef NAND_PART_DEV_H
#define NAND_PART_DEV_H

/* A part of a NAND partition as a device. */

#include "file_device.h"
#include "flash_dev.h"

struct NandPartDev {
    struct FlashDevPart part;       /* +0x00 */
    unsigned short dev;             /* +0x20: the device that it is a part of */
};

int nand_part_dev_check(unsigned int dev);
int nand_part_dev_ioctl(unsigned int dev, int cmd, void *arg);
int nand_part_dev_io(unsigned int dev, unsigned int sector, void *buf, unsigned short count, int reading);
int nand_part_dev_close(unsigned int dev);
int nand_part_dev_open(unsigned int dev, const char *name, const void *params);

#endif /* NAND_PART_DEV_H */
