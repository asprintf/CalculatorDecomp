/* CFLAGS: -Os -fstack-protector */
/* Erase flash blocks. */

#include "nand_client.h"
#include "nand_geom.h"
#include "uart.h"

/* erase count good blocks from addr on, skipping bad ones. */
int nand_erase_good_blocks(unsigned int addr, unsigned int count)
{
    unsigned int blocks = nand_geom_block_count();
    unsigned int last = nand_get_block_size() * (blocks - 1);

    while (count != 0) {
        if (addr > last) {
            console_printf("%s(): Trying to Access beyond end on NAND: addr=0x%08X\r\n", "NAND_eraseImage", addr);
            return 1;
        }
        if (nand_raw_is_bad_block(addr)) {
            console_printf("%s(): Bad block detected: addr=0x%08X\r\n", "NAND_eraseImage", addr);
            addr += nand_get_block_size();
            continue;
        }
        count--;
        if (nand_raw_erase_block(addr))
            return 0;
        addr += nand_get_block_size();
    }
    return 1;
}
