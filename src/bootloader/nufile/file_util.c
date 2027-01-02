/* Nucleus FILE: errors, memory, strings and little-endian numbers. */

#include "nufile.h"

void FILE_Error_Printf(const char *fmt, ...)
{
    g_file_error_format = fmt;
}

void pc_report_error(int error)
{
    g_file_error_format = "Error %d: %s\r\n";
}

void FILE_Copy(void *dst, const void *src, int size)
{
    char *d = dst;
    const char *s = src;
    int i;

    for (i = 0; i != size; i++)
        d[i] = s[i];
}

void FILE_Fill(void *dst, int size, unsigned char value)
{
    unsigned char *d = dst;
    int i;

    if (d && size >= 0)
        for (i = 0; i != size; i++)
            d[i] = value;
}

int FILE_Compare(const char *a, const char *b, int size)
{
    if (a == 0)
        return -1;
    if (b == 0)
        return 1;
    while (size > 0 && *a == *b && *a) {
        a++;
        b++;
        size--;
    }
    if (size == 0)
        return 0;
    return *a - *b;
}

void FILE_Copy_String(char *dst, const char *src, int size)
{
    if (src && dst && size >= 0) {
        while (1) {
            if (size-- == 0)
                return;
            if (*src == 0)
                break;
            *dst++ = *src++;
        }
    }
    *dst = 0;
}

void FILE_Load_LE16(unsigned char *dst, const unsigned char *src)
{
    unsigned short v = src[0] + (src[1] << 8);

    dst[0] = ((unsigned char *)&v)[0];
    dst[1] = ((unsigned char *)&v)[1];
}

void FILE_Load_LE32(unsigned char *dst, const unsigned char *src)
{
    unsigned int v = (src[3] << 24) + (src[2] << 16) + (src[1] << 8) + src[0];
    unsigned char *p = (unsigned char *)&v;

    dst[0] = p[0];
    dst[1] = p[1];
    dst[2] = p[2];
    dst[3] = p[3];
}

void FILE_Swap16(unsigned char *dst, const unsigned char *src)
{
    dst[0] = src[1];
    dst[1] = src[0];
}

void FILE_Swap32(unsigned char *dst, const unsigned char *src)
{
    dst[0] = src[3];
    dst[1] = src[2];
    dst[2] = src[1];
    dst[3] = src[0];
}

void FILE_Copy16(unsigned char *dst, const unsigned char *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
}

void FILE_Copy32(unsigned char *dst, const unsigned char *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

int FILE_Atoi(const char *s)
{
    int negative = 0;
    unsigned int n = 0;
    unsigned int digit;
    int c = *s;
    int ret;

    while (c == ' ' || (c >= 9 && c <= 13))
        c = *++s;
    if (c == '-') {
        c = *++s;
        negative = 1;
    } else if (c == '+') {
        c = *++s;
    }
    for (digit = c - '0'; digit <= 9; digit = *++s - '0')
        n = n * 10 + digit;
    ret = n;
    if (negative) {
        if (ret >= 0)
            ret = -ret;
        else
            ret = -n;
    }
    return ret;
}

void *FILE_Alloc(unsigned int size)
{
    void *p;

    if (DMC_Allocate_Memory(g_file_pool, &p, size, 0) == 0)
        return p;
    return 0;
}
