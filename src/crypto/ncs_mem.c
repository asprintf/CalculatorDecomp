/* CFLAGS: -Os -fno-tree-ter */
/* NCS memory allocation and semaphores on top of Nucleus. */

#include "ncs.h"
#include "libc.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"

extern unsigned char g_ncs_init_f6e0;
extern unsigned int g_ncs_sem1_fdf0[];
extern unsigned char g_ncs_sem2_fe18[];
extern unsigned int *g_ncs_fe40;
extern unsigned int g_ncs_fe44;
extern unsigned int g_ncs_sem3_fdc8[];

/* allocate/query word via DMC_Allocate_Memory, setting g_ncs_fe44 on failure. */
void *ncs_crypto_malloc(unsigned int size)
{
    unsigned int out;
    if (DMC_Allocate_Memory(g_ncs_fe40, &out, size, 0) != 0) {
        g_ncs_fe44 = 1u;
        out = 0;
    }
    return out;
}

/* reallocate block via ncs_crypto_malloc, copying up to old size. */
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

/* initialize NCS allocator handle and create NCS_SEM1..3 once. */
int Ncs_Init_Sems(unsigned int alloc_handle)
{
    int rc;

    if (g_ncs_init_f6e0 == 1u)
        return 0;
    if (alloc_handle == 0u)
        return -5251;
    g_ncs_fe40 = alloc_handle;
    rc = SMC_Create_Semaphore(g_ncs_sem1_fdf0, "NCS_SEM1", 1u, 6);
    if (rc == 0) {
        rc = SMC_Create_Semaphore(g_ncs_sem2_fe18, "NCS_SEM2", 1u, 6);
        if (rc == 0)
            rc = SMC_Create_Semaphore(g_ncs_sem3_fdc8, "NCS_SEM3", 1u, 6);
    }
    g_ncs_init_f6e0 = 1u;
    return rc;
}
