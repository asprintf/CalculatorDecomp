/* CFLAGS: -Os -fno-inline */
/* CRC-32. */

#include "libc.h"
#include "rom_misc.h"

/* single-byte CRC32 update step. */
extern const unsigned int g_crc32_table[256];

/* return initial CRC-32 accumulator (0xFFFFFFFF). */
unsigned int crc32_init(void)
{
    return 0xFFFFFFFFU;
}

/* finalize CRC-32 accumulator (bitwise complement). */
unsigned int crc32_finish(unsigned int crc)
{
    return ~crc;
}

unsigned int crc32_update_byte(unsigned int crc, unsigned char b)
{
    return (crc << 8) ^ g_crc32_table[(crc >> 24) ^ b];
}

/* compute CRC-32 over buffer with optional byte stride (0 treated as 1). */
unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride)
{
    unsigned int crc = crc32_init();
    unsigned int i;

    if (stride == 0u)
        stride = 1u;
    for (i = 0u; i < len; i += stride)
        crc = crc32_update_byte(crc, buf[i]);
    return crc32_finish(crc);
}
