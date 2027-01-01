#ifndef NAND_SCAN_H
#define NAND_SCAN_H

/* Search partitions that are written one page after the other. */

int nand_find_last_used_block(unsigned int start, unsigned int blocks);
int nand_find_first_free_block(unsigned int start, unsigned int blocks);

#endif /* NAND_SCAN_H */
