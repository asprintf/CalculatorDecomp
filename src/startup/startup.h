#ifndef STARTUP_H
#define STARTUP_H

/* Functions written in assembly: cache and TLB maintenance, service calls, SRAM entry points. */

void sec_svc_call(unsigned int a, unsigned int b, unsigned int c);
void cache_clean_inv_drain_b(void);
void cp15_clean_inv_dcache_icache(void);
unsigned int cp15_get_ctrl(void);
void cp15_orr_ctrl(unsigned int bits);
unsigned int cp15_get_c15(void);
void cp15_orr_c15(unsigned int bits);
void mmu_tlb_inv_mva(unsigned int va);
void mmu_set_dacr(unsigned int dacr);
unsigned int mmu_get_l1_base(void);
void sram_deep_sleep(void);
void sram_set_clock(unsigned int a, unsigned int b);
int sram_set_clock_ddr_refresh(int a, int b);
void sram_idle_ddr_refresh(void);
void sram_idle(void);
void sram_loop_forever(void);

unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

extern unsigned char g_sdram_base[];

#endif /* STARTUP_H */
