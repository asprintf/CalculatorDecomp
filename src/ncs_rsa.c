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

int rsa_size(unsigned int *obj)
{
    return ((int)bn_num_bits((unsigned int **)obj[3]) + 7) / 8;
}

/* 0x0001B8B0: right-align src into zero-padded dst, recording err_val in g_ncs_fe44. */
int rsa_pad_none_right_align(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val)
{
    g_ncs_fe44 = err_val;
    if (src_len > dst_len)
        return -1;
    memset(dst, 0, (unsigned int)(dst_len - src_len));
    memcpy_thunk(dst + (dst_len - src_len), src, (unsigned int)src_len);
    return dst_len;
}

int rsa_pub_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[0])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_priv_encrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[2])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_priv_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[3])(a0, a1, a2, (unsigned int)a3, a4);
}

int rsa_pub_decrypt_vt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4)
{
    return ((Vt5Fn)((unsigned int *)a3[2])[1])(a0, a1, a2, (unsigned int)a3, a4);
}

/* 0x0001B5B8: PKCS#1 v1.5 type-2 unpad with SSL rollback check. */
int pkcs1_check_type2_sslv23(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B660: PKCS#1 v1.5 type-2 unpad. */
int pkcs1_check_type2(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B6E0: PKCS#1 v1.5 type-1 unpad (0xFF padding). */
int pkcs1_check_type1(unsigned char *to, int tlen, const unsigned char *from, int flen, int num)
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
    memcpy_thunk(to, p, (unsigned int)r);
    return r;
}

/* 0x0001B798: PKCS#1 v1.5 type-2 pad (random non-zero bytes via ncs_rand_bytes_stub). */
int pkcs1_add_type2(unsigned char *to, int tlen, const unsigned char *from, int flen)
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
    if (ncs_rand_bytes_stub(p, pad_len) <= 0)
        return 0;
    for (i = 0; i < pad_len; i++) {
        if (*p == '\0')
            do {
                if (ncs_rand_bytes_stub(p, 1) <= 0)
                    return 0;
            } while (*p == '\0');
        p++;
    }
    *p++ = 0;
    memcpy_thunk(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B844: PKCS#1 v1.5 type-1 pad (0xFF bytes). */
int pkcs1_add_type1(unsigned char *to, int tlen, const unsigned char *from, int flen)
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
    memcpy_thunk(p, from, (unsigned int)flen);
    return 1;
}

/* 0x0001B908: MGF1 mask generation using digest stubs (18368/18370/18378). */
int oaep_mgf1(unsigned char *mask, int len, const unsigned char *seed, int seedlen)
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
        ncs_sha1_init_stub(ctx);
        ncs_sha1_update_stub(ctx, seed, (unsigned int)seedlen);
        ncs_sha1_update_stub(ctx, cnt, 4u);
        if (out + 20 <= len) {
            ncs_sha1_final_stub(ctx, mask + out);
            out += 20;
        } else {
            ncs_sha1_final_stub(ctx, md);
            memcpy_thunk(mask + out, md, (unsigned int)(len - out));
            out = len;
        }
    }
    return 0;
}

/* 0x00018E70: release refcounted NCS object and its 8 child bigints. */
void rsa_free(unsigned int *obj)
{
    int r;

    if (!obj)
        return;
    r = ncs_add_lock((int *)&obj[11], -1, 2);
    if (r > 0)
        return;
    {
        int (*cleanup)(unsigned int *) = *(int (**)(unsigned int *))(obj[2] + 28u);
        if (cleanup) {
            if (!cleanup(obj))
                return;
        }
    }
    if (obj[3]) bn_clear_free((unsigned int *)obj[3]);
    if (obj[4]) bn_clear_free((unsigned int *)obj[4]);
    if (obj[5]) bn_clear_free((unsigned int *)obj[5]);
    if (obj[6]) bn_clear_free((unsigned int *)obj[6]);
    if (obj[7]) bn_clear_free((unsigned int *)obj[7]);
    if (obj[8]) bn_clear_free((unsigned int *)obj[8]);
    if (obj[9]) bn_clear_free((unsigned int *)obj[9]);
    if (obj[10]) bn_clear_free((unsigned int *)obj[10]);
    if (obj[16]) {
        if (DMC_Deallocate_Memory((void *)(obj[16])) != 0)
            g_ncs_fe44 = 2u;
    }
    if (DMC_Deallocate_Memory((void *)(obj)) != 0)
        g_ncs_fe44 = 2u;
}

/* 0x00018F74: allocate and initialize a 68-byte NCS object with vtable 0x22310. */
unsigned int *rsa_new(void)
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

/* 0x00018074: parse key, allocate output buffer, run rsa_priv_encrypt_vt, free key. */
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    void *buf = 0;
    int rc;

    g_ncs_fe44 = err;
    rsa_d2i_priv_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        unsigned int sz = (unsigned int)rsa_size((unsigned int *)key) + 1u;
        rc = DMC_Allocate_Memory(
            g_ncs_fe40, &buf, sz, 0u);
        if (rc == 0) {
            int n = rsa_priv_encrypt_vt(a2, a1, (unsigned int)buf, (unsigned int *)key, 1u);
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
        rsa_free((unsigned int *)key);
    return rc;
}

/* 0x00018654: measure and DER-encode a 2-bigint SEQUENCE (p, q). */
int rsa_i2d_pub_key_seq(const unsigned int *obj, unsigned char **pp)
{
    struct NcsBn *bs[2];
    int i, len = 0, max_len = 0, ret;

    if (!obj)
        return 0;
    bs[0] = (struct NcsBn *)obj[3];
    bs[1] = (struct NcsBn *)obj[4];
    for (i = 0; i < 2; i++) {
        int bits = (int)bn_num_bits((unsigned int **)bs[i]);
        int bytes = bits ? (bits / 8 + 1) : 0;
        if (bytes > max_len)
            max_len = bytes;
        len += asn1_object_size(0, bytes, bs[i]->neg ? 0x102 : 2);
    }
    ret = asn1_object_size(1, len, 16);
    if (pp) {
        unsigned char *p = *pp;
        struct Asn1Int a;
        asn1_put_object(&p, 1, len, 16, 0);
        a.type = 2;
        if (DMC_Allocate_Memory(
                g_ncs_fe40, &a.data, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 2; i++) {
            a.length = bn_bn2bin((const unsigned int *)bs[i], a.data);
            asn1_i2d_int(&a, &p);
        }
        if (DMC_Deallocate_Memory(a.data) != 0)
            g_ncs_fe44 = 2u;
        *pp = p;
    }
    return ret;
}

/* 0x0001BBA4: RSA-OAEP encode message into em[0..em_len-1]. */
int oaep_pad(unsigned char *to, int tlen, const unsigned char *from, int flen,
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
    if (ncs_sha1_stub(param, (unsigned int)plen, db) == 0)
        return 0;
    memset(db + 20, 0, (unsigned int)(emlen - flen - 41));
    db[emlen - flen - 21] = 1;
    memcpy_thunk(db + emlen - flen - 20, from, (unsigned int)flen);
    if (ncs_rand_bytes_stub(seed, 20) <= 0)
        return 0;
    oaep_mgf1(dbmask, emlen - 20, seed, 20);
    for (i = 0; i < emlen - 20; i++)
        db[i] ^= dbmask[i];
    oaep_mgf1(seedmask, 20, db, emlen - 20);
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

    rsa_d2i_pub_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key && sig_len == (unsigned int)rsa_size((unsigned int *)key)
        && DMC_Allocate_Memory(
               g_ncs_fe40, &buf, sig_len, 0u) == 0) {
        int n = rsa_pub_decrypt_vt(sig_len, sig, (unsigned int)buf, (unsigned int *)key, 1u);
        if (n > 0) {
            p = buf;
            seq = ncs_d2i_x509_sig_stub(0, &p, n);
            if (seq) {
                int alg = ncs_obj_obj2nid_stub(*(void **)seq[0]);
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
        rsa_free((unsigned int *)key);
    return rc;
free_seq:
    ncs_x509_sig_free_nop(seq);
    goto done;
}

/* 0x00018160: DER-wrap digest in DigestInfo and sign with RSA private key. */
int rsa_sign_digest_info(int nid, const void *digest, int digest_len,
                 void **out_buf, int *out_len, const void *key_data, unsigned short key_len)
{
    void *key = 0;
    unsigned char *p, *buf = 0;
    int rc = -5255;

    rsa_d2i_priv_key((unsigned int **)&key, (const unsigned char **)&key_data, (int)key_len);
    if (key) {
        struct { struct { void *algorithm; void *parameter; } *algor; void *digest; } sig;
        struct { int type; void *ptr; } parameter;
        int i, j;
        struct { void *algorithm; void *parameter; } algor;
        struct { int length; int type; unsigned char *data; int flags; } md;
        sig.algor = &algor;
        sig.algor->algorithm = (void *)ncs_obj_nid2obj_stub(nid);
        if (sig.algor->algorithm != 0 && *(unsigned int *)((unsigned char *)sig.algor->algorithm + 12) != 0u) {
            parameter.type = 5;
            parameter.ptr = 0;
            sig.algor->parameter = &parameter;
            sig.digest = &md;
            md.data = (unsigned char *)digest;
            md.length = digest_len;
            i = ncs_i2d_x509_sig_stub(&sig, 0);
            j = rsa_size((unsigned int *)key);
            if (j - 10 > i) {
                rc = DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)j + 1u, 0u);
                if (rc == 0) {
                    p = buf;
                    ncs_i2d_x509_sig_stub(&sig, &p);
                    i = rsa_priv_encrypt_vt((unsigned int)i, (unsigned int)buf, (unsigned int)buf, (unsigned int *)key, 1u);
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
        rsa_free((unsigned int *)key);
    return rc;
}

/* 0x00018488: measure and DER-encode an RSA private key SEQUENCE (version + 8 bigints). */
int rsa_i2d_priv_key(const unsigned int *obj, unsigned char **pp)
{
    const struct NcsRsa *rsa = (const struct NcsRsa *)obj;
    struct NcsBn *bs[8];
    struct Asn1Int a;
    unsigned char ver;
    int i, max_len = 0, len, ret;

    if (!rsa)
        return 0;
    bs[0] = rsa->n;
    bs[1] = rsa->e;
    bs[2] = rsa->d;
    bs[3] = rsa->p;
    bs[4] = rsa->q;
    bs[5] = rsa->dmp1;
    bs[6] = rsa->dmq1;
    bs[7] = rsa->iqmp;
    a.length = 1;
    a.type = 2;
    a.data = &ver;
    ver = (unsigned char)(rsa->version & 0x7Fu);
    len = (int)asn1_i2d_int(&a, 0);
    for (i = 0; i < 8; i++) {
        int bits = (int)bn_num_bits((unsigned int **)bs[i]);
        int bytes = bits ? (bits / 8 + 1) : 0;
        if (bytes > max_len)
            max_len = bytes;
        len += asn1_object_size(0, bytes, bs[i]->neg ? 0x102 : 2);
    }
    ret = asn1_object_size(1, len, 16);
    if (pp) {
        unsigned char *p = *pp;
        asn1_put_object(&p, 1, len, 16, 0);
        asn1_i2d_int(&a, &p);
        if (DMC_Allocate_Memory(
                g_ncs_fe40, &a.data, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 8; i++) {
            a.length = bn_bn2bin((const unsigned int *)bs[i], a.data);
            asn1_i2d_int(&a, &p);
        }
        if (DMC_Deallocate_Memory(a.data) != 0)
            g_ncs_fe44 = 2u;
        *pp = p;
    }
    return ret;
}

/* 0x00018C1C: DER-decode RSA public key (n, e) SEQUENCE. */
unsigned int *rsa_d2i_pub_key(unsigned int **out_pp, const unsigned char **pp, int length)
{
    unsigned int *rsa;
    struct Asn1Ctx c;
    unsigned int *os = 0;

    c.q = *pp;
    c.error = -1;
    c.pp = pp;
    if (!out_pp || !(rsa = *out_pp)) {
        rsa = rsa_new();
        if (!rsa) {
            c.line = 154;
            goto err;
        }
    }
    c.p = *pp;
    c.max = (length == 0) ? 0 : (c.p + length);
    if (!asn1_get_sequence_hdr((int *)&c, &length)) {
        c.line = 157;
        goto err;
    }
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 158;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[3] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 164;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[4] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    nu_free_pair_192d4((void **)os);
    os = 0;
    if (!asn1_const_check_len((int *)&c)) {
        c.line = 174;
        goto err;
    }
    *pp = c.p;
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (rsa && (!out_pp || *out_pp != rsa))
        rsa_free(rsa);
    if (os)
        nu_free_pair_192d4((void **)os);
    return 0;
}

/* 0x0001ACC4: RSA public decrypt / unpad (PKCS#1 v1.5 type-1 or no-padding). */
int rsa_pub_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1;

    zero_20_bytes(bn_in);
    zero_20_bytes(bn_out);
    ctx = Ncs_BnCtx_New();
    if (!ctx)
        goto done;
    ksz = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !bn_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (bn_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
        goto cleanup;
    if (rsa[13] == 0u && (rsa[12] & 2u)) {
        unsigned int *mont = (unsigned int *)Ncs_MontCtx_New();
        if (!mont)
            goto cleanup;
        if (!bn_mont_ctx_set(mont, (unsigned int *)rsa[3], ctx)) {
            bn_mont_ctx_free(mont);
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
            bn_mont_ctx_free(mont);
    }
    {
        int (*mod_exp)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int) =
            *(int (**)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(rsa[2] + 20u);
        if (!mod_exp(bn_out, bn_in, rsa[4], rsa[3], ctx, rsa[13]))
            goto cleanup;
    }
    {
        int n = bn_bn2bin(bn_out, buf);
        switch (pad) {
        case 1:
            rc = pkcs1_check_type1(to, ksz, buf, n, ksz);
            break;
        case 3:
            rc = rsa_pad_none_right_align(to, ksz, buf, n, (unsigned int)ksz);
            break;
        default:
            break;
        }
    }
cleanup:
    ncs_bn_ctx_free(ctx);
done:
    bn_clear_free(bn_in);
    bn_clear_free(bn_out);
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001AEF0: RSA private decrypt / unpad (PKCS#1, SSLv23, raw, OAEP). */
int rsa_priv_decrypt(int flen, const unsigned char *from, unsigned char *to, unsigned int *rsa, int pad)
{
    unsigned int bn_in[5], bn_out[5];
    unsigned int *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1, ok;

    zero_20_bytes(bn_in);
    zero_20_bytes(bn_out);
    ctx = Ncs_BnCtx_New();
    if (!ctx)
        goto done;
    ksz = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(
            g_ncs_fe40, &buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !bn_bin2bn(from, flen, bn_in))
        goto cleanup;
    if (bn_ucmp(bn_in, (const unsigned int *)rsa[3]) >= 0)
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
    if (ok) {
        int n = bn_bn2bin(bn_out, buf);
        switch (pad) {
        case 1: rc = pkcs1_check_type2(to, ksz, buf, n, ksz); break;
        case 4: rc = oaep_unpad(to, ksz, buf, n, ksz, 0, 0); break;
        case 2: rc = pkcs1_check_type2_sslv23(to, ksz, buf, n, ksz); break;
        case 3: rc = rsa_pad_none_right_align(to, ksz, buf, n, (unsigned int)ksz); break;
        default: rc = -1; break;
        }
    }
cleanup:
    ncs_bn_ctx_free(ctx);
done:
    bn_clear_free(bn_in);
    bn_clear_free(bn_out);
    if (buf && DMC_Deallocate_Memory((void *)(buf)) != 0)
        g_ncs_fe44 = 2u;
    return rc;
}

/* 0x0001B9D0: RSA-OAEP unpad message from em[0..em_len-1] into out[0..out_len-1]. */
int oaep_unpad(unsigned char *out, int out_len, const unsigned char *em, int em_len, int num,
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
    oaep_mgf1(seed, 20, maskeddb, dblen);
    for (i = lzero; i < 20; i++)
        seed[i] ^= em[i - lzero];
    oaep_mgf1(db, dblen, seed, 20);
    for (i = 0; i < dblen; i++)
        db[i] ^= maskeddb[i];
    if (ncs_sha1_stub(param, (unsigned int)plen, phash) == 0)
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
                memcpy_thunk(out, db + i, (unsigned int)mlen);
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

int rsa_priv_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    unsigned char *buf = 0;
    unsigned int *ctx;
    int mod_len = -1;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx != 0) {
        int plen;
        int ok;

        mod_len = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
        if (DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
            goto err;
        switch (pad) {
        case 1:
            plen = pkcs1_add_type1(buf, mod_len, in, in_len);
            break;
        case 3:
            plen = copy_if_len_eq(buf, mod_len, in, in_len);
            break;
        default:
            goto err;
        }
        if (plen <= 0 || bn_bin2bn(buf, (unsigned int)mod_len, f) == 0 || bn_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
            goto err;
        if (((rsa[12] & 0x20u) != 0u) ||
            (rsa[6] != 0u && rsa[7] != 0u && rsa[8] != 0u && rsa[9] != 0u && rsa[10] != 0u)) {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int *))(*(unsigned int *)(rsa[2] + 16)))(r, f, rsa);
        } else {
            ok = ((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
                r, f, rsa[5], rsa[3], ctx, 0u);
        }
        if (ok != 0) {
            int rbytes = ((int)bn_num_bits((unsigned int **)r) + 7) / 8;
            int wrote = bn_bn2bin(r, out + mod_len - rbytes);
            int i;

            for (i = 0; i < mod_len - wrote; i++)
                out[i] = 0u;
            goto done;
        }
    err:
        mod_len = -1;
    done:
        ncs_bn_ctx_free(ctx);
    }
    bn_clear_free(r);
    bn_clear_free(f);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_fe44 = 2u;
    return mod_len;
}

int rsa_pub_encrypt(int in_len, const unsigned char *in, unsigned char *out, unsigned int *rsa, int pad)
{
    unsigned int f[5];
    unsigned int r[5];
    int i, j, k, mod_len = 0, ret = -1;
    unsigned char *buf = 0;
    unsigned int *ctx;

    zero_20_bytes(f);
    zero_20_bytes(r);
    ctx = Ncs_BnCtx_New();
    if (ctx == 0)
        goto err;
    mod_len = ((int)bn_num_bits((unsigned int **)rsa[3]) + 7) / 8;
    if (DMC_Allocate_Memory(g_ncs_fe40, &buf, (unsigned int)mod_len, 0u) != 0)
        goto err;
    switch (pad) {
    case 1:
        i = pkcs1_add_type2(buf, mod_len, in, in_len);
        break;
    case 4:
        i = oaep_pad(buf, mod_len, in, in_len, 0, 0);
        break;
    case 3:
        i = copy_if_len_eq(buf, mod_len, in, in_len);
        break;
    default:
        goto err;
    }
    if (i <= 0 || bn_bin2bn(buf, (unsigned int)mod_len, f) == 0 || bn_ucmp(f, (const unsigned int *)rsa[3]) >= 0)
        goto err;
    if (rsa[13] == 0u && (rsa[12] & 2u) != 0u) {
        unsigned int *mont = Ncs_MontCtx_New();

        if (mont == 0)
            goto err;
        if (bn_mont_ctx_set(mont, (unsigned int *)rsa[3], ctx) == 0) {
            bn_mont_ctx_free(mont);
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
            bn_mont_ctx_free(mont);
    }
    if (((int (*)(unsigned int *, unsigned int *, unsigned int, unsigned int, unsigned int *, unsigned int))(*(unsigned int *)(rsa[2] + 20)))(
            r, f, rsa[4], rsa[3], ctx, rsa[13]) == 0)
        goto err;
    j = ((int)bn_num_bits((unsigned int **)r) + 7) / 8;
    i = bn_bn2bin(r, out + mod_len - j);
    for (k = 0; k < mod_len - i; k++)
        out[k] = 0u;
    ret = mod_len;
err:
    if (ctx != 0)
        ncs_bn_ctx_free(ctx);
    bn_clear_free(f);
    bn_clear_free(r);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

int rsa_crt_mod_exp(unsigned int *out_raw, unsigned int *in_raw, unsigned int *rsa_raw)
{
    struct NcsBn *out = (struct NcsBn *)out_raw;
    struct NcsBn *in = (struct NcsBn *)in_raw;
    struct NcsRsa *rsa = (struct NcsRsa *)rsa_raw;
    unsigned int r1[5];
    unsigned int m1[5];
    unsigned int prf[5];
    unsigned int *ctx;
    int ok = 0;

    zero_20_bytes(m1);
    zero_20_bytes(r1);
    zero_20_bytes(prf);
    ctx = Ncs_BnCtx_New();
    if (ctx == 0)
        goto out;
    if ((rsa->flags & 4u) != 0u) {
        if (rsa->mont_p == 0) {
            struct NcsMont *mont = (struct NcsMont *)Ncs_MontCtx_New();

            if (mont == 0)
                goto out;
            if (bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)rsa->p, ctx) == 0) {
                bn_mont_ctx_free((unsigned int *)mont);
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
                bn_mont_ctx_free((unsigned int *)mont);
        }
        if (rsa->mont_q == 0) {
            struct NcsMont *mont = (struct NcsMont *)Ncs_MontCtx_New();

            if (mont == 0)
                goto out;
            if (bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)rsa->q, ctx) == 0) {
                bn_mont_ctx_free((unsigned int *)mont);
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
                bn_mont_ctx_free((unsigned int *)mont);
        }
    }
    if (bn_div(0, r1, (unsigned int *)in, (unsigned int *)rsa->q, ctx) != 0 &&
        rsa->meth->bn_mod_exp((struct NcsBn *)m1, (struct NcsBn *)r1, rsa->dmq1, rsa->q, ctx, rsa->mont_q) != 0 &&
        bn_div(0, r1, (unsigned int *)in, (unsigned int *)rsa->p, ctx) != 0 &&
        rsa->meth->bn_mod_exp(out, (struct NcsBn *)r1, rsa->dmp1, rsa->p, ctx, rsa->mont_p) != 0 &&
        bn_sub((unsigned int *)out, (unsigned int *)out, m1) != 0 &&
        (out->neg == 0 || bn_add((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        bn_mul(r1, (const unsigned int *)out, (const unsigned int *)rsa->iqmp, (struct Stream8 *)ctx) != 0 &&
        bn_div(0, (unsigned int *)out, r1, (unsigned int *)rsa->p, ctx) != 0 &&
        (out->neg == 0 || bn_add((unsigned int *)out, (const unsigned int *)out, (const unsigned int *)rsa->p) != 0) &&
        bn_mul(r1, (const unsigned int *)out, (const unsigned int *)rsa->q, (struct Stream8 *)ctx) != 0 &&
        bn_add((unsigned int *)out, r1, m1) != 0) {
        if (rsa->e == 0 || rsa->n == 0) {
            ok = 1;
        } else if (rsa->meth->bn_mod_exp((struct NcsBn *)prf, out, rsa->e, rsa->n, ctx, 0) != 0) {
            if (bn_cmp((const unsigned int *)in, prf) == 0 ||
                rsa->meth->bn_mod_exp(out, in, rsa->d, rsa->n, ctx, 0) != 0)
                ok = 1;
        }
    }
out:
    bn_clear_free(m1);
    bn_clear_free(r1);
    bn_clear_free(prf);
    ncs_bn_ctx_free(ctx);
    return ok;
}

/* 0x000187C4: DER-decode RSA private key (version + 8 bigints) SEQUENCE. */
unsigned int *rsa_d2i_priv_key(unsigned int **out_pp, const unsigned char **pp, int length)
{
    unsigned int *rsa;
    struct Asn1Ctx c;
    unsigned int *os = 0;

    c.q = *pp;
    c.error = -1;
    c.pp = pp;
    if (!out_pp || !(rsa = *out_pp)) {
        rsa = rsa_new();
        if (!rsa) {
            c.line = 219;
            goto err;
        }
    }
    c.p = *pp;
    c.max = (length == 0) ? 0 : (c.p + length);
    if (!asn1_get_sequence_hdr((int *)&c, &length)) {
        c.line = 222;
        goto err;
    }
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 223;
        goto err;
    }
    c.slen -= (c.p - c.q);
    if (os[0] == 0u)
        rsa[1] = 0u;
    else
        rsa[1] = ((unsigned char *)os[2])[0];
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 232;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[3] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[3]);
    if (!rsa[3])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 238;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[4] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[4]);
    if (!rsa[4])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 244;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[5] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[5]);
    if (!rsa[5])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 250;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[6] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[6]);
    if (!rsa[6])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 256;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[7] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[7]);
    if (!rsa[7])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 262;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[8] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[8]);
    if (!rsa[8])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 268;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[9] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[9]);
    if (!rsa[9])
        goto err;
    c.q = c.p;
    if (!asn1_d2i_int(&os, (const char **)&c.p, (unsigned int)c.slen)) {
        c.line = 274;
        goto err;
    }
    c.slen -= (c.p - c.q);
    rsa[10] = (unsigned int)bn_bin2bn((const unsigned char *)os[2], (int)os[0], (unsigned int *)rsa[10]);
    if (!rsa[10])
        goto err;
    nu_free_pair_192d4((void **)os);
    os = 0;
    if (!asn1_const_check_len((int *)&c)) {
        c.line = 284;
        goto err;
    }
    *pp = c.p;
    if (out_pp)
        *out_pp = rsa;
    return rsa;
err:
    if (rsa && (!out_pp || *out_pp != rsa))
        rsa_free(rsa);
    if (os)
        nu_free_pair_192d4((void **)os);
    return 0;
}

