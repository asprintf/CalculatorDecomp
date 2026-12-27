/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 pmc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x00016DB0: remove suspended node from owner's wait list at +0x38. */
void nu_cleanup_wait_16db0(struct NuWaitNode *n)
{
    struct NuPartSusp *s = (struct NuPartSusp *)n;
    struct NuPartPool *pool = s->pool;
    s->status = -50;
    s->ret_ptr = 0;
    pool->tasks_waiting--;
    CSC_Remove_From_List(&s->pool->susp_list, &s->link);
}

/* 0x00016FB8: allocate block from fixed-size partition pool, optionally suspending. */
int Part_Allocate(unsigned char *pool_p, void **out, int suspend)
{
    struct NuPartPool *pool = (struct NuPartPool *)pool_p;
    unsigned int avail;
    int status;

    rtos_check_stack();
    rtos_protect(&g_nu_f77c);
    avail = pool->available;
    if (avail != 0u) {
        unsigned int *blk = (unsigned int *)pool->available_list;
        pool->available = avail - 1u;
        pool->allocated = pool->allocated + 1u;
        pool->available_list = (void *)blk[0];
        blk[0] = 0u;
        *out = blk + 2;
        status = 0;
    } else if (suspend != 0) {
        struct NuPartSusp wait_rec;
        struct NuTask *cur;
        wait_rec.pool = pool;
        wait_rec.link.next = 0;
        wait_rec.link.prev = 0;
        pool->tasks_waiting++;
        cur = (struct NuTask *)rtos_get_cur_thread();
        wait_rec.task = cur;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &wait_rec.link);
        } else {
            wait_rec.link.priority = cur->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &wait_rec.link);
        }
        Task_Suspend(cur, 8u, 0x00016DB0u, (unsigned int)&wait_rec, (unsigned int)suspend);
        status = wait_rec.status;
        *out = wait_rec.ret_ptr;
    } else {
        status = -34;
    }
    rtos_unprotect();
    return status;
}

