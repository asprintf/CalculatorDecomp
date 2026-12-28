/* CFLAGS: -O2 -fno-strict-aliasing */
/* Minimal C string/memory helpers (0x00015498..0x000156F8). */

#include "libc.h"

void *memset(void *dst, int val, unsigned int n)
{
    unsigned char *p = (unsigned char *)dst;
    unsigned char c = (unsigned char)val;
    unsigned int i;

    if (n >= 32U) {
        unsigned int *wp;
        unsigned int w = ((unsigned int)c << 24) |
                         ((unsigned int)c << 16) |
                         ((unsigned int)c << 8) |
                         (unsigned int)c;
        while ((unsigned int)p & 3U) {
            *p++ = c;
            n--;
        }
        wp = (unsigned int *)p;
        while (n >= 4U) {
            *wp++ = w;
            n -= 4U;
        }
        p = (unsigned char *)wp;
        while (n != 0U) {
            *p++ = c;
            n--;
        }
    } else {
        for (i = 0; i != n; i++)
            p[i] = c;
    }
    return dst;
}

unsigned int strlen(const char *s)
{
    unsigned int n = 0;

    while (s[n])
        n++;
    return n;
}

char *strncpy(char *dst, const char *src, unsigned int n)
{
    char *d = dst;

    while (n != 0) {
        n--;
        if ((*d = *src) == '\0')
            break;
        d++;
        src++;
    }
    while (n != 0) {
        *d++ = '\0';
        n--;
    }
    return dst;
}

/* 0x000153FC: byte-wise memory comparison returning -1, 0, or 1. */
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = (const unsigned char *)a;
    const unsigned char *q = (const unsigned char *)b;
    const unsigned char *end = p + n;

    while (p < end) {
        if (*p != *q)
            return *p < *q ? -1 : 1;
        p++;
        q++;
    }
    return 0;
}

/* 0x000152C8: standard atoi (skip whitespace, optional +/- sign, decimal digits). */
int atoi_simple(const char *s)
{
    int neg = 0;
    unsigned int val = 0;
    int c = *s;

    while (isspace(c))
        c = *++s;
    if (c == '-') {
        neg = 1;
        c = *++s;
    } else if (c == '+') {
        c = *++s;
    }
    while (isdigit(c)) {
        val = val * 10u + (unsigned int)(c - '0');
        c = *++s;
    }
    return neg ? -(int)val : (int)val;
}

/* 0x000157E8: reverse buf[0..len-1] in place. */
void reverse_bytes(unsigned char *buf, unsigned int len)
{
    unsigned char *lo = buf;
    unsigned char *hi = buf + len;
    unsigned int half = len >> 1;
    unsigned int i;

    for (i = 0; i < half; i++) {
        unsigned char t = *lo;
        *lo++ = *--hi;
        *hi = t;
    }
}

/* 0x00015BD4: read 8-byte aligned double from cursor; if negative, negate *out and return 1. */
int va_arg_double_abs(unsigned int *ap, double *out)
{
    unsigned int p = (*ap + 7u) & ~7u;
    double val;

    *ap = p + 8u;
    val = *(const double *)p;
    *out = val;
    if (val < 0.0) {
        *out = -val;
        return 1;
    }
    return 0;
}
