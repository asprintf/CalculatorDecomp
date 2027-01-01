#ifndef NCS_H
#define NCS_H

/* NCS (OpenSSL 0.9.7m) bigint, ASN.1, and RSA prototypes. */

#include "ncs_bn.h"

/* A signature to make or check. */
struct NcsSigReq {
    const unsigned char *sig;
    const unsigned char *key;
    const unsigned char *hash;
    unsigned short sig_len;
    unsigned short key_len;
    unsigned short hash_len;
    unsigned short hash_type;       /* raw RSA only keeps it as its last error */
    unsigned char method;           /* entry of g_ncs_sig_methods: 0 = PKCS#1 digest, 1 = raw RSA */
};

/* Argument of ncs_sig_call_fn0. */
struct NcsSigFn0Req {
    unsigned int result;
    const void *in;
    unsigned int *out;
    unsigned short in_len;
    unsigned char arg;
    unsigned char method;
};

typedef int (*NcsSigFn)();

/* Entries of g_ncs_sig_methods. NcsSigFn is declared without parameters because the methods do not all take the same ones. */
struct NcsSigMethod {
    NcsSigFn fn0;
    NcsSigFn sign;
    NcsSigFn verify;
};

extern struct NcsSigMethod g_ncs_sig_methods[2];

/* Shared state (src/crypto/ncs_mem.c) */
extern void *g_ncs_mem_pool;
extern unsigned char g_ncs_initialized;
extern unsigned int g_ncs_sem1[];
extern unsigned char g_ncs_sem2[];
extern unsigned int g_ncs_sem3[];
extern unsigned int g_ncs_last_error;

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

/* Memory, locks, stubs and helpers */
struct NcsStream {
    unsigned int val;        /* +0x000 */
    unsigned int pad[161];   /* +0x004..0x287 */
    int count;               /* +0x288 */
    unsigned int hist[12];   /* +0x28C..0x2BB */
    unsigned int overflow;   /* +0x2BC */
};

void ncs_crypto_free(void *p);
void *ncs_crypto_malloc(unsigned int size);
void *Dyn_Reallocate(void *ptr, unsigned int new_size);
int Ncs_Init_Sems(void *pool);
int ncs_sig_sign(struct NcsSigReq *req);
int ncs_sig_verify(const struct NcsSigReq *req);
int SHA1_Init(void *ctx);
int SHA1_Update(void *ctx, const void *data, unsigned int len);
int SHA1_Final(void *ctx, void *md);
int SHA1(const unsigned char *d, unsigned int n, unsigned char *md);
void X509_SIG_free(void *p);
int i2d_X509_SIG(void *di, unsigned char **pp);
void **d2i_X509_SIG(int a, unsigned char **pp, int len);
int RAND_bytes(unsigned char *buf, int num);
void BN_RECP_CTX_init(void *recp);
void BN_RECP_CTX_free(void *recp);
int BN_RECP_CTX_set(void *recp, const void *m, void *ctx);
int BN_mod_mul_reciprocal(void *r, const void *a, const void *b, void *recp, void *ctx);
unsigned int OBJ_nid2obj(int nid);
int OBJ_obj2nid(void *obj);
int ASN1_object_size(int constructed, int length, int tag);
void ASN1_STRING_free(void **obj);
void *BN_value_one(void);
int highest_bit_u8(int x);
int BN_is_bit_set(unsigned int **bs, int bit);
void BN_init(void *p);
void CRYPTO_lock(int mode, int type);
int CRYPTO_add_lock(int *ptr, int delta, int type);
void ERR_put_error(int a, int b, int c, int d, unsigned int val);
int nu_release_sem(void *p);
int nu_obtain_sem(void *p, int val);
int nu_delete_sem_and_free(void *p);
void *Ncs_Create_Ssl_Sem(unsigned int init_count);
int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len);
void BN_CTX_start(struct NcsStream *s);
void BN_CTX_end(struct NcsStream *s);
void BN_CTX_init(void *p);

/* src/crypto/ncs_asn1.c */
void asn1_add_error(unsigned char *address, int offset);
int ASN1_STRING_cmp(const struct Asn1Int *a, const struct Asn1Int *b);
void *ASN1_STRING_new(void);
long ASN1_INTEGER_get(const struct Asn1Int *a);
void *ASN1_INTEGER_new(void);
void ASN1_INTEGER_free(void **a);
int ASN1_INTEGER_cmp(const struct Asn1Int *a, const struct Asn1Int *b);

/* src/crypto/ncs_free.c */
int ncs_free_result(unsigned int *p);

/* src/crypto/ncs_lock.c */
void ncs_free_locks(void);
void ncs_init_locks(void);
int ncs_locks_attach(int reason);
void *CRYPTO_thread_id(void);

/* src/crypto/ncs_rsa.c */
int RSA_eay_init(unsigned int *obj);
int RSA_eay_finish(unsigned int *obj);

/* src/crypto/ncs_sign.c */
int ncs_sig_call_fn0(struct NcsSigFn0Req *req);
int rsa_verify_raw(unsigned int err_init, const unsigned char *msg, int msg_len, const unsigned char *sig, int sig_len, const unsigned char *key_data, unsigned short key_len);

#endif /* NCS_H */
