/* CFLAGS: -O2 -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 iof.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x00016CB4 */
unsigned int IOF_Established_Drivers(void)
{
    TCT_Check_Stack();
    return IOD_Total_Drivers;
}

/* 0x00016CCC: collect up to max pointers from circular list at IOD_Created_Drivers_List. */
unsigned int IOF_Driver_Pointers(unsigned int *out, unsigned int max)
{
    unsigned int n = 0;
    unsigned int *cur;

    TCT_Check_Stack();
    TCT_Protect(&IOD_List_Protect);
    cur = (unsigned int *)IOD_Created_Drivers_List;
    while (cur && n < max) {
        out[n++] = (unsigned int)cur;
        cur = (unsigned int *)cur[1];
        if (cur == (unsigned int *)IOD_Created_Drivers_List)
            cur = 0;
    }
    TCT_Unprotect();
    return n;
}

