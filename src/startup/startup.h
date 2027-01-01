#ifndef STARTUP_H
#define STARTUP_H

/* Functions written in assembly: cache and TLB maintenance, service calls, SRAM entry points. */

void sec_svc_call(unsigned int a, unsigned int b, unsigned int c);
void cache_clean_inv_drain_b(void);
void mmu_tlb_inv_mva(unsigned int va);
void sram_veneer_1fc40(void);
void sram_veneer_1fc48(unsigned int a, unsigned int b);
int sram_veneer_1fc50(int a, int b);
void sram_veneer_1fc58(void);
void sram_veneer_1fc60(void);
void sram_veneer_1fc68(void);

#endif /* STARTUP_H */
