#ifndef MF_DATA_H
#define MF_DATA_H

/* mf-data driver (23): manufacturing data, boot image headers and signed block checks. */

struct DrvReq;
struct MfDesc;

void *drv_get_handle_23(void);
int drv_ioctl_23(struct DrvReq *req);
int drv23_cmd_3fe(void *ptr);
unsigned int drv23_get_u32_3fd(void);
unsigned int drv23_get_u32_3fc(void);
unsigned char drv23_get_u8_3fa(void);
int drv23_cmd_3ed(void *ptr);
unsigned int drv23_get_u32_3ec(void);
unsigned short drv23_get_u16_3eb(void);
unsigned short drv23_get_u16_3ea(void);
int boot_read_drv24_image(unsigned int *ctx, unsigned int arg);
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len);
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io);
void tlv_parse_fw_header(const unsigned char *buf, unsigned int len, struct MfDesc *desc);

#endif /* MF_DATA_H */
