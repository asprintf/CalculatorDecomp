#ifndef STR_FUNCS_H
#define STR_FUNCS_H

/* Not in libc.h: another prototype there changes the code of two boot ROM functions. */
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, int n);
char *strrchr(const char *s, int c);
char *strncat(char *dst, const char *src, unsigned int n);

#endif /* STR_FUNCS_H */
