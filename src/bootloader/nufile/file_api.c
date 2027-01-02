/* Nucleus FILE: the calls for files and folders. They find the drive and call its file system. */

#include "libc.h"
#include "nucleus_file.h"
#include "nufile.h"

int FILE_Write_String(int fd, const char *s)
{
    return NU_Write(fd, s, strlen(s));
}

int FILE_Open(char *path, int flags, int mode)
{
    return NU_Open(path, flags, mode);
}

inline int FILE_Check_Date(const unsigned short *date)
{
    unsigned short day = *date & 31;
    unsigned short month = *date >> 5 & 15;
    int ret = 0;

    if (day == 0)
        ret = NUF_BADPARM;
    if (ret == 0 && (month == 0 || month > 12))
        ret = NUF_BADPARM;
    return ret;
}

int FILE_Check_Time(const unsigned short *time)
{
    unsigned short s = *time & 31;
    unsigned short m = *time >> 5 & 63;
    unsigned short h = *time >> 11;
    int ret = 0;

    if (s > 29)
        ret = NUF_BADPARM;
    else if (m > 59)
        ret = NUF_BADPARM;
    if (ret == 0)
        if (h > 23)
            ret = NUF_BADPARM;
    return ret;
}

int NU_Utime(struct DirEntry *entry, unsigned short access_date, unsigned short access_time, unsigned short update_date,
             unsigned short update_time, unsigned short create_date, unsigned short create_time)
{
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (entry == 0)
        return NUF_BADPARM;
    if (entry->attributes & 15)
        return NUF_ACCES;
    if (ret == 0 && access_date != FILE_KEEP_TIME)
        ret = FILE_Check_Date(&access_date);
    if (ret == 0 && update_date != FILE_KEEP_TIME)
        ret = FILE_Check_Date(&update_date);
    if (ret == 0 && create_date != FILE_KEEP_TIME)
        ret = FILE_Check_Date(&create_date);
    if (ret == 0 && access_time != FILE_KEEP_TIME)
        ret = FILE_Check_Time(&access_time);
    if (ret == 0 && update_time != FILE_KEEP_TIME)
        ret = FILE_Check_Time(&update_time);
    if (ret == 0 && create_time != FILE_KEEP_TIME)
        ret = FILE_Check_Time(&create_time);
    if (ret == 0) {
        if (entry->mount == 0)
            return NUF_BADDRIVE;
        ret = entry->mount->ops->utime(entry, access_date, access_time, update_date, update_time, create_date, create_time);
    }
    return ret;
}

int FILE_Entry_Get_Drive(struct DirEntry *entry, int *drive)
{
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (entry == 0)
        return NUF_BADPARM;
    *drive = entry->mount->drive;
    return ret;
}

int NU_Done(struct DirEntry *entry)
{
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (entry == 0 || entry->mount == 0)
        return FS_ERR_NO_SEARCH;
    if (entry->serial != entry->mount->serial)
        return FS_ERR_NOT_MOUNTED;
    ret = entry->mount->ops->find_done(entry);
    entry->search = 0;
    entry->mount = 0;
    return ret;
}

int NU_Get_Next(struct DirEntry *entry)
{
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (entry == 0 || entry->mount == 0)
        return NUF_BADPARM;
    if (entry->serial != entry->mount->serial)
        return FS_ERR_NOT_MOUNTED;
    return entry->mount->ops->find_next(entry);
}

int NU_Get_First(struct DirEntry *entry, char *pattern)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (entry == 0 || pattern == 0)
        return NUF_BADPARM;
    m = FILE_Mount_Of_Path(pattern);
    if (m == 0)
        return NUF_BADDRIVE;
    entry->mount = m;
    entry->dev = m->dev;
    ret = m->ops->find_first(entry, pattern);
    if (ret == 0)
        entry->serial = m->serial;
    else
        entry->serial = 0;
    return ret;
}

int NU_Remove_Dir(const char *path)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (path == 0)
        return NUF_BADPARM;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    return m->ops->remove_dir(path);
}

int NU_Make_Dir(const char *path)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    if (path == 0)
        return NUF_BADPARM;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    return m->ops->make_dir(path);
}

int NU_Disk_Abort(const char *path)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Drive_In_Path(path);
    if (m) {
        FILE_Users_Free_Current_Dirs(m->dev);
        ret = m->ops->disk_abort(m->dev);
        m->serial = 0;
        FILE_Table_Remove_Mount(m);
    }
    return ret;
}

int NU_Close_Disk(const char *path)
{
    struct FileMount *m;
    struct FileDevData *d;
    char **dirs;
    int user;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Drive_In_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    user = FILE_User_Index();
    ret = FILE_Dev_Data_Get(m->dev, &d);
    if (ret == 0) {
        dirs = d->current_dirs;
        if (dirs) {
            if (dirs[user] == 0)
                return NUF_NOT_OPENED;
            m->ops->free_current_dir(m->dev, dirs[user]);
            dirs[user] = 0;
        }
    }
    return ret;
}

int NU_Open_Disk(const char *path)
{
    struct FileMount *m;
    struct FileDevData *d;
    char root[4];
    int user;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Drive_In_Path(path);
    if (m) {
        user = FILE_User_Index();
        ret = FILE_Dev_Data_Get(m->dev, &d);
        if (ret != 0)
            return ret;
        if (d->current_dirs == 0)
            return NUF_INTERNAL;
        if (d->current_dirs[user])
            return NU_UNAVAILABLE;
    }
    FILE_Copy(root, path, 3);
    root[2] = '\\';
    root[3] = 0;
    return NU_Set_Current_Dir(root);
}

short NU_Get_Default_Drive(void)
{
    return FILE_User_Get()->drive;
}

int NU_Set_Default_Drive(int drive)
{
    char path[] = "a:";
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    path[0] += drive;
    m = FILE_Mount_Of_Drive_In_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    FILE_User_Get()->drive = m->drive;
    return ret;
}

int NU_Current_Dir(const char *drive, char *path)
{
    struct FileMount *m;
    struct FileDevData *d;
    int user;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Drive_In_Path(drive);
    if (m == 0)
        return NUF_BADDRIVE;
    user = FILE_User_Index();
    ret = FILE_Dev_Data_Get(m->dev, &d);
    if (ret != 0)
        return ret;
    if (d->current_dirs == 0)
        return NUF_INTERNAL;
    return m->ops->get_current_dir(m->dev, d->current_dirs[user], path);
}

int NU_Set_Current_Dir(const char *path)
{
    struct FileMount *m;
    struct FileDevData *d;
    char **dirs;
    char *dir;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    ret = m->ops->make_current_dir(m->dev, path, &dir);
    if (ret == 0) {
        int user = FILE_User_Index();
        ret = FILE_Dev_Data_Get(m->dev, &d);
        if (ret != 0)
            return ret;
        dirs = d->current_dirs;
        if (dirs == 0) {
            m->ops->free_current_dir(m->dev, dir);
            return NUF_INTERNAL;
        }
        if (dirs[user])
            m->ops->free_current_dir(m->dev, dirs[user]);
        dirs[user] = dir;
    }
    return ret;
}

int NU_Flush(int fd)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_INTERNAL;
    return m->ops->flush(FILE_Table_Get_FD(fd));
}

int NU_Truncate(int fd, int offset)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_INTERNAL;
    return m->ops->truncate(FILE_Table_Get_FD(fd), offset);
}

int NU_Seek(int fd, int offset, int whence)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_INTERNAL;
    return m->ops->seek(FILE_Table_Get_FD(fd), offset, whence);
}

int NU_Write(int fd, const void *src, int count)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_INTERNAL;
    return m->ops->write(FILE_Table_Get_FD(fd), src, count);
}

int NU_Read(int fd, void *dst, int count)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_INTERNAL;
    return m->ops->read(FILE_Table_Get_FD(fd), dst, count);
}

int NU_Rename(const char *path, const char *new_path)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    return m->ops->rename(path, new_path);
}

int NU_Delete(const char *path)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    return m->ops->remove(path);
}

int NU_Close(int fd)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Table_Get_Mount(fd);
    if (m == 0)
        return NUF_BADFILE;
    ret = FILE_Table_Get_FD(fd);
    ret = m->ops->close(ret);
    FILE_Table_Remove(fd);
    return ret;
}

int NU_Open(char *path, int flags, int mode)
{
    struct FileMount *m;
    int fd;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    fd = m->ops->open(m->dev, path, flags, mode);
    if (fd < 0)
        return fd;
    ret = FILE_Table_Add(fd, m);
    if (ret < 0)
        m->ops->close(fd);
    return ret;
}

int NU_FreeSpace(const char *path, unsigned char *cluster_sectors, unsigned short *sector_size, unsigned int *free_clusters,
                 unsigned int *clusters)
{
    struct FileMount *m;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    m = FILE_Mount_Of_Drive_In_Path(path);
    if (m == 0)
        return NUF_BADDRIVE;
    return m->ops->freespace(m->dev, cluster_sectors, sector_size, free_clusters, clusters);
}
