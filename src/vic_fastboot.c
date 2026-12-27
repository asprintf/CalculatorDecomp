/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* PL190 VIC register save/restore and Fastboot RAM (0x90030000) cache helpers. */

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
