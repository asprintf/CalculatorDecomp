/* Nucleus FILE: data of the driver, the file system and the file users for every device. */

#include "nufile.h"

static inline int dev_is_valid(unsigned short dev)
{
    int valid = 0;

    if (dev < FILE_DEVS && (g_file_dev_data[dev].flags & FILE_IN_USE))
        valid = 1;
    return valid;
}

int FILE_Dev_Get_Lock(unsigned short dev, void **lock)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev)) {
        *lock = g_file_dev_data[dev].lock;
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Set_Lock(unsigned short dev, void *lock)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev)) {
        g_file_dev_data[dev].lock = lock;
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Mount_Get_Data(unsigned short dev, void *data)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev)) {
        *(void **)data = g_file_dev_data[dev].mount_data;
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Mount_Set_Data(unsigned short dev, void *data)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev)) {
        g_file_dev_data[dev].mount_data = data;
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Data_Get(unsigned short dev, struct FileDevData **d)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev < FILE_DEVS && (g_file_dev_data[dev].flags & FILE_IN_USE)) {
        *d = &g_file_dev_data[dev];
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Get_Data(unsigned short dev, void *data, char *name)
{
    int ret;
    int i;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (data && dev_is_valid(dev)) {
        struct FileDevData *d = &g_file_dev_data[dev];
        *(void **)data = d->data;
        if (name) {
            for (i = 0; i < 6; i++) {
                name[i] = d->name[i];
                if (d->name[i] == 0)
                    break;
            }
        }
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Set_Data(unsigned short dev, void *data, const char *name)
{
    int ret;
    int i;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev)) {
        g_file_dev_data[dev].data = data;
        if (name) {
            for (i = 0; i < 6; i++) {
                g_file_dev_data[dev].name[i] = name[i];
                if (name[i] == 0)
                    break;
            }
        }
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Data_Alloc(unsigned short *dev)
{
    struct FileDevData *d = 0;
    unsigned short i;
    int ret;

    if (dev == 0)
        return NUF_BADPARM;
    FILE_Lock(FILE_LOCK_DEV_DATA);
    for (i = 0; i < FILE_DEVS; i++)
        if (!(g_file_dev_data[i].flags & FILE_IN_USE)) {
            *dev = i;
            d = &g_file_dev_data[i];
            break;
        }
    if (d) {
        d->flags |= FILE_IN_USE;
        ret = 0;
    } else {
        ret = FS_ERR_TOO_MUCH_DEVICE_DATA;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Find(const char *name, unsigned short *dev)
{
    unsigned short i;
    int ret = NUF_BADPARM;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    for (i = 0; i < FILE_DEVS; i++)
        if (FILE_Compare(name, g_file_dev_data[i].device->name, 6) == 0) {
            *dev = i;
            ret = 0;
            break;
        }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Get_Name(unsigned short dev, char *name)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev_is_valid(dev) && g_file_dev_data[dev].device) {
        FILE_Copy(name, g_file_dev_data[dev].device->name, 6);
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Data_Free(unsigned short dev)
{
    int ret;

    FILE_Lock(FILE_LOCK_DEV_DATA);
    if (dev < FILE_DEVS) {
        FILE_Fill(&g_file_dev_data[dev], sizeof(struct FileDevData), 0);
        ret = 0;
    } else {
        ret = NUF_BADPARM;
    }
    FILE_Unlock(FILE_LOCK_DEV_DATA);
    return ret;
}

int FILE_Dev_Data_Init(void)
{
    int i;

    if (g_file_dev_data_ready == 0) {
        for (i = 0; i < FILE_DEVS; i++)
            FILE_Fill(&g_file_dev_data[i], sizeof(struct FileDevData), 0);
        g_file_dev_data_ready = 1;
    }
    return 0;
}

int FILE_Mount_Set_Current_Dir(unsigned short dev, char *dir)
{
    struct FileDevData *d;
    int user = FILE_User_Index();
    int ret = FILE_Dev_Data_Get(dev, &d);

    if (ret == 0 && d->current_dirs == 0)
        ret = NUF_INTERNAL;
    if (ret == 0)
        d->current_dirs[user] = dir;
    return ret;
}

int FILE_Mount_Get_Current_Dir(unsigned short dev, char **dir)
{
    struct FileDevData *d;
    int user = FILE_User_Index();
    int ret = FILE_Dev_Data_Get(dev, &d);

    if (ret == 0 && d->current_dirs == 0)
        ret = NUF_INTERNAL;
    if (ret == 0)
        *dir = d->current_dirs[user];
    return ret;
}

int FILE_Mount_Has_Current_Dir(unsigned short dev)
{
    struct FileDevData *d;
    int user = FILE_User_Index();
    int ret = FILE_Dev_Data_Get(dev, &d);

    if (ret == 0 && d->current_dirs == 0)
        ret = NUF_INTERNAL;
    if (ret == 0)
        ret = d->current_dirs[user] != 0;
    return ret;
}

/* Bug of the original: if the device is not valid, `d` was never set and is used all the same. */
int FILE_Mount_Free_Current_Dirs(unsigned short dev)
{
    struct FileDevData *d;
    struct FileMount *m;
    int errors = 0;
    int ret = FILE_Dev_Data_Get(dev, &d);
    int i;

    if (ret == 0 && d->current_dirs == 0)
        ret = NUF_INTERNAL;
    if (ret == 0) {
        m = FILE_Mount_Of_Dev(dev);
        if (m == 0)
            ret = NUF_INTERNAL;
    }
    if (ret == 0)
        for (i = 0; i < FILE_USERS; i++) {
            if (&d->current_dirs[i] && d->current_dirs[i])
                ret = m->ops->free_current_dir(dev, d->current_dirs[i]);
            if (ret != 0)
                errors++;
        }
    DMC_Deallocate_Memory(d->current_dirs);
    d->current_dirs = 0;
    if (errors)
        ret = NUF_INTERNAL;
    return ret;
}

int FILE_Mount_Alloc_Current_Dirs(unsigned short dev)
{
    struct FileDevData *d;
    char **dirs;
    int i;
    int ret = FILE_Dev_Data_Get(dev, &d);

    if (ret == 0 && d->current_dirs)
        ret = NUF_INTERNAL;
    if (ret == 0) {
        dirs = FILE_Alloc(FILE_USERS * sizeof(char *));
        if (dirs == 0)
            ret = NU_NO_MEMORY;
    }
    if (ret == 0) {
        for (i = 0; i < FILE_USERS; i++)
            dirs[i] = 0;
        d->current_dirs = dirs;
    }
    return ret;
}
