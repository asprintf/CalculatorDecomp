/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus PLUS v1.15 dmf.c reconstruction. */

#include "nu_internal.h"

/* 0x0000A64C */
unsigned int DMF_Established_Memory_Pools(void)
{
    TCT_Check_Stack();
    return DMD_Total_Pools;
}

/* 0x0000A664: report the configuration and current state of a dynamic memory pool. */
int DMF_Memory_Pool_Information(unsigned char *pool_p, char *name, void **start_addr,
                                unsigned int *pool_size, unsigned int *min_alloc,
                                unsigned int *available, unsigned char *suspend_type,
                                unsigned int *tasks_waiting, void **first_task)
{
    struct NuDynPool *pool = (struct NuDynPool *)pool_p;
    int i;
    int status;

    TCT_Check_Stack();
    if (pool != 0 && pool->id == 0x44594E41u) {
        TCT_Protect(pool->protect);
        status = 0;
        for (i = 0; i < 8; i++)
            *name++ = pool->name[i];
        if (pool->fifo_suspend)
            *suspend_type = 6u;
        else
            *suspend_type = 11u;
        *start_addr = pool->start_addr;
        *pool_size = pool->pool_size;
        *min_alloc = pool->min_alloc;
        *available = pool->available;
        *tasks_waiting = pool->tasks_waiting;
        if (pool->susp_list)
            *first_task = ((struct NuDynSusp *)pool->susp_list)->task;
        else
            *first_task = 0;
        TCT_Unprotect();
    } else {
        status = -16;
    }
    return status;
}

/* 0x0000A770: collect up to max pointers from circular list at DMD_Created_Pools_List. */
unsigned int DMF_Memory_Pool_Pointers(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    TCT_Check_Stack();
    TCT_Protect(&DMD_List_Protect);
    cur = DMD_Created_Pools_List;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == DMD_Created_Pools_List)
            cur = 0;
    }
    TCT_Unprotect();
    return n;
}

