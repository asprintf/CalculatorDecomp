/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS bigint GCD and modular inverse (OpenSSL 0.9.7m BN_gcd.c). */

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

/* 0x0001EE20: compute GCD of two NCS bigints via euclid. */
int BN_gcd(struct NcsBn *r, const struct NcsBn *a_in, const struct NcsBn *b_in, void *ctx)
{
    struct NcsBn *a, *b, *t;
    int ret = 0;

    BN_CTX_start((struct NcsStream *)ctx);
    a = BN_CTX_get(ctx);
    b = BN_CTX_get(ctx);
    if (a == 0 || b == 0)
        goto err;
    if (BN_copy(a, a_in) == 0)
        goto err;
    if (BN_copy(b, b_in) == 0)
        goto err;
    a->neg = 0;
    b->neg = 0;
    if (BN_cmp(a, b) < 0) {
        t = a; a = b; b = t;
    }
    t = euclid(a, b);
    if (t == 0)
        goto err;
    if (BN_copy(r, t) == 0)
        goto err;
    ret = 1;
err:
    BN_CTX_end(ctx);
    return ret;
}

/* 0x0001ECDC: binary GCD of two positive NCS bigints (a, b). */
struct NcsBn *euclid(struct NcsBn *a, struct NcsBn *b)
{
    struct NcsBn *t;
    int shifts = 0;

    while (!((b->top == 1 && b->d[0] == 0u) || b->top == 0)) {
        if (a->top > 0 && (a->d[0] & 1u)) {
            if (b->top > 0 && (b->d[0] & 1u)) {
                if (!BN_sub(a, a, b))
                    return 0;
                if (!BN_rshift(a, a, 1))
                    return 0;
                if (BN_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            } else {
                if (!BN_rshift(b, b, 1))
                    return 0;
                if (BN_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            }
        } else {
            if (b->top > 0 && (b->d[0] & 1u)) {
                if (!BN_rshift(a, a, 1))
                    return 0;
                if (BN_cmp(a, b) < 0) {
                    t = a; a = b; b = t;
                }
            } else {
                if (!BN_rshift(a, a, 1))
                    return 0;
                if (!BN_rshift(b, b, 1))
                    return 0;
                shifts++;
            }
        }
    }
    if (shifts) {
        if (!BN_lshift(a, a, shifts))
            return 0;
    }
    return a;
}

/* 0x0001E6B4: compute modular inverse a^-1 mod n (NCS bigint). */
struct NcsBn *BN_mod_inverse(struct NcsBn *out, const struct NcsBn *a, const struct NcsBn *n, void *ctx)
{
    struct NcsBn *A, *B, *X, *Y, *M, *D, *T, *R = 0;
    struct NcsBn *ret = 0;
    int sign;

    BN_CTX_start((struct NcsStream *)ctx);
    A = BN_CTX_get(ctx);
    B = BN_CTX_get(ctx);
    X = BN_CTX_get(ctx);
    D = BN_CTX_get(ctx);
    M = BN_CTX_get(ctx);
    Y = BN_CTX_get(ctx);
    T = BN_CTX_get(ctx);
    if (T == 0)
        goto err;
    if (out != 0)
        R = out;
    else {
        R = (struct NcsBn *)BN_new();
        if (R == 0)
            goto err;
    }
    if (!BN_set_word((unsigned int *)X, 1u))
        goto err;
    if (!BN_set_word((unsigned int *)Y, 0u))
        goto err;
    if (BN_copy(B, a) == 0)
        goto err;
    if (BN_copy(A, n) == 0)
        goto err;
    A->neg = 0;
    if (B->neg || BN_ucmp(B, A) >= 0) {
        if (!BN_nnmod((unsigned int *)B, (unsigned int *)B, (unsigned int *)A, ctx))
            goto err;
    }
    sign = -1;
    if (n->top > 0 && (n->d[0] & 1u)
        && ((int)BN_num_bits((unsigned int **)n) <= 2048)) {
        int shift;

        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            shift = 0;
            while (!BN_is_bit_set((unsigned int **)B, shift)) {
                shift++;
                if (X->top > 0 && (X->d[0] & 1u)) {
                    if (!BN_uadd(X, X, n))
                        goto err;
                }
                if (!BN_rshift(X, X, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!BN_rshift(B, B, shift))
                    goto err;
            }
            shift = 0;
            while (!BN_is_bit_set((unsigned int **)A, shift)) {
                shift++;
                if (Y->top > 0 && (Y->d[0] & 1u)) {
                    if (!BN_uadd(Y, Y, n))
                        goto err;
                }
                if (!BN_rshift(Y, Y, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!BN_rshift(A, A, shift))
                    goto err;
            }
            if (BN_ucmp(B, A) >= 0) {
                if (!BN_uadd(X, X, Y))
                    goto err;
                if (!BN_usub(B, B, A))
                    goto err;
            } else {
                if (!BN_uadd(Y, Y, X))
                    goto err;
                if (!BN_usub(A, A, B))
                    goto err;
            }
        }
    } else {
        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            struct NcsBn *tmp;

            if (BN_num_bits((unsigned int **)A) == BN_num_bits((unsigned int **)B)) {
                if (!BN_set_word((unsigned int *)D, 1u)) goto err;
                if (!BN_sub(M, A, B)) goto err;
            } else if (BN_num_bits((unsigned int **)A) == BN_num_bits((unsigned int **)B) + 1) {
                if (!BN_lshift(T, B, 1)) goto err;
                if (BN_ucmp(A, T) < 0) {
                    if (!BN_set_word((unsigned int *)D, 1u)) goto err;
                    if (!BN_sub(M, A, B)) goto err;
                } else {
                    if (!BN_sub(M, A, T)) goto err;
                    if (!BN_add(D, T, B)) goto err;
                    if (BN_ucmp(A, D) < 0) {
                        if (!BN_set_word((unsigned int *)D, 2u)) goto err;
                    } else {
                        if (!BN_set_word((unsigned int *)D, 3u)) goto err;
                        if (!BN_sub(M, M, B)) goto err;
                    }
                }
            } else {
                if (!BN_div(D, M, A, B, ctx)) goto err;
            }
            tmp = A;
            A = B;
            B = M;
            if (D->top == 1 && D->d[0] == 1u && !D->neg) {
                if (!BN_add(tmp, X, Y)) goto err;
            } else {
                if (D->top == 1 && D->d[0] == 2u && !D->neg) {
                    if (!BN_lshift(tmp, X, 1)) goto err;
                } else if (D->top == 1 && D->d[0] == 4u && !D->neg) {
                    if (!BN_lshift(tmp, X, 2)) goto err;
                } else if (D->top == 1) {
                    if (!BN_copy(tmp, X)) goto err;
                    if (!BN_mul_word((unsigned int *)tmp, D->d[0])) goto err;
                } else {
                    if (!BN_mul(tmp, D, X, ctx)) goto err;
                }
                if (!BN_add(tmp, tmp, Y)) goto err;
            }
            M = Y;
            Y = X;
            X = tmp;
            sign = -sign;
        }
    }
    if (sign < 0) {
        if (!BN_sub(Y, n, Y))
            goto err;
    }
    if (A->top == 1 && A->d[0] == 1u && !A->neg) {
        if (!Y->neg && BN_ucmp(Y, n) < 0) {
            if (!BN_copy(R, Y))
                goto err;
        } else {
            if (!BN_nnmod((unsigned int *)R, (unsigned int *)Y, (unsigned int *)n, ctx))
                goto err;
        }
    } else {
        goto err;
    }
    ret = R;
err:
    if (ret == 0 && out == 0)
        BN_free((unsigned int *)R);
    BN_CTX_end(ctx);
    return ret;
}
