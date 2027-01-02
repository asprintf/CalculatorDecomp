/* CFLAGS: -Os -fstack-protector */
/* Serial NAND chip access: spare bytes. */

#include "spi_nand.h"
#include "nand_geom.h"

/* read bytes of the spare area, with up to five tries. */
int spi_nand_read_spare_bytes(unsigned int addr, void *buf, unsigned short off, unsigned int len, int quad)
{
    unsigned short col = (unsigned short)(off + nand_geom_page_size());
    int tries;
    int rc;

    for (tries = 0; tries < 5; tries++) {
        rc = spi_nand_read_page_bytes(addr, buf, col, len, quad);
        if (rc == 0)
            break;
    }
    return rc;
}
