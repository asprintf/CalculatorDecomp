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

extern volatile unsigned int g_sdram_ctrl[];
extern unsigned int g_sdram_init_a618[];

/* 0x00003A58: compute total SDRAM size from FTDDR3030 reg +0x10. */
unsigned int sdram_total_size(void)
{
    unsigned int reg = g_sdram_ctrl[4];
    unsigned int sz = get_table_3a40(reg & 7u);
    if (reg & 0x10000u)
        sz += get_table_3a40((reg & 0x700u) >> 8);
    return sz;
}


/* 0x00003B24: replay SDRAM init pairs from g_sdram_init_a618 and poll reg4 bit 8. */
void sdram_replay_init_table(int mode)
{
    unsigned int count = g_sdram_init_a618[1];
    unsigned int i = 0;

    if (!count || !g_sdram_init_a618[0])
        return;
    if (sdram_get_reg4_bit8())
        return;
    do {
        unsigned int *pair = (unsigned int *)g_sdram_init_a618[0];
        volatile unsigned int *reg = (volatile unsigned int *)*pair;
        g_sdram_init_a618[0] += 4u;
        {
            unsigned int val = *(unsigned int *)g_sdram_init_a618[0];
            g_sdram_init_a618[0] += 4u;
            *reg = val;
        }
        i++;
    } while (i != count);
    *(volatile unsigned int *)0x90120004u = mode ? 1u : 0x01000000u;
    poll_until_timeout((volatile unsigned int *)sdram_get_reg4_bit8, 0u, 0x147u);
}


/* 0x00003AAC: reallocate SDRAM init table array and copy count 8-byte pairs. */
void sdram_set_init_table(const unsigned int *ctx, unsigned int count, const void *src)
{
    if (g_sdram_init_a618[0] != 0u) {
        Dyn_Deallocate((void *)(g_sdram_init_a618[0]));
        g_sdram_init_a618[0] = 0u;
    }
    g_sdram_init_a618[1] = 0u;
    if (count != 0u) {
        unsigned int bytes = count << 3;
        Dyn_Allocate(
            ctx[5], &g_sdram_init_a618[0], bytes, 0u);
        if (g_sdram_init_a618[0] != 0u) {
            g_sdram_init_a618[1] = count;
            memcpy_thunk((void *)g_sdram_init_a618[0], src, bytes);
        }
    }
}

