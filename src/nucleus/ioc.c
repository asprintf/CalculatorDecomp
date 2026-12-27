/* CFLAGS: -O2 */
/* Clean-room Nucleus PLUS v1.15 ioc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x00016BBC: remove driver from created list and decrement count. */
int IOC_Delete_Driver(unsigned int *drv)
{
    TCT_Check_Stack();
    TCT_Protect(&IOD_List_Protect);
    drv[8] = 0;
    CSC_Remove_From_List((struct NuNode **)&IOD_Created_Drivers_List, (struct NuNode *)drv);
    IOD_Total_Drivers--;
    TCT_Unprotect();
    return 0;
}

/* 0x00016C0C: clean-room I/O driver control block init and list registration. */
int IOC_Create_Driver(unsigned char *drv, const char *name, unsigned int assign_fn)
{
    unsigned int i;

    TCT_Check_Stack();
    *(unsigned int *)(drv + 32) = 0u;
    for (i = 0; i < 8u; i++)
        drv[20u + i] = (unsigned char)name[i];
    *(unsigned int *)(drv + 36) = assign_fn;
    TCT_Protect(&IOD_List_Protect);
    *(unsigned int *)(drv + 32) = 0x494F4452u;
    CSC_Place_On_List((struct NuNode **)&IOD_Created_Drivers_List, (struct NuNode *)drv);
    IOD_Total_Drivers++;
    TCT_Unprotect();
    return 0;
}

