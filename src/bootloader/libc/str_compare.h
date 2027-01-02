#ifndef STR_COMPARE_H
#define STR_COMPARE_H

/* Not in libc.h: another prototype there changes the code of two boot ROM functions. */
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, int n);

#endif /* STR_COMPARE_H */
