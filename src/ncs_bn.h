#ifndef NCS_BN_H
#define NCS_BN_H

/* Clean-room NCS (OpenSSL 0.9.7m) multi-precision bigint prototypes. */

struct NcsBn;

void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb);
unsigned int bn_num_bits(unsigned int **bn);
void zero_3x20_1d700(unsigned char *p);
int bn_num_bits_word(unsigned int x);
int bn_get_word_signed(unsigned int **bn);
struct NcsBn *ncs_bn_ctx_get(void *s);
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
int bn_usub(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw);
int bn_sub(unsigned int *r_raw, unsigned int *a_raw, unsigned int *b_raw);
int bn_add_word(unsigned int *bn_raw, unsigned int w);
int bn_sub_word(unsigned int *bn_raw, unsigned int w);
int bn_gcd(unsigned int *r_raw, const unsigned int *a_in, const unsigned int *b_in, void *ctx);
int bn_mul(unsigned int *r_raw, const unsigned int *a_raw, const unsigned int *b_raw, void *ctx);
int bn_rshift(unsigned int *r_raw, const unsigned int *a_raw, int n);
int bn_lshift(unsigned int *r_raw, const unsigned int *a_raw, int n);
int bn_sqr(unsigned int *r_raw, const unsigned int *a_raw, void *ctx);
int bn_gcd_binary(unsigned int *a, unsigned int *b);
int bn_mont_ctx_set(unsigned int *mont, const unsigned int *mod, unsigned int *ctx);
int bn_from_montgomery(unsigned int *dst_raw, int src_addr, unsigned int *mont_raw, unsigned int *ctx);
int bn_mod_exp_simple(unsigned int *r_raw, unsigned int a, const unsigned int *p, const unsigned int *m_raw, unsigned int *ctx);
int bn_div(void *dv_v, unsigned int *rem_raw, unsigned int *num_raw, unsigned int *div_raw, unsigned int *ctx);
int bn_mod_exp_mont(unsigned int *r_raw, unsigned int *a_raw, const unsigned int *p, unsigned int *m_raw, unsigned int *ctx, unsigned int *mont_in_raw);
int bn_mod_inverse(unsigned int *out, const unsigned int *a, const unsigned int *n, unsigned int *ctx);
unsigned int *Ncs_BnCtx_New(void);
void *Ncs_MontCtx_New(void);

#endif /* NCS_BN_H */
