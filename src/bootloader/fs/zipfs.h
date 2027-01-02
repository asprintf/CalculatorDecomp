#ifndef ZIPFS_H
#define ZIPFS_H

/* ZIPFS: a zip on a device as a read-only file system. */

#include "file_device.h"
#include "open_files.h"
#include "zip.h"
#include "zip_disk.h"

/* What to put on a device. */
struct ZipfsFormat {
    unsigned char where;            /* +0x00: ZIP_IN_FILE or ZIP_IN_MEMORY */
    unsigned int size;              /* +0x04 */
    char name[16];                  /* +0x08 */
    const unsigned char *memory;    /* +0x18 */
    struct File *file;              /* +0x1C */
};

/* A device with ZIPFS that is in use. */
struct ZipfsMount {
    int mounted;                    /* +0x00 */
    unsigned short dev;             /* +0x04 */
    struct ZipDiskHeader header;    /* +0x08 */
    struct Zip *zip;                /* +0x1C */
    unsigned int sector_size;       /* +0x20 */
    unsigned char *buffer;          /* +0x24: for a sector of which only a part is needed */
};

/* A search of a folder. */
struct ZipfsSearch {
    struct ZipCursor cursor;        /* +0x000 */
    char dir[256];                  /* +0x008: folder that is searched */
    char pattern[256];              /* +0x108 */
    char name[256];                 /* +0x208: of the current entry */
    char entry_dir[256];            /* +0x308: folder of the current entry */
};

unsigned int zipfs_round_down(const struct ZipfsMount *mount, unsigned int pos);
unsigned int zipfs_seek_raw(struct OpenFile *f, int offset, int whence);
int zipfs_unregister(void);
int zipfs_register(void);
void zipfs_reclaim(unsigned int dev);
void zipfs_release(unsigned int dev);
int zipfs_freespace(unsigned int dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                    unsigned int *free_clusters, unsigned int *clusters);
int zipfs_get_format_info(unsigned int dev);
int zipfs_rename(const char *path, const char *new_path);
int zipfs_remove_dir(const char *path);
int zipfs_make_dir(const char *path);
int zipfs_flush(int fd);
int zipfs_truncate(int fd);
int zipfs_get_attributes(unsigned char *attributes, const char *path);
int zipfs_set_attributes(void);
int zipfs_utime(void);
int zipfs_delete(const char *path);
unsigned int zipfs_write(int fd, const void *src, unsigned int len);
int zipfs_disk_abort(unsigned int dev);
int zipfs_get_current_dir(unsigned int dev, int unused, char *dst);
int zipfs_free_current_dir(unsigned int dev, char *dir);
int zipfs_find_done(struct DirEntry *entry);
int zipfs_make_current_dir(unsigned int dev, const char *path, char **dir);
int zipfs_format(unsigned int dev, const void *params);
int zipfs_read_zip(void *dst, struct ZipSource *src, unsigned int pos, unsigned int len);
unsigned int zipfs_read_raw(struct OpenFile *f, void *dst, unsigned int len);
int zipfs_find_next(struct DirEntry *entry);
int zipfs_find_first(struct DirEntry *entry, char *pattern);
int zipfs_close(int fd);
int zipfs_seek(int fd, int offset, int whence);
unsigned int zipfs_read(int fd, void *dst, unsigned int len);
int zipfs_open(unsigned int dev, char *path, unsigned int flags);
int zipfs_unmount(unsigned int dev);
int zipfs_mount(unsigned int dev);
int zipfs_init(void);

#endif /* ZIPFS_H */
