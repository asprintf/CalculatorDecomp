/* CFLAGS: -O2 -funroll-loops --param max-unroll-times=2 -fno-inline */
/* Character classification helpers (0x00013704..0x00013760). */

#include "libc.h"

int isdigit(int c)
{
    return (unsigned int)(c - '0') <= 9U;
}

int isxdigit(int c)
{
    if (isdigit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))
        return 1;
    return 0;
}

int toupper(int c)
{
    if ((unsigned int)(c - 'a') <= 25U)
        c -= 32;
    return c;
}

int isspace(int c)
{
    return c == ' ' || (unsigned int)(c - '\t') <= 4U;
}
