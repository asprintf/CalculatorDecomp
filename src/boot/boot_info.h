#ifndef BOOT_INFO_H
#define BOOT_INFO_H

/* Version fields, banner text and the boot info block in SRAM. */

/* Block in SRAM that the boot ROM leaves for the later boot stages. Fields that only have a getter here are
   named after their offset. */
struct BootInfo {
    unsigned int version;          /* +0x00: boot ROM version, see boot_get_version_u32 */
    unsigned int word_04;          /* +0x04 */
    unsigned char pad_08[6];       /* +0x08 */
    unsigned short progress;       /* +0x0E: last boot step reached (boot_set_progress adds 1000) */
    unsigned int load_addr;        /* +0x10: where the boot loader runs */
    unsigned int sysmem_end;       /* +0x14: end of the boot loader's memory pool */
    unsigned int pad_18;           /* +0x18 */
    unsigned char keys[18];        /* +0x1C: keys held at startup, see keypad_copy_state */
    unsigned short pad_2e;         /* +0x2E */
    unsigned int magic;            /* +0x30: BOOT_INFO_MAGIC once the boot loader has filled the block */
    unsigned short reboot_mode;    /* +0x34: why the last reboot was asked for */
    unsigned int svc_table;        /* +0x38: boot ROM service table */
    unsigned int wakeup_status;    /* +0x3C: see TI_PMU_wakeupStatus */
    unsigned int on_key_level;     /* +0x40: 0 if ON was held at startup */
    unsigned short is_dev_boot_unit; /* +0x44: a developer unit, whatever the certificate says */
    unsigned short half_46;        /* +0x46 */
    unsigned short has_dev_cert;   /* +0x48: a developer certificate for this calculator is in flash */
    unsigned short pad_4a;         /* +0x4A */
    unsigned int loader_version;   /* +0x4C: the boot loader stores its version here */
    unsigned int pad_50;           /* +0x50 */
    const unsigned char *dev_keys; /* +0x54 */
    unsigned short dev_keys_len;   /* +0x58 */
    unsigned short pad_5a;         /* +0x5A */
    unsigned int display_flags;    /* +0x5C: BOOT_BACKLIGHT_ON, BOOT_LCD_ON */
    unsigned int anim_frame;       /* +0x60: frame the boot animation stopped at */
    unsigned int load_time;        /* +0x64: ticks when the next stage was loaded */
    unsigned int console_port;     /* +0x68: serial port of the console */
    unsigned int flags;            /* +0x6C: bit 0 is clear while the OS loader is being started */
};

#define BOOT_BACKLIGHT_ON  1u
#define BOOT_LCD_ON        2u

#define BOOT_INFO_MAGIC 0xB1A7E3B1u

/* The block is somewhere else on Firebird (CX and CM). Needs model.h. */
#define BOOT_INFO ((struct BootInfo *)(is_firebird() ? 0xA4012EB0u : 0xA403F600u))

const char *boot_build_date_str(void);
const char *boot_copyright_str(void);
char *boot_get_version_str(void);
unsigned int boot_get_version_u32(void);
unsigned int thunk_boot_get_version_u32(void);
int boot_get_version_if_stage5(void);
void boot_print_clocks(void);
void boot_print_banner_info(void);
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target);
unsigned char version_major(unsigned int v);
unsigned char version_minor(unsigned int v);
unsigned short version_build(unsigned int v);
const char *boot_empty_str(void);
unsigned short boot_info_get_46(void);
unsigned short boot_info_is_dev_boot_unit(void);
unsigned int boot_info_get_loader_version(void);
unsigned int boot_info_get_04(void);
unsigned int boot_info_get_version(void);
int boot_const_290(void);
int boot_const_2a0(void);

#endif /* BOOT_INFO_H */
