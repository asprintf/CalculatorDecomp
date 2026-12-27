/* CFLAGS: -O2 -fno-tree-ter -fno-strict-aliasing */
/* Clean-room Nucleus PLUS v1.15 tmi.c reconstructed from disassembly. */

#include "nu_internal.h"

void Timer_Init(void)
{
    g_nu_fce0 = 0u;
    g_nu_fd4c = 0u;
    g_nu_fd50 = 0u;
    g_nu_fd48 = 0u;
    g_nu_fd58 = 0u;
    g_nu_fcdc = 0u;
    g_nu_fd68 = 1u;
    g_nu_fd64 = 0u;
    g_nu_fd54 = 0u;
    g_nu_fcd8 = 1u;
    g_nu_fce4 = 0u;
    g_nu_fcf0[3] = 0u;
    if (Hisr_Create((unsigned char *)g_nu_fcf0, "SYSTEM H", (unsigned int)Timer_Hisr_Entry, g_nu_fd5c, g_nu_fd60, g_nu_fd6c) != 0)
        fatal_error_handler(1);
}

