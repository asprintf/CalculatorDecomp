/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* MMU tables: identity map, SDRAM pages, sections and remaps. */

#include "mmu.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "sdram.h"
#include "serial_flash_client.h"
#include "startup.h"

extern unsigned int g_mmu_l1_table[];
extern unsigned int g_sdram_size_mb;
extern unsigned int g_mmu_l2_tables[3][256];

/* Linker symbols: the ROM loads these addresses from its literal pool. */
extern unsigned char g_mmu_va_11e00000[];
extern unsigned char g_mmu_va_17f00000[];
extern unsigned char g_mmu_va_18000000[];
extern void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align);
extern unsigned int g_sysmem_pool;

unsigned int div_ceil_u32(unsigned int n, unsigned int d)
{
    unsigned int q = n / d;
    if (n % d != 0)
        q++;
    return q;
}

unsigned int div_ceil_64k(unsigned int n) { return div_ceil_u32(n, 0x10000u); }

unsigned int div_ceil_4k(unsigned int n) { return div_ceil_u32(n, 0x1000u); }

/* fill 4KB-page-count array slice at dst[pages*idx..] with val. */
void fill_64k_pages(unsigned int *dst, unsigned int idx, unsigned int val)
{
    unsigned int n = div_ceil_4k(0x10000u);
    unsigned int i;

    for (i = n * idx; n != 0; n--, i++)
        dst[i] = val;
}

/* SDRAM size in MB, at most 127, asked from the driver once. */
unsigned int sdram_size_mb_clamped(void)
{
    if (!g_sdram_size_mb) {
        unsigned int v = sdram_size_mb_cx2();
        g_sdram_size_mb = v;
        if (v > 127u)
            g_sdram_size_mb = 127u;
    }
    return g_sdram_size_mb;
}

/* address of the last MiB of SDRAM. */
unsigned int sdram_top_region_1(void)
{
    unsigned int n = div_ceil_64k(0x100000u);
    return (unsigned int)g_sdram_base + (sdram_size_mb_clamped() << 20) - (n << 16);
}

/* offset of the 64 KiB-aligned region below the last MiB of SDRAM. */
unsigned int sdram_top_region_2(void)
{
    unsigned int size = sdram_size_mb_clamped() << 20;

    size -= (div_ceil_64k(0xFE00u) + div_ceil_64k(0x100000u)) << 16;
    return size;
}

/* unmap all L1 MMU section entries with AP == 0. */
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

/* build L2 page tables and map SDRAM top/bottom sections in L1 MMU table. */
void mmu_init_sdram_tables(void)
{
    unsigned int end = (sdram_size_mb_clamped() << 20) + (unsigned int)g_sdram_base;
    unsigned int (*tbl)[256];
    unsigned int n, i, rem;
    unsigned int pa, pa2, idx, idx2;

    zero_u32_array(g_mmu_l2_tables[0], 256u);
    zero_u32_array(g_mmu_l2_tables[1], 256u);
    zero_u32_array(g_mmu_l2_tables[2], 256u);

    n = div_ceil_64k(0x100000u);
    pa = end - 0x10000u;
    rem = n;
    for (i = n, idx = n - 1u; rem != 0u && i != 0u; i--, idx--, rem--) {
        fill_64k_pages(g_mmu_l2_tables[1], idx, (pa & 0xFFFF0000u) | 0xFF1u);
        pa -= 0x10000u;
    }
    /* rem is already 0 here, so the ROM never runs this loop. */
    for (i = n, idx = n - 1u; rem != 0u && i != 0u; i--, idx--, rem--) {
        fill_64k_pages(g_mmu_l2_tables[0], idx, (pa & 0xFFFF0000u) | 0xFF1u);
        pa -= 0x10000u;
    }

    rem = div_ceil_64k(65024u);
    idx2 = idx - rem;
    pa2 = pa - (rem << 16);
    /* idx2 has no lower bound: the last pass writes the 16 words below table 0. */
    for (; i != 0u; i--) {
        fill_64k_pages(g_mmu_l2_tables[0], idx2--, (pa2 & 0xFFFF0000u) | 0xFFDu);
        pa2 -= 0x10000u;
    }
    tbl = g_mmu_l2_tables;
    for (idx = rem - 1u; rem != 0u; rem--, idx--) {
        fill_64k_pages(tbl[2], idx, (pa & 0xFFFF0000u) | 0xFFDu);
        pa -= 0x10000u;
    }

    mmu_set_l1_section((unsigned int)g_mmu_va_18000000, ((unsigned int)tbl[2] & 0xFFFFFC00u) | 0x11u);
    mmu_set_l1_section(end - 0x100000u, ((unsigned int)tbl[1] & 0xFFFFFC00u) | 0x11u);
    mmu_set_l1_section(end - 0x200000u, ((unsigned int)tbl[0] & 0xFFFFFC00u) | 0x11u);
    end -= 0x300000u;
    while (end >= (unsigned int)g_mmu_va_11e00000) {
        mmu_set_l1_section(end, (end & 0xFFF00000u) | 0xC1Eu);
        end -= 0x100000u;
    }
    mmu_unmap_ap0_sections();
    mmu_set_l1_section((unsigned int)g_mmu_va_17f00000, ((unsigned int)g_mmu_va_17f00000 & 0xFFF00000u) | 0x32u);
}

unsigned int mmu_get_l1_entry(unsigned int va)
{
    return g_mmu_l1_table[va >> 20];
}

/* zero n 32-bit words. */
void zero_u32_array(unsigned int *dst, unsigned int n)
{
    unsigned int i;

    for (i = 0; i < n; i++)
        dst[i] = 0;
}

int thunk_dmc_deallocate(void *p) { return DMC_Deallocate_Memory(p); }

/* allocate aligned count u32 words (no suspend) from pool g_sysmem_pool and zero them. */
void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align)
{
    void *p;

    if (DMS_Allocate_Aligned_Memory(&g_sysmem_pool, (unsigned int *)&p, count << 2, align, 0u) != 0)
        return 0;
    zero_u32_array(p, count);
    return p;
}

/* allocate a zeroed 4 KiB table, 4 KiB aligned. */
void *alloc_4k_table(void) { return Dyn_Alloc_Zero_Words(1024, 4096); }

/* allocate a zeroed 1 KiB table (ARMv5 coarse page table), 1 KiB aligned. */
void *alloc_1k_table(void) { return Dyn_Alloc_Zero_Words(256, 1024); }

/* replace MMU L1 section entry for va with clean/inv cache and TLB flush. */
unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry)
{
    unsigned int idx = va >> 20;
    unsigned int old = g_mmu_l1_table[idx];
    int saved;

    g_mmu_l1_table[idx] = entry;
    saved = (int)TCT_Control_Interrupts(-1);
    cache_clean_inv_drain_b();
    mmu_tlb_inv_mva(va);
    __asm__ volatile(
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t"
        ::: "memory"
    );
    TCT_Control_Interrupts((unsigned int)saved);
    return old;
}

/* put back the access rights that mmu_map_boot_rom returned (CX II only). */
void mmu_restore_boot_rom(unsigned int val)
{
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    unsigned int addr = *(unsigned int *)((unsigned char *)base + 0x38);
    if (is_model_cx2())
        mmu_set_l1_section((addr >> 20) << 20, val);
}

/* make the boot ROM section accessible so that its service calls can run, and return the old entry (CX II
   only). */
unsigned int mmu_map_boot_rom(void)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;
    unsigned int va = *(const unsigned int *)(base + 56u);

    if (!is_model_cx2())
        return 0;
    if (pmu_cmd_810_bit0_is_clear())
        sfc_cmd_xip_on();
    va &= ~0xFFFFFu;
    return mmu_set_l1_section(va, va | 0x812u);
}
