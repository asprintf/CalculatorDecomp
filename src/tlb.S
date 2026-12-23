/* BASE: 0x00011284 SIZE: 0x20 */
/* ARM926EJ-S TLB invalidation and domain/TTB helpers. */

    .arm
    .syntax divided
    .section .text, "ax"

    .global mmu_tlb_inv_mva
    .global mmu_set_dacr
    .global mmu_get_l1_base

/* 0x00011284: invalidate instruction and data TLB single entry by MVA. */
mmu_tlb_inv_mva:
    mcr     p15, 0, r0, c8, c5, 1
    mcr     p15, 0, r0, c8, c6, 1
    bx      lr

/* 0x00011290: write CP15 Domain Access Control Register (DACR). */
mmu_set_dacr:
    mcr     p15, 0, r0, c3, c0, 0
    bx      lr

/* 0x00011298: return L1 translation table base (0xA4034000). */
mmu_get_l1_base:
    ldr     r0, [pc, #0]
    bx      lr

.L_l1_base:
    .word   0xA4034000
