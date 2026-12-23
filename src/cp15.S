/* BASE: 0x000007D4 SIZE: 0x6C */
/* Low-level ARM926EJ-S CP15 cache, control, and CPSR helper routines. */

    .arm
    .syntax unified
    .section .text, "ax"

    .global cp15_nop_7d4
    .global cp15_clean_inv_dcache_icache
    .global cp15_get_ctrl
    .global cp15_orr_ctrl
    .global cp15_get_c15
    .global cp15_orr_c15
    .global NU_SUPERVISOR_MODE
    .global stub_neg1_838

/* 0x000007D4 */
cp15_nop_7d4:
    bx      lr

/* 0x000007D8: test-clean-invalidate D-cache, drain write buffer, inv I-cache. */
cp15_clean_inv_dcache_icache:
1:  mrc     p15, 0, pc, c7, c14, 3
    bne     1b
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0
    bx      lr

/* 0x000007F4 */
cp15_get_ctrl:
    mrc     p15, 0, r0, c1, c0, 0
    bx      lr

/* 0x000007FC */
cp15_orr_ctrl:
    mrc     p15, 0, r1, c1, c0, 0
    orr     r1, r1, r0
    mcr     p15, 0, r1, c1, c0, 0
    bx      lr

/* 0x0000080C */
cp15_get_c15:
    mrc     p15, 0, r0, c15, c0, 0
    bx      lr

/* 0x00000814 */
cp15_orr_c15:
    mrc     p15, 0, r1, c15, c0, 0
    orr     r1, r1, r0
    mcr     p15, 0, r1, c15, c0, 0
    bx      lr

/* 0x00000824: switch CPSR to Supervisor mode (0x13). */
NU_SUPERVISOR_MODE:
    mrs     r0, cpsr
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_fc, r0
    bx      lr

/* 0x00000838 */
stub_neg1_838:
    mvn     r0, #0
    bx      lr
