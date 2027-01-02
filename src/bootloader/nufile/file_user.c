/* Nucleus FILE: tasks that use files. Each has a default drive, a last error, and a current folder on every drive. */

#include "nucleus_file.h"
#include "nufile.h"
#include "nu_internal.h"
#include "tcs.h"

void FILE_Fill_Unchecked(char *dst, int size, char value)
{
    int i;

    for (i = 0; i != size; i++)
        dst[i] = value;
}

int FILE_Task_Index(void)
{
    void *task = TCC_Current_Task_Pointer();
    int found = 0;
    int i;

    for (i = 0; i < FILE_USERS; i++)
        if (g_file_tasks[i] == task) {
            found = 1;
            break;
        }
    if (!found)
        for (i = 0; i < FILE_USERS; i++)
            if (g_file_tasks[i] == 0) {
                g_file_tasks[i] = task;
                found = 1;
                break;
            }
    if (!found)
        i = -1;
    return i;
}

int FILE_User_Index(void)
{
    return g_file_user_of_task[FILE_Task_Index()];
}

void FILE_Users_Free_Current_Dirs(unsigned short dev)
{
    struct FileMount *m = FILE_Mount_Of_Dev(dev);
    struct FileDevData *d;
    char **dirs;
    int i;

    if (m && FILE_Dev_Data_Get(dev, &d) == 0) {
        for (i = 0; i < FILE_USERS; i++) {
            dirs = d->current_dirs;
            if (dirs && dirs[i]) {
                m->ops->free_current_dir(dev, dirs[i]);
                dirs[i] = 0;
            }
        }
    }
}

int FILE_Users_Init(void)
{
    if (g_file_users == 0) {
        g_file_users = FILE_Alloc(FILE_USERS * sizeof(struct FileUser));
        if (g_file_users == 0)
            return NU_NO_MEMORY;
        FILE_Fill(g_file_users, FILE_USERS * sizeof(struct FileUser), 0);
    }
    return 0;
}

struct FileUser *FILE_User_Get(void)
{
    short user = g_file_user_of_task[FILE_Task_Index()];

    if (user < FILE_USERS && g_file_users[user].task == FILE_Task_Index() + 1)
        return &g_file_users[user];
    pc_report_error(FILE_REPORT_NO_USER);
    return &g_file_no_user;
}

int FILE_User_Get_Error(void)
{
    return FILE_User_Get()->error;
}

void FILE_User_Set_Error(int error)
{
    FILE_User_Get()->error = error;
}

int NU_Check_File_User(void)
{
    unsigned short user;
    int ret;

    FILE_Lock(FILE_LOCK_USERS);
    user = g_file_user_of_task[FILE_Task_Index()];
    if (user < FILE_USERS && g_file_users[user].task == FILE_Task_Index() + 1) {
        ret = 0;
    } else {
        ret = NUF_BAD_USER;
        pc_report_error(FILE_REPORT_NO_USER);
    }
    FILE_Unlock(FILE_LOCK_USERS);
    return ret;
}

int NU_Release_File_User(void)
{
    struct FileDevData *d;
    unsigned short dev;
    int user;
    int ret = NU_Check_File_User();

    if (ret != 0)
        return ret;
    user = FILE_User_Index();
    for (dev = 0; dev < FILE_DEVS; dev++) {
        if (FILE_Mount_Of_Dev(dev)) {
            ret = FILE_Dev_Data_Get(dev, &d);
            if (ret == 0 && d->current_dirs && &d->current_dirs[user] && d->current_dirs[user]) {
                ret = FS_ERR_IN_USE;
                break;
            }
        }
    }
    if (ret == 0) {
        FILE_Lock(FILE_LOCK_USERS);
        user = g_file_user_of_task[FILE_Task_Index()];
        g_file_tasks[FILE_Task_Index()] = 0;
        g_file_users[user].task = 0;
        g_file_users[user].error = 0;
        g_file_users[user].drive = -1;
        FILE_Unlock(FILE_LOCK_USERS);
    }
    return ret;
}

int NU_Become_File_User(void)
{
    struct FileUser *u;
    unsigned short j;
    unsigned short i;
    unsigned int old;
    int task;
    int ret;

    FILE_Lock(FILE_LOCK_USERS);
    old = TCS_Change_Preemption(NU_NO_PREEMPT);
    u = g_file_users;
    if (u == 0) {
        ret = NU_INVALID_MEMORY;
    } else {
        task = FILE_Task_Index() + 1;
        ret = NUF_INTERNAL;
        for (j = 0; j < FILE_USERS; j++, u++)
            if (u->task == task) {
                ret = 0;
                break;
            }
        if (ret != 0) {
            u = g_file_users;
            ret = NUF_INTERNAL;
            for (i = 0; i < FILE_USERS; i++, u++)
                if (u->task == 0) {
                    ret = 0;
                    FILE_Fill(u, sizeof(*u), 0);
                    u->task = task;
                    u->drive = -1;
                    g_file_user_of_task[FILE_Task_Index()] = i;
                    break;
                }
        }
    }
    TCS_Change_Preemption(old);
    FILE_Unlock(FILE_LOCK_USERS);
    return ret;
}
