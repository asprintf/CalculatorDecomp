/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* PL190 VIC register save/restore and Fastboot RAM (0x90030000) cache helpers. */

#include "rom_misc.h"
#include "vic_fastboot.h"

struct FastbootCache {
    unsigned int loaded;
    unsigned int data[64];
    unsigned int f104;
    unsigned int f108;
};

struct VicSave {
    unsigned int vect_def;
    unsigned int vect_addr[16];
    unsigned int vect_cntl[16];
};

extern volatile unsigned int g_vic[];
extern volatile unsigned int g_fastboot_ram[];
extern struct FastbootCache g_fastboot_cache_loaded;
extern unsigned int g_fastboot_cache[];
extern struct VicSave g_vic_save_34;
extern unsigned int g_var_ec58[];

/* 0x0000D2E0: lazily cache 256 bytes of Fastboot RAM (0x90030000). */
unsigned int *fastboot_cache_get(void)
{
    if (!g_fastboot_cache_loaded.loaded) {
        unsigned int *dst = g_fastboot_cache_loaded.data;
        unsigned int off;
        for (off = 0u; off < 256u; off += 4u)
            *(unsigned int *)((unsigned char *)dst + off) =
                *(volatile unsigned int *)((unsigned char *)g_fastboot_ram + off);
        g_fastboot_cache_loaded.loaded = 1;
    }
    return g_fastboot_cache;
}

/* 0x0000D32C: clear Fastboot RAM (0x90030000) and cache tail fields. */
void fastboot_cache_clear(void)
{
    unsigned int off;

    g_fastboot_cache_loaded.f104 = 0;
    g_fastboot_cache_loaded.f108 = 0;
    for (off = 0; off < 256u; off += 4u)
        *(volatile unsigned int *)((volatile unsigned char *)g_fastboot_ram + off) = 0;
}

/* 0x0001324C: save PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_save_state(void)
{
    unsigned int off;

    g_var_ec58[1] = *(volatile unsigned int *)(0xDC000034u);
    for (off = 0; off < 64u; off += 4u) {
        *(unsigned int *)((unsigned char *)g_vic_save_34.vect_addr + off) =
            *(volatile unsigned int *)(0xDC000100u + off);
        *(unsigned int *)((unsigned char *)g_vic_save_34.vect_cntl + off) =
            *(volatile unsigned int *)(0xDC000200u + off);
    }
}

/* 0x000132A8: restore PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_restore_state(void)
{
    unsigned int off;

    *(volatile unsigned int *)(0xDC000034u) = g_var_ec58[1];
    for (off = 0; off < 64u; off += 4u) {
        *(volatile unsigned int *)(0xDC000100u + off) =
            *(unsigned int *)((unsigned char *)g_vic_save_34.vect_addr + off);
        *(volatile unsigned int *)(0xDC000200u + off) =
            *(unsigned int *)((unsigned char *)g_vic_save_34.vect_cntl + off);
    }
}

/* 0x0000D67C: validate fastboot header magic/version/CRC once and cache result. */
unsigned int fastboot_header_valid(void)
{
    unsigned int *hdr = fastboot_cache_get();
    unsigned int *fb = (unsigned int *)&g_fastboot_cache_loaded;

    if (!fb[0x104 / 4]) {
        if (hdr[1] == 1u && hdr[0] == 0xB1A7E3B1u) {
            unsigned int expect = hdr[10];
            unsigned int seed = hdr[9];
            unsigned int got;
            hdr[10] = 0u;
            got = crc32_buf_strided((const unsigned char *)hdr, 0x100u, seed);
            *(volatile unsigned int *)0x90030004u = 0u;
            if (got == expect)
                fb[0x108 / 4] = 1u;
        }
        fb[0x104 / 4] = 1u;
    }
    return fb[0x108 / 4];
}


/* 0x0000D6F8: verify CRC-32 for each fastboot segment descriptor. */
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

