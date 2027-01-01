/* CFLAGS: -O2 -funroll-loops --param max-unroll-times=2 -fno-strict-aliasing */
/* snprintf_wrapper (0x00013AF8), vsprintf_ext (0x00013B50),
 * and vsnprintf_bounded (0x000144D4). */

#include <stdarg.h>
#include "libc.h"
#include "rom_misc.h"

/* 0x00013AF8: wrapper forwarding buffer + length to 0x000144D4. */
int snprintf_wrapper(char *dst, unsigned int len, const char *fmt, ...)
{
    char tmp;
    va_list ap;
    int r = -1;

    va_start(ap, fmt);
    if (len == 0u)
        return vsnprintf_bounded(&tmp, fmt, ap, 1);
    if (dst)
        r = vsnprintf_bounded(dst, fmt, ap, (int)len);
    va_end(ap);
    return r;
}

/* 0x00013B50: vsprintf-style formatter with optional custom specifier callback. */
int vsprintf_ext(char *out, const char *fmt, va_list ap, int (*ext_cb)(int, char *, va_list *))
{
    char ch;
    int left;
    char pad;
    int prec, sign, i, c, carry;
    double dval;
    char *start = out;
    const char *digits = "0123456789ABCDEF";
    int width, off, len, flags;
    const char *src;
    int base, val;
    const char *add;
    char tmp[80];

    while ((ch = *fmt) != '\0') {
        fmt++;
        if (ch == '%') {
            ch = *fmt;
            left = (ch == '-');
            if (left) {
                ch = *++fmt;
                pad = ' ';
            } else if (ch == '0') {
                ch = *++fmt;
                pad = '0';
            } else {
                pad = ' ';
            }
            if (ch == '*') {
                width = va_arg(ap, int);
                ch = *++fmt;
            } else {
                for (width = 0; ch >= '0' && ch <= '9'; ch = *++fmt)
                    width = width * 10 + ch - '0';
            }
            prec = 0;
            flags = 0;
            if (ch == '.') {
                flags = 8;
                ch = *++fmt;
                if (ch == '*') {
                    prec = va_arg(ap, int);
                    ch = *++fmt;
                } else {
                    for (; ch >= '0' && ch <= '9'; ch = *++fmt)
                        prec = prec * 10 + ch - '0';
                }
            }
            if (ch == 'l') {
                flags |= 4;
                ch = *++fmt;
            }
            fmt++;
            c = ch;
            if (c >= 'A' && c <= 'Z') {
                flags |= 2;
                c += 'a' - 'A';
            }
            sign = 0;
            len = 0;
            src = tmp;
            switch (c) {
            case '\0':
                goto done;
            case 'c':
                tmp[0] = va_arg(ap, int);
                len = 1;
                break;
            case 's':
                src = va_arg(ap, const char *);
                if (src == 0)
                    src = "null";
                while (prec == 0 || len < prec) {
                    if (src[len] == '\0')
                        break;
                    len++;
                }
                break;
            case 'r':
                val = (unsigned short)va_arg(ap, int);
                len = err_tbl_lookup_str(val, tmp);
                if (len != 0)
                    break;
                pad = '0';
                width = 4;
                add = "";
                base = 16;
                off = len;
                goto number;
            case 'a':
            case 'p':
                width = 8;
                pad = '0';
                /* fall through */
            case 'x':
                add = "00000008";
                base = 16;
                goto get_number;
            case 'u':
                add = "8463847412";
                base = 10;
                goto get_number;
            case 'd':
            case 'i':
                sign = 1;
                add = "8463847412";
                base = 10;
                goto get_number;
            case 'o':
                add = "00000000002";
                base = 8;
            get_number:
                /* Arithmetic is signed: with bit 31 set, clear it and add the
                 * digits of 0x80000000 (least significant first) from `add`. */
                val = va_arg(ap, int);
                if (sign && val < 0) {
                    if (pad == ' ') {
                        tmp[0] = '-';
                        len = 1;
                    } else {
                        *out++ = '-';
                        width--;
                    }
                }
                if (sign && val < 0) {
                    add = "";
                    val = -val;
                } else if (val < 0) {
                    val += 0x80000000;
                } else {
                    add = "";
                }
                off = len;
            number:
                carry = 0;
                do {
                    carry += val % base;
                    val /= base;
                    if (*add != '\0')
                        carry += *add++ - '0';
                    tmp[len] = digits[carry % base];
                    if (!(flags & 2))
                        tmp[len] |= 0x20;
                    len++;
                    carry /= base;
                } while (val != 0 || *add != '\0');
                reverse_bytes((unsigned char *)(tmp + off), len - off);
                break;
            case 'e':
            case 'f':
            case 'g':
                if (va_arg_double_abs(&ap, &dval)) {
                    if (pad == ' ') {
                        tmp[0] = '-';
                        len = 1;
                    } else {
                        if (out - start == 256)
                            return -256;
                        *out++ = '-';
                        width--;
                    }
                }
                len += fmt_double_efg(c, tmp + len, &dval, prec, flags);
                break;
            case 'n':
                *va_arg(ap, int *) = out - start;
                break;
            default:
                if (ext_cb == 0) {
                    tmp[0] = c;
                    len = 1;
                } else {
                    len = ext_cb(c, tmp, &ap);
                }
                break;
            }
            if (left) {
                for (i = 0; i < len; i++)
                    *out++ = src[i];
                width -= len;
                for (i = 0; i < width; i++)
                    *out++ = pad;
            } else {
                for (i = 0; i < width - len; i++)
                    *out++ = pad;
                for (i = 0; i < len; i++)
                    *out++ = src[i];
            }
        } else {
            *out++ = ch;
        }
    }
done:
    *out = '\0';
    return out - start;
}

/* 0x000144D4: bounded formatter. With max_len > 0 it stores at most max_len - 1
 * characters and returns the untruncated length; otherwise it returns the number
 * stored. Returns -256 once 256 characters have been stored. */
int vsnprintf_bounded(char *out, const char *fmt, va_list ap, int max_len)
{
    char ch;
    int left;
    char pad;
    int total = 0;
    int prec, sign, i, c, carry;
    double dval;
    char *start = out;
    const char *digits = "0123456789ABCDEF";
    int width, off, len, flags;
    const char *src;
    int base, val;
    const char *add;
    char tmp[80];

    while ((ch = *fmt) != '\0') {
        fmt++;
        if (ch == '%') {
            ch = *fmt;
            left = (ch == '-');
            if (left) {
                ch = *++fmt;
                pad = ' ';
            } else if (ch == '0') {
                ch = *++fmt;
                pad = '0';
            } else {
                pad = ' ';
            }
            if (ch == '*') {
                width = va_arg(ap, int);
                ch = *++fmt;
            } else {
                for (width = 0; ch >= '0' && ch <= '9'; ch = *++fmt)
                    width = width * 10 + ch - '0';
            }
            prec = 0;
            flags = 0;
            if (ch == '.') {
                flags = 8;
                ch = *++fmt;
                if (ch == '*') {
                    prec = va_arg(ap, int);
                    ch = *++fmt;
                } else {
                    for (; ch >= '0' && ch <= '9'; ch = *++fmt)
                        prec = prec * 10 + ch - '0';
                }
            }
            if (ch == 'l') {
                flags |= 4;
                ch = *++fmt;
            }
            fmt++;
            c = ch;
            if (c >= 'A' && c <= 'Z') {
                flags |= 2;
                c += 'a' - 'A';
            }
            sign = 0;
            len = 0;
            src = tmp;
            switch (c) {
            case '\0':
                goto done;
            case 'c':
                tmp[0] = va_arg(ap, int);
                len = 1;
                break;
            case 's':
                src = va_arg(ap, const char *);
                if (src == 0)
                    src = "null";
                while (prec == 0 || len < prec) {
                    if (src[len] == '\0')
                        break;
                    len++;
                }
                break;
            case 'r':
                val = (unsigned short)va_arg(ap, int);
                len = err_tbl_lookup_str(val, tmp);
                if (len != 0)
                    break;
                pad = '0';
                width = 4;
                add = "";
                base = 16;
                off = len;
                goto number;
            case 'a':
            case 'p':
                width = 8;
                pad = '0';
                /* fall through */
            case 'x':
                add = "00000008";
                base = 16;
                goto get_number;
            case 'u':
                add = "8463847412";
                base = 10;
                goto get_number;
            case 'd':
            case 'i':
                sign = 1;
                add = "8463847412";
                base = 10;
                goto get_number;
            case 'o':
                add = "00000000002";
                base = 8;
            get_number:
                /* Arithmetic is signed: with bit 31 set, clear it and add the
                 * digits of 0x80000000 (least significant first) from `add`. */
                val = va_arg(ap, int);
                if (sign && val < 0) {
                    if (pad == ' ') {
                        tmp[0] = '-';
                        len = 1;
                    } else {
                        if (out - start == 256)
                            return -256;
                        *out++ = '-';
                        width--;
                    }
                }
                if (sign && val < 0) {
                    add = "";
                    val = -val;
                } else if (val < 0) {
                    val += 0x80000000;
                } else {
                    add = "";
                }
                off = len;
            number:
                carry = 0;
                do {
                    carry += val % base;
                    val /= base;
                    if (*add != '\0')
                        carry += *add++ - '0';
                    tmp[len] = digits[carry % base];
                    if (!(flags & 2))
                        tmp[len] |= 0x20;
                    len++;
                    carry /= base;
                } while (val != 0 || *add != '\0');
                reverse_bytes((unsigned char *)(tmp + off), len - off);
                break;
            case 'e':
            case 'f':
            case 'g':
                if (va_arg_double_abs(&ap, &dval)) {
                    if (pad == ' ') {
                        tmp[0] = '-';
                        len = 1;
                    } else {
                        if (out - start == 256)
                            return -256;
                        *out++ = '-';
                        width--;
                    }
                }
                len += fmt_double_efg(c, tmp + len, &dval, prec, flags);
                break;
            case 'n':
                *va_arg(ap, int *) = out - start;
                break;
            default:
                tmp[0] = c;
                len = 1;
                break;
            }
            if (max_len <= 0) {
                if (left) {
                    for (i = 0; i < len; i++) {
                        if (out - start == 256)
                            return -256;
                        *out++ = src[i];
                    }
                    for (i = 0; i < width - len; i++) {
                        if (out - start == 256)
                            return -256;
                        *out++ = pad;
                    }
                } else {
                    for (i = 0; i < width - len; i++) {
                        if (out - start == 256)
                            return -256;
                        *out++ = pad;
                    }
                    for (i = 0; i < len; i++) {
                        if (out - start == 256)
                            return -256;
                        *out++ = src[i];
                    }
                }
            } else {
                if (left) {
                    for (i = 0; i < len; i++) {
                        if (out - start == 256)
                            return -256;
                        if (total < max_len - 1)
                            *out++ = *src++;
                        total++;
                    }
                    for (i = 0; i < width - len; i++) {
                        if (out - start == 256)
                            return -256;
                        if (total < max_len - 1)
                            *out++ = pad;
                        total++;
                    }
                } else {
                    for (i = 0; i < width - len; i++) {
                        if (out - start == 256)
                            return -256;
                        if (total < max_len - 1)
                            *out++ = pad;
                        total++;
                    }
                    for (i = 0; i < len; i++) {
                        if (out - start == 256)
                            return -256;
                        if (total < max_len - 1)
                            *out++ = *src++;
                        total++;
                    }
                }
            }
        } else {
            if (out - start == 256)
                return -256;
            if (max_len <= 0) {
                *out++ = ch;
            } else {
                if (total < max_len - 1)
                    *out++ = ch;
                total++;
            }
        }
    }
done:
    *out = '\0';
    total = max_len > 0 ? total : out - start;
    return total;
}
