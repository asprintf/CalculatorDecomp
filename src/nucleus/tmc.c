/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus PLUS v1.15 tmc.c reconstruction. */

#include "nu_internal.h"

/* Active timer, linked into a circular delta list. */
struct NuTimer {
    unsigned int type;         /* +0x00 (1 = application timer, else task timer) */
    unsigned int remaining;    /* +0x04 (ticks after the previous entry) */
    void *info;                /* +0x08 */
    struct NuTimer *next;      /* +0x0C */
    struct NuTimer *prev;      /* +0x10 */
};

/* 0x000172C4 */
void TMC_Stop_Task_Timer(unsigned int *obj)
{
    if (obj[3])
        TMC_Stop_Timer(obj);
}

/* 0x00017240: unlink timer node from active delta list g_nu_fd50. */
void TMC_Stop_Timer(unsigned int *tmr_p)
{
    struct NuTimer *tmr = (struct NuTimer *)tmr_p;

    if (tmr->next != g_nu_fd50)
        tmr->next->remaining = tmr->next->remaining + tmr->remaining;
    if (tmr->next == tmr) {
        g_nu_fd50 = 0;
        TMT_Disable_Timer();
    } else {
        tmr->prev->next = tmr->next;
        tmr->next->prev = tmr->prev;
        if (g_nu_fd50 == tmr)
            g_nu_fd50 = tmr->next;
    }
    tmr->next = 0;
    tmr->prev = 0;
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
void TMC_Start_Timer(unsigned int *node_p, unsigned int time)
{
    struct NuTimer *node = (struct NuTimer *)node_p;
    struct NuTimer *cur;
    unsigned int elapsed;
    int done;

    if (g_nu_fd50 != 0) {
        cur = g_nu_fd50;
        if (g_nu_fd48 == 0u) {
            elapsed = g_nu_fcec - TMT_Read_Timer();
            g_nu_fcec = g_nu_fcec - elapsed;
            if (elapsed < cur->remaining)
                cur->remaining = cur->remaining - elapsed;
            else
                cur->remaining = 0u;
        }
        done = 0;
        do {
            if (time < cur->remaining) {
                cur->remaining = cur->remaining - time;
                if (cur == g_nu_fd50)
                    g_nu_fd50 = node;
                done = 1;
            } else {
                time = time - cur->remaining;
                cur = cur->next;
                if (cur == g_nu_fd50)
                    done = 1;
            }
        } while (!done);
        node->next = cur;
        node->prev = cur->prev;
        node->remaining = time;
        cur->prev->next = node;
        cur->prev = node;
        if (g_nu_fd48 == 0u && g_nu_fd50->remaining <= g_nu_fcec) {
            g_nu_fcec = g_nu_fd50->remaining;
            if (g_nu_fcec != 0u)
                TMT_Adjust_Timer(g_nu_fcec);
            else
                g_nu_fd68 = 2u;
        }
    } else {
        node->next = node;
        node->prev = node;
        g_nu_fd50 = node;
        g_nu_fcec = time;
        node->remaining = time;
        if (time != 0u)
            TMT_Enable_Timer(g_nu_fcec);
        else
            g_nu_fd68 = 2u;
    }
}

