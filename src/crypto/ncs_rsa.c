/* CFLAGS: -Os -fno-strict-aliasing */
/* RSA keys, RSA operations and PKCS#1/OAEP padding. */

#include "ncs_bn.h"
#include "ncs.h"
#include "libc.h"
#include "nucleus/nucleus.h"

/* Decode the next INTEGER of a SEQUENCE into os (OpenSSL's M_ASN1_D2I_get; c.line is the line it had there). */
#define D2I_GET_INTEGER(source_line) do { \
    c.q = c.p; \
    if (!d2i_ASN1_INTEGER(&os, &c.p, c.slen)) { \
        c.line = (source_line); \
        goto err; \
    } \
    c.slen -= (c.p - c.q); \
} while (0)

/* The same, and turn it into a number. */
#define D2I_GET_BN(bn, source_line) do { \
    D2I_GET_INTEGER(source_line); \
    (bn) = BN_bin2bn(os->data, os->length, (bn)); \
    if (!(bn)) \
        goto err; \
} while (0)

/* measure and DER-encode an RSA private key SEQUENCE (version + 8 bigints). */
int i2d_RSAPrivateKey(const struct NcsRsa *rsa, unsigned char **pp)
{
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
        j = BN_num_bits(num[i]);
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
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&bs.data, (unsigned int)(max + 4), 0u) != 0)
        return -1;
    for (i = 1; i < 9; i++) {
        bs.length = BN_bn2bin(num[i], bs.data);
        i2d_ASN1_INTEGER(&bs, &p);
    }
    if (DMC_Deallocate_Memory(bs.data) != 0)
        g_ncs_last_error = 2u;
    *pp = p;
    return t;
}

/* measure and DER-encode a 2-bigint SEQUENCE (n, e). */
int i2d_RSAPublicKey(const struct NcsRsa *rsa, unsigned char **pp)
{
    struct NcsBn *bs[2];
    int i, len = 0, max_len = 0, ret;

    if (!rsa)
        return 0;
    bs[0] = rsa->n;
    bs[1] = rsa->e;
    for (i = 0; i < 2; i++) {
        int bits = (int)BN_num_bits(bs[i]);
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
        if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&a.data, (unsigned int)(max_len + 4), 0u) != 0)
            return -1;
        for (i = 0; i < 2; i++) {
            a.length = BN_bn2bin(bs[i], a.data);
            i2d_ASN1_INTEGER(&a, &p);
        }
        if (DMC_Deallocate_Memory(a.data) != 0)
            g_ncs_last_error = 2u;
        *pp = p;
    }
    return ret;
}

/* DER-decode RSA private key (version + 8 bigints) SEQUENCE. */
struct NcsRsa *d2i_RSAPrivateKey(struct NcsRsa **out_pp, const unsigned char **pp, int length)
{
    struct NcsRsa *rsa;
    struct Asn1Ctx c;
    struct Asn1Int *os = 0;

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
    if (!asn1_GetSequence(&c, &length)) {
        c.line = 222;
        goto err;
    }
    D2I_GET_INTEGER(223);
    if (os->length == 0)
        rsa->version = 0;
    else
        rsa->version = os->data[0];
    D2I_GET_BN(rsa->n, 232);
    D2I_GET_BN(rsa->e, 238);
    D2I_GET_BN(rsa->d, 244);
    D2I_GET_BN(rsa->p, 250);
    D2I_GET_BN(rsa->q, 256);
    D2I_GET_BN(rsa->dmp1, 262);
    D2I_GET_BN(rsa->dmq1, 268);
    D2I_GET_BN(rsa->iqmp, 274);
    ASN1_STRING_free(os);
    os = 0;
    if (!asn1_Finish(&c)) {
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
        ASN1_STRING_free(os);
    return 0;
}

/* DER-decode RSA public key (n, e) SEQUENCE. */
struct NcsRsa *d2i_RSAPublicKey(struct NcsRsa **out_pp, const unsigned char **pp, int length)
{
    struct NcsRsa *rsa;
    struct Asn1Ctx c;
    struct Asn1Int *os = 0;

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
    if (!asn1_GetSequence(&c, &length)) {
        c.line = 157;
        goto err;
    }
    D2I_GET_BN(rsa->n, 158);
    D2I_GET_BN(rsa->e, 164);
    ASN1_STRING_free(os);
    os = 0;
    if (!asn1_Finish(&c)) {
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
        ASN1_STRING_free(os);
    return 0;
}

int RSA_public_encrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    return rsa->meth->public_encrypt(flen, from, to, rsa, pad);
}

int RSA_private_encrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    return rsa->meth->private_encrypt(flen, from, to, rsa, pad);
}

int RSA_private_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    return rsa->meth->private_decrypt(flen, from, to, rsa, pad);
}

int RSA_public_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    return rsa->meth->public_decrypt(flen, from, to, rsa, pad);
}

int RSA_size(const struct NcsRsa *rsa)
{
    return ((int)BN_num_bits(rsa->n) + 7) / 8;
}

/* drop a reference to a key and free it with the last one. */
void RSA_free(struct NcsRsa *rsa)
{
    if (!rsa)
        return;
    if (CRYPTO_add_lock(&rsa->references, -1, 2) > 0)
        return;
    if (rsa->meth->finish && !rsa->meth->finish(rsa))
        return;
    if (rsa->n)
        BN_clear_free(rsa->n);
    if (rsa->e)
        BN_clear_free(rsa->e);
    if (rsa->d)
        BN_clear_free(rsa->d);
    if (rsa->p)
        BN_clear_free(rsa->p);
    if (rsa->q)
        BN_clear_free(rsa->q);
    if (rsa->dmp1)
        BN_clear_free(rsa->dmp1);
    if (rsa->dmq1)
        BN_clear_free(rsa->dmq1);
    if (rsa->iqmp)
        BN_clear_free(rsa->iqmp);
    if (rsa->bignum_data) {
        if (DMC_Deallocate_Memory(rsa->bignum_data) != 0)
            g_ncs_last_error = 2u;
    }
    if (DMC_Deallocate_Memory(rsa) != 0)
        g_ncs_last_error = 2u;
}

/* allocate an empty key that uses the built-in method. */
struct NcsRsa *RSA_new(void)
{
    struct NcsRsa *rsa = 0;

    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&rsa, sizeof(*rsa), 0u) == 0) {
        rsa->meth = &g_rsa_eay_method;
        rsa->pad = 0;
        rsa->version = 0;
        rsa->n = 0;
        rsa->e = 0;
        rsa->d = 0;
        rsa->p = 0;
        rsa->q = 0;
        rsa->dmp1 = 0;
        rsa->dmq1 = 0;
        rsa->iqmp = 0;
        rsa->references = 1;
        rsa->mont_n = 0;
        rsa->mont_p = 0;
        rsa->mont_q = 0;
        rsa->bignum_data = 0;
        rsa->flags = rsa->meth->flags;
        if (rsa->meth->init && !rsa->meth->init(rsa)) {
            if (DMC_Deallocate_Memory(rsa) != 0)
                g_ncs_last_error = 2u;
            rsa = 0;
        }
    }
    return rsa;
}

int RSA_eay_init(struct NcsRsa *rsa)
{
    rsa->flags |= NCS_RSA_FLAG_CACHE_PUBLIC | NCS_RSA_FLAG_CACHE_PRIVATE;
    return 1;
}

/* free the cached Montgomery contexts. */
int RSA_eay_finish(struct NcsRsa *rsa)
{
    if (rsa->mont_n)
        BN_MONT_CTX_free(rsa->mont_n);
    if (rsa->mont_p)
        BN_MONT_CTX_free(rsa->mont_p);
    if (rsa->mont_q)
        BN_MONT_CTX_free(rsa->mont_q);
    return 1;
}

int RSA_eay_mod_exp(struct NcsBn *out, const struct NcsBn *in, struct NcsRsa *rsa)
{
    struct NcsBn r1;
    struct NcsBn m1;
    struct NcsBn prf;
    struct NcsBnCtx *ctx;
    int ok = 0;

    BN_init(&m1);
    BN_init(&r1);
    BN_init(&prf);
    ctx = BN_CTX_new();
    if (ctx == 0)
        goto out;
    if ((rsa->flags & NCS_RSA_FLAG_CACHE_PRIVATE) != 0) {
        if (rsa->mont_p == 0) {
            struct NcsMont *mont = BN_MONT_CTX_new();

            if (mont == 0)
                goto out;
            if (BN_MONT_CTX_set(mont, rsa->p, ctx) == 0) {
                BN_MONT_CTX_free(mont);
                goto out;
            }
            if (rsa->mont_p == 0) {
                if (SMC_Obtain_Semaphore(g_ncs_sem1, -1) != 0)
                    return 0;
                if (rsa->mont_p == 0) {
                    rsa->mont_p = mont;
                    mont = 0;
                }
                if (SMC_Release_Semaphore(g_ncs_sem1) != 0)
                    return 0;
            }
            if (mont != 0)
                BN_MONT_CTX_free(mont);
        }
        if (rsa->mont_q == 0) {
            struct NcsMont *mont = BN_MONT_CTX_new();

            if (mont == 0)
                goto out;
            if (BN_MONT_CTX_set(mont, rsa->q, ctx) == 0) {
                BN_MONT_CTX_free(mont);
                goto out;
            }
            if (rsa->mont_q == 0) {
                if (SMC_Obtain_Semaphore(g_ncs_sem1, -1) != 0)
                    return 0;
                if (rsa->mont_q == 0) {
                    rsa->mont_q = mont;
                    mont = 0;
                }
                if (SMC_Release_Semaphore(g_ncs_sem1) != 0)
                    return 0;
            }
            if (mont != 0)
                BN_MONT_CTX_free(mont);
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
    BN_CTX_free(ctx);
    return ok;
}

/* RSA public decrypt / unpad (PKCS#1 v1.5 type-1 or no-padding). */
int RSA_eay_public_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    struct NcsBn bn_in, bn_out;
    struct NcsBnCtx *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1;

    BN_init(&bn_in);
    BN_init(&bn_out);
    ctx = BN_CTX_new();
    if (!ctx)
        goto done;
    ksz = ((int)BN_num_bits(rsa->n) + 7) / 8;
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !BN_bin2bn(from, flen, &bn_in))
        goto cleanup;
    if (BN_ucmp(&bn_in, rsa->n) >= 0)
        goto cleanup;
    if (rsa->mont_n == 0 && (rsa->flags & NCS_RSA_FLAG_CACHE_PUBLIC)) {
        struct NcsMont *mont = BN_MONT_CTX_new();
        if (!mont)
            goto cleanup;
        if (!BN_MONT_CTX_set(mont, rsa->n, ctx)) {
            BN_MONT_CTX_free(mont);
            goto cleanup;
        }
        if (rsa->mont_n == 0) {
            if (SMC_Obtain_Semaphore(g_ncs_sem1, -1) != 0)
                return -1;
            if (rsa->mont_n == 0) {
                rsa->mont_n = mont;
                mont = 0;
            }
            if (SMC_Release_Semaphore(g_ncs_sem1) != 0)
                return -1;
        }
        if (mont)
            BN_MONT_CTX_free(mont);
    }
    if (!rsa->meth->bn_mod_exp(&bn_out, &bn_in, rsa->e, rsa->n, ctx, rsa->mont_n))
        goto cleanup;
    {
        int n = BN_bn2bin(&bn_out, buf);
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
    BN_clear_free(&bn_in);
    BN_clear_free(&bn_out);
    if (buf && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_last_error = 2u;
    return rc;
}

/* RSA private decrypt / unpad (PKCS#1, SSLv23, raw, OAEP). */
int RSA_eay_private_decrypt(int flen, const unsigned char *from, unsigned char *to, struct NcsRsa *rsa, int pad)
{
    struct NcsBn bn_in, bn_out;
    struct NcsBnCtx *ctx;
    unsigned char *buf = 0;
    int ksz, rc = -1, ok, n;

    BN_init(&bn_in);
    BN_init(&bn_out);
    ctx = BN_CTX_new();
    if (!ctx)
        goto done;
    ksz = ((int)BN_num_bits(rsa->n) + 7) / 8;
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&buf, (unsigned int)ksz, 0u) != 0)
        goto cleanup;
    if (flen > ksz || !BN_bin2bn(from, flen, &bn_in))
        goto cleanup;
    if (BN_ucmp(&bn_in, rsa->n) >= 0)
        goto cleanup;
    if ((rsa->flags & NCS_RSA_FLAG_EXT_PKEY) != 0
        || (rsa->p && rsa->q && rsa->dmp1 && rsa->dmq1 && rsa->iqmp)) {
        ok = rsa->meth->rsa_mod_exp(&bn_out, &bn_in, rsa);
    } else {
        ok = rsa->meth->bn_mod_exp(&bn_out, &bn_in, rsa->d, rsa->n, ctx, 0);
    }
    if (!ok)
        goto cleanup;
    n = BN_bn2bin(&bn_out, buf);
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
    BN_clear_free(&bn_in);
    BN_clear_free(&bn_out);
    if (buf && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_last_error = 2u;
    return rc;
}

int RSA_eay_private_encrypt(int in_len, const unsigned char *in, unsigned char *out, struct NcsRsa *rsa, int pad)
{
    struct NcsBn f;
    struct NcsBn r;
    unsigned char *buf = 0;
    struct NcsBnCtx *ctx;
    int mod_len = -1;

    BN_init(&f);
    BN_init(&r);
    ctx = BN_CTX_new();
    if (ctx != 0) {
        int plen;
        int ok;

        mod_len = ((int)BN_num_bits(rsa->n) + 7) / 8;
        if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&buf, (unsigned int)mod_len, 0u) != 0)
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
        if (plen <= 0 || BN_bin2bn(buf, (unsigned int)mod_len, &f) == 0 || BN_ucmp(&f, rsa->n) >= 0)
            goto err;
        if (((rsa->flags & NCS_RSA_FLAG_EXT_PKEY) != 0) ||
            (rsa->p != 0 && rsa->q != 0 && rsa->dmp1 != 0 && rsa->dmq1 != 0 && rsa->iqmp != 0)) {
            ok = rsa->meth->rsa_mod_exp(&r, &f, rsa);
        } else {
            ok = rsa->meth->bn_mod_exp(&r, &f, rsa->d, rsa->n, ctx, 0);
        }
        if (ok != 0) {
            int rbytes = ((int)BN_num_bits(&r) + 7) / 8;
            int wrote = BN_bn2bin(&r, out + mod_len - rbytes);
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
    BN_clear_free(&r);
    BN_clear_free(&f);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_last_error = 2u;
    return mod_len;
}

int RSA_eay_public_encrypt(int in_len, const unsigned char *in, unsigned char *out, struct NcsRsa *rsa, int pad)
{
    struct NcsBn f;
    struct NcsBn r;
    int i, j, k, mod_len = 0, ret = -1;
    unsigned char *buf = 0;
    struct NcsBnCtx *ctx;

    BN_init(&f);
    BN_init(&r);
    ctx = BN_CTX_new();
    if (ctx == 0)
        goto err;
    mod_len = ((int)BN_num_bits(rsa->n) + 7) / 8;
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&buf, (unsigned int)mod_len, 0u) != 0)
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
    if (i <= 0 || BN_bin2bn(buf, (unsigned int)mod_len, &f) == 0 || BN_ucmp(&f, rsa->n) >= 0)
        goto err;
    if (rsa->mont_n == 0 && (rsa->flags & NCS_RSA_FLAG_CACHE_PUBLIC) != 0) {
        struct NcsMont *mont = BN_MONT_CTX_new();

        if (mont == 0)
            goto err;
        if (BN_MONT_CTX_set(mont, rsa->n, ctx) == 0) {
            BN_MONT_CTX_free(mont);
            goto err;
        }
        if (rsa->mont_n == 0) {
            if (SMC_Obtain_Semaphore(g_ncs_sem1, -1) != 0)
                return -1;
            if (rsa->mont_n == 0) {
                rsa->mont_n = mont;
                mont = 0;
            }
            if (SMC_Release_Semaphore(g_ncs_sem1) != 0)
                return -1;
        }
        if (mont != 0)
            BN_MONT_CTX_free(mont);
    }
    if (!rsa->meth->bn_mod_exp(&r, &f, rsa->e, rsa->n, ctx, rsa->mont_n))
        goto err;
    j = ((int)BN_num_bits(&r) + 7) / 8;
    i = BN_bn2bin(&r, out + mod_len - j);
    for (k = 0; k < mod_len - i; k++)
        out[k] = 0u;
    ret = mod_len;
err:
    if (ctx != 0)
        BN_CTX_free(ctx);
    BN_clear_free(&f);
    BN_clear_free(&r);
    if (buf != 0 && DMC_Deallocate_Memory(buf) != 0)
        g_ncs_last_error = 2u;
    return ret;
}

/* PKCS#1 v1.5 type-2 unpad with SSL rollback check. */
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

/* PKCS#1 v1.5 type-2 unpad. */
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

/* PKCS#1 v1.5 type-1 unpad (0xFF padding). */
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

int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len)
{
    if (len != expected)
        return 0;
    memcpy(dst, src, len);
    return 1;
}

/* PKCS#1 v1.5 type-2 pad (random non-zero bytes via RAND_bytes). */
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

/* PKCS#1 v1.5 type-1 pad (0xFF bytes). */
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

/* right-align src into zero-padded dst, recording err_val in g_ncs_last_error. */
int RSA_padding_check_none(unsigned char *dst, int dst_len, const void *src, int src_len, unsigned int err_val)
{
    g_ncs_last_error = err_val;
    if (src_len > dst_len)
        return -1;
    memset(dst, 0, (unsigned int)(dst_len - src_len));
    memcpy(dst + (dst_len - src_len), src, (unsigned int)src_len);
    return dst_len;
}

/* MGF1 mask generation using digest stubs (18368/18370/18378). */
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

/* RSA-OAEP unpad message from em[0..em_len-1] into out[0..out_len-1]. */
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
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&db, (unsigned int)dblen, 0u) != 0)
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
        g_ncs_last_error = 2u;
    return mlen;
decoding_err:
    if (db && DMC_Deallocate_Memory(db) != 0)
        g_ncs_last_error = 2u;
    return -1;
}

/* RSA-OAEP encode message into em[0..em_len-1]. */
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
    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&dbmask, (unsigned int)(emlen - 20), 0u) != 0)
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
        g_ncs_last_error = 2u;
    return 1;
}
