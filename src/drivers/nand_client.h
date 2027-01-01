#ifndef NAND_CLIENT_H
#define NAND_CLIENT_H

#include "nand_geom.h"

extern struct NandGeom g_nand_info;     /* copy of the driver's geometry */
extern unsigned int g_nand_info_loaded;

/* Client wrappers for the NAND driver (8): reads and writes that skip bad blocks. */

struct Driver;

int nand_erase_good_blocks(unsigned int addr, unsigned int count);
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr, unsigned int pct_start, unsigned char pct_end, void (*progress_cb)(unsigned short));
int nand_write_skip_bad(const unsigned char *buf, unsigned int len, unsigned int addr);
struct Driver *nand_get_handle(void);
unsigned int nand_cmd_is_bad_block(unsigned int tag, unsigned int addr);
int nand_cmd_erase_block(unsigned int tag, unsigned int addr);
int nand_cmd_read_pages(unsigned int tag, unsigned int addr, void *data, unsigned char *user,
                        unsigned short user_len, unsigned short *count, unsigned int unused);
void nand_load_info(void);
unsigned int nand_page_align_down(unsigned int addr);
unsigned int nand_block_align_down(unsigned int addr);
const char *nand_get_name(void);
unsigned int nand_get_block_count(void);
unsigned int nand_get_pages_per_block(void);
unsigned int nand_get_page_size(void);
unsigned int nand_get_block_size(void);
unsigned int nand_pages_to_block_end(unsigned int addr);
int nand_raw_is_bad_block(unsigned int arg);
int nand_raw_erase_block(unsigned int arg);
int nand_write_units(unsigned int addr, const void *src, unsigned int len);
int nand_read_units(unsigned int addr, void *dst, unsigned int len);
int nand_find_erased_page(unsigned int addr);
void nand_clear_handle(void);
unsigned char nand_cmd_get_io_mode(void);
int nand_cmd_set_io_mode(unsigned int arg);
int nand_cmd_read_pages_raw(unsigned int addr, unsigned char *data, unsigned char *spare, unsigned short *count);
int nand_cmd_get_wear_state(unsigned int tag, unsigned int addr, unsigned int *out);
int nand_cmd_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count);
int nand_cmd_write_spare_user(unsigned int tag, unsigned int addr, unsigned char *user, unsigned char user_len, unsigned short *count);
int nand_cmd_read_spare_user(unsigned int tag, unsigned int addr, unsigned char *user, unsigned char user_len, unsigned short *count);
int nand_cmd_write_spare(unsigned int tag, unsigned int addr, unsigned char *buf, unsigned short count);
int nand_cmd_read_spare(unsigned int tag, unsigned int addr, unsigned char *buf, unsigned short count);
int nand_cmd_write_pages(unsigned int tag, unsigned int addr, void *data, unsigned char *user, unsigned short user_len, unsigned short *count, unsigned int unused);
unsigned int nand_cmd_print_bad_blocks(void);
unsigned char nand_get_info_byte1(void);
unsigned char nand_get_info_byte0(void);
unsigned char nand_get_user_spare_size(void);
unsigned int nand_get_spare_size(void);
void nand_reset_info(void);
int nand_raw_erase_blocks(unsigned int a, unsigned int b);
int nand_raw_write_spare(unsigned int addr, unsigned char *buf, unsigned short count);
int nand_raw_read_spare(unsigned int addr, unsigned char *buf, unsigned short count);
unsigned int nand_find_last_written_page(unsigned int arg);

#endif /* NAND_CLIENT_H */
