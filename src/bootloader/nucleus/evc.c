/* CFLAGS: -O2 */
/* Nucleus event group component. */

#include "events.h"
#include "nu_internal.h"

/* A task waiting for events. */
struct NuEventSusp {
    struct NuNode link;          /* +0x00 */
    struct NuEventGroup *group;  /* +0x0C */
    unsigned int requested;      /* +0x10 */
    unsigned char operation;     /* +0x14 */
    void *task;                  /* +0x18 */
    int status;                  /* +0x1C */
    unsigned int events;         /* +0x20: the group's events when the task was resumed */
};

/* remove a waiting task after its time is up. */
void EVC_Cleanup(void *info)
{
    struct NuEventSusp *susp = info;

    susp->status = -50;
    susp->group->tasks_waiting--;
    CSC_Remove_From_List(&susp->group->susp_list, &susp->link);
}

int EVC_Retrieve_Events(struct NuEventGroup *group, unsigned int requested, unsigned char operation,
                        unsigned int *retrieved, unsigned int suspend)
{
    struct NuEventSusp susp;
    unsigned int match;
    int status;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    match = group->events & requested;
    if (operation & EV_AND)
        match = match == requested;
    if (match) {
        status = 0;
        *retrieved = group->events;
        if (operation & 1)
            group->events &= ~requested;
    } else if (suspend) {
        void *task;

        group->tasks_waiting++;
        susp.link.next = 0;
        susp.link.prev = 0;
        susp.group = group;
        task = TCT_Current_Thread();
        susp.operation = operation;
        susp.requested = requested;
        susp.task = task;
        CSC_Place_On_List(&group->susp_list, &susp.link);
        TCC_Suspend_Task(task, 7, EVC_Cleanup, &susp, suspend);
        status = susp.status;
        *retrieved = susp.events;
    } else {
        status = -36;
        *retrieved = 0;
    }
    TCT_Unprotect();
    return status;
}

int EVC_Create_Event_Group(struct NuEventGroup *group, const char *name)
{
    int i;

    TCT_Check_Stack();
    group->id = 0;
    for (i = 0; i < 8; i++)
        group->name[i] = name[i];
    group->events = 0;
    group->susp_list = 0;
    group->tasks_waiting = 0;
    group->created.prev = 0;
    group->created.next = 0;
    TCT_Protect(&EVD_List_Protect);
    group->id = 0x45564E54u;
    CSC_Place_On_List(&EVD_Created_Event_Groups_List, &group->created);
    EVD_Total_Event_Groups++;
    TCT_Unprotect();
    return 0;
}

/* set events (EV_OR) or keep only the given ones (EV_AND), then resume the tasks that waited for them. */
int EVC_Set_Events(struct NuEventGroup *group, unsigned int events, unsigned char operation)
{
    struct NuEventSusp *susp, *next, *last;
    unsigned int consumed, match;
    int preempt;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (operation & EV_AND)
        group->events &= events;
    else
        group->events |= events;
    if (group->susp_list) {
        susp = (struct NuEventSusp *)group->susp_list;
        last = (struct NuEventSusp *)susp->link.prev;
        consumed = 0;
        preempt = 0;
        do {
            match = group->events & susp->requested;
            if (susp->operation & EV_AND)
                match = match == susp->requested;
            next = (struct NuEventSusp *)susp->link.next;
            if (match) {
                group->tasks_waiting--;
                if (susp->operation & 1)
                    consumed |= susp->requested;
                CSC_Remove_From_List(&group->susp_list, &susp->link);
                susp->status = 0;
                susp->events = group->events;
                preempt |= TCC_Resume_Task(susp->task, 7);
            }
            if (susp == last)
                susp = 0;
            else
                susp = next;
        } while (susp);
        group->events &= ~consumed;
        if (preempt)
            TCT_Control_To_System();
    }
    TCT_Unprotect();
    return 0;
}

int EVC_Delete_Event_Group(struct NuEventGroup *group)
{
    struct NuEventSusp *susp, *next;
    int preempt = 0;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    group->id = 0;
    TCT_Unprotect();
    TCT_Protect(&EVD_List_Protect);
    CSC_Remove_From_List(&EVD_Created_Event_Groups_List, &group->created);
    EVD_Total_Event_Groups--;
    susp = (struct NuEventSusp *)group->susp_list;
    while (susp) {
        TCT_Protect(&TCD_System_Protect);
        susp->status = -2;
        next = (struct NuEventSusp *)susp->link.next;
        preempt |= TCC_Resume_Task(susp->task, 7);
        if (next == (struct NuEventSusp *)group->susp_list)
            susp = 0;
        else
            susp = next;
        TCT_Set_Current_Protect(&EVD_List_Protect);
        TCT_Unprotect_Specific(&TCD_System_Protect);
    }
    if (preempt)
        TCT_Control_To_System();
    TCT_Unprotect();
    return 0;
}
