#ifndef ZIP_DISK_H
#define ZIP_DISK_H

/* Device whose contents are a zip, in a file or in memory. ZIPFS can be mounted on it. */

#define ZIP_DISK_SECTOR 2048

/* In front of the zip on a device with ZIPFS. */
struct ZipDiskHeader {
    unsigned int size;              /* +0x00: with this header */
    char name[16];                  /* +0x04 */
};

enum { ZIP_IN_FILE, ZIP_IN_MEMORY };

struct ZipDisk {
    unsigned char where;            /* +0x000 */
    const unsigned char *memory;    /* +0x004 */
    char path[256];                 /* +0x008 */
    struct File *file;              /* +0x108 */
    unsigned int sectors;           /* +0x10C */
    struct ZipDiskHeader header;    /* +0x110 */
};

int zip_disk_create(const char *name, unsigned char where, const void *memory, const char *path, unsigned int size);
int zip_disk_remove(const char *name);
int zip_disk_check(unsigned short dev);
int zip_disk_ioctl(unsigned short dev, int cmd, void *arg);
int zip_disk_io(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading);
int zip_disk_close(unsigned short dev);
int zip_disk_open(unsigned short dev, const char *name, const void *params);

#endif /* ZIP_DISK_H */
