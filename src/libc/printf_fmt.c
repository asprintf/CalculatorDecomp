/* CFLAGS: -O2 -fno-strict-aliasing -fno-inline */
/* Floating-point formatting for printf, and the error message lookup. */

#include "libc.h"

/* format double for printf specifiers 'e', 'f', 'g'. */
typedef void (*FmtFn)(char *, const char *, int, int, int, int);

extern unsigned int g_fmt_flags;
extern const unsigned int g_err_msg_table[];
char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6);
void fmt_scientific_exp(char *buf, int a1, int exp, int a3, int a4, int flags);
int double_extract_frac_digits(double x, int digits, char *out);
double double_normalize_pow10(double x, int *exp);
extern unsigned int g_pow10_table;
extern unsigned int g_pow10_neg_table;

/* format digit string with decimal exponent and precision (max 78 chars). */
char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6)
{
    int i = 0;
    char *end = dst + 78;

    g_fmt_flags = arg6;
    if (exp < 0) {
        *dst++ = '0';
    } else {
        do {
            *dst++ = (i < len) ? digits[i++] : '0';
        } while (--exp >= 0 && dst < end);
    }
    if (prec > 0 && dst < end) {
        *dst++ = '.';
        while (++exp < 0 && --prec >= 0 && dst < end)
            *dst++ = '0';
        while (i < len && --prec >= 0 && dst < end)
            *dst++ = digits[i++];
        while (--prec >= 0 && dst < end)
            *dst++ = '0';
    }
    *dst = '\0';
    return dst;
}

/* format floating-point scientific notation exponent suffix. */
void fmt_scientific_exp(char *buf, int a1, int exp, int a3, int a4, int flags)
{
    char *end = buf + 78;

    fmt_decimal_digits(buf, (const char *)a1, 0, a3, a4, flags);
    while (*buf != '\0')
        buf++;
    if (buf < end)
        *buf++ = (flags & 2) ? 'E' : 'e';
    if (buf < end) {
        if (exp < 0) {
            *buf++ = '-';
            exp = -exp;
        } else {
            *buf++ = '+';
        }
    }
    if (exp > 99 || (flags & 4)) {
        if (buf < end) {
            *buf++ = (char)(exp / 100 + '0');
            exp %= 100;
        }
    }
    if (buf < end) {
        *buf++ = (char)(exp / 10 + '0');
        exp %= 10;
    }
    if (buf < end)
        *buf++ = (char)(exp + '0');
    *buf = '\0';
}

int fmt_double_efg(int spec, char *buf, const double *valp, int prec, int flags)
{
    int exp;
    double v;
    short *w = (short *)&v;
    char digits[20];
    int ndig;
    int n;
    FmtFn fn;

    v = *valp;
    if ((w[3] & 0x7FF0) == 0x7FF0) {
        /* All mantissa bits clear means infinity. */
        if (!((((unsigned short *)w)[3] & 0xF) | w[2] | w[1] | w[0]))
            strcpy_inline(buf, "INF");
        else
            strcpy_inline(buf, "NaN");
        return strlen(buf);
    }
    if (!(flags & 8))
        prec = 6;
    v = double_normalize_pow10(v, &exp);
    switch (spec) {
    case 'e':
        if (prec < 0) {
            ndig = 1;
            prec = 0;
        } else {
            ndig = prec + 1;
            if (ndig > 16)
                ndig = 16;
        }
        exp += double_extract_frac_digits(v, ndig, digits);
        fmt_scientific_exp(buf, (int)digits, exp, ndig, prec, flags);
        break;
    case 'f':
        if (prec < 0)
            prec = 0;
        ndig = prec + exp;
        if (ndig > 0) {
            if (ndig > 16)
                ndig = 16;
            exp += double_extract_frac_digits(v, ndig, digits);
        } else {
            ndig = 1;
            digits[0] = (v >= 0.5) ? '1' : '0';
        }
        fmt_decimal_digits(buf, digits, exp, ndig, prec, flags);
        break;
    case 'g':
        if (prec <= 0)
            prec = 1;
        if (prec > 16)
            prec = 16;
        n = double_extract_frac_digits(v, prec, digits);
        exp += n;
        ndig = prec;
        while (ndig > 1 && digits[ndig - 1] == '0')
            ndig--;
        if (exp < prec && exp >= -4) {
            n = ndig - exp;
            fn = (FmtFn)fmt_decimal_digits;
        } else {
            n = ndig;
            fn = (FmtFn)fmt_scientific_exp;
        }
        fn(buf, digits, exp, ndig, n - 1, flags);
        break;
    }
    return strlen(buf);
}

/* look up key in g_err_msg_table (12-byte entries) and copy string to dst. */
unsigned int err_tbl_lookup_str(unsigned int key, char *dst)
{
    const unsigned int *ent = g_err_msg_table;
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

/* normalize positive/negative double into [1.0, 10.0) using base-10 power tables. */
double double_normalize_pow10(double x, int *exp)
{
    const double *pos = (const double *)get_pow10_table();
    const double *neg = (const double *)get_pow10_neg_table();
    int is_neg;
    int i;

    *exp = 0;
    if (x == 0.0)
        return 0.0;
    if (x < 0.0) {
        is_neg = 1;
        x = -x;
    } else {
        is_neg = 0;
    }
    if (x < 1.0) {
        for (i = 8; i >= 0; i--) {
            if (x < neg[i]) {
                x *= pos[i];
                *exp -= (1 << i);
            }
        }
    } else {
        for (i = 8; i >= 0; i--) {
            if (x >= pos[i]) {
                x /= pos[i];
                *exp += (1 << i);
            }
        }
        if (x >= 1.0) {
            x /= 10.0;
            *exp += 1;
        }
    }
    if (is_neg)
        x = -x;
    return x;
}

/* powers of ten, 10^(2^i). */
unsigned int *get_pow10_table(void) { return &g_pow10_table; }

/* negative powers of ten, 10^-(2^i). */
unsigned int *get_pow10_neg_table(void) { return &g_pow10_neg_table; }

/* extract fractional decimal digits from double in [0, 1) with rounding. */
int double_extract_frac_digits(double x, int digits, char *out)
{
    char *p = out;
    int carry = -1;
    int first = 1;
    int i, d = 0;

    if (x == 0.0) {
        for (i = 0; i < digits; i++)
            *p++ = '0';
        *p = '\0';
        return 0;
    }

    /* Produce digits + 1 digits; the last one only decides the rounding. */
    i = digits;
    while (i-- >= 0) {
        if (first)
            first = 0;
        else
            x -= d;
        x *= 10.0;
        d = (int)x;
        *p++ = d + '0';
    }

    /* Round up, carrying through nines. Past out[0] the value becomes 1.0. */
    if (digits <= 15 && *--p >= '5') {
        do {
            *p = '0';
            if (p == out) {
                p++;
                carry = 0;
            }
            (*--p)++;
        } while (*p == '9' + 1);
    }
    out[digits] = '\0';
    return carry;
}
