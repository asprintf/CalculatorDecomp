/* CFLAGS: -Os */
/* PL190 VIC register save/restore and Fastboot RAM (0x90030000) cache helpers. */

struct FastbootCache {
    unsigned int loaded;
    unsigned int data[64];
    unsigned int f104;
    unsigned int f108;
};

extern volatile unsigned int g_vic[];
extern volatile unsigned int g_fastboot_ram[];
extern struct FastbootCache g_fastboot_cache_loaded;
extern unsigned int g_vic_save_34;
extern unsigned int g_vic_save_100[16];
extern unsigned int g_vic_save_200[16];

/* 0x0000D2E0: lazily cache 256 bytes of Fastboot RAM (0x90030000). */
unsigned int *fastboot_cache_get(void)
{
    if (!g_fastboot_cache_loaded.loaded) {
        int i;
        for (i = 0; i < 64; i++)
            g_fastboot_cache_loaded.data[i] = g_fastboot_ram[i];
        g_fastboot_cache_loaded.loaded = 1;
    }
    return g_fastboot_cache_loaded.data;
}

/* 0x0000D32C: clear Fastboot RAM (0x90030000) and cache tail fields. */
void fastboot_cache_clear(void)
{
    int i;

    g_fastboot_cache_loaded.f108 = 0;
    g_fastboot_cache_loaded.f104 = 0;
    for (i = 0; i < 64; i++)
        g_fastboot_ram[i] = 0;
}

/* 0x0001324C: save PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_save_state(void)
{
    int i;

    g_vic_save_34 = g_vic[0x34 / 4];
    for (i = 0; i < 16; i++) {
        g_vic_save_100[i] = g_vic[0x100 / 4 + i];
        g_vic_save_200[i] = g_vic[0x200 / 4 + i];
    }
}

/* 0x000132A8: restore PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_restore_state(void)
{
    int i;

    g_vic[0x34 / 4] = g_vic_save_34;
    for (i = 0; i < 16; i++) {
        g_vic[0x100 / 4 + i] = g_vic_save_100[i];
        g_vic[0x200 / 4 + i] = g_vic_save_200[i];
    }
}
