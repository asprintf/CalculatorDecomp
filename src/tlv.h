#ifndef TLV_H
#define TLV_H

/* Boot version strings and TLV certificate/image verification (src/tlv.c). */

struct ImgVerifyCtx {
    unsigned int w[32];
};

unsigned char *asn1_skip_hdr_100c0(unsigned char *p);
unsigned int read_be16_mask_100d8(const void *p);
int tlv_match_model_id(const unsigned char *ctx);
char *boot_get_version_str(void);
unsigned int tlv_read_len(const unsigned char *p);
unsigned int boot_get_version_u32(void);
int crypto_dispatch_desc21(unsigned int a0, unsigned short a1, unsigned int a2, unsigned short a3, unsigned int a4, unsigned short a5);
const unsigned char *tlv_next_entry(const unsigned char *p, unsigned int bound);
int tlv_read_uint(const unsigned char *p, unsigned int *out);
int ascii_parse_uint_bounded(const char *s, unsigned int len);
void boot_print_clocks(void);
int crypto_verify_sig_sizes(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned short a5);
const unsigned char *tlv_find_tag(const unsigned char *buf, unsigned int bound, unsigned int target);
const unsigned char *tlv_find_subtag_2a0(const unsigned char *buf, unsigned short bound, unsigned short *out_len);
int tlv_read_tag_80e0(const unsigned char *buf, unsigned int bound, unsigned char *out);
unsigned int version_parse_dotted(const char *s, unsigned int len);
int tlv_collect_tags_8010(const unsigned char *buf, unsigned int bound, unsigned char *out);
int tlv_parse_u32_pair_8080(unsigned int data, unsigned int len, unsigned int *out);
int tlv_parse_version_flags(const unsigned char *data, unsigned int len, unsigned int *out);
int tlv_init_header_desc(unsigned int data, unsigned int len, unsigned int *out);
void tlv_read_str_8040(unsigned int data, unsigned int len, unsigned char *out);
int tlv_parse_header_desc(unsigned int data, unsigned int len, unsigned int *out);
int tlv_verify_cert_header(int expected_tag, const unsigned char *data, unsigned int len);
int tlv_verify_signed_image(unsigned int a0, unsigned int a1, unsigned int data, unsigned int data_len, struct ImgVerifyCtx ctx);
int asn1_decode_80a0(const void *a, const void *b, unsigned char *obj);
void boot_print_banner_info(void);

#endif /* TLV_H */
