/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS bigint addition and subtraction (OpenSSL 0.9.7m bn_add.c). */

#include "libc.h"
#include "ncs_bn.h"

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)

#define NCS_BN_WEXPAND(a, words) \
    (((words) <= (a)->dmax) ? (void *)(a) : bn_expand2((a), (unsigned int)(words)))

/* 0x0001C050: signed NCS bigint add (a + b). */
int bn_add(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b)
{
    const struct NcsBn *tmp;
    int a_neg = a->neg;

    if (a_neg ^ b->neg) {
        if (a_neg) {
            tmp = a; a = b; b = tmp;
        }
        if (bn_ucmp(a, b) < 0) {
            if (!bn_usub(r, b, a))
                return 0;
            r->neg = 1;
        } else {
            if (!bn_usub(r, a, b))
                return 0;
            r->neg = 0;
        }
        return 1;
    }
    if (!bn_uadd(r, a, b))
        return 0;
    if (a_neg)
        r->neg = 1;
    else
        r->neg = 0;
    return 1;
}

/* 0x0001BE50: unsigned NCS bigint addition (r = |a| + |b|). */
int bn_uadd(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b)
{
    int i, max, min;
    unsigned int *rp;
    const unsigned int *ap, *bp;
    unsigned int carry, t1;
    const struct NcsBn *tmp;

    if (a->top < b->top) {
        tmp = a; a = b; b = tmp;
    }
    max = a->top;
    min = b->top;
    if (max >= r->dmax && !bn_expand2(r, (unsigned int)(max + 1)))
        return 0;
    r->top = max;
    ap = a->d;
    bp = b->d;
    rp = r->d;
    carry = bn_add_words(rp, ap, bp, min);
    rp += min;
    ap += min;
    bp += min;
    i = min;
    if (carry) {
        while (i < max) {
            i++;
            t1 = *ap++;
            if ((*rp++ = t1 + 1u) >= t1) {
                carry = 0u;
                break;
            }
        }
        if ((i >= max) && carry) {
            *rp++ = 1u;
            r->top++;
        }
    }
    if (rp != ap) {
        for (; i < max; i++)
            *rp++ = *ap++;
    }
    r->neg = 0;
    return 1;
}

/* 0x0001BD10: unsigned NCS bigint subtraction (r = a - b, requires |a| >= |b|). */
int bn_usub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b)
{
    const unsigned int *ap;
    int max, min;
    unsigned int t1, t2, *rp;
    const unsigned int *bp;
    int i, carry;

    if (a->top < b->top)
        return 0;
    max = a->top;
    min = b->top;
    if (max > r->dmax && !bn_expand2(r, (unsigned int)max))
        return 0;
    ap = a->d;
    bp = b->d;
    rp = r->d;
    carry = 0;
    for (i = 0; i < min; i++) {
        t1 = *ap++;
        t2 = *bp++;
        if (carry) {
            carry = (t1 <= t2);
            t1 = t1 - t2 - 1u;
        } else {
            carry = (t1 < t2);
            t1 = t1 - t2;
        }
        *rp++ = t1;
    }
    if (carry) {
        while (i < max) {
            i++;
            t1 = *ap++;
            t2 = t1 - 1u;
            *rp++ = t2;
            if (t1 > t2)
                break;
        }
    }
    memcpy_thunk(rp, ap, sizeof(*rp) * (unsigned int)(max - i));
    r->top = max;
    r->neg = 0;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001BF58: signed NCS bigint subtraction (r = a - b). */
int bn_sub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b)
{
    int max;
    int add = 0, neg = 0;
    const struct NcsBn *tmp;

    if (a->neg) {
        if (b->neg) {
            tmp = a; a = b; b = tmp;
        } else {
            add = 1; neg = 1;
        }
    } else {
        if (b->neg) {
            add = 1; neg = 0;
        }
    }
    if (add) {
        if (!bn_uadd(r, a, b))
            return 0;
        r->neg = neg;
        return 1;
    }
    max = (a->top > b->top) ? a->top : b->top;
    if (NCS_BN_WEXPAND(r, max) == 0)
        return 0;
    if (bn_ucmp(a, b) < 0) {
        if (!bn_usub(r, b, a))
            return 0;
        r->neg = 1;
    } else {
        if (!bn_usub(r, a, b))
            return 0;
        r->neg = 0;
    }
    return 1;
}
