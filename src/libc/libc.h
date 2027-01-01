#ifndef LIBC_H
#define LIBC_H

/* Minimal C string and memory functions. */

#include <stdarg.h>

int isdigit(int c);
int isxdigit(int c);
int toupper(int c);
void dmc_free_if_in_pool(void *p);
void *pool_alloc_or_fallback(int size);
void *pool_alloc_from_ranges(unsigned int size);
int pool_check_range_min(unsigned int addr, unsigned int min_val);
int pool_add_range(unsigned int pool, unsigned char *start, unsigned int size, unsigned int limit);
void pool_set_fallback(void *pool);
int pool_free_by_range(unsigned int addr);
int snprintf_wrapper(char *dst, unsigned int len, const char *fmt, ...);
void thunk_vsprintf_ext_0(char *out, const char *fmt, va_list ap);
int vsprintf_ext(char *out, const char *fmt, va_list ap, int (*ext_cb)(int, char *, va_list *));
int vsnprintf_bounded(char *dst, const char *fmt, va_list ap, int max_len);
int atoi_simple(const char *s);
int rand(void);
void srand(unsigned int seed);
int rand_r(unsigned int *seed);
int memcmp(const void *a, const void *b, unsigned int n);
void *memcpy(void *dst, const void *src, unsigned int n);
void *memset(void *dst, int val, unsigned int n);
unsigned int strlen(const char *s);
char *strncpy(char *dst, const char *src, unsigned int n);
void *memcpy_words(void *dst, const void *src, unsigned int n);
int isspace(int c);
void reverse_bytes(unsigned char *buf, unsigned int len);
int va_arg_double_abs(va_list *ap, double *out);
int fmt_double_efg(int spec, char *buf, const double *valp, int prec, int flags);
unsigned int err_tbl_lookup_str(unsigned int key, char *dst);
void strcpy_inline(char *dst, const char *src);
unsigned int *get_pow10_table(void);
unsigned int *get_pow10_neg_table(void);
char *fmt_decimal_digits(char *dst, const char *digits, int exp, int len, int prec, unsigned int arg6);
void fmt_scientific_exp(char *buf, int a1, int exp, int a3, int a4, int flags);
double double_normalize_pow10(double x, int *exp);
int double_extract_frac_digits(double x, int digits, char *out);

#endif /* LIBC_H */
