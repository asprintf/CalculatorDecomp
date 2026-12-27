/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 smc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000988C: remove suspended node from owner's wait list at +0x24. */
void SMC_Cleanup(struct NuWaitNode *n)
{
    struct NuSemSusp *s = (struct NuSemSusp *)n;
    struct NuSem *sem = s->sem;
    s->status = -50;
    sem->tasks_waiting--;
    CSC_Remove_From_List(&s->sem->susp_list, &s->link);
}

/* 0x0000992C: clean-room semaphore control block init and list registration. */
int SMC_Create_Semaphore(unsigned char *sem_p, const char *name, unsigned int init_count, int suspend_type)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int i;

    TCT_Check_Stack();
    sem->id = 0u;
    for (i = 0; i < 8; i++)
        sem->name[i] = name[i];
    sem->instances = init_count;
    if (suspend_type == 6)
        sem->fifo_suspend = 1u;
    else
        sem->fifo_suspend = 0u;
    sem->susp_list = 0;
    sem->tasks_waiting = 0u;
    sem->created.prev = 0;
    sem->created.next = 0;
    TCT_Protect(&SMD_List_Protect);
    sem->id = 0x53454D41u;
    CSC_Place_On_List((struct NuNode **)&SMD_Created_Semaphores_List, &sem->created);
    SMD_Total_Semaphores++;
    TCT_Unprotect();
    return 0;
}

/* 0x000098B4: release Nucleus semaphore (SMCE_Release_Semaphore). */
int SMC_Release_Semaphore(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (sem->tasks_waiting) {
        struct NuSemSusp *node;

        sem->tasks_waiting--;
        node = (struct NuSemSusp *)sem->susp_list;
        CSC_Remove_From_List(&sem->susp_list, &node->link);
        node->status = 0;
        if (TCC_Resume_Task(node->task, 6u))
            TCT_Control_To_System();
    } else {
        sem->instances++;
    }
    TCT_Unprotect();
    return 0;
}

/* 0x000099FC: obtain Nucleus semaphore (SMCE_Obtain_Semaphore). */
int SMC_Obtain_Semaphore(unsigned int *sem_p, unsigned int suspend)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int status;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (sem->instances != 0u) {
        sem->instances--;
        status = 0;
    } else if (suspend != 0u) {
        struct NuSemSusp node;
        struct NuTask *task;

        node.link.next = 0;
        sem->tasks_waiting++;
        node.link.prev = 0;
        node.sem = sem;
        task = (struct NuTask *)TCT_Current_Thread();
        node.task = task;
        if (sem->fifo_suspend != 0u) {
            CSC_Place_On_List(&sem->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&sem->susp_list, &node.link);
        }
        TCC_Suspend_Task(task, 6u, (unsigned int)SMC_Cleanup, (unsigned int)&node, suspend);
        status = node.status;
    } else {
        status = -51;
    }
    TCT_Unprotect();
    return status;
}

/* 0x00009AD0: delete Nucleus semaphore (SMCE_Delete_Semaphore). */
int SMC_Delete_Semaphore(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int preempt = 0;
    struct NuSemSusp *node;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    sem->id = 0u;
    TCT_Unprotect();
    TCT_Protect(&SMD_List_Protect);
    CSC_Remove_From_List((struct NuNode **)&SMD_Created_Semaphores_List, &sem->created);
    SMD_Total_Semaphores--;
    node = (struct NuSemSusp *)sem->susp_list;
    if (node != 0) {
        do {
            struct NuSemSusp *next;
            TCT_Protect(&TCD_System_Protect);
            node->status = -48;
            next = (struct NuSemSusp *)node->link.next;
            preempt |= TCC_Resume_Task(node->task, 6u);
            if ((struct NuSemSusp *)sem->susp_list == next)
                node = 0;
            else
                node = next;
            TCT_Set_Current_Protect(&SMD_List_Protect);
            TCT_Unprotect_Specific(&TCD_System_Protect);
        } while (node != 0);
        if (preempt != 0)
            TCT_Control_To_System();
    }
    TCT_Unprotect();
    return 0;
}

