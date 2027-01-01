#ifndef NAND_PARTS_H
#define NAND_PARTS_H

/* Flash Partition Manager driver (24): partition map, wear statistics, client wrappers. */

unsigned int nand_stats_get(unsigned int idx);
unsigned int nand_map_get(unsigned int idx);
void nand_map_set(unsigned int idx, unsigned int val);
void nand_stats_latch(void);
unsigned int nand_map_scaled(int idx);
void nand_stats_update_13(void);
void nand_skip_bad_blocks_stat(int idx1, int idx2);
void nand_stats_accum(int idx);
void nand_stats_flush(int a, int b);
void *drv_get_handle_24(void);
unsigned int drv24_get_u32_3ea(unsigned int arg);
unsigned int drv24_get_u32_3eb(unsigned int arg);
unsigned int drv24_get_u32_3e9(unsigned int arg);

#endif /* NAND_PARTS_H */
