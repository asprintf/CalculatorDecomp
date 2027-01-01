/* CFLAGS: -O2 -fno-tree-ter */
/* Remaining Nucleus PLUS wrapper stubs. */

#include "nu_internal.h"


/* 0x00009684 */
void nu_nop(void) {}

/* 0x000096B4: moved to src/misc_leaf4.c (-Os). */





/* 0x00016758: atomically store (a, b) into g_nu_ee4c under protection lock. */
void nu_set_pair_ee4c(int idx, unsigned int a, unsigned int b)
{
    volatile unsigned int *p = g_nu_ee4c;
    TCT_Protect((void *)(p + 12));
    p[idx + 6] = b;
    p[idx] = a;
    TCT_Unprotect();
}

/* 0x00016A20: mask DMA IRQ 3 and activate DMA_HISR. */
void dma_hisr_trigger(void)
{
    vic_disable_irq(3);
    TCT_Activate_HISR(g_dma_hisr_obj);
}

/* 0x00016AA0: check stack then invoke obj->cb(obj, arg). */
int IOC_Request_Driver(unsigned int *obj, unsigned int arg)
{
    TCT_Check_Stack();
    ((int (*)(unsigned int *, unsigned int))obj[9])(obj, arg);
    return 0;
}





/* 0x00017A90 */
void ncs_crypto_free(void *p)
{
    if (DMC_Deallocate_Memory(p))
        g_ncs_fe44 = 3;
}

/* 0x00017AB0: free the buffer that an NCS call returned through *p. */
int ncs_free_result(unsigned int *p)
{
    unsigned int rc;

    if (!p || *p == 0) {
        rc = -5251;
    } else {
        rc = DMC_Deallocate_Memory((void *)*p);
        if (rc != 0)
            g_ncs_fe44 = 2;
    }
    return rc;
}

/* 0x0001A830: the current task identifies the thread (OpenSSL CRYPTO_thread_id). */
void *CRYPTO_thread_id(void)
{
    return TCC_Current_Task_Pointer();
}

/* 0x0001A834 */
int nu_release_sem(void *p)
{
    return SMC_Release_Semaphore(p) ? -1 : 0;
}

/* 0x0001A848 */
int nu_obtain_sem(void *p, int val)
{
    int r = SMC_Obtain_Semaphore(p, (unsigned int)val);
    if (r == 0) return 0;
    if (r == -50) return 1;
    return -1;
}

/* 0x0001A868 */
int nu_delete_sem_and_free(void *p)
{
    int r = SMC_Delete_Semaphore(p);
    if (r != 0)
        return -1;
    ncs_crypto_free(p);
    return 0;
}




/* 0x00007F70 moved to src/drv_mgr.c (-Os). */



/* 0x00017B34: reallocate block via ncs_crypto_malloc, copying up to old size. */
void *Dyn_Reallocate(void *ptr, unsigned int new_size)
{
    void *np = ncs_crypto_malloc(new_size);

    if (ptr && np) {
        unsigned int old_size = *(unsigned int *)((unsigned char *)ptr - 16) - (unsigned int)ptr;
        if (old_size > new_size)
            old_size = new_size;
        memcpy(np, ptr, old_size);
        ncs_crypto_free(ptr);
    }
    return np;
}

/* 0x00011C28: moved to src/drv_mgr.c (-Os). */

/* 0x00011CB0: broadcast 40-byte request to up to 50 drivers (reverse if flag != 0). */
/* 0x00011CB0: moved to src/drv_mgr.c (-Os). */

/* 0x00007E7C/0x00007EDC moved to src/drv_mgr.c (-Os). */





/* 0x000171F0: return pointer to Nucleus PLUS v1.15 copyright banner in ROM. */



/* 0x000113E8 moved to src/drv_mgr.c (-Os). */


/* 0x0001695C, 0x00017B80, 0x0001A890: moved to src/misc_leaf4.c (-Os -fschedule-insns). */

/* 0x0001C840, 0x0001D93C: moved to src/misc_leaf4.c (-Os). */




/* 0x0000968C: probe entry in table at 0xA402A9F8 and abort on error. */
void probe_table_968c(unsigned int unused0, unsigned int unused1, unsigned int unused2, unsigned int off)
{
    int r;
    (void)unused0;
    (void)unused1;
    (void)unused2;
    r = sys_create_mem_pools(*(void **)((unsigned char *)&g_nu_tick_start + off));
    if (r != 0)
        fatal_error_handler(r);
}

/* 0x000112DC: moved to src/misc_leaf4.c (-Os -fschedule-insns). */





/* 0x000096D0: moved to src/drv_mgr.c (-Os). */



/* 0x00016DE0 moved to src/nucleus/nucleus_part.c (-O2 -fno-strict-aliasing). */

















/* 0x000175D4: initialize Nucleus timer subsystem and create SYSTEM H HISR. */




