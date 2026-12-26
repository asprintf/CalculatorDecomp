/* CFLAGS: -Os -fno-strict-aliasing -fno-tree-dominator-opts */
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

extern unsigned int nand_geom_align_down_block(unsigned int addr);
extern unsigned int nand_geom_block_size(void);
extern int nand_erase_block(unsigned int tag, unsigned int blk, unsigned int arg3);

/* 0x00005804: verify count consecutive NAND blocks via nand_erase_block. */
int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned int i;

    for (i = 0u; i < count; i++) {
        if (!nand_erase_block(tag, blk, arg3))
            return 0;
        blk += nand_geom_block_size();
    }
    return 1;
}

/* 0x0000F3C8: 8-bit additive checksum over buf[0..len-1]. */
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len)
{
    unsigned char sum = 0;
    unsigned int i;

    for (i = 0; (unsigned short)i < len; i++)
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
    unsigned int i = 0;

    while (i < max && s[i] != 0) {
        if (s[i] == target)
            return s + i;
        i++;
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
        *--p = (char)(nib > 9u ? nib + '7' : nib + '0');
        val >>= 4;
        i++;
    }
    return val == 0;
}

extern unsigned char hex_char_to_nibble(int c);

/* 0x00010BEC: parse len hex characters into a 16-bit unsigned integer. */
unsigned short hex_str_to_u16(const char *s, unsigned int len)
{
    unsigned short acc = 0;
    unsigned int i;

    for (i = 0; i < len; i++)
        acc = (unsigned short)((acc << 4) + hex_char_to_nibble((unsigned char)s[i]));
    return acc;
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

/* Floating-point printf helpers (0x15878..0x16544) moved to src/printf_fmt.c (-O2 -fno-strict-aliasing). */

/* Shared helper for 0x13B50 (vsprintf) and 0x144D4 (vsnprintf). */
extern int va_arg_double_abs(unsigned int **ap, double *out);
extern unsigned int err_tbl_lookup_str(unsigned int key, char *dst);

static int fmt_uint(char *out, unsigned int v, unsigned int base, int upper)
{
    static const char digs_u[] = "0123456789ABCDEF";
    static const char digs_l[] = "0123456789abcdef";
    const char *d = upper ? digs_u : digs_l;
    int n = 0;

    do {
        out[n++] = d[v % base];
        v /= base;
    } while (v != 0u);
    reverse_bytes(out, (unsigned int)n);
    return n;
}

static int vsprintf_core(char *dst, const char *fmt, unsigned int *ap,
                         int (*ext_cb)(int, char *, unsigned int **),
                         int max_len, int bounded)
{
    char *out = dst;
    int total = 0;
    char tmp[80];
    double dval;

    while (*fmt != '\0') {
        unsigned char ch = (unsigned char)*fmt++;
        int left;
        int pad;
        int width = 0;
        int prec = 0;
        int flags = 0;
        int len = 0;
        const char *src = tmp;
        int spec;

        if (ch != '%') {
            if (bounded) {
                if (out - dst == 256)
                    return -256;
                if (max_len <= 0 || total < max_len - 1)
                    *out++ = (char)ch;
                total++;
            } else {
                *out++ = (char)ch;
            }
            continue;
        }
        ch = (unsigned char)*fmt;
        if (ch == '-') {
            left = 1;
            pad = ' ';
            ch = (unsigned char)*++fmt;
        } else {
            left = 0;
            if (ch == '0') {
                pad = '0';
                ch = (unsigned char)*++fmt;
            } else {
                pad = ' ';
            }
        }
        if (ch == '*') {
            width = (int)*ap++;
            ch = (unsigned char)*++fmt;
        } else {
            while ((unsigned int)(ch - '0') <= 9u) {
                width = width * 10 + (int)(ch - '0');
                ch = (unsigned char)*++fmt;
            }
        }
        if (ch == '.') {
            flags = 8;
            ch = (unsigned char)*++fmt;
            if (ch == '*') {
                prec = (int)*ap++;
                ch = (unsigned char)*++fmt;
            } else {
                while ((unsigned int)(ch - '0') <= 9u) {
                    prec = prec * 10 + (int)(ch - '0');
                    ch = (unsigned char)*++fmt;
                }
            }
        }
        if (ch == 'l') {
            flags |= 4;
            ch = (unsigned char)*++fmt;
        }
        spec = (int)ch;
        if ((unsigned int)(spec - 'A') <= 25u) {
            spec += 32;
            flags |= 2;
        }
        fmt++;
        switch (spec) {
        case 0:
            goto done;
        case 'a':
        case 'p':
            width = 8;
            pad = '0';
            len = fmt_uint(tmp, *ap++, 16u, (flags & 2) != 0);
            break;
        case 'c':
            tmp[0] = (char)*ap++;
            len = 1;
            break;
        case 'd':
        case 'i': {
            int sv = (int)*ap++;

            if (sv < 0) {
                unsigned int uv = (unsigned int)(0 - sv);

                if (pad == ' ') {
                    tmp[0] = '-';
                    len = 1 + fmt_uint(tmp + 1, uv, 10u, (flags & 2) != 0);
                } else {
                    if (bounded) {
                        if (out - dst == 256)
                            return -256;
                        if (max_len <= 0 || total < max_len - 1)
                            *out++ = '-';
                        total++;
                    } else {
                        *out++ = '-';
                    }
                    width--;
                    len = fmt_uint(tmp, uv, 10u, (flags & 2) != 0);
                }
            } else {
                len = fmt_uint(tmp, (unsigned int)sv, 10u, (flags & 2) != 0);
            }
            break;
        }
        case 'e':
        case 'f':
        case 'g': {
            int off = 0;

            if (va_arg_double_abs(&ap, &dval) != 0) {
                if (pad == ' ') {
                    tmp[0] = '-';
                    off = 1;
                } else {
                    if (out - dst == 256)
                        return -256;
                    if (!bounded || max_len <= 0 || total < max_len - 1)
                        *out++ = '-';
                    if (bounded)
                        total++;
                    width--;
                }
            }
            len = off + (int)fmt_double_efg(spec, tmp + off, &dval, prec, flags);
            break;
        }
        case 'n': {
            int *np = (int *)*ap++;

            *np = (int)(out - dst);
            len = 0;
            break;
        }
        case 'o':
            len = fmt_uint(tmp, *ap++, 8u, (flags & 2) != 0);
            break;
        case 'r': {
            unsigned short key = (unsigned short)*ap++;

            len = (int)err_tbl_lookup_str(key, tmp);
            if (len == 0) {
                width = 4;
                pad = '0';
                len = fmt_uint(tmp, key, 16u, (flags & 2) != 0);
            }
            break;
        }
        case 's': {
            const char *s = (const char *)*ap++;

            if (s == 0)
                s = "null";
            src = s;
            len = 0;
            while (s[len] != '\0' && (prec == 0 || len < prec))
                len++;
            break;
        }
        case 'u':
            len = fmt_uint(tmp, *ap++, 10u, (flags & 2) != 0);
            break;
        case 'x':
            len = fmt_uint(tmp, *ap++, 16u, (flags & 2) != 0);
            break;
        default:
            if (ext_cb != 0) {
                len = ext_cb(spec, tmp, &ap);
            } else {
                tmp[0] = (char)spec;
                len = 1;
            }
            break;
        }
        if (left) {
            int i;

            for (i = 0; i < len; i++) {
                if (bounded) {
                    if (out - dst == 256)
                        return -256;
                    if (max_len <= 0 || total < max_len - 1)
                        *out++ = src[i];
                    total++;
                } else {
                    *out++ = src[i];
                }
            }
            for (i = 0; i < width - len; i++) {
                if (bounded) {
                    if (out - dst == 256)
                        return -256;
                    if (max_len <= 0 || total < max_len - 1)
                        *out++ = (char)pad;
                    total++;
                } else {
                    *out++ = (char)pad;
                }
            }
        } else {
            int i;

            for (i = 0; i < width - len; i++) {
                if (bounded) {
                    if (out - dst == 256)
                        return -256;
                    if (max_len <= 0 || total < max_len - 1)
                        *out++ = (char)pad;
                    total++;
                } else {
                    *out++ = (char)pad;
                }
            }
            for (i = 0; i < len; i++) {
                if (bounded) {
                    if (out - dst == 256)
                        return -256;
                    if (max_len <= 0 || total < max_len - 1)
                        *out++ = src[i];
                    total++;
                } else {
                    *out++ = src[i];
                }
            }
        }
    }
done:
    *out = '\0';
    return (bounded && max_len > 0) ? total : (int)(out - dst);
}

/* 0x00013B50: vsprintf-style formatter with optional custom specifier callback. */
int vsprintf_ext(char *dst, const char *fmt, unsigned int *ap, int (*ext_cb)(int, char *, unsigned int **))
{
    return vsprintf_core(dst, fmt, ap, ext_cb, 0, 0);
}

/* 0x000144D4: vsnprintf-style bounded formatter (max 256 bytes output when unbounded). */
int vsnprintf_bounded(char *dst, const char *fmt, unsigned int *ap, int max_len)
{
    return vsprintf_core(dst, fmt, ap, 0, max_len, 1);
}
