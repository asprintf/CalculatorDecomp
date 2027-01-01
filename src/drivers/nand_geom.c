/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* NAND geometry and the probe that fills it in. */

#include "nand_geom.h"
#include "libc.h"
#include "spi_nand.h"

/* First 100 bytes of the chip's OTP parameter page. */
struct NandOtpPage {
    unsigned char pad0[32];
    char name[48];             /* +0x20 */
    unsigned int page_size;    /* +0x50 */
    unsigned short spare_size; /* +0x54 */
    unsigned char pad1[6];
    unsigned int block_pages;  /* +0x5C */
    unsigned int blocks;       /* +0x60 */
};

struct NandGeom g_nand_geom = {{0}};
char g_nand_name[64] = {0};

struct NandGeom *nand_geom_get(void)
{
    return &g_nand_geom;
}

unsigned int nand_geom_page_size(void)
{
    return 1U << g_nand_geom.page_shift;
}

unsigned int nand_geom_spare_size(void)
{
    return g_nand_geom.spare_size;
}

unsigned int nand_geom_page_align_down(unsigned int addr)
{
    return addr & (~0U << g_nand_geom.page_shift);
}

unsigned int nand_geom_align_down_block(unsigned int addr)
{
    return addr & -(g_nand_geom.block_pages << g_nand_geom.page_shift);
}

/* NAND block size = page_size * pages_per_block. */
unsigned int nand_geom_block_size(void)
{
    return nand_geom_page_size() * g_nand_geom.block_pages;
}

/* pages per erase block. */
unsigned int nand_geom_block_pages(void)
{
    return g_nand_geom.block_pages;
}

unsigned int nand_geom_block_count(void)
{
    return g_nand_geom.blocks;
}

unsigned int nand_geom_user_spare_size(void)
{
    return g_nand_geom.user_spare;
}

/* read the OTP page and fill in the geometry, or fall back to defaults. */
int nand_probe_otp_geom(void)
{
    struct NandOtpPage otp;
    int rc;
    int shift;

    rc = spi_nand_read_otp_page1(&otp);
    memset(&g_nand_geom, 0, sizeof g_nand_geom);
    if (rc == 0) {
        shift = 0;
        while (otp.page_size != 0) {
            otp.page_size >>= 1;
            shift++;
        }
        memset(g_nand_name, 0, sizeof g_nand_name);
        g_nand_geom.spare_size = otp.spare_size;
        g_nand_geom.block_pages = otp.block_pages;
        g_nand_geom.page_shift = shift - 1;
        g_nand_geom.blocks = otp.blocks;
        g_nand_geom.reserved[0] = 0;
        g_nand_geom.name = g_nand_name;
        memcpy(g_nand_name, otp.name, 12);
        g_nand_geom.reserved[1] = 0;
        g_nand_geom.user_spare = 15;
    } else {
        g_nand_geom.page_shift = 11;
        g_nand_geom.blocks = 1024;
        g_nand_geom.spare_size = 64;
        g_nand_geom.block_pages = 64;
        g_nand_geom.reserved[0] = 0;
        g_nand_geom.name = g_nand_name;
        strncpy(g_nand_name, "Not Present", sizeof g_nand_name);
        g_nand_geom.reserved[1] = 0;
        g_nand_geom.user_spare = 15;
    }
    return rc;
}
