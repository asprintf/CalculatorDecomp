/* BASE: 0x00000100 SIZE: 0x6D4 */
/* Early-boot SVC/MMIO gateway, SP804 timer/FTDMAC020 DMA/CP15 helpers, and 3DES/SHA-256/protected-reg dispatcher. */

    .arm
    .syntax unified
    .section .text, "ax"

    .global svc_dispatch_table
    .global svc_call_7
    .global svc_call_6
    .global svc_call_5
    .global svc_call_4
    .global svc_call_3
    .global svc_call_2
    .global svc_call_1
    .global svc_call_1_alt1
    .global svc_call_1_alt2
    .global svc_call_0
    .global svc_call_0_alt1
    .global svc_call_0_alt2
    .global boot_timer_read_u16
    .global boot_delay_ms
    .global dma_get_status
    .global dma_wait_and_disable
    .global dma_set_reg24
    .global sec_restore_state
    .global sec_save_and_dispatch
    .global sec_dispatch_reloc
    .global sec_dispatch_stub_neg1
    .global sec_svc_call
    .global sec_mmio_dispatch
    .global sec_check_read_range
    .global sec_check_write_deny
    .global sec_check_protected_regs
    .global sec_reg_commit_delayed
    .global sec_reg_preset_table

/* 0x00000100: dispatch address table for early-boot SVC wrappers */
svc_dispatch_table:
    .word   svc_call_0
    .word   svc_call_1
    .word   svc_call_2
    .word   svc_call_3
    .word   svc_call_4
    .word   svc_call_5
    .word   svc_call_6
    .word   svc_call_7
    .word   svc_call_1_alt2
    .word   svc_call_0_alt2
    .word   svc_call_1_alt1
    .word   svc_call_0_alt1

/* 0x00000130 */
svc_call_7:
    mov     r1, r0
    mov     r2, #0
    mov     r0, #7
    b       sec_svc_call

/* 0x00000140 */
svc_call_6:
    mov     r1, #0
    mov     r0, #6
    mov     r2, r1
    b       sec_svc_call

/* 0x00000150 */
svc_call_5:
    mov     r2, r1
    mov     r1, r0
    mov     r0, #5
    b       sec_svc_call

/* 0x00000160 */
svc_call_4:
    mov     r2, r1
    mov     r1, r0
    mov     r0, #4
    b       sec_svc_call

/* 0x00000170 */
svc_call_3:
    mov     r2, r1
    mov     r1, r0
    mov     r0, #3
    b       sec_svc_call

/* 0x00000180 */
svc_call_2:
    mov     r2, r1
    mov     r1, r0
    mov     r0, #2
    b       sec_svc_call

/* 0x00000190 */
svc_call_1:
    mov     r2, r1
    mov     r1, r0
    mov     r0, #1
    b       sec_svc_call

/* 0x000001A0 */
svc_call_1_alt1:
    mov     r0, r1
    mov     r1, r2
    b       svc_call_1

/* 0x000001AC */
svc_call_1_alt2:
    b       svc_call_1

/* 0x000001B0 */
svc_call_0:
    mov     r1, r0
    mov     r0, #0
    mov     r2, r0
    b       sec_svc_call

/* 0x000001C0 */
svc_call_0_alt1:
    mov     r0, r1
    b       svc_call_0

/* 0x000001C8 */
svc_call_0_alt2:
    b       svc_call_0

/* 0x000001CC: read inverted low 16 bits of SP804 timer value (0x900D0024) */
boot_timer_read_u16:
    ldr     r3, .L_timer_base
    ldr     r0, [r3, #0x24]
    mvn     r0, r0
    lsl     r0, r0, #16
    lsr     r0, r0, #16
    bx      lr
.L_timer_base:
    .word   0x900D0000

/* 0x000001E8: busy-wait delay using boot_timer_read_u16 */
boot_delay_ms:
    push    {r3, r4, r5, lr}
    mov     r4, r0
    bl      boot_timer_read_u16
    lsl     r4, r4, #21
    lsrs    r4, r4, #16
    mov     r5, r0
    popeq   {r3, r4, r5, pc}
.L_delay_loop:
    bl      boot_timer_read_u16
    rsb     r0, r5, r0
    lsl     r0, r0, #16
    cmp     r4, r0, lsr #16
    bhi     .L_delay_loop
    pop     {r3, r4, r5, pc}

/* 0x0000021C: read FTDMAC020 DMA controller status at 0xBC00001C */
dma_get_status:
    mov     r3, #0xBC000000
    ldr     r0, [r3, #0x1C]
    bx      lr

/* 0x00000228: wait for 0xBC00001C == 0, clear bit 0 of 0xBC000024, return old value */
dma_wait_and_disable:
    push    {r3, lr}
.L_dma_wait:
    bl      dma_get_status
    cmp     r0, #0
    bne     .L_dma_wait
    mov     r3, #0xBC000000
    ldr     r0, [r3, #0x24]
    ldr     r2, [r3, #0x24]
    bic     r2, r2, #1
    str     r2, [r3, #0x24]
    pop     {r3, pc}

/* 0x00000250: write FTDMAC020 DMA reg 0xBC000024 */
dma_set_reg24:
    mov     r3, #0xBC000000
    str     r0, [r3, #0x24]
    bx      lr

/* 0x0000025C: restore saved CP15/VIC/0xBC000024 state */
sec_restore_state:
    push    {r4, lr}
    subs    r4, r0, #0
    popeq   {r4, pc}
    ldr     r0, [r4, #12]
    bl      cp15_orr_c15
    ldr     r0, [r4, #8]
    bl      cp15_orr_ctrl
    ldr     r2, [r4, #4]
    mov     r3, #0xDC000000
    str     r2, [r3, #12]
    ldr     r2, [r4, #16]
    str     r2, [r3, #16]
    ldr     r0, [r4, #20]
    pop     {r4, lr}
    b       dma_set_reg24

/* 0x00000298: save VIC/CP15/0xBC000024 state, disable IRQs/caches, dispatch target */
sec_save_and_dispatch:
    push    {r4, r5, r6, r7, r8, lr}
    mov     r4, #0xDC000000
    ldr     ip, [r4, #12]
    sub     sp, sp, #24
    str     ip, [sp, #4]
    mov     r7, r3
    ldr     r3, [r4, #16]
    mov     r6, r1
    mov     r5, r2
    str     r3, [sp, #16]
    mov     r8, r0
    bl      cp15_get_ctrl
    ldr     r3, .L_ctrl_mask
    and     r3, r0, r3
    str     r3, [sp, #8]
    bl      cp15_get_c15
    and     r0, r0, #0x10000
    str     r0, [sp, #12]
    bl      cp15_clean_inv_dcache_icache
    bl      NU_SUPERVISOR_MODE
    mvn     r3, #0
    str     r3, [r4, #20]
    bl      dma_wait_and_disable
    cmp     r7, #0
    str     r0, [sp, #20]
    beq     .L_call_dispatch
    mov     r0, sp
    mov     r1, r8
    mov     r2, r6
    mov     r3, r5
    mov     lr, pc
    ldr     pc, [sp, #48]
    b       .L_save_done
.L_call_dispatch:
    mov     r0, sp
    mov     r1, r8
    mov     r2, r6
    mov     r3, r5
    bl      sec_mmio_dispatch
.L_save_done:
    add     sp, sp, #24
    pop     {r4, r5, r6, r7, r8, pc}
.L_ctrl_mask:
    .word   0x00001004

/* 0x0000033C: call sec_save_and_dispatch with relocated sec_mmio_dispatch */
sec_dispatch_reloc:
    push    {r0, r1, r2, lr}
    ldr     ip, .L_zero_base
    ldr     lr, .L_disp_off
    rsb     ip, ip, lr
    add     ip, r3, ip
    mov     r3, #1
    str     ip, [sp]
    bl      sec_save_and_dispatch
    pop     {r1, r2, r3, pc}
.L_zero_base:
    .word   0x00000000
.L_disp_off:
    .word   0x0000039C

/* 0x00000368: call sec_save_and_dispatch with return_neg1 */
sec_dispatch_stub_neg1:
    ldr     ip, .L_stub_838
    push    {r0, r1, r2, lr}
    mov     r3, #1
    str     ip, [sp]
    bl      sec_save_and_dispatch
    pop     {r1, r2, r3, pc}
.L_stub_838:
    .word   return_neg1

/* 0x00000384: wrapper calling sec_save_and_dispatch(a0, a1, a2, 0, NULL) */
sec_svc_call:
    mov     ip, #0
    push    {r0, r1, r2, lr}
    mov     r3, ip
    str     ip, [sp]
    bl      sec_save_and_dispatch
    pop     {r1, r2, r3, pc}

/* 0x0000039C: privileged MMIO/cache/3DES/SHA-256/protected-reg dispatcher */
sec_mmio_dispatch:
    push    {r4, r5, r6, r7, r8, r9, lr}
.L_clean_inv_wait:
    mrc     p15, 0, pc, c7, c14, 3
    bne     .L_clean_inv_wait
    mov     r6, r3
    mov     r5, r2
    mov     r4, r1
    mov     r3, r0
    add     lr, pc, #0x3D4
    mrc     p15, 0, r1, c1, c0, 0
    bic     r1, r1, #0x1000
    bic     r1, r1, #0x4
    mcr     p15, 0, r1, c1, c0, 0
    mrc     p15, 0, r1, c15, c0, 0
    orr     r1, r1, #0x10000
    mcr     p15, 0, r1, c15, c0, 0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mrc     p15, 0, r1, c15, c0, 0
    orr     r1, r1, #0x10000
    mcr     p15, 0, r1, c15, c0, 0
    mrs     r0, cpsr
    orr     r0, r0, #0xC0
    msr     cpsr_fsxc, r0
    mvn     r0, #0
    mov     r1, #0xDC000000
    str     r0, [r1, #12]
    str     r0, [r1, #0x10C]
    mrc     p15, 0, r1, c1, c0, 0
    bic     r1, r1, #0x1000
    bic     r1, r1, #0x4
    mcr     p15, 0, r1, c1, c0, 0
    and     r0, r0, #0
    mcr     p15, 0, r0, c7, c7, 0
    nop
    nop
    mrs     r0, cpsr
    orr     r0, r0, #0xC0
    msr     cpsr_fsxc, r0
    mrs     r0, cpsr
    and     r0, r0, #0x1F
    cmp     r0, #0x13
    movsne  pc, lr
    mov     r0, #0
    mov     r1, #0xBC000000
    str     r0, [r1, #0x24]
    cmp     r4, #10
    bge     .L_disp_exit
    add     r7, pc, #4
    ldr     r7, [r7, r4, lsl #2]
    add     pc, pc, r7
.L_disp_jt:
    .word   0x00000028
    .word   0x00000038
    .word   0x00000044
    .word   0x00000058
    .word   0x0000006C
    .word   0x00000100
    .word   0x0000016C
    .word   0x0000019C
    .word   0x00000218
    .word   0x000002D4
    .word   0x000002E8

/* case 0: read MMIO word */
    ldr     r0, [pc, #0x390]
    bl      sec_check_read_range
    ldr     r0, [r5]
    b       .L_disp_exit

/* case 1: write MMIO word */
    bl      sec_check_write_deny
    str     r6, [r5]
    b       .L_disp_exit

/* case 2: set bits */
    bl      sec_check_write_deny
    ldr     r7, [r5]
    orr     r7, r7, r6
    str     r7, [r5]
    b       .L_disp_exit

/* case 3: clear bits */
    bl      sec_check_protected_regs
    ldr     r7, [r5]
    bic     r7, r7, r6
    str     r7, [r5]
    b       .L_disp_exit

/* case 4: toggle bits */
    bl      sec_check_write_deny
    ldr     r7, [r5]
    eor     r7, r7, r6
    str     r7, [r5]
    b       .L_disp_exit

/* 0x00000500: check address in SHA-256 (0xCCxxxxxx) or 0x9011xxxx */
sec_check_read_range:
    mov     r1, #0xCC000000
    mov     r2, #0xFF000000
    and     r2, r2, r5
    cmp     r1, r2
    beq     .L_ok_500
    ldr     r1, [pc, #0x328]
    ldr     r2, [pc, #0x328]
    and     r2, r2, r5
    cmp     r1, r2
    bne     .L_disp_exit
.L_ok_500:
    bx      lr

/* 0x0000052C: deny write to SHA-256 write-allow (0xCC000008) and 0x90110B00..0x90110B10 */
sec_check_write_deny:
    mov     r1, #0xCC000000
    add     r2, r1, #8
    cmp     r5, r2
    beq     .L_disp_exit

/* 0x0000053C: deny write to protected reg block 0x90110B00..0x90110B10 */
sec_check_protected_regs:
    ldr     r1, [pc, #0x308]
    add     r2, r1, #0
    cmp     r5, r2
    beq     .L_disp_exit
    add     r2, r1, #4
    cmp     r5, r2
    beq     .L_disp_exit
    add     r2, r1, #8
    cmp     r5, r2
    beq     .L_disp_exit
    add     r2, r1, #12
    cmp     r5, r2
    beq     .L_disp_exit
    add     r2, r1, #16
    cmp     r5, r2
    beq     .L_disp_exit
    bx      lr

/* case 5: load 24-byte 3DES key slot from Boot1 mirror into 0xC8010008..0xC801001F */
    cmp     r5, #117
    movge   r5, #0
    cmp     r6, #0
    moveq   r6, #0
    movne   r6, #0x40000000
    ldr     r1, [pc, #0x2B4]
    cmp     r5, #32
    ldrlt   r4, .L_tbl_a0026000
    ldrge   r4, .L_tbl_a0027800
    subge   r5, r5, #32
    lsl     r5, r5, #1
    add     r7, r5, r5
    add     r7, r7, r5
    add     r4, r4, r7, lsl #2
    ldm     r4!, {r8, r9}
    bic     r9, r9, #0xFF000000
    orr     r9, r9, r6
    stmia   r1!, {r8, r9}
    ldm     r4!, {r8, r9}
    bic     r9, r9, #0xFF000000
    stmia   r1!, {r8, r9}
    ldm     r4!, {r8, r9}
    bic     r9, r9, #0xFF000000
    stmia   r1!, {r8, r9}
    b       .L_disp_exit
.L_tbl_a0026000:
    .word   0xA0026000
.L_tbl_a0027800:
    .word   0xA0027800

/* case 6: load slot 6 from sec_reg_preset_table */
    add     r1, pc, #0x1A8
    mov     r5, #6
    add     r1, r1, r5, lsl #3
    ldrd    r6, r7, [r1]
    ldr     r4, [pc, #0x248]
    ldr     r1, [pc, #0x24C]
    str     r1, [r4, #8]
    str     r1, [r4, #16]
    str     r6, [r4, #4]
    str     r7, [r4, #12]
    bl      sec_reg_commit_delayed
    b       .L_disp_exit

/* case 7: configure 0x90110B00 block by mode index */
    ldr     r4, [pc, #0x228]
    ldr     r1, [pc, #0x22C]
    str     r1, [r4, #8]
    str     r1, [r4, #16]
    cmp     r5, #5
    bge     .L_reg_clr
    add     r7, pc, #4
    ldr     r7, [r7, r5, lsl #2]
    add     pc, pc, r7
    .word   0x00000030
    .word   0x00000030
    .word   0x00000020
    .word   0x00000010
    .word   0x0000001C
    mov     r1, #12
    str     r1, [r4]
    b       .L_disp_exit
    b       .L_reg_commit
    ldr     r1, [r4, #12]
    bic     r1, r1, #0x80000000
    str     r1, [r4, #12]
    b       .L_reg_commit
.L_reg_clr:
    mov     r1, #0
    str     r1, [r4, #4]
    str     r1, [r4, #12]
    ldr     r1, [r4]
    bic     r1, r1, #0x80000000
    str     r1, [r4]
    b       .L_reg_commit
.L_reg_commit:
    bl      sec_reg_commit_delayed
    b       .L_disp_exit

/* case 8: apply preset from sec_reg_preset_table and optionally reset */
    cmp     r5, #7
    movge   r5, #0
    ldr     r4, [pc, #0x1A4]
    add     r1, pc, #0xF0
    add     r1, r1, r5, lsl #3
    ldrd    r6, r7, [r1]
    ldr     r1, [r4, #12]
    cmp     r1, r6
    bne     .L_preset_apply
    ldr     r1, [r4, #4]
    cmp     r1, r7
    bne     .L_preset_apply
    ldr     r1, [r4, #8]
    cmn     r1, #0x800
    bne     .L_preset_apply
    ldr     r1, [r4, #16]
    cmn     r1, #0x800
    bne     .L_preset_apply
    b       .L_disp_exit
.L_preset_apply:
    ldr     r1, [pc, #0x168]
    str     r1, [r4, #8]
    str     r1, [r4, #16]
    str     r6, [r4, #12]
    str     r7, [r4, #4]
    bl      sec_reg_commit_delayed
    cmp     r5, #0
    ldreq   r1, [r4]
    biceq   r1, r1, #0x80000000
    streq   r1, [r4]
    beq     .L_disp_exit
    mov     r0, r3
    bl      sec_restore_state
    mrc     p15, 0, r0, c1, c0, 0
    bic     r0, r0, #1
    mcr     p15, 0, r0, c1, c0, 0
    mov     r0, #0
    blx     r0

/* 0x0000072C: commit 0x90110B00 change with two 5-unit delays */
sec_reg_commit_delayed:
    push    {r0, r1, r2, r3, r4, lr}
    mov     r0, #5
    bl      boot_delay_ms
    ldr     r1, [pc, #0x118]
    str     r1, [r4]
    mov     r0, #5
    bl      boot_delay_ms
    ldr     r1, [pc, #0x10C]
    str     r1, [r4]
    pop     {r0, r1, r2, r3, r4, pc}

/* case 9: set bit 10 of SHA-256 write-allow reg (0xCC000008) */
    mov     r6, #0xCC000000
    ldr     r7, [r6, #8]
    orr     r7, r7, #0x400
    str     r7, [r6, #8]
    b       .L_disp_exit

/* case 10: no-op */
    b       .L_disp_exit

/* 0x0000076C: trampoline epilogue */
.L_disp_exit:
    add     r1, pc, #0x60
    ldr     r4, [r1]
    push    {r4}
    blx     sp
    pop     {r4}
    push    {r0, r1, r2, r3}
    mov     r0, r3
    bl      sec_restore_state
    pop     {r0, r1, r2, r3}
    b       .L_disp_ret
    mvn     r0, #0
.L_disp_ret:
    pop     {r4, r5, r6, r7, r8, r9, pc}

/* 0x0000079C: 0x90110B00 preset table (pairs of u32) */
sec_reg_preset_table:
    .word   0x00000000, 0x00000000
    .word   0x00000000, 0x00000000
    .word   0x80000000, 0x00808000
    .word   0x80808000, 0x00808000
    .word   0x80800000, 0x00808000
    .word   0x80808000, 0x00000000
    .word   0x80880800, 0x08808800
