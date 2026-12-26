/* CFLAGS: -Os -fno-schedule-insns */
/* Additional small leaf functions across drivers, MMU, and libc. */

extern unsigned int g_var_a70c;
extern unsigned int g_var_cc5c;
extern unsigned int g_var_8ba8;
extern unsigned int g_var_8360;
extern unsigned int g_var_8830;
extern unsigned int g_var_8878;
extern unsigned int g_mmu_l1_table[];
extern volatile unsigned int g_mmio_misc;

struct MiscIdCache {
    unsigned int id;       /* +0x00 */
    unsigned char tag;     /* +0x04 */
};
extern struct MiscIdCache g_misc_id;

void set_var_a70c(unsigned int val)
{
    g_var_a70c = val;
}

unsigned int *get_var_cc5c_addr(void)
{
    return &g_var_cc5c;
}

int stub_zero_de80(void) { return 0; }
int stub_zero_ded0(void) { return 0; }
int stub_zero_df6c(void) { return 0; }

unsigned int mmu_get_l1_entry(unsigned int va)
{
    return g_mmu_l1_table[va >> 20];
}

unsigned int *get_var_8ba8_addr(void)
{
    return &g_var_8ba8;
}

void set_var_8360(unsigned int val)
{
    g_var_8360 = val;
}

struct NamedObj {
    unsigned char pad0[0x24];  /* +0x00..0x23 */
    unsigned char inline_name[0x50]; /* +0x24..0x73 */
    unsigned int use_ptr;      /* +0x74 */
    unsigned int pad1[2];      /* +0x78..0x7F */
    unsigned char *name_ptr;   /* +0x80 */
};

unsigned char *obj_get_name(struct NamedObj *o)
{
    if (!o)
        return 0;
    if (o->use_ptr)
        return o->name_ptr;
    return o->inline_name;
}

void misc_cache_chip_id(void)
{
    if (g_misc_id.id)
        return;
    g_misc_id.tag = (unsigned char)(g_mmio_misc >> 24);
    g_misc_id.id = g_mmio_misc & 0x00FFFFFFU;
}

/* 0x0000D364 */
void nop_d364(unsigned int a) { (void)a; }

extern unsigned int g_var_89f4;
void ncs_x509_sig_free_nop(void *p) { (void)p; }
void ncs_bn_recp_ctx_init_nop(void) {}
void ncs_bn_recp_ctx_free_nop(void) {}
void *get_var_89f4_addr(void) { return &g_var_89f4; }

unsigned int *get_var_8830_addr(void)
{
    return &g_var_8830;
}

unsigned int *get_var_8878_addr(void)
{
    return &g_var_8878;
}

extern unsigned int timer2_read_inv16(void);
extern unsigned int __aeabi_uidiv(unsigned int num, unsigned int den);

/* 0x00009498: busy-wait delay using 32.768 kHz SP804 timer2. */
void delay_ms(unsigned int ms)
{
    unsigned int start = timer2_read_inv16();
    unsigned short ticks = (unsigned short)__aeabi_uidiv(ms << 15, 1000u);
    if (ticks == 0)
        return;
    while ((unsigned short)(timer2_read_inv16() - start) < ticks)
        ;
}

extern unsigned int g_fastboot_cache_loaded[];
extern unsigned int *fastboot_cache_get(void);
extern unsigned int crc32_buf_strided(const unsigned char *buf, unsigned int len, unsigned int stride);

/* 0x0000D67C: validate fastboot header magic/version/CRC once and cache result. */
unsigned int fastboot_header_valid(void)
{
    unsigned int *hdr = fastboot_cache_get();

    if (!g_fastboot_cache_loaded[0x104 / 4]) {
        if (hdr[1] == 1u && hdr[0] == 0xB1A7E3B1u) {
            unsigned int expect = hdr[10];
            unsigned int seed = hdr[9];
            unsigned int got;
            hdr[10] = 0u;
            got = crc32_buf_strided((const unsigned char *)hdr, 0x100u, seed);
            *(volatile unsigned int *)0x90030004u = 0u;
            if (got == expect)
                g_fastboot_cache_loaded[0x108 / 4] = 1u;
        }
        g_fastboot_cache_loaded[0x104 / 4] = 1u;
    }
    return g_fastboot_cache_loaded[0x108 / 4];
}

struct NcsStream {
    unsigned int val;
    unsigned char pad0[0x284];
    unsigned int count;
    unsigned int hist[12];
    unsigned int overflow;
};
extern void ncs_stream_push(struct NcsStream *s);

/* 0x0001C798: pop the last pushed stream value back into val, clearing overflow. */
void ncs_bn_ctx_end(struct NcsStream *s)
{
    if (s) {
        int nv;
        if (s->count == 0)
            ncs_stream_push(s);
        nv = (int)s->count - 1;
        s->overflow = 0;
        s->count = (unsigned int)nv;
        if (nv <= 11)
            s->val = s->hist[nv];
    }
}
