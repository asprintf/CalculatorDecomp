#ifndef BOOT_IMAGE_H
#define BOOT_IMAGE_H

/* Load boot images from NAND and jump to them. */

struct FwImgHdr;

void call_fn_ptr(void (*fn)(void));
void boot_jump_to_image(const struct FwImgHdr *hdr);
void boot_load_and_exec_part(unsigned int part, const char *name, void (*progress_cb)(unsigned short));
int boot_load_nand_image(unsigned int src, struct FwImgHdr *hdr, void (*progress_cb)(unsigned short));
int nand_part_load_image(unsigned int part, struct FwImgHdr *hdr, void (*progress_cb)(unsigned short));
int nand_part_write(unsigned int part, const unsigned char *buf, unsigned int len);
int nand_part_erase(unsigned int a);
void nand_print_info(void);
int boot_runs_from_sdram(void);

#endif /* BOOT_IMAGE_H */
