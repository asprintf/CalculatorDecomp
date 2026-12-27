/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern volatile unsigned int __stack_chk_guard;
extern const unsigned int g_crc32_table[];
extern unsigned int g_err_tbl_8490[];
extern unsigned int g_enc_cnt_d4dc[];

/* 0x00011974: variadic log call gated on obj->field_50. */
void log_if_enabled_11974(const unsigned char *obj, const char *fmt, ...)
{
    va_list ap;

    if (obj && *(const unsigned int *)(obj + 0x50)) {
        va_start(ap, fmt);
        console_vprintf_ch(get_flag_a402a72c(), fmt, ap);
        va_end(ap);
    }
}


/* 0x000117E4: format unsigned 32-bit integer as decimal string into dst. */
char *u32_to_dec_str(unsigned int val, char *dst)
{
    unsigned int div = 1000000000u;
    unsigned int started = 0;
    char *p = dst;
    unsigned int i;

    if (val == 0u) {
        dst[0] = '0';
        dst[1] = '\0';
        return dst;
    }
    for (i = 0; i < 10u; i++) {
        unsigned int d = val / div;
        started |= (d != 0u);
        if (started) {
            *p++ = (char)(d + '0');
            val -= d * div;
        }
        div /= 10u;
    }
    *p = '\0';
    return dst;
}


/* 0x000118D8: log 32-bit value formatted as "0xXXXXXXXX" with stack canary check. */
void log_u32_hex(unsigned int ch, unsigned int val)
{
    volatile unsigned int canary = __stack_chk_guard;
    char buf[9];
    int i;

    call_82c4_if_enabled(ch, "0x");
    for (i = 7; i >= 0; i--) {
        buf[i] = (char)hex_nibble(val & 0xFu);
        val >>= 4;
    }
    buf[8] = '\0';
    call_82c4_if_enabled(ch, buf);
    if (canary != __stack_chk_guard)
        __stack_chk_fail();
}


/* 0x000152C8: standard atoi (skip whitespace, optional +/- sign, decimal digits). */
int atoi_simple(const char *s)
{
    int neg = 0;
    int val = 0;

    while (isspace((unsigned char)*s))
        s++;
    if (*s == '-') {
        neg = 1;
        s++;
    } else if (*s == '+') {
        s++;
    }
    while (isdigit((unsigned char)*s)) {
        val = val * 10 + (*s - '0');
        s++;
    }
    return neg ? -val : val;
}


/* 0x00011888: log unsigned decimal integer with stack canary check. */
void log_u32_dec(unsigned int ch, unsigned int val)
{
    volatile unsigned int canary = __stack_chk_guard;
    char buf[32];

    call_82c4_if_enabled(ch, u32_to_dec_str(val, buf));
    if (canary != __stack_chk_guard)
        __stack_chk_fail();
}


/* 0x000086E0: formatted print to explicit channel via console_vprintf_ch. */
void console_printf_ch(unsigned int ch, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(ch, fmt, ap);
    va_end(ap);
}


/* 0x00008708: formatted print to default channel via console_vprintf_ch. */
void console_printf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    console_vprintf_ch(get_flag_a402a72c(), fmt, ap);
    va_end(ap);
}


/* 0x0000F8B0: compute CRC-32 over buffer with optional byte stride (0 treated as 1). */
unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride)
{
    unsigned int crc = crc32_init();
    unsigned int i;

    if (stride == 0u)
        stride = 1u;
    for (i = 0u; i < len; i += stride)
        crc = crc32_update_byte(crc, buf[i]);
    return crc32_finish(crc);
}


/* 0x00010F1C: convert ASCII hex char to nibble (0..15), returning 0 if invalid. */
unsigned char hex_char_to_nibble(int c)
{
    unsigned char u = (unsigned char)toupper(c);
    if (isdigit(u))
        return (unsigned char)(u - '0');
    if (isxdigit(u))
        return (unsigned char)(u - '7');
    return 0;
}

