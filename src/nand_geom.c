/* CFLAGS: -Os */
/* NAND/flash geometry accessors (0x00003E4C..0x00003F00). */

struct NandGeom {
    unsigned int pad0[3];      /* +0x00..0x0B */
    unsigned int page_shift;   /* +0x0C */
    unsigned int field_10;     /* +0x10 */
    unsigned int field_14;     /* +0x14 */
    unsigned int field_18;     /* +0x18 */
    unsigned int pad1[2];      /* +0x1C..0x23 */
    unsigned char flag_24;     /* +0x24 */
};

extern struct NandGeom g_nand_geom;

struct NandGeom *nand_geom_get(void)
{
    return &g_nand_geom;
}

unsigned int nand_geom_page_size(void)
{
    return 1U << g_nand_geom.page_shift;
}

unsigned int nand_geom_get_10(void)
{
    return g_nand_geom.field_10;
}

unsigned int nand_geom_page_align_down(unsigned int addr)
{
    return addr & (~0U << g_nand_geom.page_shift);
}

unsigned int nand_geom_align_down_block(unsigned int addr)
{
    return addr & -(g_nand_geom.field_14 << g_nand_geom.page_shift);
}

unsigned int nand_geom_get_18(void)
{
    return g_nand_geom.field_18;
}

unsigned char nand_geom_get_flag24(void)
{
    return g_nand_geom.flag_24;
}
