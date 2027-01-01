/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* PKCS#1 signing and verification entry points. */

#include "libc.h"
#include "ncs.h"
#include "rom_misc.h"
#include "nucleus/nucleus.h"

extern unsigned int g_vtable_89c4[];
extern unsigned int g_ncs_fe44;
extern unsigned int *g_ncs_fe40;
int RSA_size(unsigned int *obj);
int RSA_private_encrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
int RSA_public_decrypt(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int *a3, unsigned int a4);
void RSA_free(unsigned int *obj);
int rsa_priv_op_with_key(unsigned int err, unsigned int a1, unsigned int a2, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
int rsa_verify_pkcs1_digest(int nid, const unsigned char *digest, int digest_len, unsigned int sig, unsigned int sig_len, const void *key_data, unsigned short key_len);
int rsa_sign_digest_info(int nid, const void *digest, int digest_len, void **out_buf, int *out_len, const void *key_data, unsigned short key_len);
unsigned int *d2i_RSAPublicKey(unsigned int **out_pp, const unsigned char **pp, int max_len);
unsigned int *d2i_RSAPrivateKey(unsigned int **out, const unsigned char **pp, int len);

/* validate descriptor and dispatch g_vtable_89c4[ch].fn0. */
int vtable89c4_call_fn0(unsigned char *d)
{
    unsigned char ch;
    int rc;

    if (!d)
        return -5251;
    ch = d[15];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 8) || !*(unsigned int *)(d + 4) ||
        !d[14] || !*(unsigned short *)(d + 12))
        return -5251;
    {
        typedef int (*Fn0)(unsigned int, unsigned int, unsigned int, unsigned int *);
        Fn0 fn = (Fn0)((unsigned int (*)[3])g_vtable_89c4)[ch][0];
        rc = fn(*(unsigned short *)(d + 12), *(unsigned int *)(d + 4), d[14],
                *(unsigned int **)(d + 8));
    }
    *(unsigned int *)d = **(unsigned int **)(d + 8);
    return rc;
}

/* validate descriptor and dispatch g_vtable_89c4[ch].fn1. */
int vtable89c4_call_fn1(unsigned char *d)
{
    unsigned int out_len;
    unsigned char ch;
    int rc;

    if (!d)
        return -5251;
    ch = d[20];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 4) || !*(unsigned short *)(d + 14) ||
        !*(unsigned int *)(d + 8) || !*(unsigned short *)(d + 16))
        return -5251;
    {
        typedef int (*Fn1)(unsigned int, unsigned int, unsigned int, void *,
                           void *, unsigned int, unsigned int);
        Fn1 fn = (Fn1)((unsigned int (*)[3])g_vtable_89c4)[ch][1];
        rc = fn(*(unsigned short *)(d + 18), *(unsigned int *)(d + 8),
                *(unsigned short *)(d + 16), d,
                &out_len, *(unsigned int *)(d + 4), *(unsigned short *)(d + 14));
    }
    *(unsigned short *)(d + 12) = (unsigned short)out_len;
    return rc;
}

/* validate descriptor and dispatch g_vtable_89c4[ch].fn2. */
int vtable89c4_call_fn2(unsigned char *d)
{
    unsigned char ch;

    if (!d)
        return -5251;
    ch = d[20];
    if (ch > 1u)
        return -5251;
    if (!*(unsigned int *)(d + 4) || !*(unsigned short *)(d + 14) ||
        !*(unsigned int *)(d + 8) || !*(unsigned short *)(d + 16) ||
        !*(unsigned int *)d || !*(unsigned short *)(d + 12))
        return -5251;
    {
        typedef int (*Fn2)(unsigned int, unsigned int, unsigned int, unsigned int,
                           unsigned int, unsigned int, unsigned int);
        Fn2 fn = (Fn2)g_vtable_89c4[ch * 3u + 2u];
        return fn(*(unsigned short *)(d + 18), *(unsigned int *)(d + 8),
                  *(unsigned short *)(d + 16), *(unsigned int *)d,
                  *(unsigned short *)(d + 12), *(unsigned int *)(d + 4),
                  *(unsigned short *)(d + 14));
    }
}

int rsa_verify_raw(unsigned int err_init, const unsigned char *msg, int msg_len,
                         const unsigned char *sig, int sig_len,
                         const unsigned char *key_data, unsigned short key_len)
{
    unsigned char *buf = 0;
    unsigned int *rsa = 0;
    int rc;

    g_ncs_fe44 = err_init;
    d2i_RSAPublicKey(&rsa, &key_data, (int)key_len);
    if (!rsa || sig_len != RSA_size(rsa)) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    if (DMC_Allocate_Memory(g_ncs_fe40, (unsigned int *)&buf, (unsigned int)sig_len, 0u) != 0) {
        rc = (int)0xFFFFEB79u;
        goto cleanup;
    }
    {
        int dec_len = RSA_public_decrypt((unsigned int)sig_len, (unsigned int)sig, (unsigned int)buf, rsa, 1u);
        if (dec_len <= 0) {
            rc = (int)0xFFFFEB79u;
            goto cleanup;
        }
        if (dec_len != msg_len || memcmp(msg, buf, (unsigned int)dec_len) != 0) {
            rc = (int)0xFFFFEB77u;
            goto cleanup;
        }
        rc = 0;
    }
cleanup:
    if (buf) {
        if (DMC_Deallocate_Memory(buf) != 0)
            g_ncs_fe44 = 2u;
    }
    if (rsa)
        RSA_free(rsa);
    return rc;
}

/* verify RSA PKCS#1 v1.5 signature digest against expected algorithm/digest. */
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

/* parse key, allocate output buffer, run RSA_private_encrypt, free key. */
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

/* DER-wrap digest in DigestInfo and sign with RSA private key. */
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
