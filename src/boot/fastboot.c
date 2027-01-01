/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Resume from an image left in RAM: cached header, CRC checks and jump. */

#include "fastboot.h"
#include "crc32.h"
#include "uart.h"
#include "vic.h"
#include "watchdog.h"

extern volatile unsigned int g_fastboot_ram[];

/* Copy of the 256-byte Fastboot RAM header, and the result of checking it. */
unsigned int g_fastboot_cache_loaded = 0;
unsigned int g_fastboot_cache[64] = {0};
unsigned int g_fastboot_cache_f104 = 0;
unsigned int g_fastboot_cache_f108 = 0;

/* lazily cache 256 bytes of Fastboot RAM (0x90030000). */
unsigned int *fastboot_cache_get(void)
{
    int i;

    if (!g_fastboot_cache_loaded) {
        for (i = 0; i < 64; i++)
            g_fastboot_cache[i] = ((unsigned int *)g_fastboot_ram)[i];
        g_fastboot_cache_loaded = 1;
    }
    return g_fastboot_cache;
}

/* clear Fastboot RAM (0x90030000) and cache tail fields. */
void fastboot_cache_clear(void)
{
    unsigned int off;

    g_fastboot_cache_f104 = 0;
    g_fastboot_cache_f108 = 0;
    for (off = 0; off < 256u; off += 4u)
        *(volatile unsigned int *)((volatile unsigned char *)g_fastboot_ram + off) = 0;
}

/* validate fastboot header magic/version/CRC once and cache result. */
unsigned int fastboot_header_valid(void)
{
    unsigned int *hdr = fastboot_cache_get();

    if (!g_fastboot_cache_f104) {
        if (hdr[1] == 1u && hdr[0] == 0xB1A7E3B1u) {
            unsigned int expect = hdr[10];
            unsigned int seed = hdr[9];
            unsigned int got;
            hdr[10] = 0u;
            got = crc32_buf_strided((const unsigned char *)hdr, 0x100u, seed);
            *(volatile unsigned int *)0x90030004u = 0u;
            if (got == expect)
                g_fastboot_cache_f108 = 1u;
        }
        g_fastboot_cache_f104 = 1u;
    }
    return g_fastboot_cache_f108;
}

/* verify CRC-32 for each fastboot segment descriptor. */
int fastboot_verify_segments_crc(unsigned int *bad_idx)
{
    const unsigned int *hdr = fastboot_cache_get();
    unsigned int i;

    for (i = 1u; i < hdr[6]; i++) {
        const unsigned int *seg = hdr + 11 + (i - 1u) * 4u;
        unsigned int crc = crc32_buf_strided((const unsigned char *)seg[0], seg[1] - seg[0], seg[2]);
        if (crc != seg[3]) {
            if (bad_idx)
                *bad_idx = i;
            return 0;
        }
    }
    return 1;
}

/* verify fastboot cache CRC and jump to resume vector if valid. */
void boot_fastboot_resume(void)
{
    void (**hdr)(void) = (void (**)(void))fastboot_cache_get();
    volatile unsigned int bad_blk = 0u; /* volatile: inferred from the ROM loading it before the format string */

    if (!fastboot_header_valid())
        return;
    if (fastboot_verify_segments_crc((unsigned int *)&bad_blk) != 0) {
        if (hdr[2]) {
            console_printf("Fastboot resuming\r\n");
            wdog_disable();
            vic_clear_all_irqs();
            *(volatile unsigned int *)0x900D000Cu = 1u;
            hdr[2]();
            return;
        }
        console_printf("No resume function, revert to normal boot\r\n");
    } else {
        console_printf("CRC mismatch for block: %d ...Going for normal boot\r\n", bad_blk);
    }
    fastboot_cache_clear();
}
