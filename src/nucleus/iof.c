/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 iof.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x00016CB4 */
unsigned int nu_check_stack_get_fcc0(void)
{
    rtos_check_stack();
    return g_nu_fcc0;
}

/* 0x00016CCC: collect up to max pointers from circular list at g_nu_fcc4. */
unsigned int Drv_List_Pointers(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    rtos_check_stack();
    rtos_protect(&g_nu_fcb8);
    cur = (unsigned int)g_nu_fcc4;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == (unsigned int)g_nu_fcc4)
            cur = 0;
    }
    rtos_unprotect();
    return n;
}

