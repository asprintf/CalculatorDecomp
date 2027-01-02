#ifndef FILE_DEVICE_H
#define FILE_DEVICE_H

/* Nucleus FILE: devices, mounts and file systems. */

struct DirEntry;

/* Answer to FILE_DEV_GET_INFO. */
struct FileDevInfo {
    unsigned int sector_size;       /* +0x00 */
    unsigned int sectors;           /* +0x04 */
    unsigned int block_sectors;     /* +0x08: sectors that are erased together, 0 if nothing is erased */
};

enum {
    FILE_DEV_GET_INFO = 10,
    FILE_DEV_ERASE = 12,
    FILE_DEV_SET_SIZE = 13,
    FILE_DEV_SET_PART = 14,
    FILE_DEV_ALLOC_BLOCK = 15,      /* the last three are only for LOGFS, see logfs.h */
    FILE_DEV_FREE_BLOCK = 16,
    FILE_DEV_READ_HEADER = 17
};

/* Functions of a device driver. */
struct FileDevDriver {
    int (*open)(unsigned int dev, const char *name, const void *params);
    int (*close)(unsigned int dev);
    int (*io)(unsigned int dev, unsigned int sector, void *buf, unsigned short count, int reading);
    int (*ioctl)(unsigned int dev, int cmd, void *arg);
    int (*check)(unsigned int dev);       /* is it there? */
};

/* Functions of a file system. */
struct FileSystemOps {
    int (*init)(void);                                                      /* +0x00 */
    int (*mount)(unsigned int dev);                                         /* +0x04 */
    int (*unmount)(unsigned int dev);                                       /* +0x08 */
    int (*disk_abort)(unsigned int dev);                                    /* +0x0C */
    int (*open)(unsigned int dev, char *path, unsigned int flags);          /* +0x10 */
    unsigned int (*read)(int fd, void *dst, unsigned int len);              /* +0x14 */
    unsigned int (*write)(int fd, const void *src, unsigned int len);       /* +0x18 */
    int (*seek)(int fd, int offset, int whence);                            /* +0x1C */
    int (*close)(int fd);                                                   /* +0x20 */
    int (*remove)(const char *path);                                        /* +0x24 */
    int (*utime)(void);                                                     /* +0x28 */
    int (*set_attributes)(void);                                            /* +0x2C */
    int (*get_attributes)(unsigned char *attributes, const char *path);     /* +0x30 */
    int (*truncate)(int fd);                                                /* +0x34 */
    int (*flush)(int fd);                                                   /* +0x38 */
    int (*make_dir)(const char *path);                                      /* +0x3C */
    int (*remove_dir)(const char *path);                                    /* +0x40 */
    int (*rename)(const char *path, const char *new_path);                  /* +0x44 */
    int (*find_first)(struct DirEntry *entry, char *pattern);               /* +0x48 */
    int (*find_next)(struct DirEntry *entry);                               /* +0x4C */
    int (*find_done)(struct DirEntry *entry);                               /* +0x50 */
    int (*format)(unsigned int dev, const void *params);                    /* +0x54 */
    int (*get_format_info)(unsigned int dev);                               /* +0x58 */
    int (*freespace)(unsigned int dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                     unsigned int *free_clusters, unsigned int *clusters);  /* +0x5C */
    int (*make_current_dir)(unsigned int dev, const char *path, char **dir);    /* +0x60 */
    int (*free_current_dir)(unsigned int dev, char *dir);                   /* +0x64 */
    int (*get_current_dir)(unsigned int dev, int unused, char *dst);        /* +0x68 */
    void (*release)(unsigned int dev);                                      /* +0x6C */
    void (*reclaim)(unsigned int dev);                                      /* +0x70 */
};

/* What a search of a folder found. */
struct DirEntry {
    char short_name[9];             /* +0x000 */
    char short_ext[4];              /* +0x009 */
    char name[256];                 /* +0x00D */
    unsigned char attributes;       /* +0x10D */
    unsigned char created_hundredths;   /* +0x10E */
    unsigned short created_time;    /* +0x110 */
    unsigned short created_date;    /* +0x112 */
    unsigned short other_times[6];  /* +0x114 */
    unsigned int size;              /* +0x120 */
    unsigned int reserved_124;
    void *search;                   /* +0x128: the file system's own data */
    unsigned int reserved_12c;
    unsigned short dev;             /* +0x130 */
};

enum { FILE_ATTR_READ_ONLY = 1, FILE_ATTR_DIR = 16 };

enum {
    FS_ERR_PARAM = -3002,
    FS_ERR_NOT_OPEN = -3003,
    FS_ERR_NOT_MOUNTED = -3004,
    FS_ERR_SECTOR_SIZE = -3006,
    FS_ERR_NOT_FORMATTED = -3009,
    FS_ERR_FORMAT = -3015,
    FS_ERR_DEVICE_SIZE = -3016,
    FS_ERR_LONG_PATH = -3017,
    FS_ERR_ACCESS = -3020,
    FS_ERR_READ_ONLY = -3021,
    FS_ERR_NOT_FOUND = -3024,
    FS_ERR_MEMORY = -3031,
    FS_ERR_NO_SPACE = -3032,
    FS_ERR_IN_USE = -3037,
    FS_ERR_IO_COMMAND = -3051
};

struct FileMount {
    unsigned int unknown_00[5];
    unsigned short drive;           /* +0x14 */
    unsigned short dev;             /* +0x16 */
    unsigned int unknown_18[4];
};

int NU_Register_File_System(const char *name, const struct FileSystemOps *ops);
int NU_Unregister_File_System(const char *name);
int NU_Create_File_Device(const char *name, const struct FileDevDriver *driver, const void *params);
int NU_Remove_File_Device(const char *name);

int NU_Mount_File_System(const char *name, const char *drive, const char *dev_name, const void *params);
int NU_Unmount_File_System(const char *drive);
int NU_Format(const char *name, const char *dev_name, const void *params);
int NU_FreeSpace(const char *path, unsigned char *cluster_sectors, unsigned short *sector_size, unsigned int *free_clusters,
                 unsigned int *clusters);

int file_dev_find(const char *name, unsigned short *dev);
int file_dev_ioctl(unsigned int dev, int cmd, void *arg);
int file_dev_io(unsigned int dev, unsigned int sector, void *buf, unsigned short count, int reading);
int file_dev_get_data(unsigned int dev, void *data, char *name);
int file_dev_set_data(unsigned int dev, void *data, const char *name);
struct FileMount *file_mount_of_path(const char *path);     /* 0 if there is no such drive */
int file_dev_check(unsigned int dev);       /* 0 if it is there */
int mount_get_data(unsigned int dev, void *data);
int mount_set_data(unsigned int dev, void *data);
int mount_get_current_dir(unsigned int dev, char **dir);

/* 1 if the name fits the pattern with * and ? */
int file_name_matches(const char *name, const char *pattern);
int file_make_short_name(char *short_name, char *short_ext, const char *name, const char *ext);

#endif /* FILE_DEVICE_H */
