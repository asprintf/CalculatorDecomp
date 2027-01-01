/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Software update over XMODEM, and the boot stage banner. */

#include "update.h"
#include "battery.h"
#include "boot_image.h"
#include "crc32.h"
#include "nor_client.h"
#include "efuse.h"
#include "pool_table.h"
#include "libc.h"
#include "nand_parts.h"
#include "nucleus/nucleus.h"
#include "timer.h"
#include "uart.h"
#include "xmodem.h"

extern unsigned char g_sdram_base[];

unsigned int boot_seed_rand_chip_id(void)
{
    unsigned int a;
    unsigned int b;
    unsigned int crc;
    unsigned char c;

    efuse_get_id(&a, &b, &c);
    crc = 0x37A52D19u;
    crc = crc32_update_byte(crc, (unsigned char)(a & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 24) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)(b & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 24) & 0xFFu));
    crc = crc32_finish(crc);
    srand(timer2_read_inv16_thunk() + crc);
    {
        unsigned int hi = (unsigned int)rand();
        hi <<= 16;
        hi |= (unsigned int)rand();
        return hi;
    }
}

void thunk_memcpy(void *dst, const void *src, unsigned int len) { memcpy(dst, src, len); }

void thunk_memset(void *dst, int val, unsigned int len) { memset(dst, val, len); }

/* return ROM string "Boot ROM Stage  ". */
const char *boot_stage_banner(void)
{
    return "Boot ROM Stage  ";
}

/* receive a new BootROM image over XMODEM and program it into NOR flash. */
int boot_xmodem_update_nor(int check_batt, int (*abort_cb)(void))
{
    int received;
    unsigned char err;

    console_printf("\n\rReady to download BootROM software...\n\n\r");
    console_printf("Begin XMODEM file transfer.\n\r");
    err = xmodem_recv_stream(g_sdram_base, 0x28400, &received, abort_cb);
    if (err == 0) {
        TCC_Task_Sleep(20u);
        if (check_batt != 0 && batt_is_ok() == 0) {
            console_printf("batteries are low - NOR not programmed.");
            return 0;
        }
        console_printf("Erasing NOR.\n\r");
        if (nor_cmd_erase(0u) == 0) {
            console_printf("Updating NOR with %d bytes.\n\r", received);
            if (nor_cmd_write(0u, 0u, (unsigned int)g_sdram_base, (unsigned int *)&received) == 0) {
                console_printf("NOR has been updated.");
                return 1;
            }
            console_printf("Fatal error updating NOR.");
            return 0;
        }
        console_printf("Fatal error erasing NOR");
    } else {
        console_printf("Download error: %d", err);
        console_printf("\n\rHalting due to download error.\n\r");
        memset(g_sdram_base, 0, 0x28000u);
    }
    return 0;
}

/* download partition image over XMODEM, erase partition, and flash. */
int boot_xmodem_download(unsigned int part, const char *name, int check_batt, int (*abort_cb)(void))
{
    int received;
    unsigned char *buf = g_sdram_base;
    int ok;

    if (part == 0u) {
        unsigned int pool = pool_table_get(3u, 0u);
        unsigned int sz = nand_part_cmd_get_size(0u);
        if (DMC_Allocate_Memory(
                pool, &buf, sz, 0u) != 0) {
            console_printf("Could not allocate buffer for download. Abort transfer.\r\n");
            return 0;
        }
    }
    console_printf("\n\rReady to download %s software...\n\n\r", name);
    console_printf("Begin XMODEM file transfer.\n\r");
    {
        unsigned char err = xmodem_recv_stream(buf, (int)(nand_part_cmd_get_size(part) + 1024u), &received, abort_cb);

        if (err == 0) {
            TCC_Task_Sleep(20u);
            if (check_batt != 0 && batt_is_ok() == 0) {
                console_printf("batteries are low - NAND not programmed.");
                ok = 0;
            } else {
                console_printf("Erasing %s partition.\n\r", name);
                ok = nand_part_erase(part);
                if (ok != 0) {
                    console_printf("Updating %s partition with %d bytes.\n\r", name, received);
                    ok = nand_part_write(part, buf, (unsigned int)received);
                    if (ok != 0) {
                        console_printf("%s partition has been updated.", name);
                        ok = 1;
                    } else {
                        console_printf("Fatal error updating %s partition.", name);
                    }
                } else {
                    console_printf("Fatal error erasing %s partition", name);
                }
            }
        } else {
            console_printf("Download error: %d", err);
            console_printf("\n\rHalting due to download error.\n\r");
            memset(buf, 0, nand_part_cmd_get_size(part));
            ok = 0;
        }
    }
    if (part == 0u)
        DMC_Deallocate_Memory((void *)(buf));
    return ok;
}
