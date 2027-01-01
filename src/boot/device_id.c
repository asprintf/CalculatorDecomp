/* CFLAGS: -Os -fstack-protector */
/* Device ID tail formatter. */

#include "libc.h"
#include "rom_misc.h"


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
