/* CFLAGS: -Os -fstack-protector */
/* Drives with ZIPFS and LOGFS. */

#include "drives.h"
#include "file_device.h"
#include "libc.h"
#include "nand_parts.h"
#include "os_data.h"
#include "posix.h"
#include "zip_disk.h"
#include "zipfs.h"

#define OS_DRIVE "E"
#define LOG_DRIVE "L"

/* names of devices */
#define DEV_NAME_LEN 6
#define ZIP_DEV "zrm%02d"
#define ZIP_FILE_DEV "zfl%02d"
#define FLASH_DEV "%3s%02d"
#define OS_FLASH "osl"

enum { OS_FLASH_PART = 11, OS_DEV = 4, LOG_DEV = 11 };

void log_drive_unmount(void)
{
    NU_Unmount_File_System(LOG_DRIVE);
}

void os_drive_unmount(void)
{
    NU_Unmount_File_System(OS_DRIVE);
}

void zip_drive_unmount(const char *drive)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), ZIP_DEV, *drive - 'A');
    NU_Unmount_File_System(drive);
    zip_disk_remove(dev);
}

void zip_file_drive_unmount(const char *drive)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), ZIP_FILE_DEV, *drive - 'A');
    NU_Unmount_File_System(drive);
    zip_disk_remove(dev);
}

int zip_drive_mount(const char *drive, const char *label, const void *zip, unsigned int len)
{
    char dev[DEV_NAME_LEN];
    int created = 0;

    snprintf_wrapper(dev, sizeof(dev), ZIP_DEV, *drive - 'A');
    if (zip_disk_create(dev, ZIP_IN_MEMORY, zip, label, len) == 0) {
        created = 1;
        if (NU_Mount_File_System("ZIPFS", drive, dev, 0) == 0)
            return 1;
    }
    if (created)
        zip_disk_remove(dev);
    return 0;
}

int log_drive_mount(void)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, LOG_DEV);
    return NU_Mount_File_System("LOGFS", LOG_DRIVE, dev, 0) == 0;
}

int os_drive_mount(void)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, OS_DEV);
    return NU_Mount_File_System("ZIPFS", OS_DRIVE, dev, 0) == 0;
}

int zip_file_drive_mount(const char *drive, const char *path)
{
    struct stat st;
    struct FileDevInfo info;
    char name[DEV_NAME_LEN];
    unsigned short dev;
    int created = 0;

    if (stat(path, &st) == 0) {
        snprintf_wrapper(name, sizeof(name), ZIP_FILE_DEV, *drive - 'A');
        if (zip_disk_create(name, ZIP_IN_FILE, 0, path, st.st_size) == 0) {
            created = 1;
            if (FILE_Dev_Find(name, &dev) == 0 && FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info) == 0
                && NU_Mount_File_System("ZIPFS", drive, name, 0) == 0)
                return 1;
        }
    }
    if (created)
        zip_disk_remove(name);
    return 0;
}

unsigned int os_drive_blocks_for_zip(const char *path)
{
    struct stat st;
    struct FileDevInfo info;
    char name[DEV_NAME_LEN];
    unsigned short dev;

    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, OS_DEV);
    if (stat(path, &st) != 0 || FILE_Dev_Find(name, &dev) != 0 || FILE_Dev_Ioctl(dev, FILE_DEV_GET_INFO, &info) != 0)
        return 0;
    return (st.st_size + sizeof(struct ZipDiskHeader)) / (info.block_sectors * info.sector_size) + 1;
}

void flash_drive_unmount(const char *drive, const char *dev_name)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, dev_name, *drive - 'A');
    NU_Unmount_File_System(drive);
    nand_part_dev_remove(dev);
    nand_dev_remove(dev_name);
}

int log_drive_format(void)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, LOG_DEV);
    return NU_Format("LOGFS", dev, 0) == 0;
}

int os_drive_format_memory(const void *zip, unsigned int size)
{
    char dev[DEV_NAME_LEN];
    struct ZipfsFormat format;

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, OS_DEV);
    format.where = ZIP_IN_MEMORY;
    format.size = size;
    format.memory = zip;
    strncpy(format.name, "memory.zip", sizeof(format.name));
    return NU_Format("ZIPFS", dev, &format) == 0;
}

int os_drive_format_file(const char *path)
{
    struct stat st;
    char dev[DEV_NAME_LEN];
    struct ZipfsFormat format;
    struct File *file;
    int ok = 0;

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, OS_DEV);
    file = fopen(path, "rb");
    if (file && stat(path, &st) == 0) {
        format.where = ZIP_IN_FILE;
        format.size = st.st_size;
        format.memory = 0;
        format.file = file;
        strncpy(format.name, path, sizeof(format.name));
        if (NU_Format("ZIPFS", dev, &format) != 0)
            ok = 0;
        else
            ok = 1;
    }
    if (file)
        fclose(file);
    return ok;
}

int flash_drive_create_devices(const char *name, int nand_part, const struct FlashDevPart *part)
{
    char whole[4];
    unsigned short dev;
    int ret;

    memset(whole, 0, sizeof(whole));
    memcpy(whole, name, 3);
    ret = nand_dev_create(whole, nand_part);
    if (ret == 0) {
        ret = FILE_Dev_Find(whole, &dev);
        if (ret == 0)
            ret = nand_part_dev_create(name, dev, part);
    }
    return ret;
}

void flash_drive_erase(const char *drive, const char *dev_name, const char *label, int nand_part, unsigned int blocks)
{
    char name[DEV_NAME_LEN];
    unsigned short dev;
    struct FlashDevPart part;

    snprintf_wrapper(name, sizeof(name), FLASH_DEV, dev_name, *drive - 'A');
    part.first_block = 0;
    part.blocks = blocks;
    strncpy(part.label, label, sizeof(part.label));
    if (flash_drive_create_devices(name, nand_part, &part) == 0) {
        if (FILE_Dev_Find(name, &dev) == 0)
            FILE_Dev_Ioctl(dev, FILE_DEV_ERASE, &part);
        nand_part_dev_remove(name);
        nand_dev_remove(dev_name);
    }
}

int flash_drive_format_memory(const char *drive, const char *dev_name, const char *label, int nand_part,
                              unsigned int blocks, const void *zip, unsigned int size)
{
    char dev[DEV_NAME_LEN];
    struct ZipfsFormat format;
    struct FlashDevPart part;
    int ok = 0;

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, dev_name, *drive - 'A');
    part.first_block = 0;
    part.blocks = blocks;
    strncpy(part.label, label, sizeof(part.label));
    if (flash_drive_create_devices(dev, nand_part, &part) == 0) {
        format.where = ZIP_IN_MEMORY;
        format.size = size;
        format.memory = zip;
        strncpy(format.name, "memory.zip", sizeof(format.name));
        ok = NU_Format("ZIPFS", dev, &format) == 0;
        nand_part_dev_remove(dev);
        nand_dev_remove(dev_name);
    }
    return ok;
}

int flash_drive_format_file(const char *drive, const char *dev_name, const char *label, int nand_part,
                            unsigned int blocks, const char *path)
{
    struct stat st;
    char dev[DEV_NAME_LEN];
    struct ZipfsFormat format;
    struct FlashDevPart part;
    struct File *file;
    int ok = 0;
    int ret = -36;

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, dev_name, *drive - 'A');
    file = fopen(path, "rb");
    if (file && stat(path, &st) == 0) {
        part.first_block = 0;
        part.blocks = blocks;
        strncpy(part.label, label, sizeof(part.label));
        ret = flash_drive_create_devices(dev, nand_part, &part);
        if (ret == 0) {
            format.where = ZIP_IN_FILE;
            format.size = st.st_size;
            format.memory = 0;
            format.file = file;
            strncpy(format.name, path, sizeof(format.name));
            if (NU_Format("ZIPFS", dev, &format) != 0)
                ok = 0;
            else
                ok = 1;
        }
    }
    if (file)
        fclose(file);
    if (ret == 0) {
        nand_part_dev_remove(dev);
        nand_dev_remove(dev_name);
    }
    return ok;
}

int flash_drive_mount(const char *drive, const char *dev_name, const char *label, int nand_part, unsigned int blocks)
{
    char dev[DEV_NAME_LEN];
    struct FlashDevPart part;
    int created = 0;

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, dev_name, *drive - 'A');
    part.first_block = 0;
    part.blocks = blocks;
    strncpy(part.label, label, sizeof(part.label));
    if (flash_drive_create_devices(dev, nand_part, &part) == 0) {
        created = 1;
        if (NU_Mount_File_System("ZIPFS", drive, dev, 0) == 0)
            return 1;
    }
    if (created) {
        nand_part_dev_remove(dev);
        nand_dev_remove(dev_name);
    }
    return 0;
}

unsigned int log_drive_get_free(void)
{
    unsigned char cluster_sectors;
    unsigned short sector_size;
    unsigned int free_clusters, clusters;
    char path[] = LOG_DRIVE ":/";
    unsigned int ret = 0;

    if (log_drive_mount() && NU_FreeSpace(path, &cluster_sectors, &sector_size, &free_clusters, &clusters) == 0)
        ret = free_clusters;
    log_drive_unmount();
    return ret;
}

int os_drive_erase(void)
{
    char name[DEV_NAME_LEN];
    unsigned short dev;
    struct FlashDevPart part;
    int ret;

    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, OS_DEV);
    ret = FILE_Dev_Find(name, &dev);
    if (ret == 0) {
        part.first_block = 0;
        part.blocks = os_data_cmd_get_os_fs_blocks();
        strncpy(part.label, "OS", sizeof(part.label));
        ret = FILE_Dev_Ioctl(dev, FILE_DEV_ERASE, &part);
    }
    return ret;
}

int os_drive_set_blocks(unsigned int blocks)
{
    char name[DEV_NAME_LEN];
    unsigned short dev;
    struct FlashDevSize size;
    int ret;

    if (blocks >= nand_part_cmd_get_blocks(OS_FLASH_PART))
        return -6;
    ret = os_data_cmd_set_os_fs_blocks(blocks);
    if (ret != 0)
        return ret;
    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, LOG_DEV);
    ret = FILE_Dev_Find(name, &dev);
    if (ret != 0)
        return ret;
    size.first_block = os_data_cmd_get_os_fs_blocks();
    size.blocks = nand_part_cmd_get_blocks(OS_FLASH_PART) - size.first_block;
    ret = FILE_Dev_Ioctl(dev, FILE_DEV_SET_SIZE, &size);
    if (ret != 0)
        return ret;
    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, OS_DEV);
    ret = FILE_Dev_Find(name, &dev);
    if (ret != 0)
        return ret;
    size.first_block = 0;
    size.blocks = os_data_cmd_get_os_fs_blocks();
    return FILE_Dev_Ioctl(dev, FILE_DEV_SET_SIZE, &size);
}

void os_flash_remove_devices(void)
{
    char dev[DEV_NAME_LEN];

    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, LOG_DEV);
    logfs_dev_remove(dev);
    snprintf_wrapper(dev, sizeof(dev), FLASH_DEV, OS_FLASH, OS_DEV);
    nand_part_dev_remove(dev);
    nand_dev_remove(OS_FLASH);
}

int os_flash_create_devices(void)
{
    char name[DEV_NAME_LEN];
    unsigned short dev;
    struct FlashDevPart part;
    int ret;

    ret = nand_dev_create(OS_FLASH, OS_FLASH_PART);
    if (ret != 0)
        return ret;
    ret = FILE_Dev_Find(OS_FLASH, &dev);
    if (ret != 0)
        return ret;
    part.first_block = 0;
    part.blocks = os_data_cmd_get_os_fs_blocks();
    strncpy(part.label, "OS", sizeof(part.label));
    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, OS_DEV);
    ret = nand_part_dev_create(name, dev, &part);
    if (ret != 0)
        return ret;
    part.first_block = os_data_cmd_get_os_fs_blocks();
    part.blocks = nand_part_cmd_get_blocks(OS_FLASH_PART) - os_data_cmd_get_os_fs_blocks();
    strncpy(part.label, "LOG", sizeof(part.label));
    snprintf_wrapper(name, sizeof(name), FLASH_DEV, OS_FLASH, LOG_DEV);
    return logfs_dev_create(name, dev, &part);
}
