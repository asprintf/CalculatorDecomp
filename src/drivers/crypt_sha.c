/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* crypt_sha driver (14): SHA-256 engine, driver commands and client wrappers. */

#include "crypt_sha.h"
#include "board.h"
#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"

/* copy the digest to dst in byte order. */
void sha256_hw_read_digest(unsigned char *dst)
{
    volatile unsigned int *src = SHA->digest;

    while (src < SHA->digest + 8) {
        unsigned int v = (*src >> 24)
                       | ((*src & 0xFF0000u) >> 8)
                       | ((*src & 0xFF00u) << 8)
                       | (*src << 24);
        *(unsigned int *)(dst + ((unsigned int)src - (unsigned int)SHA->digest)) = v;
        src++;
    }
}

/* command 1007: read the digest. */
void crypt_sha_read_digest(struct DrvReq *req)
{
    void *p = (void *)req->arg1;
    if (p)
        sha256_hw_read_digest(p);
}

/* give a 64-byte block to the engine and wait for it. */
int sha256_hw_process_block(struct Sha256Ctx *ctx)
{
    int saved = TCT_Control_Interrupts(-1);
    unsigned int cmd = ctx->is_first ? SHA_CTRL_FIRST : SHA_CTRL_NEXT;
    volatile unsigned int *hw = SHA->block;
    unsigned int i;

    for (i = 0; i < 16u; i++) {
        unsigned int w = ((const unsigned int *)ctx->buf)[i];
        hw[i] = (w >> 24) | (w << 24) | ((w & 0x00FF0000u) >> 8) | ((w & 0x0000FF00u) << 8);
    }
    SHA->ctrl = cmd;
    while (SHA->ctrl & SHA_CTRL_BUSY)
        ;
    ctx->pos = 0;
    ctx->is_first = 0;
    return TCT_Control_Interrupts(saved);
}

/* command 1006: process one 64-byte block. */
void crypt_sha_process_block(struct DrvReq *req)
{
    void *p = (void *)req->arg1;
    if (p)
        sha256_hw_process_block(p);
}

/* hardware SHA-256 driver ioctl dispatch (1, 7, 100, 101, 1006, 1007). */
void crypt_sha_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    int cmd = (int)req->cmd;
    (void)nu;
    req->status = 0;
    switch (cmd) {
    case 1:
    case 7:
    case 100:
    case 101:
        return;
    case 1006:
        crypt_sha_process_block(req);
        return;
    case 1007:
        crypt_sha_read_digest(req);
        return;
    default:
        req->status = -6;
        return;
    }
}

void *crypt_sha_get_handle(void)
{
    if (!g_crypt_sha_handle)
        g_crypt_sha_handle = drv_open(14, -1);
    return g_crypt_sha_handle;
}

void crypt_sha_cmd_process_block(unsigned int arg)
{
    void *h = crypt_sha_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        req.arg1 = arg;
        drv_ioctl(h, &req);
    }
}

/* append bytes to SHA-256 staging buffer, flushing full 64-byte blocks. */
int sha256_update(struct Sha256Ctx *ctx, const unsigned char *data, unsigned int len)
{
    unsigned int i;

    ctx->total_len += len;
    for (i = 0; i < len; i++) {
        ctx->buf[ctx->pos++] = data[i];
        if (ctx->pos == 64u)
            crypt_sha_cmd_process_block((unsigned int)ctx);
    }
    return 0;
}

void crypt_sha_cmd_read_digest(unsigned int arg)
{
    void *h = crypt_sha_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        req.arg1 = arg;
        drv_ioctl(h, &req);
    }
}

/* pad and finalize SHA-256 hash into out (requires *out_len >= 32). */
int sha256_final(struct Sha256Ctx *ctx, void *out, unsigned int *out_len)
{
    unsigned int tmp[8];
    unsigned int total;
    unsigned int bits_lo;

    if (*out_len < 32u) {
        sha256_clock_off();
        return 0xFF;
    }
    *out_len = 32u;
    total = ctx->total_len;
    ctx->buf[ctx->pos++] = 0x80u;
    bits_lo = total << 3;
    if (ctx->pos > 56u) {
        while (ctx->pos <= 63u)
            ctx->buf[ctx->pos++] = 0;
        crypt_sha_cmd_process_block((unsigned int)ctx);
    }
    while (ctx->pos <= 55u)
        ctx->buf[ctx->pos++] = 0;
    *(unsigned int *)(ctx->buf + ctx->pos) = (total >> 29) << 24;
    ctx->pos += 4u;
    *(unsigned int *)(ctx->buf + ctx->pos) =
        (bits_lo >> 24) | (bits_lo << 24) |
        ((bits_lo & 0x00FF0000u) >> 8) | ((bits_lo & 0x0000FF00u) << 8);
    ctx->pos += 4u;
    crypt_sha_cmd_process_block((unsigned int)ctx);
    crypt_sha_cmd_read_digest((unsigned int)tmp);
    memcpy(out, tmp, 32u);
    sha256_clock_off();
    return 0;
}

/* SHA-256 reset and state clear. */
int sha256_reset(struct Sha256Ctx *ctx)
{
    sha256_clock_on();
    SHA->ctrl = SHA_CTRL_RESET;
    SHA->ctrl = 0u;
    ctx->is_first = 1u;
    ctx->total_len = 0u;
    ctx->pos = 0u;
    return 0;
}

/* one-shot SHA-256 hash over buffer in 32 KiB chunks with canary check. */
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len)
{
    struct Sha256Ctx ctx;
    unsigned int rem = len;
    int rc;

    rc = sha256_reset(&ctx);
    while (rem != 0u && rc == 0) {
        unsigned int chunk = rem < 0x8000u ? rem : 0x8000u;

        rc = sha256_update(&ctx, data, chunk);
        rem -= chunk;
        data += chunk;
    }
    if (rc == 0) {
        unsigned int olen = out_len;

        rc = sha256_final(&ctx, out, &olen);
    } else {
        sha256_clock_off();
    }
    return rc;
}
