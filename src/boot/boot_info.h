#ifndef BOOT_INFO_H
#define BOOT_INFO_H

/* Version fields, banner text and the boot info block in SRAM. */

const char *boot_print_banner(void);
const char *get_build_date_str(void);
char *boot_get_version_str(void);
unsigned int boot_get_version_u32(void);
unsigned int thunk_boot_get_version_u32(void);
int boot_get_version_if_mode5(void);
void boot_print_clocks(void);
void boot_print_banner_info(void);
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target);

#endif /* BOOT_INFO_H */
