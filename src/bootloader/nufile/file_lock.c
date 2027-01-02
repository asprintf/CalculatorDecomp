/* Nucleus FILE: its semaphores. */

#include "nufile.h"

enum { NU_PRIORITY = 6 };           /* the waiting task with the highest priority goes first */

int FILE_Unlock(int lock)
{
    return SMC_Release_Semaphore(g_file_locks[lock]);
}

int FILE_Lock(int lock)
{
    return SMC_Obtain_Semaphore(g_file_locks[lock], 0xFFFFFFFF);
}

int FILE_Locks_Init(void)
{
    char name[] = "FS_00\0";
    unsigned char i;
    int ret;

    ret = SMC_Create_Semaphore(g_file_big_lock, "BIGLOCK", 1, NU_PRIORITY);
    for (i = 0; i < 7 && ret == 0; i++) {
        name[4] = '0' + i;
        ret = SMC_Create_Semaphore(g_file_locks[i], name, 1, NU_PRIORITY);
    }
    return ret;
}
