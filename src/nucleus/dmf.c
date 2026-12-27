/* CFLAGS: -O2 */
/* Clean-room Nucleus PLUS v1.15 dmf.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0000A64C */
unsigned int DMF_Established_Memory_Pools(void)
{
    TCT_Check_Stack();
    return DMD_Total_Pools;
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

