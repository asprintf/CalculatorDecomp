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

extern unsigned int g_mmu_l1_table[];

/* 0x00012DDC: remap CX II MMU region from model-specific SRAM+0x38. */
void mmu_remap_12ddc(unsigned int val)
{
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    unsigned int addr = *(unsigned int *)((unsigned char *)base + 0x38);
    if (is_model_cx2())
        mmu_set_l1_section((addr >> 20) << 20, val);
}


/* 0x00011060: unmap all L1 MMU section entries with AP == 0. */
void mmu_unmap_ap0_sections(void)
{
    unsigned int i;

    for (i = 0; i < 4096u; i++) {
        unsigned int va = i << 20;
        unsigned int entry = mmu_get_l1_entry(va);
        if ((entry & 3u) == 2u && ((entry >> 10) & 3u) == 0u)
            mmu_set_l1_section(va, 0u);
    }
}


unsigned int mmu_get_l1_entry(unsigned int va)
{
    return g_mmu_l1_table[va >> 20];
}


/* 0x00012E24: CX II remap saved section VA to cacheable/bufferable L1 entry. */
unsigned int cx2_mmu_remap_cached(void)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;
    unsigned int va = *(const unsigned int *)(base + 56u);

    if (!is_model_cx2())
        return 0;
    if (drv15_is_zero_407())
        drv16_cmd_3ed();
    va &= ~0xFFFFFu;
    return mmu_set_l1_section(va, va | 0x812u);
}


/* 0x00010F98: fill 4KB-page-count array slice at dst[pages*idx..] with val. */
void fill_64k_pages(unsigned int *dst, unsigned int idx, unsigned int val)
{
    unsigned int pages = div_ceil_4k(0x10000u);
    unsigned int *p = dst + pages * idx;
    while (pages != 0) {
        p++;
        p[-1] = val;
        pages--;
    }
}

