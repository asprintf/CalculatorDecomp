/* Clean-room libc and utility leaf helpers reconstructed from disassembly. */

/* 0x0000E24C: count set bits in a 32-bit integer. */
unsigned char popcount_u32(unsigned int x)
{
    unsigned char count = 0;

    while (x != 0) {
        count += (unsigned char)(x & 1u);
        x >>= 1;
    }
    return count;
}

/* 0x0000EC6C: floor(log2(x)) (0 for x == 0 or 1). */
unsigned char bit_length_u32(unsigned int x)
{
    unsigned char n = 0;

    while ((x >>= 1) != 0)
        n++;
    return n;
}

/* 0x0000F3C8: 8-bit additive checksum over buf[0..len-1]. */
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len)
{
    unsigned char sum = 0;
    unsigned short i;

    for (i = 0; i < len; i++)
        sum += buf[i];
    return sum;
}

/* 0x0000F898: single-byte CRC32 update step. */
extern const unsigned int g_crc32_table[256];

unsigned int crc32_update_byte(unsigned int crc, unsigned char b)
{
    return (crc << 8) ^ g_crc32_table[(crc >> 24) ^ b];
}

/* 0x0000FEE0: search up to max bytes before NUL for target byte. */
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target)
{
    unsigned int i;

    for (i = 0; i < max; i++) {
        unsigned char c = s[i];
        if (c == 0)
            break;
        if (c == target)
            return &s[i];
    }
    return 0;
}

/* 0x00010ED4: format val as fixed-width uppercase hex string; returns 1 if val fits. */
int u32_to_hex_str(unsigned int val, char *out, unsigned int width)
{
    unsigned char i = 0;

    out[width] = 0;
    while (i < width) {
        unsigned int nib = val & 0xFu;
        out[width - 1 - i] = (char)(nib <= 9u ? nib + '0' : nib + '7');
        val >>= 4;
        i++;
    }
    return val == 0;
}

/* 0x000112B8: zero n 32-bit words. */
void zero_u32_array(unsigned int *dst, unsigned int n)
{
    unsigned int i;

    for (i = 0; i < n; i++)
        dst[i] = 0;
}

/* 0x000153FC: byte-wise memory comparison returning -1, 0, or 1. */
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = (const unsigned char *)a;
    const unsigned char *q = (const unsigned char *)b;
    unsigned int i;

    for (i = 0; i < n; i++) {
        if (p[i] != q[i])
            return p[i] < q[i] ? -1 : 1;
    }
    return 0;
}

/* 0x000157E8: reverse buf[0..len-1] in place. */
void reverse_bytes(unsigned char *buf, unsigned int len)
{
    unsigned int i;
    unsigned int half = len >> 1;

    for (i = 0; i < half; i++) {
        unsigned char t = buf[i];
        buf[i] = buf[len - 1 - i];
        buf[len - 1 - i] = t;
    }
}

/* 0x00015F80: copy NUL-terminated string from src to dst. */
void strcpy_inline(char *dst, const char *src)
{
    unsigned int i = 0;

    do {
        dst[i] = src[i];
    } while (src[i++] != 0);
}
