/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus timer component. */

#include "nucleus/nucleus.h"
#include "nu_internal.h"

/* Active timer, linked into a circular delta list. */
struct NuTimer {
    unsigned int type;         /* +0x00 (1 = application timer, else task timer) */
    unsigned int remaining;    /* +0x04 (ticks after the previous entry) */
    void *info;                /* +0x08 */
    struct NuTimer *next;      /* +0x0C */
    struct NuTimer *prev;      /* +0x10 */
};

struct NuAppTimer {
    struct NuNode created;         /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;               /* +0x0C */
    char name[8];                  /* +0x10 */
    void (*routine)(unsigned int); /* +0x18 */
    unsigned int expiration_id;    /* +0x1C */
    unsigned char enabled;         /* +0x20 */
    unsigned char pad_21[3];       /* +0x21 */
    unsigned int expirations;      /* +0x24 */
    unsigned int initial_time;     /* +0x28 */
    unsigned int resched_time;     /* +0x2C */
    struct NuTimer timer;          /* +0x30 */
};

/* unlink timer node from active delta list g_nu_fd50. */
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

void TMC_Stop_Task_Timer(unsigned int *obj)
{
    if (obj[3])
        TMC_Stop_Timer(obj);
}

/* insert software timer node into delta list and arm hardware timer. */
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

/* process expired software timers and reschedule next tick. */
void TMC_Timer_Expiration(void)
{
    struct NuTimer *tmr;
    struct NuAppTimer *app;
    int idle;
    int kind = 0;
    void *task = 0;
    unsigned int arg = 0;
    void (*callback)(unsigned int) = 0;

    TCT_Protect(&TCD_System_Protect);
    TMT_Disable_Timer();
    g_nu_fd48 = 1u;
    tmr = g_nu_fd50;
    if (tmr) {
        if (tmr->remaining > g_nu_fcec)
            tmr->remaining = tmr->remaining - g_nu_fcec;
        else
            tmr->remaining = 0u;
    }
    TCT_Unprotect();
    idle = 0;
    do {
        TCT_Protect(&TCD_System_Protect);
        tmr = g_nu_fd50;
        if (tmr && tmr->remaining == 0u) {
            if (tmr->type == 1u) {
                kind = 1;
                app = (struct NuAppTimer *)tmr->info;
                app->expirations++;
                arg = app->expiration_id;
                callback = app->routine;
                app->enabled = 0u;
                TMC_Stop_Timer((unsigned int *)tmr);
                if (app->resched_time) {
                    app->enabled = 1u;
                    TMC_Start_Timer((unsigned int *)tmr, app->resched_time);
                }
            } else {
                kind = 2;
                TMC_Stop_Timer((unsigned int *)tmr);
                task = tmr->info;
            }
        } else {
            idle = 1;
        }
        TCT_Unprotect();
        if (!idle) {
            if (kind == 1)
                callback(arg);
            else
                TCC_Task_Timeout((unsigned char *)task);
        }
    } while (!idle);
    TCT_Protect(&TCD_System_Protect);
    g_nu_fd48 = 0u;
    if (g_nu_fd50) {
        g_nu_fcec = g_nu_fd50->remaining;
        TMT_Enable_Timer(g_nu_fcec);
    }
    TCT_Unprotect();
}

/* SYSTEM H timer HISR entry — expire delta timers and run task time-slice rotation. */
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

void thunk_tmc_start_timer(unsigned int *node, unsigned int time) { TMC_Start_Timer(node, time); }
