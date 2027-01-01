#ifndef CONSOLE_H
#define CONSOLE_H

/* Number formatting and logging helpers for the console. */

struct Driver;

void set_verbose_log(unsigned int val);
unsigned int hex_nibble(unsigned int v);
char *u32_to_dec_str(unsigned int val, char *dst);
void console_puts_if_enabled(const struct Driver *drv, const char *s);
void log_u32_dec(const struct Driver *drv, unsigned int val);
void log_u32_hex(const struct Driver *drv, unsigned int val);
void console_puts_if_verbose(const char *s);
void log_if_enabled(const struct Driver *drv, const char *fmt, ...);

extern unsigned int g_verbose_log;

#endif /* CONSOLE_H */
