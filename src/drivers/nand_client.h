#ifndef NAND_CLIENT_H
#define NAND_CLIENT_H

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
unsigned int nand_get_name(void);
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

#endif /* NAND_CLIENT_H */
