/* CFLAGS: -Os -fstack-protector */
/* A whole NAND partition as a device. */

#include "nand_dev.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_parts.h"
#include "nucleus.h"
#include "pool_table.h"

static struct FileDevDriver g_nand_dev_driver = {
    nand_dev_open, nand_dev_close, nand_dev_io, nand_dev_ioctl, nand_dev_check
};

int nand_dev_remove(const char *name)
{
    return NU_Remove_File_Device(name);
}

int nand_dev_create(const char *name, int nand_part)
{
    unsigned char part = nand_part;

    return NU_Create_File_Device(name, &g_nand_dev_driver, &part);
}

int nand_dev_check(unsigned short dev)
{
    struct NandDev *d;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret || !d)
        return NUF_NOT_OPENED;
    return ret;
}

int nand_dev_ioctl(unsigned short dev, int cmd, void *arg)
{
    struct NandDev *d;
    struct FileDevInfo *info = arg;
    const struct FlashDevSize *part = arg;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret == 0 && d) {
        switch (cmd) {
        case FILE_DEV_GET_INFO:
            info->sectors = d->pages;
            info->sector_size = nand_get_page_size();
            info->block_sectors = nand_get_pages_per_block();
            return ret;
        case FILE_DEV_ERASE:
            nand_erase_good_blocks(d->start + d->good[part->first_block] * nand_get_block_size(), part->blocks);
            return ret;
        }
    }
    return FS_ERR_IO_COMMAND;
}

int nand_dev_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading)
{
    unsigned int block_pages = nand_get_pages_per_block();
    unsigned int pages = nand_get_pages_per_block();
    unsigned int page_size = nand_get_page_size();
    struct NandDev *d;
    unsigned int addr, len;
    unsigned int block;
    int ret;

    ret = FILE_Dev_Get_Data(dev, &d, 0);
    if (ret)
        return ret;
    if (sector + count > d->pages)
        return NUF_BADPARM;
    len = count * page_size;
    block = d->good[sector / block_pages];
    addr = d->start + block * nand_get_block_size() + sector % pages * nand_get_page_size();
    if (reading)
        ret = nand_read_skip_bad(buf, len, addr, 0, 0, 0) ? 0 : -1;
    else
        ret = nand_write_skip_bad(buf, len, addr) ? 0 : -1;
    return ret;
}

int nand_dev_close(unsigned short dev)
{
    struct NandDev *d;
    int ret = FILE_Dev_Get_Data(dev, &d, 0);

    if (ret == 0 && d)
        ret = DMC_Deallocate_Memory(d);
    return ret;
}

void nand_dev_find_good_blocks(struct NandDev *d)
{
    unsigned int blocks = nand_part_cmd_get_blocks(d->nand_part);
    unsigned short block, good = 0;

    d->start = nand_part_cmd_get_start(d->nand_part);
    d->pages = blocks * nand_get_pages_per_block();
    for (block = 0; good < blocks; block++) {
        if (!nand_raw_is_bad_block(d->start + block * nand_get_block_size()))
            d->good[good++] = block;
    }
}

int nand_dev_open(unsigned short dev, const char *name, const void *params)
{
    void *pool = pool_table_get(35, 0);
    struct NandDev *d;
    int ret;

    ret = FILE_Dev_Get_Data(dev, &d, 0);
    if (ret)
        return ret;
    if (d)
        return FS_ERR_IN_USE;
    ret = DMC_Allocate_Memory(pool, (void **)&d, sizeof(*d), 0);
    if (ret)
        return ret;
    memset(d, 0, sizeof(*d));
    d->nand_part = *(const unsigned char *)params;
    nand_dev_find_good_blocks(d);
    FILE_Dev_Set_Data(dev, d, 0);
    return ret;
}
