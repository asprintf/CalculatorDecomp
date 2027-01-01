/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus partition memory component. */

#include "nucleus/nucleus.h"
#include "nu_internal.h"

/* remove suspended node from owner's wait list at +0x38. */
void PMC_Cleanup(struct NuWaitNode *n)
{
    struct NuPartSusp *s = (struct NuPartSusp *)n;
    struct NuPartPool *pool = s->pool;
    s->status = -50;
    s->ret_ptr = 0;
    pool->tasks_waiting--;
    CSC_Remove_From_List(&s->pool->susp_list, &s->link);
}

/* deallocate block to fixed-size partition pool and wake first waiter. */
int PMC_Deallocate_Partition(void *ptr)
{
    unsigned int *hdr = (unsigned int *)((unsigned char *)ptr - 8u);
    struct NuPartPool *pool;

    TCT_Check_Stack();
    pool = (struct NuPartPool *)hdr[1];
    TCT_Protect(&TCD_System_Protect);
    if (pool->tasks_waiting != 0u) {
        struct NuPartSusp *wait;
        pool->tasks_waiting--;
        wait = (struct NuPartSusp *)pool->susp_list;
        CSC_Remove_From_List(&pool->susp_list, &wait->link);
        wait->status = 0;
        wait->ret_ptr = ptr;
        if (TCC_Resume_Task(wait->task, 8u) != 0)
            TCT_Control_To_System();
    } else {
        pool->available++;
        pool->allocated--;
        hdr[0] = (unsigned int)pool->available_list;
        pool->available_list = hdr;
    }
    TCT_Unprotect();
    return 0;
}

/* set up a partition pool and split its memory into free partitions. */
int PMC_Create_Partition_Pool(unsigned char *pool_p, const char *name, void *start_addr,
                              unsigned int pool_size, unsigned int part_size,
                              unsigned char suspend_type)
{
    struct NuPartPool *pool = (struct NuPartPool *)pool_p;
    struct NuPartHdr *hdr;
    unsigned char *p;
    int i;

    TCT_Check_Stack();
    pool->id = 0u;
    for (i = 0; i < 8; i++)
        pool->name[i] = name[i];
    pool->start_addr = start_addr;
    pool->pool_size = pool_size;
    pool->part_size = part_size;
    if (suspend_type == 6u)
        pool->fifo_suspend = 1u;
    else
        pool->fifo_suspend = 0u;
    pool->susp_list = 0;
    pool->tasks_waiting = 0u;
    pool->created.prev = 0;
    pool->created.next = 0;
    pool->available = 0u;
    pool->allocated = 0u;
    pool->available_list = 0;
    part_size = ((part_size + 3u) / 4u) * 4u;
    p = start_addr;
    while (pool_size >= 8u + part_size) {
        hdr = (struct NuPartHdr *)p;
        hdr->pool = pool;
        hdr->next = pool->available_list;
        pool->available_list = hdr;
        pool->available++;
        pool_size = pool_size - (8u + part_size);
        p = p + (8u + part_size);
    }
    TCT_Protect(&PMD_List_Protect);
    pool->id = 0x50415254u;
    CSC_Place_On_List((struct NuNode **)&PMD_Created_Pools_List, &pool->created);
    PMD_Total_Pools++;
    TCT_Unprotect();
    return 0;
}

/* allocate block from fixed-size partition pool, optionally suspending. */
int PMC_Allocate_Partition(unsigned char *pool_p, void **out, int suspend)
{
    struct NuPartPool *pool = (struct NuPartPool *)pool_p;
    unsigned int avail;
    int status;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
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
        cur = (struct NuTask *)TCT_Current_Thread();
        wait_rec.task = cur;
        if (pool->fifo_suspend != 0u) {
            CSC_Place_On_List(&pool->susp_list, &wait_rec.link);
        } else {
            wait_rec.link.priority = cur->priority;
            CSC_Priority_Place_On_List(&pool->susp_list, &wait_rec.link);
        }
        TCC_Suspend_Task(cur, 8u, (unsigned int)PMC_Cleanup, (unsigned int)&wait_rec, (unsigned int)suspend);
        status = wait_rec.status;
        *out = wait_rec.ret_ptr;
    } else {
        status = -34;
    }
    TCT_Unprotect();
    return status;
}

/* remove a partition pool and wake its waiters with NU_POOL_DELETED. */
int PMC_Delete_Partition_Pool(unsigned char *pool_p)
{
    struct NuPartPool *pool = (struct NuPartPool *)pool_p;
    struct NuPartSusp *waiter;
    struct NuPartSusp *next;
    int preempt;

    TCT_Check_Stack();
    TCT_Protect(&TCD_System_Protect);
    pool->id = 0u;
    TCT_Unprotect();
    TCT_Protect(&PMD_List_Protect);
    CSC_Remove_From_List((struct NuNode **)&PMD_Created_Pools_List, &pool->created);
    PMD_Total_Pools--;
    waiter = (struct NuPartSusp *)pool->susp_list;
    preempt = 0;
    while (waiter) {
        TCT_Protect(&TCD_System_Protect);
        waiter->ret_ptr = 0;
        waiter->status = -43;
        next = (struct NuPartSusp *)waiter->link.next;
        preempt |= TCC_Resume_Task(waiter->task, 8u);
        if (next == (struct NuPartSusp *)pool->susp_list)
            waiter = 0;
        else
            waiter = next;
        TCT_Set_Current_Protect(&PMD_List_Protect);
        TCT_Unprotect_Specific(&TCD_System_Protect);
    }
    if (preempt)
        TCT_Control_To_System();
    TCT_Unprotect();
    return 0;
}
