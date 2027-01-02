#ifndef DEVICE_ID_H
#define DEVICE_ID_H

/* Device ID formatting. */

signed char device_id_format_chip_hex(char *out, unsigned int max_len);
signed char device_id_format(char *out, unsigned int max);
unsigned short device_get_model_id(void);
unsigned short device_get_tag_5200(void);
int device_tag_is_1(void);         /* boot loader only */
unsigned short device_get_id_prefix(void);
unsigned char efuse_get_rev(void);
void *device_id_get_tail(void *dst, unsigned int len);
unsigned char div10_u8(unsigned int x);
unsigned char mod10_u8(unsigned int x);

#endif /* DEVICE_ID_H */
