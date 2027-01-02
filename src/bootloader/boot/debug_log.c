/* CFLAGS: -Os -fstack-protector */
/* Messages of the drivers. */

#include "debug_log.h"
#include <stdarg.h>
#include "serial_client.h"
#include "uart.h"

/* levels that are not printed */
#define LOG_LEVEL_TRACE   4
#define LOG_LEVEL_HIDDEN  0x2000

/* print a message on the console. File, line and code are not shown in this build. */
void debug_log(const char *file, int line, unsigned int code, int level, const char *fmt, ...)
{
    va_list args;

    if (level == LOG_LEVEL_TRACE || level == LOG_LEVEL_HIDDEN)
        return;
    va_start(args, fmt);
    console_vprintf_ch(console_get_port(), fmt, args);
    va_end(args);
}
