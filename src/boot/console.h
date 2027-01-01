#ifndef CONSOLE_H
#define CONSOLE_H

/* Number formatting and logging helpers for the console. */

void set_verbose_log(unsigned int val);
unsigned int hex_nibble(unsigned int v);
char *u32_to_dec_str(unsigned int val, char *dst);
void console_puts_if_enabled(const unsigned char *obj, void *arg);
void log_u32_hex(unsigned int ch, unsigned int val);
void console_puts_if_verbose(void *arg);
void log_if_enabled(const unsigned char *obj, const char *fmt, ...);

extern unsigned int g_verbose_log;

#endif /* CONSOLE_H */
