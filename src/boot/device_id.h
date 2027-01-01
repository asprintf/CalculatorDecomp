#ifndef DEVICE_ID_H
#define DEVICE_ID_H

/* Device ID formatting. */

signed char device_id_format_chip_hex(char *out, unsigned int max_len);
signed char device_id_format(char *out, unsigned int max);
unsigned short thunk_drv23_get_u16_3ea(void);
unsigned short thunk_drv23_get_u16_3eb(void);
unsigned short pack_nibbles_fad8(void);

#endif /* DEVICE_ID_H */
