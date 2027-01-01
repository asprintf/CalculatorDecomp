/* CFLAGS: -O2 */
/* Nucleus PLUS v1.15 tmi.c reconstruction. */

#include "nucleus/nucleus.h"
#include "fatal_err.h"
#include "nu_internal.h"

void TMI_Initialize(void)
{
    TMD_Created_Timers_List = 0u;
    TMD_Total_Timers = 0u;
    TMD_Active_Timers_List = 0;
    TMD_Active_List_Busy = 0u;
    TMD_System_Clock = 0u;
    TMD_Timer = 0u;
    TMD_Timer_State = 1u;
    TMD_Time_Slice = 0u;
    TMD_Time_Slice_Task = 0u;
    TMD_Time_Slice_State = 1u;
    TMD_Created_List_Protect = 0u;
    TMD_HISR[3] = 0u;
    if (TCC_Create_HISR((unsigned char *)TMD_HISR, "SYSTEM H", (unsigned int)TMC_Timer_HISR, TMD_HISR_Priority, TMD_HISR_Stack_Ptr, TMD_HISR_Stack_Size) != 0)
        fatal_error_handler(1);
}

