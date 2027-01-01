/* CFLAGS: -Os */
/* Libc and utility leaf helpers reconstructed from disassembly. */

#include "libc.h"
#include <stdarg.h>
#include "nand_geom.h"
#include "drv.h"
#include "rom_misc.h"

/* 8-bit additive checksum over buf[0..len-1]. */
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len)
{
    unsigned char sum = 0;
    unsigned int i;

    for (i = 0; (unsigned short)i < len; i++)
        sum = (unsigned char)(sum + buf[i]);
    return sum;
}

/* count set bits in a 32-bit integer. */
unsigned char popcount_u32(unsigned int x)
{
    unsigned char count = 0;

    while (x != 0) {
        count += (unsigned char)(x & 1u);
        x >>= 1;
    }
    return count;
}

/* floor(log2(x)) (0 for x == 0 or 1). */
unsigned char bit_length_u32(unsigned int x)
{
    unsigned char n = 0;

    while ((x >>= 1) != 0)
        n++;
    return n;
}


/* verify count consecutive NAND blocks via nand_erase_block. */
int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned int i;

    for (i = 0u; i < count; i++) {
        if (!nand_erase_block(tag, blk, arg3))
            return 0;
        blk += nand_geom_block_size();
    }
    return 1;
}

/* single-byte CRC32 update step. */
extern const unsigned int g_crc32_table[256];

unsigned int crc32_update_byte(unsigned int crc, unsigned char b)
{
    return (crc << 8) ^ g_crc32_table[(crc >> 24) ^ b];
}

/* search up to max bytes before NUL for target byte. */
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target)
{
    unsigned int i = 0;

    while (i < max && s[i] != 0) {
        if (s[i] == target)
            return s + i;
        i++;
    }
    return 0;
}

/* format val as fixed-width uppercase hex string; returns 1 if val fits. */
int u32_to_hex_str(unsigned int val, char *out, unsigned int width)
{
    unsigned char i = 0;
    char *p = out + width;

    *p = 0;
    while (i < width) {
        unsigned int nib = val & 0xFu;
        *--p = (char)(nib > 9u ? nib + '7' : nib + '0');
        val >>= 4;
        i++;
    }
    return val == 0;
}


/* parse len hex characters into a 16-bit unsigned integer. */
unsigned short hex_str_to_u16(const char *s, unsigned int len)
{
    unsigned short acc = 0;
    unsigned int i;

    for (i = 0; i < len; i++)
        acc = (unsigned short)((acc << 4) + hex_char_to_nibble((unsigned char)s[i]));
    return acc;
}

/* zero n 32-bit words. */
void zero_u32_array(unsigned int *dst, unsigned int n)
{
    unsigned int i;

    for (i = 0; i < n; i++)
        dst[i] = 0;
}

/* copy NUL-terminated string from src to dst. */
void strcpy_inline(char *dst, const char *src)
{
    unsigned int i = 0;
    char c;

    do {
        c = src[i];
        dst[i] = c;
        i++;
    } while (c != 0);
}


/* trampoline to memcpy_words. */
void *memcpy(void *dst, const void *src, unsigned int n)
{
    return memcpy_words(dst, src, n);
}

