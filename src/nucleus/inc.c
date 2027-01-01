/* CFLAGS: -O2 */
/* Nucleus PLUS v1.15 inc.c reconstruction. */

#include "nucleus/nucleus.h"
#include "nu_internal.h"

/* zero-initialize Nucleus task/HISR/LISR scheduler globals. */
void TCI_Initialize(void)
{
    int i;

    TCD_Created_Tasks_List = 0u;
    TCD_Total_Tasks = 0u;
    for (i = 0; i < 256; i++)
        TCD_Priority_List[i] = 0u;
    TCD_Priority_Groups = 0u;
    for (i = 0; i < 32; i++)
        TCD_Sub_Priority_Groups[i] = 0u;
    TCD_Highest_Priority = 256;
    TCD_Execute_Task = 0u;
    TCD_Execute_HISR = 0u;
    TCD_Current_Thread = 0u;
    TCD_Created_HISRs_List = 0u;
    TCD_Total_HISRs = 0u;
    for (i = 0; i < 3; i++) {
        TCD_Active_HISR_Heads[i] = 0u;
        TCD_Active_HISR_Tails[i] = 0u;
    }
    for (i = 0; i < 33; i++)
        TCD_Registered_LISRs[i] = 0u;
    for (i = 0; i < 33; i++)
        TCD_LISR_Pointers[i] = 0u;
    TCD_Interrupt_Count = 0u;
    TCD_Stack_Switched = 0u;
    TCD_List_Protect = 0u;
    TCD_System_Protect = 0u;
    TCD_LISR_Protect = 0u;
    TCD_HISR_Protect = 0u;
    TCD_Interrupt_Level = 0u;
}

/* run Nucleus subsystem initialization sequence and enter scheduler. */
void INC_Initialize(unsigned int arg)
{
    INC_Initialize_State = 1u;
    RLC_Release_Information();
    ERI_Initialize();
    HII_Initialize();
    TCI_Initialize();
    MBI_Initialize();
    QUI_Initialize();
    PII_Initialize();
    SMI_Initialize();
    EVI_Initialize();
    PMI_Initialize();
    DMI_Initialize();
    TMI_Initialize();
    IOI_Initialize();
    Application_Initialize(arg);
    INC_Initialize_State = 2u;
    TCT_Schedule();
}

