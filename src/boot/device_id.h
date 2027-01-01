#ifndef DEVICE_ID_H
#define DEVICE_ID_H

/* Device ID formatting. */

signed char device_id_format_chip_hex(char *out, unsigned int max_len);
signed char device_id_format(char *out, unsigned int max);
unsigned short device_get_model_id(void);
unsigned short device_get_tag_5200(void);
unsigned short device_get_id_prefix(void);

#endif /* DEVICE_ID_H */
