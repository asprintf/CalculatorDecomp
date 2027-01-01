/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Number formatting and logging helpers for the console. */

#include "console.h"
#include "serial_client.h"
#include "uart.h"

extern unsigned int g_verbose_log;

/* store value into g_verbose_log (logging/debug enable flag). */
void set_verbose_log(unsigned int val) { g_verbose_log = val; }

/* convert low 4-bit nibble to uppercase ASCII hex digit. */
unsigned int hex_nibble(unsigned int v)
{
    v &= 0xFU;
    if (v <= 9U)
        return v + '0';
    return v + ('A' - 10U);
}

/* format unsigned 32-bit integer as decimal string into dst. */
char *u32_to_dec_str(unsigned int val, char *dst)
{
    char *p = dst;
    int started = 0;
    unsigned int div = 1000000000u;
    int i;

    if (val == 0u) {
        dst[0] = '0';
        dst[1] = '\0';
        return dst;
    }
    for (i = 0; i < 10u; i++) {
        unsigned int d = val / div;
        if (d || started) {
            *p++ = (char)(d + '0');
            val -= d * div;
            started = 1;
        }
        div /= 10u;
    }
    *p = '\0';
    return dst;
}

void console_puts_if_enabled(const unsigned char *obj, void *arg)
{
    if (obj && *(const unsigned int *)(obj + 0x50))
        console_puts(arg);
}

/* log unsigned decimal integer with stack canary check. */
void log_u32_dec(unsigned int ch, unsigned int val)
{
    char buf[32];

    console_puts_if_enabled(ch, u32_to_dec_str(val, buf));
}

/* log 32-bit value formatted as "0xXXXXXXXX" with stack canary check. */
void log_u32_hex(unsigned int ch, unsigned int val)
{
    char buf[9];
    signed char i;

    console_puts_if_enabled(ch, "0x");
    for (i = 7; i >= 0; i--) {
        buf[i] = (char)hex_nibble(val & 0xFu);
        val >>= 4;
    }
    buf[8] = '\0';
    console_puts_if_enabled(ch, buf);
}

void console_puts_if_verbose(void *arg)
{
    if (g_verbose_log)
        console_puts(arg);
}

/* variadic log call gated on obj->field_50. */
void log_if_enabled(const unsigned char *obj, const char *fmt, ...)
{
    va_list ap;

    if (obj && *(const unsigned int *)(obj + 0x50)) {
        va_start(ap, fmt);
        console_vprintf_ch(console_get_port(), fmt, ap);
        va_end(ap);
    }
}
