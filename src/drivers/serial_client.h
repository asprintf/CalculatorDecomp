#ifndef SERIAL_CLIENT_H
#define SERIAL_CLIENT_H

/* Client wrappers for the serial ports, and the console port built on them. */

/* Serial port used by the console (0 or 1), and the driver handles of both ports
   (opened on first use by serial_get_handle). */
struct Driver;

struct Console {
    unsigned char port;
    struct Driver *handles[2];
};

extern struct Console g_console;

unsigned char console_get_port(void);
struct Driver *serial_get_handle(unsigned int idx);
int serial_set_config(unsigned int idx, const void *src);
int serial_get_config(unsigned int idx, void *dst);
int serial_clear_stats(unsigned int idx);
int serial_has_data(unsigned int idx);
int console_has_data(void);
int serial_read_byte(unsigned int idx, void *out);
void console_read_into(void *p);
int console_write_byte(unsigned char arg);
int serial_write_str(unsigned int idx, const char *s);
void console_puts(const char *s);
void console_set_port(unsigned int val);
int console_clear_stats(void);
int serial_write_byte(unsigned int id, unsigned char arg);
int serial_write_buf(unsigned int idx, const unsigned char *buf, unsigned int len);
int console_write_buf(const unsigned char *buf, unsigned int len);

#endif /* SERIAL_CLIENT_H */
