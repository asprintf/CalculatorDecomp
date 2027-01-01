#ifndef BOOT_IMAGE_H
#define BOOT_IMAGE_H

/* Load boot images from NAND and jump to them. */

void call_fn_ptr(void (*fn)(void));
void boot_jump_to_image(const char *hdr);
void boot_load_and_exec_part(unsigned int part, const char *name, unsigned int cb);
int boot_load_nand_image(unsigned int src, unsigned int *hdr, unsigned int cb);
int nand_part_load_image(unsigned int a, unsigned int b, unsigned int c);
int nand_part_write(unsigned int a, unsigned int b, unsigned int c);
int nand_part_erase(unsigned int a);
void nand_print_info(void);

#endif /* BOOT_IMAGE_H */
