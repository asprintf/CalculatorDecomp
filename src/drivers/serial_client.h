#ifndef SERIAL_CLIENT_H
#define SERIAL_CLIENT_H

/* Client wrappers for the serial ports, and the console port built on them. */

/* Serial port used by the console (0 or 1), and the driver handles of both ports
   (opened on first use by drv7_get_handle). */
struct Console {
    unsigned char port;
    void *handles[2];
};

extern struct Console g_console;

unsigned char console_get_port(void);
void *drv7_get_handle(unsigned int idx);
int drv7_set_config_32(unsigned int idx, const void *src);
int drv7_get_config_32(unsigned int idx, void *dst);
int drv_7fcc_cmd_3ee(unsigned int idx);
int drv7_cmd_3ed_check(unsigned int idx);
int serial_rx_has_data(void);
int drv7_cmd_3ec_read(unsigned int idx, void *out);
void serial_rx_read(void *p);
int serial_tx_write_byte(unsigned char arg);
int drv7_cmd_3ea_write_str(unsigned int idx, const char *s);
void console_puts(void *p);
void console_set_port(unsigned int val);

#endif /* SERIAL_CLIENT_H */
