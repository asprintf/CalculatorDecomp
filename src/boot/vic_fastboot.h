#ifndef VIC_FASTBOOT_H
#define VIC_FASTBOOT_H

/* PL190 VIC register save/restore and Fastboot RAM cache helpers (src/boot/vic_fastboot.c). */

unsigned int *fastboot_cache_get(void);
void fastboot_cache_clear(void);
void vic_save_state(void);
void vic_restore_state(void);

#endif /* VIC_FASTBOOT_H */
