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
        *--p = (char)(nib <= 9u ? nib + '0' : nib + '7');
        val >>= 4;
        i++;
    }
    return val == 0;
}

extern unsigned int hex_char_to_nibble(unsigned char c);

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

extern char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6);

/* 0x00015ACC: format floating-point scientific notation exponent suffix. */
void fmt_scientific_exp(char *buf, int a1, int exp, int a3, int a4, int flags)
{
    char *p = buf;
    char *end = buf + 78;

    fmt_decimal_digits(buf, (const char *)a1, 0, a3, a4, flags);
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

/* 0x00015878: format digit string with decimal exponent and precision (max 78 chars). */
extern unsigned int g_var_fcb0;

char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6)
{
    char *end = dst + 78;
    int i = 0;

    g_var_fcb0 = arg6;
    if (exp < 0) {
        *dst++ = '0';
    } else {
        while (exp >= 0 && dst < end) {
            *dst++ = (i < len) ? digits[i++] : '0';
            exp--;
        }
    }
    if (prec > 0 && dst < end) {
        int rem = prec;

        *dst++ = '.';
        while (exp < -1 && rem > 0 && dst < end) {
            *dst++ = '0';
            exp++;
            rem--;
        }
        while (i < len && rem > 0 && dst < end) {
            *dst++ = digits[i++];
            rem--;
        }
        while (rem > 0 && dst < end) {
            *dst++ = '0';
            rem--;
        }
    }
    *dst = '\0';
    return dst;
}

/* 0x00016544: extract fractional decimal digits from double in [0, 1) with rounding. */
int double_extract_frac_digits(double x, int digits, char *out)
{
    int i;
    int carry;

    if (x == 0.0) {
        for (i = 0; i < digits; i++)
            out[i] = '0';
        out[digits] = '\0';
        return 0;
    }
    for (i = 0; i <= digits; i++) {
        int d;

        x *= 10.0;
        d = (int)x;
        out[i] = (char)('0' + d);
        x -= (double)d;
    }
    if (digits <= 15 && (unsigned char)out[digits] >= '5') {
        char *p = out + ((digits < 0) ? 0 : digits);

        carry = -1;
        for (;;) {
            *p = '0';
            if (p == out) {
                carry = 0;
                p++;
            }
            p--;
            *p = (char)(*p + 1);
            if (*p != ':')
                break;
        }
    } else {
        carry = -1;
    }
    out[digits] = '\0';
    return carry;
}

/* 0x00015C2C: format double for printf specifiers 'e', 'f', 'g'. */
extern double double_normalize_pow10(double x, int *exp);

unsigned int fmt_double_efg(int spec, char *buf, const double *valp, int prec, int flags)
{
    double v = *valp;
    union { double d; unsigned long long u; } bits;
    char digits[20];
    int exp;
    int ndig;

    bits.d = v;
    if ((bits.u & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL) {
        if ((bits.u & 0x000FFFFFFFFFFFFFULL) != 0ULL)
            strcpy_inline(buf, "NaN");
        else
            strcpy_inline(buf, "INF");
        return strlen(buf);
    }
    if ((flags & 8) == 0)
        prec = 6;
    v = double_normalize_pow10(v, &exp);
    if (spec == 'f') {
        int p = (prec < 0) ? 0 : prec;

        ndig = p + exp;
        if (ndig <= 0) {
            ndig = 1;
            digits[0] = (v >= 0.5) ? '1' : '0';
        } else {
            if (ndig >= 16)
                ndig = 16;
            exp += double_extract_frac_digits(v, ndig, digits);
        }
        fmt_decimal_digits(buf, digits, exp, ndig, p, (unsigned int)flags);
    } else if (spec == 'g') {
        int p = prec;

        if (p <= 0) {
            exp += double_extract_frac_digits(v, 1, digits);
            p = 1;
            ndig = 1;
        } else {
            if (p > 16)
                p = 16;
            exp += double_extract_frac_digits(v, p, digits);
            ndig = p;
            while (ndig > 1 && digits[ndig - 1] == '0')
                ndig--;
        }
        if (exp < p && exp >= -4)
            fmt_decimal_digits(buf, digits, exp, ndig, ndig - exp - 1, (unsigned int)flags);
        else
            fmt_scientific_exp(buf, (int)digits, exp, ndig, ndig - 1, flags);
    } else if (spec == 'e') {
        if (prec >= 0) {
            ndig = prec + 1;
            if (ndig > 16)
                ndig = 16;
        } else {
            ndig = 1;
            prec = 0;
        }
        exp += double_extract_frac_digits(v, ndig, digits);
        fmt_scientific_exp(buf, (int)digits, exp, ndig, prec, flags);
    }
    return strlen(buf);
}

/* 0x00015F9C: normalize positive/negative double into [1.0, 10.0) using base-10 power tables. */
extern const double *get_var_8830_addr(void);
extern const double *get_var_8878_addr(void);

double double_normalize_pow10(double x, int *exp)
{
    const double *pos = get_var_8830_addr();
    const double *neg = get_var_8878_addr();
    int e = 0;

    *exp = 0;
    if (x == 0.0)
        return 0.0;
    if (x < 0.0)
        x = -x;
    if (x < 1.0) {
        if (x < neg[8]) { x *= pos[8]; e -= 256; }
        if (x < neg[7]) { x *= pos[7]; e -= 128; }
        if (x < neg[6]) { x *= pos[6]; e -= 64; }
        if (x < neg[5]) { x *= pos[5]; e -= 32; }
        if (x < neg[4]) { x *= pos[4]; e -= 16; }
        if (x < neg[3]) { x *= pos[3]; e -= 8; }
        if (x < neg[2]) { x *= pos[2]; e -= 4; }
        if (x < neg[1]) { x *= pos[1]; e -= 2; }
        if (neg[0] > x) { x *= pos[0]; e -= 1; }
    } else {
        if (x >= pos[8]) { x /= pos[8]; e += 256; }
        if (x >= pos[7]) { x /= pos[7]; e += 128; }
        if (x >= pos[6]) { x /= pos[6]; e += 64; }
        if (x >= pos[5]) { x /= pos[5]; e += 32; }
        if (x >= pos[4]) { x /= pos[4]; e += 16; }
        if (x >= pos[3]) { x /= pos[3]; e += 8; }
        if (x >= pos[2]) { x /= pos[2]; e += 4; }
        if (x >= pos[1]) { x /= pos[1]; e += 2; }
        if (pos[0] <= x) { x /= pos[0]; e += 1; }
        if (x >= 1.0)    { x /= 10.0;   e += 1; }
    }
    *exp = e;
    return x;
}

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
