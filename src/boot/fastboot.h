#ifndef FASTBOOT_H
#define FASTBOOT_H

/* Fastboot RAM header cache (src/boot/fastboot.c). */

unsigned int *fastboot_cache_get(void);
void fastboot_cache_clear(void);

#endif /* FASTBOOT_H */
