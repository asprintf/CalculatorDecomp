/* CFLAGS: -O2 -fno-strict-aliasing */
/* Nucleus PLUS v1.15 iof.c reconstruction. */

#include "nucleus/nucleus.h"
#include "nu_internal.h"

unsigned int IOF_Established_Drivers(void)
{
    TCT_Check_Stack();
    return IOD_Total_Drivers;
}

/* collect up to max pointers from circular list at IOD_Created_Drivers_List. */
unsigned int IOF_Driver_Pointers(struct NuDriver **out, unsigned int max)
{
    unsigned int n = 0;
    struct NuNode *cur;

    TCT_Check_Stack();
    TCT_Protect(&IOD_List_Protect);
    cur = IOD_Created_Drivers_List;
    while (cur && n < max) {
        out[n++] = (struct NuDriver *)cur;
        cur = cur->next;
        if (cur == IOD_Created_Drivers_List)
            cur = 0;
    }
    TCT_Unprotect();
    return n;
}

