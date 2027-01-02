/* CFLAGS: -Os */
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
#include "version.h"

char g_ver_str_buf[16] = {0};

/* major number of a packed 8.8.16 version. */
unsigned char version_major(unsigned int v) { return v >> 24; }

/* minor number of a packed 8.8.16 version. */
unsigned char version_minor(unsigned int v) { return v >> 16; }

/* build number of a packed 8.8.16 version. */
unsigned short version_build(unsigned int v) { return v; }

/* return an empty string. */
const char *boot_empty_str(void) { return ""; }

/* build date line of the banner. */
const char *boot_build_date_str(void)
{
    return VER_BUILD_DATE;
}

const char *boot_copyright_str(void)
{
    return VER_COPYRIGHT;
}

unsigned short boot_info_get_46(void) { return BOOT_INFO->half_46; }

unsigned short boot_info_is_dev_boot_unit(void) { return BOOT_INFO->is_dev_boot_unit; }

unsigned int boot_info_get_loader_version(void) { return BOOT_INFO->loader_version; }

unsigned int boot_info_get_04(void) { return BOOT_INFO->word_04; }

unsigned int boot_info_get_version(void) { return BOOT_INFO->version; }

/* lazily format boot version string (boot ROM: "5.0.0.42") into g_ver_str_buf. */
char *boot_get_version_str(void)
{
    const char *major = VER_MAJOR_STR;
    const char *minor = VER_MINOR_STR;
    const char *build = VER_BUILD_STR;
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

/* pack the version as major << 24 | minor << 16 | build. */
unsigned int boot_get_version_u32(void)
{
    char *s = (char *)VER_BUILD_STR;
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
    return (val & 0xFFFFu) | (unsigned int)VER_MAJOR << 24 | VER_MINOR << 16;
}

unsigned int thunk_boot_get_version_u32(void) { return boot_get_version_u32(); }

int boot_get_version_if_stage5(void)
{
    if (boot_get_stage() == 5)
        return boot_get_version_u32();
    return 0;
}

/* print CPU/AHB/APB clock frequencies in MHz. */
void boot_print_clocks(void)
{
    unsigned int cpu = clock_get_cpu() / 1000000u;
    unsigned int ahb = clock_get_ahb() / 1000000u;
    unsigned int apb = clock_get_apb() / 1000000u;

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
    console_puts(boot_build_date_str());
    console_puts("\r\n");
    console_puts(boot_copyright_str());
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
