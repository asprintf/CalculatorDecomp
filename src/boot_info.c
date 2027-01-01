/* CFLAGS: -Os */
/* Version field helpers and getters for the boot info block in SRAM. */

#include "libc.h"
#include "rom_misc.h"


/* Boot info block shared with the later boot stages. */
struct BootInfo {
    unsigned int word_00;
    unsigned int word_04;
    unsigned char pad_08[0x3C];
    unsigned short half_44;
    unsigned short half_46;
    unsigned int pad_48;
    unsigned int word_4c;
};

#define BOOT_INFO ((struct BootInfo *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u))

/* major number of a packed 8.8.16 version. */
unsigned char version_major(unsigned int v) { return v >> 24; }
/* minor number of a packed 8.8.16 version. */
unsigned char version_minor(unsigned int v) { return v >> 16; }
/* build number of a packed 8.8.16 version. */
unsigned short version_build(unsigned int v) { return v; }

/* return an empty string. */
const char *boot_empty_str(void) { return ""; }

unsigned short boot_info_get_46(void) { return BOOT_INFO->half_46; }
unsigned short boot_info_get_44(void) { return BOOT_INFO->half_44; }
unsigned int boot_info_get_4c(void) { return BOOT_INFO->word_4c; }
unsigned int boot_info_get_04(void) { return BOOT_INFO->word_04; }
unsigned int boot_info_get_00(void) { return BOOT_INFO->word_00; }

int boot_const_290(void) { return 0x290; }
int boot_const_2a0(void) { return 0x2A0; }
