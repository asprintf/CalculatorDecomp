/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS bigint GCD and modular inverse (OpenSSL 0.9.7m bn_gcd.c). */

#include "libc.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

/* 0x0001EE20: compute GCD of two NCS bigints via bn_gcd_binary. */
int bn_gcd(struct NcsBn *r, const struct NcsBn *a_in, const struct NcsBn *b_in, void *ctx)
{
    struct NcsBn *a, *b, *t;
    int ret = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    a = ncs_bn_ctx_get(ctx);
    b = ncs_bn_ctx_get(ctx);
    if (a == 0 || b == 0)
        goto err;
    if (bn_copy(a, a_in) == 0)
        goto err;
    if (bn_copy(b, b_in) == 0)
        goto err;
    a->neg = 0;
    b->neg = 0;
    if (bn_cmp(a, b) < 0) {
        t = a; a = b; b = t;
    }
    t = bn_gcd_binary(a, b);
    if (t == 0)
        goto err;
    if (bn_copy(r, t) == 0)
        goto err;
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001ECDC: binary GCD of two positive NCS bigints (a, b). */
struct NcsBn *bn_gcd_binary(struct NcsBn *a, struct NcsBn *b)
{
    struct NcsBn *t;
    int shifts = 0;

    while (!((b->top == 1 && b->d[0] == 0u) || b->top == 0)) {
        if (a->top > 0 && (a->d[0] & 1u)) {
            if (b->top > 0 && (b->d[0] & 1u)) {
                if (!bn_sub(a, a, b))
                    return 0;
                if (!bn_rshift(a, a, 1))
                    return 0;
                if (bn_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            } else {
                if (!bn_rshift(b, b, 1))
                    return 0;
                if (bn_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            }
        } else {
            if (b->top > 0 && (b->d[0] & 1u)) {
                if (!bn_rshift(a, a, 1))
                    return 0;
                if (bn_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            } else {
                if (!bn_rshift(a, a, 1))
                    return 0;
                if (!bn_rshift(b, b, 1))
                    return 0;
                shifts++;
            }
        }
    }
    if (shifts) {
        if (!bn_lshift(a, a, shifts))
            return 0;
    }
    return a;
}

/* 0x0001E6B4: compute modular inverse a^-1 mod n (NCS bigint). */
struct NcsBn *bn_mod_inverse(struct NcsBn *out, const struct NcsBn *a, const struct NcsBn *n, void *ctx)
{
    struct NcsBn *A, *B, *X, *Y, *M, *D, *T, *R = 0;
    struct NcsBn *ret = 0;
    int sign;

    ncs_stream_push((struct NcsStream *)ctx);
    A = ncs_bn_ctx_get(ctx);
    B = ncs_bn_ctx_get(ctx);
    X = ncs_bn_ctx_get(ctx);
    D = ncs_bn_ctx_get(ctx);
    M = ncs_bn_ctx_get(ctx);
    Y = ncs_bn_ctx_get(ctx);
    T = ncs_bn_ctx_get(ctx);
    if (T == 0)
        goto err;
    if (out != 0)
        R = out;
    else {
        R = (struct NcsBn *)bn_new();
        if (R == 0)
            goto err;
    }
    if (!bn_set_word((unsigned int *)X, 1u))
        goto err;
    if (!bn_set_word((unsigned int *)Y, 0u))
        goto err;
    if (bn_copy(B, a) == 0)
        goto err;
    if (bn_copy(A, n) == 0)
        goto err;
    A->neg = 0;
    if (B->neg || bn_ucmp(B, A) >= 0) {
        if (!bn_mod_norm((unsigned int *)B, (unsigned int *)B, (unsigned int *)A, ctx))
            goto err;
    }
    sign = -1;
    if (n->top > 0 && (n->d[0] & 1u)
        && ((int)bn_num_bits((unsigned int **)n) <= 2048)) {
        int shift;

        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            shift = 0;
            while (!asn1_get_bit_1a128((unsigned int **)B, shift)) {
                shift++;
                if (X->top > 0 && (X->d[0] & 1u)) {
                    if (!bn_uadd(X, X, n))
                        goto err;
                }
                if (!bn_rshift(X, X, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift(B, B, shift))
                    goto err;
            }
            shift = 0;
            while (!asn1_get_bit_1a128((unsigned int **)A, shift)) {
                shift++;
                if (Y->top > 0 && (Y->d[0] & 1u)) {
                    if (!bn_uadd(Y, Y, n))
                        goto err;
                }
                if (!bn_rshift(Y, Y, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift(A, A, shift))
                    goto err;
            }
            if (bn_ucmp(B, A) >= 0) {
                if (!bn_uadd(X, X, Y))
                    goto err;
                if (!bn_usub(B, B, A))
                    goto err;
            } else {
                if (!bn_uadd(Y, Y, X))
                    goto err;
                if (!bn_usub(A, A, B))
                    goto err;
            }
        }
    } else {
        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            struct NcsBn *tmp;

            if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B)) {
                if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                if (!bn_sub(M, A, B)) goto err;
            } else if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B) + 1) {
                if (!bn_lshift(T, B, 1)) goto err;
                if (bn_ucmp(A, T) < 0) {
                    if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                    if (!bn_sub(M, A, B)) goto err;
                } else {
                    if (!bn_sub(M, A, T)) goto err;
                    if (!bn_add(D, T, B)) goto err;
                    if (bn_ucmp(A, D) < 0) {
                        if (!bn_set_word((unsigned int *)D, 2u)) goto err;
                    } else {
                        if (!bn_set_word((unsigned int *)D, 3u)) goto err;
                        if (!bn_sub(M, M, B)) goto err;
                    }
                }
            } else {
                if (!bn_div(D, M, A, B, ctx)) goto err;
            }
            tmp = A;
            A = B;
            B = M;
            if (D->top == 1 && D->d[0] == 1u && !D->neg) {
                if (!bn_add(tmp, X, Y)) goto err;
            } else {
                if (D->top == 1 && D->d[0] == 2u && !D->neg) {
                    if (!bn_lshift(tmp, X, 1)) goto err;
                } else if (D->top == 1 && D->d[0] == 4u && !D->neg) {
                    if (!bn_lshift(tmp, X, 2)) goto err;
                } else if (D->top == 1) {
                    if (!bn_copy(tmp, X)) goto err;
                    if (!bn_mul_word((unsigned int *)tmp, D->d[0])) goto err;
                } else {
                    if (!bn_mul(tmp, D, X, ctx)) goto err;
                }
                if (!bn_add(tmp, tmp, Y)) goto err;
            }
            M = Y;
            Y = X;
            X = tmp;
            sign = -sign;
        }
    }
    if (sign < 0) {
        if (!bn_sub(Y, n, Y))
            goto err;
    }
    if (A->top == 1 && A->d[0] == 1u && !A->neg) {
        if (!Y->neg && bn_ucmp(Y, n) < 0) {
            if (!bn_copy(R, Y))
                goto err;
        } else {
            if (!bn_mod_norm((unsigned int *)R, (unsigned int *)Y, (unsigned int *)n, ctx))
                goto err;
        }
    } else {
        goto err;
    }
    ret = R;
err:
    if (ret == 0 && out == 0)
        bn_free((unsigned int *)R);
    ncs_bn_ctx_end(ctx);
    return ret;
}
