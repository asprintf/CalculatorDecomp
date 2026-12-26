/* CFLAGS: -O2 -fno-strict-aliasing */
/* Floating-point printf formatting helpers (0x00015878..0x00016734). */

#include "libc.h"

extern unsigned int g_var_fcb0;
extern const unsigned int g_err_tbl_8490[];
extern const double *get_var_8830_addr(void);
extern const double *get_var_8878_addr(void);

/* 0x00015F14: look up key in g_err_tbl_8490 (12-byte entries) and copy string to dst. */
unsigned int err_tbl_lookup_str(unsigned int key, char *dst)
{
    const unsigned int *ent = g_err_tbl_8490;
    const char *src;
    unsigned int i = 0;

    while ((src = (const char *)ent[2]) != 0) {
        if (ent[0] == key) {
            while (src[i] != '\0') {
                dst[i] = src[i];
                i++;
            }
            return i;
        }
        ent += 3;
    }
    return 0u;
}

char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6);
void fmt_scientific_exp(char *buf, int a1, int exp, int a3, int a4, int flags);
int double_extract_frac_digits(double x, int digits, char *out);
double double_normalize_pow10(double x, int *exp);

/* 0x00015878: format digit string with decimal exponent and precision (max 78 chars). */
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

/* 0x00015C2C: format double for printf specifiers 'e', 'f', 'g'. */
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
