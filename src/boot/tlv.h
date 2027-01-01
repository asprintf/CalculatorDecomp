#ifndef TLV_H
#define TLV_H

/* TLV parsing, certificate and signed image verification. */

/* Parsed firmware image header; passed by value to tlv_verify_signed_image. */
struct FwImgHdr {
    unsigned int field_00;
    unsigned int payload_off;     /* +0x04 */
    const unsigned char *data;     /* +0x08 */
    unsigned int data_len;        /* +0x0C */
    unsigned int stream_hdr;      /* +0x10 (first word of an encoded payload) */
    unsigned int field_14[3];
    unsigned int load_addr;       /* +0x20 */
    unsigned int flags;           /* +0x24 */
    const unsigned char *prefix;   /* +0x28 (hashed before the payload) */
    unsigned int prefix_len;      /* +0x2C */
    const unsigned char *certs;    /* +0x30 */
    unsigned int certs_len;       /* +0x34 */
    const unsigned char *preset_hash; /* +0x38 */
    const unsigned char *key;      /* +0x3C */
    unsigned int key_len;         /* +0x40 (written as u16) */
    unsigned int field_44[16];
};

int irq4_dispatch_ff2c(void);
int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3, unsigned int a4, unsigned short a5);
int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned short a5);
unsigned int tlv_read_len(const unsigned char *p);
unsigned int asn1_hdr_len(const void *p);
unsigned char *asn1_skip_hdr(unsigned char *p);
unsigned int read_be16_mask(const void *p);
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound);
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target);
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len);
int tlv_read_uint(const unsigned char *p, unsigned int *out);
int asn1_decode_80a0(const void *a, const void *b, unsigned char *obj);
int tlv_parse_u32_pair_8080(unsigned int data, unsigned int len, unsigned int *out);
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, unsigned char *out);
int tlv_match_model_id(const unsigned char *ctx);
void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out);
unsigned int version_parse_dotted(const char *s, unsigned int len);
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, unsigned int *out);
int ascii_parse_uint_bounded(const char *s, unsigned int len);
int tlv_verify_cert_header(int expected_tag, const unsigned char *data, unsigned int len);
int tlv_verify_signed_image(struct FwImgHdr hdr, unsigned char pct_start, unsigned char pct_end, void (*progress_cb)(unsigned short));
unsigned short hex_str_to_u16(const char *s, unsigned int len);
int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, unsigned char *out);
int tlv_init_header_desc(unsigned int data, unsigned int len, unsigned int *out);
int tlv_parse_header_desc(const unsigned char *data, unsigned int len, unsigned int *out);
int u32_to_hex_str(unsigned int val, char *out, unsigned int width);
unsigned char hex_char_to_nibble(int c);

#endif /* TLV_H */
