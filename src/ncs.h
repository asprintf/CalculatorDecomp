#ifndef NCS_H
#define NCS_H

/* Clean-room NCS (OpenSSL 0.9.7m) bigint, ASN.1, and RSA prototypes. */

#include "ncs_bn.h"

/* ASN.1 (src/ncs_asn1.c) */
int asn1_check_eoc(unsigned char **pp, int n);
void *asn1_string_new_type(int a1);
int asn1_const_check_len(int *node);
int asn1_string_set(unsigned int *str, const char *src, int len);
void asn1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class);
int asn1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
int asn1_int_set_long(void *a, int v);
int asn1_get_sequence_hdr(int *ctx, int *rem);
int *asn1_string_dup(const int *src);
int *bn_to_asn1_int(const unsigned int *bn, int *dst);
unsigned int *asn1_int_to_bn(unsigned int *ctx, unsigned int key);
unsigned int asn1_i2d_int(const void *obj, unsigned char **out);
void *asn1_d2i_int(void *out, const char **pp, unsigned int max);
unsigned int *asn1_d2i_int_str(unsigned int **out_pp, char **pp, int max_len);
unsigned int asn1_i2c_int(const unsigned int *obj, unsigned char **pp);
void *asn1_c2i_int(void *out_v, const char **pp, unsigned int len_u);

/* RSA & PKCS#1 / OAEP (src/ncs_rsa.c) */
int rsa_size(unsigned int *obj);
int rsa_pad_none_right_align(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val);
int rsa_pub_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int rsa_priv_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int rsa_priv_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int rsa_pub_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int pkcs1_check_type2_sslv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int pkcs1_check_type2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int pkcs1_check_type1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int pkcs1_add_type2(unsigned char *to, int tlen, const unsigned char *from, int flen);
int pkcs1_add_type1(unsigned char *to, int tlen, const unsigned char *from, int flen);
int oaep_mgf1(unsigned char *mask, int len, const unsigned char *seed, int seedlen);
void rsa_free(unsigned int *obj);
unsigned int *rsa_new(void);
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
int rsa_i2d_pub_key_seq(const unsigned int *obj, unsigned char **pp);
int oaep_pad(unsigned char *to, int tlen, const unsigned char *from, int flen, const unsigned char *param, int plen);
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len, unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len);
int rsa_sign_digest_info(int nid, const void *digest, int digest_len, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
int rsa_i2d_priv_key(const unsigned int *obj, unsigned char **pp);
unsigned int *rsa_d2i_pub_key(unsigned int **out_pp, const unsigned char **pp, int max_len);
int rsa_pub_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad);
int rsa_priv_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad);
int oaep_unpad(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num, const unsigned char *param, int plen);
int rsa_priv_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad);
int rsa_pub_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad);
int rsa_crt_mod_exp(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw);
unsigned int *rsa_d2i_priv_key(unsigned int **out, const unsigned char **pp, int len);

#endif /* NCS_H */
