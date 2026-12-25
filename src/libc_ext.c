/* CFLAGS: -Os -fno-ivopts */
/* Clean-room libc and utility leaf helpers reconstructed from disassembly. */

#include "libc.h"

/* 0x0000E24C: count set bits in a 32-bit integer. */
unsigned char popcount_u32(unsigned int x)
{
    unsigned char count = 0;

    while (x != 0) {
        count += (unsigned char)(x & 1u);
        x >>= 1;
    }
    return count;
}

/* 0x0000EC6C: floor(log2(x)) (0 for x == 0 or 1). */
unsigned char bit_length_u32(unsigned int x)
{
    unsigned char n = 0;

    while ((x >>= 1) != 0)
        n++;
    return n;
}

/* 0x0000F3C8: 8-bit additive checksum over buf[0..len-1]. */
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len)
{
    unsigned char sum = 0;
    unsigned int i;

    for (i = 0; i < len; i++)
        sum = (unsigned char)(sum + buf[i]);
    return sum;
}

/* 0x0000F898: single-byte CRC32 update step. */
extern const unsigned int g_crc32_table[256];

unsigned int crc32_update_byte(unsigned int crc, unsigned char b)
{
    return (crc << 8) ^ g_crc32_table[(crc >> 24) ^ b];
}

/* 0x0000FEE0: search up to max bytes before NUL for target byte. */
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target)
{
    unsigned int i;

    for (i = 0; i < max; i++) {
        unsigned char c = s[i];
        if (c == 0)
            break;
        if (c == target)
            return &s[i];
    }
    return 0;
}

/* 0x00010ED4: format val as fixed-width uppercase hex string; returns 1 if val fits. */
int u32_to_hex_str(unsigned int val, char *out, unsigned int width)
{
    unsigned char i = 0;
    char *p = out + width;

    *p = 0;
    while (i < width) {
        unsigned int nib = val & 0xFu;
        *--p = (char)(nib <= 9u ? nib + '0' : nib + '7');
        val >>= 4;
        i++;
    }
    return val == 0;
}

/* 0x000112B8: zero n 32-bit words. */
void zero_u32_array(unsigned int *dst, unsigned int n)
{
    unsigned int i;

    for (i = 0; i < n; i++)
        dst[i] = 0;
}

/* 0x00015F80: copy NUL-terminated string from src to dst. */
void strcpy_inline(char *dst, const char *src)
{
    unsigned int i = 0;
    char c;

    do {
        c = src[i];
        dst[i] = c;
        i++;
    } while (c != 0);
}

/* 0x000156FC: aligned word/block copy. */
void *memcpy(void *dst, const void *src, unsigned int n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    int rem = (int)n;

    if ((((unsigned int)s ^ (unsigned int)d) & 3u) == 0u) {
        unsigned int mis = (unsigned int)d & 3u;
        if (mis != 0u) {
            if (rem < 5)
                goto tail;
            unsigned int lead = 4u - mis;
            rem -= (int)lead;
            while (lead-- != 0u)
                *d++ = *s++;
        }
        if (rem >= 4) {
            while (rem >= 32) {
                unsigned int *dw = (unsigned int *)d;
                const unsigned int *sw = (const unsigned int *)s;
                dw[0] = sw[0]; dw[1] = sw[1]; dw[2] = sw[2]; dw[3] = sw[3];
                dw[4] = sw[4]; dw[5] = sw[5]; dw[6] = sw[6]; dw[7] = sw[7];
                d += 32;
                s += 32;
                rem -= 32;
            }
            if (rem >= 16) {
                unsigned int *dw = (unsigned int *)d;
                const unsigned int *sw = (const unsigned int *)s;
                dw[0] = sw[0]; dw[1] = sw[1]; dw[2] = sw[2]; dw[3] = sw[3];
                d += 16;
                s += 16;
                rem -= 16;
            }
            if (rem >= 8) {
                unsigned int *dw = (unsigned int *)d;
                const unsigned int *sw = (const unsigned int *)s;
                dw[0] = sw[0]; dw[1] = sw[1];
                d += 8;
                s += 8;
                rem -= 8;
            }
            if (rem >= 4) {
                *(unsigned int *)d = *(const unsigned int *)s;
                d += 4;
                s += 4;
                rem -= 4;
            }
        }
    }
tail:
    while (rem != 0) {
        *d++ = *s++;
        rem--;
    }
    return dst;
}

/* 0x00015494: trampoline to memcpy. */
void *memcpy_thunk(void *dst, const void *src, unsigned int n)
{
    return memcpy(dst, src, n);
}

extern void sub_00015878(char *dst, int a1, int a2, int a3, int a4, int flags);

/* 0x00015ACC: format floating-point scientific notation exponent suffix. */
void sub_00015ACC(char *buf, int a1, int exp, int a3, int a4, int flags)
{
    char *p = buf;
    char *end = buf + 78;

    sub_00015878(buf, a1, 0, a3, a4, flags);
    while (*p != '\0')
        p++;
    if (p < end) {
        *p++ = (flags & 2) ? 'E' : 'e';
        if (p < end) {
            if (exp >= 0) {
                *p = '+';
            } else {
                exp = -exp;
                *p = '-';
            }
            p++;
        }
    }
    if (exp > 99 || (flags & 4)) {
        if (p >= end)
            goto done;
        *p++ = (char)(exp / 100 + '0');
        exp %= 100;
    }
    if (p < end) {
        int q = exp / 10;
        *p++ = (char)(q + '0');
        if (p < end)
            *p++ = (char)(exp - q * 10 + '0');
    }
done:
    *p = '\0';
}
