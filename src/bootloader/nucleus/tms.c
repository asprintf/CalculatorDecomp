/* CFLAGS: -O2 */
/* Nucleus application timers. */

#include "events.h"
#include "nu_internal.h"

/* start or stop a timer. */
int TMS_Control_Timer(struct NuAppTimer *timer, unsigned char enable)
{
    struct NuTimer *active = &timer->timer;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (enable == TIMER_ENABLE) {
        if (!timer->enabled) {
            unsigned int time = timer->expirations ? timer->resched_time : timer->initial_time;

            timer->enabled = 1;
            TMC_Start_Timer(active, time);
        }
    } else if (enable == TIMER_DISABLE) {
        if (timer->enabled) {
            TMC_Stop_Timer(active);
            timer->enabled = 0;
        }
    }
    TCT_Unprotect();
    return 0;
}

/* give a stopped timer a new function and new times. */
int TMS_Reset_Timer(struct NuAppTimer *timer, void (*routine)(unsigned int), unsigned int initial_time,
                    unsigned int resched_time, unsigned char enable)
{
    int status;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (timer->enabled) {
        TCT_Unprotect();
        return -35;
    }
    timer->routine = routine;
    timer->initial_time = initial_time;
    timer->resched_time = resched_time;
    timer->expirations = 0;
    TCT_Unprotect();
    status = enable == TIMER_ENABLE;
    if (status) {
        TMS_Control_Timer(timer, TIMER_ENABLE);
        status = 0;
    }
    return status;
}

/* delete a stopped timer. */
int TMS_Delete_Timer(struct NuAppTimer *timer)
{
    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (timer->enabled) {
        TCT_Unprotect();
        return -35;
    }
    timer->id = 0;
    TCT_Unprotect();
    TCT_Protect(&TMD_Created_List_Protect);
    CSC_Remove_From_List(&TMD_Created_Timers_List, &timer->created);
    TMD_Total_Timers--;
    TCT_Unprotect();
    return 0;
}

int TMS_Create_Timer(struct NuAppTimer *timer, const char *name, void (*routine)(unsigned int), unsigned int id,
                     unsigned int initial_time, unsigned int resched_time, unsigned char enable)
{
    int i;

    TCT_Check_Stack();
    timer->id = 0;
    for (i = 0; i < 8; i++)
        timer->name[i] = name[i];
    timer->routine = routine;
    timer->expiration_id = id;
    timer->expirations = 0;
    timer->enabled = 0;
    timer->initial_time = initial_time;
    timer->resched_time = resched_time;
    timer->created.prev = 0;
    timer->created.next = 0;
    timer->timer.type = 1;
    timer->timer.info = timer;
    timer->timer.next = 0;
    timer->timer.prev = 0;
    TCT_Protect(&TMD_Created_List_Protect);
    timer->id = 0x54494D45u;
    CSC_Place_On_List(&TMD_Created_Timers_List, &timer->created);
    TMD_Total_Timers++;
    TCT_Unprotect();
    if (enable == TIMER_ENABLE)
        TMS_Control_Timer(timer, TIMER_ENABLE);
    return 0;
}
