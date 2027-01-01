#ifndef NAND_GEOM_H
#define NAND_GEOM_H

/* NAND geometry and the probe that fills it in. */

struct NandGeom {
    unsigned int pad0[3];      /* +0x00..0x0B */
    unsigned int page_shift;   /* +0x0C */
    unsigned int spare_size;   /* +0x10 */
    unsigned int block_pages;  /* +0x14 */
    unsigned int blocks;       /* +0x18 */
    unsigned int reserved[2];  /* +0x1C..0x23 */
    unsigned char user_spare;  /* +0x24: spare bytes a caller may use */
    char *name;                /* +0x28 */
};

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
