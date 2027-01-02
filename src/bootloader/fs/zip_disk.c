/* CFLAGS: -Os -fstack-protector */
/* Device whose contents are a zip, in a file or in memory. ZIPFS can be mounted on it. */

#include "zip_disk.h"
#include "file_device.h"
#include "libc.h"
#include "nucleus.h"
#include "pool_table.h"
#include "posix.h"

static struct FileDevDriver g_zip_disk_driver = {
    zip_disk_open, zip_disk_close, zip_disk_io, zip_disk_ioctl, zip_disk_check
};

int zip_disk_remove(const char *name)
{
    return NU_Remove_File_Device(name);
}

int zip_disk_create(const char *name, unsigned char where, const void *memory, const char *path, unsigned int size)
{
    struct ZipDisk disk;

    memset(&disk, 0, sizeof(disk));
    disk.where = where;
    disk.memory = memory;
    strncpy(disk.path, path, sizeof(disk.path));
    disk.header.size = size;
    return NU_Create_File_Device(name, &g_zip_disk_driver, &disk);
}

int zip_disk_check(unsigned short dev)
{
    struct ZipDisk *disk;

    return FILE_Dev_Get_Data(dev, &disk, 0);
}

int zip_disk_ioctl(unsigned short dev, int cmd, void *arg)
{
    struct FileDevInfo *info = arg;
    struct ZipDisk *disk;
    int ret = FILE_Dev_Get_Data(dev, &disk, 0);

    if (ret == 0 && disk) {
        switch (cmd) {
        case FILE_DEV_GET_INFO:
            info->sector_size = ZIP_DISK_SECTOR;
            info->sectors = disk->sectors;
            return ret;
        }
    }
    return FS_ERR_IO_COMMAND;
}

/* the device starts with the header, the zip follows. */
int zip_disk_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading)
{
    struct ZipDisk *disk;
    unsigned char *dst = buf;
    struct ZipDiskHeader *header;
    unsigned int len, pos;
    int ret;

    if (!reading)
        return NUF_BADPARM;
    ret = FILE_Dev_Get_Data(dev, &disk, 0);
    if (ret || !disk)
        return ret;
    header = &disk->header;
    if (sector + count > disk->sectors)
        return NUF_BADPARM;
    len = count * ZIP_DISK_SECTOR;
    len = len < header->size ? len : header->size;
    if (sector == 0) {
        memcpy(dst, header, sizeof(*header));
        dst += sizeof(*header);
        len -= sizeof(*header);
        pos = 0;
    } else {
        pos = sector * ZIP_DISK_SECTOR - sizeof(*header);
    }
    if (len) {
        switch (disk->where) {
        case ZIP_IN_FILE:
            fseek(disk->file, pos, 0);
            fread(dst, 1, len, disk->file);
            break;
        case ZIP_IN_MEMORY:
            memcpy(dst, disk->memory + pos, len);
            break;
        }
    }
    return ret;
}

int zip_disk_close(unsigned short dev)
{
    struct ZipDisk *disk;
    int ret = FILE_Dev_Get_Data(dev, &disk, 0);

    if (ret || !disk)
        return ret;
    if (disk->where == ZIP_IN_FILE)
        fclose(disk->file);
    return DMC_Deallocate_Memory(disk);
}

int zip_disk_open(unsigned short dev, const char *name, const void *params)
{
    void *pool = pool_table_get(35, 0);
    struct ZipDisk *disk = 0;
    struct ZipDiskHeader *header;
    int ret = FILE_Dev_Get_Data(dev, &disk, 0);

    if (ret || disk)
        return ret;
    ret = DMC_Allocate_Memory(pool, (void **)&disk, sizeof(*disk), 0);
    if (ret)
        return ret;
    memcpy(disk, params, sizeof(*disk));
    header = &disk->header;
    header->size += sizeof(*header);
    disk->sectors = header->size / ZIP_DISK_SECTOR + 1;
    if (strlen(disk->path) < sizeof(header->name) - 1)
        strncpy(header->name, disk->path, sizeof(header->name));
    if (disk->where == ZIP_IN_FILE) {
        disk->file = fopen(disk->path, "rb");
        if (!disk->file) {
            ret = NUF_BADFILE;
            DMC_Deallocate_Memory(disk);
            disk = 0;
        }
    }
    FILE_Dev_Set_Data(dev, disk, 0);
    return ret;
}
