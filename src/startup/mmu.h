#ifndef MMU_H
#define MMU_H

/* MMU tables: identity map, SDRAM pages, sections and remaps. */

unsigned int div_ceil_64k(unsigned int n);
unsigned int div_ceil_4k(unsigned int n);
void fill_64k_pages(unsigned int *dst, unsigned int idx, unsigned int val);
unsigned int get_cached_clamp127(void);
void mmu_unmap_ap0_sections(void);
void mmu_init_sdram_tables(void);
unsigned int mmu_get_l1_entry(unsigned int va);
void zero_u32_array(unsigned int *dst, unsigned int n);
unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry);
void mmu_remap(unsigned int val);
unsigned int cx2_mmu_remap_cached(void);

#endif /* MMU_H */
