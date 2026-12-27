/* CFLAGS: -Os -fno-strict-aliasing */
#include "libc.h"
#include "ncs.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"
/* NCS ASN.1 DER/INTEGER codec (0x000192D4..0x0001A068). */

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe48[];
extern unsigned int g_ncs_sem3_fdc8[];
extern const unsigned int g_asn1_len_lut[3];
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
};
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

static int asn1_get_length(unsigned char **pp, int *inf, int *rl, int max)
{
    unsigned char *p = *pp;
    unsigned int ret = 0;
    int i;

    if (max-- < 1)
        return 0;
    if (*p == 0x80) {
        *inf = 1;
        ret = 0;
        p++;
    } else {
        *inf = 0;
        i = *p & 0x7F;
        if (*(p++) & 0x80) {
            if (i > 4)
                return 0;
            if (max-- == 0)
                return 0;
            while (i-- > 0) {
                ret <<= 8;
                ret |= *(p++);
                if (max-- == 0)
                    return 0;
            }
        } else {
            ret = (unsigned int)i;
        }
    }
    if ((int)ret < 0)
        return 0;
    *pp = p;
    *rl = (int)ret;
    return 1;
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
        if (--max == 0)
            goto err;
        p++;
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
    } else {
        tag = i;
        p++;
        if (--max == 0)
            goto err;
    }
    *out_tag = tag;
    *out_class = xclass;
    if (!asn1_get_length(&p, &inf, out_len, max))
        goto err;
    *pp = p;
    return ret | inf;
err:
    ncs_err_put_error(13, 107, 120, (int)"src/ncs_asn1_lib.c", 160u);
    return 0x80;
}

/* 0x000197DC: assign signed 32-bit integer into ASN.1 INTEGER object. */
int asn1_int_set_long(void *a_raw, int v)
{
    struct Asn1Int *a = (struct Asn1Int *)a_raw;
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
unsigned int asn1_i2d_int(const void *obj, unsigned char **out)
{
    unsigned int len;
    unsigned int total;

    if (!obj)
        return 0u;
    len = asn1_i2c_int(obj, 0);
    total = (unsigned int)asn1_object_size(0u, len, 2u);
    if (out) {
        asn1_put_object(out, 0, (int)len, 2, 0);
        asn1_i2c_int(obj, out);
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
unsigned int asn1_i2c_int(const unsigned int *a_raw, unsigned char **pp)
{
    const struct Asn1Int *a = (const struct Asn1Int *)a_raw;
    unsigned int pad = 0, ret;
    int i, neg;
    unsigned char *p, *n, pb = 0;

    if ((a == 0) || (a->data == 0))
        return 0;
    neg = a->type & 0x100;
    if (a->length == 0) {
        ret = 1;
    } else {
        ret = (unsigned int)a->length;
        i = a->data[0];
        if (!neg && (i > 127)) {
            pad = 1;
            pb = 0;
        } else if (neg) {
            if (i > 128) {
                pad = 1;
                pb = 0xFF;
            } else if (i == 128) {
                for (i = 1; i < a->length; i++) {
                    if (a->data[i]) {
                        pad = 1;
                        pb = 0xFF;
                        break;
                    }
                }
            }
        }
        ret += pad;
    }
    if (pp == 0)
        return ret;
    p = *pp;
    if (pad)
        *(p++) = pb;
    if (a->length == 0) {
        *(p++) = 0;
    } else if (!neg) {
        memcpy_thunk(p, a->data, (unsigned int)a->length);
    } else {
        n = a->data + a->length - 1;
        p += a->length - 1;
        i = a->length;
        while (!*n) {
            *(p--) = 0;
            n--;
            i--;
        }
        *(p--) = (unsigned char)(((*(n--)) ^ 0xFF) + 1);
        i--;
        for (; i > 0; i--)
            *(p--) = (unsigned char)(*(n--) ^ 0xFF);
    }
    *pp += ret;
    return ret;
}

/* 0x00019A48: DER-decode ASN.1 INTEGER (two's complement) into NCS object. */
void *asn1_c2i_int(void *out_v, const char **pp, unsigned int len_u)
{
    unsigned int **out = (unsigned int **)out_v;
    unsigned int *ret = 0;
    int i;
    unsigned char *to, *s;
    int len;
    const unsigned char *p, *pend;

    if ((out == 0) || (*out == 0)) {
        if ((ret = (unsigned int *)asn1_string_new_type(2)) == 0)
            return 0;
        ret[1] = 2u;
    } else {
        ret = *out;
    }
    p = (const unsigned char *)*pp;
    pend = p + len_u;
    s = (unsigned char *)ncs_crypto_malloc(len_u + 1u);
    if (s == 0) {
        i = 33;
        goto err;
    }
    to = s;
    if (!len_u) {
        ret[1] = 2u;
        len = (int)len_u;
    } else if (*p & 0x80) {
        ret[1] = 0x102u;
        if ((len_u != 1u) & (*p == 0xFF)) {
            p++;
            len = (int)len_u - 1;
        } else {
            len = (int)len_u;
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
        if ((len_u != 1u) & (*p == 0)) {
            p++;
            len = (int)len_u - 1;
        } else {
            len = (int)len_u;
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

/* 0x0001007C: lookup ASN.1 header length delta for tag codes 13..15. */
unsigned int asn1_hdr_len_1007c(const void *p)
{
    unsigned short v;
    unsigned short code;
    memcpy_thunk(&v, p, 2u);
    code = (unsigned short)(((v >> 8) & 0xFu) - 13u);
    if (code <= 2u)
        return g_asn1_len_lut[code];
    return 0;
}


/* 0x000191D8: compute DER/ASN.1 object encoded size. */
int asn1_object_size(int constructed, int length, int tag)
{
    int ret = length + 1;
    if (tag > 30) {
        do {
            ret++;
            tag >>= 7;
        } while (tag != 0);
    }
    if (constructed == 2 && length == 0)
        ret += 2;
    ret++;
    if (length > 127) {
        do {
            ret++;
            length >>= 8;
        } while (length != 0);
    }
    return ret;
}


/* 0x0001A128: get bit n from bitstring (returns 0 if out of range). */
int asn1_get_bit_1a128(unsigned int **bs, int bit)
{
    int word_idx;
    if (bit < 0)
        return 0;
    word_idx = bit >> 5;
    if ((int)bs[1] <= word_idx)
        return 0;
    return (int)((bs[0][word_idx] >> (bit & 31)) & 1u);
}

