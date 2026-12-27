#ifndef NCS_BN_H
#define NCS_BN_H

/* Clean-room NCS (OpenSSL 0.9.7m) multi-precision bigint prototypes. */

struct NcsBn;
struct NcsBnCtx;

void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);
unsigned int bn_num_bits(unsigned int **bn);
void zero_3x20_1d700(unsigned char *p);
int bn_num_bits_word(unsigned int x);
int bn_get_word_signed(unsigned int **bn);
struct NcsBn *ncs_bn_ctx_get(void *s);
int bn_bn2bin(const unsigned int *bn_raw, unsigned char *out);
int bn_ucmp(const struct NcsBn *a, const struct NcsBn *b);
int bn_cmp(const struct NcsBn *a, const struct NcsBn *b);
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
struct NcsBn *bn_copy(struct NcsBn *dst, const struct NcsBn *src);
void bn_clear_free(struct NcsBn *bn);
void *bn_expand2(struct NcsBn *bn, unsigned int words);
int bn_add(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
void ncs_bn_ctx_free(struct NcsBnCtx *ctx);
int bn_mod_norm(unsigned int *r, unsigned int *a, unsigned int *m, unsigned int *ctx);
void bn_mont_ctx_free(unsigned int *ctx);
int bn_mul_word(unsigned int *bn, unsigned int w);
int bn_mod_word_via_div(unsigned int *a, unsigned int w);
int bn_set_bit(unsigned int *bn_raw, int bit_idx);
int bn_mod_mul(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
int bn_mod_mul_montgomery(unsigned int *r, int a, int b, unsigned int *m, unsigned int *ctx);
unsigned int *bn_bin2bn(const unsigned char *s, int len, unsigned int *ret);
int bn_uadd(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int bn_usub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int bn_sub(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b);
int bn_add_word(unsigned int *bn_raw, unsigned int w);
int bn_sub_word(unsigned int *bn_raw, unsigned int w);
int bn_gcd(struct NcsBn *r, const struct NcsBn *a_in, const struct NcsBn *b_in, void *ctx);
int bn_mul(struct NcsBn *r, const struct NcsBn *a, const struct NcsBn *b, void *ctx);
int bn_rshift(struct NcsBn *r, const struct NcsBn *a, int n);
int bn_lshift(struct NcsBn *r, const struct NcsBn *a, int n);
int bn_sqr(unsigned int *r_raw, const unsigned int *a_raw, void *ctx);
struct NcsBn *bn_gcd_binary(struct NcsBn *a, struct NcsBn *b);
int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
int bn_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx);
int bn_mod_exp_simple(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx);
int bn_div(struct NcsBn *dv, struct NcsBn *rem, const struct NcsBn *num, const struct NcsBn *div, void *ctx);
int bn_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw);
struct NcsBn *bn_mod_inverse(struct NcsBn *out, const struct NcsBn *a, const struct NcsBn *n, void *ctx);
unsigned int *Ncs_BnCtx_New(void);
void *Ncs_MontCtx_New(void);

#endif /* NCS_BN_H */
