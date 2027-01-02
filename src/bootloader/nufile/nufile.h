#ifndef NUFILE_H
#define NUFILE_H

/* Nucleus FILE 3.1: what its parts share. */

#include "events.h"
#include "file_device.h"

enum { FILE_SYSTEMS = 10, FILE_MOUNTS = 20, FILE_DEVS = 40, FILE_TABLE_SIZE = 10, FILE_USERS = 64 };

/* flags of systems, mounts, devices, device data and files */
enum {
    FILE_IN_USE = 1,
    FILE_DEV_LOCKED = 2             /* device cannot be mounted */
};

/* status codes of Nucleus PLUS */
enum { NU_INVALID_MEMORY = -11, NU_NO_MEMORY = -32, NU_UNAVAILABLE = -51 };

enum {
    FS_ERR_TOO_MANY_FILES = -3019,
    FS_ERR_NO_SEARCH = -3029,
    NUF_IO_ERROR = -3035,
    NUF_INTERNAL = -3036,
    FS_ERR_NO_DEVICE = -3038,
    FS_ERR_TOO_MANY_DEVICES = -3039,
    FS_ERR_DEVICE_EXISTS = -3040,
    FS_ERR_TOO_MUCH_DEVICE_DATA = -3041,
    FS_ERR_TOO_MANY_MOUNTS = -3042,
    FS_ERR_DRIVE = -3043,           /* drive is mounted or not, whichever is wrong */
    FS_ERR_NO_SYSTEM = -3044,
    FS_ERR_SYSTEM_EXISTS = -3045,
    FS_ERR_TOO_MANY_SYSTEMS = -3046
};

struct FileSystem {
    char name[8];                   /* +0x00 */
    unsigned int flags;             /* +0x08 */
    int mounts;                     /* +0x0C */
    unsigned int reserved_10;
    struct FileSystemOps ops;       /* +0x14 */
};

struct FileDev {
    struct FileDevDriver driver;    /* +0x00 */
    unsigned short dev;             /* +0x14: index of its FileDevData */
    unsigned int flags;             /* +0x18 */
    int users;                      /* +0x1C */
    unsigned int reserved_20;
    char name[6];                   /* +0x24 */
};

struct FileDevData {
    unsigned int flags;             /* +0x00 */
    void *mount_data;               /* +0x04: of the file system */
    char **current_dirs;            /* +0x08: one for every file user */
    unsigned int reserved_0c;
    void *data;                     /* +0x10: of the driver */
    struct FileDev *device;         /* +0x14 */
    void *lock;                     /* +0x18: semaphore for its transfers, can be 0 */
    char name[6];                   /* +0x1C */
};

/* An open file as NU_Open returns it. */
struct FileEntry {
    int fd;                         /* +0x00: of the file system */
    struct FileMount *mount;        /* +0x04 */
    unsigned int flags;             /* +0x08 */
    unsigned int serial;            /* +0x0C: of the mount when the file was opened */
};

struct FileUser {
    int error;                      /* +0x00 */
    short drive;                    /* +0x04: default drive, -1 if none */
    int task;                       /* +0x08: its number + 1, 0 if the entry is free */
};

extern struct FileSystem g_file_systems[FILE_SYSTEMS];
extern struct FileMount g_file_mounts[FILE_MOUNTS];
extern struct FileDev g_file_devs[FILE_DEVS];
extern struct FileDevData g_file_dev_data[FILE_DEVS];
extern struct FileEntry g_file_table[FILE_TABLE_SIZE];
extern struct FileUser *g_file_users;
extern struct FileUser g_file_no_user;          /* for tasks that are not file users */
extern short g_file_user_of_task[FILE_USERS];
extern void *g_file_tasks[FILE_USERS];
extern void *g_file_pool;
extern unsigned int g_file_mount_serial;
extern int g_file_dev_data_ready;
extern struct NuEventGroup g_file_events;
extern unsigned int g_file_big_lock[10];
extern unsigned int g_file_locks[7][10];
extern const char *g_file_error_format;

/* what happened, in g_file_events */
enum {
    FILE_EVENT_DEV_CREATED = 1,
    FILE_EVENT_DEV_REMOVED = 2,
    FILE_EVENT_MOUNTED = 4,
    FILE_EVENT_UNMOUNTED = 8,
    FILE_EVENT_SYSTEM_ADDED = 16,
    FILE_EVENT_SYSTEM_REMOVED = 32
};

enum {
    FILE_LOCK_SYSTEMS = 1,
    FILE_LOCK_MOUNTS = 2,
    FILE_LOCK_DEVS = 3,
    FILE_LOCK_TABLE = 4,
    FILE_LOCK_DEV_DATA = 5,
    FILE_LOCK_USERS = 6
};

/* file_lock.c */
int FILE_Locks_Init(void);
int FILE_Lock(int lock);
int FILE_Unlock(int lock);

/* file_util.c */
enum { FILE_REPORT_NO_USER = 27 };

void FILE_Error_Printf(const char *fmt, ...);        /* only keeps the format */
void pc_report_error(int error);
void FILE_Copy(void *dst, const void *src, int size);
void FILE_Fill(void *dst, int size, unsigned char value);
int FILE_Compare(const char *a, const char *b, int size);
void FILE_Copy_String(char *dst, const char *src, int size);
void FILE_Load_LE16(unsigned char *dst, const unsigned char *src);
void FILE_Load_LE32(unsigned char *dst, const unsigned char *src);
void FILE_Swap16(unsigned char *dst, const unsigned char *src);
void FILE_Swap32(unsigned char *dst, const unsigned char *src);
void FILE_Copy16(unsigned char *dst, const unsigned char *src);
void FILE_Copy32(unsigned char *dst, const unsigned char *src);
int FILE_Atoi(const char *s);
void *FILE_Alloc(unsigned int size);                /* 0 if there is no memory */

/* file_user.c */
void FILE_Fill_Unchecked(char *dst, int size, char value);
int FILE_Task_Index(void);                          /* of this task, -1 if there are too many */
int FILE_User_Index(void);
void FILE_Users_Free_Current_Dirs(unsigned short dev);
int FILE_Users_Init(void);
struct FileUser *FILE_User_Get(void);
int FILE_User_Get_Error(void);
void FILE_User_Set_Error(int error);

/* file_system.c */
int FILE_Core_Init(void *pool);
struct FileMount *FILE_Mount_Of_Dev(unsigned short dev);
struct FileMount *FILE_Mount_Of_Drive(short drive);
int FILE_Mount_Get_Name(struct FileMount *mount, char *name);
short FILE_Drive_Of_Path(const char *path, int use_default);    /* -1 if it has none */
struct FileMount *FILE_Mount_Of_Drive_In_Path(const char *path);    /* 0 if the path has no drive */
void FILE_Mount_Reclaim(unsigned short dev);
void FILE_Mount_Release(unsigned short dev);

/* file_table.c */
int FILE_Table_Init(void);
void FILE_Table_Remove_Mount(struct FileMount *mount);
int FILE_Table_Get_FD(unsigned int file);
struct FileMount *FILE_Table_Get_Mount(unsigned int file);      /* 0 if the drive was mounted again since then */
void FILE_Table_Remove(unsigned int file);
int FILE_Table_Add(int fd, struct FileMount *mount);

/* file_dev.c */
int FILE_Dev_Open(unsigned short dev, const char *name, const void *params);
int FILE_Dev_Close(unsigned short dev);
void FILE_Dev_Clear(struct FileDev *d);
int FILE_Devs_Init(void);
int FILE_Dev_Find_Entry(const char *name, struct FileDev **d);
int FILE_Dev_Access_Flags(const char *name, unsigned int *flags, int set);
int FILE_Dev_Get_Flags(const char *name, unsigned int *flags);
int FILE_Dev_Set_Flags(const char *name, unsigned int flags);

/* file_dev_data.c */
int FILE_Dev_Get_Lock(unsigned short dev, void **lock);
int FILE_Dev_Set_Lock(unsigned short dev, void *lock);
int FILE_Dev_Data_Get(unsigned short dev, struct FileDevData **d);
int FILE_Dev_Data_Alloc(unsigned short *dev);
int FILE_Dev_Get_Name(unsigned short dev, char *name);
int FILE_Dev_Data_Free(unsigned short dev);
int FILE_Dev_Data_Init(void);
int FILE_Mount_Set_Current_Dir(unsigned short dev, char *dir);
int FILE_Mount_Has_Current_Dir(unsigned short dev);
int FILE_Mount_Free_Current_Dirs(unsigned short dev);
int FILE_Mount_Alloc_Current_Dirs(unsigned short dev);

#endif /* NUFILE_H */
