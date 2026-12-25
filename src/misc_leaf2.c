/* CFLAGS: -Os */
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

unsigned int *get_var_8830_addr(void)
{
    return &g_var_8830;
}

unsigned int *get_var_8878_addr(void)
{
    return &g_var_8878;
}
