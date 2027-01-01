#ifndef NAND_PARTS_H
#define NAND_PARTS_H

/* Flash Partition Manager driver (24): where each partition starts and how many blocks it has, with client
   wrappers. */

unsigned int nand_part_get_start(unsigned int idx);
unsigned int nand_part_get_blocks(unsigned int idx);
void nand_part_set_blocks(unsigned int idx, unsigned int val);
void nand_part_restore_limit(void);
unsigned int nand_part_get_size(int idx);
void nand_part_limit_to_chip(void);
void nand_part_add_bad_blocks(int idx1, int idx2);
void nand_part_skip_bad_start(int idx);
void nand_part_locate_next(int a, int b);
struct Driver;

struct Driver *nand_part_get_handle(void);
unsigned int nand_part_cmd_get_blocks(unsigned int arg);
unsigned int nand_part_cmd_get_size(unsigned int arg);
unsigned int nand_part_cmd_get_start(unsigned int arg);
void nand_part_set_next_start(int map_idx, int stat_idx);
void nand_part_locate_all(void);
void nand_part_clear_handle(void);
void nand_part_cmd_restore_limit(void);
void nand_part_cmd_limit_to_chip(void);
void nand_part_cmd_set_blocks(unsigned int a, unsigned int b);
void nand_part_cmd_locate_all(void);

#endif /* NAND_PARTS_H */
