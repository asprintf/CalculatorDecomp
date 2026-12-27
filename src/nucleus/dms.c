/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 dms.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x000176D8: allocate aligned block from Nucleus dynamic pool (DMCE_Allocate_Aligned_Memory). */
int Dyn_Allocate_Aligned(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int align, unsigned int suspend)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    unsigned int req;
    unsigned int al;
    struct NuDynBlk *start;
    struct NuDynBlk *cur;
    unsigned int avail = 0u;
    unsigned int pad = 0u;
    int status;

    rtos_check_stack();
    req = pool->min_alloc;
    if (req <= size)
        req = (size + 3u) & ~3u;
    rtos_protect(pool->protect);
    start = pool->search_ptr;
    al = (align + 3u) & ~3u;
    cur = start;
    do {
        avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur->free != 0u) {
                unsigned int data = (unsigned int)((unsigned char *)cur + 16u);

                if (data % al == 0u) {
                    pad = 0u;
                } else {
                    pad = ((data + al - 1u) / al) * al - data;
                    if (pad < pool->min_alloc + 32u)
                        pad = ((data + pool->min_alloc + al + 31u) / al) * al - data;
                    avail = (pad < avail) ? (avail - pad) : 0u;
                }
            } else {
                pad = 0u;
                avail = 0u;
            }
            if (req <= avail)
                break;
        } else {
            pad = 0u;
        }
        cur = cur->next_free;
    } while (cur != start);

    if (req <= avail) {
        struct NuDynBlk *blk;

        if (pad != 0u) {
            struct NuDynBlk *nxt = cur->next;

            blk = (struct NuDynBlk *)((unsigned char *)cur + pad);
            blk->next = nxt;
            blk->prev = cur;
            blk->pool = pool;
            nxt->prev = blk;
            cur->next = blk;
            pool->available -= 16u;
        } else {
            blk = cur;
        }
        if (pool->min_alloc + 16u + req > avail) {
            pool->available -= avail;
            if (cur == blk) {
                struct NuDynBlk *prv = blk->prev_free;
                struct NuDynBlk *nxt = blk->next_free;

                prv->next_free = nxt;
                nxt->prev_free = prv;
                if (start == blk)
                    pool->search_ptr = nxt;
            }
        } else {
            struct NuDynBlk *cnxt = blk->next;
            struct NuDynBlk *split = (struct NuDynBlk *)((unsigned char *)blk + req + 16u);

            split->next = cnxt;
            split->prev = blk;
            split->free = 1u;
            split->pool = pool;
            cnxt->prev = split;
            blk->next = split;
            pool->available -= (16u + req);
            if (cur == blk) {
                struct NuDynBlk *nxt = blk->next_free;
                struct NuDynBlk *prv = blk->prev_free;

                split->next_free = nxt;
                split->prev_free = prv;
                prv->next_free = split;
                nxt->prev_free = split;
                if (start == blk)
                    pool->search_ptr = split;
            } else {
                struct NuDynBlk *nxt = cur->next_free;

                split->prev_free = cur;
                split->next_free = nxt;
                nxt->prev_free = split;
                cur->next_free = split;
            }
        }
        blk->free = 0u;
        *out = (unsigned int)((unsigned char *)blk + 16u);
        status = 0;
    } else if (suspend != 0u) {
        struct NuDynSusp node;
        struct NuTask *task;

        pool->tasks_waiting++;
        node.link.prev = 0;
        node.link.next = 0;
        node.pool = pool;
        node.req_size = req;
        task = (struct NuTask *)rtos_get_cur_thread();
        node.task = task;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &node.link);
        }
        rtos_protect(&g_nu_f77c);
        ((struct NuTask *)g_nu_cur_thread)->susp_protect = pool->protect;
        rtos_release_protect(pool->protect);
        Task_Suspend(task, 9u, (unsigned int)nu_cleanup_wait_9e18, (unsigned int)&node, suspend);
        status = node.status;
        *out = (unsigned int)node.ret_ptr;
    } else {
        *out = 0u;
        status = -32;
    }
    rtos_unprotect();
    return status;
}

