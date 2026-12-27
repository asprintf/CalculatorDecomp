/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* NCS multi-precision big-integer library (0x00019EE8..0x0001EE20). */

#include "libc.h"

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe44;
extern unsigned int g_ncs_fe48[];
extern unsigned int g_ncs_sem3_fdc8[];
extern int Sem_Obtain(void *sem, int suspend);
extern int Sem_Release(void *sem);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int Dyn_Deallocate(void *block);
extern void *ncs_crypto_malloc(unsigned int size);
extern void ncs_crypto_free(void *ptr);
extern void ncs_err_put_error(int lib, int func, int reason, int file, unsigned int line);
extern void zero_20_bytes(void *p);
extern void zero_704_bytes(void *p);
extern void ncs_bn_ctx_end(void *ctx);
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);
extern int highest_bit_u8_19ec0(int x);
extern int ncs_bn_recp_ctx_set_stub(void);
extern int ncs_bn_mod_mul_recp_stub(void);
extern int asn1_get_bit_1a128(const unsigned int *bn, int bit);
extern void *get_var_89f4_addr(void);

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

struct NcsStream {
    int val;
    unsigned char pad[0x284];
    int count;
    int hist[12];
};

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

unsigned int bn_num_bits(unsigned int **bn);
void zero_3x20_1d700(unsigned char *p);
int bn_num_bits_word(unsigned int x);
int bn_get_word_signed(unsigned int **bn);
void ncs_stream_push(struct NcsStream *s);
int *ncs_bn_ctx_get(struct Stream8 *s);
int bn_bn2bin(const unsigned int *bn_raw, unsigned char *out);
int bn_ucmp(const unsigned int *a_raw, const unsigned int *b_raw);
int bn_cmp(const unsigned int *a_raw, const unsigned int *b_raw);
unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num);
unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);
void bn_sqr_normal(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp);
unsigned int bn_div_word(unsigned int *bn_raw, unsigned int w);
void bn_free(unsigned int *bn);
unsigned int *bn_new(void);
void *bn_expand_clone(unsigned int *bn_raw, int words);
int bn_set_word(unsigned int *bn, unsigned int val);
unsigned int *bn_copy(unsigned int *dst_raw, const unsigned int *src_raw);
void bn_clear_free(unsigned int *bn);
void *bn_expand2(unsigned int *bn_raw, unsigned int words);
int bn_add(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw);
void ncs_bn_ctx_free(unsigned int *ctx);
int bn_mod_norm(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx);
void bn_mont_ctx_free(unsigned int *ctx);
int bn_mul_word(unsigned int *bn, unsigned int w);
int bn_mod_word_via_div(unsigned int *a, unsigned int w);
int bn_set_bit(unsigned int *bn_raw, int bit_idx);
int bn_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
int bn_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret);
int bn_uadd(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw);
int bn_sub(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw);
int bn_add_word(unsigned int *bn_raw, unsigned int w);
int bn_sub_word(unsigned int *bn_raw, unsigned int w);
int bn_gcd(unsigned int *r_raw, const unsigned int *a_in, const unsigned int *b_in, struct Stream8 *ctx);
int bn_usub(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw);
int bn_mul(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw, struct Stream8 *ctx);
int bn_rshift(unsigned int *r_raw, const unsigned int *a_raw, int n);
int bn_lshift(unsigned int *r_raw, const unsigned int *a_raw, int n);
int bn_sqr(unsigned int *r_raw, const unsigned int *a_raw, struct Stream8 *ctx);
int bn_gcd_binary(unsigned int *a, unsigned int *b);
int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
int bn_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx);
int bn_mod_exp_simple(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx);
int bn_div(void *dv_v, unsigned int *rem_raw, unsigned int *num_raw, unsigned int *div_raw, unsigned int *ctx);
int bn_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw);
int bn_mod_inverse(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx);
unsigned int *Ncs_BnCtx_New(void);
void *Ncs_MontCtx_New(void);

/* 0x00019F3C: bit length of bignum array. */
unsigned int bn_num_bits(unsigned int **bn)
{
    unsigned int n = (unsigned int)bn[1];
    if (n == 0)
        return 0;
    n--;
    return bn_num_bits_word((unsigned int)bn[0][n]) + (n << 5);
}

/* 0x0001D700: zero 3x20-byte blocks and header/tail fields at +0x40/+0x44. */
void zero_3x20_1d700(unsigned char *p)
{
    *(unsigned int *)(p + 0x44) = 0u;
    zero_20_bytes(p);
    zero_20_bytes(p + 0x14);
    zero_20_bytes(p + 0x28);
    *(unsigned int *)(p + 0x40) = 0u;
}

/* 0x00019EE8: bit position of the highest non-zero byte of a 32-bit word (+24/16/8/0). */
int bn_num_bits_word(unsigned int x)
{
    if (x >> 16) {
        if (x & 0xFF000000u)
            return highest_bit_u8_19ec0((int)(x >> 24)) + 24;
        return highest_bit_u8_19ec0((int)(x >> 16)) + 16;
    }
    if (x & 0xFF00u)
        return highest_bit_u8_19ec0((int)(x >> 8)) + 8;
    return highest_bit_u8_19ec0((int)x);
}

/* 0x00019F68: last word of a bignum array, or -1 when its bit length exceeds 32. */
int bn_get_word_signed(unsigned int **bn)
{
    if ((int)bn_num_bits(bn) > 32)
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
void ncs_stream_push(struct NcsStream *s)
{
    if (s->count <= 11) {
        s->hist[s->count] = s->val;
    }
    s->count = ((volatile struct NcsStream *)s)->count + 1;
}

/* 0x0001C74C: reserve the next 20-byte stream slot (val <= 31, count <= 12). */
int *ncs_bn_ctx_get(struct Stream8 *s)
{
    if (s->count > 12 || s->val > 31) {
        if (s->overflow == 0)
            s->overflow = 1;
        return 0;
    }
    {
        char *r = (char *)s + (s->val * 20);
        s->val = s->val + 1;
        return (int *)(r + 4);
    }
}

/* 0x00019FAC: serialize little-endian limb bignum to big-endian byte array. */
int bn_bn2bin(const unsigned int *bn_raw, unsigned char *out)
{
    const struct NcsBn *bn = (const struct NcsBn *)bn_raw;
    int n = ((int)bn_num_bits((unsigned int **)bn) + 7) / 8;
    int i = n;

    while (i-- > 0) {
        unsigned int l = bn->d[i / 4];
        *out++ = (unsigned char)(l >> (8 * (i % 4)));
    }
    return n;
}

/* 0x0001A008: compare two multi-precision unsigned integers (a vs b). */
int bn_ucmp(const unsigned int *a_raw, const unsigned int *b_raw)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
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
int bn_cmp(const unsigned int *a_raw, const unsigned int *b_raw)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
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
    i = bn_num_bits_word(d);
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
unsigned int bn_div_word(unsigned int *bn_raw, unsigned int w)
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
void bn_free(unsigned int *bn)
{
    if (!bn)
        return;
    if (bn[0] != 0u && !(bn[4] & 2u)) {
        if (Dyn_Deallocate((void *)bn[0]) != 0)
            g_ncs_fe44 = 2u;
    }
    bn[4] |= 0x8000u;
    if (bn[4] & 1u) {
        if (Dyn_Deallocate(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001A274: allocate and initialize a 20-byte NCS bigint header (flags = 1). */
unsigned int *bn_new(void)
{
    unsigned int *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 20u, 0u) == 0) {
        p[4] = 1u;
        p[1] = 0u;
        p[3] = 0u;
        p[2] = 0u;
        p[0] = 0u;
    }
    return p;
}

/* 0x0001A2D4: allocate and clone an NCS bigint word array to (words + 1) words. */
void *bn_expand_clone(unsigned int *bn_raw, int words)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    void *p;
    void *res = 0;
    unsigned int bytes;

    if (words < 0x1000000 && !(bn->flags & 2)) {
        bytes = (unsigned int)(words + 1) << 2;
        if (Dyn_Allocate(g_ncs_fe40, &p, bytes, 0u) == 0) {
            res = p;
            memset(res, 0, bytes);
            memcpy_thunk(p, bn->d, (unsigned int)bn->top << 2);
        }
    }
    return res;
}

/* 0x0001A560: assign a single 32-bit word value to an NCS bigint. */
int bn_set_word(unsigned int *bn, unsigned int val)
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
unsigned int *bn_copy(unsigned int *dst_raw, const unsigned int *src_raw)
{
    struct NcsBn *dst = (struct NcsBn *)dst_raw;
    const struct NcsBn *src = (const struct NcsBn *)src_raw;

    if (dst == src)
        return (unsigned int *)dst;
    if (src->top > dst->dmax && !bn_expand2((unsigned int *)dst, (unsigned int)src->top))
        return 0;
    memcpy_thunk(dst->d, src->d, (unsigned int)(src->top * 4));
    dst->top = src->top;
    if (dst->top == 0 && dst->d != 0)
        dst->d[0] = 0u;
    dst->neg = src->neg;
    return (unsigned int *)dst;
}

/* 0x0001A67C: zero-wipe and free an NCS bigint buffer and struct. */
void bn_clear_free(unsigned int *bn)
{
    unsigned int dyn;

    if (!bn)
        return;
    if (bn[0] != 0u) {
        memset((void *)bn[0], 0, bn[2] << 2);
        if (!(bn[4] & 2u)) {
            if (Dyn_Deallocate((void *)bn[0]) != 0)
                g_ncs_fe44 = 2u;
        }
    }
    dyn = bn[4] & 1u;
    memset(bn, 0, 20u);
    if (dyn) {
        if (Dyn_Deallocate(bn) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001A348: grow NCS bigint word array to new_words if larger. */
void *bn_expand2(unsigned int *bn_raw, unsigned int words)
{
    if ((int)words > (int)((struct NcsBn *)bn_raw)->dmax) {
        void *np = bn_expand_clone(bn_raw, (int)words);
        if (np) {
            if (((struct NcsBn *)bn_raw)->d != 0 && Dyn_Deallocate(((struct NcsBn *)bn_raw)->d) != 0)
                g_ncs_fe44 = 2u;
            ((struct NcsBn *)bn_raw)->d = (unsigned int *)np;
            ((struct NcsBn *)bn_raw)->dmax = (int)words;
        } else {
            bn_raw = 0;
        }
    }
    return bn_raw;
}

/* 0x0001C050: signed NCS bigint add (a + b). */
int bn_add(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    const struct NcsBn *tmp;
    int a_neg = a->neg, ret;

    if (a_neg ^ b->neg) {
        if (a_neg) {
            tmp = a; a = b; b = (struct NcsBn *)tmp;
        }
        if (bn_ucmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
            if (!bn_usub(r_raw, (const unsigned int *)b, (const unsigned int *)a))
                return 0;
            r->neg = 1;
        } else {
            if (!bn_usub(r_raw, (const unsigned int *)a, (const unsigned int *)b))
                return 0;
            r->neg = 0;
        }
        return 1;
    }
    if (!bn_uadd(r_raw, (const unsigned int *)a, (const unsigned int *)b))
        return 0;
    if (a_neg)
        r->neg = 1;
    else
        r->neg = 0;
    return 1;
}

/* 0x0001C7DC: free 32 NCS bigints at offset +4 (stride 20) and optionally struct. */
void ncs_bn_ctx_free(unsigned int *ctx)
{
    int i;

    if (!ctx)
        return;
    for (i = 0; i < 32; i++)
        bn_clear_free((unsigned int *)((unsigned char *)ctx + i * 20 + 4));
    if (ctx[161] & 1u) {
        if (Dyn_Deallocate(ctx) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001D5EC: multiply a*b mod ctx and adjust negative sign by adding m. */
int bn_mod_norm(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx)
{
    if (!bn_div(0, r, a, m, ctx))
        return 0;
    if (r[3] == 0u)
        return 1;
    if (m[3] != 0u)
        return bn_sub(r, r, m);
    return bn_add(r, r, m);
}

/* 0x0001D8F0: free 3 NCS bigints inside ctx and optionally free ctx. */
void bn_mont_ctx_free(unsigned int *ctx)
{
    if (!ctx)
        return;
    bn_free(&ctx[0]);
    bn_free(&ctx[5]);
    bn_free(&ctx[10]);
    if (ctx[16] & 1u) {
        if (Dyn_Deallocate((void *)(ctx)) != 0)
            g_ncs_fe44 = 2u;
    }
}

/* 0x0001E350: multiply NCS bigint by single 32-bit word. */
int bn_mul_word(unsigned int *bn, unsigned int w)
{
    unsigned int carry;

    if (bn[1] != 0u) {
        if (w == 0u)
            return bn_set_word(bn, 0u) != 0;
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

/* 0x0001E610: compute a^w? (bn_div(a, w) -> bitlen/val via bn_get_word_signed). */
int bn_mod_word_via_div(unsigned int *a, unsigned int w)
{
    unsigned int tmp1[5], tmp2[5];
    unsigned int *ctx;
    int res = 0;

    zero_20_bytes(tmp1);
    zero_20_bytes(tmp2);
    ctx = Ncs_BnCtx_New();
    if (ctx) {
        if (bn_set_word(tmp1, w) && bn_div(0, tmp2, a, tmp1, ctx))
            res = bn_get_word_signed((unsigned int **)tmp2);
        ncs_bn_ctx_free(ctx);
    }
    bn_free(tmp1);
    bn_free(tmp2);
    return res;
}

/* 0x0001A3A4: set bit index bit_idx in NCS bigint word array, growing as needed. */
int bn_set_bit(unsigned int *bn_raw, int bit_idx)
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

/* 0x0001D66C: compute bigint op on ctx stack and apply bn_mod_norm. */
int bn_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = bn_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = bn_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && bn_mod_norm(r, (unsigned int *)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001DBE0: compute bigint op on ctx stack and apply bn_from_montgomery. */
int bn_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx)
{
    int *tmp;
    int ok = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    tmp = ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (tmp) {
        int step;
        if (a == b)
            step = bn_sqr((unsigned int *)tmp, (const unsigned int *)a, (struct Stream8 *)ctx);
        else
            step = bn_mul((unsigned int *)tmp, (const unsigned int *)a, (const unsigned int *)b, (struct Stream8 *)ctx);
        if (step && bn_from_montgomery(r, (int)tmp, m, ctx))
            ok = 1;
        else
            ok = 0;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

/* 0x0001A444: decode big-endian byte string into NCS bigint. */
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret)
{
    struct NcsBn *bn;
    unsigned int i, m, n, l;

    if (!ret)
        ret = bn_new();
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

/* 0x0001BE50: unsigned NCS bigint addition (r = |a| + |b|). */
int bn_uadd(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int i;
    int max, min;
    unsigned int *rp;
    const unsigned int *ap, *bp;
    unsigned int carry, t1;
    const struct NcsBn *tmp;

    if (a->top < b->top) {
        tmp = a; a = b; b = tmp;
    }
    max = a->top;
    min = b->top;
    if (max >= r->dmax && !bn_expand2(r_raw, (unsigned int)(max + 1)))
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

/* 0x0001BF58: signed NCS bigint subtraction (r = a - b). */
int bn_sub(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *b = (struct NcsBn *)b_raw;
    int max;
    int add = 0, neg = 0;
    struct NcsBn *tmp;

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
        if (!bn_uadd(r_raw, (const unsigned int *)a, (const unsigned int *)b))
            return 0;
        r->neg = neg;
        return 1;
    }
    max = (a->top > b->top) ? a->top : b->top;
    if (max > r->dmax && !bn_expand2(r_raw, (unsigned int)max))
        return 0;
    if (bn_ucmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
        if (!bn_usub(r_raw, (const unsigned int *)b, (const unsigned int *)a))
            return 0;
        r->neg = 1;
    } else {
        if (!bn_usub(r_raw, (const unsigned int *)a, (const unsigned int *)b))
            return 0;
        r->neg = 0;
    }
    return 1;
}

/* 0x0001E3D4: add single u32 word to signed NCS bigint. */
int bn_add_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i = 0;

    if (bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = bn_sub_word(bn_raw, w);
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
int bn_sub_word(unsigned int *bn_raw, unsigned int w)
{
    struct NcsBn *bn = (struct NcsBn *)bn_raw;
    int i;

    if ((bn->top == 1 && bn->d[0] == 0u) || bn->top == 0 || bn->neg != 0) {
        int r;
        bn->neg = 0;
        r = bn_add_word(bn_raw, w);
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

/* 0x0001EE20: compute GCD of two NCS bigints via bn_gcd_binary. */
int bn_gcd(unsigned int *r_raw, const unsigned int *a_in, const unsigned int *b_in, struct Stream8 *ctx)
{
    struct NcsBn *a, *b, *t;
    int ret = 0;

    ncs_stream_push((struct NcsStream *)ctx);
    a = (struct NcsBn *)ncs_bn_ctx_get(ctx);
    b = (struct NcsBn *)ncs_bn_ctx_get(ctx);
    if (a == 0 || b == 0)
        goto err;
    if (bn_copy(a, a_in) == 0)
        goto err;
    if (bn_copy(b, b_in) == 0)
        goto err;
    a->neg = 0;
    b->neg = 0;
    if (bn_cmp((const unsigned int *)a, (const unsigned int *)b) < 0) {
        struct NcsBn *tmp = a; a = b; b = tmp;
    }
    t = (struct NcsBn *)bn_gcd_binary((unsigned int *)a, (unsigned int *)b);
    if (t == 0)
        goto err;
    if (bn_copy(r_raw, t) == 0)
        goto err;
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001BD10: unsigned NCS bigint subtraction (r = a - b, requires |a| >= |b|). */
int bn_usub(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    int max, min;
    unsigned int t1, t2, *rp;
    const unsigned int *ap, *bp;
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

/* 0x0001DD48: signed NCS bigint multiplication (r = a * b). */
int bn_mul(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw, struct Stream8 *ctx)
{
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    const struct NcsBn *b = (const struct NcsBn *)b_raw;
    struct NcsBn *rr;
    int top, al, bl;
    int ret = 0;

    al = a->top;
    bl = b->top;
    if ((al == 0) || (bl == 0)) {
        if (!bn_set_word(r_raw, 0u))
            goto err;
        return 1;
    }
    top = al + bl;
    ncs_stream_push((struct NcsStream *)ctx);
    if ((r_raw == a_raw) || (r_raw == b_raw)) {
        if ((rr = (struct NcsBn *)ncs_bn_ctx_get(ctx)) == 0)
            goto err;
    } else {
        rr = (struct NcsBn *)r_raw;
    }
    rr->neg = a->neg ^ b->neg;
    if (NCS_BN_WEXPAND(rr, top) == 0)
        goto err;
    rr->top = top;
    bn_mul_normal(rr->d, a->d, al, b->d, bl);
    NCS_BN_FIX_TOP(rr);
    if (r_raw != (unsigned int *)rr) {
        if (!bn_copy(r_raw, rr))
            goto err;
    }
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001DE7C: right-shift NCS bigint by n bits. */
int bn_rshift(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int i, j, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l, tmp;

    nw = n / 32;
    rb = n % 32;
    lb = 32 - rb;
    if (nw > a->top || a->top == 0)
        return bn_set_word(r_raw, 0u);
    if (r_raw != a_raw) {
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
int bn_lshift(unsigned int *r_raw, const unsigned int *a_raw, int n)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *a = (const struct NcsBn *)a_raw;
    int i, nw, lb, rb;
    unsigned int *t;
    const unsigned int *f;
    unsigned int l;

    r->neg = a->neg;
    if (a->top + (n / 32) >= r->dmax && !bn_expand2(r_raw, (unsigned int)(a->top + (n / 32) + 1)))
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
int bn_sqr(unsigned int *r_raw, const unsigned int *a_raw, struct Stream8 *ctx)
{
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
    ncs_stream_push((struct NcsStream *)ctx);
    rr = (a_raw != r_raw) ? r : (struct NcsBn *)ncs_bn_ctx_get(ctx);
    tmp = (struct NcsBn *)ncs_bn_ctx_get(ctx);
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
    if (rr != r && !bn_copy(r_raw, rr))
        goto err;
    ret = 1;
err:
    ncs_bn_ctx_end(ctx);
    return ret;
}

/* 0x0001ECDC: binary GCD of two positive NCS bigints (a, b). */
int bn_gcd_binary(unsigned int *a, unsigned int *b)
{
    unsigned int *t;
    int shifts = 0;

    while (!((b[1] == 1u && ((unsigned int *)b[0])[0] == 0u) || b[1] == 0u)) {
        if ((int)a[1] > 0 && (((unsigned int *)a[0])[0] & 1u)) {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!bn_sub(a, a, b)) goto err;
                if (!bn_rshift(a, a, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            } else {
                if (!bn_rshift(b, b, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            }
        } else {
            if ((int)b[1] > 0 && (((unsigned int *)b[0])[0] & 1u)) {
                if (!bn_rshift(a, a, 1)) goto err;
                if (bn_cmp(a, b) < 0) { t = a; a = b; b = t; }
            } else {
                if (!bn_rshift(a, a, 1)) goto err;
                if (!bn_rshift(b, b, 1)) goto err;
                shifts++;
            }
        }
    }
    if (shifts) {
        if (!bn_lshift(a, a, shifts))
            goto err;
    }
done:
    return (int)a;
err:
    a = 0;
    goto done;
}

/* 0x0001D72C: compute Montgomery context (R^2 mod n, n0 = -n^-1 mod 2^32). */
int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx)
{
    unsigned int Ri[5];
    unsigned int *R;
    unsigned int tmod[5];
    unsigned int buf[2];

    zero_20_bytes(Ri);
    R = &mont[0];
    if (!bn_copy(&mont[5], mod)) goto err;
    mont[8] = 0u;
    mont[17] = (unsigned int)(((int)bn_num_bits((unsigned int **)mod) + 31) / 32 * 32);
    if (!bn_set_word(R, 0u)) goto err;
    if (!bn_set_bit(R, 32)) goto err;
    buf[0] = ((const unsigned int *)mod[0])[0];
    buf[1] = 0u;
    tmod[0] = (unsigned int)buf;
    tmod[1] = 1u;
    tmod[2] = 2u;
    tmod[3] = 0u;
    if (bn_mod_inverse(Ri, R, tmod, ctx) == 0) goto err;
    if (!bn_lshift(Ri, Ri, 32)) goto err;
    if (!((Ri[1] == 1u && ((unsigned int *)Ri[0])[0] == 0u) || Ri[1] == 0u)) {
        if (!bn_sub_word(Ri, 1u)) goto err;
    } else {
        if (!bn_set_word(Ri, 0xFFFFFFFFu)) goto err;
    }
    if (!bn_div(Ri, 0, Ri, tmod, ctx)) goto err;
    mont[15] = ((int)Ri[1] > 0) ? ((unsigned int *)Ri[0])[0] : 0u;
    bn_free(Ri);
    if (!bn_set_word(R, 0u)) goto err;
    if (!bn_set_bit(R, (int)(mont[17] * 2u))) goto err;
    if (!bn_div(0, R, R, &mont[5], ctx)) goto err;
    return 1;
err:
    return 0;
}

int bn_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx)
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

    ncs_stream_push((struct NcsStream *)ctx);
    t = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (t == 0 || bn_copy((unsigned int *)t, (const unsigned int *)src) == 0)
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
    if (bn_rshift((unsigned int *)dst, (unsigned int *)t, mont->ri) != 0) {
        if (bn_ucmp((const unsigned int *)dst, (const unsigned int *)&mont->n) >= 0) {
            if (!bn_usub((unsigned int *)dst, (const unsigned int *)dst, (const unsigned int *)&mont->n))
                goto err;
        }
        ok = 1;
    }
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return ok;
}

int bn_mod_exp_simple(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx)
{
    struct NcsBn *r = (struct NcsBn *)r_raw;
    const struct NcsBn *m = (const struct NcsBn *)m_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int i, j, bits, ret = 0, wstart, wend, window, wvalue;
    int start = 1, ts = 0;
    struct NcsBn *aa;

    bits = (int)bn_num_bits((unsigned int **)p);
    if (bits == 0)
        return bn_set_word((unsigned int *)r, 1u);
    ncs_stream_push((struct NcsStream *)ctx);
    if ((aa = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx)) == 0)
        goto err_unlock;
    if (m->neg) {
        if (!bn_copy((unsigned int *)aa, (const unsigned int *)m))
            goto err_unlock;
        aa->neg = 0;
        if (ncs_bn_recp_ctx_set_stub() <= 0)
            goto err_unlock;
    } else {
        if (ncs_bn_recp_ctx_set_stub() <= 0)
            goto err_unlock;
    }
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err_unlock;
    }
    zero_20_bytes(&val[0]);
    ts = 1;
    if (!bn_mod_norm((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx))
        goto err;
    if ((val[0].top == 1 && val[0].d[0] == 0u) || val[0].top == 0) {
        ret = bn_set_word((unsigned int *)r, 0u);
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
        if (!ncs_bn_mod_mul_recp_stub())
            goto err;
        j = 1 << (window - 1);
        for (i = 1; i < j; i++) {
            zero_20_bytes(&val[i]);
            if (!ncs_bn_mod_mul_recp_stub())
                goto err;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!bn_set_word((unsigned int *)r, 1u))
        goto err;
    for (;;) {
        if (asn1_get_bit_1a128(p, wstart) == 0) {
            if (!start) {
                if (!ncs_bn_mod_mul_recp_stub())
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
            if (asn1_get_bit_1a128(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!ncs_bn_mod_mul_recp_stub())
                    goto err;
            }
        }
        if (!ncs_bn_mod_mul_recp_stub())
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    ret = 1;
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        bn_clear_free((unsigned int *)&val[i]);
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return ret;
err_unlock:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 0;
}

int bn_div(void *dv_v, unsigned int *rem_raw, unsigned int *num_raw, unsigned int *div_raw, unsigned int *ctx)
{
    struct NcsBn *dv = (struct NcsBn *)dv_v;
    struct NcsBn *rm = (struct NcsBn *)rem_raw;
    struct NcsBn *num = (struct NcsBn *)num_raw;
    struct NcsBn *divisor = (struct NcsBn *)div_raw;
    int norm_shift, i, j, loop;
    struct NcsBn *tmp, wnum, *snum, *sdiv, *res;
    unsigned int *resp, *wnump;
    unsigned int d0, d1;
    int num_n, div_n;

    if ((divisor->top == 1 && divisor->d[0] == 0u) || divisor->top == 0)
        return 0;
    if (bn_ucmp((const unsigned int *)num, (const unsigned int *)divisor) < 0) {
        if (rm != 0) {
            if (bn_copy((unsigned int *)rm, (const unsigned int *)num) == 0)
                return 0;
        }
        if (dv != 0)
            bn_set_word((unsigned int *)dv, 0u);
        return 1;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    tmp = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    snum = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    sdiv = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (dv == 0)
        res = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    else
        res = dv;
    if (sdiv == 0 || res == 0)
        goto err;
    tmp->neg = 0;
    norm_shift = 32 - ((int)bn_num_bits((unsigned int **)divisor) % 32);
    if (!bn_lshift((unsigned int *)sdiv, (unsigned int *)divisor, norm_shift))
        goto err;
    sdiv->neg = 0;
    norm_shift += 32;
    if (!bn_lshift((unsigned int *)snum, (unsigned int *)num, norm_shift))
        goto err;
    snum->neg = 0;
    div_n = sdiv->top;
    num_n = snum->top;
    loop = num_n - div_n;
    zero_20_bytes(&wnum);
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
    if (bn_ucmp((const unsigned int *)&wnum, (const unsigned int *)sdiv) >= 0) {
        if (!bn_usub((unsigned int *)&wnum, (const unsigned int *)&wnum, (const unsigned int *)sdiv))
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
        if (!bn_sub((unsigned int *)&wnum, (unsigned int *)&wnum, (unsigned int *)tmp))
            goto err;
        snum->top = snum->top + wnum.top - j;
        if (wnum.neg) {
            q--;
            j = wnum.top;
            if (!bn_add((unsigned int *)&wnum, (unsigned int *)&wnum, (unsigned int *)sdiv))
                goto err;
            snum->top += wnum.top - j;
        }
        *(resp--) = q;
        wnump--;
    }
    if (rm != 0) {
        int neg = num->neg;

        if (!bn_rshift((unsigned int *)rm, (unsigned int *)snum, norm_shift))
            goto err;
        if (!((rm->top == 1 && rm->d[0] == 0u) || rm->top == 0))
            rm->neg = neg;
    }
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 1;
err:
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return 0;
}

/* 0x0001CD88: Montgomery sliding-window modular exponentiation (NCS bigint). */
int bn_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw)
{
    struct NcsBn *rr = (struct NcsBn *)r_raw;
    struct NcsBn *a = (struct NcsBn *)a_raw;
    struct NcsBn *m = (struct NcsBn *)m_raw;
    struct NcsMont *in_mont = (struct NcsMont *)mont_in_raw;
    struct NcsBn *val = (struct NcsBn *)g_ncs_fe48;
    int i, j, bits, ret = 0, wstart, wend, window, wvalue;
    int start = 1, ts = 0;
    struct NcsBn *d, *r, *aa;
    struct NcsMont *mont = 0;

    if ((m->d[0] & 1u) == 0u)
        return 0;
    bits = (int)bn_num_bits((unsigned int **)p);
    if (bits == 0) {
        ret = bn_set_word((unsigned int *)rr, 1u);
        return ret;
    }
    ncs_stream_push((struct NcsStream *)ctx);
    d = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    r = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (d == 0 || r == 0)
        goto err;
    if (in_mont != 0)
        mont = in_mont;
    else {
        if ((mont = (struct NcsMont *)Ncs_MontCtx_New()) == 0)
            goto err;
        if (!bn_mont_ctx_set((unsigned int *)mont, (unsigned int *)m, ctx))
            goto err;
    }
    if (Sem_Obtain(&g_ncs_sem3_fdc8, -1) != 0) {
        g_ncs_fe44 = 2u;
        goto err;
    }
    zero_20_bytes(&val[0]);
    ts = 1;
    if (a->neg || bn_ucmp((const unsigned int *)a, (const unsigned int *)m) >= 0) {
        if (!bn_mod_norm((unsigned int *)&val[0], (unsigned int *)a, (unsigned int *)m, ctx))
            goto err;
        aa = &val[0];
    } else {
        aa = a;
    }
    if ((aa->top == 1 && aa->d[0] == 0u) || aa->top == 0) {
        ret = bn_set_word((unsigned int *)rr, 0u);
        goto err;
    }
    if (!bn_mod_mul_montgomery((unsigned int *)&val[0], (int)aa, (int)&mont->rr, (unsigned int *)mont, ctx))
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
        if (!bn_mod_mul_montgomery((unsigned int *)d, (int)&val[0], (int)&val[0], (unsigned int *)mont, ctx))
            goto err;
        j = 1 << (window - 1);
        for (i = 1; i < j; i++) {
            zero_20_bytes(&val[i]);
            if (!bn_mod_mul_montgomery((unsigned int *)&val[i], (int)&val[i - 1], (int)d, (unsigned int *)mont, ctx))
                goto err;
        }
        ts = i;
    }
    start = 1;
    wvalue = 0;
    wstart = bits - 1;
    wend = 0;
    if (!bn_mod_mul_montgomery((unsigned int *)r, (int)get_var_89f4_addr(), (int)&mont->rr, (unsigned int *)mont, ctx))
        goto err;
    for (;;) {
        if (asn1_get_bit_1a128(p, wstart) == 0) {
            if (!start) {
                if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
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
            if (asn1_get_bit_1a128(p, wstart - i)) {
                wvalue <<= (i - wend);
                wvalue |= 1;
                wend = i;
            }
        }
        j = wend + 1;
        if (!start) {
            for (i = 0; i < j; i++) {
                if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)r, (unsigned int *)mont, ctx))
                    goto err;
            }
        }
        if (!bn_mod_mul_montgomery((unsigned int *)r, (int)r, (int)&val[wvalue >> 1], (unsigned int *)mont, ctx))
            goto err;
        wstart -= wend + 1;
        wvalue = 0;
        start = 0;
        if (wstart < 0)
            break;
    }
    if (!bn_from_montgomery((unsigned int *)rr, (int)r, (unsigned int *)mont, ctx))
        goto err;
    ret = 1;
err:
    if (in_mont == 0 && mont != 0)
        bn_mont_ctx_free((unsigned int *)mont);
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    for (i = 0; i < ts; i++)
        bn_clear_free((unsigned int *)&val[i]);
    if (Sem_Release(&g_ncs_sem3_fdc8) != 0)
        g_ncs_fe44 = 2u;
    return ret;
}

/* 0x0001E6B4: compute modular inverse a^-1 mod n (NCS bigint). */
int bn_mod_inverse(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx)
{
    struct NcsBn *A, *B, *X, *Y, *M, *D, *T, *R = 0;
    struct NcsBn *ret = 0;
    int sign;

    ncs_stream_push((struct NcsStream *)ctx);
    A = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    B = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    X = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    D = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    M = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    Y = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    T = (struct NcsBn *)ncs_bn_ctx_get((struct Stream8 *)ctx);
    if (T == 0)
        goto err;
    if (out == 0)
        R = (struct NcsBn *)bn_new();
    else
        R = (struct NcsBn *)out;
    if (R == 0)
        goto err;
    if (!bn_set_word((unsigned int *)X, 1u))
        goto err;
    if (!bn_set_word((unsigned int *)Y, 0u))
        goto err;
    if (bn_copy((unsigned int *)B, a) == 0)
        goto err;
    if (bn_copy((unsigned int *)A, n) == 0)
        goto err;
    A->neg = 0;
    if (B->neg || bn_ucmp((const unsigned int *)B, (const unsigned int *)A) >= 0) {
        if (!bn_mod_norm((unsigned int *)B, (unsigned int *)B, (unsigned int *)A, ctx))
            goto err;
    }
    sign = -1;
    if (((const struct NcsBn *)n)->top > 0 && (((const struct NcsBn *)n)->d[0] & 1u)
        && ((int)bn_num_bits((unsigned int **)n) <= 2048)) {
        int shift;

        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            shift = 0;
            while (!asn1_get_bit_1a128((const unsigned int *)B, shift)) {
                shift++;
                if (X->top > 0 && (X->d[0] & 1u)) {
                    if (!bn_uadd((unsigned int *)X, (const unsigned int *)X, n))
                        goto err;
                }
                if (!bn_rshift((unsigned int *)X, (const unsigned int *)X, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift((unsigned int *)B, (const unsigned int *)B, shift))
                    goto err;
            }
            shift = 0;
            while (!asn1_get_bit_1a128((const unsigned int *)A, shift)) {
                shift++;
                if (Y->top > 0 && (Y->d[0] & 1u)) {
                    if (!bn_uadd((unsigned int *)Y, (const unsigned int *)Y, n))
                        goto err;
                }
                if (!bn_rshift((unsigned int *)Y, (const unsigned int *)Y, 1))
                    goto err;
            }
            if (shift > 0) {
                if (!bn_rshift((unsigned int *)A, (const unsigned int *)A, shift))
                    goto err;
            }
            if (bn_ucmp((const unsigned int *)B, (const unsigned int *)A) >= 0) {
                if (!bn_uadd((unsigned int *)X, (const unsigned int *)X, (const unsigned int *)Y))
                    goto err;
                if (!bn_usub((unsigned int *)B, (const unsigned int *)B, (const unsigned int *)A))
                    goto err;
            } else {
                if (!bn_uadd((unsigned int *)Y, (const unsigned int *)Y, (const unsigned int *)X))
                    goto err;
                if (!bn_usub((unsigned int *)A, (const unsigned int *)A, (const unsigned int *)B))
                    goto err;
            }
        }
    } else {
        while (!((B->top == 1 && B->d[0] == 0u) || B->top == 0)) {
            struct NcsBn *tmp;

            if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B)) {
                if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)B)) goto err;
            } else if (bn_num_bits((unsigned int **)A) == bn_num_bits((unsigned int **)B) + 1) {
                if (!bn_lshift((unsigned int *)T, (const unsigned int *)B, 1)) goto err;
                if (bn_ucmp((const unsigned int *)A, (const unsigned int *)T) < 0) {
                    if (!bn_set_word((unsigned int *)D, 1u)) goto err;
                    if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)B)) goto err;
                } else {
                    if (!bn_sub((unsigned int *)M, (unsigned int *)A, (unsigned int *)T)) goto err;
                    if (!bn_add((unsigned int *)D, (unsigned int *)T, (unsigned int *)B)) goto err;
                    if (bn_ucmp((const unsigned int *)A, (const unsigned int *)D) < 0) {
                        if (!bn_set_word((unsigned int *)D, 2u)) goto err;
                    } else {
                        if (!bn_set_word((unsigned int *)D, 3u)) goto err;
                        if (!bn_sub((unsigned int *)M, (unsigned int *)M, (unsigned int *)B)) goto err;
                    }
                }
            } else {
                if (!bn_div(D, (unsigned int *)M, (unsigned int *)A, (unsigned int *)B, ctx)) goto err;
            }
            tmp = A;
            A = B;
            B = M;
            if (D->top == 1 && D->d[0] == 1u && !D->neg) {
                if (!bn_add((unsigned int *)tmp, (unsigned int *)X, (unsigned int *)Y)) goto err;
            } else {
                if (D->top == 1 && D->d[0] == 2u && !D->neg) {
                    if (!bn_lshift((unsigned int *)tmp, (const unsigned int *)X, 1)) goto err;
                } else if (D->top == 1 && D->d[0] == 4u && !D->neg) {
                    if (!bn_lshift((unsigned int *)tmp, (const unsigned int *)X, 2)) goto err;
                } else if (D->top == 1) {
                    if (!bn_copy((unsigned int *)tmp, (const unsigned int *)X)) goto err;
                    if (!bn_mul_word((unsigned int *)tmp, D->d[0])) goto err;
                } else {
                    if (!bn_mul((unsigned int *)tmp, (const unsigned int *)D, (const unsigned int *)X, (struct Stream8 *)ctx)) goto err;
                }
                if (!bn_add((unsigned int *)tmp, (unsigned int *)tmp, (unsigned int *)Y)) goto err;
            }
            M = Y;
            Y = X;
            X = tmp;
            sign = -sign;
        }
    }
    if (sign < 0) {
        if (!bn_sub((unsigned int *)Y, (unsigned int *)n, (unsigned int *)Y))
            goto err;
    }
    if (A->top == 1 && A->d[0] == 1u && !A->neg) {
        if (!Y->neg && bn_ucmp((const unsigned int *)Y, n) < 0) {
            if (!bn_copy((unsigned int *)R, (const unsigned int *)Y))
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
    ncs_bn_ctx_end((struct Stream8 *)ctx);
    return (int)ret;
}

/* 0x0001C840: allocate and zero 704-byte NCS context with refcount=1 at +0x284. */
unsigned int *Ncs_BnCtx_New(void)
{
    unsigned int *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 704u, 0u) == 0) {
        zero_704_bytes(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}

/* 0x0001D93C: allocate and zero 72-byte NCS context with refcount=1 at +0x40. */
void *Ncs_MontCtx_New(void)
{
    void *p = 0;

    if (Dyn_Allocate(g_ncs_fe40, &p, 72u, 0u) == 0) {
        zero_3x20_1d700((unsigned char *)p);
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
