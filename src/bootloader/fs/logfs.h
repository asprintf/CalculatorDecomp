#ifndef LOGFS_H
#define LOGFS_H

/* LOGFS: a file system for logs on NAND. The first page of each block says to which file it belongs, so there is no
   directory. A file consists of up to 63 blocks with whole pages, and one more block for the bytes after the last
   whole page: every time these change, they are written to its next page. */

#include "file_device.h"
#include "open_files.h"

#define LOGFS_FILES 64
#define LOGFS_BLOCKS 128
#define LOGFS_PARTIAL 63                    /* part of a file: the block for the bytes after the last whole page */
#define LOGFS_MAGIC "LOGGING"

enum { LOGFS_NO_BLOCK = 255, LOGFS_NO_FILE = 255 };

/* What a block holds. */
struct LogfsInfo {
    unsigned int file;              /* +0x000 */
    unsigned int part;              /* +0x004 */
    unsigned int time;              /* +0x008: when it was written */
    char name[256];                 /* +0x00C */
    unsigned int attributes;        /* +0x10C */
    unsigned char reserved_110[0x6E4];
};

/* The first page of a block in the flash. */
struct LogfsHeader {
    unsigned int block;             /* +0x00: number of the block for the file system */
    char magic[8];                  /* +0x04 */
    struct LogfsInfo info;          /* +0x0C */
};

/* For FILE_DEV_ALLOC_BLOCK, FILE_DEV_FREE_BLOCK and FILE_DEV_READ_HEADER. */
struct LogfsBlock {
    unsigned int block;             /* +0x00 */
    unsigned short state;           /* +0x04 */
    unsigned short flash_block;     /* +0x06 */
    struct LogfsInfo info;          /* +0x08 */
};

struct LogfsFile {
    unsigned int index;             /* +0x000 */
    char name[256];                 /* +0x004 */
    unsigned char blocks[LOGFS_FILES];  /* +0x104: the last one is LOGFS_PARTIAL */
    unsigned short pages;           /* +0x144: whole pages */
    unsigned short partial_page;    /* +0x146: page of the last block with the bytes after the whole pages */
    unsigned int partial_len;       /* +0x148: how many these are */
    unsigned int created;           /* +0x14C */
    unsigned int changed;           /* +0x150 */
    unsigned int size;              /* +0x154 */
    unsigned int attributes;        /* +0x158 */
    int bad;                        /* +0x15C: two blocks claim to be the same part */
};

/* A device with LOGFS that is in use. */
struct LogfsMount {
    int mounted;                    /* +0x0000 */
    unsigned short dev;             /* +0x0004 */
    unsigned int page_size;         /* +0x0008 */
    unsigned char *buffer;          /* +0x000C: a page or a struct LogfsBlock */
    unsigned int blocks;            /* +0x0010 */
    unsigned int block_pages;       /* +0x0014: without the header */
    struct LogfsFile files[LOGFS_FILES];    /* +0x0018 */
    int used[LOGFS_BLOCKS];         /* +0x5818 */
};

/* A search of a folder. */
struct LogfsSearch {
    char dir[256];                  /* +0x000: folder that is searched */
    char pattern[256];              /* +0x100 */
    char name[256];                 /* +0x200: of the current file */
    char file_dir[256];             /* +0x300: folder of the current file */
    struct LogfsMount *mount;       /* +0x400 */
    unsigned int index;             /* +0x404 */
};

int logfs_is_erased(const unsigned char *data, unsigned int len);
int logfs_unregister(void);
int logfs_register(void);
void logfs_reclaim(unsigned short dev);
void logfs_release(unsigned short dev);
int logfs_get_format_info(unsigned short dev);
int logfs_remove_dir(const char *path);
int logfs_make_dir(const char *path);
int logfs_flush(int fd);
int logfs_truncate(int fd, int offset);
int logfs_set_attributes(const char *path, unsigned char attributes);
int logfs_utime(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
                unsigned short update_time, unsigned short create_date, unsigned short create_time);
int logfs_disk_abort(unsigned short dev);
int logfs_get_current_dir(unsigned short dev, const char *dir, char *dst);
int logfs_free_current_dir(unsigned short dev, char *dir);
int logfs_find_done(struct DirEntry *entry);
void logfs_clear_file(struct LogfsFile *file, unsigned int index);
int logfs_make_current_dir(unsigned short dev, const char *path, char **dir);
int logfs_freespace(unsigned short dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                    unsigned int *free_clusters, unsigned int *clusters);
int logfs_format(unsigned short dev, const void *params);
int logfs_free_block(struct LogfsMount *mount, unsigned int index, unsigned int part);
int logfs_delete_file(struct LogfsMount *mount, unsigned int index);
void logfs_check_file_continuity(struct LogfsMount *mount, struct LogfsFile *file);
unsigned int logfs_find_file(struct LogfsMount *mount, const char *pattern, unsigned int index);
int logfs_find_next(struct DirEntry *entry);
int logfs_find_first(struct DirEntry *entry, char *pattern);
int logfs_get_attributes(unsigned char *attributes, const char *path);
int logfs_delete(const char *path);
unsigned int logfs_read_good_pages(struct LogfsMount *mount, unsigned int block, unsigned char *dst,
                                   unsigned int *page, unsigned int count);
int logfs_write_block(struct LogfsMount *mount, unsigned int block, unsigned char *src, unsigned int pages);
unsigned int logfs_read_partial(struct LogfsMount *mount, struct LogfsFile *file, void *dst, unsigned int size);
unsigned int logfs_read_file(struct LogfsMount *mount, struct LogfsFile *file, unsigned int page, unsigned char *dst,
                             unsigned int size);
int logfs_scan_file_system(struct LogfsMount *mount);
unsigned int logfs_alloc_block(struct LogfsMount *mount, unsigned int index, unsigned int part);
int logfs_write_partial(struct LogfsMount *mount, struct LogfsFile *file, const void *src, unsigned int len);
int logfs_clean_partial(struct LogfsMount *mount, struct LogfsFile *file);
int logfs_rename(const char *path, const char *new_path);
void logfs_scan_partial(struct LogfsMount *mount, struct LogfsFile *file);
int logfs_end_partial(struct LogfsMount *mount, struct LogfsFile *file);
unsigned int logfs_write_pages(struct LogfsMount *mount, struct LogfsFile *file, unsigned int page,
                               unsigned char *src, unsigned int count);
void logfs_write_buffer(struct LogfsMount *mount, struct OpenFile *f);
void logfs_clean_file(struct LogfsMount *mount, struct LogfsFile *file, unsigned int part);
unsigned int logfs_count_pages(struct LogfsMount *mount, struct LogfsFile *file);
int logfs_check_file(struct LogfsMount *mount, unsigned int index);
unsigned int logfs_create_file(struct LogfsMount *mount, const char *name);
unsigned int logfs_write(int fd, const void *src, unsigned int len);
unsigned int logfs_read(int fd, void *dst, unsigned int len);
int logfs_close(int fd);
int logfs_seek(int fd, int offset, int whence);
int logfs_open(unsigned short dev, char *path, unsigned int flags, int mode);
int logfs_unmount(unsigned short dev);
int logfs_mount(unsigned short dev, const void *params);
int logfs_init(void);

#endif /* LOGFS_H */
