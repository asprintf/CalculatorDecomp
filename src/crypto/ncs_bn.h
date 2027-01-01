#ifndef NCS_BN_H
#define NCS_BN_H

/* NCS (OpenSSL 0.9.7m) multi-precision bigint prototypes. */

/* Values of NcsBn.flags. */
#define NCS_BN_FLG_MALLOCED     1       /* the struct was allocated by BN_new */
#define NCS_BN_FLG_STATIC_DATA  2       /* d must not be freed or grown */
#define NCS_BN_FLG_FREE         0x8000  /* set by BN_free */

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
    int flags;                        /* 1 = allocated by BN_MONT_CTX_new */
    int ri;
};

/* Reciprocal context (52 bytes; every call that takes it is a stub in this ROM). */
struct NcsRecp {
    struct NcsBn n;
    struct NcsBn nr;
    int num_bits;
    int shift;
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

#define NCS_BN_FIX_TOP(a) do { \
    unsigned int *ftl; \
    if ((a)->top > 0) { \
        for (ftl = &((a)->d[(a)->top - 1]); (a)->top > 0; (a)->top--) \
            if (*(ftl--) != 0u) break; \
    } \
} while (0)

#define NCS_BN_CTX_NUM      32
#define NCS_BN_CTX_NUM_POS  12

/* Temporary numbers. BN_CTX_start and BN_CTX_end mark a level; BN_CTX_get takes the next number. */
struct NcsBnCtx {
    int tos;                          /* numbers in use */
    struct NcsBn bn[NCS_BN_CTX_NUM];
    int flags;                        /* 1 = allocated by BN_CTX_new */
    int depth;
    int pos[NCS_BN_CTX_NUM_POS];      /* tos at the start of each level */
    int too_many;
};

extern struct NcsBn g_bn_one;

/* src/crypto/ncs_bn.c */
const struct NcsBn *BN_value_one(void);
int highest_bit_u8(int x);
int BN_num_bits_word(unsigned int x);
unsigned int BN_num_bits(const struct NcsBn *bn);
unsigned int BN_get_word(const struct NcsBn *bn);
int BN_bn2bin(const struct NcsBn *bn, unsigned char *out);
int BN_ucmp(const struct NcsBn *a, const struct NcsBn *b);
int BN_cmp(const struct NcsBn *a, const struct NcsBn *b);
int BN_is_bit_set(const struct NcsBn *bn, int bit);
int BN_mask_bits(struct NcsBn *a, int n);
void BN_free(struct NcsBn *bn);
struct NcsBn *BN_new(void);
void *bn_expand_internal(struct NcsBn *bn, int words);
void *bn_expand2(struct NcsBn *bn, unsigned int words);
int BN_set_bit(struct NcsBn *bn, int bit_idx);
struct NcsBn *BN_bin2bn(const unsigned char *s, int len, struct NcsBn *ret);
int BN_set_word(struct NcsBn *bn, unsigned int val);
struct NcsBn *BN_copy(struct NcsBn *dst, const struct NcsBn *src);
struct NcsBn *BN_dup(const struct NcsBn *src);
void BN_init(struct NcsBn *bn);
void BN_clear_free(struct NcsBn *bn);
unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
void bn_sqr_words(unsigned int *rp, const unsigned int *ap, int num);
unsigned int bn_add_words(unsigned int *rp, const unsigned int *ap, const unsigned int *bp, int num);
unsigned int bn_div_words(unsigned int h, unsigned int l, unsigned int d);
void BN_CTX_start(struct NcsBnCtx *ctx);
struct NcsBn *BN_CTX_get(struct NcsBnCtx *ctx);
void BN_CTX_end(struct NcsBnCtx *ctx);
int BN_mod_exp_mont(struct NcsBn *rr, const struct NcsBn *a, const struct NcsBn *p, const struct NcsBn *m, struct NcsBnCtx *ctx, struct NcsMont *in_mont);
int BN_mod_exp_recp(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *p, const struct NcsBn *m, struct NcsBnCtx *ctx);
int BN_mod_exp(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *p, const struct NcsBn *m, struct NcsBnCtx *ctx);
int BN_nnmod(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *m, struct NcsBnCtx *ctx);
int BN_mod_mul(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, const struct NcsBn *m, struct NcsBnCtx *ctx);
void BN_MONT_CTX_init(struct NcsMont *mont);
int BN_MONT_CTX_set(struct NcsMont *mont, const struct NcsBn *mod, struct NcsBnCtx *ctx);
void BN_MONT_CTX_free(struct NcsMont *mont);
struct NcsMont *BN_MONT_CTX_new(void);
int BN_from_montgomery(struct NcsBn *dst, const struct NcsBn *src, struct NcsMont *mont, struct NcsBnCtx *ctx);
int BN_mod_mul_montgomery(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, struct NcsMont *mont, struct NcsBnCtx *ctx);
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);
int BN_mul(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, struct NcsBnCtx *ctx);
int BN_rshift(struct NcsBn *r, const struct NcsBn *a, int n);
int BN_lshift(struct NcsBn *r, const struct NcsBn *a, int n);
void bn_sqr_normal(unsigned int *r, const unsigned int *a, int n, unsigned int *tmp);
int BN_sqr(struct NcsBn *r, const struct NcsBn *a, struct NcsBnCtx *ctx);
int BN_mul_word(struct NcsBn *bn, unsigned int w);
int BN_add_word(struct NcsBn *bn, unsigned int w);
int BN_sub_word(struct NcsBn *bn, unsigned int w);
unsigned int BN_div_word(struct NcsBn *bn, unsigned int w);
unsigned int BN_mod_word(const struct NcsBn *a, unsigned int w);

/* src/crypto/ncs_stubs.c */
void BN_RECP_CTX_init(struct NcsRecp *recp);
void BN_RECP_CTX_free(struct NcsRecp *recp);
int BN_RECP_CTX_set(struct NcsRecp *recp, const struct NcsBn *m, struct NcsBnCtx *ctx);
int BN_mod_mul_reciprocal(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, struct NcsRecp *recp, struct NcsBnCtx *ctx);

/* src/crypto/ncs_bn_add.c */
int BN_add(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_uadd(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_usub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int BN_sub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);

/* src/crypto/ncs_bn_ctx.c */
void BN_CTX_free(struct NcsBnCtx *ctx);
void BN_CTX_init(struct NcsBnCtx *ctx);
struct NcsBnCtx *BN_CTX_new(void);

/* src/crypto/ncs_bn_div.c */
int BN_div(struct NcsBn *dv, struct NcsBn *rm, const struct NcsBn *num, const struct NcsBn *divisor, struct NcsBnCtx *ctx);

/* src/crypto/ncs_bn_gcd.c */
int BN_gcd(struct NcsBn *r, const struct NcsBn *a_in, const struct NcsBn *b_in, struct NcsBnCtx *ctx);
struct NcsBn *euclid(struct NcsBn *a, struct NcsBn *b);
struct NcsBn *BN_mod_inverse(struct NcsBn *out, const struct NcsBn *a, const struct NcsBn *n, struct NcsBnCtx *ctx);

#endif /* NCS_BN_H */
