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

void *crypt_sha_get_handle(void);
void crypt_sha_cmd_process_block(unsigned int arg);
int sha256_update(struct Sha256Ctx *ctx, const unsigned char *data, unsigned int len);
void crypt_sha_cmd_read_digest(unsigned int arg);
int sha256_final(struct Sha256Ctx *ctx, void *out, unsigned int *out_len);
int sha256_reset(struct Sha256Ctx *ctx);
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len);

#endif /* CRYPT_SHA_H */
