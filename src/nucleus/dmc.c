/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 dmc.c reconstructed from disassembly. */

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
    mem->free = 1u;
    mem->pool = pool;
    tail = (struct NuDynBlk *)((unsigned char *)mem + pool->available + 16u);
    mem->next = tail;
    tail->next = mem;
    mem->prev = tail;
    mem->prev_free = tail;
    mem->next_free = tail;
    tail->prev = mem;
    tail->next_free = mem;
    tail->pool = pool;
    tail->free = 0u;
    tail->prev_free = mem;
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
    unsigned int avail = 0u;
    int status;

    TCT_Check_Stack();
    req = pool->min_alloc;
    if (req <= size)
        req = (size + 3u) & ~3u;
    TCT_Protect(pool->protect);
    start = pool->search_ptr;
    cur = start;
    do {
        avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
        if (req <= avail) {
            if (cur->free != 0u)
                break;
            avail = 0u;
        }
        cur = cur->next_free;
    } while (cur != start);

    if (req <= avail) {
        struct NuDynBlk *next;

        if (pool->min_alloc + 16u + req > avail) {
            pool->available -= avail;
            next = cur->next_free;
            next->prev_free = cur->prev_free;
            cur->prev_free->next_free = next;
        } else {
            next = (struct NuDynBlk *)((unsigned char *)cur + req + 16u);
            next->next_free = cur->next_free;
            next->prev_free = cur->prev_free;
            cur->next_free->prev_free = next;
            cur->prev_free->next_free = next;
            next->next = cur->next;
            next->prev = cur;
            next->free = 1u;
            cur->next->prev = next;
            next->pool = pool;
            cur->next = next;
            pool->available -= (req + 16u);
        }
        if (cur == start)
            pool->search_ptr = next;
        cur->free = 0u;
        *out = (unsigned int)((unsigned char *)cur + 16u);
        status = 0;
    } else if (suspend != 0u) {
        struct NuDynSusp node;
        struct NuTask *task;

        pool->tasks_waiting++;
        node.link.prev = 0;
        node.link.next = 0;
        node.pool = pool;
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

/* 0x00009E48: free block back to Nucleus dynamic memory pool (DMCE_Deallocate_Memory). */
int DMC_Deallocate_Memory(void *mem)
{
    struct NuDynBlk *hdr = (struct NuDynBlk *)((unsigned char *)mem - 16);
    struct NuDynPool *pool;
    struct NuDynBlk *next;
    struct NuDynBlk *prev;
    struct NuDynBlk *prev_prev;
    unsigned int bsize;
    int coalesce;
    int preempt;
    struct NuDynSusp *waiter;

    TCT_Check_Stack();
    pool = hdr->pool;
    TCT_Protect(pool->protect);
    next = hdr->next;
    prev = next->prev;
    if (prev != hdr || prev != prev->prev->next) {
        TCT_Unprotect();
        return -15;
    }
    prev->free = 1u;
    prev_prev = prev->prev;
    coalesce = (next->free != 0u) ? 2 : 0;
    if (prev_prev->free != 0u)
        coalesce++;
    bsize = (unsigned int)next - (unsigned int)prev;
    if (coalesce == 1) {
        pool->available += bsize;
        prev_prev->next = prev->next;
        prev->next->prev = prev_prev;
        pool->search_ptr = prev_prev;
    } else if (coalesce == 0) {
        struct NuDynBlk *head = pool->search_ptr;
        struct NuDynBlk *head_next = head->next_free;

        pool->available = pool->available - 16u + bsize;
        prev->prev_free = head;
        prev->next_free = head_next;
        head_next->prev_free = prev;
        head->next_free = prev;
    } else if (coalesce == 2) {
        struct NuDynBlk *n = prev->next;
        struct NuDynBlk *n_next = n->next_free;
        struct NuDynBlk *n_prev = n->prev_free;
        struct NuDynBlk *nn = n->next;

        pool->available += bsize;
        prev->next_free = n_next;
        prev->prev_free = n_prev;
        prev->next = nn;
        n_prev->next_free = prev;
        n_next->prev_free = prev;
        nn->prev = prev;
        pool->search_ptr = prev;
    } else {
        struct NuDynBlk *n = prev->next;
        struct NuDynBlk *nn = n->next;
        struct NuDynBlk *n_next = n->next_free;
        struct NuDynBlk *n_prev = n->prev_free;

        pool->available += 16u + bsize;
        prev_prev->next = nn;
        nn->prev = prev_prev;
        n_next->prev_free = n_prev;
        n_prev->next_free = n_next;
        pool->search_ptr = prev_prev;
    }

    preempt = 0;
    waiter = (struct NuDynSusp *)pool->susp_list;
    while (waiter != 0) {
        struct NuDynBlk *start = pool->search_ptr;
        struct NuDynBlk *cur = start;
        unsigned int avail = 0u;

        /* Note: ROM compares freed block total size (bsize) instead of waiter->req_size. */
        do {
            avail = (unsigned int)cur->next - (unsigned int)cur - 16u;
            if (bsize <= avail) {
                if (cur->free != 0u) {
                    start = cur;
                    break;
                }
                avail = 0u;
            } else {
                cur = cur->next_free;
            }
        } while (cur != start);
        if (avail < bsize)
            break;
        if (pool->min_alloc + 16u + bsize > avail) {
            struct NuDynBlk *nxt = cur->next_free;

            nxt->prev_free = cur->prev_free;
            cur->prev_free->next_free = nxt;
            if (start == pool->search_ptr)
                pool->search_ptr = nxt;
            pool->available -= avail;
        } else {
            struct NuDynBlk *split = (struct NuDynBlk *)((unsigned char *)cur + bsize + 16u);
            struct NuDynBlk *nxt = cur->next_free;
            struct NuDynBlk *prv = cur->prev_free;
            struct NuDynBlk *cnxt = cur->next;

            split->next_free = nxt;
            split->prev_free = prv;
            split->prev = cur;
            split->next = cnxt;
            split->free = 1u;
            split->pool = pool;
            nxt->prev_free = split;
            prv->next_free = split;
            cnxt->prev = split;
            cur->next = split;
            if (start == pool->search_ptr)
                pool->search_ptr = split;
            pool->available -= (16u + bsize);
        }
        cur->free = 0u;
        pool->tasks_waiting--;
        CSC_Remove_From_List(&pool->susp_list, &waiter->link);
        waiter->ret_ptr = (unsigned char *)cur + 16u;
        waiter->status = 0;
        TCT_Protect(&TCD_System_Protect);
        preempt |= TCC_Resume_Task(waiter->task, 9u);
        TCT_Set_Current_Protect(pool->protect);
        TCT_Unprotect_Specific(&TCD_System_Protect);
        waiter = (struct NuDynSusp *)pool->susp_list;
    }
    if (preempt != 0)
        TCT_Control_To_System();
    TCT_Unprotect();
    return 0;
}

