/* CFLAGS: -Os -fstack-protector */
/* Boot image header parsing, signed block verify, and MF loader (0x00003100..0x00003768). */

#include "libc.h"
#include "tlv.h"
#include "drv.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern unsigned char g_nu_9544[];
extern unsigned char *(*g_tlv_cbs[6])(unsigned int data, unsigned int len);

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

#define BSWAP32(v) (((v) >> 24) | (((v) & 0x00FF0000u) >> 8) | (((v) & 0x0000FF00u) << 8) | ((v) << 24))

/* Copy a big-endian value of at most sizeof(dst) bytes and swap it in place. */
#define READ_BE16_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 2u ? 2u : (len));             (dst) = ((dst) >> 8) | ((dst) << 8);                     } while (0)
#define READ_BE32_TRUNC(dst, src, len)                           do {                                                             memcpy(&(dst), (src), (len) >= 4u ? 4u : (len));             (dst) = BSWAP32(dst);                                    } while (0)

void boot_desc_copy(struct MfDesc *desc);
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io);
int boot_read_image_payload(const struct MfDesc *desc, unsigned char *dst);
void boot_load_mf_data(unsigned int *ctx, struct MfDesc *desc);

/* 0x00003100: copy the default 52-byte info block and set state byte to 2. */
void boot_desc_copy(struct MfDesc *desc)
{
    memcpy(desc->info, desc->defaults, sizeof(struct MfInfo));
    desc->state = 2u;
}

/* 0x000032B0: verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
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

/* 0x00003124: read image payload via 0x11EF0 with word-bswap or plain memcpy. */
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

/* 0x00003768: load, validate, and process mf-data partition. */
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

/* 0x00003430: fill desc->info from the TLV entries nested in an mf-data block. */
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
