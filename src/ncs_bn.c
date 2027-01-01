/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS multi-precision big-integer library (0x00019EE8..0x0001EE20). */

#include "libc.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern unsigned char g_ncs_init_f6e0;
extern unsigned int g_ncs_sem1_fdf0;
extern unsigned char g_ncs_sem2_fe18[];
extern unsigned int g_nu_fc68;
void *g_ncs_locks[10] = { 0 };

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe44;
extern unsigned int g_ncs_sem3_fdc8[];
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);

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

/* NcsStream is defined in nucleus/nucleus.h */

struct Stream8 {
    int val;
    struct NcsBn bns[32];
    unsigned int pad_284;
    int count;
    int hist[12];
    int overflow;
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

#define NCS_MUL_ADD_STEP(r, a, bl, bh, c) do { \
    unsigned int l, h; \
    h = (a); l = NCS_LO(h); h = NCS_HI(h); \
    NCS_MUL64(l, h, (bl), (bh)); \
    l = l + (c); if (l < (c)) h++; \
    (c) = (r); \
    l = l + (c); if (l < (c)) h++; \
    (c) = h; (r) = l; \
} while (0)

#define NCS_MUL_STEP(r, a, bl, bh, c) do { \
    unsigned int l, h; \
    h = (a); l = NCS_LO(h); h = NCS_HI(h); \
    NCS_MUL64(l, h, (bl), (bh)); \
    l += (c); if (l < (c)) h++; \
    (c) = h; (r) = l; \
} while (0)

#define NCS_SQR64(lo, ho, in) do { \
    unsigned int l, h, m; \
    h = (in); l = NCS_LO(h); h = NCS_HI(h); \
    m = l * h; \
    l *= l; \
    h *= h; \
    h += (m & 0xFFFF8000u) >> 15; \
    m = (m & 0xFFFFu) << 17; \
    l = l + m; if (l < m) h++; \
    (lo) = l; (ho) = h; \
} while (0)

#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)
#define NCS_BN_EXPAND(a, bits) (((((((bits) + 32) - 1) / 32)) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(((bits) / 32) + 1)))
#define NCS_BN_WEXPAND(a, words) (((words) <= (a)->dmax) ? (void *)(a) : bn_expand2((unsigned int *)(a), (unsigned int)(words)))

void BN_CTX_start(struct NcsStream *s);

/* 0x00019F3C: bit length of bignum array. */
unsigned int BN_num_bits(unsigned int **bn)
{
    unsigned int n = (unsigned int)bn[1];
    if (n == 0)
        return 0;
    n--;
    return BN_num_bits_word((unsigned int)bn[0][n]) + (n << 5);
}

/* 0x0001D700: zero 3x20-byte blocks and header/tail fields at +0x40/+0x44. */
void BN_MONT_CTX_init(unsigned char *p)
{
    *(unsigned int *)(p + 0x44) = 0u;
    BN_init(p);
    BN_init(p + 0x14);
    BN_init(p + 0x28);
    *(unsigned int *)(p + 0x40) = 0u;
}

/* 0x00019EE8: bit position of the highest non-zero byte of a 32-bit word (+24/16/8/0). */
int BN_num_bits_word(unsigned int x)
{
    if (x >> 16) {
        if (x & 0xFF000000u)
            return highest_bit_u8((int)(x >> 24)) + 24;
        return highest_bit_u8((int)(x >> 16)) + 16;
    }
    if (x & 0xFF00u)
        return highest_bit_u8((int)(x >> 8)) + 8;
    return highest_bit_u8((int)x);
}

/* 0x00019F68: last word of a bignum array, or -1 when its bit length exceeds 32. */
int BN_get_word(unsigned int **bn)
{
    if ((int)BN_num_bits(bn) > 32)
        return -1;
    {
        int n = (int)bn[1];
        int off = 4 * (n - 1);
        int res = 0;
        while (--n >= 0) {
            res = *(int *)((char *)bn[0] + off);
            off -= 4;
        }
        return res;
    }
}

/* 0x0001C728: push current val onto stream history if count <= 11 and increment count. */
void BN_CTX_start(struct NcsStream *s)
{
    if (s->count <= 11) {
        s->hist[s->count] = s->val;
    }
    s->count = ((volatile struct NcsStream *)s)->count + 1;
}

/* 0x0001C74C: reserve the next 20-byte stream slot (val <= 31, count <= 12). */
struct NcsBn *BN_CTX_get(void *s_raw)
{
    struct Stream8 *s = (struct Stream8 *)s_raw;
    if (s->count > 12 || s->val > 31) {
        if (s->overflow == 0)
            s->overflow = 1;
        return 0;
    }
    {
        char *r = (char *)s + (s->val * 20);
        s->val = s->val + 1;
        return (struct NcsBn *)(r + 4);
    }
}

/* 0x00019FAC: serialize little-endian limb bignum to big-endian byte array. */
int BN_bn2bin(const unsigned int *bn_raw, unsigned char *out)
{
    const struct NcsBn *bn = (const struct NcsBn *)bn_raw;
    int n = ((int)BN_num_bits((unsigned int **)bn) + 7) / 8;
    int i = n;

    while (i-- > 0) {
        unsigned int l = bn->d[i / 4];
        *out++ = (unsigned char)(l >> (8 * (i % 4)));
    }
    return n;
}

/* 0x0001A008: compare two multi-precision unsigned integers (a vs b). */
int BN_ucmp(const struct NcsBn *a, const struct NcsBn *b)
{
    int i = a->top - b->top;
    const unsigned int *ap;
    const unsigned int *bp;

    if (i != 0)
        return i;
    ap = a->d;
    bp = b->d;
    for (i = a->top - 1; i >= 0; i--) {
        unsigned int t1 = ap[i];
        unsigned int t2 = bp[i];
        if (t1 != t2)
            return t1 > t2 ? 1 : -1;
    }
    return 0;
}

/* 0x0001A068: compare two signed multi-precision bignums (null-safe). */
int BN_cmp(const struct NcsBn *a, const struct NcsBn *b)
{
    int i, gt, lt;
    unsigned int t1, t2;

    if (!a || !b) {
        if (a)
            return -1;
        return b ? 1 : 0;
    }
    if (a->neg != b->neg) {
        if (a->neg == 0)
            return 1;
        return -1;
    }
    if (!a->neg) {
        gt = 1;
        lt = -1;
    } else {
        gt = -1;
        lt = 1;
    }
    if (a->top > b->top)
        return gt;
    if (a->top < b->top)
        return lt;
    for (i = a->top - 1; i >= 0; i--) {
        t1 = a->d[i];
        t2 = b->d[i];
        if (t1 > t2)
            return gt;
        if (t1 < t2)
            return lt;
    }
    return 0;
}

/* 0x0001C108: multi-precision multiply-add (rp[i] += ap[i] * w), returning carry. */
unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int c = 0u;
    unsigned int bl, bh;

    if (num <= 0)
        return 0u;
    bl = NCS_LO(w);
    bh = NCS_HI(w);
    for (;;) {
        NCS_MUL_ADD_STEP(rp[0], ap[0], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[1], ap[1], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[2], ap[2], bl, bh, c);
        if (--num == 0) break;
        NCS_MUL_ADD_STEP(rp[3], ap[3], bl, bh, c);
        if (--num == 0) break;
        ap += 4;
        rp += 4;
    }
    return c;
}

/* 0x0001C2A4: multi-precision multiply (rp[i] = ap[i] * w), returning carry. */
unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w)
{
    unsigned int carry = 0u;
    unsigned int bl, bh;

    if (num <= 0)
        return 0u;
    bl = NCS_LO(w);
    bh = NCS_HI(w);
    for (;;) {
        NCS_MUL_STEP(rp[0], ap[0], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[1], ap[1], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[2], ap[2], bl, bh, carry);
        if (--num == 0) break;
        NCS_MUL_STEP(rp[3], ap[3], bl, bh, carry);
        if (--num == 0) break;
        ap += 4;
        rp += 4;
    }
    return carry;
}

/* 0x0001C414: multi-precision square words (rp[2*i..2*i+1] = ap[i]^2). */
void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num)
{
    if (num <= 0)
        return;
    for (;;) {
        NCS_SQR64(rp[0], rp[1], ap[0]);
        if (--num == 0) break;
        NCS_SQR64(rp[2], rp[3], ap[1]);
        if (--num == 0) break;
        NCS_SQR64(rp[4], rp[5], ap[2]);
        if (--num == 0) break;
        NCS_SQR64(rp[6], rp[7], ap[3]);
        if (--num == 0) break;
        ap += 4;
        rp += 8;
    }
}

/* 0x0001C528: multi-precision add words (rp[i] = ap[i] + bp[i]), returning carry. */
unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num)
{
    unsigned int c, l, t;

    if (num <= 0)
        return 0u;
    c = 0u;
    for (;;) {
        t = ap[0]; t += c; c = (t < c); l = t + bp[0]; c += (l < t); rp[0] = l;
        if (--num <= 0) break;
        t = ap[1]; t += c; c = (t < c); l = t + bp[1]; c += (l < t); rp[1] = l;
        if (--num <= 0) break;
        t = ap[2]; t += c; c = (t < c); l = t + bp[2]; c += (l < t); rp[2] = l;
        if (--num <= 0) break;
        t = ap[3]; t += c; c = (t < c); l = t + bp[3]; c += (l < t); rp[3] = l;
        if (--num <= 0) break;
        ap += 4;
        bp += 4;
        rp += 4;
    }
    return c;
}

/* 0x0001C618: 64-by-32 unsigned division (Knuth normalized 16-bit limbs). */
unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d)
{
    unsigned int dh, dl, q, ret = 0u, th, tl, t;
    int i, count = 2;

    if (d == 0u)
        return 0xFFFFFFFFu;
    i = BN_num_bits_word(d);
    i = 32 - i;
    if (h >= d)
        h -= d;
    if (i) {
        d <<= i;
        h = (h << i) | (l >> (32 - i));
        l <<= i;
    }
    dh = (d & 0xFFFF0000u) >> 16;
    dl = d & 0xFFFFu;
    for (;;) {
        if ((h >> 16) == dh)
            q = 0xFFFFu;
        else
            q = h / dh;
        th = q * dh;
        tl = dl * q;
        for (;;) {
            t = h - th;
            if ((t & 0xFFFF0000u) ||
                (tl <= ((t << 16) | ((l & 0xFFFF0000u) >> 16))))
                break;
            q--;
            th -= dh;
            tl -= dl;
        }
        t = tl >> 16;
        tl = (tl << 16) & 0xFFFF0000u;
        th += t;
        if (l < tl)
            th++;
        l -= tl;
        if (h < th) {
            h += d;
            q--;
        }
        h -= th;
        if (--count == 0)
            break;
        ret = q << 16;
        h = (h << 16) | (l >> 16);
        l = (l & 0xFFFFu) << 16;
    }
    ret |= q;
    return ret;
}

/* 0x0001E144: schoolbook multi-precision square (r = a[0..n-1]^2, using scratch tmp). */
void bn_sqr_normal(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp)
{
    int i, j, max;
    const unsigned int *ap;
    unsigned int *rp;

    max = n * 2;
    ap = a;
    rp = r;
    rp[0] = rp[max - 1] = 0u;
    rp++;
    j = n;
    if (--j > 0) {
        ap++;
        rp[j] = bn_mul_words(rp, ap, j, ap[-1]);
        rp += 2;
    }
    for (i = n - 2; i > 0; i--) {
        j--;
        ap++;
        rp[j] = bn_mul_add_words(rp, ap, j, ap[-1]);
        rp += 2;
    }
    bn_add_words(r, r, r, max);
    bn_sqr_words(tmp, a, n);
    bn_add_words(r, r, tmp, max);
}

/* 0x0001E588: divide multi-precision unsigned bignum by 32-bit word, returning remainder. */
unsigned int BN_div_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    unsigned int ret;
    int i;

    if (bn->top == 0)
        return 0u;
    ret = 0u;
    for (i = bn->top - 1; i >= 0; i--) {
        unsigned int l = bn->d[i];
        unsigned int d = bn_div_words(ret, l, w);
        ret = l - d * w;
        bn->d[i] = d;
    }
    if (bn->top > 0 && bn->d[bn->top - 1] == 0u)
        bn->top--;
    return ret;
}

/* 0x0001A208: free NCS bigint buffer/struct according to ownership flags. */
void BN_free(unsigned int *bn)
{
    if (!bn)
        return;
    if (bn[0] != 0u && !(bn[4] & 2u)) {
        if (DMC_Deallocate_Memory((void *)bn[0]) != 0)
            g_ncs_fe44 = 2u;
    }
    bn[4] |= 0x8000u;
    if (bn[4] & 1u) {
        if (DMC_Deallocate_Memory(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001A274: allocate and initialize a 20-byte NCS bigint header (flags = 1). */
unsigned int *BN_new(void)
{
    unsigned int *p = 0;

    if (DMC_Allocate_Memory(g_ncs_fe40, &p, 20u, 0u) == 0) {
        p[4] = 1u;
        p[1] = 0u;
        p[3] = 0u;
        p[2] = 0u;
        p[0] = 0u;
    }
    return p;
}

/* 0x0001A2D4: allocate and clone an NCS bigint word array to (words + 1) words. */
void *bn_expand_internal(unsigned int *bn_raw, int words)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    void *p;
    void *res = 0;
    unsigned int bytes;

    if (words < 0x1000000 && !(bn->flags & 2)) {
        bytes = (unsigned int)(words + 1) << 2;
        if (DMC_Allocate_Memory(g_ncs_fe40, &p, bytes, 0u) == 0) {
            res = p;
            memset(res, 0, bytes);
            memcpy(p, bn->d, (unsigned int)bn->top << 2);
        }
    }
    return res;
}

/* 0x0001A560: assign a single 32-bit word value to an NCS bigint. */
int BN_set_word(unsigned int *bn, unsigned int val)
{
    if ((int)bn[2] <= 0 && !bn_expand2(bn, 2u))
        return 0;
    bn[1] = 0u;
    bn[3] = 0u;
    *(unsigned int *)bn[0] = val;
    if (*(unsigned int *)bn[0] != 0u) {
        bn[1] = 1u;
        return 1;
    }
    return 1;
}

/* 0x0001A5BC: copy NCS bigint src into dst, growing dst if needed. */
struct NcsBn *BN_copy(struct NcsBn *dst, const struct NcsBn *src)
{
    if (dst == src)
        return dst;
    if (src->top > dst->dmax && !bn_expand2(dst, (unsigned int)src->top))
        return 0;
    memcpy(dst->d, src->d, (unsigned int)(src->top * 4));
    dst->top = src->top;
    if (dst->top == 0 && dst->d != 0)
        dst->d[0] = 0u;
    dst->neg = src->neg;
    return dst;
}

/* 0x0001A67C: zero-wipe and free an NCS bigint buffer and struct. */
void BN_clear_free(struct NcsBn *bn_s)
{
    unsigned int *bn = (unsigned int *)bn_s;
    unsigned int dyn;

    if (!bn)
        return;
    if (bn[0] != 0u) {
        memset((void *)bn[0], 0, bn[2] << 2);
        if (!(bn[4] & 2u)) {
            if (DMC_Deallocate_Memory((void *)bn[0]) != 0)
                g_ncs_fe44 = 2u;
        }
    }
    dyn = bn[4] & 1u;
    memset(bn, 0, 20u);
    if (dyn) {
        if (DMC_Deallocate_Memory(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001A348: grow NCS bigint word array to new_words if larger. */
void *bn_expand2(struct NcsBn *bn, unsigned int words)
{
    if ((int)words > bn->dmax) {
        void *np = bn_expand_internal((unsigned int *)bn, (int)words);
        if (np) {
            if (bn->d != 0 && DMC_Deallocate_Memory(bn->d) != 0)
                g_ncs_fe44 = 2u;
            bn->d = (unsigned int *)np;
            bn->dmax = (int)words;
        } else {
            bn = 0;
        }
    }
    return bn;
}

/* 0x0001C050: moved to src/ncs_bn_add.c. */

/* 0x0001C7DC: moved to src/ncs_bn_ctx.c. */

/* 0x0001D5EC: multiply a*b mod ctx and adjust negative sign by adding m. */
int BN_nnmod(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx)
{
    if (!BN_div(0, r, a, m, ctx))
        return 0;
    if (r[3] == 0u)
        return 1;
    if (m[3] != 0u)
        return BN_sub(r, r, m);
    return BN_add(r, r, m);
}

/* 0x0001D8F0: free 3 NCS bigints inside ctx and optionally free ctx. */
void BN_MONT_CTX_free(unsigned int *ctx)
{
    if (!ctx)
        return;
    BN_free(&ctx[0]);
    BN_free(&ctx[5]);
    BN_free(&ctx[10]);
    if (ctx[16] & 1u) {
        if (DMC_Deallocate_Memory((void *)(ctx)) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001E350: multiply NCS bigint by single 32-bit word. */
int BN_mul_word(unsigned int *bn, unsigned int w)
{
    unsigned int carry;

    if (bn[1] != 0u) {
        if (w == 0u)
            return BN_set_word(bn, 0u) != 0;
        carry = bn_mul_words((unsigned int *)bn[0], (const unsigned int *)bn[0], (int)bn[1], w);
        if (carry != 0u) {
            if ((int)bn[1] >= (int)bn[2] && !bn_expand2(bn, bn[1] + 1u))
                return 0;
            {
                unsigned int *d = (unsigned int *)bn[0];
                int top = (int)bn[1];
                d[top] = carry;
                bn[1] = (unsigned int)(top + 1);
            }
        }
    }
    return 1;
}

/* 0x0001E610: compute a^w? (BN_div(a, w) -> bitlen/val via BN_get_word). */
int BN_mod_word(unsigned int *a, unsigned int w)
{
    unsigned int tmp1[5], tmp2[5];
    unsigned int *ctx;
    int res = 0;

    BN_init(tmp1);
    BN_init(tmp2);
    ctx = BN_CTX_new();
    if (ctx) {
        if (BN_set_word(tmp1, w) && BN_div(0, tmp2, a, tmp1, ctx))
            res = BN_get_word((unsigned int **)tmp2);
        BN_CTX_free(ctx);
    }
    BN_free(tmp1);
    BN_free(tmp2);
    return res;
}

/* 0x0001A3A4: set bit index bit_idx in NCS bigint word array, growing as needed. */
int BN_set_bit(unsigned int *bn_raw, int bit_idx)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int word = bit_idx / 32;

    if (bn->top <= word) {
        int i;
        if (word >= bn->dmax && !bn_expand2((unsigned int *)bn, (unsigned int)(word + 1)))
            return 0;
        for (i = bn->top; i < word + 1; i++)
            bn->d[i] = 0u;
        bn->top = word + 1;
    }
    bn->d[word] |= (1u << (bit_idx % 32));
    return 1;
}

/* 0x0001D66C: compute bigint op on ctx stack and apply BN_nnmod. */
int BN_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    BN_CTX_start((struct NcsStream *)ctx);
    tmp = (int *)BN_CTX_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = BN_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = BN_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && BN_nnmod(r, (unsigned int *)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    BN_CTX_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001DBE0: compute bigint op on ctx stack and apply BN_from_montgomery. */
int BN_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    BN_CTX_start((struct NcsStream *)ctx);
    tmp = (int *)BN_CTX_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = BN_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = BN_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && BN_from_montgomery(r, (int)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    BN_CTX_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001A444: decode big-endian byte string into NCS bigint. */
unsigned int *BN_bin2bn(const unsigned char *s, int len, unsigned int *ret)
{
    struct NcsBn *bn;
    unsigned int i, m, n, l;

    if (!ret)
        ret = BN_new();
    if (!ret)
        return 0;
    bn = (struct NcsBn *)ret;
    l = 0u;
    n = (unsigned int)len;
    if (n == 0u) {
        bn->top = 0;
        return ret;
    }
    if (NCS_BN_EXPAND(bn, (int)(n + 2) * 8) == 0)
        return 0;
    i = ((n - 1u) / 4u) + 1u;
    m = (n - 1u) % 4u;
    bn->top = (int)i;
    bn->neg = 0;
    while (n-- > 0u) {
        l = (l << 8) | *(s++);
        if (m-- == 0u) {
            bn->d[--i] = l;
            l = 0u;
            m = 3u;
        }
    }
    NCS_BN_FIX_TOP(bn);
    return ret;
}

/* 0x0001BE50, 0x0001BF58: moved to src/ncs_bn_add.c. */

/* 0x0001E3D4: add single u32 word to signed NCS bigint. */
int BN_add_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i = 0;

    if (bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = BN_sub_word(bn_raw, w);
        if (!((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0))
            bn->neg = !bn->neg;
        return r;
    }
    if (bn->top >= bn->dmax && !bn_expand2(bn_raw, (unsigned int)(bn->top + 1)))
        return 0;
    for (;;) {
        unsigned int v = (i < bn->top) ? (bn->d[i] + w) : w;
        bn->d[i] = v;
        if (w <= v)
            break;
        w = 1u;
        i++;
    }
    if (i >= bn->top)
        bn->top++;
    return 1;
}

/* 0x0001E4A8: subtract single u32 word from signed NCS bigint. */
int BN_sub_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i;

    if ((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0 || bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = BN_add_word(bn_raw, w);
        bn->neg = 1;
        return r;
    }
    if (bn->top == 1 && bn->d[0] < w) {
        bn->d[0] = w - bn->d[0];
        bn->neg = 1;
        return 1;
    }
    for (i = 0; ; ) {
        if (bn->d[i] >= w) {
            bn->d[i] -= w;
            break;
        } else {
            bn->d[i] = bn->d[i] - w;
            i++;
            w = 1u;
        }
    }
    if (bn->d[i] == 0u && i == bn->top - 1)
        bn->top--;
    return 1;
}

/* 0x0001EE20: moved to src/ncs_bn_gcd.c. */

/* 0x0001BD10: moved to src/ncs_bn_add.c. */

/* 0x0001DD48: signed NCS bigint multiplication (r = a * b). */
int BN_mul(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, void *ctx_raw)
{
    struct Stream8 *ctx = (struct Stream8 *)ctx_raw;
    struct NcsBn *rr;
    int top, al, bl;
    int ret = 0;

    al = a->top;
    bl = b->top;
    if ((al == 0) || (bl == 0)) {
        if (!BN_set_word((unsigned int *)r, 0u))
            goto err;
        return 1;
    }
    top = al + bl;
    BN_CTX_start((struct NcsStream *)ctx);
    if ((r == a) || (r == b)) {
        if ((rr = (struct NcsBn *)BN_CTX_get(ctx)) == 0)
            goto err;
    } else {
        rr = r;
    }
    rr->neg = a->neg ^ b->neg;
    if (NCS_BN_WEXPAND(rr, top) == 0)
        goto err;
    rr->top = top;
    bn_mul_normal(rr->d, a->d, al, b->d, bl);
    NCS_BN_FIX_TOP(rr);
    if (r != rr) {
        if (!BN_copy(r, rr))
            goto err;
    }
    ret = 1;
err:
    BN_CTX_end(ctx);
    return ret;
}

/* 0x0001DE7C: right-shift NCS bigint by n bits. */
int BN_rshift(struct NcsBn *r, const struct NcsBn *a, int n)
{
    int i, j, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l, tmp;

    nw = n / 32;
    rb = n % 32;
    lb = 32 - rb;
    if (nw > a->top || a->top == 0)
        return BN_set_word((unsigned int *)r, 0u);
    if (r != a) {
        r->neg = a->neg;
        if (NCS_BN_WEXPAND(r, a->top - nw + 1) == 0)
            return 0;
    } else {
        if (n == 0)
            return 1;
    }
    f = &a->d[nw];
    t = r->d;
    j = a->top - nw;
    r->top = j;
    if (rb == 0) {
        for (i = j + 1; i > 0; i--)
            *t++ = *f++;
    } else {
        l = *f++;
        for (i = 1; i < j; i++) {
            tmp = l >> rb;
            l = *f++;
            *t++ = tmp | (l << lb);
        }
        *t++ = l >> rb;
    }
    *t = 0u;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001DFE0: left-shift NCS bigint by n bits. */
int BN_lshift(struct NcsBn *r, const struct NcsBn *a, int n)
{
    int i, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l;

    r->neg = a->neg;
    if (a->top + (n / 32) >= r->dmax && !bn_expand2(r, (unsigned int)(a->top + (n / 32) + 1)))
        return 0;
    nw = n / 32;
    lb = n % 32;
    rb = 32 - lb;
    f = a->d;
    t = r->d;
    t[a->top + nw] = 0u;
    if (lb == 0) {
        for (i = a->top - 1; i >= 0; i--)
            t[nw + i] = f[i];
    } else {
        for (i = a->top - 1; i >= 0; i--) {
            l = f[i];
            t[nw + i + 1] |= l >> rb;
            t[nw + i] = l << lb;
        }
    }
    memset(t, 0, (unsigned int)nw * sizeof(t[0]));
    r->top = a->top + nw + 1;
    NCS_BN_FIX_TOP(r);
    return 1;
}

/* 0x0001E21C: square NCS bigint (r = a^2). */
int BN_sqr(unsigned int *r_raw, const unsigned int *a_raw, void *ctx_raw)
{
    struct Stream8 *ctx = (struct Stream8 *)ctx_raw;
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int max, al;
    int ret = 0;
    struct NcsBn *tmp, *rr;

    al = a->top;
    if (al <= 0) {
        r->top = 0;
        return 1;
    }
    BN_CTX_start((struct NcsStream *)ctx);
    rr = (a_raw != r_raw) ? r : (struct NcsBn *)BN_CTX_get(ctx);
    tmp = (struct NcsBn *)BN_CTX_get(ctx);
    if (tmp == 0)
        goto err;
    max = al + al;
    if (NCS_BN_WEXPAND(rr, max + 1) == 0)
        goto err;
    if (al == 4) {
        unsigned int t[8];
        bn_sqr_normal(rr->d, a->d, 4, t);
    } else if (al == 8) {
        unsigned int t[16];
        bn_sqr_normal(rr->d, a->d, 8, t);
    } else {
        if (NCS_BN_WEXPAND(tmp, max) == 0)
            goto err;
        bn_sqr_normal(rr->d, a->d, al, tmp->d);
    }
    rr->top = max;
    rr->neg = 0;
    if ((max > 0) && (rr->d[max - 1] == 0u))
        rr->top--;
    if (rr != r && !BN_copy(r_raw, rr))
        goto err;
    ret = 1;
err:
    BN_CTX_end(ctx);
    return ret;
}

/* 0x0001ECDC: moved to src/ncs_bn_gcd.c. */

/* 0x0001D72C: compute Montgomery context (R^2 mod n, n0 = -n^-1 mod 2^32). */
int BN_MONT_CTX_set(unsigned int *mont_raw, const unsigned int *mod_raw, unsigned int *ctx)
{
    struct NcsMont *mont = (struct NcsMont *)mont_raw;
    const struct NcsBn *mod = (const struct NcsBn *)mod_raw;
    struct NcsBn Ri;
    struct NcsBn *R;
    struct NcsBn tmod;
    unsigned int buf[2];

    BN_init(&Ri);
    R = &mont->rr;
    if (!BN_copy(&mont->n, mod)) goto err;
    mont->n.neg = 0;
    mont_raw[17] = (unsigned int)(((int)BN_num_bits((unsigned int **)mod) + 31) / 32 * 32);
    if (!BN_set_word((unsigned int *)R, 0u)) goto err;
    if (!BN_set_bit((unsigned int *)R, 32)) goto err;
    buf[0] = mod->d[0];
    buf[1] = 0u;
    tmod.d = buf;
    tmod.top = 1;
    tmod.dmax = 2;
    tmod.neg = 0;
    if (BN_mod_inverse(&Ri, R, &tmod, ctx) == 0) goto err;
    if (!BN_lshift(&Ri, &Ri, 32)) goto err;
    if (!((Ri.top == 1 && Ri.d[0] == 0u) || Ri.top == 0)) {
        if (!BN_sub_word((unsigned int *)&Ri, 1u)) goto err;
    } else {
        if (!BN_set_word((unsigned int *)&Ri, 0xFFFFFFFFu)) goto err;
    }
    if (!BN_div(&Ri, 0, &Ri, &tmod, ctx)) goto err;
    mont_raw[15] = (Ri.top > 0) ? Ri.d[0] : 0u;
    BN_free((unsigned int *)&Ri);
    if (!BN_set_word((unsigned int *)R, 0u)) goto err;
    if (!BN_set_bit((unsigned int *)R, (int)(mont_raw[17] * 2u))) goto err;
    if (!BN_div(0, R, R, &mont->n, ctx)) goto err;
    return 1;
err:
    return 0;
}

int BN_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx)
{
    struct NcsBn *dst = (struct NcsBn *)dst_raw;
    const struct NcsBn *src = (const struct NcsBn *)src_addr;
    struct NcsMont *mont = (struct NcsMont *)mont_raw;
    struct NcsBn *t;
    int nl;
    int ri_words;
    int total;
    int i;
    unsigned int *rp;
    unsigned int *mp;
    unsigned int n0;
    const unsigned int *np;
    int ok = 0;

    BN_CTX_start((struct NcsStream *)ctx);
    t = (struct NcsBn *)BN_CTX_get((struct Stream8 *)ctx);
    if (t == 0 || BN_copy((unsigned int *)t, (const unsigned int *)src) == 0)
        goto err;
    nl = mont->n.top;
    ri_words = mont->ri / 32;
    if (nl == 0 || ri_words == 0) {
        t->top = 0;
        return 1;
    }
    total = nl + 1 + ri_words;
    if ((total > t->dmax && bn_expand2((unsigned int *)t, (unsigned int)total) == 0) ||
        (total > dst->dmax && bn_expand2((unsigned int *)dst, (unsigned int)total) == 0))
        goto err;
    t->neg = src->neg ^ mont->n.neg;
    np = mont->n.d;
    rp = t->d;
    mp = &t->d[nl];
    for (i = t->top; i < total; i++)
        t->d[i] = 0u;
    t->top = total;
    n0 = mont->n0;
    for (i = 0; i < nl; i++) {
        unsigned int v = bn_mul_add_words(rp, np, nl, rp[0] * n0);
        mp++;
        rp++;
        if ((mp[-1] += v) >= v)
            continue;
        else {
            int x;
            if ((++mp[0]) != 0u) continue;
            if ((++mp[1]) != 0u) continue;
            for (x = 2; (++mp[x]) == 0u; x++) ;
        }
    }
    NCS_BN_FIX_TOP(t);
    if (BN_rshift((unsigned int *)dst, (unsigned int *)t, mont->ri) != 0) {
        if (BN_ucmp((const unsigned int *)dst, (const unsigned int *)&mont->n) >= 0) {
            if (!BN_usub((unsigned int *)dst, (const unsigned int *)dst, (const unsigned int *)&mont->n))
                goto err;
        }
        ok = 1;
    }
err:
    BN_CTX_end((struct Stream8 *)ctx);
    return ok;
}

extern struct NcsBn g_ncs_fe48[];

/* Reciprocal context (52 bytes; every call that takes it is a stub in this ROM). */
struct NcsRecp {
    struct NcsBn n;
    struct NcsBn nr;
    int num_bits;
    int shift;
    int flags;
};

/* The order of the local declarations here decides GCC's register choice. */
int BN_mod_exp_recp(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    int i;
    struct NcsBn *prev;
    int j;
    int bits;
    struct NcsBn *cur;
    int wstart;
    int wvalue;
    int wend;
    const struct NcsBn *m = (const struct NcsBn *)m_raw;
    struct NcsRecp recp;
    int start = 1;
    struct NcsBn *aa;
    struct NcsBn *val = g_ncs_fe48;
    int window;
    int ts = 0;
    int ret = 0;

    bits = (int)BN_num_bits((unsigned int **)p);
    if (bits == 0) {
        ret = BN_set_word((unsigned int *)r, 1u);
        return ret;
    }
    BN_CTX_start((struct NcsStream *)ctx);
    if ((aa = (struct NcsBn *)BN_CTX_get((struct Stream8 *)ctx)) == 0)
        goto err;
    BN_RECP_CTX_init(&recp);
    if (m->neg) {
        if (!BN_copy((unsigned int *)aa, (const unsigned int *)m))
            goto err;
        aa->neg = 0;
        if (BN_RECP_CTX_set(&recp, aa, ctx) <= 0)
            goto err;
    } else {
        if (BN_RECP_CTX_set(&recp, m, ctx) <= 0)
            goto err;
    }
    if (SMC_Obtain_Semaphore(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err;
    }
    BN_init(&g_ncs_fe48[0]);
    ts = 1;
    if (!BN_nnmod((unsigned int *)&g_ncs_fe48[0], (unsigned int *)a, (unsigned int *)m, ctx))
        goto err;
    if ((g_ncs_fe48[0].top == 1 && g_ncs_fe48[0].d[0] == 0u) || g_ncs_fe48[0].top == 0) {
        ret = BN_set_word((unsigned int *)r, 0u);
        goto err;
    }
    if (bits >= 672)
        window = 6;
    else if (bits > 239)
        window = 5;
    else if (bits > 79)
        window = 4;
    else if (bits > 23)
        window = 3;
    else
        window = 1;
    if (window > 1) {
        if (!BN_mod_mul_reciprocal(aa, &g_ncs_fe48[0], &g_ncs_fe48[0], &recp, ctx))
            goto err;
        j = 1 << (window - 1);
        prev = val;
        for (i = 1; i < j; i++) {
            cur = prev + 1;
            BN_init(cur);
            if (!BN_mod_mul_reciprocal(cur, prev, aa, &recp, ctx))
                goto err;
            prev = cur;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!BN_set_word((unsigned int *)r, 1u))
        goto err;
    for (;;) {
        if (BN_is_bit_set(p, wstart) == 0) {
            if (!start) {
                if (!BN_mod_mul_reciprocal(r, r, r, &recp, ctx))
                    goto err;
            }
            if (wstart == 0)
                break;
            wstart--;
            continue;
        }
        j = wstart;
        wvalue = 1;
        wend = 0;
        for (i = 1; i < window; i++) {
            if (wstart - i < 0)
                break;
            if (BN_is_bit_set(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!BN_mod_mul_reciprocal(r, r, r, &recp, ctx))
                    goto err;
            }
        }
        if (!BN_mod_mul_reciprocal(r, r, &g_ncs_fe48[wvalue >> 1], &recp, ctx))
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    ret = 1;
err:
    BN_CTX_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        BN_clear_free((unsigned int *)&g_ncs_fe48[i]);
    if (SMC_Release_Semaphore(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    BN_RECP_CTX_free(&recp);
    return ret;
}

/* BN_div moved to src/ncs_bn_div.c. */

/* 0x0001CD88: Montgomery sliding-window modular exponentiation (NCS bigint). */
/* The order of the local declarations here decides GCC's register choice. */
int BN_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw)
{
    struct NcsBn *rr = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *m = (struct NcsBn *)m_raw;
    struct NcsMont *in_mont = (struct NcsMont *)mont_in_raw;
    int i;
    int j;
    int window;
    int wstart;
    struct NcsBn *aa;
    struct NcsBn *d;
    int ts = 0;
    int wvalue;
    struct NcsMont *mont = 0;
    int ret = 0;
    int bits;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int start = 1;
    int wend;
    struct NcsBn *r;
    struct NcsBn *prev;
    struct NcsBn *cur;

    if ((m->d[0] & 1u) == 0u)
        return 0;
    bits = (int)BN_num_bits((unsigned int **)p);
    if (bits == 0) {
        ret = BN_set_word((unsigned int *)rr, 1u);
        return ret;
    }
    BN_CTX_start((struct NcsStream *)ctx);
    d = (struct NcsBn *)BN_CTX_get((struct Stream8 *)ctx);
    r = (struct NcsBn *)BN_CTX_get((struct Stream8 *)ctx);
    if (d == 0 || r == 0)
        goto err;
    if (in_mont != 0)
        mont = in_mont;
    else {
        if ((mont = (struct NcsMont *)BN_MONT_CTX_new()) == 0)
            goto err;
        if (!BN_MONT_CTX_set((unsigned int *)mont, (unsigned int *)m, ctx))
            goto err;
    }
    if (SMC_Obtain_Semaphore(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err;
    }
    BN_init(&val[0]);
    ts = 1;
    if (a->neg || BN_ucmp((const unsigned int *)a, (const unsigned int *)m) >= 0) {
        if (!BN_nnmod((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx))
            goto err;
        aa = &val[0];
    } else {
        aa = a;
    }
    if ((aa->top == 1 && aa->d[0] == 0u) || aa->top == 0) {
        ret = BN_set_word((unsigned int *)rr, 0u);
        goto err;
    }
    if (!BN_mod_mul_montgomery((unsigned int *)&val[0], (int)aa, (int)&mont->rr, (unsigned int *)mont, ctx))
        goto err;
    if (bits >= 672)
        window = 6;
    else if (bits > 239)
        window = 5;
    else if (bits > 79)
        window = 4;
    else if (bits > 23)
        window = 3;
    else
        window = 1;
    if (window > 1) {
        if (!BN_mod_mul_montgomery((unsigned int *)d, (int)&val[0], (int)&val[0], (unsigned int *)mont, ctx))
            goto err;
        j = 1 << (window - 1);
        prev = val;
        i = 1;
        while (i < j) {
            cur = prev + 1;
            BN_init(cur);
            i++;
            if (!BN_mod_mul_montgomery((unsigned int *)cur, (int)prev, (int)d, (unsigned int *)mont, ctx))
                goto err;
            prev = cur;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!BN_mod_mul_montgomery((unsigned int *)r, (int)get_var_89f4_addr(), (int)&mont->rr, (unsigned int *)mont, ctx))
        goto err;
    for (;;) {
        if (BN_is_bit_set(p, wstart) == 0) {
            if (!start) {
                if (!BN_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
                    goto err;
            }
            if (wstart == 0)
                break;
            wstart--;
            continue;
        }
        j = wstart;
        wvalue = 1;
        wend = 0;
        for (i = 1; i < window; i++) {
            if (wstart - i < 0)
                break;
            if (BN_is_bit_set(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!BN_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
                    goto err;
            }
        }
        if (!BN_mod_mul_montgomery((unsigned int *)r, (int)r, (int)&val[wvalue >> 1], (unsigned int *)mont, ctx))
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    if (!BN_from_montgomery((unsigned int *)rr, (int)r, (unsigned int *)mont, ctx))
        goto err;
    ret = 1;
err:
    if (in_mont == 0 && mont != 0)
        BN_MONT_CTX_free((unsigned int *)mont);
    BN_CTX_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        BN_clear_free((unsigned int *)&val[i]);
    if (SMC_Release_Semaphore(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

/* 0x0001E6B4: moved to src/ncs_bn_gcd.c. */

/* 0x0001C840: moved to src/ncs_bn_ctx.c. */

/* 0x0001D93C: allocate and zero 72-byte NCS context with refcount=1 at +0x40. */
void *BN_MONT_CTX_new(void)
{
    void *p = 0;

    if (DMC_Allocate_Memory(g_ncs_fe40, &p, 72u, 0u) == 0) {
        BN_MONT_CTX_init((unsigned char *)p);
        *(unsigned int *)((unsigned char *)p + 64) = 1u;
    }
    return p;
}


/* 0x0001DC74: schoolbook multi-precision multiply (r = a[0..na-1] * b[0..nb-1]). */
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb)
{
    unsigned int *rr;

    if (na < nb) {
        int itmp = na;
        const unsigned int *ltmp = a;
        na = nb;
        a = b;
        nb = itmp;
        b = ltmp;
    }
    rr = &r[na];
    rr[0] = bn_mul_words(r, a, na, b[0]);
    for (;;) {
        if (--nb <= 0) return;
        rr[1] = bn_mul_add_words(&r[1], a, na, b[1]);
        if (--nb <= 0) return;
        rr[2] = bn_mul_add_words(&r[2], a, na, b[2]);
        if (--nb <= 0) return;
        rr[3] = bn_mul_add_words(&r[3], a, na, b[3]);
        if (--nb <= 0) return;
        rr[4] = bn_mul_add_words(&r[4], a, na, b[4]);
        rr += 4;
        r += 4;
        b += 4;
    }
}

/* 0x0001A630: allocate and copy object via 0x1A274/0x1A5BC, freeing on failure. */
void *BN_dup(const void *src)
{
    unsigned int *dst;
    unsigned int *res;
    if (!src) {
        res = 0;
    } else {
        dst = BN_new();
        if (!dst) {
            res = 0;
        } else {
            res = BN_copy(dst, (const unsigned int *)src);
            if (!res)
                BN_free(dst);
        }
    }
    return res;
}


/* 0x0001A8F8: free three optional pointer fields (+0x34/+0x38/+0x3C). */
int RSA_eay_finish(unsigned int *obj)
{
    if (obj[0x34 / 4])
        BN_MONT_CTX_free((void *)obj[0x34 / 4]);
    if (obj[0x38 / 4])
        BN_MONT_CTX_free((void *)obj[0x38 / 4]);
    if (obj[0x3C / 4])
        BN_MONT_CTX_free((void *)obj[0x3C / 4]);
    return 1;
}


void X509_SIG_free(void *p) { (void)p; }


/* 0x0001C798: pop the last pushed stream value back into val, clearing overflow. */
void BN_CTX_end(struct NcsStream *s)
{
    if (s) {
        int nv;
        if (s->count == 0)
            BN_CTX_start(s);
        nv = (int)s->count - 1;
        s->overflow = 0;
        s->count = (unsigned int)nv;
        if (nv <= 11)
            s->val = s->hist[nv];
    }
}


/* 0x000192D4: free child at +8 (if any) then free obj via 0x17A90. */
void ASN1_STRING_free(void **obj)
{
    if (!obj)
        return;
    if (obj[2])
        ncs_crypto_free(obj[2]);
    obj[2] = 0;
    ncs_crypto_free(obj);
}


/* 0x00019EC0: highest set bit index (1..8) of byte, or 0. */
int highest_bit_u8(int x)
{
    int i;
    for (i = 7; i >= 0; i--) {
        if ((x >> i) & 1)
            return i + 1;
    }
    return 0;
}


/* 0x00017B80: initialize NCS allocator handle and create NCS_SEM1..3 once. */
int Ncs_Init_Sems(unsigned int alloc_handle)
{
    int rc;

    if (g_ncs_init_f6e0 == 1u)
        return 0;
    if (alloc_handle == 0u)
        return -5251;
    g_ncs_fe40 = alloc_handle;
    rc = SMC_Create_Semaphore(&g_ncs_sem1_fdf0, "NCS_SEM1", 1u, 6);
    if (rc == 0) {
        rc = SMC_Create_Semaphore(g_ncs_sem2_fe18, "NCS_SEM2", 1u, 6);
        if (rc == 0)
            rc = SMC_Create_Semaphore(g_ncs_sem3_fdc8, "NCS_SEM3", 1u, 6);
    }
    g_ncs_init_f6e0 = 1u;
    return rc;
}


/* 0x0001A890: allocate and create an "SSL" semaphore with initial count. */
void *Ncs_Create_Ssl_Sem(unsigned int init_count)
{
    unsigned char *sem = (unsigned char *)ncs_crypto_malloc(40u);
    void *ret = 0;

    if (sem) {
        memset(sem, 0, 40u);
        if (SMC_Create_Semaphore(sem, "SSL", init_count, 6) == 0)
            ret = sem;
    }
    return ret;
}


/* 0x000112DC: allocate aligned count u32 words (no suspend) from pool g_nu_fc68 and zero them. */
void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align)
{
    void *p;

    if (DMS_Allocate_Aligned_Memory(&g_nu_fc68, (unsigned int *)&p, count << 2, align, 0u) != 0)
        return 0;
    zero_u32_array(p, count);
    return p;
}


/* 0x00017AF0: allocate/query word via 0xA360, setting g_ncs_fe44 on failure. */
unsigned int ncs_crypto_malloc(unsigned int size)
{
    unsigned int out;
    if (DMC_Allocate_Memory(g_ncs_fe40, &out, size, 0) != 0) {
        g_ncs_fe44 = 1u;
        out = 0;
    }
    return out;
}


/* 0x0001A740: lazily allocate 10 lock handles in g_ncs_locks. */
void ncs_init_locks(void)
{
    unsigned int i;
    for (i = 0u; i < 10u; i++) {
        if (g_ncs_locks[i] == 0u)
            g_ncs_locks[i] = Ncs_Create_Ssl_Sem(1u);
    }
}


/* 0x0001A778: lock/unlock NCS mutex slot type (mode & 1 locks, else unlocks). */
void CRYPTO_lock(int mode, int type)
{
    if (!g_ncs_locks[type])
        ncs_init_locks();
    if (mode & 1)
        nu_obtain_sem(g_ncs_locks[type], -1);
    else
        nu_release_sem(g_ncs_locks[type]);
}


/* 0x0001A7C4: locked integer increment via CRYPTO_lock callback. */
int CRYPTO_add_lock(int *ptr, int delta, int type)
{
    int ret;
    CRYPTO_lock(9, type);
    *ptr += delta;
    ret = *ptr;
    CRYPTO_lock(10, type);
    return ret;
}

/* 0x0001A160: truncate a to its lowest n bits. */
int BN_mask_bits(struct NcsBn *a, int n)
{
    unsigned int *p;
    int w = n / 32;
    int b = n % 32;

    if (w >= a->top)
        return 0;
    if (b == 0) {
        a->top = w;
    } else {
        a->top = w + 1;
        a->d[w] &= ~(0xFFFFFFFFu << b);
    }
    if (a->top > 0) {
        for (p = &a->d[a->top - 1]; a->top > 0; a->top--)
            if (*p--)
                break;
    }
    return 1;
}

/* 0x0001A708: delete the lock semaphores created by ncs_init_locks. */
void ncs_free_locks(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (g_ncs_locks[i]) {
            nu_delete_sem_and_free(g_ncs_locks[i]);
            g_ncs_locks[i] = 0;
        }
    }
}

/* 0x0001A800: create the locks when reason is 1 or 3. */
int ncs_locks_attach(int reason)
{
    if (reason == 1 || reason == 3)
        ncs_init_locks();
    return 1;
}

/* 0x0001D584: r = a^p mod m, with Montgomery reduction if m is odd. */
int BN_mod_exp(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *p,
               const struct NcsBn *m, unsigned int *ctx)
{
    int ret;

    if (m->top > 0 && (m->d[0] & 1u))
        ret = BN_mod_exp_mont((unsigned int *)r, (unsigned int *)a, (const unsigned int *)p,
                              (unsigned int *)m, ctx, 0);
    else
        ret = BN_mod_exp_recp((unsigned int *)r, (unsigned int)a, (const unsigned int *)p,
                              (const unsigned int *)m, ctx);
    return ret;
}
