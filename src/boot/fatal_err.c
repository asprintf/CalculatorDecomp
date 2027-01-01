/* CFLAGS: -O2 -fno-omit-frame-pointer -mapcs-frame */
/* Fatal error hook registration and reset handler. */

#include "fatal_err.h"
#include "model.h"
#include "nucleus/nucleus.h"

struct FatalState {
    void (*code_hook)(int code);
    void (*hook)(void);
    int mode;                       /* 1 = run the hooks for every code, then reset */
};

extern struct FatalState g_fatal_state;

/* set the hook that receives the error code. */
void fatal_set_hook0(void (*hook)(int code))
{
    g_fatal_state.code_hook = hook;
}

/* set the second hook, called without arguments. */
void fatal_set_hook1(void (*hook)(void))
{
    g_fatal_state.hook = hook;
}

/* set the fatal error mode. */
void fatal_set_mode(int mode)
{
    g_fatal_state.mode = mode;
}

/* return the fatal error mode. */
int fatal_get_mode(void)
{
    return g_fatal_state.mode;
}

/* record a fatal error, run the hooks and reset. Without mode 1 it stops here instead of resetting, and
   codes above 8 do not even run the hooks. */
void fatal_error_handler(int code)
{
    ERD_Error_Code = (unsigned int)code;
    if (g_fatal_state.mode != 1 && code > 8) {
        for (;;)
            ;
    }
    if (g_fatal_state.code_hook)
        g_fatal_state.code_hook(code);
    if (g_fatal_state.hook)
        g_fatal_state.hook();
    if (g_fatal_state.mode != 1) {
        for (;;)
            ;
    }
    MISC->reset = 2u;
}
