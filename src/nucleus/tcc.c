/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus PLUS v1.15 tcc.c reconstruction. */

#include "nu_internal.h"

/* 0x0000A808: return current thread if its ID is "HISR", else NULL. */
void *TCC_Current_HISR_Pointer(void)
{
    unsigned int *cur = (unsigned int *)TCD_Current_Thread;

    if (!cur)
        return 0;
    if (cur[3] == 0x48495352u)
        return cur;
    return 0;
}

/* 0x0000AF04: sleep current Nucleus task for the given tick count. */
void TCC_Task_Sleep(unsigned int ticks)
{
    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    TCC_Suspend_Task(TCD_Current_Thread, 2u, 0u, 0u, ticks);
    TCT_Unprotect();
}

/* 0x0000AF4C: terminate Nucleus task unconditionally. */
int TCC_Suspend_Service(void *task)
{
    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    TCC_Suspend_Task(task, 1u, 0u, 0u, 0xFFFFFFFFu);
    TCT_Unprotect();
    return 0;
}

/* 0x0000B478: remove object from Nucleus list TCD_Created_HISRs_List and clear created flag. */
int TCC_Delete_HISR(unsigned int *obj)
{
    TCT_Check_Stack();
    TCT_Protect(&TCD_HISR_Protect);
    CSC_Remove_From_List(&TCD_Created_HISRs_List, (struct NuNode *)obj);
    TCD_Total_HISRs--;
    obj[3] = 0;
    TCT_Unprotect();
    return 0;
}

/* 0x0000A9C0: rotate task ready list on time-slice expiration and reset slice. */
void TCC_Time_Slice(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (task->status == 0u && task->preempt != 0u) {
        struct NuTask *next = task->ready_next;
        if (task != next || task->priority != (unsigned char)g_nu_fc4c) {
            *task->prio_head = next;
            TCT_Set_Execute_Task((void *)g_nu_f794[g_nu_fc4c]);
        }
    }
    task->cur_slice = task->time_slice;
    TCT_Unprotect();
}

/* 0x0000B518: HISR control block init and list registration. */
int TCC_Create_HISR(unsigned char *hisr_p, const char *name, unsigned int entry,
                 unsigned int prio, unsigned int stack_addr, unsigned int stack_size)
{
    struct NuHisr *hisr = (struct NuHisr *)hisr_p;
    int i;

    TCT_Check_Stack();
    hisr->id = 0u;
    for (i = 0; i < 8; i++)
        hisr->name[i] = name[i];
    hisr->entry = (void (*)(void))entry;
    hisr->scheduled = 0u;
    hisr->activations = 0u;
    hisr->cur_slice = 0u;
    hisr->stack_start = (void *)stack_addr;
    hisr->stack_end = 0;
    hisr->stack_size = stack_size;
    hisr->stack_min = stack_size;
    hisr->priority = (unsigned char)(prio & 3u);
    hisr->created.prev = 0;
    hisr->created.next = 0;
    hisr->active_next = 0;
    hisr->cur_protect = 0;
    TCT_Build_HISR_Stack(hisr);
    TCT_Protect(&TCD_HISR_Protect);
    hisr->id = 0x48495352u;
    CSC_Place_On_List(&TCD_Created_HISRs_List, &hisr->created);
    TCD_Total_HISRs++;
    TCT_Unprotect();
    return 0;
}

/* 0x0000A840: LISR registration / unregistration. */
int TCC_Register_LISR(int vec, unsigned int handler, unsigned int *old_out)
{
    int rc = 0;
    int i;
    unsigned char slot;

    TCT_Check_Stack();
    if (vec > 32)
        return -27;
    TCT_Protect(&g_nu_fc54);
    /* Tested as a pointer: GCC predicts non-null pointers, which fixes the block order. */
    if ((void *)handler != 0) {
        slot = g_nu_fc20[vec];
        if (slot) {
            *old_out = g_nu_fb9c[slot];
            g_nu_fb9c[slot] = handler;
            g_nu_fc20[vec] = slot;
        } else {
            i = 1;
            while (i <= 32 && g_nu_fb9c[i] != 0u)
                i++;
            if (i <= 32) {
                g_nu_fb9c[i] = handler;
                g_nu_fc20[vec] = (unsigned char)i;
                *old_out = 0u;
                if (!startup_get_boot_flag())
                    vic_set_handler(vec, vic_get_handler(vec));
            } else {
                rc = -33;
            }
        }
    } else {
        slot = g_nu_fc20[vec];
        if (slot) {
            g_nu_fc20[vec] = 0u;
            *old_out = g_nu_fb9c[slot];
            g_nu_fb9c[slot] = 0u;
        } else {
            rc = -37;
        }
    }
    TCT_Unprotect();
    return rc;
}

/* 0x0000A970: dispatch IRQ vector handler or call default handler 0x00009814. */
void TCC_Dispatch_LISR(unsigned int irq)
{
    if (g_nu_fc20[irq] != 0u) {
        ((void (*)(unsigned int))g_nu_fb9c[g_nu_fc20[irq]])(irq);
    } else {
        g_nu_f784 = irq;
        if (irq != 0u)
            fatal_error_handler(4);
    }
}

/* 0x0000AEB0: clean up current thread callback and suspend with status 11. */
void TCC_Task_Shell(void)
{
    unsigned int *cur = (unsigned int *)g_nu_fc50;

    ((void (*)(unsigned int, unsigned int))cur[92 / 4])(cur[96 / 4], cur[100 / 4]);
    TCT_Protect(&TCD_System_Protect);
    TCC_Suspend_Task((void *)g_nu_fc50, 11u, 0u, 0u, (unsigned int)-1);
}

/* 0x0000B158: expire task/timer notification and resume waiting task. */
void TCC_Task_Timeout(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    void *prot;
    unsigned int state;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    prot = task->susp_protect;
    if (task->signal_active)
        state = task->saved_status;
    else
        state = task->status;
    TCT_Unprotect();
    if (prot)
        TCT_Protect(prot);
    TCT_Protect(&TCD_System_Protect);
    if ((task->status == state || (task->signal_active && task->saved_status == state))
        && task->timer_active != 0u
        && task->timer_link[1] == 0u) {
        void (*cb)(unsigned int) = task->cleanup;
        task->timer_active = 0u;
        if (cb)
            cb(task->cleanup_info);
        TCC_Resume_Task(task, state);
    }
    if (prot) {
        TCT_Set_Current_Protect(prot);
        TCT_Unprotect_Specific(&TCD_System_Protect);
    }
    TCT_Unprotect();
}

/* 0x00016AC8: release active protection and suspend current task with reason 10. */
int IOC_Suspend_Driver(unsigned int a0, unsigned int a1, unsigned int a2)
{
    void *prot;
    void *cur;

    TCT_Check_Stack();
    prot = ((struct NuTask *)TCD_Current_Thread)->cur_protect;
    TCT_Protect(&TCD_System_Protect);
    if (prot) {
        TCT_Unprotect_Specific(prot);
        ((struct NuTask *)TCD_Current_Thread)->susp_protect = prot;
    }
    cur = TCT_Current_Thread();
    TCC_Suspend_Task(cur, 10u, a0, a1, a2);
    return 0;
}

/* 0x0000B29C: terminate a task control block and remove any active timer. */
int TCC_Terminate_Task(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    TCT_Check_Stack();
    if (task == (struct NuTask *)TCD_Current_Thread) {
        TCT_Protect(&TCD_System_Protect);
        TCC_Suspend_Task(task, 12u, 0u, 0u, (unsigned int)-1);
    } else {
        TCT_Protect(&TCD_System_Protect);
        while (task->status != 11u && task->status != 12u) {
            void *prot;
            unsigned int st = task->status;
            if (st == 0u) {
                TCC_Suspend_Task(task, 12u, 0u, 0u, (unsigned int)-1);
                TCT_Unprotect();
            } else {
                prot = task->susp_protect;
                TCT_Unprotect();
                if (prot)
                    TCT_Protect(prot);
                TCT_Protect(&TCD_System_Protect);
                if (task->status == st && task->susp_protect == prot) {
                    if (task->cleanup)
                        task->cleanup(task->cleanup_info);
                    task->status = 12u;
                    if (task->timer_active) {
                        TMC_Stop_Task_Timer(task->timer_link);
                        task->timer_active = 0u;
                    }
                }
                if (prot) {
                    TCT_Unprotect_Specific(prot);
                    task->susp_protect = 0;
                }
                TCT_Unprotect();
            }
            TCT_Protect(&TCD_System_Protect);
        }
        TCT_Unprotect();
    }
    return status;
}

/* 0x0000AC8C: suspend task control block with reason, cleanup callback, and optional timeout. */
void TCC_Suspend_Task(void *task_p, unsigned int reason, unsigned int cleanup, unsigned int info, unsigned int ticks)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int grp;
    unsigned int bits;
    struct NuTask *other;

    TCT_Check_Stack();
    if (ticks != (unsigned int)-1) {
        task->timer_active = 1u;
        thunk_tmc_start_timer(task->timer_link, (int)ticks);
    }
    if (task != (struct NuTask *)TCD_Current_Thread) {
        do {
            if (task->cur_protect) {
                TCT_Unprotect();
                TCT_Protect_Switch(task);
                TCT_Protect(&TCD_System_Protect);
            }
        } while (task->cur_protect);
    }
    if (task->status == 0u) {
        task->status = (unsigned char)reason;
        task->cleanup = (void (*)(unsigned int))cleanup;
        task->cleanup_info = info;
        other = task->ready_next;
        if (task == other) {
            task->ready_next = 0;
            task->ready_prev = 0;
            *task->prio_head = 0;
            *task->prio_grp_b = *task->prio_grp_b & ~task->prio_bit;
            if (*task->prio_grp_b == 0u)
                g_nu_fc5c &= ~task->prio_group;
            if (task->priority == (unsigned char)g_nu_fc4c) {
                if (g_nu_fc5c == 0u) {
                    g_nu_fc4c = 256;
                } else {
                    if (g_nu_fc5c & 0xFFu)
                        grp = 0;
                    else if (g_nu_fc5c & 0xFF00u)
                        grp = 8;
                    else if (g_nu_fc5c & 0xFF0000u)
                        grp = 16;
                    else
                        grp = 24;
                    grp += g_nu_prio_lut_8168[(int)((g_nu_fc5c >> grp) & 0xFFu)];
                    bits = g_nu_f74c[grp];
                    g_nu_fc4c = (grp << 3) + g_nu_prio_lut_8168[bits];
                }
            }
        } else {
            task->ready_prev->ready_next = task->ready_next;
            task->ready_next->ready_prev = task->ready_prev;
            other = *task->prio_head;
            if (task == other)
                *task->prio_head = task->ready_next;
            task->ready_next = 0;
            task->ready_prev = 0;
        }
        other = (struct NuTask *)g_nu_fc50;
        if (task == other) {
            if (g_nu_fc4c < 256)
                TCT_Set_Execute_Task((void *)g_nu_f794[g_nu_fc4c]);
            else
                TCT_Set_Execute_Task(0);
        }
        if (task == (struct NuTask *)TCD_Current_Thread)
            TCT_Control_To_System();
    } else {
        if (reason == 1u)
            task->delayed_susp = 1u;
    }
}

/* 0x0000AF94: resume a suspended task control block and return whether preemption is needed. */
int TCC_Resume_Task(void *task_p, unsigned char reason)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    TCT_Check_Stack();
    if (task->status == reason) {
        if (!task->signal_active) {
            task->susp_protect = 0;
            task->cleanup = 0;
            task->cleanup_info = 0u;
        }
        if (task->timer_active && !task->signal_active) {
            TMC_Stop_Task_Timer(task->timer_link);
            task->timer_active = 0u;
        }
        if (task->delayed_susp) {
            task->status = 1u;
            task->delayed_susp = 0u;
        } else {
            struct NuTask **head_pp = task->prio_head;
            struct NuTask *head;
            task->status = 0u;
            head = *head_pp;
            if (head) {
                struct NuTask *tail = head->ready_prev;
                task->ready_prev = tail;
                tail->ready_next = task;
                task->ready_next = head;
                head->ready_prev = task;
            } else {
                task->ready_prev = task;
                task->ready_next = task;
                *head_pp = task;
                g_nu_fc5c |= task->prio_group;
                *task->prio_grp_b |= task->prio_bit;
                if ((int)task->priority < g_nu_fc4c) {
                    g_nu_fc4c = (int)task->priority;
                    if (g_nu_fc50) {
                        if (((struct NuTask *)g_nu_fc50)->preempt || g_nu_fcb4 == 1u) {
                            TCT_Set_Execute_Task(task);
                            if (TCD_Current_Thread && ((struct NuTask *)TCD_Current_Thread)->id == 0x5441534Bu)
                                status = 1;
                        }
                    } else {
                        TCT_Set_Execute_Task(task);
                    }
                }
            }
        }
    } else {
        if (reason == 1u)
            task->delayed_susp = 0u;
        if (task->saved_status == reason && task->signal_active) {
            task->saved_status = 0u;
            if (task->timer_active) {
                TMC_Stop_Task_Timer(task->timer_link);
                task->timer_active = 0u;
            }
        }
    }
    return status;
}

/* 0x0000B608: create and optionally start a Nucleus task control block. */
int TCC_Create_Task(void *tcb_p, const char *name, void (*entry)(void),
                 unsigned int argc, void *argv, void *stack,
                 unsigned int stack_size, unsigned char prio,
                 unsigned int slice, unsigned char preempt, unsigned char auto_start)
{
    struct NuTask *tcb = (struct NuTask *)tcb_p;
    int status = 0;
    int i;

    TCT_Check_Stack();
    tcb->id = 0u;
    for (i = 0; i < 8; i++)
        tcb->name[i] = name[i];
    tcb->entry = entry;
    tcb->argc = argc;
    tcb->argv = argv;
    tcb->status = 1u;
    tcb->delayed_susp = 0u;
    tcb->scheduled = 0u;
    tcb->time_slice = slice;
    tcb->cur_slice = slice;
    tcb->cur_protect = 0;
    tcb->susp_protect = 0;
    tcb->cleanup = 0;
    tcb->cleanup_info = 0u;
    if (preempt == 10u)
        tcb->preempt = 1u;
    else
        tcb->preempt = 0u;
    tcb->stack_start = stack;
    tcb->stack_end = 0;
    tcb->stack_size = stack_size;
    tcb->stack_min = stack_size;
    tcb->priority = prio;
    tcb->prio_head = (struct NuTask **)&g_nu_f794[prio];
    tcb->prio_bit = (unsigned char)(1u << (prio & 7u));
    prio = prio >> 3;
    tcb->prio_group = 1u << prio;
    tcb->prio_grp_b = &g_nu_f74c[prio];
    tcb->created.prev = 0;
    tcb->created.next = 0;
    tcb->ready_prev = 0;
    tcb->ready_next = 0;
    TCT_Build_Task_Stack(tcb);
    tcb->signals = 0u;
    tcb->enabled_signals = 0u;
    tcb->signal_handler = 0;
    tcb->signal_active = 0u;
    tcb->timer_active = 0u;
    TMC_Init_Task_Timer(tcb->timer_link, (unsigned int)tcb);
    TCT_Protect(&g_nu_f770);
    tcb->id = 0x5441534Bu;
    CSC_Place_On_List((struct NuNode **)&g_nu_f790, &tcb->created);
    g_nu_fc60++;
    TCT_Unprotect();
    if (auto_start == 12u) {
        TCT_Protect(&TCD_System_Protect);
        if (TCC_Resume_Task(tcb, 1u) != 0)
            TCT_Control_To_System();
        else
            TCT_Unprotect();
    }
    return status;
}

/* 0x0000A7D0: return current thread if its ID is "TASK", else NULL. */
void *TCC_Current_Task_Pointer(void)
{
    struct NuTask *cur = (struct NuTask *)TCD_Current_Thread;

    if (!cur)
        return 0;
    if (cur->id == 0x5441534Bu)
        return cur;
    return 0;
}

/* 0x0000AA48: run a task's signal handler until no enabled signal is pending, then
 * suspend the task again if it was not running when the signal arrived. */
void TCC_Signal_Shell(void)
{
    struct NuTask *task;
    unsigned int signals;
    int grp;
    unsigned int bits;

    TCT_Check_Stack();
    task = (struct NuTask *)TCD_Current_Thread;
    TCT_Protect(&TCD_System_Protect);
    while (task->signals & task->enabled_signals) {
        signals = task->signals;
        task->signals = 0u;
        TCT_Unprotect();
        if (task->signal_handler)
            task->signal_handler(signals);
        TCT_Protect(&TCD_System_Protect);
    }
    task->signal_active = 0u;
    if (task->saved_stack_ptr) {
        if (task->saved_status != 0u) {
            task->status = task->saved_status;
            if (task->ready_next == task) {
                task->ready_next = 0;
                task->ready_prev = 0;
                *task->prio_head = 0;
                *task->prio_grp_b = *task->prio_grp_b & ~task->prio_bit;
                if (*task->prio_grp_b == 0u)
                    g_nu_fc5c &= ~task->prio_group;
                if (task->priority == (unsigned char)g_nu_fc4c) {
                    if (g_nu_fc5c == 0u) {
                        g_nu_fc4c = 256;
                    } else {
                        if (g_nu_fc5c & 0xFFu)
                            grp = 0;
                        else if (g_nu_fc5c & 0xFF00u)
                            grp = 8;
                        else if (g_nu_fc5c & 0xFF0000u)
                            grp = 16;
                        else
                            grp = 24;
                        grp += g_nu_prio_lut_8168[(int)((g_nu_fc5c >> grp) & 0xFFu)];
                        bits = g_nu_f74c[grp];
                        g_nu_fc4c = (grp << 3) + g_nu_prio_lut_8168[bits];
                    }
                }
            } else {
                task->ready_prev->ready_next = task->ready_next;
                task->ready_next->ready_prev = task->ready_prev;
                if (*task->prio_head == task)
                    *task->prio_head = task->ready_next;
                task->ready_next = 0;
                task->ready_prev = 0;
            }
            if (g_nu_fc4c < 256)
                TCT_Set_Execute_Task((void *)g_nu_f794[g_nu_fc4c]);
            else
                TCT_Set_Execute_Task(0);
        }
        TCT_Signal_Exit();
    }
    TCT_Unprotect();
}

/* 0x0000AC18: move the running task behind the other ready tasks of its priority. */
void TCC_Relinquish(void)
{
    struct NuTask *task;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    task = (struct NuTask *)TCD_Current_Thread;
    if (task->ready_next != task || task->priority != (unsigned char)g_nu_fc4c) {
        *task->prio_head = task->ready_next;
        TCT_Set_Execute_Task((void *)g_nu_f794[g_nu_fc4c]);
        TCT_Control_To_System();
    }
    TCT_Unprotect();
}

/* 0x0000B224: resume a task that was suspended unconditionally (NU_PURE_SUSPEND). */
int TCC_Resume_Service(void *task)
{
    void *prot;

    TCT_Check_Stack();
    if (TCD_Current_Thread)
        prot = ((struct NuTask *)TCD_Current_Thread)->cur_protect;
    else
        prot = 0;
    TCT_Protect(&TCD_System_Protect);
    if (TCC_Resume_Task(task, 1u))
        TCT_Control_To_System();
    if (prot) {
        TCT_Set_Current_Protect(prot);
        TCT_Unprotect_Specific(&TCD_System_Protect);
    } else {
        TCT_Unprotect();
    }
    return 0;
}

/* 0x0000B400: give a finished or terminated task new arguments and a fresh stack. */
int TCC_Reset_Task(void *task_p, unsigned int argc, void *argv)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    if (task->status == 11u || task->status == 12u) {
        status = 0;
        task->argc = argc;
        task->argv = argv;
        task->status = 1u;
        task->delayed_susp = 0u;
        task->scheduled = 0u;
        task->stack_min = task->stack_size;
        TCT_Build_Task_Stack(task);
    } else {
        status = -38;
    }
    TCT_Unprotect();
    return status;
}

/* 0x0000B4C8: remove a task from the list of created tasks and clear its ID. */
int TCC_Delete_Task(void *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;

    TCT_Check_Stack();
    TCT_Protect(&g_nu_f770);
    CSC_Remove_From_List((struct NuNode **)&g_nu_f790, &task->created);
    g_nu_fc60--;
    task->id = 0u;
    TCT_Unprotect();
    return 0;
}

/* 0x00016B38: resume a task suspended by an I/O driver, keeping the caller's protection. */
int IOC_Resume_Driver(void *task)
{
    void *prot;

    TCT_Check_Stack();
    prot = ((struct NuTask *)TCD_Current_Thread)->cur_protect;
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
