/* CFLAGS: -O2 -fno-omit-frame-pointer -mapcs-frame -fno-reorder-blocks -fno-strict-aliasing */
/* Fatal error hook registration and reset handler. */

#include "fatal_err.h"
#include "nucleus/nucleus.h"

extern unsigned int g_nu_caa8[];

/* set fatal-error callback slot 0 (g_nu_caa8[0]). */
void fatal_set_hook0(unsigned int val)
{
    g_nu_caa8[0] = val;
}

/* set fatal-error callback slot 1 (g_nu_caa8[1]). */
void fatal_set_hook1(unsigned int val)
{
    g_nu_caa8[1] = val;
}

/* set fatal-error mode slot 2 (g_nu_caa8[2]). */
void fatal_set_mode(unsigned int val)
{
    g_nu_caa8[2] = val;
}

/* get fatal-error mode slot 2 (g_nu_caa8[2]). */
unsigned int fatal_get_mode(void)
{
    return g_nu_caa8[2];
}

/* record fatal error code, invoke hooks, spin or trigger reset.
   Hook 0 receives the error code (boot_kernel_error prints it); hook 1 takes no argument. */
void fatal_error_handler(int code)
{
    ERD_Error_Code = (unsigned int)code;
    if ((int)g_nu_caa8[2] == 1 || code <= 8) {
        if (g_nu_caa8[0])
            ((void (*)(int))g_nu_caa8[0])(code);
        if (g_nu_caa8[1])
            ((void (*)(void))g_nu_caa8[1])();
        if ((int)g_nu_caa8[2] != 1) {
            for (;;)
                ;
        }
    } else {
        for (;;)
            ;
    }
    *(volatile unsigned int *)0x900A0008u = 2u;
}
