/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS partition deallocation helper reconstructed from disassembly. */

#include "nucleus.h"

struct NuPartPool {
    struct NuNode created;       /* +0x00 (12 B w/ trailing pad) */
    unsigned int id;             /* +0x0C */
    char name[8];                /* +0x10 */
    unsigned int pad_18[3];      /* +0x18 */
    unsigned int available;      /* +0x24 */
    unsigned int allocated;      /* +0x28 */
    void *available_list;        /* +0x2C */
    unsigned char fifo_suspend;  /* +0x30 */
    unsigned char pad_31[3];     /* +0x31 */
    unsigned int tasks_waiting;  /* +0x34 */
    struct NuNode *susp_list;    /* +0x38 */
};

struct NuPartSusp {
    struct NuNode link;          /* +0x00 (priority at +0x08) */
    struct NuPartPool *pool;     /* +0x0C */
    void *task;                  /* +0x10 */
    void *ret_ptr;               /* +0x14 */
    int status;                  /* +0x18 */
};

extern void CSC_Remove_From_List(struct NuNode **head, struct NuNode *node);
extern int Task_Resume(void *task, unsigned int reason);
extern void rtos_relinquish(void);

/* 0x00016DE0: deallocate block to fixed-size partition pool and wake first waiter. */
int Part_Deallocate(void *ptr)
{
    unsigned int *hdr = (unsigned int *)((unsigned char *)ptr - 8u);
    struct NuPartPool *pool;

    rtos_check_stack();
    pool = (struct NuPartPool *)hdr[1];
    rtos_protect(&g_nu_f77c);
    if (pool->tasks_waiting != 0u) {
        struct NuPartSusp *wait;
        pool->tasks_waiting--;
        wait = (struct NuPartSusp *)pool->susp_list;
        CSC_Remove_From_List(&pool->susp_list, &wait->link);
        wait->status = 0;
        wait->ret_ptr = ptr;
        if (Task_Resume(wait->task, 8u) != 0)
            rtos_relinquish();
    } else {
        pool->available++;
        pool->allocated--;
        hdr[0] = (unsigned int)pool->available_list;
        pool->available_list = hdr;
    }
    rtos_unprotect();
    return 0;
}
