/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern const unsigned int g_nand_geom[];
extern unsigned int g_nand_stats[];
extern unsigned int g_nand_map[];
extern const char g_boot_100_msg[];

/* 0x00003EB8: NAND block size = page_size * pages_per_block. */
unsigned int nand_geom_block_size(void)
{
    return nand_geom_page_size() * g_nand_geom[5];
}


/* 0x0000402C: init object at +0x10 and clear +0x38. */
int obj_init_402c(unsigned char *obj)
{
    int r = Sem_Create(obj + 0x10, (const void *)0x0002045Bu, 0, 11);
    *(unsigned int *)(obj + 0x38) = 0;
    spi_nand_unlock_blocks();
    return r;
}


/* 0x000059F4: accumulate total size while warn_121cc returns non-zero. */
void nand_stats_accum_59f4(int idx)
{
    while (warn_121cc(g_nand_stats[idx]) != 0)
        g_nand_stats[idx] += drv_get_total_size();
}


/* 0x0000EBA8: print NAND geometry info. */
void nand_print_info_eba8(void)
{
    unsigned int total = drv_get_total_size();
    unsigned int count = drv_get_info_18();
    unsigned int f28 = drv_get_info_28();
    console_printf((const char *)0x0002106Bu, f28, ((total >> 10) * count) >> 10);
}


/* 0x00005994: walk blocks skipping bad ones while accumulating skipped size in stats[idx2]. */
unsigned int nand_skip_bad_blocks_stat(int idx1, int idx2)
{
    unsigned int addr = g_nand_stats[idx1];
    unsigned int need = nand_map_get(idx1);
    unsigned int good = 0;

    while (good < need) {
        if (warn_121cc(addr) != 0)
            g_nand_stats[idx2] += drv_get_total_size();
        else
            good++;
        addr += drv_get_total_size();
    }
    return addr;
}


/* 0x000044D4: populate 20-byte NAND/SPI command descriptor. */
void spi_nand_build_cmd(unsigned char *desc, unsigned char op, unsigned int arg0, unsigned int arg2)
{
    memset(desc, 0, 20u);
    desc[16] = 0;
    desc[17] = 1;
    desc[19] = op;
    desc[6] = 1;
    desc[12] = 0;
    desc[15] = 0;
    switch (op) {
    case 0x02:
    case 0x84:
        desc[12] = 1;
        *(unsigned int *)(desc + 8) = arg2;
        desc[4] = 2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x04:
    case 0x06:
    case 0xFF:
        desc[12] = 1;
        break;
    case 0x0B:
        desc[5] = 8;
        desc[4] = 2;
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x0F:
        desc[14] = 1;
        *(unsigned int *)desc = arg0;
        desc[4] = 1;
        desc[13] = 1;
        break;
    case 0x10:
    case 0x13:
    case 0xD8:
        desc[4] = 3;
        *(unsigned int *)desc = arg0;
        desc[12] = 1;
        break;
    case 0x1F:
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        desc[12] = 1;
        desc[4] = 1;
        break;
    case 0x32:
    case 0x34:
        desc[16] = 2;
        desc[12] = 1;
        *(unsigned int *)(desc + 8) = arg2;
        desc[4] = 2;
        *(unsigned int *)desc = arg0;
        break;
    case 0x6B:
        desc[16] = 2;
        desc[5] = 8;
        desc[4] = 2;
        *(unsigned int *)(desc + 8) = arg2;
        *(unsigned int *)desc = arg0;
        break;
    default:
        break;
    }
}


/* 0x00004B7C: inspect NAND OOB status byte at offset 55 and classify wear/state. */
int nand_get_oob_wear_state(unsigned int unused, unsigned int addr, unsigned int *out, unsigned int arg3)
{
    unsigned char b;
    unsigned int aligned = nand_geom_page_align_down(addr);
    int rc;

    (void)unused;
    rc = nand_call_4a6c_page_off(aligned, &b, 55u, 1u, arg3);
    if (rc != 0) {
        *out = 0;
        return rc;
    }
    {
        unsigned int d = b ^ 0x0Fu;
        if (b == 0x0Fu || (d & (0u - d)) == d) {
            *out = 2;
            return 0;
        }
    }
    {
        unsigned int d = (~b) & 0xFFu;
        if (b == 0xFFu || (d & (0u - d)) == d) {
            *out = 4;
            return 0;
        }
    }
    *out = 0;
    return 0;
}


/* 0x000055A4: check NAND bad-block marker byte at page 0, page 1, and last page. */
int nand_is_bad_block(unsigned int unused, unsigned int addr, unsigned int arg2)
{
    unsigned int psz = (unsigned short)nand_geom_page_size();
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned char i;

    (void)unused;
    for (i = 0; i < 3; i++) {
        unsigned char b;
        unsigned int paddr;
        switch (i) {
        case 0:
            paddr = blk;
            break;
        case 1:
            paddr = blk + psz;
            break;
        default:
            paddr = blk + nand_geom_block_size() - psz;
            break;
        }
        if (nand_call_4a6c_page_off(paddr, &b, 0u, 1u, arg2) != 0 || b != 0xFFu)
            return 1;
    }
    return 0;
}


/* 0x00005A54: flush NAND stats slots 0..12 and record remaining blocks in g_nand_map[13]. */
void nand_stats_flush_all(void)
{
    unsigned int info;
    unsigned int used;

    g_nand_stats[0] = 0;
    nand_stats_flush(0, 1);
    nand_stats_flush(1, 2);
    nand_stats_flush(2, 3);
    nand_stats_flush(3, 4);
    nand_stats_flush(4, 5);
    nand_stats_flush(5, 6);
    nand_stats_flush(6, 7);
    nand_stats_flush(7, 8);
    nand_stats_flush(8, 9);
    nand_stats_flush(9, 10);
    nand_stats_flush(10, 11);
    nand_stats_flush(11, 12);
    nand_stats_flush(12, 13);
    info = drv_get_info_18();
    used = nand_stats_get(13) / drv_get_total_size();
    g_nand_map[13] = info - used;
}


/* 0x00011E90: verify `count` consecutive blocks pass warn_121cc/warn_12248 checks. */
int nand_check_erase_blocks(unsigned int addr, unsigned int count)
{
    while (count != 0u) {
        if (addr == drv_align_down_12564(addr) && warn_121cc(addr) != 0) {
            addr += drv_get_total_size();
            continue;
        }
        if (warn_12248(addr) != 0)
            return 0;
        count--;
        addr += drv_get_total_size();
    }
    return 1;
}


unsigned int nand_print_bad_blocks(unsigned int arg)
{
    unsigned int i;
    unsigned int count;
    unsigned int ch;

    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list --\r\n");
    i = 0u;
    count = 0u;
    while (i < nand_geom_get_18()) {
        if (nand_is_bad_block(0x20524157u, i * nand_geom_block_size(), arg) != 0) {
            ch = (unsigned int)drv_get_handle_8();
            count++;
            log_u32_hex(ch, i * nand_geom_block_size());
            call_82c4_if_enabled((unsigned int)drv_get_handle_8(), g_boot_100_msg);
        }
        i++;
    }
    call_82c4_if_enabled((unsigned int)drv_get_handle_8(), "-- Bad Block list end --\r\n");
    return count;
}


/* 0x00005B3C: NAND stats/map ioctl dispatcher. */
void nand_stats_drv_ioctl(void *unused, unsigned int *req)
{
    int cmd = (int)req[0];

    (void)unused;
    req[2] = 0u;
    switch (cmd) {
    case 100:
    case 101:
    case 7:
        break;
    case 0x3E9:
        req[3] = nand_stats_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EA:
        req[3] = nand_map_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EB:
        req[3] = nand_map_scaled(((const unsigned char *)req)[12]);
        break;
    case 0x3EC:
    case 1:
        nand_stats_flush_all();
        break;
    case 0x3ED:
        nand_map_set(((const unsigned char *)req)[12], req[7]);
        break;
    case 0x3EE:
        nand_stats_update_13();
        break;
    case 0x3EF:
        nand_stats_latch();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}


/* 0x00004B3C: call 0x4A6C with c offset by page_size. */
int nand_call_4a6c_page_off(unsigned int a, unsigned int b, unsigned short c, unsigned int d, unsigned int e)
{
    unsigned int pg = nand_geom_page_size();
    unsigned short c2 = (unsigned short)(c + pg);
    return spi_nand_read_page_bytes(a, b, c2, d, e);
}


/* 0x00012670: count shift-sized units from aligned addr to next block boundary. */
unsigned int drv_span_units(unsigned int addr)
{
    unsigned int base, end;
    drv8_init_info_3e8();
    base = drv_align_down_12540(addr);
    end = drv_align_down_12564(base + drv_get_total_size());
    return (end - base) / drv_get_shift_size();
}


/* 0x00013540: compute offset using 0x134BC or fallback total_size + arg. */
unsigned int drv_calc_offset_13540(unsigned int arg)
{
    int r = nand_find_erased_page(arg);
    if (r == -1)
        return (drv_get_total_size() + arg) - drv_get_shift_size();
    return (unsigned int)r - drv_get_shift_size();
}

