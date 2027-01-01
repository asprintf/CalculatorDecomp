#ifndef NAND_GEOM_H
#define NAND_GEOM_H

/* NAND/flash geometry accessors (src/drivers/nand_geom.c, block size in nand_util.c). */

struct NandGeom {
    unsigned int pad0[3];      /* +0x00..0x0B */
    unsigned int page_shift;   /* +0x0C */
    unsigned int field_10;     /* +0x10 */
    unsigned int field_14;     /* +0x14 */
    unsigned int field_18;     /* +0x18 */
    unsigned int reserved[2];  /* +0x1C..0x23 */
    unsigned char flag_24;     /* +0x24 */
    char *name;                /* +0x28 */
};

struct NandGeom *nand_geom_get(void);
unsigned int nand_geom_page_size(void);
unsigned int nand_geom_get_10(void);
unsigned int nand_geom_page_align_down(unsigned int addr);
unsigned int nand_geom_align_down_block(unsigned int addr);
unsigned int nand_geom_get_18(void);
unsigned int nand_geom_get_flag24(void);
unsigned int nand_geom_block_size(void);

#endif /* NAND_GEOM_H */
