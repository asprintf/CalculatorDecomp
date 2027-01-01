#ifndef NCS_H
#define NCS_H

/* NCS (OpenSSL 0.9.7m) bigint, ASN.1, and RSA prototypes. */

#include "ncs_bn.h"

/* ASN.1 (src/crypto/ncs_asn1.c) */
int ASN1_check_infinite_end(unsigned char **pp, int n);
void *ASN1_STRING_type_new(int a1);
struct Asn1Int {
    int length;
    int type;
    unsigned char *data;
    long flags;
};

struct Asn1Ctx {
    const unsigned char *p;
    int eos;
    int error;
    int inf;
    int tag;
    int xclass;
    long slen;
    const unsigned char *max;
    const unsigned char *q;
    const unsigned char **pp;
    int line;
};

int asn1_Finish(struct Asn1Ctx *c);
int ASN1_STRING_set(unsigned int *str, const char *src, int len);
void ASN1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class);
int ASN1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
int ASN1_INTEGER_set(void *a, int v);
int asn1_GetSequence(struct Asn1Ctx *c, int *length);
int *ASN1_STRING_dup(const int *src);
int *BN_to_ASN1_INTEGER(const unsigned int *bn, int *dst);
unsigned int *ASN1_INTEGER_to_BN(unsigned int *ctx, unsigned int key);
unsigned int i2d_ASN1_INTEGER(const void *obj, unsigned char **out);
void *d2i_ASN1_INTEGER(void *out, const char **pp, unsigned int max);
unsigned int *d2i_ASN1_UINTEGER(unsigned int **out_pp, char **pp, int max_len);
int i2c_ASN1_INTEGER(const struct Asn1Int *a, unsigned char **pp);
struct Asn1Int *c2i_ASN1_INTEGER(struct Asn1Int **a, const unsigned char **pp, long len);

/* RSA & PKCS#1 / OAEP (src/crypto/ncs_rsa.c) */
int RSA_size(unsigned int *obj);
int RSA_padding_check_none(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val);
int RSA_public_encrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int RSA_private_encrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int RSA_private_decrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int RSA_public_decrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int RSA_padding_check_SSLv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_check_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_check_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_add_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen);
int RSA_padding_add_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen);
int MGF1(unsigned char *mask, int len, const unsigned char *seed, int seedlen);
void RSA_free(unsigned int *obj);
unsigned int *RSA_new(void);
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
int i2d_RSAPublicKey(const unsigned int *obj, unsigned char **pp);
int RSA_padding_add_PKCS1_OAEP(unsigned char *to, int tlen, const unsigned char *from, int flen, const unsigned char *param, int plen);
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len, unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len);
int rsa_sign_digest_info(int nid, const void *digest, int digest_len, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
int i2d_RSAPrivateKey(const unsigned int *obj, unsigned char **pp);
unsigned int *d2i_RSAPublicKey(unsigned int **out_pp, const unsigned char **pp, int max_len);
int RSA_eay_public_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad);
int RSA_eay_private_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad);
int RSA_padding_check_PKCS1_OAEP(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num, const unsigned char *param, int plen);
int RSA_eay_private_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad);
int RSA_eay_public_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad);
int RSA_eay_mod_exp(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw);
unsigned int *d2i_RSAPrivateKey(unsigned int **out, const unsigned char **pp, int len);

#endif /* NCS_H */
