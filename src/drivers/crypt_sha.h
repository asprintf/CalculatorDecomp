#ifndef CRYPT_SHA_H
#define CRYPT_SHA_H

/* crypt_sha driver (14): SHA-256 engine, driver commands and client wrappers. */

/* Registers of the SHA-256 engine. */
struct ShaRegs {
    unsigned int ctrl;              /* +0x00: SHA_CTRL_* */
    unsigned int pad_04;
    unsigned int write_allow;       /* +0x08: which protected blocks accept writes */
    unsigned int pad_0c;
    unsigned int block[16];         /* +0x10: big-endian */
    unsigned int pad_50[4];
    unsigned int digest[8];         /* +0x60: big-endian */
};

#define SHA ((volatile struct ShaRegs *)0xCC000000u)

#define SHA_CTRL_FIRST  0x0Au      /* process the first block */
#define SHA_CTRL_NEXT   0x0Eu      /* process a later block */
#define SHA_CTRL_RESET  0x10u
#define SHA_CTRL_BUSY   0x800u

struct Sha256Ctx {
    unsigned char buf[64];
    unsigned char is_first;
    unsigned char pos;
    unsigned char pad[2];
    unsigned int total_len;
};

struct Driver *crypt_sha_get_handle(void);
void crypt_sha_cmd_process_block(unsigned int arg);
int sha256_update(struct Sha256Ctx *ctx, const unsigned char *data, unsigned int len);
void crypt_sha_cmd_read_digest(unsigned int arg);
int sha256_final(struct Sha256Ctx *ctx, void *out, unsigned int *out_len);
int sha256_reset(struct Sha256Ctx *ctx);
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len);

struct Driver;
struct DrvReq;

void sha256_hw_read_digest(unsigned char *dst);
void crypt_sha_read_digest(struct DrvReq *req);
int sha256_hw_process_block(struct Sha256Ctx *ctx);
void crypt_sha_process_block(struct DrvReq *req);

#endif /* CRYPT_SHA_H */
