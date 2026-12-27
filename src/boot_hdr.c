/* CFLAGS: -Os -fno-strict-aliasing */
/* Boot image header parsing, signed block verify, and MF loader (0x00003100..0x00003768). */

#include "libc.h"

extern volatile unsigned int __stack_chk_guard;
extern unsigned char g_nu_9544[];
extern unsigned int g_drv_h_23;
extern void __stack_chk_fail(void) __attribute__((noreturn));
extern void console_printf(const char *fmt, ...);
extern int drv24_get_u32_3e9(unsigned int idx);
extern int drv24_get_u32_3eb(unsigned int idx);
extern int nand_read_skip_bad(void *dst, int len, unsigned int src, unsigned int p0, unsigned int p1, void *cb);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int Dyn_Deallocate(void *block);
extern int irq_table_get_handler(unsigned int idx, unsigned int def);
extern int sha256_hash(const void *data, unsigned int len, void *out, unsigned int *out_len);
extern unsigned char *(*g_cb_a5dc)(unsigned int data, unsigned int len);
extern unsigned char *(*g_cb_a5e0)(unsigned int data, unsigned int len);
extern unsigned int read_be16_mask_100d8(const void *p);
extern unsigned int asn1_hdr_len_1007c(const unsigned char *p);
extern unsigned int tlv_read_len(const unsigned char *p);
extern int tlv_verify_cert_header(int expected_tag, unsigned int data, unsigned int len);
extern unsigned char *asn1_skip_hdr_100c0(unsigned char *p);
extern const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len);
extern int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned short a5);
extern const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound);
static unsigned int read_be32_trunc(unsigned int src, unsigned int len, void *dst)
{
    unsigned char *b;
    unsigned int v;
    unsigned int n = (len >= 4u) ? 4u : len;

    memcpy_thunk(dst, (const void *)src, n);
    b = (unsigned char *)dst;
    v = ((unsigned int)b[0] << 24) | ((unsigned int)b[1] << 16) |
        ((unsigned int)b[2] << 8) | (unsigned int)b[3];
    *(unsigned int *)dst = v;
    return v;
}
extern int tlv_parse_header_desc(unsigned int data, unsigned int len, unsigned int *out);
extern int tlv_verify_signed_image(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e);
extern int tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int tag);
extern int tlv_read_uint(int r, unsigned int *out);
extern int drv23_get_u32_3fc(void);
extern int drv23_get_u32_3fd(void);
extern int auth_is_dev_mode(void);
extern void *auth_get_root_table(void);
extern unsigned int drv_get_u8_13(void);
extern int vtable89c4_call_fn1(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e, unsigned int f);
extern int boot_read_drv24_image(void *dst, unsigned int len, unsigned int src, unsigned int p0, unsigned int p1, void *cb);

void desc_copy_3100(void **d);
int boot_verify_signed_block(unsigned char *buf, unsigned int *len_io);
int boot_read_image_payload(const unsigned int *desc, unsigned char *dst);
void boot_load_mf_data(unsigned int *ctx);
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
    volatile unsigned int guard = __stack_chk_guard;
    unsigned int hash_len = 32u;
    unsigned char hash[32];
    int ok = 0;

    if (read_be16_mask_100d8(buf) == 0x5000u && buf != 0) {
        unsigned int total = asn1_hdr_len_1007c(buf) + tlv_read_len(buf) + 2u;
        if (total <= *len_io) {
            sha256_hash(buf, total, hash, &hash_len);
            {
                unsigned char *sig_tlv = g_cb_a5dc((unsigned int)buf, *len_io);
                if (sig_tlv) {
                    unsigned char *cert = g_cb_a5e0((unsigned int)buf, *len_io);
                    if (cert) {
                        unsigned int rem = *len_io;
                        unsigned int cert_rem = (unsigned int)buf - (unsigned int)cert + rem;
                        if (tlv_verify_cert_header(832, (unsigned int)cert, cert_rem) != 0) {
                            unsigned char *sig = asn1_skip_hdr_100c0(sig_tlv);
                            if (sig && tlv_read_len(sig_tlv) == 256u) {
                                unsigned short key_len = 0u;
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
    if (guard != __stack_chk_guard)
        __stack_chk_fail();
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
void boot_load_mf_data(unsigned int *ctx)
{
    unsigned int len = drv24_get_u32_3eb(0u);
    void *buf = 0;

    if (Dyn_Allocate(
            ctx[5], &buf, len, 0u) == 0) {
        unsigned int base = drv24_get_u32_3e9(0u);
        if ((unsigned char)nand_read_skip_bad(buf, len, base, 0u, 0u, 0) != 0u
            && boot_verify_signed_block(buf, &len) != 0) {
            ctx[27] = (unsigned int)"mf-data{validated}";
            tlv_parse_fw_header(buf, len, 0u);
        } else {
            memset(buf, 0, len);
        }
    }
    if (buf)
        Dyn_Deallocate((void *)(buf));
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

        if (tag == 0x5600u) {
            unsigned char tmp[4];

            memcpy_thunk(tmp, (const void *)val, 4u);
            *(unsigned int *)(info + 16) =
                ((unsigned int)tmp[0] << 24) | ((unsigned int)tmp[1] << 16) |
                ((unsigned int)tmp[2] << 8) | (unsigned int)tmp[3];
        } else if (tag > 0x5600u) {
            if (tag == 0x5720u) {
                read_be32_trunc(val, flen, info + 40);
            } else if (tag == 0x5730u) {
                read_be32_trunc(val, flen, info + 48);
            } else if (tag == 0x5700u) {
                read_be32_trunc(val, flen, info + 44);
            } else if (tag == 0x5710u) {
                read_be32_trunc(val, flen, info + 36);
            } else if (tag == 0x5900u) {
                *(unsigned int *)(info + 20) = flen;
                *(unsigned int *)(info + 24) = val - buf;
            }
        } else if (tag == 0x5300u) {
            memset(info + 4, 0, 8u);
            memcpy_thunk(info + 4, (const void *)val, (flen >= 7u) ? 7u : flen);
        } else if (tag == 0x5400u) {
            read_be32_trunc(val, flen, info + 12);
        } else if (tag == 0x5500u) {
            *(unsigned int *)(info + 28) = flen;
            *(unsigned int *)(info + 32) = val - buf;
        } else if (tag == 0x5100u) {
            unsigned short v;

            memcpy_thunk(info, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)info;
            *(unsigned short *)info = (unsigned short)((v >> 8) | (v << 8));
        } else if (tag == 0x5200u) {
            unsigned short v;

            memcpy_thunk(info + 2, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)(info + 2);
            *(unsigned short *)(info + 2) = (unsigned short)((v >> 8) | (v << 8));
        }
        p = tlv_next_entry(p, buf + len - p);
    }
    ((unsigned char *)out)[8] = 3u;
}

