/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS partition deallocation helper reconstructed from disassembly. */

#include "nucleus.h"
#include "nu_internal.h"

/* NuPartPool and NuPartSusp are defined in nu_internal.h. */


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
