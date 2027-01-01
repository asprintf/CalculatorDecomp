#ifndef MMU_H
#define MMU_H

/* MMU tables: identity map, SDRAM pages, sections and remaps. */

extern unsigned char g_mmu_va_18000000[];

unsigned int div_ceil_64k(unsigned int n);
unsigned int div_ceil_4k(unsigned int n);
void fill_64k_pages(unsigned int *dst, unsigned int idx, unsigned int val);
unsigned int sdram_size_mb_clamped(void);
void mmu_unmap_ap0_sections(void);
void mmu_init_sdram_tables(void);
unsigned int mmu_get_l1_entry(unsigned int va);
void zero_u32_array(unsigned int *dst, unsigned int n);
unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry);
void mmu_restore_boot_rom(unsigned int val);
unsigned int mmu_map_boot_rom(void);
unsigned int div_ceil_u32(unsigned int n, unsigned int d);
unsigned int sdram_top_region_1(void);
unsigned int sdram_top_region_2(void);
int thunk_dmc_deallocate(void *p);
void *Dyn_Alloc_Zero_Words(unsigned int count, unsigned int align);
void *alloc_4k_table(void);
void *alloc_1k_table(void);

#endif /* MMU_H */
