/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus PLUS v1.15 dmc.c reconstruction. */

#include "nu_internal.h"

/* 0x00009E18: remove suspended node from owner's wait list at +0x40. */
void DMC_Cleanup(struct NuWaitNode *n)
{
    struct NuDynSusp *s = (struct NuDynSusp *)n;
    struct NuDynPool *pool = s->pool;
    s->status = -50;
    s->ret_ptr = 0;
    pool->tasks_waiting--;
    CSC_Remove_From_List(&s->pool->susp_list, &s->link);
}

/* 0x0000A214: initialize dynamic memory pool control block and first free block. */
int DMC_Create_Memory_Pool(unsigned char *pool_p, const unsigned char *name, unsigned int *mem_p,
                 unsigned int size, unsigned int min_alloc, unsigned char suspend_type)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    struct NuDynBlk *mem = (struct NuDynBlk *)mem_p;
    unsigned int aligned_min;
    unsigned int aligned_size;
    unsigned int avail;
    struct NuDynBlk *tail;
    int i;

    TCT_Check_Stack();
    pool->id = 0u;
    for (i = 0; i < 8; i++)
        pool->name[i] = (char)name[i];
    aligned_size = size & ~3u;
    pool->pool_size = aligned_size;
    if (min_alloc > 27u)
        aligned_min = (min_alloc + 3u) & ~3u;
    else
        aligned_min = 28u;
    if (suspend_type == 6u)
        pool->fifo_suspend = 1u;
    else
        pool->fifo_suspend = 0u;
    avail = aligned_size - 40u;
    pool->available = avail;
    pool->min_alloc = aligned_min;
    pool->start_addr = mem;
    pool->susp_list = 0;
    pool->tasks_waiting = 0u;
    pool->created.prev = 0;
    pool->created.next = 0;
    pool->mem_list = mem;
    pool->search_ptr = mem;
    mem->pool = pool;
    mem->free = 1u;
    tail = (struct NuDynBlk *)((unsigned char *)mem + pool->available + 16u);
    mem->next = tail;
    mem->prev = tail;
    mem->prev_free = tail;
    mem->next_free = tail;
    tail->next = mem;
    tail->prev = mem;
    tail->pool = pool;
    tail->free = 0u;
    tail->prev_free = mem;
    tail->next_free = mem;
    pool->protect[0] = 0u;
    TCT_Protect(&DMD_List_Protect);
    pool->id = 0x44594E41u;
    CSC_Place_On_List((struct NuNode **)&DMD_Created_Pools_List, &pool->created);
    DMD_Total_Pools++;
    TCT_Unprotect();
    return 0;
}

/* 0x0000A360: allocate memory from Nucleus dynamic pool (DMCE_Allocate_Memory). */
int DMC_Allocate_Memory(unsigned int *pool_p, unsigned int *out, unsigned int size, unsigned int suspend)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    unsigned int req;
    struct NuDynBlk *start;
    struct NuDynBlk *cur;
    struct NuDynBlk *split;
    struct NuDynBlk *nx;
    unsigned int avail;
    int status;

    TCT_Check_Stack();
    req = pool->min_alloc;
    if (req <= size)
        req = (size + 3u) & ~3u;
    TCT_Protect(pool->protect);
    start = pool->search_ptr;
    cur = start;
    do {
        avail = (unsigned int)((unsigned char *)cur->next - (unsigned char *)cur) - 16u;
        if (avail >= req) {
            if (cur->free)
                break;
            avail = 0u;
        }
        cur = cur->next_free;
    } while (cur != start);

    if (avail >= req) {
        if (avail >= req + 16u + pool->min_alloc) {
            split = (struct NuDynBlk *)((unsigned char *)cur + req + 16u);
            split->next_free = cur->next_free;
            split->prev_free = cur->prev_free;
            cur->next_free->prev_free = split;
            nx = cur->next;
            split->next = nx;
            split->prev = cur;
            nx->prev = split;
            split->free = 1u;
            cur->prev_free->next_free = split;
            split->pool = pool;
            cur->next = split;
            pool->available = pool->available - 16u - req;
            if (start == cur)
                pool->search_ptr = split;
        } else {
            cur->next_free->prev_free = cur->prev_free;
            cur->prev_free->next_free = cur->next_free;
            pool->available -= avail;
            if (start == cur)
                pool->search_ptr = cur->next_free;
        }
        cur->free = 0u;
        *out = (unsigned int)((unsigned char *)cur + 16u);
        status = 0;
    } else if (suspend != 0u) {
        struct NuDynSusp node;
        struct NuTask *task;

        pool->tasks_waiting++;
        node.pool = pool;
        node.link.next = 0;
        node.link.prev = 0;
        node.req_size = req;
        task = (struct NuTask *)TCT_Current_Thread();
        node.task = task;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &node.link);
        } else {
            node.link.priority = task->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &node.link);
        }
        TCT_Protect(&TCD_System_Protect);
        ((struct NuTask *)TCD_Current_Thread)->susp_protect = pool->protect;
        TCT_Unprotect_Specific(pool->protect);
        TCC_Suspend_Task(task, 9u, (unsigned int)DMC_Cleanup, (unsigned int)&node, suspend);
        status = node.status;
        *out = (unsigned int)node.ret_ptr;
    } else {
        *out = 0u;
        status = -32;
    }
    TCT_Unprotect();
    return status;
}

/* 0x00009BA4: usable size of a block, or 0 if its pool is not one of the created pools. */
unsigned int DMC_Memory_Block_Size(void *mem)
{
    struct NuDynBlk *hdr = (struct NuDynBlk *)((unsigned char *)mem - 16);
    struct NuDynPool *pool;
    struct NuDynPool **p;
    int n;

    n = DMF_Memory_Pool_Pointers((unsigned int *)g_nu_pool_ptrs, 16u);
    p = g_nu_pool_ptrs;
    pool = ((struct NuDynPool **)mem)[-1];  /* hdr->pool */
    for (; n-- != 0; p++) {
        if (*p == pool)
            return (unsigned int)hdr->next - (unsigned int)mem;
    }
    return 0u;
}

/* 0x00009C20: grow or shrink a block in place, moving the free space after it. */
int DMC_Resize_Memory(void *mem, unsigned int size)
{
    struct NuDynBlk *hdr = (struct NuDynBlk *)((unsigned char *)mem - 16);
    struct NuDynPool *pool = hdr->pool;
    struct NuDynBlk *next;
    struct NuDynBlk *after;
    struct NuDynBlk *split;
    struct NuDynBlk *search;
    unsigned int cur;
    int status = 0;

    TCT_Check_Stack();
    TCT_Protect(pool->protect);
    if (size < pool->min_alloc)
        size = pool->min_alloc;
    size = ((size + 3u) / 4u) * 4u;
    next = hdr->next;
    cur = (unsigned int)((unsigned char *)next - (unsigned char *)mem);
    search = pool->search_ptr;
    if (cur != size) {
        after = next->next;
        if (size < cur) {
            if (next->free) {
                struct NuDynBlk *nf = next->next_free;
                struct NuDynBlk *pf = next->prev_free;
                split = (struct NuDynBlk *)((unsigned char *)mem + size);
                hdr->next = split;
                after->prev = split;
                pf->next_free = split;
                nf->prev_free = split;
                split->free = 1u;
                split->next = after;
                split->prev = hdr;
                split->next_free = nf;
                split->prev_free = pf;
                split->pool = pool;
                if (search == next)
                    pool->search_ptr = split;
                pool->available = pool->available + cur - size;
            } else if (cur >= size + 16u + pool->min_alloc) {
                struct NuDynBlk *nf = search->next_free;
                split = (struct NuDynBlk *)((unsigned char *)mem + size);
                split->prev = hdr;
                split->next = next;
                split->next_free = nf;
                split->free = 1u;
                next->prev = split;
                hdr->next = split;
                split->prev_free = search;
                split->pool = pool;
                nf->prev_free = split;
                search->next_free = split;
                pool->available = pool->available - 16u + cur - size;
            }
        } else {
            unsigned int gap = (unsigned int)((unsigned char *)after - (unsigned char *)next);
            if (next->free && size <= cur + gap) {
                if (cur + gap - size >= pool->min_alloc + 16u) {
                    struct NuDynBlk *nf = next->next_free;
                    struct NuDynBlk *pf = next->prev_free;
                    split = (struct NuDynBlk *)((unsigned char *)mem + size);
                    pf->next_free = split;
                    nf->prev_free = split;
                    after->prev = split;
                    hdr->next = split;
                    split->free = 1u;
                    split->next_free = nf;
                    split->prev_free = pf;
                    split->prev = hdr;
                    split->next = after;
                    split->pool = pool;
                    if (search == next)
                        pool->search_ptr = split;
                    pool->available = pool->available + cur - size;
                } else {
                    hdr->next = after;
                    after->prev = hdr;
                    next->next_free->prev_free = next->prev_free;
                    next->prev_free->next_free = next->next_free;
                    if (search == next)
                        pool->search_ptr = search->next_free;
                    pool->available = pool->available + 16u - gap;
                }
            } else {
                status = -32;
            }
        }
    }
    TCT_Unprotect();
    return status;
}

/* 0x00009E48: free block back to Nucleus dynamic memory pool (DMCE_Deallocate_Memory). */
int DMC_Deallocate_Memory(void *mem)
{
    void *start;
    struct NuDynBlk *hdr;
    struct NuDynPool *pool;
    struct NuDynSusp *waiter;
    struct NuDynBlk *split;
    unsigned int size;
    unsigned int avail;
    unsigned int merge;
    struct NuDynBlk *nf;
    struct NuDynBlk *pf;
    struct NuDynBlk *nx;
    int preempt;

    TCT_Check_Stack();
    hdr = (struct NuDynBlk *)((unsigned char *)mem - 16);
    pool = hdr->pool;
    TCT_Protect(pool->protect);
    if (hdr->next->prev != hdr || hdr->prev->next != hdr) {
        TCT_Unprotect();
        return -15;
    }
    hdr->free = 1u;
    merge = (hdr->next->free ? 2u : 0u) + (hdr->prev->free ? 1u : 0u);
    size = (unsigned int)((unsigned char *)hdr->next - (unsigned char *)hdr);
    switch (merge) {
    case 0:
        pool->available = pool->available - 16u + size;
        pf = pool->search_ptr;
        nf = pf->next_free;
        hdr->next_free = nf;
        hdr->prev_free = pf;
        nf->prev_free = hdr;
        pf->next_free = hdr;
        break;
    case 1:
        pool->available += size;
        hdr->prev->next = hdr->next;
        hdr->next->prev = hdr->prev;
        pool->search_ptr = hdr->prev;
        break;
    case 2:
        pool->available += size;
        split = hdr->next;
        pf = split->prev_free;
        nf = split->next_free;
        nx = split->next;
        nx->prev = hdr;
        hdr->next = nx;
        hdr->next_free = nf;
        hdr->prev_free = pf;
        pf->next_free = hdr;
        nf->prev_free = hdr;
        pool->search_ptr = hdr;
        break;
    default:
        pool->available = pool->available + 16u + size;
        hdr->prev->next = hdr->next->next;
        split = hdr->next;
        split->next->prev = hdr->prev;
        split->next_free->prev_free = split->prev_free;
        split->prev_free->next_free = split->next_free;
        pool->search_ptr = hdr->prev;
        break;
    }

    waiter = (struct NuDynSusp *)pool->susp_list;
    preempt = 0;
    while (waiter) {
        /* The ROM searches for the size of the freed block, not waiter->req_size. */
        start = pool->search_ptr;
        hdr = start;
        do {
            avail = (unsigned int)((unsigned char *)hdr->next - (unsigned char *)hdr) - 16u;
            if (avail >= size) {
                if (hdr->free) {
                    start = hdr;
                    break;
                }
                avail = 0u;
            } else {
                hdr = hdr->next_free;
            }
        } while (start != (void *)hdr);
        if (avail >= size) {
            if (avail >= size + 16u + pool->min_alloc) {
                split = (struct NuDynBlk *)((unsigned char *)hdr + size + 16u);
                split->next_free = hdr->next_free;
                split->prev_free = hdr->prev_free;
                nf = hdr->next_free;
                nx = hdr->next;
                pf = hdr->prev_free;
                split->prev = hdr;
                nf->prev_free = split;
                pf->next_free = split;
                split->next = nx;
                nx->prev = split;
                split->free = 1u;
                split->pool = pool;
                hdr->next = split;
                if ((unsigned int)start == (unsigned int)pool->search_ptr)
                    pool->search_ptr = split;
                pool->available = pool->available - 16u - size;
            } else {
                hdr->next_free->prev_free = hdr->prev_free;
                hdr->prev_free->next_free = hdr->next_free;
                if ((unsigned int)start == (unsigned int)pool->search_ptr)
                    pool->search_ptr = hdr->next_free;
                pool->available -= avail;
            }
            hdr->free = 0u;
            pool->tasks_waiting--;
            CSC_Remove_From_List(&pool->susp_list, &waiter->link);
            waiter->status = 0;
            waiter->ret_ptr = (unsigned char *)hdr + 16;
            TCT_Protect(&TCD_System_Protect);
            preempt |= TCC_Resume_Task(waiter->task, 9u);
            TCT_Set_Current_Protect(pool->protect);
            TCT_Unprotect_Specific(&TCD_System_Protect);
            waiter = (struct NuDynSusp *)pool->susp_list;
        } else {
            waiter = 0;
        }
    }
    if (preempt)
        TCT_Control_To_System();
    TCT_Unprotect();
    return 0;
}

/* 0x0000A138: remove a dynamic memory pool and wake its waiters with NU_POOL_DELETED. */
int DMC_Delete_Memory_Pool(unsigned char *pool_p)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    struct NuDynSusp *waiter;
    struct NuDynSusp *next;
    int preempt;

    TCT_Check_Stack();
    TCT_Protect(pool->protect);
    pool->id = 0u;
    TCT_Unprotect();
    TCT_Protect(&DMD_List_Protect);
    CSC_Remove_From_List((struct NuNode **)&DMD_Created_Pools_List, &pool->created);
    DMD_Total_Pools--;
    waiter = (struct NuDynSusp *)pool->susp_list;
    preempt = 0;
    while (waiter) {
        TCT_Protect(&TCD_System_Protect);
        waiter->ret_ptr = 0;
        waiter->status = -43;
        next = (struct NuDynSusp *)waiter->link.next;
        preempt |= TCC_Resume_Task(waiter->task, 9u);
        if (next == (struct NuDynSusp *)pool->susp_list)
            waiter = 0;
        else
            waiter = next;
        TCT_Set_Current_Protect(&DMD_List_Protect);
        TCT_Unprotect_Specific(&TCD_System_Protect);
    }
    if (preempt)
        TCT_Control_To_System();
    TCT_Unprotect();
    return 0;
}
