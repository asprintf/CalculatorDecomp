/* CFLAGS: -Os -fno-strict-aliasing */
#include "libc.h"
#include "ncs.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"
/* NCS RSA operations and PKCS#1/OAEP padding (0x00017EF8..0x0001BBA4). */

typedef int (*Vt5Fn)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe48[];
extern unsigned int g_ncs_sem1_fdf0;
extern unsigned int g_ncs_sem3_fdc8[];
extern const unsigned char g_asn1_len_lut[];
extern unsigned int g_var_22408[];
extern void *nu_alloc_zero_8(unsigned int size);
extern void *ncs_default_rsa_meth_get(void);
extern int ncs_rsa_meth_init(void *rsa);
extern int ncs_rsa_meth_finish(void *rsa);
extern int ncs_bn_ctx_get_stub(void);

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

struct NcsMont {
    struct NcsBn rr;
    struct NcsBn n;
    struct NcsBn ni;
    unsigned int n0;
    unsigned int flags;
    int ri;
};

struct NcsRsaMeth {
    unsigned int pad[4];
    int (*crt_exp)(struct NcsBn *out, struct NcsBn *in, void *rsa);
    int (*bn_mod_exp)(struct NcsBn *r, const struct NcsBn *a,
                      const struct NcsBn *p, const struct NcsBn *m,
                      unsigned int *ctx, struct NcsMont *m_ctx);
};

struct NcsRsa {
    unsigned int pad_00;
    unsigned int version;
    struct NcsRsaMeth *meth;
    struct NcsBn *n;
    struct NcsBn *e;
    struct NcsBn *d;
    struct NcsBn *p;
    struct NcsBn *q;
    struct NcsBn *dmp1;
    struct NcsBn *dmq1;
    struct NcsBn *iqmp;
    unsigned int pad_2c;
    unsigned int flags;
    struct NcsMont *mont_n;
    struct NcsMont *mont_p;
    struct NcsMont *mont_q;
};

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

int RSA_size(unsigned int *obj)
{
    return ((int)BN_num_bits((unsigned int **)obj[3]) + 7) / 8;
}

/* 0x0001B8B0: right-align src into zero-padded dst, recording err_val in g_ncs_fe44. */
int RSA_padding_check_none(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val)
{
    g_ncs_fe44 = err_val;
    if (src_len > dst_len)
        return -1;
    memset(dst, 0, (unsigned int)(dst_len - src_len));
    memcpy(dst + (dst_len - src_len), src, (unsigned int)src_len);
    return dst_len;
}

int RSA_public_encrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[0])(a0, a1, a2, (unsigned int)a3, a4);
}

int RSA_private_encrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[2])(a0, a1, a2, (unsigned int)a3, a4);
}

int RSA_private_decrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[3])(a0, a1, a2, (unsigned int)a3, a4);
}

int RSA_public_decrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[1])(a0, a1, a2, (unsigned int)a3, a4);
}

/* 0x0001B5B8: PKCS#1 v1.5 type-2 unpad with SSL rollback check. */
int RSA_padding_check_SSLv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (flen <= 9 || num != flen + 1 || from[0] != 2)
        return -1;
    flen--;
    p = from + 1;
    for (i = 0; i < flen; i++) {
        unsigned char b = *p;
        p++;
        if (b == 0)
            break;
    }
    if (i == flen || i <= 7)
        return -1;
    {
        int j;
        for (j = -8; j < 0; j++) {
            if (p[j] != 3)
                break;
        }
        if (j == 0)
            return -1;
    }
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B660: PKCS#1 v1.5 type-2 unpad. */
int RSA_padding_check_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (num != flen + 1 || from[0] != 2)
        return -1;
    p = from + 1;
    flen--;
    for (i = 0; i < flen; i++) {
        if (*p++ == 0)
            break;
    }
    if (i == flen)
        return -1;
    if (i <= 7)
        return -1;
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B6E0: PKCS#1 v1.5 type-1 unpad (0xFF padding). */
int RSA_padding_check_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
{
    int i, r;
    const unsigned char *p;

    if (num != flen + 1 || from[0] != 1)
        return -1;
    p = from + 1;
    flen--;
    for (i = 0; i < flen; i++) {
        unsigned char b = *p;
        if (b != 0xFFu) {
            if (b != 0u)
                return -1;
            p++;
            break;
        }
        p++;
    }
    if (i == flen)
        return -1;
    if (i < 8)
        return -1;
    r = flen - 1 - i;
    if (r > tlen)
        return -1;
    memcpy(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B798: PKCS#1 v1.5 type-2 pad (random non-zero bytes via RAND_bytes). */
int RSA_padding_add_PKCS1_type_2(unsigned char *to, int tlen, const unsigned char *from, int flen)
{
    int pad_len;
    unsigned char *p;
    int i;

    if (tlen - 10 <= flen)
        return 0;
    p = to;
    *p++ = 0;
    *p++ = 2;
    pad_len = tlen - 3 - flen;
    if (RAND_bytes(p, pad_len) <= 0)
        return 0;
    for (i = 0; i < pad_len; i++) {
        if (*p == '\0')
            do {
                if (RAND_bytes(p, 1) <= 0)
                    return 0;
            } while (*p == '\0');
        p++;
    }
    *p++ = 0;
    memcpy(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B844: PKCS#1 v1.5 type-1 pad (0xFF bytes). */
int RSA_padding_add_PKCS1_type_1(unsigned char *to, int tlen, const unsigned char *from, int flen)
{
    int pad_len;
    unsigned char *p;

    if (tlen - 10 <= flen)
        return 0;
    p = to;
    *p++ = 0;
    *p++ = 1;
    pad_len = tlen - 3 - flen;
    memset(p, 0xFF, (unsigned int)pad_len);
    p += pad_len;
    *p++ = 0;
    memcpy(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B908: MGF1 mask generation using digest stubs (18368/18370/18378). */
int MGF1(unsigned char *mask, int len, const unsigned char *seed, int seedlen)
{
    unsigned char ctx[128];
    unsigned char md[20];
    unsigned char cnt[4];
    int i;
    int out = 0;

    for (i = 0; out < len; i++) {
        cnt[0] = (unsigned char)((i >> 24) & 255);
        cnt[1] = (unsigned char)((i >> 16) & 255);
        cnt[2] = (unsigned char)((i >> 8) & 255);
        cnt[3] = (unsigned char)(i & 255);
        SHA1_Init(ctx);
        SHA1_Update(ctx, seed, (unsigned int)seedlen);
        SHA1_Update(ctx, cnt, 4u);
        if (out + 20 <= len) {
            SHA1_Final(ctx, mask + out);
            out += 20;
        } else {
            SHA1_Final(ctx, md);
            memcpy(mask + out, md, (unsigned int)(len - out));
            out = len;
        }
    }
    return 0;
}

/* 0x00018E70: release refcounted NCS object and its 8 child bigints. */
void RSA_free(unsigned int *obj)
{
    int r;

    if (!obj)
        return;
    r = CRYPTO_add_lock((int *)&obj[11], -1, 2);
    if (r > 0)
        return;
    {
        int (*cleanup)(unsigned int *) = *(int (**)(unsigned int *))(obj[2] + 28u);
        if (cleanup) {
            if (!cleanup(obj))
                return;
        }
    }
    if (obj[3]) BN_clear_free((unsigned int *)obj[3]);
    if (obj[4]) BN_clear_free((unsigned int *)obj[4]);
    if (obj[5]) BN_clear_free((unsigned int *)obj[5]);
    if (obj[6]) BN_clear_free((unsigned int *)obj[6]);
    if (obj[7]) BN_clear_free((unsigned int *)obj[7]);
    if (obj[8]) BN_clear_free((unsigned int *)obj[8]);
    if (obj[9]) BN_clear_free((unsigned int *)obj[9]);
    if (obj[10]) BN_clear_free((unsigned int *)obj[10]);
    if (obj[16]) {
        if (DMC_Deallocate_Memory((void *)(obj[16])) != 0)
            g_ncs_fe44 = 2u;
    }
    if (DMC_Deallocate_Memory((void *)(obj)) != 0)
        g_ncs_fe44 = 2u;
}

/* 0x00018F74: allocate and initialize a 68-byte NCS object with vtable 0x22310. */
unsigned int *RSA_new(void)
{
    unsigned int *obj = 0;
    int (*init)(unsigned int *);

    if (DMC_Allocate_Memory(
            g_ncs_fe40, &obj, 68u, 0u) == 0) {
        obj[2] = 0x00022310u;
        obj[0] = 0u;
        obj[1] = 0u;
        obj[3] = 0u;
        obj[4] = 0u;
        obj[5] = 0u;
        obj[6] = 0u;
        obj[7] = 0u;
        obj[8] = 0u;
        obj[9] = 0u;
        obj[10] = 0u;
        obj[11] = 1u;
        obj[13] = 0u;
        obj[14] = 0u;
        obj[15] = 0u;
        obj[16] = 0u;
        obj[12] = *(const unsigned int *)(obj[2] + 32u);
        init = *(int (**)(unsigned int *))(obj[2] + 24u);
        if (init && init(obj) == 0) {
            if (DMC_Deallocate_Memory((void *)(obj)) != 0)
                g_ncs_fe44 = 2u;
            obj = 0;
        }
    }
    return obj;
}

/* 0x00018074: parse key, allocate output buffer, run RSA_private_encrypt, free key. */
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    void *buf = 0;
    int rc;

    g_ncs_fe44 = err;
    d2i_RSAPrivateKey((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        unsigned int sz = (unsigned int)RSA_size((unsigned int *)key) + 1u;
        rc = DMC_Allocate_Memory(
            g_ncs_fe40, &buf, sz, 0u);
        if (rc == 0) {
            int n = RSA_private_encrypt(a2, a1, (unsigned int)buf, (unsigned int *)key, 1u);
            if (n > 0) {
                *out_buf = buf;
                *out_len = n;
            }
            goto free_key;
        }
    } else {
        rc = -5255;
    }
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
free_key:
    if (key)
        RSA_free((unsigned int *)key);
    return rc;
}

/* 0x00018654: measure and DER-encode a 2-bigint SEQUENCE (p, q). */
int i2d_RSAPublicKey(const unsigned int *obj, unsigned char **pp)
{
    struct NcsBn *bs[2];
    int i, len = 0, max_len = 0, ret;

    if (!obj)
        return 0;
    bs[0] = (struct NcsBn *)obj[3];
    bs[1] = (struct NcsBn *)obj[4];
    for (i = 0; i < 2; i++) {
        int bits = (int)BN_num_bits((unsigned int **)bs[i]);
        int bytes = bits ? (bits / 8 + 1) : 0;
        if (bytes > max_len)
            max_len = bytes;
        len += ASN1_object_size(0, bytes, bs[i]->neg ? 0x102 : 2);
    }
    ret = ASN1_object_size(1, len, 16);
    if (pp) {
        unsigned char *p = *pp;
        struct Asn1Int a;
        ASN1_put_object(&p, 1, len, 16, 0);
        a.type = 2;
        if (DMC_Allocate_Memory(
                g_ncs_fe40, &a.data, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 2; i++) {
            a.length = BN_bn2bin((const unsigned int *)bs[i], a.data);
            i2d_ASN1_INTEGER(&a, &p);
        }
        if (DMC_Deallocate_Memory(a.data) != 0)
            g_ncs_fe44 = 2u;
        *pp = p;
    }
    return ret;
}

/* 0x0001BBA4: RSA-OAEP encode message into em[0..em_len-1]. */
int RSA_padding_add_PKCS1_OAEP(unsigned char *to, int tlen, const unsigned char *from, int flen,
             const unsigned char *param, int plen)
{
    int i, emlen = tlen - 1;
    unsigned char *db, *seed;
    unsigned char *dbmask, seedmask[20];

    if (flen > emlen - 41)
        return 0;
    if (emlen < 41)
        return 0;
    if (DMC_Allocate_Memory(g_ncs_fe40, &dbmask, (unsigned int)(emlen - 20), 0u) != 0)
        return 0;
    to[0] = 0;
    seed = to + 1;
    db = to + 21;
    if (SHA1(param, (unsigned int)plen, db) == 0)
        return 0;
    memset(db + 20, 0, (unsigned int)(emlen - flen - 41));
    db[emlen - flen - 21] = 1;
    memcpy(db + emlen - flen - 20, from, (unsigned int)flen);
    if (RAND_bytes(seed, 20) <= 0)
        return 0;
    MGF1(dbmask, emlen - 20, seed, 20);
    for (i = 0; i < emlen - 20; i++)
        db[i] ^= dbmask[i];
    MGF1(seedmask, 20, db, emlen - 20);
    for (i = 0; i < 20; i++)
        seed[i] ^= seedmask[i];
    if (DMC_Deallocate_Memory(dbmask) != 0)
        g_ncs_fe44 = 2u;
    return 1;
}

/* 0x00017EF8: verify RSA PKCS#1 v1.5 signature digest against expected algorithm/digest. */
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len,
                 unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len)
{
    unsigned char *p;
    unsigned char *buf = 0;
    void *key = 0;
    void **seq;
    int rc = -5255;

    d2i_RSAPublicKey((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key && sig_len == (unsigned int)RSA_size((unsigned int *)key)
        && DMC_Allocate_Memory(
               g_ncs_fe40, &buf, sig_len, 0u) == 0) {
        int n = RSA_public_decrypt(sig_len, sig, (unsigned int)buf, (unsigned int *)key, 1u);
        if (n > 0) {
            p = buf;
            seq = d2i_X509_SIG(0, &p, n);
            if (seq) {
                int alg = OBJ_obj2nid(*(void **)seq[0]);
                if (alg != nid && (nid != 10 || alg != 8)) {
                    if (nid != 1012 || alg != 1013)
                        goto free_seq;
                }
                {
                    const unsigned int *os = (const unsigned int *)seq[1];
                    if ((int)os[0] == digest_len && memcmp(digest, (const void *)os[2], (unsigned int)digest_len) == 0)
                        rc = 0;
                    else
                        rc = -5257;
                }
                goto free_seq;
            }
        }
    }
done:
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    if (key)
        RSA_free((unsigned int *)key);
    return rc;
free_seq:
    X509_SIG_free(seq);
    goto done;
}

/* 0x00018160: DER-wrap digest in DigestInfo and sign with RSA private key. */
int rsa_sign_digest_info(int nid, const void *digest, int digest_len,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *p, *buf = 0;
    int rc = -5255;

    d2i_RSAPrivateKey((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        struct { struct { void *algorithm; void *parameter; } *algor; void *digest; } sig;
        struct { int type; void *ptr; } parameter;
        int i, j;
        struct { void *algorithm; void *parameter; } algor;
        struct { int length; int type; unsigned char *data; int flags; } md;
        sig.algor = &algor;
        sig.algor->algorithm = (void *)OBJ_nid2obj(nid);
        if (sig.algor->algorithm != 0 && *(unsigned int *)((unsigned char *)sig.algor->algorithm + 12) != 0u) {
            parameter.type = 5;
            parameter.ptr = 0;
            sig.algor->parameter = &parameter;
            sig.digest = &md;
            md.data = (unsigned char *)digest;
            md.length = digest_len;
            i = i2d_X509_SIG(&sig, 0);
            j = RSA_size((unsigned int *)key);
            if (j - 10 > i) {
                rc = DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)j + 1u, 0u);
                if (rc == 0) {
                    p = buf;
                    i2d_X509_SIG(&sig, &p);
                    i = RSA_private_encrypt((unsigned int)i, (unsigned int)buf, (unsigned int)buf, (unsigned int *)key, 1u);
                    if (i > 0) {
                        *out_buf = buf;
                        *out_len = i;
                    }
                    goto free_key;
                }
            }
        }
    }
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
free_key:
    if (key)
        RSA_free((unsigned int *)key);
    return rc;
}

/* 0x00018488: measure and DER-encode an RSA private key SEQUENCE (version + 8 bigints). */
int i2d_RSAPrivateKey(const unsigned int *obj, unsigned char **pp)
{
    const struct NcsRsa *rsa = (const struct NcsRsa *)obj;
    struct NcsBn *num[9];
    unsigned char data[1];
    struct Asn1Int bs;
    int j;
    int i;
    int tot;
    int t;
    int len;
    int max = 0;
    unsigned char *p;

    if (rsa == 0)
        return 0;
    num[1] = rsa->n;
    num[2] = rsa->e;
    num[3] = rsa->d;
    num[4] = rsa->p;
    num[5] = rsa->q;
    num[6] = rsa->dmp1;
    num[7] = rsa->dmq1;
    num[8] = rsa->iqmp;
    bs.length = 1;
    bs.data = data;
    bs.type = 2;
    data[0] = (unsigned char)(rsa->version & 0x7F);
    tot = i2d_ASN1_INTEGER(&bs, 0);
    for (i = 1; i < 9; i++) {
        j = BN_num_bits((unsigned int **)num[i]);
        len = (j == 0) ? 0 : ((j / 8) + 1);
        if (len > max)
            max = len;
        len = ASN1_object_size(0, len, num[i]->neg ? 0x102 : 2);
        tot += len;
    }
    t = ASN1_object_size(1, tot, 16);
    if (pp == 0)
        return t;
    p = *pp;
    ASN1_put_object(&p, 1, tot, 16, 0);
    i2d_ASN1_INTEGER(&bs, &p);
    if (DMC_Allocate_Memory(g_ncs_fe40, &bs.data, (unsigned int)(max + 4), 0u) != 0)
        return -1;
    for (i = 1; i < 9; i++) {
        bs.length = BN_bn2bin((const unsigned int *)num[i], bs.data);
        i2d_ASN1_INTEGER(&bs, &p);
    }
    if (DMC_Deallocate_Memory(bs.data) != 0)
        g_ncs_fe44 = 2u;
    *pp = p;
    return t;
}

/* 0x00018C1C: DER-decode RSA public key (n, e) SEQUENCE. */
unsigned int *d2i_RSAPublicKey(unsigned int **out_pp, const unsigned char **pp, int length)
{
    unsigned int *rsa;
    struct Asn1Ctx c;
    unsigned int *os = 0;

    c.q = *pp;
    c.error = -1;
    c.pp = pp;
    if (!out_pp || !(rsa = *out_pp)) {
        rsa = RSA_new();
        if (!rsa) {
            c.line = 154;
            goto err;
        }
    }
    c.p = *pp;
    c.max = (length == 0) ? 0 : (c.p + length);
    if (!asn1_GetSequence((int *)&c, &length)) {
        c.line = 157;
        goto err;
    }
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 158;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[3] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 164;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[4] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    ASN1_STRING_free((void **)os);
    os = 0;
    if (!asn1_Finish((int *)&c)) {
        c.line = 174;
        goto err;
    }
    *pp = c.p;
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (rsa && (!out_pp || *out_pp != rsa))
        RSA_free(rsa);
    if (os)
        ASN1_STRING_free((void **)os);
    return 0;
}

/* 0x0001ACC4: RSA public decrypt / unpad (PKCS#1 v1.5 type-1 or no-padding). */
int RSA_eay_public_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1;

    BN_init(bn_in);
    BN_init(bn_out);
    ctx = BN_CTX_new();
    if (!ctx)
        goto done;
    ksz = ((int)BN_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !BN_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (BN_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if (rsa[13] == 0u && (rsa[12] & 2u)) {
        unsigned int *mont = (unsigned int *)BN_MONT_CTX_new();
        if (!mont)
            goto cleanup;
        if (!BN_MONT_CTX_set(mont, (unsigned int *)rsa[3], ctx)) {
            BN_MONT_CTX_free(mont);
            goto cleanup;
        }
        if (rsa[13] == 0u) {
            if (SMC_Obtain_Semaphore(&g_ncs_sem1_fdf0, -1) != 0)
                return -1;
            if (rsa[13] == 0u) {
                rsa[13] = (unsigned int)mont;
                mont = 0;
            }
            if (SMC_Release_Semaphore(&g_ncs_sem1_fdf0) != 0)
                return -1;
        }
        if (mont)
            BN_MONT_CTX_free(mont);
    }
    {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        if (!mod_exp(bn_out, bn_in, rsa[4], rsa[3], ctx, rsa[13]))
            goto cleanup;
    }
    {
        int n = BN_bn2bin(bn_out, buf);
        switch (pad) {
        case 1:
            rc = RSA_padding_check_PKCS1_type_1(to, ksz, buf, n, ksz);
            break;
        case 3:
            rc = RSA_padding_check_none(to, ksz, buf, n, (unsigned int)ksz);
            break;
        default:
            break;
        }
    }
cleanup:
    BN_CTX_free(ctx);
done:
    BN_clear_free(bn_in);
    BN_clear_free(bn_out);
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001AEF0: RSA private decrypt / unpad (PKCS#1, SSLv23, raw, OAEP). */
int RSA_eay_private_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1, ok, n;

    BN_init(bn_in);
    BN_init(bn_out);
    ctx = BN_CTX_new();
    if (!ctx)
        goto done;
    ksz = ((int)BN_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !BN_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (BN_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if ((rsa[12] & 0x20u) != 0u
        || (rsa[6] && rsa[7] && rsa[8] && rsa[9] && rsa[10])) {
        int (*crt_exp)(unsigned int *, unsigned int *, unsigned int *) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int *))(rsa[2] + 16u);
        ok = crt_exp(bn_out, bn_in, rsa);
    } else {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        ok = mod_exp(bn_out, bn_in, rsa[5], rsa[3], ctx, 0u);
    }
    if (!ok)
        goto cleanup;
    n = BN_bn2bin(bn_out, buf);
    switch (pad) {
    case 1:
        rc = RSA_padding_check_PKCS1_type_2(to, ksz, buf, n, ksz);
        break;
    case 4:
        rc = RSA_padding_check_PKCS1_OAEP(to, ksz, buf, n, ksz, 0, 0);
        break;
    case 2:
        rc = RSA_padding_check_SSLv23(to, ksz, buf, n, ksz);
        break;
    case 3:
        rc = RSA_padding_check_none(to, ksz, buf, n, (unsigned int)ksz);
        break;
    default:
        break;
    }
    if (rc < 0) /* OpenSSL raises its "padding check failed" error here */
        goto cleanup;
cleanup:
    BN_CTX_free(ctx);
done:
    BN_clear_free(bn_in);
    BN_clear_free(bn_out);
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001B9D0: RSA-OAEP unpad message from em[0..em_len-1] into out[0..out_len-1]. */
int RSA_padding_check_PKCS1_OAEP(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num,
               const unsigned char *param, int plen)
{
    int i, dblen, mlen = -1;
    const unsigned char *maskeddb;
    int lzero;
    unsigned char *db = 0, seed[20], phash[20];
    int bad = 0;

    if (--num < 41)
        goto decoding_err;
    lzero = num - em_len;
    if (lzero < 0) {
        bad = 1;
        lzero = 0;
    }
    maskeddb = em - lzero + 20;
    dblen = num - 20;
    if (DMC_Allocate_Memory(g_ncs_fe40, &db, (unsigned int)dblen, 0u) != 0)
        return -1;
    MGF1(seed, 20, maskeddb, dblen);
    for (i = lzero; i < 20; i++)
        seed[i] ^= em[i - lzero];
    MGF1(db, dblen, seed, 20);
    for (i = 0; i < dblen; i++)
        db[i] ^= maskeddb[i];
    if (SHA1(param, (unsigned int)plen, phash) == 0)
        return -1;
    if (memcmp(db, phash, 20u) != 0 || bad)
        goto decoding_err;
    else {
        for (i = 20; i < dblen; i++)
            if (db[i] != 0)
                break;
        if (db[i] != 1 || i >= dblen)
            goto decoding_err;
        else {
            i++;
            mlen = dblen - i;
            if (out_len < mlen)
                mlen = -1;
            else
                memcpy(out, db + i, (unsigned int)mlen);
        }
    }
    if (DMC_Deallocate_Memory(db) != 0)
        g_ncs_fe44 = 2u;
    return mlen;
decoding_err:
    if (db && DMC_Deallocate_Memory(db) != 0)
        g_ncs_fe44 = 2u;
    return -1;
}

int RSA_eay_private_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    unsigned char *buf = 0;
    unsigned int *ctx;
    int mod_len = -1;

    BN_init(f);
    BN_init(r);
    ctx = BN_CTX_new();
    if (ctx != 0) {
        int plen;
        int ok;

        mod_len = ((int)BN_num_bits((unsigned int **)rsa[3]) + 7) / 8;
        if (DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
            goto err;
        switch (pad) {
        case 1:
            plen = RSA_padding_add_PKCS1_type_1(buf, mod_len, in, in_len);
            break;
        case 3:
            plen = copy_if_len_eq(buf, mod_len, in, in_len);
            break;
        default:
            goto err;
        }
        if (plen <= 0 || BN_bin2bn(buf, (unsigned int)mod_len, f) == 0 || BN_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
            goto err;
        if (((rsa[12] & 0x20u) != 0u) ||
            (rsa[6] != 0u && rsa[7] != 0u && rsa[8] != 0u && rsa[9] != 0u && rsa[10] != 0u)) {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int *))(*(unsigned int *)(rsa[2] + 16)))(r, f, rsa);
        } else {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
                r, f, rsa[5], rsa[3], ctx, 0u);
        }
        if (ok != 0) {
            int rbytes = ((int)BN_num_bits((unsigned int **)r) + 7) / 8;
            int wrote = BN_bn2bin(r, out + mod_len - rbytes);
            int i;

            for (i = 0; i < mod_len - wrote; i++)
                out[i] = 0u;
            goto done;
        }
    err:
        mod_len = -1;
    done:
        BN_CTX_free(ctx);
    }
    BN_clear_free(r);
    BN_clear_free(f);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_fe44 = 2u;
    return mod_len;
}

int RSA_eay_public_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    int i, j, k, mod_len = 0, ret = -1;
    unsigned char *buf = 0;
    unsigned int *ctx;

    BN_init(f);
    BN_init(r);
    ctx = BN_CTX_new();
    if (ctx == 0)
        goto err;
    mod_len = ((int)BN_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
        goto err;
    switch (pad) {
    case 1:
        i = RSA_padding_add_PKCS1_type_2(buf, mod_len, in, in_len);
        break;
    case 4:
        i = RSA_padding_add_PKCS1_OAEP(buf, mod_len, in, in_len, 0, 0);
        break;
    case 3:
        i = copy_if_len_eq(buf, mod_len, in, in_len);
        break;
    default:
        goto err;
    }
    if (i <= 0 || BN_bin2bn(buf, (unsigned int)mod_len, f) == 0 || BN_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
        goto err;
    if (rsa[13] == 0u && (rsa[12] & 2u) != 0u) {
        unsigned int *mont = BN_MONT_CTX_new();

        if (mont == 0)
            goto err;
        if (BN_MONT_CTX_set(mont, (unsigned int *)rsa[3], ctx) == 0) {
            BN_MONT_CTX_free(mont);
            goto err;
        }
        if (rsa[13] == 0u) {
            if (SMC_Obtain_Semaphore(&g_ncs_sem1_fdf0, -1) != 0)
                return -1;
            if (rsa[13] == 0u) {
                rsa[13] = (unsigned int)mont;
                mont = 0;
            }
            if (SMC_Release_Semaphore(&g_ncs_sem1_fdf0) != 0)
                return -1;
        }
        if (mont != 0)
            BN_MONT_CTX_free(mont);
    }
    if (((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
            r, f, rsa[4], rsa[3], ctx, rsa[13]) == 0)
        goto err;
    j = ((int)BN_num_bits((unsigned int **)r) + 7) / 8;
    i = BN_bn2bin(r, out + mod_len - j);
    for (k = 0; k < mod_len - i; k++)
        out[k] = 0u;
    ret = mod_len;
err:
    if (ctx != 0)
        BN_CTX_free(ctx);
    BN_clear_free(f);
    BN_clear_free(r);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

int RSA_eay_mod_exp(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw)
{
    struct NcsBn *out = (struct NcsBn *)out_raw;
    struct NcsBn *in = (struct NcsBn *)in_raw;
    struct NcsRsa *rsa = (struct NcsRsa *)rsa_raw;
    struct NcsBn r1;
    struct NcsBn m1;
    struct NcsBn prf;
    unsigned int *ctx;
    int ok = 0;

    BN_init(&m1);
    BN_init(&r1);
    BN_init(&prf);
    ctx = BN_CTX_new();
    if (ctx == 0)
        goto out;
    if ((rsa->flags & 4u) != 0u) {
        if (rsa->mont_p == 0) {
            struct NcsMont *mont = (struct NcsMont *)BN_MONT_CTX_new();

            if (mont == 0)
                goto out;
            if (BN_MONT_CTX_set((unsigned int *)mont, (unsigned int *)rsa->p, ctx) == 0) {
                BN_MONT_CTX_free((unsigned int *)mont);
                goto out;
            }
            if (rsa->mont_p == 0) {
                if (SMC_Obtain_Semaphore(&g_ncs_sem1_fdf0, -1) != 0)
                    return 0;
                if (rsa->mont_p == 0) {
                    rsa->mont_p = mont;
                    mont = 0;
                }
                if (SMC_Release_Semaphore(&g_ncs_sem1_fdf0) != 0)
                    return 0;
            }
            if (mont != 0)
                BN_MONT_CTX_free((unsigned int *)mont);
        }
        if (rsa->mont_q == 0) {
            struct NcsMont *mont = (struct NcsMont *)BN_MONT_CTX_new();

            if (mont == 0)
                goto out;
            if (BN_MONT_CTX_set((unsigned int *)mont, (unsigned int *)rsa->q, ctx) == 0) {
                BN_MONT_CTX_free((unsigned int *)mont);
                goto out;
            }
            if (rsa->mont_q == 0) {
                if (SMC_Obtain_Semaphore(&g_ncs_sem1_fdf0, -1) != 0)
                    return 0;
                if (rsa->mont_q == 0) {
                    rsa->mont_q = mont;
                    mont = 0;
                }
                if (SMC_Release_Semaphore(&g_ncs_sem1_fdf0) != 0)
                    return 0;
            }
            if (mont != 0)
                BN_MONT_CTX_free((unsigned int *)mont);
        }
    }
    if (BN_div(0, &r1, in, rsa->q, ctx) != 0 &&
        rsa->meth->bn_mod_exp(&m1, &r1, rsa->dmq1, rsa->q, ctx, rsa->mont_q) != 0 &&
        BN_div(0, &r1, in, rsa->p, ctx) != 0 &&
        rsa->meth->bn_mod_exp(out, &r1, rsa->dmp1, rsa->p, ctx, rsa->mont_p) != 0 &&
        BN_sub(out, out, &m1) != 0 &&
        (out->neg == 0 || BN_add(out, out, rsa->p) != 0) &&
        BN_mul(&r1, out, rsa->iqmp, ctx) != 0 &&
        BN_div(0, out, &r1, rsa->p, ctx) != 0 &&
        (out->neg == 0 || BN_add(out, out, rsa->p) != 0) &&
        BN_mul(&r1, out, rsa->q, ctx) != 0 &&
        BN_add(out, &r1, &m1) != 0) {
        if (rsa->e == 0 || rsa->n == 0) {
            ok = 1;
        } else if (rsa->meth->bn_mod_exp(&prf, out, rsa->e, rsa->n, ctx, 0) != 0) {
            if (BN_cmp(in, &prf) == 0 ||
                rsa->meth->bn_mod_exp(out, in, rsa->d, rsa->n, ctx, 0) != 0)
                ok = 1;
        }
    }
out:
    BN_clear_free(&m1);
    BN_clear_free(&r1);
    BN_clear_free(&prf);
    BN_CTX_free((struct NcsBnCtx *)ctx);
    return ok;
}

/* 0x000187C4: DER-decode RSA private key (version + 8 bigints) SEQUENCE. */
unsigned int *d2i_RSAPrivateKey(unsigned int **out_pp, const unsigned char **pp, int length)
{
    unsigned int *rsa;
    struct Asn1Ctx c;
    unsigned int *os = 0;

    c.q = *pp;
    c.error = -1;
    c.pp = pp;
    if (!out_pp || !(rsa = *out_pp)) {
        rsa = RSA_new();
        if (!rsa) {
            c.line = 219;
            goto err;
        }
    }
    c.p = *pp;
    c.max = (length == 0) ? 0 : (c.p + length);
    if (!asn1_GetSequence((int *)&c, &length)) {
        c.line = 222;
        goto err;
    }
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 223;
        goto err;
    }
    c.slen -= (c.p - c.q);
    if (os[0] == 0u)
        rsa[1] = 0u;
    else
        rsa[1] = ((unsigned char *)os[2])[0];
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 232;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[3] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 238;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[4] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 244;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[5] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[5]);
    if (!rsa[5])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 250;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[6] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[6]);
    if (!rsa[6])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 256;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[7] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[7]);
    if (!rsa[7])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 262;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[8] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[8]);
    if (!rsa[8])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 268;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[9] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[9]);
    if (!rsa[9])
        goto err;
    c.q = c.p;
    if (!d2i_ASN1_INTEGER(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 274;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[10] = (unsigned int)BN_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[10]);
    if (!rsa[10])
        goto err;
    ASN1_STRING_free((void **)os);
    os = 0;
    if (!asn1_Finish((int *)&c)) {
        c.line = 284;
        goto err;
    }
    *pp = c.p;
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (rsa && (!out_pp || *out_pp != rsa))
        RSA_free(rsa);
    if (os)
        ASN1_STRING_free((void **)os);
    return 0;
}

