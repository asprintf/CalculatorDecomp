/* CFLAGS: -O2 -funroll-loops --param max-unroll-times=2 */
/* String functions that the boot ROM does not have. */

#include "str_compare.h"

/* compare two strings; -1, 0 or 1. */
int strcmp(const char *a, const char *b)
{
    while (*a == *b) {
        if (*a == 0)
            return 0;
        a++;
        b++;
    }
    return *a < *b ? -1 : 1;
}

/* compare up to n characters; -1, 0 or 1. */
int strncmp(const char *a, const char *b, int n)
{
    while (n > 0) {
        if (*a != *b)
            return *a < *b ? -1 : 1;
        if (*a == 0)
            return 0;
        a++;
        b++;
        n--;
    }
    return 0;
}
