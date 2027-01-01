/* CFLAGS: -Os */
/* Version field helpers and getters for the boot info block in SRAM (0x0000FB24..0x0000FC2C). */

#include "libc.h"
#include "rom_misc.h"

extern const char g_boot_empty_str[];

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

/* 0x0000FB24: major number of a packed 8.8.16 version. */
unsigned char version_major(unsigned int v) { return v >> 24; }
/* 0x0000FB2C: minor number of a packed 8.8.16 version. */
unsigned char version_minor(unsigned int v) { return v >> 16; }
/* 0x0000FB38: build number of a packed 8.8.16 version. */
unsigned short version_build(unsigned int v) { return v; }

/* 0x0000FB44: return an empty string. */
const char *boot_empty_str(void) { return g_boot_empty_str; }

/* 0x0000FB68 */
unsigned short boot_info_get_46(void) { return BOOT_INFO->half_46; }
/* 0x0000FB90 */
unsigned short boot_info_get_44(void) { return BOOT_INFO->half_44; }
/* 0x0000FBB8 */
unsigned int boot_info_get_4c(void) { return BOOT_INFO->word_4c; }
/* 0x0000FBE0 */
unsigned int boot_info_get_04(void) { return BOOT_INFO->word_04; }
/* 0x0000FC08 */
unsigned int boot_info_get_00(void) { return BOOT_INFO->word_00; }

/* 0x0000FF1C */
int boot_const_290(void) { return 0x290; }
/* 0x0000FF24 */
int boot_const_2a0(void) { return 0x2A0; }
