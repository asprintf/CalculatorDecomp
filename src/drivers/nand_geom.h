#ifndef NAND_GEOM_H
#define NAND_GEOM_H

/* NAND geometry and the probe that fills it in. */

struct NandGeom {
    unsigned char field_00;    /* +0x00 */
    unsigned char field_01;    /* +0x01 */
    unsigned char pad_02[2];   /* +0x02 */
    unsigned int pad_04[2];    /* +0x04 */
    unsigned int page_shift;   /* +0x0C */
    unsigned int spare_size;   /* +0x10 */
    unsigned int block_pages;  /* +0x14 */
    unsigned int blocks;       /* +0x18 */
    unsigned int field_1c[2];  /* +0x1C: cleared by the probe */
    unsigned char user_spare;  /* +0x24: spare bytes a caller may use */
    const char *name;                /* +0x28 */
};

extern struct NandGeom g_nand_geom;
extern char g_nand_name[];

struct NandGeom *nand_geom_get(void);
unsigned int nand_geom_page_size(void);
unsigned int nand_geom_spare_size(void);
unsigned int nand_geom_page_align_down(unsigned int addr);
unsigned int nand_geom_align_down_block(unsigned int addr);
unsigned int nand_geom_block_size(void);
unsigned int nand_geom_block_count(void);
unsigned int nand_geom_user_spare_size(void);
int nand_probe_otp_geom(void);
unsigned int nand_geom_block_pages(void);

#endif /* NAND_GEOM_H */
