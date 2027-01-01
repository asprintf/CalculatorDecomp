/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS bigint division (OpenSSL 0.9.7m BN_div.c). */

#include "ncs_bn.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"
#include "ncs.h"

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

#define NCS_LO(a) ((a) & 0xFFFFu)
#define NCS_HI(a) (((a) & 0xFFFF0000u) >> 16)
#define NCS_L2H(a) (((a) << 16) & 0xFFFF0000u)

#define NCS_MUL64(l, h, bl, bh) do { \
    unsigned int m, m1, lt, ht; \
    lt = (l); ht = (h); \
    m = (bh) * lt; \
    lt = (bl) * lt; \
    m1 = (bl) * ht; \
    ht = (bh) * ht; \
    m = m + m1; if (m < m1) ht += 0x10000u; \
    ht += NCS_HI(m); \
    m1 = NCS_L2H(m); \
    lt = lt + m1; if (lt < m1) ht++; \
    (l) = lt; (h) = ht; \
} while (0)

#define NCS_BN_WEXPAND(a, words) (((words) <= (a)->dmax) ? (void *)(a) : bn_expand2((a), (unsigned int)(words)))

/* multi-precision division dv = num / divisor, rm = num % divisor. */
int BN_div(struct NcsBn *dv, struct NcsBn *rm, const struct NcsBn *num, const struct NcsBn *divisor, void *ctx)
{
    int norm_shift, i, j, loop;
    struct NcsBn *tmp, wnum, *snum, *sdiv, *res;
    unsigned int *resp, *wnump;
    unsigned int d0, d1;
    int num_n, div_n;

    if ((divisor->top == 1 && divisor->d[0] == 0u) || divisor->top == 0)
        return 0;
    if (BN_ucmp(num, divisor) < 0) {
        if (rm != 0) {
            if (BN_copy(rm, num) == 0)
                return 0;
        }
        if (dv != 0)
            return BN_set_word((unsigned int *)dv, 0u) != 0;
        return 1;
    }
    BN_CTX_start((struct NcsStream *)ctx);
    tmp = BN_CTX_get(ctx);
    snum = BN_CTX_get(ctx);
    sdiv = BN_CTX_get(ctx);
    if (dv == 0)
        res = BN_CTX_get(ctx);
    else
        res = dv;
    if (sdiv == 0 || res == 0)
        goto err;
    tmp->neg = 0;
    norm_shift = 32 - ((int)BN_num_bits((unsigned int **)divisor) % 32);
    if (!BN_lshift(sdiv, divisor, norm_shift))
        goto err;
    sdiv->neg = 0;
    norm_shift += 32;
    if (!BN_lshift(snum, num, norm_shift))
        goto err;
    snum->neg = 0;
    div_n = sdiv->top;
    num_n = snum->top;
    loop = num_n - div_n;
    BN_init(&wnum);
    wnum.d = &(snum->d[loop]);
    wnum.top = div_n;
    wnum.dmax = snum->dmax + 1;
    d0 = sdiv->d[div_n - 1];
    d1 = (div_n == 1) ? 0u : sdiv->d[div_n - 2];
    wnump = &(snum->d[num_n - 1]);
    res->neg = num->neg ^ divisor->neg;
    if (!NCS_BN_WEXPAND(res, loop + 1))
        goto err;
    res->top = loop;
    resp = &(res->d[loop - 1]);
    if (!NCS_BN_WEXPAND(tmp, div_n + 1))
        goto err;
    if (BN_ucmp(&wnum, sdiv) >= 0) {
        if (!BN_usub(&wnum, &wnum, sdiv))
            goto err;
        *resp = 1u;
        res->d[res->top - 1] = 1u;
    } else {
        res->top--;
    }
    if (res->top == 0)
        res->neg = 0;
    resp--;
    for (i = 0; i < loop - 1; i++) {
        unsigned int q, l0;
        unsigned int n0 = wnump[0];
        unsigned int n1 = wnump[-1];

        if (n0 == d0) {
            q = 0xFFFFFFFFu;
        } else {
            unsigned int rem = 0u;
            unsigned int t2l, t2h, ql, qh;

            q = bn_div_words(n0, n1, d0);
            rem = n1 - q * d0;
            t2l = NCS_LO(d1);
            t2h = NCS_HI(d1);
            ql = NCS_LO(q);
            qh = NCS_HI(q);
            NCS_MUL64(t2l, t2h, ql, qh);
            for (;;) {
                if ((t2h < rem) || ((t2h == rem) && (t2l <= wnump[-2])))
                    break;
                q--;
                rem += d0;
                if (rem < d0)
                    break;
                if (t2l < d1)
                    t2h--;
                t2l -= d1;
            }
        }
        l0 = bn_mul_words(tmp->d, sdiv->d, div_n, q);
        wnum.d--;
        wnum.top++;
        tmp->d[div_n] = l0;
        for (j = div_n + 1; j > 0; j--) {
            if (tmp->d[j - 1])
                break;
        }
        tmp->top = j;
        j = wnum.top;
        if (!BN_sub(&wnum, &wnum, tmp))
            goto err;
        snum->top = snum->top + wnum.top - j;
        if (wnum.neg) {
            q--;
            j = wnum.top;
            if (!BN_add(&wnum, &wnum, sdiv))
                goto err;
            snum->top += wnum.top - j;
        }
        *(resp--) = q;
        wnump--;
    }
    if (rm != 0) {
        int neg = num->neg;

        if (!BN_rshift(rm, snum, norm_shift))
            return 0;
        if (!((rm->top == 1 && rm->d[0] == 0u) || rm->top == 0))
            rm->neg = neg;
    }
    BN_CTX_end((struct NcsStream *)ctx);
    return 1;
err:
    BN_CTX_end((struct NcsStream *)ctx);
    return 0;
}
