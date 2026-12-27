/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing -fstack-protector */
/* Device ID tail formatter (0x0000FA40). */

#include "libc.h"

extern signed char device_id_format(char *out, unsigned int max);

/* 0x0000FA40: format 53-byte output via 0x0000F99C and copy tail len-1 bytes into dst. */
void *device_id_get_tail(void *dst, unsigned int len)
{
    unsigned char tmp[56];

    if (len <= 1u) {
        dst = 0;
    } else {
        signed char n = device_id_format((char *)tmp, 53u);
        memset(dst, 0, len);
        memcpy_thunk(dst, tmp + (1 - (int)len + n), len - 1u);
    }
    return dst;
}
