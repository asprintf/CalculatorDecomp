/* CFLAGS: -Os -fno-strict-aliasing */
/* SHA-256 hardware engine wrapper (0x000011AC..0x00001574). */

extern volatile unsigned int g_var_ec00;
extern void panic_code_16(void) __attribute__((noreturn));
extern int rtos_control_interrupts(int mode);
extern void call_7780_10(void);
extern int drv14_cmd_3ee(unsigned int ctx);
extern int drv14_cmd_3ef(unsigned int out);
extern void nop_12e7c(void);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int n);

/* 0x000011AC: byte-swap 8 SHA-256 digest words from 0xCC000060..0xCC00007C into dst. */
void sha256_hw_read_digest(unsigned char *dst)
{
    volatile unsigned int *src = (volatile unsigned int *)0xCC000060u;

    while (src < (volatile unsigned int *)0xCC000080u) {
        unsigned int v = (*src >> 24)
                       | ((*src & 0xFF0000u) >> 8)
                       | ((*src & 0xFF00u) << 8)
                       | (*src << 24);
        *(unsigned int *)(dst + ((unsigned int)src - 0xCC000060u)) = v;
        src++;
    }
}

/* 0x00001218: submit 64-byte block to SHA-256 hardware engine (0xCC000000). */
int sha256_hw_process_block(unsigned char *ctx)
{
    int saved = rtos_control_interrupts(-1);
    unsigned int cmd = ctx[0x40] ? 10u : 14u;
    volatile unsigned int *hw = (volatile unsigned int *)0xCC000010u;
    unsigned int i;

    for (i = 0; i < 16u; i++) {
        unsigned int w = *(const unsigned int *)(ctx + i * 4u);
        hw[i] = (w >> 24) | (w << 24) | ((w & 0x00FF0000u) >> 8) | ((w & 0x0000FF00u) << 8);
    }
    *(volatile unsigned int *)0xCC000000u = cmd;
    while (*(volatile unsigned int *)0xCC000000u & 0x800u)
        ;
    ctx[0x41] = 0;
    ctx[0x40] = 0;
    return rtos_control_interrupts(saved);
}

/* 0x00001388: append bytes to SHA-256 staging buffer, flushing full 64-byte blocks. */
int sha256_update(unsigned char *ctx, const unsigned char *data, unsigned int len)
{
    unsigned int i;

    *(unsigned int *)(ctx + 0x44) += len;
    for (i = 0; i < len; i++) {
        unsigned int idx = ctx[0x41];
        unsigned char b = data[i];
        ctx[idx] = b;
        ctx[0x41] = (unsigned char)(idx + 1u);
        if (ctx[0x41] == 64u)
            drv14_cmd_3ee((unsigned int)ctx);
    }
    return 0;
}

/* 0x00001420: pad and finalize SHA-256 hash into out (requires *out_len >= 32). */
int sha256_final(unsigned char *ctx, void *out, unsigned int *out_len)
{
    unsigned char tmp[32];
    unsigned int total;
    unsigned int bits_lo;
    unsigned char idx;

    if (*out_len < 32u) {
        nop_12e7c();
        return 0xFF;
    }
    *out_len = 32u;
    total = *(const unsigned int *)(ctx + 0x44);
    idx = ctx[0x41];
    ctx[idx] = 0x80u;
    idx++;
    ctx[0x41] = idx;
    bits_lo = total << 3;
    if (idx > 56u) {
        idx = ctx[0x41];
        while (idx <= 63u) {
            ctx[idx] = 0;
            idx++;
        }
        ctx[0x41] = idx;
        drv14_cmd_3ee((unsigned int)ctx);
    }
    idx = ctx[0x41];
    while (idx <= 55u) {
        ctx[idx] = 0;
        idx++;
    }
    ctx[0x41] = idx;
    *(unsigned int *)(ctx + idx) = (total >> 29) << 24;
    idx = (unsigned char)(ctx[0x41] + 4u);
    ctx[0x41] = idx;
    *(unsigned int *)(ctx + idx) =
        (bits_lo >> 24) | (bits_lo << 24) |
        ((bits_lo & 0x00FF0000u) >> 8) | ((bits_lo & 0x0000FF00u) << 8);
    ctx[0x41] += 4u;
    drv14_cmd_3ee((unsigned int)ctx);
    drv14_cmd_3ef((unsigned int)tmp);
    memcpy_thunk(out, tmp, 32u);
    nop_12e7c();
    return 0;
}

/* 0x0000153C: SHA-256 reset and state clear. */
int sha256_reset_153c(unsigned char *ctx)
{
    volatile unsigned int *sha = (volatile unsigned int *)0xCC000000u;
    call_7780_10();
    sha[0] = 16u;
    sha[0] = 0u;
    ctx[0x40] = 1u;
    *(unsigned int *)(ctx + 0x44) = 0u;
    ctx[0x41] = 0u;
    return 0;
}

/* 0x00001574: one-shot SHA-256 hash over buffer in 32 KiB chunks with canary check. */
int sha256_hash_chunked(const unsigned char *data, unsigned int len, void *out, unsigned int out_len)
{
    volatile unsigned int canary = g_var_ec00;
    unsigned char ctx[72];
    int rc;

    rc = sha256_reset_153c(ctx);
    while (len != 0u && rc == 0) {
        unsigned int chunk = len < 0x8000u ? len : 0x8000u;
        rc = sha256_update(ctx, data, chunk);
        data += chunk;
        len -= chunk;
    }
    if (rc == 0) {
        unsigned int olen = out_len;
        rc = sha256_final(ctx, out, &olen);
    } else {
        nop_12e7c();
    }
    if (canary != g_var_ec00)
        panic_code_16();
    return rc;
}
