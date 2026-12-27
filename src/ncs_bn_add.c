/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* NCS bigint unsigned subtraction (0x0001BD10). */

#include "libc.h"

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

extern void *bn_expand2(unsigned int *bn, unsigned int words);

/* 0x0001BD10: unsigned NCS bigint subtraction (r = a - b, requires |a| >= |b|). */
int bn_usub(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    const unsigned int *ap;
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int max, min;
    unsigned int t1, t2, *rp;
    const unsigned int *bp;
    int i, carry;

    if (a->top < b->top)
        return 0;
    max = a->top;
    min = b->top;
    if (max > r->dmax && !bn_expand2(r_raw, (unsigned int)max))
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
