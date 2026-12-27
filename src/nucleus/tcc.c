/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 tcc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000A808: return current thread if its ID is "HISR", else NULL. */
void *nu_current_hisr(void)
{
    unsigned int *cur = (unsigned int *)g_nu_cur_thread;

    if (!cur)
        return 0;
    if (cur[3] == 0x48495352u)
        return cur;
    return 0;
}

/* 0x0000AF04: sleep current Nucleus task for the given tick count. */
void nu_sleep_task(unsigned int ticks)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    Task_Suspend(g_nu_cur_thread, 2u, 0u, 0u, ticks);
    rtos_unprotect();
}

/* 0x0000AF4C: terminate Nucleus task unconditionally. */
int nu_terminate_task(void *task)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    Task_Suspend(task, 1u, 0u, 0u, 0xFFFFFFFFu);
    rtos_unprotect();
    return 0;
}

/* 0x0000B478: remove object from Nucleus list g_nu_fb94 and clear created flag. */
int nu_delete_obj_b478(unsigned int *obj)
{
    rtos_check_stack();
    rtos_protect(&g_nu_f788);
    CSC_Remove_From_List(&g_nu_fb94, (struct NuNode *)obj);
    g_nu_f778--;
    obj[3] = 0;
    rtos_unprotect();
    return 0;
}

/* 0x0000A9C0: rotate task ready list on time-slice expiration and reset slice. */
void Task_Time_Slice(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    if (task->status == 0u && task->preempt != 0u) {
        struct NuTask *next = task->ready_next;
        if (task != next || task->priority != (unsigned char)g_nu_fc4c) {
            *task->prio_head = next;
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
        }
    }
    task->cur_slice = task->time_slice;
    rtos_unprotect();
}

/* 0x0000B518: clean-room HISR control block init and list registration. */
int Hisr_Create(unsigned char *hisr, const char *name, unsigned int entry,
                 unsigned int prio, unsigned int stack_addr, unsigned int stack_size)
{
    unsigned int i;

    rtos_check_stack();
    *(unsigned int *)(hisr + 12) = 0u;
    for (i = 0; i < 8u; i++)
        hisr[16u + i] = (unsigned char)name[i];
    *(unsigned int *)(hisr + 68) = entry;
    *(unsigned int *)(hisr + 52) = stack_size;
    *(unsigned int *)(hisr + 36) = stack_addr;
    hisr[26] = (unsigned char)(prio & 3u);
    *(unsigned int *)(hisr + 28) = 0u;
    *(unsigned int *)(hisr + 64) = 0u;
    *(unsigned int *)(hisr + 32) = 0u;
    *(unsigned int *)(hisr + 40) = 0u;
    *(unsigned int *)(hisr + 48) = stack_size;
    *(unsigned int *)(hisr + 0) = 0u;
    *(unsigned int *)(hisr + 4) = 0u;
    *(unsigned int *)(hisr + 60) = 0u;
    *(unsigned int *)(hisr + 56) = 0u;
    rtos_build_hisr_frame(hisr);
    rtos_protect(&g_nu_f788);
    *(unsigned int *)(hisr + 12) = 0x48495352u;
    CSC_Place_On_List((struct NuNode **)&g_nu_fb94, (struct NuNode *)hisr);
    g_nu_f778++;
    rtos_unprotect();
    return 0;
}

/* 0x0000A840: clean-room LISR registration / unregistration. */
int Lisr_Register(int vec, unsigned int handler, unsigned int *old_out)
{
    int rc = 0;

    rtos_check_stack();
    if (vec > 32)
        return -27;
    rtos_protect(&g_nu_fc54);
    if (!handler) {
        unsigned char slot = g_nu_fc20[vec];
        if (slot) {
            *old_out = g_nu_fb9c[slot];
            g_nu_fc20[vec] = 0u;
            g_nu_fb9c[slot] = 0u;
        } else {
            rc = -37;
        }
    } else {
        unsigned char slot = g_nu_fc20[vec];
        if (slot) {
            *old_out = g_nu_fb9c[slot];
            g_nu_fc20[vec] = slot;
            g_nu_fb9c[slot] = handler;
        } else {
            unsigned int i;
            for (i = 1u; i < 33u; i++) {
                if (g_nu_fb9c[i] == 0u)
                    break;
            }
            if (i == 33u) {
                rc = -33;
            } else {
                g_nu_fc20[vec] = (unsigned char)i;
                g_nu_fb9c[i] = handler;
                *old_out = 0u;
                if (!startup_get_boot_flag())
                    vic_set_handler(vec, vic_get_handler(vec));
            }
        }
    }
    rtos_unprotect();
    return rc;
}

/* 0x0000A970: dispatch IRQ vector handler or call default handler 0x00009814. */
void Lisr_Dispatch(unsigned int irq)
{
    unsigned char idx = g_nu_fc20[irq];

    if (idx != 0u) {
        ((void (*)(void))g_nu_fb9c[idx])();
        return;
    }
    g_nu_f784 = irq;
    if (irq != 0u)
        fatal_error_handler(4);
}

/* 0x0000AEB0: clean up current thread callback and suspend with status 11. */
void Task_Shell_Exit(void)
{
    unsigned int *cur = (unsigned int *)g_nu_fc50;

    ((void (*)(unsigned int, unsigned int))cur[92 / 4])(cur[96 / 4], cur[100 / 4]);
    rtos_protect(&g_nu_f77c);
    Task_Suspend((void *)g_nu_fc50, 11u, 0u, 0u, (unsigned int)-1);
}

/* 0x0000B158: expire task/timer notification and resume waiting task. */
void Task_Timeout(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    void *prot;
    unsigned int state;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    prot = task->susp_protect;
    if (task->signal_active)
        state = task->saved_status;
    else
        state = task->status;
    rtos_unprotect();
    if (prot)
        rtos_protect(prot);
    rtos_protect(&g_nu_f77c);
    if ((task->status == state || (task->signal_active && task->saved_status == state))
        && task->timer_active != 0u
        && task->timer_link[1] == 0u) {
        void (*cb)(unsigned int) = task->cleanup;
        task->timer_active = 0u;
        if (cb)
            cb(task->cleanup_info);
        Task_Resume(task, state);
    }
    if (prot) {
        rtos_set_protect_ptr(prot);
        rtos_release_protect(&g_nu_f77c);
    }
    rtos_unprotect();
}

/* 0x00016AC8: release active protection and suspend current task with reason 10. */
int Task_Wait_Protect(unsigned int a0, unsigned int a1, unsigned int a2)
{
    void *prot;
    void *cur;

    rtos_check_stack();
    prot = (void *)((struct NuTask *)g_nu_cur_thread)->protect[0];
    rtos_protect(&g_nu_f77c);
    if (prot) {
        rtos_release_protect(prot);
        ((struct NuTask *)g_nu_cur_thread)->susp_protect = prot;
    }
    cur = rtos_get_cur_thread();
    Task_Suspend(cur, 10u, a0, a1, a2);
    return 0;
}

/* 0x0000B29C: terminate a task control block and remove any active timer. */
int Task_Terminate(unsigned char *task_p)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    rtos_check_stack();
    if (task == (struct NuTask *)g_nu_cur_thread) {
        rtos_protect(&g_nu_f77c);
        Task_Suspend(task, 12u, 0u, 0u, (unsigned int)-1);
    } else {
        rtos_protect(&g_nu_f77c);
        while (task->status != 11u && task->status != 12u) {
            void *prot;
            unsigned int st = task->status;
            if (st == 0u) {
                Task_Suspend(task, 12u, 0u, 0u, (unsigned int)-1);
            } else {
                prot = task->susp_protect;
                rtos_unprotect();
                if (prot)
                    rtos_protect(prot);
                rtos_protect(&g_nu_f77c);
                if (task->status == st && task->susp_protect == prot) {
                    if (task->cleanup)
                        task->cleanup(task->cleanup_info);
                    task->status = 12u;
                    if (task->timer_active) {
                        nu_call_17240_if_linked(task->timer_link);
                        task->timer_active = 0u;
                    }
                }
                if (prot) {
                    rtos_release_protect(prot);
                    task->susp_protect = 0;
                }
            }
            rtos_unprotect();
            rtos_protect(&g_nu_f77c);
        }
        rtos_unprotect();
    }
    return status;
}

/* 0x0000AC8C: suspend task control block with reason, cleanup callback, and optional timeout. */
void Task_Suspend(void *task_p, unsigned int reason, unsigned int cleanup, unsigned int info, unsigned int ticks)
{
    struct NuTask *task = (struct NuTask *)task_p;

    rtos_check_stack();
    if (ticks != (unsigned int)-1) {
        task->timer_active = 1u;
        thunk_172d4(task->timer_link, (int)ticks);
    }
    while (task != (struct NuTask *)g_nu_cur_thread && task->protect[0] != 0u) {
        rtos_unprotect();
        rtos_force_protect(task);
        rtos_protect(&g_nu_f77c);
    }
    if (task->status != 0u) {
        if (reason == 1u)
            task->delayed_susp = 1u;
        return;
    }
    task->status = (unsigned char)reason;
    task->cleanup = (void (*)(unsigned int))cleanup;
    task->cleanup_info = info;
    {
        struct NuTask **head_pp = task->prio_head;
        struct NuTask *next = task->ready_next;
        if (task == next) {
            task->ready_prev = 0;
            task->ready_next = 0;
            *head_pp = 0;
            *task->prio_grp_b &= (unsigned char)(~task->prio_bit);
            if (*task->prio_grp_b == 0u)
                g_nu_fc5c &= ~task->prio_group;
            if (task->priority == (unsigned char)g_nu_fc4c) {
                if (g_nu_fc5c != 0u) {
                    int shift;
                    unsigned int idx;
                    if (g_nu_fc5c & 0xFFu) shift = 0;
                    else if (g_nu_fc5c & 0xFF00u) shift = 8;
                    else if (g_nu_fc5c & 0xFF0000u) shift = 16;
                    else shift = 24;
                    idx = (unsigned int)g_nu_prio_lut_8168[(unsigned char)(g_nu_fc5c >> shift)] + (unsigned int)shift;
                    g_nu_fc4c = (unsigned int)g_nu_prio_lut_8168[g_nu_f74c[idx]] + 8u * idx;
                } else {
                    g_nu_fc4c = 256u;
                }
            }
        } else {
            struct NuTask *prev = task->ready_prev;
            prev->ready_next = next;
            next->ready_prev = prev;
            if (task == *head_pp)
                *head_pp = next;
            task->ready_prev = 0;
            task->ready_next = 0;
        }
    }
    if (task == (struct NuTask *)g_nu_fc50) {
        if (g_nu_fc4c > 255u)
            rtos_set_cur_hisr(0);
        else
            rtos_set_cur_hisr((void *)g_nu_f794[g_nu_fc4c]);
    }
    if (task == (struct NuTask *)g_nu_cur_thread)
        rtos_relinquish();
}

/* 0x0000AF94: resume a suspended task control block and return whether preemption is needed. */
int Task_Resume(void *task_p, unsigned char reason)
{
    struct NuTask *task = (struct NuTask *)task_p;
    int status = 0;

    rtos_check_stack();
    if (task->status == reason) {
        if (!task->signal_active) {
            task->susp_protect = 0;
            task->cleanup = 0;
            task->cleanup_info = 0u;
        }
        if (task->timer_active && !task->signal_active) {
            nu_call_17240_if_linked(task->timer_link);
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
                            rtos_set_cur_hisr(task);
                            if (g_nu_cur_thread && ((struct NuTask *)g_nu_cur_thread)->id == 0x5441534Bu)
                                status = 1;
                        }
                    } else {
                        rtos_set_cur_hisr(task);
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
                nu_call_17240_if_linked(task->timer_link);
                task->timer_active = 0u;
            }
        }
    }
    return status;
}

/* 0x0000B608: create and optionally start a Nucleus task control block. */
int Task_Create(void *tcb_p, const char *name, void (*entry)(void),
                 unsigned int argc, void *argv, void *stack,
                 unsigned int stack_size, unsigned int prio,
                 unsigned int slice, unsigned int preempt, unsigned int auto_start)
{
    struct NuTask *tcb = (struct NuTask *)tcb_p;
    unsigned char p = (unsigned char)prio;
    int i;

    rtos_check_stack();
    tcb->id = 0u;
    for (i = 0; i < 8; i++)
        tcb->name[i] = name[i];
    tcb->entry = entry;
    tcb->argc = argc;
    tcb->argv = argv;
    tcb->status = 1u;
    tcb->cur_slice = slice;
    tcb->delayed_susp = 0u;
    tcb->scheduled = 0u;
    tcb->time_slice = slice;
    tcb->protect[0] = 0u;
    tcb->susp_protect = 0;
    tcb->cleanup = 0;
    tcb->cleanup_info = 0u;
    tcb->preempt = ((unsigned char)preempt == 10u) ? 1u : 0u;
    tcb->stack_start = stack;
    tcb->prio_group = 1u << (p >> 3);
    tcb->prio_grp_b = &g_nu_f74c[p >> 3];
    tcb->prio_head = (struct NuTask **)&g_nu_f794[p];
    tcb->prio_bit = (unsigned char)(1u << (p & 7u));
    tcb->stack_min = stack_size;
    tcb->stack_end = 0;
    tcb->stack_size = stack_size;
    tcb->priority = p;
    tcb->created.prev = 0;
    tcb->created.next = 0;
    tcb->ready_prev = 0;
    tcb->ready_next = 0;
    rtos_build_task_frame(tcb);
    tcb->timer_active = 0u;
    tcb->sig_8c[0] = 0u;
    tcb->sig_8c[1] = 0u;
    tcb->sig_8c[2] = 0u;
    tcb->signal_active = 0u;
    nu_list_node_init(tcb->timer_link, (unsigned int)tcb);
    rtos_protect(&g_nu_f770);
    tcb->id = 0x5441534Bu;
    CSC_Place_On_List((struct NuNode **)&g_nu_f790, &tcb->created);
    g_nu_fc60++;
    rtos_unprotect();
    if ((unsigned char)auto_start == 12u) {
        rtos_protect(&g_nu_f77c);
        if (Task_Resume(tcb, 1u) != 0)
            rtos_relinquish();
        else
            rtos_unprotect();
    }
    return 0;
}

