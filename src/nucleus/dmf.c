/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 dmf.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000A64C */
unsigned int nu_check_stack_get_f720(void)
{
    rtos_check_stack();
    return g_nu_f720;
}

/* 0x0000A770: collect up to max pointers from circular list at g_nu_f724. */
unsigned int Dyn_List_Pointers(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    rtos_check_stack();
    rtos_protect(&g_nu_f728);
    cur = g_nu_f724;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == g_nu_f724)
            cur = 0;
    }
    rtos_unprotect();
    return n;
}

