#ifndef FILE_DEVICE_H
#define FILE_DEVICE_H

/* Nucleus FILE 3.1: devices, mounts and file systems. nucleus_file.h has the calls for files.

   NUF_* are names of the Nucleus FILE reference manual (Rev 104, 2001). It gives no numbers, so which name belongs to which
   number comes from what the code does. The manual is older than this version: for the rest the names are ours (FS_ERR_*). */

struct DirEntry;
struct FileMount;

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
    int (*open)(unsigned short dev, const char *name, const void *params);
    int (*close)(unsigned short dev);
    int (*io)(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading);
    int (*ioctl)(unsigned short dev, int cmd, void *arg);
    int (*check)(unsigned short dev);       /* is it there? */
};

/* Functions of a file system. */
struct FileSystemOps {
    int (*init)(void);                                                      /* +0x00 */
    int (*mount)(unsigned short dev, const void *params);                      /* +0x04 */
    int (*unmount)(unsigned short dev);                                       /* +0x08 */
    int (*disk_abort)(unsigned short dev);                                    /* +0x0C */
    int (*open)(unsigned short dev, char *path, unsigned int flags, int mode);   /* +0x10 */
    unsigned int (*read)(int fd, void *dst, unsigned int len);              /* +0x14 */
    unsigned int (*write)(int fd, const void *src, unsigned int len);       /* +0x18 */
    int (*seek)(int fd, int offset, int whence);                            /* +0x1C */
    int (*close)(int fd);                                                   /* +0x20 */
    int (*remove)(const char *path);                                        /* +0x24 */
    int (*utime)(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
                 unsigned short update_time, unsigned short create_date, unsigned short create_time);   /* +0x28 */
    int (*set_attributes)(const char *path, unsigned char attributes);      /* +0x2C */
    int (*get_attributes)(unsigned char *attributes, const char *path);     /* +0x30 */
    int (*truncate)(int fd, int offset);                                    /* +0x34 */
    int (*flush)(int fd);                                                   /* +0x38 */
    int (*make_dir)(const char *path);                                      /* +0x3C */
    int (*remove_dir)(const char *path);                                    /* +0x40 */
    int (*rename)(const char *path, const char *new_path);                  /* +0x44 */
    int (*find_first)(struct DirEntry *entry, char *pattern);               /* +0x48 */
    int (*find_next)(struct DirEntry *entry);                               /* +0x4C */
    int (*find_done)(struct DirEntry *entry);                               /* +0x50 */
    int (*format)(unsigned short dev, const void *params);                    /* +0x54 */
    int (*get_format_info)(unsigned short dev);                               /* +0x58 */
    int (*freespace)(unsigned short dev, unsigned char *cluster_sectors, unsigned short *sector_size,
                     unsigned int *free_clusters, unsigned int *clusters);  /* +0x5C */
    int (*make_current_dir)(unsigned short dev, const char *path, char **dir);    /* +0x60 */
    int (*free_current_dir)(unsigned short dev, char *dir);                   /* +0x64 */
    int (*get_current_dir)(unsigned short dev, const char *dir, char *dst);   /* +0x68 */
    void (*release)(unsigned short dev);                                      /* +0x6C */
    void (*reclaim)(unsigned short dev);                                      /* +0x70 */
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
    struct FileMount *mount;        /* +0x124 */
    void *search;                   /* +0x128: the file system's own data */
    unsigned int serial;            /* +0x12C: of the mount, 0 if there is no search */
    unsigned short dev;             /* +0x130 */
};

enum { FILE_ATTR_READ_ONLY = 1, FILE_ATTR_DIR = 16 };

enum {
    NUF_BAD_USER = -3000,           /* the task is not a file user */
    NUF_BADDRIVE = -3001,
    NUF_BADPARM = -3002,
    NUF_NOT_OPENED = -3003,
    FS_ERR_NOT_MOUNTED = -3004,
    FS_ERR_SECTOR_SIZE = -3006,
    FS_ERR_NOT_FORMATTED = -3009,
    FS_ERR_FORMAT = -3015,
    FS_ERR_DEVICE_SIZE = -3016,
    NUF_LONGPATH = -3017,
    NUF_BADFILE = -3020,
    NUF_ACCES = -3021,
    NUF_NOFILE = -3024,
    NUF_NO_MEMORY = -3031,
    NUF_NOSPC = -3032,
    FS_ERR_IN_USE = -3037,
    FS_ERR_IO_COMMAND = -3051
};

struct FileMount {
    const struct FileSystemOps *ops;    /* +0x00 */
    struct FileSystem *system;      /* +0x04 */
    struct FileDev *device;         /* +0x08 */
    unsigned int flags;             /* +0x0C: FILE_IN_USE */
    int users;                      /* +0x10 */
    short drive;                    /* +0x14: 0 = A */
    unsigned short dev;             /* +0x16 */
    unsigned int reserved_18;
    unsigned int serial;            /* +0x1C: new for every mount, so old files and searches can be told apart */
    char drive_name[2];             /* +0x20 */
    char dev_name[6];               /* +0x22 */
};

/* Unconfirmed: no list of Nucleus FILE calls that we know has these six names, they come from what the functions do. */
int NU_Register_File_System(const char *name, const struct FileSystemOps *ops);
int NU_Unregister_File_System(const char *name);
int NU_Create_File_Device(const char *name, const struct FileDevDriver *driver, const void *params);
int NU_Remove_File_Device(const char *name);

int NU_Mount_File_System(const char *name, const char *drive, const char *dev_name, const void *params);
int NU_Unmount_File_System(const char *drive);
int NU_Format(const char *name, const char *dev_name, const void *params);
int NU_FreeSpace(const char *path, unsigned char *cluster_sectors, unsigned short *sector_size, unsigned int *free_clusters,
                 unsigned int *clusters);

int FILE_Dev_Find(const char *name, unsigned short *dev);
int FILE_Dev_Ioctl(unsigned short dev, int cmd, void *arg);
int FILE_Dev_IO(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading);
int FILE_Dev_Get_Data(unsigned short dev, void *data, char *name);
int FILE_Dev_Set_Data(unsigned short dev, void *data, const char *name);
struct FileMount *FILE_Mount_Of_Path(const char *path);     /* 0 if there is no such drive */
int FILE_Dev_Check(unsigned short dev);       /* 0 if it is there */
int FILE_Mount_Get_Data(unsigned short dev, void *data);
int FILE_Mount_Set_Data(unsigned short dev, void *data);
int FILE_Mount_Get_Current_Dir(unsigned short dev, char **dir);

/* 1 if the name fits the pattern with * and ? */
int FILE_Name_Matches(const char *name, const char *pattern);
int FILE_Make_Short_Name(char *short_name, char *short_ext, const char *name, const char *ext);

#endif /* FILE_DEVICE_H */
