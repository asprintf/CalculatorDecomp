#ifndef FASTBOOT_H
#define FASTBOOT_H

/* Resume from an image left in RAM: cached header, CRC checks and jump. */

unsigned int *fastboot_cache_get(void);
void fastboot_cache_clear(void);
unsigned int fastboot_header_valid(void);
int fastboot_verify_segments_crc(unsigned int *bad_idx);
void boot_fastboot_resume(void);

#endif /* FASTBOOT_H */
