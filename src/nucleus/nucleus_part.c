/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS partition deallocation helper reconstructed from disassembly. */

#include "nucleus.h"
#include "nu_internal.h"

/* NuPartPool and NuPartSusp are defined in nu_internal.h. */


/* 0x00016DE0: deallocate block to fixed-size partition pool and wake first waiter. */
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
