/* CFLAGS: -O2 -fno-omit-frame-pointer -mapcs-frame -fno-reorder-blocks -fno-strict-aliasing */
/* Fatal error hook registration and reset handler (0x000097A4..0x00009880). */

#include "fatal_err.h"
#include "nucleus/nucleus.h"

extern unsigned int g_nu_caa8[];

/* 0x000097A4: set fatal-error callback slot 0 (g_nu_caa8[0]). */
void fatal_set_hook0(unsigned int val)
{
    g_nu_caa8[0] = val;
}

/* 0x000097C0: set fatal-error callback slot 1 (g_nu_caa8[1]). */
void fatal_set_hook1(unsigned int val)
{
    g_nu_caa8[1] = val;
}

/* 0x000097DC: set fatal-error mode slot 2 (g_nu_caa8[2]). */
void fatal_set_mode(unsigned int val)
{
    g_nu_caa8[2] = val;
}

/* 0x000097F8: get fatal-error mode slot 2 (g_nu_caa8[2]). */
unsigned int fatal_get_mode(void)
{
    return g_nu_caa8[2];
}

/* 0x00009814: record fatal error code, invoke hooks, spin or trigger reset. */
void fatal_error_handler(int code)
{
    ERD_Error_Code = (unsigned int)code;
    if ((int)g_nu_caa8[2] != 1 && code > 8)
        goto hang1;
    if (g_nu_caa8[0])
        ((void (*)(void))g_nu_caa8[0])();
    if (g_nu_caa8[1])
        ((void (*)(void))g_nu_caa8[1])();
    if ((int)g_nu_caa8[2] != 1)
        goto hang2;
    goto reset;
hang2:
    for (;;)
        ;
hang1:
    for (;;)
        ;
reset:
    *(volatile unsigned int *)0x900A0008u = 2u;
}
