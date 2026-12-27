/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 tmc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x000172C4 */
void nu_call_17240_if_linked(unsigned int *obj)
{
    if (obj[3])
        Timer_Unlink(obj);
}

/* 0x00017240: unlink timer node from active delta list g_nu_fd50. */
void Timer_Unlink(unsigned int *tmr)
{
    unsigned int *next = (unsigned int *)tmr[3];
    unsigned int *head = (unsigned int *)g_nu_fd50;

    if (next != head) {
        next[1] += tmr[1];
        head = next;
    }
    if (tmr == head) {
        g_nu_fd50 = 0u;
        rtos_expire_timer(tmr);
    } else {
        unsigned int *prev = (unsigned int *)tmr[4];
        prev[3] = (unsigned int)head;
        next[4] = (unsigned int)prev;
        if ((unsigned int *)g_nu_fd50 == tmr)
            g_nu_fd50 = (unsigned int)next;
    }
    tmr[4] = 0u;
    tmr[3] = 0u;
}

/* 0x00017570: SYSTEM H timer HISR entry — expire delta timers and run task time-slice rotation. */
void Timer_Hisr_Entry(void)
{
    unsigned int task;

    if (g_nu_fd68 != 2u) {
        task = rtos_get_active_timer();
        if (task == 0u)
            return;
    } else {
        Timer_Process_Expired();
        task = rtos_get_active_timer();
        if (task == 0u)
            return;
    }
    g_nu_fcd8 = 1u;
    Task_Time_Slice((unsigned char *)task);
    g_nu_fd54 = 0u;
}

/* 0x00017430: process expired software timers and reschedule next tick. */
void Timer_Process_Expired(void)
{
    unsigned int *head;

    rtos_protect(&g_nu_f77c);
    rtos_expire_timer(0);
    g_nu_fd48 = 1u;
    if (g_nu_fd50 != 0u) {
        unsigned int *t = (unsigned int *)g_nu_fd50;
        if (t[1] <= g_nu_fcec)
            t[1] = 0u;
        else
            t[1] -= g_nu_fcec;
    }
    rtos_unprotect();
    for (;;) {
        rtos_protect(&g_nu_f77c);
        head = (unsigned int *)g_nu_fd50;
        if (!head || head[1] != 0u)
            break;
        if (head[0] == 1u) {
            unsigned char *tmr = (unsigned char *)head[2];
            void (*cb)(unsigned int) = *(void (**)(unsigned int))(tmr + 24);
            unsigned int arg = *(unsigned int *)(tmr + 28);
            unsigned int resched;
            tmr[32] = 0u;
            *(unsigned int *)(tmr + 36) = *(unsigned int *)(tmr + 36) + 1u;
            Timer_Unlink(head);
            resched = *(unsigned int *)(tmr + 44);
            if (resched != 0u) {
                tmr[32] = 1u;
                Timer_Insert(head, resched);
            }
            rtos_unprotect();
            cb(arg);
        } else {
            void *task = (void *)head[2];
            Timer_Unlink(head);
            rtos_unprotect();
            Task_Timeout((unsigned char *)task);
        }
    }
    rtos_unprotect();
    rtos_protect(&g_nu_f77c);
    g_nu_fd48 = 0u;
    if (g_nu_fd50 != 0u) {
        g_nu_fcec = ((unsigned int *)g_nu_fd50)[1];
        rtos_start_timer(g_nu_fcec);
    }
    rtos_unprotect();
}

/* 0x000172D4: insert software timer node into delta list and arm hardware timer. */
int Timer_Insert(unsigned int *node, unsigned int time)
{
    unsigned int *cur = (unsigned int *)g_nu_fd50;
    unsigned int rem;

    if (!cur) {
        node[3] = (unsigned int)node;
        node[4] = (unsigned int)node;
        g_nu_fd50 = (unsigned int)node;
        g_nu_fcec = time;
        node[1] = time;
        if (time != 0u)
            rtos_start_timer(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
        return 0;
    }
    if (g_nu_fd48 != 0u) {
        rem = cur[1];
    } else {
        unsigned int elapsed = g_nu_fcec - rtos_get_timer_val();
        g_nu_fcec -= elapsed;
        if (elapsed >= cur[1]) {
            rem = 0u;
            cur[1] = 0u;
        } else {
            rem = cur[1] - elapsed;
            cur[1] = rem;
        }
    }
    while (time >= rem) {
        cur = (unsigned int *)cur[3];
        time -= rem;
        if (cur == (unsigned int *)g_nu_fd50)
            goto insert;
        rem = cur[1];
    }
    cur[1] = rem - time;
    if (cur == (unsigned int *)g_nu_fd50)
        g_nu_fd50 = (unsigned int)node;
insert:
    node[3] = (unsigned int)cur;
    node[4] = cur[4];
    node[1] = time;
    ((unsigned int *)cur[4])[3] = (unsigned int)node;
    cur[4] = (unsigned int)node;
    if (g_nu_fd48 == 0u && ((unsigned int *)g_nu_fd50)[1] <= g_nu_fcec) {
        g_nu_fcec = ((unsigned int *)g_nu_fd50)[1];
        if (g_nu_fcec != 0u)
            rtos_update_timer_min(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
    }
    return 0;
}

