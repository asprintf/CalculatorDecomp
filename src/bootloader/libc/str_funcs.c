/* CFLAGS: -O2 -funroll-loops --param max-unroll-times=2 */
/* String functions that the boot ROM does not have. */

#include "str_funcs.h"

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

/* last place of a character, or 0. */
char *strrchr(const char *s, int c)
{
    const char *found = 0;

    do {
        if (*s == (char)c)
            found = s;
    } while (*s++);
    return (char *)found;
}

/* add up to n characters to a string. */
char *strncat(char *dst, const char *src, unsigned int n)
{
    char *end = dst;

    while (*end++)
        ;
    end--;
    while (n--) {
        if (!(*end++ = *src++))
            break;
    }
    if (end[-1])
        *end = 0;
    return dst;
}
