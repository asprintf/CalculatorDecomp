/* CFLAGS: -Os -fstack-protector */
/* A part of a NAND partition as a device. */

#include "nand_part_dev.h"
#include "libc.h"
#include "nucleus.h"
#include "pool_table.h"

static struct FileDevDriver g_nand_part_dev_driver = {
    nand_part_dev_open, nand_part_dev_close, nand_part_dev_io, nand_part_dev_ioctl, nand_part_dev_check
};

int nand_part_dev_remove(const char *name)
{
    return NU_Remove_File_Device(name);
}

int nand_part_dev_create(const char *name, unsigned short dev, const struct FlashDevPart *part)
{
    struct NandPartDev d;

    memcpy(&d.part, part, sizeof(d.part));
    d.dev = dev;
    return NU_Create_File_Device(name, &g_nand_part_dev_driver, &d);
}

int nand_part_dev_check(unsigned short dev)
{
    struct NandPartDev *d;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret)
        return ret;
    return d ? 0 : NUF_NOT_OPENED;
}

int nand_part_dev_ioctl(unsigned short dev, int cmd, void *arg)
{
    struct NandPartDev *d;
    struct FileDevInfo *info = arg;
    const struct FlashDevSize *size = arg;
    struct FlashDevPart part;
    int ret;

    ret = FILE_Dev_Get_Data(dev, &d, 0);
    if (ret)
        return ret;
    if (!d)
        return NUF_NOT_OPENED;
    switch (cmd) {
    case FILE_DEV_GET_INFO:
        ret = FILE_Dev_Ioctl(d->dev, FILE_DEV_GET_INFO, arg);
        info->sectors = d->part.blocks * d->part.block_pages;
        break;
    case FILE_DEV_ERASE:
        memcpy(&part, &d->part, sizeof(part));
        ret = FILE_Dev_Ioctl(d->dev, FILE_DEV_ERASE, &part);
        break;
    case FILE_DEV_SET_SIZE:
        d->part.first_block = size->first_block;
        d->part.blocks = size->blocks;
        break;
    case FILE_DEV_SET_PART:
        memcpy(&d->part, arg, sizeof(d->part));
        break;
    default:
        ret = FS_ERR_IO_COMMAND;
        break;
    }
    return ret;
}

/* Sectors count from the start of the whole partition: first_block is only used for the limit. */
int nand_part_dev_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading)
{
    struct NandPartDev *d;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret || !d)
        return ret;
    if (sector + count > (d->part.first_block + d->part.blocks) * d->part.block_pages)
        return NUF_BADPARM;
    return FILE_Dev_IO(d->dev, sector, buf, count, reading);
}

int nand_part_dev_close(unsigned short dev)
{
    struct NandPartDev *d;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret == 0 && d)
        ret = DMC_Deallocate_Memory(d);
    return ret;
}

int nand_part_dev_open(unsigned short dev, const char *name, const void *params)
{
    void *pool = pool_table_get(35, 0);
    struct FileDevInfo info;
    struct NandPartDev *d;
    int ret;

    ret = FILE_Dev_Get_Data(dev, &d, 0);
    if (ret || d)
        return ret;
    ret = DMC_Allocate_Memory(pool, (void **)&d, sizeof(*d), 0);
    if (ret)
        return ret;
    memcpy(d, params, sizeof(*d));
    FILE_Dev_Ioctl(d->dev, FILE_DEV_GET_INFO, &info);
    d->part.page_size = info.sector_size;
    d->part.block_pages = info.block_sectors;
    FILE_Dev_Set_Data(dev, d, 0);
    return ret;
}
