/* CFLAGS: -Os -fstack-protector */
/* Boot image header parsing, signed block verify, and MF loader (0x00003100..0x00003768). */

#include "libc.h"
#include "tlv.h"
#include "drv.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern unsigned char g_nu_9544[];
extern unsigned char *(*g_tlv_cbs_a5cc[6])(unsigned int data, unsigned int len);
#define READ_BE32_TRUNC(src, len, dst)                                      \
    do {                                                                    \
        unsigned int _v;                                                    \
        unsigned int _n = ((len) >= 4u) ? 4u : (len);                       \
        memcpy_thunk((dst), (const void *)(src), _n);                       \
        _v = *(unsigned int *)(dst);                                        \
        _v = (_v >> 24) | ((_v & 0x00FF0000u) >> 8) |                       \
             ((_v & 0x0000FF00u) << 8) | (_v << 24);                        \
        *(unsigned int *)(dst) = _v;                                        \
    } while (0)

void desc_copy_3100(void **d);
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io);
int boot_read_image_payload(const unsigned int *desc, unsigned char *dst);
void boot_load_mf_data(unsigned int *ctx, unsigned int out);
void tlv_parse_fw_header(void *buf_p, unsigned int len, unsigned int arg);

/* 0x00003100: copy 52-byte descriptor and set state byte to 2. */
void desc_copy_3100(void **d)
{
    memcpy_thunk(d[0], d[1], 52u);
    ((unsigned char *)d)[8] = 2u;
}

/* 0x000032B0: verify SHA-256 + RSA signature of a 0x5000-tagged block and wipe tail. */
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io)
{
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask_100d8(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len_1007c(buf) + tlv_read_len(buf) + 2u;
        if (total <= *len_io) {
            sha256_hash(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_tlv_cbs_a5cc[4]((unsigned int)buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_tlv_cbs_a5cc[5]((unsigned int)buf, *len_io);
                    if (cert) {
                        unsigned int cert_rem = *len_io + (unsigned int)(buf - cert);
                        if (tlv_verify_cert_header(832, cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr_100c0(sig_tlv);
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
int boot_read_image_payload(const unsigned int *desc, unsigned char *dst)
{
    const unsigned int *dst_ent = (const unsigned int *)desc[1];
    const unsigned int *src_ent = (const unsigned int *)desc[0];

    if (src_ent[8] != dst_ent[8] && ((const unsigned char *)desc)[8] == 3u) {
        unsigned int len = src_ent[7];
        unsigned int base = drv24_get_u32_3e9(0u);
        if ((unsigned char)nand_read_skip_bad(dst, len, base + src_ent[8], 0u, 0u, 0) != 0u) {
            unsigned int aligned = len & 0x3FFFCu;
            unsigned int i;
            for (i = 0u; i != aligned; i += 4u) {
                unsigned int v = *(unsigned int *)(dst + i);
                *(unsigned int *)(dst + i) =
                    (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
            }
        } else {
            memcpy_thunk(dst, (const void *)dst_ent[8], dst_ent[7]);
            return -104;
        }
    } else {
        memcpy_thunk(dst, (const void *)dst_ent[8], dst_ent[7]);
    }
    return 0;
}

/* 0x00003768: load, validate, and process mf-data partition. */
void boot_load_mf_data(unsigned int *ctx, unsigned int out)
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
                tlv_parse_fw_header(buf, len, out);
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

void tlv_parse_fw_header(void *buf_p, unsigned int len, unsigned int arg)
{
    unsigned int buf = (unsigned int)buf_p;
    unsigned int *out = (unsigned int *)arg;
    unsigned char *info = (unsigned char *)out[0];
    unsigned int p = tlv_next_entry(buf, len);

    while (p != 0u) {
        unsigned int tag = read_be16_mask_100d8(p);
        unsigned int flen = tlv_read_len(p);
        unsigned int val = asn1_skip_hdr_100c0(p);

        switch (tag) {
        case 0x5100u: {
            unsigned short v;

            memcpy_thunk(info, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)info;
            *(unsigned short *)info = (unsigned short)((v >> 8) | (v << 8));
            break;
        }
        case 0x5200u: {
            unsigned short v;

            memcpy_thunk(info + 2, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)(info + 2);
            *(unsigned short *)(info + 2) = (unsigned short)((v >> 8) | (v << 8));
            break;
        }
        case 0x5300u:
            memset(info + 4, 0, 8u);
            memcpy_thunk(info + 4, (const void *)val, (flen >= 7u) ? 7u : flen);
            break;
        case 0x5400u:
            READ_BE32_TRUNC(val, flen, info + 12);
            break;
        case 0x5500u:
            *(unsigned int *)(info + 28) = flen;
            *(unsigned int *)(info + 32) = val - buf;
            break;
        case 0x5600u: {
            unsigned int tmp;
            unsigned int v;

            memcpy_thunk(&tmp, (const void *)val, 4u);
            v = tmp;
            *(unsigned int *)(info + 16) = (v >> 24) | ((v & 0x00FF0000u) >> 8) |
                                           ((v & 0x0000FF00u) << 8) | (v << 24);
            break;
        }
        case 0x5700u:
            READ_BE32_TRUNC(val, flen, info + 44);
            break;
        case 0x5710u:
            READ_BE32_TRUNC(val, flen, info + 36);
            break;
        case 0x5720u:
            READ_BE32_TRUNC(val, flen, info + 40);
            break;
        case 0x5730u:
            READ_BE32_TRUNC(val, flen, info + 48);
            break;
        case 0x5900u:
            *(unsigned int *)(info + 20) = flen;
            *(unsigned int *)(info + 24) = val - buf;
            break;
        default:
            break;
        }
        p = tlv_next_entry(p, buf + len - p);
    }
    ((unsigned char *)out)[8] = 3u;
}

