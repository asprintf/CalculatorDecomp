/* CFLAGS: -O2 */
/* Nucleus I/O driver component: requests, creation and deletion. */

#include "nucleus/nucleus.h"
#include "nu_internal.h"

/* pass a request to a driver. */
int IOC_Request_Driver(struct NuDriver *drv, void *req)
{
    TCT_Check_Stack();
    drv->entry(drv, req);
    return 0;
}

/* release active protection and suspend current task with reason 10. */
int IOC_Suspend_Driver(void (*cleanup)(void *), void *info, unsigned int ticks)
{
    void *prot;
    void *cur;

    TCT_Check_Stack();
    prot = TCD_Current_Thread->cur_protect;
    TCT_Protect(&TCD_System_Protect);
    if (prot) {
        TCT_Unprotect_Specific(prot);
        TCD_Current_Thread->susp_protect = prot;
    }
    cur = TCT_Current_Thread();
    TCC_Suspend_Task(cur, 10u, cleanup, info, ticks);
    return 0;
}

/* resume a task suspended by an I/O driver, keeping the caller's protection. */
int IOC_Resume_Driver(void *task)
{
    void *prot;

    TCT_Check_Stack();
    prot = TCD_Current_Thread->cur_protect;
    TCT_Protect(&TCD_System_Protect);
    if (TCC_Resume_Task(task, 10u)) {
        if (prot)
            TCT_Unprotect_Specific(prot);
        TCT_Control_To_System();
    } else {
        if (prot) {
            TCT_Set_Current_Protect(prot);
            TCT_Unprotect_Specific(&TCD_System_Protect);
        } else {
            TCT_Unprotect();
        }
    }
    return 0;
}

/* remove driver from created list and decrement count. */
int IOC_Delete_Driver(struct NuDriver *drv)
{
    TCT_Check_Stack();
    TCT_Protect(&IOD_List_Protect);
    drv->id = 0;
    CSC_Remove_From_List(&IOD_Created_Drivers_List, &drv->created);
    IOD_Total_Drivers--;
    TCT_Unprotect();
    return 0;
}

/* I/O driver control block init and list registration. */
int IOC_Create_Driver(struct NuDriver *drv, const char *name, void (*entry)())
{
    unsigned int i;

    TCT_Check_Stack();
    drv->id = 0u;
    for (i = 0; i < 8u; i++)
        drv->name[i] = name[i];
    drv->entry = entry;
    TCT_Protect(&IOD_List_Protect);
    drv->id = 0x494F4452u;
    CSC_Place_On_List(&IOD_Created_Drivers_List, &drv->created);
    IOD_Total_Drivers++;
    TCT_Unprotect();
    return 0;
}
