/* CFLAGS: -O2 -fno-schedule-insns */
/* Nucleus component data initialisers. */

#include "nucleus/nucleus.h"

/* initialize I/O driver manager list and protect state. */
void IOI_Initialize(void)
{
    IOD_List_Protect = 0;
    IOD_Created_Drivers_List = 0;
    IOD_Total_Drivers = 0;
}

/* initialize mailbox list and protect state. */
void MBI_Initialize(void)
{
    MBD_List_Protect = 0;
    MBD_Created_Mailboxes_List = 0;
    MBD_Total_Mailboxes = 0;
}

/* initialize pipe list and protect state. */
void PII_Initialize(void)
{
    PID_List_Protect = 0;
    PID_Created_Pipes_List = 0;
    PID_Total_Pipes = 0;
}

/* initialize partition memory pool list and protect state. */
void PMI_Initialize(void)
{
    PMD_List_Protect = 0;
    PMD_Created_Pools_List = 0;
    PMD_Total_Pools = 0;
}

/* initialize queue list and protect state. */
void QUI_Initialize(void)
{
    QUD_List_Protect = 0;
    QUD_Created_Queues_List = 0;
    QUD_Total_Queues = 0;
}

/* return pointer to Nucleus PLUS banner string. */
const char *RLC_Release_Information(void)
{
    return "Copyright MGC 2005 - Nucleus PLUS - v. 1.15";
}

/* initialize semaphore list and protect state. */
void SMI_Initialize(void)
{
    SMD_List_Protect = 0;
    SMD_Created_Semaphores_List = 0;
    SMD_Total_Semaphores = 0;
}

/* initialize task timer control node. */
void TMC_Init_Task_Timer(struct NuTimer *tmr, void *task)
{
    tmr->prev = 0;
    tmr->info = task;
    tmr->type = 0;
    tmr->next = 0;
}

/* initialize dynamic memory pool list and protect state. */
void DMI_Initialize(void)
{
    DMD_List_Protect = 0;
    DMD_Created_Pools_List = 0;
    DMD_Total_Pools = 0;
}

/* clear Nucleus system error code. */
void ERI_Initialize(void)
{
    ERD_Error_Code = 0;
}

/* initialize event flag group list and protect state. */
void EVI_Initialize(void)
{
    EVD_List_Protect = 0;
    EVD_Created_Event_Groups_List = 0;
    EVD_Total_Event_Groups = 0;
}

/* initialize history logging state and protect control. */
void HII_Initialize(void)
{
    HID_History_Protect = 0;
    HID_History_Enable = 0;
    HID_Write_Index = 0;
    HID_Read_Index = 0;
    HID_Entry_Count = 0;
}
