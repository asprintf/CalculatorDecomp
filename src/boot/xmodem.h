#ifndef XMODEM_H
#define XMODEM_H

/* Reboot countdown and XMODEM-1K/CRC receiver. */

unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt);
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt);
void thunk_wait_on_key_reset(void);
void boot_fatal_error(const char *msg, const char *file);
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len);
unsigned char console_has_data_u8(void);
int thunk_console_write_byte(unsigned char arg);
unsigned int xmodem_send_nak(void);
unsigned int xmodem_send_ack(void);
unsigned int xmodem_send_can(void);
unsigned char console_read_byte(void);
int console_read_byte_timeout(unsigned char *out, unsigned int timeout_units);
unsigned int console_drain_input(void);
signed short xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void));
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void));
void console_reset_and_flush(void);
void boot_before_jump_hook(void);
void boot_save_load_time(void);
void thunk_console_puts(const char *s);

#endif /* XMODEM_H */
