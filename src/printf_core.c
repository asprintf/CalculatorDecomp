/* CFLAGS: -O2 */
/* Clean-room snprintf_wrapper (0x00013AF8). */

#include <stdarg.h>

extern int vsnprintf_bounded(char *dst, const char *fmt, va_list ap, int max_len);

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
