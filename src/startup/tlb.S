/* BASE: 0x00011284 SIZE: 0x20 LOADER: 0x11242CEC */
/* ARM926EJ-S TLB invalidation and domain/TTB helpers. */

    .arm
    .syntax divided
    .section .text, "ax"

    .global mmu_tlb_inv_mva
    .global mmu_set_dacr
    .global mmu_get_l1_base

/* invalidate instruction and data TLB single entry by MVA. */
mmu_tlb_inv_mva:
    mcr     p15, 0, r0, c8, c5, 1
    mcr     p15, 0, r0, c8, c6, 1
    bx      lr

/* write CP15 Domain Access Control Register (DACR). */
mmu_set_dacr:
    mcr     p15, 0, r0, c3, c0, 0
    bx      lr

/* return L1 translation table base. */
mmu_get_l1_base:
    ldr     r0, [pc, #0]
    bx      lr

.L_l1_base:
    .word   g_mmu_l1_table
