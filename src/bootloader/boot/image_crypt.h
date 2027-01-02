#ifndef IMAGE_CRYPT_H
#define IMAGE_CRYPT_H

/* Encrypted and zipped boot images. */

struct FwImgHdr;

extern unsigned char g_image_start[];      /* where the boot loader starts */

int boot_image_key_slot(void);
unsigned long long boot_image_nonce(void);
void boot_decrypt_image(struct FwImgHdr *hdr);
void boot_unzip_image(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end, void (*progress_cb)(unsigned short));

int aes_ctr_crypt(int key_slot, unsigned long long nonce, const void *src, void *dst, unsigned int len);
unsigned int zip_mem_file_size(const void *zip, unsigned int zip_len, const char *name);
void zip_mem_read_file(const void *zip, unsigned int zip_len, const char *name, void *dst, unsigned int len);

#endif /* IMAGE_CRYPT_H */
