/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 ioc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x00016BBC: remove driver from created list and decrement count. */
int nu_delete_driver_16bbc(unsigned int *drv)
{
    rtos_check_stack();
    rtos_protect(&g_nu_fcb8);
    drv[8] = 0;
    CSC_Remove_From_List((struct NuNode **)&g_nu_fcc4, (struct NuNode *)drv);
    g_nu_fcc0--;
    rtos_unprotect();
    return 0;
}

/* 0x00016C0C: clean-room I/O driver control block init and list registration. */
int Drv_Create(unsigned char *drv, const char *name, unsigned int assign_fn)
{
    unsigned int i;

    rtos_check_stack();
    *(unsigned int *)(drv + 32) = 0u;
    for (i = 0; i < 8u; i++)
        drv[20u + i] = (unsigned char)name[i];
    *(unsigned int *)(drv + 36) = assign_fn;
    rtos_protect(&g_nu_fcb8);
    *(unsigned int *)(drv + 32) = 0x494F4452u;
    CSC_Place_On_List((struct NuNode **)&g_nu_fcc4, (struct NuNode *)drv);
    g_nu_fcc0++;
    rtos_unprotect();
    return 0;
}

