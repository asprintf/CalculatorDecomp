/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* mf-data driver (23): manufacturing data, boot image headers and signed block checks. */

#include "drv.h"
#include "rom_misc.h"
#include "libc.h"
#include "tlv.h"
#include "nucleus/nucleus.h"

#define BSWAP32(v) (((v) >> 24) | (((v) & 0x00FF0000u) >> 8) | (((v) & 0x0000FF00u) << 8) | ((v) << 24))

/* Copy a big-endian value of at most sizeof(dst) bytes and swap it in place. */
#define READ_BE16_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 2u ? 2u : (len));             (dst) = ((dst) >> 8) | ((dst) << 8);                     } while (0)
#define READ_BE32_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 4u ? 4u : (len));             (dst) = BSWAP32(dst);                                    } while (0)

/* Fields parsed from the "mf-data" TLV block. */
struct MfInfo {
    unsigned short val_5100;    /* +0x00 */
    unsigned short val_5200;    /* +0x02 */
    unsigned char str_5300[8];  /* +0x04, NUL-terminated */
    unsigned int val_5400;      /* +0x0C */
    unsigned int val_5600;      /* +0x10 */
    unsigned int len_5900;      /* +0x14 */
    unsigned int off_5900;      /* +0x18, relative to the start of the block */
    unsigned int image_len;     /* +0x1C, tag 0x5500 */
    unsigned int image_off;     /* +0x20, tag 0x5500 */
    unsigned int val_5710;      /* +0x24 */
    unsigned int val_5720;      /* +0x28 */
    unsigned int val_5700;      /* +0x2C */
    unsigned int val_5730;      /* +0x30 */
};

struct MfDesc {
    struct MfInfo *info;
    const struct MfInfo *defaults;
    unsigned char state;        /* 2 = defaults copied, 3 = parsed from flash */
};

extern unsigned char *(*g_tlv_cbs[6])(unsigned int data, unsigned int len);
extern int stub_zero_df6c(void);
void boot_desc_copy(struct MfDesc *desc);
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io);
int boot_read_image_payload(const struct MfDesc *desc, unsigned char *dst);
void boot_load_mf_data(unsigned int *ctx, struct MfDesc *desc);

const unsigned char *tlv_find_290(const unsigned char *buf, unsigned int bound);
const unsigned char *tlv_find_340(const unsigned char *buf, unsigned int bound);

void *drv_get_handle_23(void)
{
    if (!g_drv_h_23)
        g_drv_h_23 = drv_open(23, -1);
    return g_drv_h_23;
}

int drv_ioctl_23(struct DrvReq *req)
{
    void *h = drv_get_handle_23();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

int drv23_cmd_3fe(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3FEu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

unsigned int drv23_get_u32_3fd(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

unsigned int drv23_get_u32_3fc(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

int drv23_cmd_3fb(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    req.flags = 0;
    return drv_ioctl_23(&req);
}

unsigned char drv23_get_u8_3fa(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned char)req.arg0 : 0u;
}

unsigned short drv23_get_u16_3f4(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

int drv23_cmd_3f9(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3F9u;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

int drv23_cmd_3ee(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EEu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

int drv23_cmd_3ed(void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3EDu;
    req.flags = 0;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_23(&req);
}

unsigned int drv23_get_u32_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

unsigned short drv23_get_u16_3eb(void)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

unsigned short drv23_get_u16_3ea(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

/* register TLV lookup callbacks (prod when sel==0, dev otherwise). */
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

/* copy the default 52-byte info block and set state byte to 2. */
void boot_desc_copy(struct MfDesc *desc)
{
    memcpy(desc->info, desc->defaults, sizeof(struct MfInfo));
    desc->state = 2u;
}

/* read image payload via nand_read_skip_bad with word-bswap or plain memcpy. */
int boot_read_image_payload(const struct MfDesc *desc, unsigned char *dst)
{
    const struct MfInfo *def = desc->defaults;
    const struct MfInfo *info = desc->info;

    if (info->image_off != def->image_off && desc->state == 3u) {
        unsigned int len = info->image_len;
        unsigned int base = drv24_get_u32_3e9(0u);
        if ((unsigned char)nand_read_skip_bad(dst, len, base + info->image_off, 0u, 0u, 0) != 0u) {
            unsigned int aligned = len & 0x3FFFCu;
            unsigned int i;
            for (i = 0u; i != aligned; i += 4u) {
                unsigned int v = *(unsigned int *)(dst + i);
                *(unsigned int *)(dst + i) = BSWAP32(v);
            }
        } else {
            memcpy(dst, (const void *)def->image_off, def->image_len);
            return -104;
        }
    } else {
        memcpy(dst, (const void *)def->image_off, def->image_len);
    }
    return 0;
}

/* wrapper calling nand_read_skip_bad with drv24 offset + base. */
int boot_read_drv24_image(unsigned int *ctx, unsigned int arg)
{
    unsigned int *sub = (unsigned int *)ctx[0];
    unsigned int base = sub[5];
    unsigned int off = drv24_get_u32_3e9(0u) + sub[6];
    int ok = nand_read_skip_bad((unsigned char *)arg, (int)base, off, 0u, 0u, 0);

    return (ok & 0xFF) ? 0 : -104;
}

/* simple one-shot SHA-256 hash with canary check. */
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len)
{
    struct Sha256Ctx ctx;

    sha256_reset(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, out, out_len);
}

/* verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io)
{
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len(buf) + tlv_read_len(buf) + 2u;
        if (total <= *len_io) {
            sha256_hash(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_tlv_cbs[4]((unsigned int)buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_tlv_cbs[5]((unsigned int)buf, *len_io);
                    if (cert) {
                        unsigned int cert_rem = *len_io + (unsigned int)(buf - cert);
                        if (tlv_verify_cert_header(832, cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr(sig_tlv);
                            if (sig && tlv_read_len(sig_tlv) == 256u) {
                                unsigned short key_len;
                                const unsigned char *key = tlv_find_subtag_2a0(cert, cert_rem, &key_len);
                                if (key && (unsigned char)crypto_verify_sig_sizes((unsigned int)hash, (unsigned short)hash_len,
                                                                       (unsigned int)sig, 256u, (unsigned int)key, key_len) == 0u) {
                                    memset(buf + total, 0xFF, *len_io - total);
                                    *len_io = total;
                                    ok = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return ok;
}

/* fill desc->info from the TLV entries nested in an mf-data block. */
void tlv_parse_fw_header(const unsigned char *buf, unsigned int len, struct MfDesc *desc)
{
    struct MfInfo *info = desc->info;
    const unsigned char *p = tlv_next_entry(buf, len);

    while (p != 0) {
        unsigned int tag = read_be16_mask(p);
        unsigned int vlen = tlv_read_len(p);
        const unsigned char *val = asn1_skip_hdr((unsigned char *)p);

        switch (tag) {
        case 0x5100u:
            READ_BE16_TRUNC(info->val_5100, val, vlen);
            break;
        case 0x5200u:
            READ_BE16_TRUNC(info->val_5200, val, vlen);
            break;
        case 0x5300u:
            memset(info->str_5300, 0, 8u);
            memcpy(info->str_5300, val, vlen >= 7u ? 7u : vlen);
            break;
        case 0x5400u:
            READ_BE32_TRUNC(info->val_5400, val, vlen);
            break;
        case 0x5500u:
            info->image_len = vlen;
            info->image_off = val - buf;
            break;
        case 0x5600u: {
            unsigned int v;

            memcpy(&v, val, 4u);
            info->val_5600 = BSWAP32(v);
            break;
        }
        case 0x5900u:
            info->len_5900 = vlen;
            info->off_5900 = val - buf;
            break;
        case 0x5700u:
            READ_BE32_TRUNC(info->val_5700, val, vlen);
            break;
        case 0x5710u:
            READ_BE32_TRUNC(info->val_5710, val, vlen);
            break;
        case 0x5720u:
            READ_BE32_TRUNC(info->val_5720, val, vlen);
            break;
        case 0x5730u:
            READ_BE32_TRUNC(info->val_5730, val, vlen);
            break;
        default:
            break;
        }
        p = tlv_next_entry(p, (unsigned int)(buf - p) + len);
    }
    desc->state = 3u;
}

/* load, validate, and process mf-data partition. */
void boot_load_mf_data(unsigned int *ctx, struct MfDesc *desc)
{
    void *buf = 0;
    unsigned int len = drv24_get_u32_3eb(0u);
    int st;

    st = DMC_Allocate_Memory(ctx[5], &buf, len, 0u);
    if (st == 0) {
        st = (unsigned char)nand_read_skip_bad(buf, len, drv24_get_u32_3e9(0u), 0u, 0u, 0);
        if (st != 0) {
            st = boot_verify_signed_block(buf, &len);
            if (st != 0) {
                ctx[27] = (unsigned int)"mf-data{validated}";
                tlv_parse_fw_header(buf, len, desc);
            } else {
                memset(buf, st, len);
            }
        } else {
            memset(buf, st, len);
        }
    }
    if (buf)
        DMC_Deallocate_Memory(buf);
}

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
        boot_load_mf_data(priv, ctx);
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

void init_tlv_cbs(void)
{
    boot_set_tlv_cbs(0, (void *)tlv_find_290, (void *)tlv_find_340);
}

/* find TLV tag 0x340 in buffer. */
const unsigned char *tlv_find_340(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x340u);
}

const unsigned char *tlv_find_290(const unsigned char *buf, unsigned int bound)
{
    return tlv_find_tag(buf, bound, 0x290u);
}
