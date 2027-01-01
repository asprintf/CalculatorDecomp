#ifndef NCS_BN_H
#define NCS_BN_H

/* NCS (OpenSSL 0.9.7m) multi-precision bigint prototypes. */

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

#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)

struct NcsBnCtx;

void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);
unsigned int BN_num_bits(unsigned int **bn);
void BN_MONT_CTX_init(unsigned char *p);
int BN_num_bits_word(unsigned int x);
int BN_get_word(unsigned int **bn);
struct NcsBn *BN_CTX_get(void *s);
int BN_bn2bin(const unsigned int *bn_raw, unsigned char *out);
int BN_ucmp(const struct NcsBn *a, const struct NcsBn *b);
int BN_cmp(const struct NcsBn *a, const struct NcsBn *b);
unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num);
unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);
void bn_sqr_normal(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp);
unsigned int BN_div_word(unsigned int *bn_raw, unsigned int w);
void BN_free(unsigned int *bn);
unsigned int *BN_new(void);
void *bn_expand_internal(unsigned int *bn_raw, int words);
int BN_set_word(unsigned int *bn, unsigned int val);
struct NcsBn *BN_copy(struct NcsBn *dst, const struct NcsBn *src);
void BN_clear_free(struct NcsBn *bn);
void *bn_expand2(struct NcsBn *bn, unsigned int words);
int BN_add(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
void BN_CTX_free(struct NcsBnCtx *ctx);
int BN_nnmod(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx);
void BN_MONT_CTX_free(unsigned int *ctx);
int BN_mul_word(unsigned int *bn, unsigned int w);
int BN_mod_word(unsigned int *a, unsigned int w);
int BN_set_bit(unsigned int *bn_raw, int bit_idx);
int BN_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
int BN_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
unsigned int *BN_bin2bn(const unsigned char *s, int len, unsigned int *ret);
int BN_uadd(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_usub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_sub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_add_word(unsigned int *bn_raw, unsigned int w);
int BN_sub_word(unsigned int *bn_raw, unsigned int w);
int BN_gcd(struct NcsBn *r, const struct NcsBn *a_in, const struct NcsBn *b_in, void *ctx);
int BN_mul(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, void *ctx);
int BN_rshift(struct NcsBn *r, const struct NcsBn *a, int n);
int BN_lshift(struct NcsBn *r, const struct NcsBn *a, int n);
int BN_sqr(unsigned int *r_raw, const unsigned int *a_raw, void *ctx);
struct NcsBn *euclid(struct NcsBn *a, struct NcsBn *b);
int BN_MONT_CTX_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
int BN_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx);
int BN_mod_exp_recp(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx);
int BN_div(struct NcsBn *dv, struct NcsBn *rem, const struct NcsBn *num, const struct NcsBn *div, void *ctx);
int BN_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw);
struct NcsBn *BN_mod_inverse(struct NcsBn *out, const struct NcsBn *a, const struct NcsBn *n, void *ctx);
unsigned int *BN_CTX_new(void);
void *BN_MONT_CTX_new(void);

/* src/crypto/ncs_bn.c */
int BN_mask_bits(struct NcsBn *a, int n);
void *BN_dup(const void *src);
int BN_mod_exp(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *p, const struct NcsBn *m, unsigned int *ctx);

#endif /* NCS_BN_H */
