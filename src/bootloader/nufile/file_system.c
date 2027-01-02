/* Nucleus FILE: file systems and mounted drives. */

#include "nufile.h"
#include "nucleus_file.h"

int FILE_Core_Init(void *pool)
{
    int ret;

    if (pool == 0)
        return NUF_BADPARM;
    g_file_pool = pool;
    ret = FILE_Locks_Init();
    if (ret != 0)
        return ret;
    ret = FILE_Table_Init();
    if (ret != 0)
        return ret;
    ret = FILE_Dev_Data_Init();
    if (ret != 0)
        return ret;
    ret = FILE_Users_Init();
    if (ret != 0)
        return ret;
    ret = EVC_Create_Event_Group(&g_file_events, "NUFAEG");
    if (ret == 0)
        g_file_mount_serial = 1;
    return ret;
}

/* "A" to "Z" or "a" to "z" as 0 to 25, else -1 */
static inline short drive_of_letter(char c)
{
    short drive;

    if (c >= 'A' && c <= 'Z')
        drive = c - 'A';
    else if (c >= 'a' && c <= 'z')
        drive = c - 'a';
    else
        drive = -1;
    return drive;
}

/* Bug of the original: files that are still open keep their entry in the file table, and NU_Close does not free it any more. */
int NU_Unmount_File_System(const char *name)
{
    struct FileMount *m;
    short drive;
    int ret = 0;

    if (name == 0)
        ret = NUF_BADPARM;
    FILE_Lock(FILE_LOCK_MOUNTS);
    if (ret == 0) {
        if (name[1] != 0) {
            ret = NUF_BADPARM;
        } else {
            drive = drive_of_letter(name[0]);
            if (drive == -1)
                ret = NUF_BADPARM;
        }
    }
    if (ret == 0) {
        m = FILE_Mount_Of_Drive(drive);
        if (m == 0)
            ret = FS_ERR_DRIVE;
    }
    if (ret == 0 && m->users != 1)
        ret = FS_ERR_IN_USE;
    if (ret == 0)
        ret = m->ops->unmount(m->dev);
    if (ret == 0) {
        m->serial = 0;
        FILE_Lock(FILE_LOCK_DEVS);
        m->device->users--;
        FILE_Unlock(FILE_LOCK_DEVS);
        FILE_Lock(FILE_LOCK_SYSTEMS);
        m->system->mounts--;
        FILE_Unlock(FILE_LOCK_SYSTEMS);
        FILE_Mount_Free_Current_Dirs(m->dev);
        m->users--;
        m->flags &= ~FILE_IN_USE;
    }
    FILE_Unlock(FILE_LOCK_MOUNTS);
    if (ret == 0)
        EVC_Set_Events(&g_file_events, FILE_EVENT_UNMOUNTED, EV_OR);
    return ret;
}

int NU_Unregister_File_System(const char *name)
{
    int ret = NUF_BADPARM;
    int i;

    if (name) {
        FILE_Lock(FILE_LOCK_SYSTEMS);
        for (i = 0; i < FILE_SYSTEMS; i++) {
            if ((g_file_systems[i].flags & FILE_IN_USE) && FILE_Compare(name, g_file_systems[i].name, 8) == 0) {
                ret = 0;
                if (g_file_systems[i].mounts != 0)
                    ret = FS_ERR_IN_USE;
                else
                    g_file_systems[i].flags ^= FILE_IN_USE;
                break;
            }
        }
        FILE_Unlock(FILE_LOCK_SYSTEMS);
        if (ret != 0)
            return ret;
        EVC_Set_Events(&g_file_events, FILE_EVENT_SYSTEM_REMOVED, EV_OR);
    }
    return ret;
}

/* Bug of the original: if the device is mounted already, this fails and takes away the current folders of the other drive. */
int NU_Mount_File_System(const char *name, const char *drive, const char *dev_name, const void *params)
{
    struct FileSystem *fs = 0;
    struct FileDev *dev = 0;
    struct FileMount *m = 0;
    unsigned int flags;
    short number;
    int ret;
    int i;

    if (name == 0 || drive == 0 || dev_name == 0) {
        ret = NUF_BADPARM;
    } else {
        ret = FILE_Dev_Get_Flags(dev_name, &flags);
        if (ret == 0 && (flags & FILE_DEV_LOCKED))
            ret = FS_ERR_DRIVE;
    }

    FILE_Lock(FILE_LOCK_SYSTEMS);
    if (ret == 0) {
        for (i = 0; i < FILE_SYSTEMS; i++)
            if (FILE_Compare(name, g_file_systems[i].name, 8) == 0 && (g_file_systems[i].flags & FILE_IN_USE)) {
                fs = &g_file_systems[i];
                fs->mounts++;
                break;
            }
    }
    FILE_Unlock(FILE_LOCK_SYSTEMS);
    if (ret == 0 && fs == 0)
        ret = FS_ERR_NO_SYSTEM;

    if (ret == 0) {
        FILE_Lock(FILE_LOCK_DEVS);
        ret = FILE_Dev_Find_Entry(dev_name, &dev);
        if (dev)
            dev->users++;
        FILE_Unlock(FILE_LOCK_DEVS);
    }

    FILE_Lock(FILE_LOCK_MOUNTS);
    if (ret == 0) {
        for (i = 0; i < FILE_MOUNTS; i++)
            if ((g_file_mounts[i].flags & FILE_IN_USE) && drive[0] == g_file_mounts[i].drive_name[0]) {
                ret = FS_ERR_DRIVE;
                break;
            }
    }
    if (ret == 0) {
        ret = FS_ERR_TOO_MANY_MOUNTS;
        for (i = 0; i < FILE_MOUNTS; i++)
            if (!(g_file_mounts[i].flags & FILE_IN_USE) && g_file_mounts[i].users == 0) {
                m = &g_file_mounts[i];
                m->users++;
                ret = 0;
                break;
            }
    }
    FILE_Unlock(FILE_LOCK_MOUNTS);

    if (ret == 0) {
        for (i = 0; i < 2; i++)
            m->drive_name[i] = drive[i];
        for (i = 0; i < 6; i++)
            m->dev_name[i] = dev_name[i];
        m->ops = &fs->ops;
        m->system = fs;
        m->device = dev;
        m->dev = dev->dev;
        ret = FILE_Mount_Alloc_Current_Dirs(m->dev);
        if (drive[1] != 0)
            ret = NUF_BADPARM;
        if (ret == 0)
            ret = m->ops->mount(m->dev, params);
        if (ret == 0) {
            FILE_Lock(FILE_LOCK_MOUNTS);
            m->serial = g_file_mount_serial++;
            if (g_file_mount_serial == 0)
                g_file_mount_serial = 1;
            FILE_Unlock(FILE_LOCK_MOUNTS);
            m->flags |= FILE_IN_USE;
            number = drive_of_letter(drive[0]);
            if (number == -1)
                ret = NUF_BADPARM;
        }
        if (ret == 0) {
            m->drive = number;
            EVC_Set_Events(&g_file_events, FILE_EVENT_MOUNTED, EV_OR);
            return ret;
        }
        m->flags &= ~FILE_IN_USE;
        FILE_Mount_Free_Current_Dirs(m->dev);
        FILE_Lock(FILE_LOCK_MOUNTS);
        m->users--;
        FILE_Unlock(FILE_LOCK_MOUNTS);
    }

    if (fs) {
        FILE_Lock(FILE_LOCK_SYSTEMS);
        fs->mounts--;
        FILE_Unlock(FILE_LOCK_SYSTEMS);
    }
    if (dev) {
        FILE_Lock(FILE_LOCK_DEVS);
        dev->users--;
        FILE_Unlock(FILE_LOCK_DEVS);
    }
    return ret;
}

/* takes over one function of a file system, which has to have it */
#define TAKE_OP(op)                     \
    if (ret == 0) {                     \
        if (ops->op)                    \
            fs->ops.op = ops->op;       \
        else                            \
            ret = NUF_BADPARM;          \
    }

int NU_Register_File_System(const char *name, const struct FileSystemOps *ops)
{
    struct FileSystem *fs = 0;
    int ret;
    int i;

    if (name == 0 || ops == 0) {
        ret = NUF_BADPARM;
    } else {
        FILE_Lock(FILE_LOCK_SYSTEMS);
        ret = 0;
        for (i = 0; i < FILE_SYSTEMS; i++)
            if ((g_file_systems[i].flags & FILE_IN_USE) && FILE_Compare(g_file_systems[i].name, name, 8) == 0)
                ret = FS_ERR_SYSTEM_EXISTS;
        if (ret == 0) {
            for (i = 0; i < FILE_SYSTEMS; i++)
                if (!(g_file_systems[i].flags & FILE_IN_USE)) {
                    fs = &g_file_systems[i];
                    break;
                }
            if (fs) {
                FILE_Fill(fs, sizeof(*fs), 0);
                for (i = 0; i < 8; i++)
                    fs->name[i] = name[i];
            } else {
                ret = FS_ERR_TOO_MANY_SYSTEMS;
            }
        }
        TAKE_OP(close)
        TAKE_OP(remove)
        TAKE_OP(disk_abort)
        TAKE_OP(flush)
        TAKE_OP(get_attributes)
        TAKE_OP(make_dir)
        TAKE_OP(mount)
        TAKE_OP(unmount)
        TAKE_OP(init)
        TAKE_OP(open)
        TAKE_OP(freespace)
        TAKE_OP(read)
        TAKE_OP(utime)
        TAKE_OP(rename)
        TAKE_OP(remove_dir)
        TAKE_OP(seek)
        TAKE_OP(set_attributes)
        TAKE_OP(truncate)
        TAKE_OP(write)
        TAKE_OP(find_first)
        TAKE_OP(find_next)
        TAKE_OP(find_done)
        TAKE_OP(format)
        TAKE_OP(get_format_info)
        TAKE_OP(get_current_dir)
        TAKE_OP(make_current_dir)
        TAKE_OP(free_current_dir)
        if (ret == 0) {
            if (ops->release)
                fs->ops.release = ops->release;
            if (ops->reclaim)
                fs->ops.reclaim = ops->reclaim;
            if (fs->ops.init)
                ret = fs->ops.init();
            if (ret == 0)
                fs->flags |= FILE_IN_USE;
        }
        FILE_Unlock(FILE_LOCK_SYSTEMS);
        if (ret != 0)
            return ret;
        EVC_Set_Events(&g_file_events, FILE_EVENT_SYSTEM_ADDED, EV_OR);
    }
    return ret;
}

struct FileMount *FILE_Mount_Of_Dev(unsigned short dev)
{
    unsigned short i;

    for (i = 0; i < FILE_MOUNTS; i++)
        if (g_file_mounts[i].dev == dev && (g_file_mounts[i].flags & FILE_IN_USE))
            return &g_file_mounts[i];
    return 0;
}

struct FileMount *FILE_Mount_Of_Drive(short drive)
{
    unsigned short i;

    if (drive == -1)
        return 0;
    for (i = 0; i < FILE_MOUNTS; i++)
        if ((g_file_mounts[i].flags & FILE_IN_USE) && drive == g_file_mounts[i].drive)
            return &g_file_mounts[i];
    return 0;
}

int FILE_Mount_Get_Name(struct FileMount *mount, char *name)
{
    if (name == 0)
        return NUF_BADPARM;
    if (mount == 0)
        return NUF_BADPARM;
    FILE_Copy(name, mount->drive_name, sizeof(mount->drive_name));
    return 0;
}

short FILE_Drive_Of_Path(const char *path, int use_default)
{
    short drive;

    if (path && path[0] && path[1] == ':') {
        drive = -1;
        if (path[0] >= 'A' && path[0] <= 'Z')
            drive = path[0] - 'A';
        if (path[0] >= 'a' && path[0] <= 'z')
            drive = path[0] - 'a';
        return drive;
    }
    if (use_default == 1)
        return NU_Get_Default_Drive();
    return -1;
}

struct FileMount *FILE_Mount_Of_Path(const char *path)
{
    short drive;
    unsigned short i;

    if (path == 0)
        return 0;
    drive = FILE_Drive_Of_Path(path, 1);
    if (drive == -1)
        return 0;
    for (i = 0; i < FILE_MOUNTS; i++)
        if ((g_file_mounts[i].flags & FILE_IN_USE) && drive == g_file_mounts[i].drive)
            return &g_file_mounts[i];
    return 0;
}

struct FileMount *FILE_Mount_Of_Drive_In_Path(const char *path)
{
    short drive;
    unsigned short i;

    if (path == 0)
        return 0;
    drive = FILE_Drive_Of_Path(path, 0);
    if (drive == -1)
        return 0;
    for (i = 0; i < FILE_MOUNTS; i++)
        if ((g_file_mounts[i].flags & FILE_IN_USE) && drive == g_file_mounts[i].drive)
            return &g_file_mounts[i];
    return 0;
}

void FILE_Mount_Reclaim(unsigned short dev)
{
    struct FileMount *m = FILE_Mount_Of_Dev(dev);

    if (m && m->ops && m->ops->reclaim)
        m->ops->reclaim(dev);
}

void FILE_Mount_Release(unsigned short dev)
{
    struct FileMount *m = FILE_Mount_Of_Dev(dev);

    if (m && m->ops && m->ops->release)
        m->ops->release(dev);
}
