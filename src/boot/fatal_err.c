/* CFLAGS: -O2 -fno-omit-frame-pointer -mapcs-frame -fno-reorder-blocks -fno-strict-aliasing */
/* Fatal error hook registration and reset handler. */

#include "fatal_err.h"
#include "nucleus/nucleus.h"

/* [0] hook that gets the error code, [1] hook without arguments, [2] mode */
extern unsigned int g_fatal_state[];

/* set the hook that receives the error code. */
void fatal_set_hook0(unsigned int val)
{
    g_fatal_state[0] = val;
}

/* set the second hook, called without arguments. */
void fatal_set_hook1(unsigned int val)
{
    g_fatal_state[1] = val;
}

/* set the fatal error mode (1 = run the hooks for every code, then reset). */
void fatal_set_mode(unsigned int val)
{
    g_fatal_state[2] = val;
}

/* return the fatal error mode. */
unsigned int fatal_get_mode(void)
{
    return g_fatal_state[2];
}

/* record fatal error code, invoke hooks, spin or trigger reset.
   Hook 0 receives the error code (boot_kernel_error prints it); hook 1 takes no argument. */
void fatal_error_handler(int code)
{
    ERD_Error_Code = (unsigned int)code;
    if ((int)g_fatal_state[2] == 1 || code <= 8) {
        if (g_fatal_state[0])
            ((void (*)(int))g_fatal_state[0])(code);
        if (g_fatal_state[1])
            ((void (*)(void))g_fatal_state[1])();
        if ((int)g_fatal_state[2] != 1) {
            for (;;)
                ;
        }
    } else {
        for (;;)
            ;
    }
    *(volatile unsigned int *)0x900A0008u = 2u;
}
