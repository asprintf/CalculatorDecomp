/* CFLAGS: -Os */
/* Static init_array constructors & driver callbacks missed by IDA's funcs.txt. */
#include "fatal_err.h"
#include "libc.h"
#include "ncs.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"
#include "tlv.h"

extern void auth_set_dev_tables(void *root, void *entries);
extern unsigned int g_nu_tick_start;
extern void *g_tlv_cbs[6];
extern void sha256_hw_process_block(const void *block);
extern void sha256_hw_read_digest(void *dst);
extern int stub_zero_df6c(void);
extern void boot_desc_copy(void *ctx);
extern void boot_load_mf_data(unsigned int *drv_priv, unsigned int ctx);
extern int boot_read_image_payload(void *ctx, void *dst);
extern int boot_read_drv24_image(void *ctx, void *dst);
extern unsigned int g_ncs_fe44;
extern unsigned int *g_ncs_fe40;
extern void RSA_free(unsigned int *rsa);

/* 0x0000113C: register development auth root table pointer. */
void init_auth_tables(void)
{
    auth_set_dev_tables((void *)0x0001FC70u, 0);
}

/* 0x000012A4: SHA-256 ioctl 1006 — feed hardware block if buffer non-NULL. */
void crypt_sha_cmd_1006(unsigned int *req)
{
    void *p = (void *)req[4];
    if (p)
        sha256_hw_process_block(p);
}

/* 0x00001208: SHA-256 ioctl 1007 — read hardware digest if buffer non-NULL. */
void crypt_sha_cmd_1007(unsigned int *req)
{
    void *p = (void *)req[4];
    if (p)
        sha256_hw_read_digest(p);
}

/* 0x000012B4: hardware SHA-256 driver ioctl dispatch (1, 7, 100, 101, 1006, 1007). */
void crypt_sha_drv_ioctl(void *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    (void)drv;
    req[2] = 0u;
    switch (cmd) {
    case 1:
    case 7:
    case 100:
    case 101:
        return;
    case 1006:
        crypt_sha_cmd_1006(req);
        return;
    case 1007:
        crypt_sha_cmd_1007(req);
        return;
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

/* 0x000016C4: read eFuse chip ID (hi/lo) and revision bits from 0x90140808..80C. */
void efuse_read_id(unsigned int *out_hi, unsigned int *out_lo, unsigned char *out_rev)
{
    volatile unsigned int *base = (volatile unsigned int *)0x90140000u;
    unsigned int hi = base[0x808 / 4];
    unsigned int lo = base[0x80C / 4];
    *out_hi = hi;
    *out_lo = lo & 0x000FFFFFu;
    *out_rev = (unsigned char)((lo >> 20) & 0x1Fu);
}

/* 0x000016F4: eFuse driver ioctl dispatch (1, 7, 100, 101, 1000). */
void efuse_drv_ioctl(void *drv, unsigned int *req)
{
    int cmd = (int)req[0];
    (void)drv;
    req[2] = 0u;
    switch (cmd) {
    case 1:
    case 7:
    case 100:
    case 101:
        return;
    case 1000: {
        unsigned int *p = (unsigned int *)req[4];
        efuse_read_id(p + 1, p, (unsigned char *)(p + 2));
        return;
    }
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

/* 0x000030E0: register TLV lookup callbacks (prod when sel==0, dev otherwise). */
void boot_set_tlv_cbs(int sel, void *cb1, void *cb2)
{
    if (sel == 0) {
        g_tlv_cbs[0] = cb1;
        g_tlv_cbs[1] = cb2;
    } else {
        g_tlv_cbs[2] = cb1;
        g_tlv_cbs[3] = cb2;
    }
}

/* 0x00003A30: find TLV tag 0x340 in buffer. */
const unsigned char *tlv_find_340(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x340u);
}

/* 0x00003A38 */
const unsigned char *tlv_find_290(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x290u);
}

/* 0x00003A18 */
void init_tlv_cbs(void)
{
    boot_set_tlv_cbs(0, (void *)tlv_find_290, (void *)tlv_find_340);
}

/* 0x0000382C */
void mf_data_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int *priv;
    unsigned int *ctx;
    int cmd;
    unsigned int *hdr;

    req[2] = (unsigned int)-15;
    priv = (unsigned int *)drv[7];
    ctx = (unsigned int *)priv[19];
    if (!ctx)
        return;
    cmd = (int)req[0];
    req[2] = 0u;
    hdr = (unsigned int *)ctx[0];
    switch (cmd) {
    case 1: {
        priv[27] = (unsigned int)"mf-data{default}";
        if (stub_zero_df6c() == 0) {
            g_tlv_cbs[4] = g_tlv_cbs[0];
            g_tlv_cbs[5] = g_tlv_cbs[1];
        } else {
            g_tlv_cbs[4] = g_tlv_cbs[2];
            g_tlv_cbs[5] = g_tlv_cbs[3];
        }
        boot_desc_copy(ctx);
        boot_load_mf_data(priv, (unsigned int)ctx);
        return;
    }
    case 7: {
        g_tlv_cbs[4] = 0;
        g_tlv_cbs[5] = 0;
        ((unsigned char *)ctx)[8] = 0u;
        return;
    }
    case 100:
    case 101:
        return;
    case 1001:
        boot_desc_copy(ctx);
        return;
    case 1002:
        req[3] = *(unsigned short *)hdr;
        return;
    case 1003:
        req[3] = ((unsigned short *)hdr)[1];
        return;
    case 1004:
        req[3] = hdr[7] >> 3;
        return;
    case 1005:
        req[2] = (unsigned int)boot_read_image_payload(ctx, (void *)req[4]);
        return;
    case 1006:
        memcpy((void *)req[4], hdr + 1, 8u);
        return;
    case 1018:
        req[3] = ((unsigned char *)ctx)[8];
        return;
    case 1019:
        return;
    case 1020:
        req[3] = hdr[4];
        return;
    case 1021:
        req[3] = hdr[5];
        return;
    case 1022:
        req[2] = (unsigned int)-106;
        if (hdr[5] != 0u)
            req[2] = (unsigned int)boot_read_drv24_image(ctx, (void *)req[4]);
        return;
    case 1017:
        memcpy((void *)req[4], hdr + 9, 16u);
        return;
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

/* 0x00008CDC */
unsigned int uart_read_fifo_cb(unsigned int **ctx, unsigned char *dst, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            dst[i++] = *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100);
            len--;
        }
    } else {
        *(unsigned int *)dst = *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100);
        len -= 4u;
    }
    return len;
}

/* 0x00008D24 */
unsigned int uart_write_fifo_cb(unsigned int **ctx, const unsigned char *src, unsigned int len)
{
    unsigned int i = 0;
    if (len <= 3u) {
        while (len != 0u) {
            unsigned char b = src[i];
            len--;
            i++;
            *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100) = b;
        }
    } else {
        *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100) = *(const unsigned int *)src;
        len -= 4u;
    }
    return len;
}

/* 0x00008D70 */
int uart_set_regs_cb(volatile unsigned int * volatile *ctx, unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    ctx[0][0] = a;
    ctx[0][1] = b;
    ctx[0][2] = c;
    ctx[0][3] = d;
    return 0;
}

/* 0x000093A8 */
void timer_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int *priv;
    int cmd;

    if (!drv || !req)
        return;
    priv = (unsigned int *)drv[7];
    if (!priv)
        return;
    cmd = (int)req[0];
    req[2] = 0u;
    switch (cmd) {
    case 1:
        priv[5] = req[7];
        priv[6] = req[4];
        return;
    case 6:
    case 7:
    case 100:
    case 101:
        return;
    case 1001: {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        *p = (unsigned short)timer2_read_inv16();
        return;
    }
    case 1002: {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        delay_ms(*p);
        return;
    }
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

/* 0x00009688 */
struct MemPoolBase {
    unsigned char pad[0x20AC];
    void *ptr;
};

/* 0x00009688 */
void init_mem_pools(void)
{
    struct MemPoolBase *b = (struct MemPoolBase *)&g_nu_tick_start;
    int r = sys_create_mem_pools(b->ptr);
    if (r != 0)
        fatal_error_handler(r);
}

/* 0x000117B4 */
int thunk_is_model_cx2(void)
{
    return is_model_cx2();
}

/* 0x000117C0 */
int return_one(void)
{
    return 1;
}

/* 0x00017DE4 */
int rsa_verify_raw(unsigned int err_init, const unsigned char *msg, int msg_len,
                         const unsigned char *sig, int sig_len,
                         const unsigned char *key_data, unsigned short key_len)
{
    unsigned char *buf = 0;
    unsigned int *rsa = 0;
    int rc;

    g_ncs_fe44 = err_init;
    d2i_RSAPublicKey(&rsa, &key_data, (int)key_len);
    if (!rsa || sig_len != RSA_size(rsa)) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    if (DMC_Allocate_Memory(g_ncs_fe40, (unsigned int *)&buf, (unsigned int)sig_len, 0u) != 0) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    {
        int dec_len = RSA_public_decrypt((unsigned int)sig_len, (unsigned int)sig, (unsigned int)buf, rsa, 1u);
        if (dec_len <= 0) {
            rc = (int)0xFFFFEB79u;
            goto cleanup;
        }
        if (dec_len != msg_len || memcmp(msg, buf, (unsigned int)dec_len) != 0) {
            rc = (int)0xFFFFEB77u;
            goto cleanup;
        }
        rc = 0;
    }
cleanup:
    if (buf) {
        if (DMC_Deallocate_Memory(buf) != 0)
            g_ncs_fe44 = 2u;
    }
    if (rsa)
        RSA_free(rsa);
    return rc;
}

/* 0x0001A8E0 */
int RSA_eay_init(unsigned int *obj)
{
    obj[12] |= 6u;
    return 1;
}

/* 0x000117B8 */
int thunk_is_model_101(void)
{
    return is_model_101();
}

/* 0x000117BC */
int thunk_is_model_10(void)
{
    return is_model_10();
}

/* 0x000117C8 */
int return_zero(void)
{
    return 0;
}

struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
};
extern struct MiscIdCache g_misc_id;
extern void misc_cache_chip_id(void);

/* 0x00011784: chip ID is 0x10 and its tag byte is zero. */
int is_model_10_tag0(void)
{
    misc_cache_chip_id();
    if (g_misc_id.id != 0x10u)
        return 0;
    return g_misc_id.tag == 0;
}
