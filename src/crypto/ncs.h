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
extern void *g_ncs_locks[10];

/* ASN.1 (src/crypto/ncs_asn1.c) */
int ASN1_check_infinite_end(unsigned char **pp, int n);
struct Asn1Int *ASN1_STRING_type_new(int type);
/* An ASN.1 string or integer. type: 2 = INTEGER, 0x102 = negative INTEGER, 4 = OCTET STRING. */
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

struct Asn1Object {
    const char *short_name;
    const char *long_name;
    int nid;
    int length;
    unsigned char *data;
    int flags;
};

struct Asn1Type {
    int type;
    void *ptr;
};

struct NcsX509Algor {
    struct Asn1Object *algorithm;
    struct Asn1Type *parameter;
};

/* The DigestInfo in a PKCS#1 signature. */
struct NcsX509Sig {
    struct NcsX509Algor *algor;
    struct Asn1Int *digest;
};

int asn1_Finish(struct Asn1Ctx *c);
int ASN1_STRING_set(struct Asn1Int *str, const void *src, int len);
void ASN1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class);
int ASN1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
int ASN1_INTEGER_set(struct Asn1Int *a, int v);
int asn1_GetSequence(struct Asn1Ctx *c, int *length);
struct Asn1Int *ASN1_STRING_dup(const struct Asn1Int *src);
struct Asn1Int *BN_to_ASN1_INTEGER(const struct NcsBn *bn, struct Asn1Int *dst);
struct NcsBn *ASN1_INTEGER_to_BN(const struct Asn1Int *a, struct NcsBn *bn);
unsigned int i2d_ASN1_INTEGER(const struct Asn1Int *obj, unsigned char **out);
struct Asn1Int *d2i_ASN1_INTEGER(struct Asn1Int **a, const unsigned char **pp, long max);
struct Asn1Int *d2i_ASN1_UINTEGER(struct Asn1Int **out_pp, const unsigned char **pp, int max_len);
int i2c_ASN1_INTEGER(const struct Asn1Int *a, unsigned char **pp);
struct Asn1Int *c2i_ASN1_INTEGER(struct Asn1Int **a, const unsigned char **pp, long len);

struct NcsRsa;

/* How the RSA operations are done (RSA_METHOD without the name). */
struct NcsRsaMeth {
    int (*public_encrypt)(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
    int (*public_decrypt)(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
    int (*private_encrypt)(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
    int (*private_decrypt)(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
    int (*rsa_mod_exp)(struct NcsBn *out, const struct NcsBn *in, struct NcsRsa *rsa);
    int (*bn_mod_exp)(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *p, const struct NcsBn *m,
                      struct NcsBnCtx *ctx, struct NcsMont *mont);
    int (*init)(struct NcsRsa *rsa);
    int (*finish)(struct NcsRsa *rsa);
    int flags;
    unsigned int pad_24[2];
};

/* Values of NcsRsa.flags. */
#define NCS_RSA_FLAG_CACHE_PUBLIC   0x02    /* keep mont_n */
#define NCS_RSA_FLAG_CACHE_PRIVATE  0x04    /* keep mont_p and mont_q */
#define NCS_RSA_FLAG_EXT_PKEY       0x20    /* rsa_mod_exp has the private key */

struct NcsRsa {
    int pad;
    int version;
    const struct NcsRsaMeth *meth;
    struct NcsBn *n;
    struct NcsBn *e;
    struct NcsBn *d;
    struct NcsBn *p;
    struct NcsBn *q;
    struct NcsBn *dmp1;
    struct NcsBn *dmq1;
    struct NcsBn *iqmp;
    int references;
    int flags;
    struct NcsMont *mont_n;
    struct NcsMont *mont_p;
    struct NcsMont *mont_q;
    void *bignum_data;
};

extern const struct NcsRsaMeth g_rsa_eay_method;

/* RSA & PKCS#1 / OAEP (src/crypto/ncs_rsa.c) */
int RSA_size(const struct NcsRsa *rsa);
int RSA_padding_check_none(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val);
int RSA_public_encrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_private_encrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_private_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_public_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_padding_check_SSLv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_check_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_check_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num);
int RSA_padding_add_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen);
int RSA_padding_add_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen);
int MGF1(unsigned char *mask, int len, const unsigned char *seed, int seedlen);
void RSA_free(struct NcsRsa *rsa);
struct NcsRsa *RSA_new(void);
int rsa_priv_op_with_key(unsigned int err_init, const unsigned char *msg, int msg_len, void **out_buf, int *out_len, const unsigned char *key_data, unsigned short key_len);
int i2d_RSAPublicKey(const struct NcsRsa *rsa, unsigned char **pp);
int RSA_padding_add_PKCS1_OAEP(unsigned char *to, int tlen, const unsigned char *from, int flen, const unsigned char *param, int plen);
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len, const unsigned char *sig, unsigned int sig_len, const unsigned char *key_data, unsigned short key_len);
int rsa_sign_digest_info(int nid, const void *digest, int digest_len, void **out_buf, int *out_len, const unsigned char *key_data, unsigned short key_len);
int i2d_RSAPrivateKey(const struct NcsRsa *rsa, unsigned char **pp);
struct NcsRsa *d2i_RSAPublicKey(struct NcsRsa **out_pp, const unsigned char **pp, int length);
int RSA_eay_public_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_eay_private_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad);
int RSA_padding_check_PKCS1_OAEP(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num, const unsigned char *param, int plen);
int RSA_eay_private_encrypt(int in_len, const unsigned char *in, unsigned char *out, struct NcsRsa *rsa, int pad);
int RSA_eay_public_encrypt(int in_len, const unsigned char *in, unsigned char *out, struct NcsRsa *rsa, int pad);
int RSA_eay_mod_exp(struct NcsBn *out, const struct NcsBn *in, struct NcsRsa *rsa);
struct NcsRsa *d2i_RSAPrivateKey(struct NcsRsa **out_pp, const unsigned char **pp, int length);

/* Memory, locks, stubs and helpers */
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
void X509_SIG_free(struct NcsX509Sig *p);
int i2d_X509_SIG(const struct NcsX509Sig *di, unsigned char **pp);
struct NcsX509Sig *d2i_X509_SIG(struct NcsX509Sig **a, unsigned char **pp, int len);
int RAND_bytes(unsigned char *buf, int num);
struct Asn1Object *OBJ_nid2obj(int nid);
int OBJ_obj2nid(const struct Asn1Object *obj);
int ASN1_object_size(int constructed, int length, int tag);
void ASN1_STRING_free(struct Asn1Int *a);
void CRYPTO_lock(int mode, int type);
int CRYPTO_add_lock(int *ptr, int delta, int type);
void ERR_put_error(int lib, int func, int reason, const char *file, unsigned int line);
int nu_release_sem(void *p);
int nu_obtain_sem(void *p, int val);
int nu_delete_sem_and_free(void *p);
void *Ncs_Create_Ssl_Sem(unsigned int init_count);
int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len);

/* src/crypto/ncs_asn1.c */
void asn1_add_error(unsigned char *address, int offset);
int ASN1_STRING_cmp(const struct Asn1Int *a, const struct Asn1Int *b);
struct Asn1Int *ASN1_STRING_new(void);
long ASN1_INTEGER_get(const struct Asn1Int *a);
struct Asn1Int *ASN1_INTEGER_new(void);
void ASN1_INTEGER_free(struct Asn1Int *a);
int ASN1_INTEGER_cmp(const struct Asn1Int *a, const struct Asn1Int *b);

/* src/crypto/ncs_free.c */
int ncs_free_result(unsigned int *p);

/* src/crypto/ncs_lock.c */
void ncs_free_locks(void);
void ncs_init_locks(void);
int ncs_locks_attach(int reason);
void *CRYPTO_thread_id(void);

/* src/crypto/ncs_rsa.c */
int RSA_eay_init(struct NcsRsa *rsa);
int RSA_eay_finish(struct NcsRsa *rsa);

/* src/crypto/ncs_sign.c */
int ncs_sig_call_fn0(struct NcsSigFn0Req *req);
int rsa_verify_raw(unsigned int err_init, const unsigned char *msg, int msg_len, const unsigned char *sig, int sig_len, const unsigned char *key_data, unsigned short key_len);

/* src/crypto/ncs_stubs.c: algorithms that this build leaves out */
int ncs_des3_stub0(void);
int ncs_des3_stub1(void);
void ncs_des3_stub2(void);
void ncs_des3_stub3(void);
void ncs_des3_stub4(void);
void ncs_des3_stub5(void);
int ncs_cast_stub0(void);
int ncs_cast_stub1(void);
void ncs_cast_stub2(void);
void ncs_cast_stub3(void);
void ncs_cast_stub4(void);
void ncs_cast_stub5(void);
int ncs_des_stub0(void);
int ncs_des_stub1(void);
void ncs_des_stub_unused(void);
void ncs_des_stub2(void);
void ncs_des_stub3(void);
void ncs_des_stub4(void);
void ncs_des_stub5(void);
int ncs_md4_stub_init(void);
int ncs_md4_stub_update(void);
int ncs_md4_stub_final(void);
int ncs_md5_stub_init(void);
int ncs_md5_stub_update(void);
int ncs_md5_stub_final(void);
int ncs_sha256_stub_init(void);
int ncs_sha256_stub_update(void);
int ncs_sha256_stub_final(void);
int ncs_blowfish_stub0(void);
int ncs_blowfish_stub1(void);
void ncs_blowfish_stub2(void);
void ncs_blowfish_stub3(void);
void ncs_blowfish_stub4(void);
void ncs_blowfish_stub5(void);
int ncs_sig_stub(void);
int ncs_rc2_stub0(void);
int ncs_rc2_stub1(void);
void ncs_rc2_stub2(void);
void ncs_rc2_stub3(void);
int ncs_rc4_stub0(void);
int ncs_rc4_stub1(void);
void ncs_rc4_stub2(void);
int ncs_unknown_stub0(void);
int ncs_unknown_stub1(void);
int ncs_unknown_stub2(void);
int ncs_aes_stub0(void);
int ncs_aes_stub1(void);
int ncs_aes_stub_unused0(void);
int ncs_aes_stub_unused1(void);
void ncs_aes_stub_unused2(void);
void ncs_aes_stub_unused3(void);
void ncs_aes_stub2(void);
void ncs_aes_stub3(void);
void ncs_aes_stub4(void);
void ncs_aes_stub5(void);

#endif /* NCS_H */
