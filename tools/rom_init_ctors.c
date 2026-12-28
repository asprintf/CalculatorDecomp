/* Static init_array constructors & driver callbacks missed by IDA's funcs.txt.
 * Compiled by tools/link_rom.py so run_init_array() and drv_init_all() relocate cleanly.
 */
#include "fatal_err.h"
#include "rom_misc.h"
#include "tlv.h"

extern void auth_set_dev_tables(void *root, void *entries);
extern unsigned int g_nu_tick_start;
extern int is_model_cx2(void);
extern void sha256_hw_process_block(const void *block);
extern void sha256_hw_read_digest(void *dst);
extern int drv17_get_info_3e8(unsigned int *a, unsigned int *b, unsigned int *c);
extern void delay_ms(unsigned int ms);
extern int stub_zero_df6c(void);
extern void desc_copy_3100(void *ctx);
extern void boot_load_mf_data(unsigned int *drv_priv, unsigned int ctx);
extern int boot_read_image_payload(void *ctx, void *dst);
extern int boot_read_drv24_image(void *ctx, void *dst);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int n);

static void boot_set_tlv_cbs_30e0(int sel, void *cb1, void *cb2)
{
    void **tbl = (void **)0xA402A5CCu;
    if (sel == 0) {
        tbl[0] = cb1;
        tbl[1] = cb2;
    } else {
        tbl[2] = cb1;
        tbl[3] = cb2;
    }
}

static const unsigned char *tlv_find_290_3a38(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x290u);
}

static const unsigned char *tlv_find_340_3a30(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x340u);
}

void init_auth_tables_113c(void)
{
    auth_set_dev_tables((void *)0x0001FC70u, 0);
}

void init_mem_pools_9688(void)
{
    int r = sys_create_mem_pools(*(void **)((unsigned int)&g_nu_tick_start + 0x20ACu));
    if (r != 0)
        fatal_error_handler(r);
}

void init_tlv_cbs_3a18(void)
{
    boot_set_tlv_cbs_30e0(0, (void *)tlv_find_290_3a38, (void *)tlv_find_340_3a30);
}

int stub_one_117c0(void)
{
    return 1;
}

int thunk_is_model_cx2_117b4(void)
{
    return is_model_cx2();
}

unsigned int uart_read_fifo_8cdc(unsigned int **ctx, unsigned char *dst, unsigned int len)
{
    unsigned int i = 0;
    if (len > 3u) {
        *(unsigned int *)dst = *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100);
        return len - 4u;
    }
    while (len != 0u) {
        dst[i++] = *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100);
        len--;
    }
    return len;
}

unsigned int uart_write_fifo_8d24(unsigned int **ctx, const unsigned char *src, unsigned int len)
{
    unsigned int i = 0;
    if (len > 3u) {
        *(volatile unsigned int *)((unsigned char *)ctx[0] + 0x100) = *(const unsigned int *)src;
        return len - 4u;
    }
    while (len != 0u) {
        *(volatile unsigned char *)((unsigned char *)ctx[0] + 0x100) = src[i++];
        len--;
    }
    return len;
}

int uart_set_regs_8d70(unsigned int **ctx, unsigned int a, unsigned int b, unsigned int c, unsigned int d)
{
    volatile unsigned int *r = (volatile unsigned int *)ctx[0];
    r[0] = a;
    r[1] = b;
    r[2] = c;
    r[3] = d;
    return 0;
}

void crypt_sha_drv_ioctl_12b4(void *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    (void)drv;
    req[2] = 0u;
    if (cmd == 1u || cmd == 7u || cmd == 100u || cmd == 101u)
        return;
    if (cmd == 1006u) {
        if (req[4])
            sha256_hw_process_block((const void *)req[4]);
        return;
    }
    if (cmd == 1007u) {
        if (req[4])
            sha256_hw_read_digest((void *)req[4]);
        return;
    }
    req[2] = (unsigned int)-6;
}

void efuse_drv_ioctl_16f4(void *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    (void)drv;
    req[2] = 0u;
    if (cmd == 1u || cmd == 7u || cmd == 100u || cmd == 101u)
        return;
    if (cmd == 1000u) {
        unsigned int *p = (unsigned int *)req[4];
        unsigned int ef0 = *(volatile unsigned int *)0x90140808u;
        unsigned int ef1 = *(volatile unsigned int *)0x9014080Cu;
        p[1] = ef0;
        p[0] = ef1 & 0x000FFFFFu;
        ((unsigned char *)p)[8] = (unsigned char)((ef1 >> 20) & 0x1Fu);
        return;
    }
    req[2] = (unsigned int)-6;
}

void timer_drv_ioctl_93a8(unsigned int *drv, unsigned int *req)
{
    unsigned int *ctx;
    unsigned int cmd;

    if (!drv || !req)
        return;
    ctx = (unsigned int *)drv[7];
    if (!ctx)
        return;
    cmd = req[0];
    req[2] = 0u;
    if (cmd == 100u || cmd == 101u || cmd == 6u || cmd == 7u)
        return;
    if (cmd == 1u) {
        ctx[5] = req[7];
        ctx[6] = req[4];
        return;
    }
    if (cmd == 1001u) {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        *p = timer2_read_inv16();
        return;
    }
    if (cmd == 1002u) {
        unsigned short *p = (unsigned short *)req[9];
        if (!p) {
            req[2] = (unsigned int)-1;
            return;
        }
        delay_ms(*p);
        return;
    }
    req[2] = (unsigned int)-6;
}

void mf_data_drv_ioctl_382c(unsigned int *drv, unsigned int *req)
{
    unsigned int *priv = (unsigned int *)drv[7];
    unsigned int *ctx = (unsigned int *)priv[19];
    unsigned int cmd;
    unsigned int *hdr;

    req[2] = (unsigned int)-15;
    if (!ctx)
        return;
    cmd = req[0];
    req[2] = 0u;
    hdr = (unsigned int *)ctx[0];
    switch (cmd) {
    case 1u: {
        unsigned int *tbl = (unsigned int *)0xA402A5CCu;
        priv[27] = 0x00020416u;
        if (stub_zero_df6c() == 0) {
            tbl[4] = tbl[0];
            tbl[5] = tbl[1];
        } else {
            tbl[4] = tbl[2];
            tbl[5] = tbl[3];
        }
        desc_copy_3100(ctx);
        boot_load_mf_data(priv, (unsigned int)ctx);
        return;
    }
    case 7u: {
        unsigned int *tbl = (unsigned int *)0xA402A5CCu;
        tbl[4] = 0u;
        tbl[5] = 0u;
        ((unsigned char *)ctx)[8] = 0u;
        return;
    }
    case 100u:
    case 101u:
        return;
    case 1001u:
        desc_copy_3100(ctx);
        return;
    case 1002u:
        req[3] = *(unsigned short *)hdr;
        return;
    case 1003u:
        req[3] = ((unsigned short *)hdr)[1];
        return;
    case 1004u:
        req[3] = hdr[7] >> 3;
        return;
    case 1005u:
        req[2] = (unsigned int)boot_read_image_payload(ctx, (void *)req[4]);
        return;
    case 1006u:
        memcpy_thunk((void *)req[4], hdr + 1, 8u);
        return;
    case 1018u:
        req[3] = ((unsigned char *)ctx)[8];
        return;
    case 1019u:
        memcpy_thunk((void *)req[4], hdr + 9, 16u);
        return;
    case 1020u:
        req[3] = hdr[4];
        return;
    case 1021u:
        req[3] = hdr[5];
        return;
    case 1022u:
        req[2] = (unsigned int)-106;
        if (hdr[5] != 0u)
            req[2] = (unsigned int)boot_read_drv24_image(ctx, (void *)req[4]);
        return;
    default:
        req[2] = (unsigned int)-6;
        return;
    }
}

extern unsigned int g_ncs_fe44;
extern void *g_ncs_fe40;
extern void *rsa_d2i_pub_key(void **out, const unsigned char **in, int len);
extern int rsa_size(const void *rsa);
extern int rsa_pub_decrypt_vt(int flen, const unsigned char *from, unsigned char *to, void *rsa, int padding);
extern void rsa_free(void *rsa);
extern int DMC_Allocate_Memory(void *pool, void **out, unsigned int size, unsigned int suspend);
extern int DMC_Deallocate_Memory(void *ptr);
extern int memcmp(const void *a, const void *b, unsigned int n);

int rsa_verify_raw_17de4(unsigned int err_init, const unsigned char *msg, int msg_len,
                         const unsigned char *sig, int sig_len,
                         const unsigned char *key_data, unsigned short key_len)
{
    void *rsa = 0;
    unsigned char *buf = 0;
    const unsigned char *p = key_data;
    int rc;

    g_ncs_fe44 = err_init;
    rsa_d2i_pub_key(&rsa, &p, (int)key_len);
    if (!rsa || sig_len != rsa_size(rsa)) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    if (DMC_Allocate_Memory(g_ncs_fe40, (void **)&buf, (unsigned int)sig_len, 0u) != 0) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    {
        int dec_len = rsa_pub_decrypt_vt(sig_len, sig, buf, rsa, 1);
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
        rsa_free(rsa);
    return rc;
}

int rsa_eay_init_1a8e0(unsigned int *obj)
{
    obj[12] |= 6u;
    return 1;
}
