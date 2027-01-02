#ifndef FLASH_DEV_H
#define FLASH_DEV_H

/* NAND partitions as Nucleus FILE devices. A partition can be split: each part is a device on top of the one for the
   whole partition. */

struct FlashDevPart {
    unsigned int first_block;       /* +0x00 */
    unsigned int blocks;            /* +0x04 */
    unsigned int block_pages;       /* +0x08: this and the page size are filled in when the device is opened */
    unsigned int page_size;         /* +0x0C */
    char label[16];                 /* +0x10 */
};

/* For FILE_DEV_SET_SIZE. */
struct FlashDevSize {
    unsigned int first_block;       /* +0x00 */
    unsigned int blocks;            /* +0x04 */
};

int nand_dev_create(const char *name, int nand_part);
int nand_dev_remove(const char *name);

/* dev: the device that it is a part of */
int nand_part_dev_create(const char *name, unsigned short dev, const struct FlashDevPart *part);
int nand_part_dev_remove(const char *name);

/* the same, for LOGFS */
int logfs_dev_create(const char *name, unsigned short dev, const struct FlashDevPart *part);
int logfs_dev_remove(const char *name);

#endif /* FLASH_DEV_H */
