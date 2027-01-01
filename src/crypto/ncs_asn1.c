/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* ASN.1 strings, integers and DER headers. */

#include "ncs.h"
#include "libc.h"
#include "nucleus/nucleus.h"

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

/* consume a two-zero-byte "empty" marker from *pp when n > 1. */
int ASN1_check_infinite_end(unsigned char **pp, int n)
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

/* encode ASN.1 DER tag and length into *pp. */
void ASN1_put_object(unsigned char **pp, int constructed, int len, int tag, int tag_class)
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

/* compute DER/ASN.1 object encoded size. */
int ASN1_object_size(int constructed, int length, int tag)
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

/* validate ASN.1 node buffer/length constraints, setting error code at node+8. */
int asn1_Finish(struct Asn1Ctx *c)
{
    int ok = 1;

    if (c->inf == 33 && c->eos == 0) {
        if (!ASN1_check_infinite_end((unsigned char **)&c->p, (unsigned int)c->slen)) {
            c->error = 9;
            return 0;
        }
    }
    if (c->slen != 0) {
        if ((c->inf & 1) == 0 || c->slen < 0) {
            c->error = 8;
            ok = 0;
        }
    }
    return ok;
}

/* record an ASN.1 error offset as the last NCS error. */
void asn1_add_error(unsigned char *address, int offset)
{
    (void)address;
    g_ncs_last_error = offset;
}

/* compare two ASN.1 strings by length, contents and type. */
int ASN1_STRING_cmp(const struct Asn1Int *a, const struct Asn1Int *b)
{
    int i = a->length - b->length;

    if (i == 0) {
        i = memcmp(a->data, b->data, a->length);
        if (i == 0)
            return a->type - b->type;
    }
    return i;
}

/* free an ASN.1 string and its data. */
void ASN1_STRING_free(struct Asn1Int *a)
{
    if (!a)
        return;
    if (a->data)
        ncs_crypto_free(a->data);
    a->data = 0;
    ncs_crypto_free(a);
}

/* allocate an empty ASN.1 string of a type. */
struct Asn1Int *ASN1_STRING_type_new(int type)
{
    struct Asn1Int *a = ncs_crypto_malloc(sizeof(*a));

    if (!a) {
        ERR_put_error(13, 116, 33, "src/ncs_asn1_lib.c", 0x1a2);
    } else {
        a->length = 0;
        a->type = type;
        a->data = 0;
        a->flags = 0;
    }
    return a;
}

struct Asn1Int *ASN1_STRING_new(void)
{
    return ASN1_STRING_type_new(4);
}

/* decode ASN.1 DER tag and length from *pp (bounded by max_len). */
int ASN1_get_object(unsigned char **pp, int *out_len, int *out_tag, int *out_class, int max_len)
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
    ERR_put_error(13, 107, 120, "src/ncs_asn1_lib.c", 160u);
    return 0x80;
}

/* decode ASN.1 SEQUENCE header and track remaining buffer length. */
int asn1_GetSequence(struct Asn1Ctx *c, int *length)
{
    const unsigned char *q = c->p;

    c->inf = ASN1_get_object((unsigned char **)&c->p, (int *)&c->slen, &c->tag, &c->xclass, *length);
    if (c->inf & 0x80) {
        c->error = 6;
        return 0;
    }
    if (c->tag != 16) {
        c->error = 7;
        return 0;
    }
    *length -= c->p - q;
    if (c->max != 0 && *length < 0) {
        c->error = 8;
        return 0;
    }
    if (c->inf == 33)
        c->slen = *length;
    c->eos = 0;
    return 1;
}

/* copy data into an ASN.1 string, making room for it and a final zero. */
int ASN1_STRING_set(struct Asn1Int *str, const void *src, int len)
{
    unsigned char *old;

    if (len < 0) {
        if (!src)
            return 0;
        len = (int)strlen(src);
    }
    if (str->length < len || str->data == 0) {
        old = str->data;
        if (!old)
            str->data = ncs_crypto_malloc((unsigned int)(len + 1));
        else
            str->data = Dyn_Reallocate(old, (unsigned int)(len + 1));
        if (str->data == 0) {
            str->data = old;
            return 0;
        }
    }
    str->length = len;
    if (src) {
        memcpy(str->data, src, (unsigned int)len);
        str->data[len] = '\0';
    }
    return 1;
}

/* duplicate ASN.1 octet/string object. */
struct Asn1Int *ASN1_STRING_dup(const struct Asn1Int *src)
{
    struct Asn1Int *dst;

    if (!src)
        return 0;
    dst = ASN1_STRING_type_new(src->type);
    if (!dst)
        return 0;
    if (!ASN1_STRING_set(dst, src->data, src->length)) {
        ASN1_STRING_free(dst);
        return 0;
    }
    dst->flags = src->flags;
    return dst;
}

/* value of an ASN.1 INTEGER, 0 if it has no data, -1 if it does not fit. */
long ASN1_INTEGER_get(const struct Asn1Int *a)
{
    int neg = 0;
    int i;
    long r = 0;

    if (a == 0)
        return 0;
    i = a->type;
    if (i == 0x102)
        neg = 1;
    else if (i != 2)
        return 0;
    if (a->length > 4)
        return -1;
    if (a->data == 0)
        return 0;
    for (i = 0; i < a->length; i++) {
        r <<= 8;
        r |= a->data[i];
    }
    if (neg)
        r = -r;
    return r;
}

struct NcsBn *ASN1_INTEGER_to_BN(const struct Asn1Int *a, struct NcsBn *bn)
{
    struct NcsBn *ret = BN_bin2bn(a->data, a->length, bn);

    if (!ret)
        ERR_put_error(13, 112, 107, "src/ncs_a_int.c", 0x202u);
    else if (a->type == 0x102)
        ret->neg = 1;
    return ret;
}

struct Asn1Int *ASN1_INTEGER_new(void)
{
    return ASN1_STRING_type_new(2);
}

/* convert multi-precision bignum to ASN.1 INTEGER object. */
struct Asn1Int *BN_to_ASN1_INTEGER(const struct NcsBn *bn, struct Asn1Int *dst)
{
    int bits;
    int sz;

    if (!dst) {
        dst = ASN1_STRING_type_new(2);
        if (!dst) {
            ERR_put_error(13, 122, 4, "src/ncs_a_int.c", 492u);
            return 0;
        }
    }
    if (bn->neg)
        dst->type = 0x102;
    else
        dst->type = 2;
    bits = BN_num_bits(bn);
    sz = (bits == 0) ? 0 : ((bits / 8) + 1);
    dst->data = ncs_crypto_malloc((unsigned int)(sz + 4));
    dst->length = BN_bn2bin(bn, dst->data);
    return dst;
}

void ASN1_INTEGER_free(struct Asn1Int *a)
{
    ASN1_STRING_free(a);
}

/* assign signed 32-bit integer into ASN.1 INTEGER object. */
int ASN1_INTEGER_set(struct Asn1Int *a, int v)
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
        a->data = ncs_crypto_malloc(5u);
        if (a->data != 0)
            memset(a->data, 0, 5u);
    }
    if (a->data == 0) {
        ERR_put_error(13, 111, 33, "src/ncs_a_int.c", 0x1A9u);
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

/* decode DER INTEGER into ASN.1 string struct. */
struct Asn1Int *d2i_ASN1_UINTEGER(struct Asn1Int **out_pp, const unsigned char **pp, int max_len)
{
    struct Asn1Int *obj;
    const unsigned char *p;
    unsigned char *s;
    int len;
    int inf, tag, xclass;
    int i;

    if (!out_pp || !(obj = *out_pp)) {
        if (!(obj = ASN1_STRING_type_new(2)))
            return 0;
        obj->type = 2;
    } else {
        obj = *out_pp;
    }
    p = *pp;
    inf = ASN1_get_object((unsigned char **)&p, &len, &tag, &xclass, max_len);
    if (inf & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    s = ncs_crypto_malloc((unsigned int)(len + 1));
    if (!s) {
        i = 33;
        goto err;
    }
    obj->type = 2;
    if (len) {
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy(s, p, (unsigned int)len);
        p += len;
    }
    if (obj->data)
        ncs_crypto_free(obj->data);
    obj->data = s;
    obj->length = len;
    if (out_pp)
        *out_pp = obj;
    *pp = p;
    return obj;
err:
    ERR_put_error(13, 280, i, "src/ncs_a_int.c", 401u);
    if (!out_pp || *out_pp != obj)
        ASN1_STRING_free(obj);
    obj = 0;
    return obj;
}

/* DER-decode ASN.1 INTEGER (two's complement) into NCS object. */
struct Asn1Int *c2i_ASN1_INTEGER(struct Asn1Int **a, const unsigned char **pp, long len)
{
    struct Asn1Int *ret = 0;
    const unsigned char *p, *pend;
    unsigned char *to, *s;
    int i;

    if ((a == 0) || (*a == 0)) {
        if ((ret = ASN1_STRING_type_new(2)) == 0)
            return 0;
        ret->type = 2;
    } else {
        ret = *a;
    }
    p = *pp;
    pend = p + len;
    s = ncs_crypto_malloc((int)len + 1);
    if (s == 0) {
        i = 33;
        goto err;
    }
    to = s;
    if (!len) {
        ret->type = 2;
    } else if (*p & 0x80) {
        ret->type = 0x102;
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
            *(to--) = (*(p--) ^ 0xFF) + 1;
            i--;
            for (; i > 0; i--)
                *(to--) = *(p--) ^ 0xFF;
        }
    } else {
        ret->type = 2;
        if ((*p == 0) && (len != 1)) {
            p++;
            len--;
        }
        memcpy(s, p, (int)len);
    }
    if (ret->data != 0)
        ncs_crypto_free(ret->data);
    ret->data = s;
    ret->length = (int)len;
    if (a != 0)
        *a = ret;
    *pp = pend;
    return ret;
err:
    ERR_put_error(13, 128, i, "src/ncs_a_int.c", 332);
    if ((a == 0) || (*a != ret))
        ASN1_STRING_free(ret);
    return 0;
}

/* decode ASN.1 integer tag and delegate to c2i_ASN1_INTEGER. */
struct Asn1Int *d2i_ASN1_INTEGER(struct Asn1Int **a, const unsigned char **pp, long max)
{
    const unsigned char *p = *pp;
    int len, tag, xclass, i;
    struct Asn1Int *res;

    if (ASN1_get_object((unsigned char **)&p, &len, &tag, &xclass, max) & 0x80) {
        i = 101;
        goto err;
    }
    if (tag != 2) {
        i = 113;
        goto err;
    }
    res = c2i_ASN1_INTEGER(a, &p, len);
    if (res)
        *pp = p;
    return res;
err:
    ERR_put_error(13, 128, i, "src/ncs_a_int.c", 0xF4u);
    return 0;
}

/* encode ASN.1 INTEGER value bytes (two's complement if negative). */
int i2c_ASN1_INTEGER(const struct Asn1Int *a, unsigned char **pp)
{
    int pad = 0, ret, i, neg;
    unsigned char *p, *n, pb = 0;

    if ((a == 0) || (a->data == 0))
        return 0;
    neg = a->type & 0x100;
    if (a->length == 0) {
        ret = 1;
    } else {
        ret = a->length;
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
        memcpy(p, a->data, (unsigned int)a->length);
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

/* compute ASN.1 encoded size and optionally encode obj into out. */
unsigned int i2d_ASN1_INTEGER(const struct Asn1Int *obj, unsigned char **out)
{
    unsigned int len;
    unsigned int total;

    if (!obj)
        return 0u;
    len = i2c_ASN1_INTEGER(obj, 0);
    total = (unsigned int)ASN1_object_size(0u, len, 2u);
    if (out) {
        ASN1_put_object(out, 0, (int)len, 2, 0);
        i2c_ASN1_INTEGER(obj, out);
    }
    return total;
}

int ASN1_INTEGER_cmp(const struct Asn1Int *a, const struct Asn1Int *b)
{
    return ASN1_STRING_cmp(a, b);
}
