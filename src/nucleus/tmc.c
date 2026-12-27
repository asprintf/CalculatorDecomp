/* CFLAGS: -O2 */
/* Clean-room Nucleus PLUS v1.15 tmc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x000172C4 */
void TMC_Stop_Task_Timer(unsigned int *obj)
{
    if (obj[3])
        TMC_Stop_Timer(obj);
}

/* 0x00017240: unlink timer node from active delta list g_nu_fd50. */
void TMC_Stop_Timer(unsigned int *tmr)
{
    unsigned int *next = (unsigned int *)tmr[3];
    unsigned int *head = (unsigned int *)g_nu_fd50;

    if (next != head) {
        next[1] += tmr[1];
        head = next;
    }
    if (tmr == head) {
        g_nu_fd50 = 0u;
        TMT_Disable_Timer();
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
void TMC_Timer_HISR(void)
{
    unsigned int task;

    if (g_nu_fd68 != 2u) {
        task = TMT_Retrieve_TS_Task();
        if (task == 0u)
            return;
    } else {
        TMC_Timer_Expiration();
        task = TMT_Retrieve_TS_Task();
        if (task == 0u)
            return;
    }
    g_nu_fcd8 = 1u;
    TCC_Time_Slice((unsigned char *)task);
    g_nu_fd54 = 0u;
}

/* 0x00017430: process expired software timers and reschedule next tick. */
void TMC_Timer_Expiration(void)
{
    unsigned int *head;

    TCT_Protect(&TCD_System_Protect);
    TMT_Disable_Timer();
    g_nu_fd48 = 1u;
    if (g_nu_fd50 != 0u) {
        unsigned int *t = (unsigned int *)g_nu_fd50;
        if (t[1] <= g_nu_fcec)
            t[1] = 0u;
        else
            t[1] -= g_nu_fcec;
    }
    TCT_Unprotect();
    for (;;) {
        TCT_Protect(&TCD_System_Protect);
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
            TMC_Stop_Timer(head);
            resched = *(unsigned int *)(tmr + 44);
            if (resched != 0u) {
                tmr[32] = 1u;
                TMC_Start_Timer(head, resched);
            }
            TCT_Unprotect();
            cb(arg);
        } else {
            void *task = (void *)head[2];
            TMC_Stop_Timer(head);
            TCT_Unprotect();
            TCC_Task_Timeout((unsigned char *)task);
        }
    }
    TCT_Unprotect();
    TCT_Protect(&TCD_System_Protect);
    g_nu_fd48 = 0u;
    if (g_nu_fd50 != 0u) {
        g_nu_fcec = ((unsigned int *)g_nu_fd50)[1];
        TMT_Enable_Timer(g_nu_fcec);
    }
    TCT_Unprotect();
}

/* 0x000172D4: insert software timer node into delta list and arm hardware timer. */
int TMC_Start_Timer(unsigned int *node, unsigned int time)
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
            TMT_Enable_Timer(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
        return 0;
    }
    if (g_nu_fd48 != 0u) {
        rem = cur[1];
    } else {
        unsigned int elapsed = g_nu_fcec - TMT_Read_Timer();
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
            TMT_Adjust_Timer(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
    }
    return 0;
}

