#ifndef LIBC_H
#define LIBC_H

/* Freestanding C library and ctype prototypes. */

void *memset(void *dst, int val, unsigned int n);
unsigned int strlen(const char *s);
char *strncpy(char *dst, const char *src, unsigned int n);
int memcmp(const void *a, const void *b, unsigned int n);
void reverse_bytes(unsigned char *buf, unsigned int len);
void *memcpy_thunk(void *dst, const void *src, unsigned int n);

int isdigit(int c);
int isxdigit(int c);
int toupper(int c);
int isspace(int c);

unsigned char popcount_u32(unsigned int x);
unsigned char bit_length_u32(unsigned int x);
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len);
unsigned int crc32_update_byte(unsigned int crc, unsigned char b);
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target);
int u32_to_hex_str(unsigned int val, char *out, unsigned int width);
void zero_u32_array(unsigned int *dst, unsigned int n);
void strcpy_inline(char *dst, const char *src);

#endif /* LIBC_H */
