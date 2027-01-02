#ifndef TLV_H
#define TLV_H

/* TLV parsing, certificate and signed image verification. */

/* Header of a boot image, filled from its TLV entries. Passed by value to tlv_verify_signed_image. */
struct FwImgHdr {
    unsigned int total_len;       /* +0x00: of the whole 0x8000 entry */
    unsigned int payload_off;     /* +0x04: where the payload starts in the image */
    const unsigned char *data;    /* +0x08: the payload in memory */
    unsigned int data_len;        /* +0x0C */
    unsigned int stream_hdr;      /* +0x10: first word of an encoded payload: its unpacked size */
    unsigned int off_8200;        /* +0x14: where entry 0x8200 starts */
    unsigned int len_8200;        /* +0x18: its length, 0 if there is none */
    unsigned int word_8210;       /* +0x1C */
    unsigned int load_addr;       /* +0x20: entry 0x8080, also the address to start at */
    unsigned int flags;           /* +0x24: second word of entry 0x8080. 1 = packed, 4 = zipped, 8 = encrypted (the
                                     boot ROM loads only the first kind) */
    const unsigned char *prefix;  /* +0x28: header bytes that are hashed before the payload */
    unsigned int prefix_len;      /* +0x2C */
    const unsigned char *certs;   /* +0x30 */
    unsigned int certs_len;       /* +0x34 */
    const unsigned char *preset_hash; /* +0x38: hash to use instead of computing one */
    const unsigned char *key;     /* +0x3C */
    unsigned int key_len;         /* +0x40: written as a halfword */
    unsigned int value_80a0;      /* +0x44: 0xFFFFFFFF if there is none */
    unsigned int version;         /* +0x48: first 0x8020 entry, see version_parse_dotted */
    unsigned int version_2;       /* +0x4C: second 0x8020 entry, or the first again */
    unsigned int value_10;        /* +0x50 */
    unsigned int version_8220;    /* +0x54 */
    unsigned int pad_58;          /* +0x58 */
    unsigned int len_80e0;        /* +0x5C */
    unsigned char bytes_80e0[4];  /* +0x60 */
    unsigned int model_count;     /* +0x64 */
    unsigned short models[4];     /* +0x68: models the image is for. The ROM does not check the limit. */
    char name[17];                /* +0x70 */
};

int crypto_init(void);
int crypto_verify_sig(const unsigned char *hash, unsigned short hash_len, const unsigned char *sig, unsigned short sig_len, const unsigned char *key, unsigned short key_len);
int crypto_verify_sig_sizes(const unsigned char *hash, unsigned int hash_len, const unsigned char *sig, unsigned int sig_len, const unsigned char *key, unsigned short key_len);
unsigned int tlv_read_len(const unsigned char *p);
unsigned int asn1_hdr_len(const void *p);
unsigned char *asn1_skip_hdr(unsigned char *p);
unsigned int read_be16_mask(const void *p);
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound);
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target);
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len);
int tlv_read_uint(const unsigned char *p, unsigned int *out);
int asn1_decode_80a0(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
int tlv_parse_u32_pair_8080(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, struct FwImgHdr *hdr);
int tlv_match_model_id(const struct FwImgHdr *hdr);
void tlv_read_str_8040(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
unsigned int version_parse_dotted(const char *s, unsigned int len);
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
int ascii_parse_uint_bounded(const char *s, unsigned int len);
int tlv_verify_cert_header(int expected_tag, const unsigned char *data, unsigned int len);
int tlv_verify_signed_image(struct FwImgHdr hdr, unsigned char pct_start, unsigned char pct_end, void (*progress_cb)(unsigned short));
unsigned short hex_str_to_u16(const char *s, unsigned int len);
int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, struct FwImgHdr *hdr);
int tlv_init_header_desc(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
int tlv_parse_header_desc(const unsigned char *data, unsigned int len, struct FwImgHdr *hdr);
int u32_to_hex_str(unsigned int val, char *out, unsigned int width);
unsigned char hex_char_to_nibble(int c);

#endif /* TLV_H */
