/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Device ID formatting. */

#include "device_id.h"
#include "crc32.h"
#include "efuse.h"
#include "libc.h"
#include "mf_data.h"
#include "model.h"
#include "tlv.h"

extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

unsigned char efuse_get_rev(void)
{
    int a, b;
    unsigned char c;
    efuse_get_id(&a, &b, &c);
    return c;
}

/* format 64-bit chip ID as 16 uppercase hex chars with model bit 31. */
signed char device_id_format_chip_hex(char *out, unsigned int max_len)
{
    unsigned int lo, hi;
    unsigned char flag;

    if (max_len <= 32u)
        return -1;
    efuse_get_id(&lo, &hi, &flag);
    if (is_model_101())
        hi |= 0x80000000u;
    if (is_model_cx2())
        hi &= ~0x80000000u;
    u32_to_hex_str(hi, out, 8);
    u32_to_hex_str(lo, out + 8, 8);
    return 16;
}

/* format device ID (3 hex nibbles + body + 8-hex CRC32). */
signed char device_id_format(char *out, unsigned int max)
{
    unsigned int crc;
    signed char i, n;

    if (max <= 52u)
        return -1;
    memset(out, 0, max);
    u32_to_hex_str(device_get_id_prefix(), out, 3u);
    n = (signed char)((unsigned char)device_id_format_chip_hex(out + 3, (unsigned char)(max - 3u)) + 3u);
    crc = 0x37A52D19u;
    for (i = 0; i < n; i++)
        crc = crc32_update_byte(crc, (unsigned char)out[i]);
    u32_to_hex_str(crc32_finish(crc), out + n, 8u);
    return (signed char)(n + 8);
}

/* format 53-byte output via device_id_format and copy tail len-1 bytes into dst. */
void *device_id_get_tail(void *dst, unsigned int len)
{
    unsigned char tmp[56];

    if (len <= 1u) {
        dst = 0;
    } else {
        signed char n = device_id_format((char *)tmp, 53u);
        memset(dst, 0, len);
        memcpy(dst, tmp + (1 - (int)len + n), len - 1u);
    }
    return dst;
}

unsigned short device_get_model_id(void) { return mf_cmd_get_model_id(); }

unsigned short device_get_tag_5200(void) { return mf_cmd_get_tag_5200(); }

/* first three digits of the device ID: the model ID, then the low digit of tag 0x5200. */
unsigned short device_get_id_prefix(void)
{
    unsigned int hi = device_get_model_id();
    unsigned int lo = device_get_tag_5200() & 0xFu;
    return (unsigned short)((hi << 4) + lo);
}

unsigned char div10_u8(unsigned int x)
{
    return (unsigned char)__aeabi_uidiv(x, 10);
}

unsigned char mod10_u8(unsigned int x)
{
    return (unsigned char)(x % 10u);
}
