#ifndef NAND_CLIENT_H
#define NAND_CLIENT_H

/* Client wrappers for the NAND driver (8): reads and writes that skip bad blocks. */

int nand_check_erase_blocks(unsigned int addr, unsigned int count);
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr, unsigned int pct_start, unsigned char pct_end, void (*progress_cb)(unsigned short));
int nand_write_skip_bad(const unsigned char *buf, unsigned int len, unsigned int addr);
void *drv_get_handle_8(void);
unsigned int drv8_cmd_3ef(unsigned int a, unsigned int b);
int drv8_cmd_3ed(unsigned int a, unsigned int b);
int drv8_cmd_3e9(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p, unsigned int a6);
void drv8_init_info_3e8(void);
unsigned int drv_align_down_12540(unsigned int addr);
unsigned int drv_align_down_12564(unsigned int addr);
unsigned int drv_get_info_28(void);
unsigned int drv_get_info_18(void);
unsigned int drv_get_info_14(void);
unsigned int drv_get_shift_size(void);
unsigned int drv_get_total_size(void);
unsigned int drv_span_units(unsigned int addr);
int warn_121cc(unsigned int arg);
int warn_12248(unsigned int arg);
int nand_write_units(unsigned int addr, const void *src, unsigned int len);
int nand_read_units(unsigned int addr, void *dst, unsigned int len);
int nand_find_erased_page(unsigned int addr);

#endif /* NAND_CLIENT_H */
