/* Nucleus FILE: open files of all drives. */

#include "nufile.h"

int FILE_Table_Init(void)
{
    int i;

    for (i = 0; i < FILE_TABLE_SIZE; i++) {
        g_file_table[i].flags = 0;
        g_file_table[i].fd = -1;
        g_file_table[i].mount = 0;
    }
    return 0;
}

void FILE_Table_Remove_Mount(struct FileMount *mount)
{
    int i;

    FILE_Lock(FILE_LOCK_TABLE);
    for (i = 0; i < FILE_TABLE_SIZE; i++)
        if (g_file_table[i].mount == mount) {
            g_file_table[i].fd = -1;
            g_file_table[i].mount = 0;
            g_file_table[i].serial = 0;
            g_file_table[i].flags &= ~FILE_IN_USE;
        }
    FILE_Unlock(FILE_LOCK_TABLE);
}

int FILE_Table_Get_FD(unsigned int file)
{
    int fd;

    if (file >= FILE_TABLE_SIZE)
        return NUF_BADPARM;
    FILE_Lock(FILE_LOCK_TABLE);
    fd = g_file_table[file].fd;
    FILE_Unlock(FILE_LOCK_TABLE);
    return fd;
}

struct FileMount *FILE_Table_Get_Mount(unsigned int file)
{
    struct FileMount *m = 0;

    if (file < FILE_TABLE_SIZE) {
        FILE_Lock(FILE_LOCK_TABLE);
        m = g_file_table[file].mount;
        if (m && g_file_table[file].serial != m->serial)
            m = 0;
        FILE_Unlock(FILE_LOCK_TABLE);
    }
    return m;
}

void FILE_Table_Remove(unsigned int file)
{
    struct FileEntry *f;

    if (file < FILE_TABLE_SIZE) {
        FILE_Lock(FILE_LOCK_TABLE);
        f = &g_file_table[file];
        f->fd = -1;
        f->mount = 0;
        f->serial = 0;
        f->flags &= ~FILE_IN_USE;
        FILE_Unlock(FILE_LOCK_TABLE);
    }
}

int FILE_Table_Add(int fd, struct FileMount *mount)
{
    struct FileEntry *f = 0;
    int ret = FS_ERR_TOO_MANY_FILES;
    int i;

    if (mount == 0)
        return NUF_BADPARM;
    FILE_Lock(FILE_LOCK_TABLE);
    for (i = 0; i < FILE_TABLE_SIZE; i++)
        if (!(g_file_table[i].flags & FILE_IN_USE)) {
            f = &g_file_table[i];
            ret = i;
            break;
        }
    if (f) {
        f->fd = fd;
        f->mount = mount;
        f->serial = mount->serial;
        f->flags |= FILE_IN_USE;
    }
    FILE_Unlock(FILE_LOCK_TABLE);
    return ret;
}
