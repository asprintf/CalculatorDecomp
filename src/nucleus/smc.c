/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 smc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000988C: remove suspended node from owner's wait list at +0x24. */
void nu_cleanup_wait_988c(struct NuWaitNode *n)
{
    struct NuSemSusp *s = (struct NuSemSusp *)n;
    struct NuSem *sem = s->sem;
    s->status = -50;
    sem->tasks_waiting--;
    CSC_Remove_From_List(&s->sem->susp_list, &s->link);
}

/* 0x0000992C: clean-room semaphore control block init and list registration. */
int Sem_Create(unsigned char *sem_p, const char *name, unsigned int init_count, int suspend_type)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int i;

    rtos_check_stack();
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
    rtos_protect(&g_nu_f714);
    sem->id = 0x53454D41u;
    CSC_Place_On_List((struct NuNode **)&g_nu_f710, &sem->created);
    g_nu_f71c++;
    rtos_unprotect();
    return 0;
}

/* 0x000098B4: release Nucleus semaphore (SMCE_Release_Semaphore). */
int Sem_Release(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (sem->tasks_waiting) {
        struct NuSemSusp *node;

        sem->tasks_waiting--;
        node = (struct NuSemSusp *)sem->susp_list;
        CSC_Remove_From_List(&sem->susp_list, &node->link);
        node->status = 0;
        if (Task_Resume(node->task, 6u))
            rtos_relinquish();
    } else {
        sem->instances++;
    }
    rtos_unprotect();
    return 0;
}

/* 0x000099FC: obtain Nucleus semaphore (SMCE_Obtain_Semaphore). */
int Sem_Obtain(unsigned int *sem_p, unsigned int suspend)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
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
        task = (struct NuTask *)rtos_get_cur_thread();
        node.task = task;
        if (sem->fifo_suspend != 0u) {
            CSC_Place_On_List(&sem->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&sem->susp_list, &node.link);
        }
        Task_Suspend(task, 6u, (unsigned int)nu_cleanup_wait_988c, (unsigned int)&node, suspend);
        status = node.status;
    } else {
        status = -51;
    }
    rtos_unprotect();
    return status;
}

/* 0x00009AD0: delete Nucleus semaphore (SMCE_Delete_Semaphore). */
int Sem_Delete(unsigned int *sem_p)
{
    struct NuSem *sem = (struct NuSem *)sem_p;
    int preempt = 0;
    struct NuSemSusp *node;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    sem->id = 0u;
    rtos_unprotect();
    rtos_protect(&g_nu_f714);
    CSC_Remove_From_List((struct NuNode **)&g_nu_f710, &sem->created);
    g_nu_f71c--;
    node = (struct NuSemSusp *)sem->susp_list;
    if (node != 0) {
        do {
            struct NuSemSusp *next;
            rtos_protect(&g_nu_f77c);
            node->status = -48;
            next = (struct NuSemSusp *)node->link.next;
            preempt |= Task_Resume(node->task, 6u);
            if ((struct NuSemSusp *)sem->susp_list == next)
                node = 0;
            else
                node = next;
            rtos_set_protect_ptr(&g_nu_f714);
            rtos_release_protect(&g_nu_f77c);
        } while (node != 0);
        if (preempt != 0)
            rtos_relinquish();
    }
    rtos_unprotect();
    return 0;
}

