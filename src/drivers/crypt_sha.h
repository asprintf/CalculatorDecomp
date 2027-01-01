#ifndef CRYPT_SHA_H
#define CRYPT_SHA_H

/* crypt_sha driver (14): SHA-256 engine, driver commands and client wrappers. */

struct Sha256Ctx {
    unsigned char buf[64];
    unsigned char is_first;
    unsigned char pos;
    unsigned char pad[2];
    unsigned int total_len;
};

void *drv_get_handle_14(void);
void drv14_cmd_3ee(unsigned int arg);
int sha256_update(struct Sha256Ctx *ctx, const unsigned char *data, unsigned int len);
void drv14_cmd_3ef(unsigned int arg);
int sha256_final(struct Sha256Ctx *ctx, void *out, unsigned int *out_len);
int sha256_reset(struct Sha256Ctx *ctx);
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len);

#endif /* CRYPT_SHA_H */
