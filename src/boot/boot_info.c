/* CFLAGS: -Os -fno-inline */
/* Version fields, banner text and the boot info block in SRAM. */

#include "boot_info.h"
#include "auth_tables.h"
#include "libc.h"
#include "model.h"
#include "pmu_client.h"
#include "serial_client.h"
#include "sys_stubs.h"
#include "uart.h"
#include "update.h"

#define BOOT_INFO ((struct BootInfo *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u))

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

char g_ver_str_buf[16] = {0};

/* major number of a packed 8.8.16 version. */
unsigned char version_major(unsigned int v) { return v >> 24; }

/* minor number of a packed 8.8.16 version. */
unsigned char version_minor(unsigned int v) { return v >> 16; }

/* build number of a packed 8.8.16 version. */
unsigned short version_build(unsigned int v) { return v; }

/* return an empty string. */
const char *boot_empty_str(void) { return ""; }

/* return ROM build timestamp banner string. */
const char *boot_print_banner(void)
{
    return "Build: 2018/3/2, 14:16:20";
}

const char *get_build_date_str(void)
{
    return "Copyright (c) 2006-2018 Texas Instruments Incorporated";
}

unsigned short boot_info_get_46(void) { return BOOT_INFO->half_46; }

unsigned short boot_info_get_44(void) { return BOOT_INFO->half_44; }

unsigned int boot_info_get_4c(void) { return BOOT_INFO->word_4c; }

unsigned int boot_info_get_04(void) { return BOOT_INFO->word_04; }

unsigned int boot_info_get_00(void) { return BOOT_INFO->word_00; }

/* lazily format boot version string "5.0.0.42" into g_ver_str_buf. */
char *boot_get_version_str(void)
{
    const char *major = "5";
    const char *minor = "00";
    const char *build = "42";
    char *buf = g_ver_str_buf;
    int pos = 0;
    int i, j;

    if (buf[0] == '\0') {
        for (i = 0; i < strlen(major); i++)
            buf[pos++] = major[i];
        buf[pos++] = '.';
        if (strlen(minor) < 2) {
            buf[pos++] = '0';
            i = 0;
        } else {
            for (i = 0; i < strlen(minor) - 1; i++)
                buf[pos++] = minor[i];
        }
        buf[pos++] = '.';
        buf[pos++] = minor[i];
        buf[pos++] = '.';
        for (j = 0; j < strlen(build); j++)
            buf[pos++] = build[j];
        buf[pos] = '\0';
    }
    return buf;
}

/* parse ROM build number string ("42") into (5 << 24) | num. */
unsigned int boot_get_version_u32(void)
{
    char *s = (char *)"42";
    unsigned int i = 0u;
    unsigned int val = 0u;

    while (i < strlen(s)) {
        if (!isdigit((unsigned char)s[i])) {
            s[i] = '\0';
            break;
        }
        i++;
    }
    if (strlen(s) != 0u)
        val = (unsigned int)atoi_simple(s);
    return (val & 0xFFFFu) | 0x05000000u;
}

unsigned int thunk_boot_get_version_u32(void) { return boot_get_version_u32(); }

int boot_get_version_if_mode5(void)
{
    if (stub_zero_df6c() == 5)
        return boot_get_version_u32();
    return 0;
}

/* print CPU/AHB/APB clock frequencies in MHz. */
void boot_print_clocks(void)
{
    unsigned int cpu = drv15_get_3fa_dispatch() / 1000000u;
    unsigned int ahb = drv15_get_3fb_dispatch() / 1000000u;
    unsigned int apb = drv15_get_3fc_dispatch() / 1000000u;

    console_printf("Clocks:  CPU = %d MHz AHB = %d MHz APB = %d MHz\r\n\r\n", cpu, ahb, apb);
}

/* print Boot ROM banner, version, build date, and key mode. */
void boot_print_banner_info(void)
{
    console_puts("\n\n\n\r");
    console_puts(boot_stage_banner());
    console_puts("(");
    console_puts(boot_get_version_str());
    console_puts(")\r\n");
    console_puts(boot_print_banner());
    console_puts("\r\n");
    console_puts(get_build_date_str());
    console_puts("\r\n\r\n");
    if (auth_is_dev_mode())
        console_puts("Using developer keys.\r\n");
    else
        console_puts("Using production keys.\r\n");
    console_puts("\r\n");
}

/* search up to max bytes before NUL for target byte. */
const unsigned char *memchr_nz(const unsigned char *s, unsigned int max, unsigned char target)
{
    unsigned int i = 0;

    while (i < max && s[i] != 0) {
        if (s[i] == target)
            return s + i;
        i++;
    }
    return 0;
}

int boot_const_290(void) { return 0x290; }

int boot_const_2a0(void) { return 0x2A0; }
