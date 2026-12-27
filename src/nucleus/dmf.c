/* CFLAGS: -O2 */
/* Clean-room Nucleus PLUS v1.15 dmf.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000A64C */
unsigned int DMF_Established_Memory_Pools(void)
{
    TCT_Check_Stack();
    return g_nu_f720;
}

/* 0x0000A770: collect up to max pointers from circular list at g_nu_f724. */
unsigned int DMF_Memory_Pool_Pointers(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int cur;

    TCT_Check_Stack();
    TCT_Protect(&g_nu_f728);
    cur = g_nu_f724;
    while (cur && n < max) {
        out[n++] = cur;
        cur = *(unsigned int *)(cur + 4);
        if (cur == g_nu_f724)
            cur = 0;
    }
    TCT_Unprotect();
    return n;
}

