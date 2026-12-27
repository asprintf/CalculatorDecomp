/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
#include "libc.h"
/* NCS ASN.1 DER/INTEGER codec (0x000192D4..0x0001A068). */

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe44;
extern unsigned int g_ncs_fe48[];
extern unsigned int g_ncs_sem3_fdc8[];
extern const unsigned char g_asn1_len_lut[];
extern unsigned int g_var_22408[];
extern int copy_if_len_eq(unsigned char *out, int out_len, const unsigned char *in, int in_len);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int Dyn_Deallocate(void *block);
extern void *ncs_crypto_malloc(unsigned int size);
extern void ncs_crypto_free(void *ptr);
extern void ncs_err_put_error(int lib, int func, int reason, int file, unsigned int line);
extern void zero_20_bytes(void *p);
extern void *nu_alloc_zero_8(unsigned int size);
extern void nu_free_pair_192d4(void **p);
extern int ncs_sha1_stub(const unsigned char *d, unsigned int n, unsigned char *md);
extern int ncs_rand_bytes_stub(unsigned char *buf, int num);
extern void ncs_lock(int mode, int type);
extern void *ncs_default_rsa_meth_get(void);
extern int ncs_rsa_meth_init(void *rsa);
extern int ncs_rsa_meth_finish(void *rsa);
extern int ncs_bn_ctx_get_stub(void);
extern void ncs_bn_ctx_end(void *ctx);
extern unsigned int *Ncs_BnCtx_New(void);
extern void ncs_bn_ctx_free(unsigned int *ctx);
extern void ncs_stream_push(void *s);
extern int *ncs_bn_ctx_get(void *s);
extern unsigned int *bn_new(void);
extern void bn_free(unsigned int *bn);
extern void bn_clear_free(unsigned int *bn);
extern unsigned int bn_num_bits(unsigned int **bn);
extern int bn_bn2bin(const unsigned int *bn, unsigned char *to);
extern unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret);
extern int bn_ucmp(const unsigned int *a, const unsigned int *b);
extern int bn_copy(unsigned int *a, const unsigned int *b);
extern int bn_add(unsigned int *r, unsigned int *a, unsigned int *b);
extern int bn_sub(unsigned int *r, unsigned int *a, unsigned int *b);
extern int bn_mul(unsigned int *r, const unsigned int *a, const unsigned int *b, void *ctx);
extern int bn_div(void *dv, unsigned int *rm, unsigned int *num, unsigned int *div, unsigned int *ctx);
extern int bn_mod_mul(unsigned int *r, unsigned int *a, unsigned int *b, unsigned int *m, unsigned int *ctx);
extern int bn_mod_norm(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx);
extern int bn_mod_mul_montgomery(unsigned int *r, unsigned int *a, unsigned int *b, unsigned int *mont, unsigned int *ctx);
extern int bn_from_montgomery(unsigned int *dst, int src, unsigned int *mont, unsigned int *ctx);
extern int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
extern void bn_mont_ctx_free(unsigned int *ctx);
extern void *Ncs_MontCtx_New(void);
extern unsigned int *bn_mod_inverse(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx);
extern int bn_get_word_signed(unsigned int **bn);
extern int bn_sub_word(unsigned int *bn, unsigned int w);
extern int bn_set_word(unsigned int *bn, unsigned int w);
extern int asn1_object_size(unsigned int a0, unsigned int len, unsigned int tag);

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

int asn1_check_eoc(unsigned char **pp, int n);
void *asn1_string_new_type(int a1);
int asn1_const_check_len(int *node);
int asn1_string_set(unsigned int *str, const char *src, int len);
void asn1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class);
int asn1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len);
struct Asn1Int {
    int length;
    int type;
    unsigned char *data;
};

int asn1_int_set_long(struct Asn1Int *a, int v);
int asn1_get_sequence_hdr(int *ctx, int *rem);
int *asn1_string_dup(const int *src);
int *bn_to_asn1_int(const unsigned int *bn, int *dst);
unsigned int *asn1_int_to_bn(unsigned int *ctx, unsigned int key);
unsigned int asn1_i2d_int(const void *obj, unsigned char *out);
void *asn1_d2i_int(void *out, const char **pp, unsigned int max);
unsigned int *asn1_d2i_int_str(unsigned int **out_pp, char **pp, int max_len);
unsigned int asn1_i2c_int(const unsigned int *obj, unsigned char **pp);
void *asn1_c2i_int(void *out_v, const char **pp, unsigned int len_u);

/* 0x00019088: consume a two-zero-byte "empty" marker from *pp when n > 1. */
int asn1_check_eoc(unsigned char **pp, int n)
{
    if (n <= 0)
        return 1;
    if (n != 1) {
        unsigned char *s = *pp;
        if (s[0] == 0 && s[1] == 0) {
            *pp = s + 2;
            return 1;
        }
    }
    return 0;
}

/* 0x00019304: allocate a 16-byte ASN.1 object; on alloc failure record arg 0x1A2. */
void *asn1_string_new_type(int a1)
{
    unsigned int *p = (unsigned int *)ncs_crypto_malloc(16);
    if (!p) {
        ncs_err_put_error(13, 116, 33, (int)"src/ncs_asn1_lib.c", 0x1a2);
    } else {
        p[0] = 0;
        p[1] = (unsigned int)a1;
        p[2] = 0;
        p[3] = 0;
    }
    return p;
}

/* 0x00019218: validate ASN.1 node buffer/length constraints, setting error code at node+8. */
int asn1_const_check_len(int *node)
{
    int ok = 1;

    if (node[3] == 33 && node[1] == 0) {
        if (!asn1_check_eoc((unsigned char **)node, (unsigned int)node[6])) {
            node[2] = 9;
            return 0;
        }
    }
    if (node[6] != 0) {
        if ((node[3] & 1) == 0 || node[6] < 0) {
            node[2] = 8;
            ok = 0;
        }
    }
    return ok;
}

/* 0x00019548: assign/resize dynamic byte string struct {len, pad, ptr}. */
int asn1_string_set(unsigned int *str, const char *src, int len)
{
    void *old;

    if (len < 0) {
        if (!src)
            return 0;
        len = (int)strlen(src);
    }
    if ((int)str[0] < len || str[2] == 0u) {
        old = (void *)str[2];
        if (!old)
            str[2] = ncs_crypto_malloc((unsigned int)(len + 1));
        else
            str[2] = (unsigned int)Dyn_Reallocate(old, (unsigned int)(len + 1));
        if (str[2] == 0u) {
            str[2] = (unsigned int)old;
            return 0;
        }
    }
    str[0] = (unsigned int)len;
    if (src) {
        memcpy_thunk((void *)str[2], src, (unsigned int)len);
        ((unsigned char **)str)[2][len] = '\0';
    }
    return 1;
}

/* 0x000190CC: encode ASN.1 DER tag and length into *pp. */
void asn1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class)
{
    unsigned char *p = *pp;
    int i, ttag;

    i = constructed ? 0x20 : 0;
    i |= (tag_class & 0xC0);
    if (tag < 31) {
        *p++ = (unsigned char)(i | (tag & 0x1F));
    } else {
        *p++ = (unsigned char)(i | 0x1F);
        for (i = 0, ttag = tag; ttag > 0; i++)
            ttag >>= 7;
        ttag = i;
        while (i-- > 0) {
            p[i] = (unsigned char)(tag & 0x7F);
            if (i != (ttag - 1))
                p[i] |= 0x80u;
            tag >>= 7;
        }
        p += ttag;
    }
    if ((constructed == 2) && (len == 0)) {
        *p++ = 0x80u;
    } else {
        int l;
        if (len <= 127) {
            *p++ = (unsigned char)len;
        } else {
            l = len;
            for (i = 0; l > 0; i++)
                l >>= 8;
            *p++ = (unsigned char)(i | 0x80);
            l = i;
            while (i-- > 0) {
                p[i] = (unsigned char)(len & 0xFF);
                len >>= 8;
            }
            p += l;
        }
    }
    *pp = p;
}

/* 0x00019368: decode ASN.1 DER tag and length from *pp (bounded by max_len). */
int asn1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len)
{
    int i, ret;
    int l;
    unsigned char *p = *pp;
    int tag, xclass, inf;
    int max = max_len;

    if (!max)
        goto err;
    ret = *p & 0x20;
    xclass = *p & 0xC0;
    i = *p & 0x1F;
    if (i == 0x1F) {
        p++;
        if (--max == 0)
            goto err;
        l = 0;
        while (*p & 0x80) {
            l <<= 7;
            l |= *(p++) & 0x7F;
            if (--max == 0)
                goto err;
        }
        l <<= 7;
        l |= *(p++) & 0x7F;
        tag = l;
        if (--max == 0)
            goto err;
    } else {
        tag = i;
        p++;
        if (--max == 0)
            goto err;
    }
    *out_tag = tag;
    *out_class = xclass;
    if (*p == 0x80) {
        inf = 1;
        l = 0;
        p++;
    } else {
        inf = 0;
        i = *p & 0x7F;
        if (*p & 0x80) {
            if (i > 4)
                goto err;
            if (max-- == 0)
                goto err;
            p++;
            l = 0;
            while (i-- > 0) {
                if (max-- == 0)
                    goto err;
                l <<= 8;
                l |= *(p++);
            }
            if (l < 0)
                goto err;
        } else {
            l = i;
            p++;
        }
    }
    *out_len = l;
    *pp = p;
    return ret | inf;
err:
    ncs_err_put_error(13, 107, 120, (int)"src/ncs_asn1_lib.c", 160u);
    return 0x80;
}

/* 0x000197DC: assign signed 32-bit integer into ASN.1 INTEGER object. */
int asn1_int_set_long(struct Asn1Int *a, int v)
{
    int j, k;
    unsigned int i;
    unsigned char buf[5];
    int d;

    buf[0] = 0;
    a->type = 2;
    if (a->length < 5) {
        if (a->data != 0)
            ncs_crypto_free(a->data);
        a->data = (unsigned char *)ncs_crypto_malloc(5u);
        if (a->data != 0)
            memset(a->data, 0, 5u);
    }
    if (a->data == 0) {
        ncs_err_put_error(13, 111, 33, (int)"src/ncs_a_int.c", 0x1A9u);
        return 0;
    }
    d = v;
    if (d < 0) {
        d = -d;
        a->type = 0x102;
    }
    for (i = 0; i < 4; i++) {
        if (d == 0)
            break;
        buf[i] = (unsigned char)(d & 0xFF);
        d >>= 8;
    }
    k = (int)i - 1;
    for (j = 0; j != (int)i; j++)
        a->data[j] = buf[k--];
    a->length = j;
    return 1;
}

/* 0x000194A0: decode ASN.1 SEQUENCE header and track remaining buffer length. */
int asn1_get_sequence_hdr(int *ctx, int *rem)
{
    int start = ctx[0];
    int rc = asn1_get_object((unsigned char **)ctx, ctx + 6, ctx + 4, ctx + 5, *rem);

    ctx[3] = rc;
    if (rc & 0x80) {
        ctx[2] = 6;
        return 0;
    }
    if (ctx[4] != 16) {
        ctx[2] = 7;
        return 0;
    }
    *rem -= (unsigned int)(ctx[0] - start);
    if (ctx[7] != 0 && *rem < 0) {
        ctx[2] = 8;
        return 0;
    }
    if (ctx[3] == 33)
        ctx[6] = *rem;
    ctx[1] = 0;
    return 1;
}

/* 0x000195F8: duplicate ASN.1 octet/string object. */
int *asn1_string_dup(const int *src)
{
    int *dst;

    if (!src)
        return 0;
    dst = (int *)asn1_string_new_type(src[1]);
    if (!dst)
        return 0;
    if (!asn1_string_set((unsigned int *)dst, (const char *)src[2], src[0])) {
        nu_free_pair_192d4((void **)dst);
        return 0;
    }
    dst[3] = src[3];
    return dst;
}

/* 0x00019738: convert multi-precision bignum to ASN.1 INTEGER object. */
int *bn_to_asn1_int(const unsigned int *bn, int *dst)
{
    int bits;
    int sz;

    if (!dst) {
        dst = (int *)asn1_string_new_type(2);
        if (!dst) {
            ncs_err_put_error(13, 122, 4, (int)"src/ncs_a_int.c", 492u);
            return 0;
        }
    }
    if (bn[3])
        dst[1] = 0x102;
    else
        dst[1] = 2;
    bits = bn_num_bits((unsigned int **)bn);
    sz = (bits == 0) ? 0 : ((bits / 8) + 1);
    dst[2] = (int)ncs_crypto_malloc((unsigned int)(sz + 4));
    dst[0] = bn_bn2bin(bn, (unsigned char *)dst[2]);
    return dst;
}

unsigned int *asn1_int_to_bn(unsigned int *ctx, unsigned int key)
{
    unsigned int *entry = bn_bin2bn((const unsigned char *)ctx[2], (int)ctx[0], (unsigned int *)key);

    if (!entry) {
        ncs_err_put_error(13u, 112u, 107u, (int)"src/ncs_a_int.c", 0x202u);
    } else if (ctx[1] == 0x102u) {
        entry[3] = 1u;
    }
    return entry;
}

/* 0x00019E44: compute ASN.1 encoded size and optionally encode obj into out. */
unsigned int asn1_i2d_int(const void *obj, unsigned char *out)
{
    unsigned int len;
    unsigned int total;

    if (!obj)
        return 0u;
    len = asn1_i2c_int(obj, 0);
    total = (unsigned int)asn1_object_size(0u, len, 2u);
    if (out) {
        asn1_put_object(out, 0u, len, 2u, 0u);
        asn1_i2c_int(obj, (unsigned char **)out);
    }
    return total;
}

/* 0x00019C50: decode ASN.1 integer tag and delegate to asn1_c2i_int. */
void *asn1_d2i_int(void *out, const char **pp, unsigned int max)
{
    const char *p = *pp;
    int len, tag, xclass, i;
    void *res;

    if (asn1_get_object((unsigned char **)&p, &len, &tag, &xclass, (int)max) & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    res = asn1_c2i_int(out, &p, (unsigned int)len);
    if (res)
        *pp = p;
    return res;
err:
    ncs_err_put_error(13, 128, i, (int)"src/ncs_a_int.c", 0xF4u);
    return 0;
}

/* 0x000198E8: decode DER INTEGER into ASN.1 string struct. */
unsigned int *asn1_d2i_int_str(unsigned int **out_pp, char **pp, int max_len)
{
    unsigned int *obj;
    const unsigned char *p;
    unsigned char *s;
    int len;
    int inf, tag, xclass;
    int i;

    if (!out_pp || !(obj = *out_pp)) {
        if (!(obj = (unsigned int *)asn1_string_new_type(2)))
            return 0;
        obj[1] = 2u;
    } else {
        obj = *out_pp;
    }
    p = (const unsigned char *)*pp;
    inf = asn1_get_object((unsigned char **)&p, &len, &tag, &xclass, max_len);
    if (inf & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    s = (unsigned char *)ncs_crypto_malloc((unsigned int)(len + 1));
    if (!s) {
        i = 33;
        goto err;
    }
    obj[1] = 2u;
    if (len) {
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy_thunk(s, p, (unsigned int)len);
        p += len;
    }
    if (obj[2]) {
        ncs_crypto_free((void *)obj[2]);
        obj[2] = (unsigned int)s;
    } else {
        obj[2] = (unsigned int)s;
    }
    obj[0] = (unsigned int)len;
    if (out_pp)
        *out_pp = obj;
    *pp = (char *)p;
    return obj;
err:
    ncs_err_put_error(13, 280, i, (int)"src/ncs_a_int.c", 401u);
    if (!out_pp || *out_pp != obj)
        nu_free_pair_192d4(obj);
    obj = 0;
    return obj;
}

/* 0x00019CE8: encode ASN.1 INTEGER value bytes (two's complement if negative). */
unsigned int asn1_i2c_int(const unsigned int *obj, unsigned char **pp)
{
    int pad = 0, ret, i, neg;
    unsigned char *p, pb = 0;
    const unsigned char *n;
    const unsigned char *data;
    int len;

    if (!obj || !obj[2])
        return 0u;
    data = (const unsigned char *)obj[2];
    len = (int)obj[0];
    neg = (int)(obj[1] & 0x100u);
    if (len == 0) {
        ret = 1;
    } else {
        ret = len;
        i = data[0];
        if (!neg && (i > 127)) {
            pad = 1;
            pb = 0;
        } else if (neg) {
            if (i > 128) {
                pad = 1;
                pb = 0xFFu;
            } else if (i == 128) {
                for (i = 1; i < len; i++) {
                    if (data[i]) {
                        pad = 1;
                        pb = 0xFFu;
                        break;
                    }
                }
            }
        }
        ret += pad;
    }
    if (!pp)
        return (unsigned int)ret;
    p = *pp;
    if (pad)
        *p++ = pb;
    if (len == 0) {
        *p++ = 0;
    } else if (!neg) {
        memcpy_thunk(p, data, (unsigned int)len);
    } else {
        n = data + len - 1;
        p += len - 1;
        i = len;
        while (!*n) {
            *p-- = 0;
            n--;
            i--;
        }
        *p-- = (unsigned char)(((*n--) ^ 0xFFu) + 1u);
        i--;
        for (; i > 0; i--)
            *p-- = (unsigned char)(*n-- ^ 0xFFu);
    }
    *pp += ret;
    return (unsigned int)ret;
}

/* 0x00019A48: DER-decode ASN.1 INTEGER (two's complement) into NCS object. */
void *asn1_c2i_int(void *out_v, const char **pp, unsigned int len_u)
{
    unsigned int **out = (unsigned int **)out_v;
    unsigned int *ret = 0;
    const unsigned char *p, *pend;
    unsigned char *to, *s;
    int len = (int)len_u;
    int i;

    if ((out == 0) || (*out == 0)) {
        if ((ret = (unsigned int *)asn1_string_new_type(2)) == 0)
            return 0;
        ret[1] = 2u;
    } else {
        ret = *out;
    }
    p = (const unsigned char *)*pp;
    pend = p + len;
    s = (unsigned char *)ncs_crypto_malloc((unsigned int)(len + 1));
    if (s == 0) {
        i = 33;
        goto err;
    }
    to = s;
    if (!len) {
        ret[1] = 2u;
    } else if (*p & 0x80) {
        ret[1] = 0x102u;
        if ((*p == 0xFF) && (len != 1)) {
            p++;
            len--;
        }
        i = len;
        p += i - 1;
        to += i - 1;
        while ((!*p) && i) {
            *(to--) = 0;
            i--;
            p--;
        }
        if (!i) {
            *s = 1;
            s[len] = 0;
            len++;
        } else {
            *(to--) = (unsigned char)((*(p--) ^ 0xFF) + 1);
            i--;
            for (; i > 0; i--)
                *(to--) = (unsigned char)(*(p--) ^ 0xFF);
        }
    } else {
        ret[1] = 2u;
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy_thunk(s, p, (unsigned int)len);
    }
    if (ret[2] != 0u) {
        ncs_crypto_free((void *)ret[2]);
        ret[2] = (unsigned int)s;
    } else {
        ret[2] = (unsigned int)s;
    }
    ret[0] = (unsigned int)len;
    if (out != 0)
        *out = ret;
    *pp = (const char *)pend;
    return ret;
err:
    ncs_err_put_error(13, 128, i, (int)"src/ncs_a_int.c", 332);
    if ((out == 0) || (*out != ret))
        nu_free_pair_192d4((void **)ret);
    ret = 0;
    return ret;
}

