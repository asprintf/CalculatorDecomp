/* CFLAGS: -Os -fstack-protector */
/* A part of a NAND partition as a device for LOGFS, see logfs_dev.h. */

#include "logfs_dev.h"
#include "libc.h"
#include "nucleus.h"
#include "pool_table.h"
#include "str_funcs.h"

static struct FileDevDriver g_logfs_dev_driver = {
    logfs_dev_open, logfs_dev_close, logfs_dev_io, logfs_dev_ioctl, logfs_dev_check
};

int logfs_dev_remove(const char *name)
{
    return NU_Remove_File_Device(name);
}

int logfs_dev_create(const char *name, unsigned short dev, const struct FlashDevPart *part)
{
    struct LogfsDev d;

    memset(&d, 0, sizeof(d));
    memcpy(&d.part, part, sizeof(d.part));
    d.dev = dev;
    return NU_Create_File_Device(name, &g_logfs_dev_driver, &d);
}

int logfs_dev_check(unsigned int dev)
{
    struct LogfsDev *d;
    int ret = file_dev_get_data(dev, &d, 0);

    if (ret)
        return ret;
    return d ? 0 : FS_ERR_NOT_OPEN;
}

int logfs_dev_erase_block(struct LogfsDev *d, unsigned int block)
{
    struct FlashDevPart part;
    int ret;

    part.first_block = block;
    part.blocks = 1;
    ret = file_dev_ioctl(d->dev, FILE_DEV_ERASE, &part);
    if (ret == 0)
        d->state[block] = BLOCK_FREE;
    return ret;
}

/* returns a free block of the flash. Dirty blocks should be used if there is none, but the check for that is wrong: it only
   works if the last block that is looked at is free. */
int logfs_dev_find_free(struct LogfsDev *d)
{
    unsigned short left = d->part.blocks;
    unsigned short block, next;
    unsigned int dirty = BLOCK_BUSY;
    int ret = FS_ERR_NO_SPACE;

    while (left--) {
        block = d->next;
        next = block + 1;
        if (d->state[block] == BLOCK_FREE) {
            ret = block;
            break;
        }
        if (d->state[block] == BLOCK_DIRTY)
            dirty = block;
        d->next = next;
        if (next >= d->part.first_block + d->part.blocks)
            d->next = d->part.first_block;
    }
    if (left == 0 && dirty != BLOCK_BUSY) {
        if (logfs_dev_erase_block(d, dirty) == 0)
            ret = dirty;
    } else if (left) {
        d->next++;
        if (d->next >= d->part.first_block + d->part.blocks)
            d->next = d->part.first_block;
    }
    return ret;
}

int logfs_dev_free(struct LogfsDev *d, const struct LogfsBlock *b)
{
    unsigned int block;

    if (b->block >= d->part.blocks || d->flash_block[b->block] == BLOCK_FREE)
        return FS_ERR_NO_SPACE;
    block = d->flash_block[b->block];
    d->flash_block[b->block] = BLOCK_FREE;
    d->state[block] = BLOCK_DIRTY;
    return logfs_dev_erase_block(d, block);
}

/* find a block in the flash for block b->block of LOGFS and write its header. */
int logfs_dev_alloc(struct LogfsDev *d, const struct LogfsBlock *b)
{
    struct LogfsHeader *header = (struct LogfsHeader *)d->buffer;
    int block, ret;

    if (b->block >= d->part.blocks || d->flash_block[b->block] != BLOCK_FREE)
        return FS_ERR_NO_SPACE;
    block = logfs_dev_find_free(d);
    if (block == FS_ERR_NO_SPACE)
        return FS_ERR_NO_SPACE;
    d->state[block] = BLOCK_BUSY;
    memset(d->buffer, 0xFF, d->part.page_size);
    header->block = b->block;
    strncpy(header->magic, LOGFS_MAGIC, sizeof(header->magic));
    memcpy(&header->info, &b->info, sizeof(header->info));
    ret = file_dev_io(d->dev, block * d->part.block_pages, d->buffer, 1, 0);
    if (ret == 0) {
        d->flash_block[b->block] = block;
        d->state[block] = b->block;
    } else {
        d->state[block] = BLOCK_DIRTY;
    }
    return ret;
}

/* copy a block of the flash to a free one. It gets a new number if it has one that is not below `blocks`. */
int logfs_dev_move(struct LogfsDev *d, unsigned int from, unsigned int blocks)
{
    unsigned int number = d->state[from];
    unsigned int new_number, page;
    struct LogfsHeader *header;
    int to;
    int ret = 0;

    if (number <= 255) {
        to = logfs_dev_find_free(d);
        if (to == FS_ERR_NO_SPACE) {
            ret = to;
        } else {
            ret = file_dev_io(d->dev, from * d->part.block_pages, d->buffer, 1, 1);
            if (ret == 0) {
                new_number = number;
                if (number >= blocks) {
                    header = (struct LogfsHeader *)d->buffer;
                    for (page = 0; page < blocks; page++) {
                        new_number = page;
                        if (d->flash_block[new_number] == BLOCK_FREE) {
                            d->flash_block[number] = BLOCK_FREE;
                            break;
                        }
                    }
                    if (page >= blocks)
                        ret = FS_ERR_NO_SPACE;
                    header->block = new_number;
                }
                if (ret == 0) {
                    ret = file_dev_io(d->dev, to * d->part.block_pages, d->buffer, 1, 0);
                    if (ret == 0) {
                        for (page = 1; page < d->part.block_pages; page++) {
                            ret = file_dev_io(d->dev, from * d->part.block_pages + page, d->buffer, 1, 1);
                            if (ret == 0) {
                                ret = file_dev_io(d->dev, to * d->part.block_pages + page, d->buffer, 1, 0);
                                if (ret)
                                    break;
                            }
                        }
                        if (ret == 0) {
                            d->state[from] = BLOCK_DIRTY;
                            d->flash_block[new_number] = to;
                            d->state[to] = new_number;
                            ret = logfs_dev_erase_block(d, from);
                            d->state[from] = BLOCK_OUTSIDE;
                        }
                    }
                }
            }
        }
    }
    return ret;
}

/* Data can get lost here: d->next may still be before the new first block, so a block can be moved to there, and blocks after
   the new end are not moved if their number is below size->blocks. */
int logfs_dev_set_size(struct LogfsDev *d, const struct FlashDevSize *size)
{
    unsigned int old_first = d->part.first_block;
    unsigned int old_blocks;
    unsigned int i;
    int ret = FS_ERR_NO_SPACE;

    d->part.first_block = size->first_block;
    old_blocks = d->part.blocks;
    d->part.blocks = size->blocks;
    if (old_blocks > size->blocks) {
        for (i = size->blocks; i < old_blocks; i++) {
            ret = logfs_dev_move(d, d->flash_block[i], size->blocks);
            if (ret)
                break;
        }
    }
    if (old_first < size->first_block) {
        for (i = old_first; i < size->first_block; i++) {
            ret = logfs_dev_move(d, i, size->blocks);
            if (ret)
                break;
        }
    } else {
        for (i = size->first_block; i < old_first; i++) {
            d->state[i] = BLOCK_DIRTY;
            logfs_dev_erase_block(d, i);
        }
        ret = 0;
    }
    return ret;
}

int logfs_dev_read_header(struct LogfsDev *d, struct LogfsBlock *b)
{
    struct LogfsHeader *header = (struct LogfsHeader *)d->buffer;
    int ret;

    if (b->block >= d->part.blocks)
        return FS_ERR_NO_SPACE;
    b->flash_block = d->flash_block[b->block];
    b->state = d->state[d->flash_block[b->block]];
    if (d->flash_block[b->block] > 255)
        return FS_ERR_NO_SPACE;
    ret = file_dev_io(d->dev, d->flash_block[b->block] * d->part.block_pages, d->buffer, 1, 1);
    if (ret == 0)
        memcpy(&b->info, &header->info, sizeof(b->info));
    return ret;
}

/* read or write pages of one block and move on. The start inside of the block is not taken into account for the number of
   pages, so a transfer must not go past the end of a block. */
int logfs_dev_io_block(struct LogfsDev *d, unsigned int *sector, unsigned char **buf, unsigned short *count,
                       int reading)
{
    unsigned int pages = d->part.block_pages - 1;
    unsigned short n = *count;
    unsigned int block = d->flash_block[*sector / pages];
    int ret;

    if (block == BLOCK_FREE)
        return FS_ERR_PARAM;
    n = n < pages ? n : pages;
    ret = file_dev_io(d->dev, block * d->part.block_pages + *sector % pages + 1, *buf, n, reading);
    *count -= n;
    *sector += n;
    *buf += n * d->part.page_size;
    return ret;
}

int logfs_dev_io(unsigned int dev, unsigned int sector, void *buf, unsigned short count, int reading)
{
    struct LogfsDev *d;
    int ret = file_dev_get_data(dev, &d, 0);

    if (ret || !d)
        return ret;
    if (sector + count > d->part.blocks * (d->part.block_pages - 1))
        return FS_ERR_PARAM;
    while (ret == 0 && count)
        ret = logfs_dev_io_block(d, &sector, (unsigned char **)&buf, &count, reading);
    return ret;
}

/* number: what LOGFS calls the block, if it is used. It may be 0. */
int logfs_dev_get_block_state(struct LogfsDev *d, unsigned int block, unsigned short *number)
{
    struct LogfsHeader *header = (struct LogfsHeader *)d->buffer;

    if (file_dev_io(d->dev, block * d->part.block_pages, header, 1, 1) == 0) {
        if (header->block <= 255) {
            if (strcmp(header->magic, LOGFS_MAGIC) == 0) {
                if (number)
                    *number = header->block;
                return BLOCK_USED;
            }
        } else {
            return header->block != 0xFFFFFFFF ? BLOCK_DIRTY : BLOCK_FREE;
        }
    }
    return BLOCK_BAD;
}

int logfs_dev_scan(struct LogfsDev *d)
{
    unsigned short block = d->part.first_block;
    unsigned short number, i;

    d->next = block;
    for (i = 0; i < LOGFS_DEV_BLOCKS; i++)
        d->flash_block[i] = BLOCK_FREE;
    for (i = 0; i < LOGFS_DEV_BLOCKS; i++)
        d->state[i] = BLOCK_OUTSIDE;
    for (; block < d->part.first_block + d->part.blocks; block++) {
        switch (logfs_dev_get_block_state(d, block, &number)) {
        case BLOCK_USED:
            d->state[block] = number;
            d->flash_block[number] = block;
            d->next = block + 1;
            break;
        case BLOCK_DIRTY:
        case BLOCK_BUSY:
            d->state[block] = BLOCK_DIRTY;
            logfs_dev_erase_block(d, block);
            break;
        case BLOCK_FREE:
            d->state[block] = BLOCK_FREE;
            break;
        case BLOCK_OUTSIDE:
            break;
        case BLOCK_BAD:
            d->state[block] = BLOCK_DIRTY;
            logfs_dev_erase_block(d, block);
            break;
        }
    }
    if (d->next >= d->part.first_block + d->part.blocks)
        d->next = d->part.first_block;
    return 0;
}

int logfs_dev_ioctl(unsigned int dev, int cmd, void *arg)
{
    struct LogfsDev *d;
    struct LogfsMount *mount;
    struct FileDevInfo *info = arg;
    struct FlashDevPart part;
    int ret;

    if (mount_get_data(dev, &mount) != 0)
        mount = 0;
    ret = file_dev_get_data(dev, &d, 0);
    if (ret == 0) {
        if (!d) {
            ret = FS_ERR_NOT_OPEN;
        } else {
            switch (cmd) {
            case FILE_DEV_GET_INFO:
                info->sector_size = d->part.page_size;
                info->block_sectors = d->part.block_pages - 1;
                info->sectors = d->part.blocks * info->block_sectors;
                break;
            case FILE_DEV_ALLOC_BLOCK:
                ret = logfs_dev_alloc(d, arg);
                break;
            case FILE_DEV_FREE_BLOCK:
                ret = logfs_dev_free(d, arg);
                break;
            case FILE_DEV_ERASE:
                if (mount) {
                    ret = FS_ERR_IN_USE;
                } else {
                    memcpy(&part, &d->part, sizeof(part));
                    ret = file_dev_ioctl(d->dev, FILE_DEV_ERASE, &part);
                    if (ret == 0)
                        logfs_dev_scan(d);
                }
                break;
            case FILE_DEV_SET_SIZE:
                if (mount)
                    ret = FS_ERR_IN_USE;
                else
                    ret = logfs_dev_set_size(d, arg);
                break;
            case FILE_DEV_READ_HEADER:
                ret = logfs_dev_read_header(d, arg);
                break;
            default:
                ret = FS_ERR_IO_COMMAND;
                break;
            }
        }
    }
    return ret;
}

int logfs_dev_close(unsigned int dev)
{
    struct LogfsDev *d;
    int ret = file_dev_get_data(dev, &d, 0);

    if (ret == 0 && d) {
        if (d->buffer)
            DMC_Deallocate_Memory(d->buffer);
        ret = DMC_Deallocate_Memory(d);
    }
    return ret;
}

int logfs_dev_open(unsigned int dev, const char *name, const void *params)
{
    const struct LogfsDev *from = params;
    void *pool = pool_table_get(35, 0);
    struct FileDevInfo info;
    struct LogfsDev *d;
    int ret;

    ret = file_dev_get_data(dev, &d, 0);
    if (ret)
        return ret;
    if (d)
        return FS_ERR_IN_USE;
    ret = DMC_Allocate_Memory(pool, (void **)&d, sizeof(*d), 0);
    if (ret)
        return ret;
    memcpy(d, from, sizeof(*d));
    file_dev_ioctl(from->dev, FILE_DEV_GET_INFO, &info);
    d->part.page_size = info.sector_size;
    d->part.block_pages = info.block_sectors;
    ret = DMC_Allocate_Memory(pool, (void **)&d->buffer, d->part.page_size, 0);
    if (ret == 0) {
        ret = logfs_dev_scan(d);
        file_dev_set_data(dev, d, 0);
    } else {
        DMC_Deallocate_Memory(d);
    }
    return ret;
}
