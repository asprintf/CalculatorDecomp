/* Nucleus FILE: devices. */

#include "nufile.h"

/* The limit is one too high: device 40 would be after the end of the table. */
#define DEV_IS_VALID(dev) ((dev) <= FILE_DEVS && (g_file_dev_data[dev].flags & FILE_IN_USE))

int FILE_Dev_Open(unsigned short dev, const char *name, const void *params)
{
    if (!DEV_IS_VALID(dev))
        return NUF_BADPARM;
    return g_file_dev_data[dev].device->driver.open(dev, name, params);
}

int FILE_Dev_Close(unsigned short dev)
{
    if (!DEV_IS_VALID(dev))
        return NUF_BADPARM;
    return g_file_dev_data[dev].device->driver.close(dev);
}

int FILE_Dev_Ioctl(unsigned short dev, int cmd, void *arg)
{
    if (!DEV_IS_VALID(dev))
        return NUF_BADPARM;
    return g_file_dev_data[dev].device->driver.ioctl(dev, cmd, arg);
}

/* Without a check function the answer is whatever was in the register. */
int FILE_Dev_Check(unsigned short dev)
{
    int ret;

    if (!DEV_IS_VALID(dev))
        ret = NUF_BADPARM;
    else if (g_file_dev_data[dev].device->driver.check)
        ret = g_file_dev_data[dev].device->driver.check(dev);
    return ret;
}

int FILE_Dev_IO(unsigned short dev, unsigned int sector, void *buf, unsigned short count, int reading)
{
    int ret;

    if (!DEV_IS_VALID(dev))
        return NUF_BADPARM;
    if (g_file_dev_data[dev].lock)
        SMC_Obtain_Semaphore(g_file_dev_data[dev].lock, 0xFFFFFFFF);
    ret = g_file_dev_data[dev].device->driver.io(dev, sector, buf, count, reading);
    if (g_file_dev_data[dev].lock)
        SMC_Release_Semaphore(g_file_dev_data[dev].lock);
    return ret;
}

void FILE_Dev_Clear(struct FileDev *d)
{
    if (d) {
        d->name[0] = 0;
        d->flags = 0;
        d->users = 0;
        d->driver.open = 0;
        d->driver.close = 0;
        d->driver.io = 0;
        d->driver.ioctl = 0;
        d->driver.check = 0;
        FILE_Dev_Data_Free(d->dev);
    }
}

int FILE_Devs_Init(void)
{
    int i;

    for (i = 0; i < FILE_DEVS; i++)
        FILE_Dev_Clear(&g_file_devs[i]);
    return 0;
}

int FILE_Dev_Find_Entry(const char *name, struct FileDev **d)
{
    int i;

    if (name == 0)
        return NUF_BADPARM;
    if (d == 0)
        return NUF_BADPARM;
    for (i = 0; i < FILE_DEVS; i++)
        if ((g_file_devs[i].flags & FILE_IN_USE) && FILE_Compare(name, g_file_devs[i].name, 6) == 0) {
            *d = &g_file_devs[i];
            return 0;
        }
    return FS_ERR_NO_DEVICE;
}

int NU_Remove_File_Device(const char *name)
{
    struct FileDev *d;
    int ret = NUF_BADPARM;

    if (name)
        ret = 0;
    FILE_Lock(FILE_LOCK_DEVS);
    if (ret == 0) {
        ret = FILE_Dev_Find_Entry(name, &d);
        if (ret == 0) {
            if (d->users != 0)
                ret = FS_ERR_IN_USE;
            else
                ret = FILE_Dev_Close(d->dev);
        }
        if (ret == 0)
            FILE_Dev_Clear(d);
    }
    FILE_Unlock(FILE_LOCK_DEVS);
    if (ret == 0)
        EVC_Set_Events(&g_file_events, FILE_EVENT_DEV_REMOVED, EV_OR);
    return ret;
}

int NU_Create_File_Device(const char *name, const struct FileDevDriver *driver, const void *params)
{
    struct FileDev *d;
    struct FileDevData *data = 0;
    struct FileDev *new;
    unsigned short dev;
    int ret = 0;
    int open_ret;
    int i;

    if (name == 0)
        ret = NUF_BADPARM;
    else if (driver == 0)
        ret = NUF_BADPARM;
    if (ret != 0)
        return ret;

    FILE_Lock(FILE_LOCK_DEVS);
    if (FILE_Dev_Find_Entry(name, &d) == FS_ERR_NO_DEVICE) {
        for (i = 0; i < FILE_DEVS; i++)
            if (!(g_file_devs[i].flags & FILE_IN_USE) && g_file_devs[i].users == 0)
                break;
        if (i == FILE_DEVS)
            ret = FS_ERR_TOO_MANY_DEVICES;
    } else {
        ret = FS_ERR_DEVICE_EXISTS;
    }
    if (ret != 0) {
        FILE_Unlock(FILE_LOCK_DEVS);
        return ret;
    }
    new = &g_file_devs[i];
    new->users++;
    FILE_Unlock(FILE_LOCK_DEVS);

    FILE_Copy(new->name, name, 6);
    ret = FILE_Dev_Data_Alloc(&dev);
    if (ret == 0) {
        ret = FILE_Dev_Data_Get(dev, &data);
        if (ret == 0) {
            data->device = new;
            new->dev = dev;
            ret = FILE_Dev_Set_Data(dev, 0, new->name);
        } else {
            FILE_Dev_Data_Free(dev);
        }
    }
    if (ret != 0) {
        FILE_Lock(FILE_LOCK_DEVS);
        new->users--;
        FILE_Unlock(FILE_LOCK_DEVS);
        return ret;
    }

    if (driver->open == 0)
        goto bad_driver;
    new->driver.open = driver->open;
    if (driver->close == 0)
        goto bad_driver;
    new->driver.close = driver->close;
    if (driver->io == 0)
        goto bad_driver;
    new->driver.io = driver->io;
    if (driver->ioctl == 0)
        goto bad_driver;
    new->driver.ioctl = driver->ioctl;
    if (driver->check == 0)
        goto bad_driver;
    new->driver.check = driver->check;

    new->flags |= FILE_IN_USE;
    open_ret = new->driver.open(dev, name, params);
    if (open_ret != 0) {
        new->flags = 0;
        new->users--;
        FILE_Dev_Data_Free(dev);
        return open_ret;
    }
    FILE_Lock(FILE_LOCK_DEVS);
    new->users--;
    FILE_Unlock(FILE_LOCK_DEVS);
    EVC_Set_Events(&g_file_events, FILE_EVENT_DEV_CREATED, EV_OR);
    return ret;

bad_driver:
    FILE_Lock(FILE_LOCK_DEVS);
    new->users--;
    FILE_Unlock(FILE_LOCK_DEVS);
    FILE_Dev_Data_Free(dev);
    return NUF_BADPARM;
}

int FILE_Dev_Access_Flags(const char *name, unsigned int *flags, int set)
{
    struct FileDev *d;
    int ret;

    if (name == 0)
        return NUF_BADPARM;
    if (flags == 0)
        return NUF_BADPARM;
    ret = FILE_Dev_Find_Entry(name, &d);
    if (ret != 0)
        return ret;
    if (set == 1)
        d->flags = *flags;
    else if (set == 0)
        *flags = d->flags;
    else
        return NUF_BADPARM;
    return ret;
}

int FILE_Dev_Get_Flags(const char *name, unsigned int *flags)
{
    return FILE_Dev_Access_Flags(name, flags, 0);
}

int FILE_Dev_Set_Flags(const char *name, unsigned int flags)
{
    return FILE_Dev_Access_Flags(name, &flags, 1);
}
