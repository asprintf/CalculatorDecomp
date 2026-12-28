/* BASE: 0x0000C680 SIZE: 0xB54 */
/* Clean-room reconstruction of low-level ARM RTOS port (IRQ lock, stack frames,
 * scheduler dispatch, context switch, HISR activation, and tick timer ISR). */

    .arm
    .syntax divided
    .section .text, "ax"

/* GAS 2.20 rewrites 1-reg stmdb/ldmia sp! to str/ldr; preserve ROM encoding. */
    .macro  push1 regnum
    .word   0xE92D0000 | (1 << \regnum)
    .endm
    .macro  pop1 regnum
    .word   0xE8BD0000 | (1 << \regnum)
    .endm


    .global rtos_set_fatal_cb
    .global rtos_set_idle_cb
    .global rtos_set_switch_cb
    .global TCT_Control_Interrupts
    .global TCT_Restore_Interrupts
    .global TCT_Build_Task_Stack
    .global TCT_Build_HISR_Stack
    .global TCT_Build_Signal_Frame
    .global TCT_Check_Stack
    .global TCT_Schedule
    .global TCT_Control_To_System
    .global TCT_Signal_Exit
    .global TCT_Current_Thread
    .global TCT_Set_Execute_Task
    .global TCT_Protect
    .global TCT_Unprotect
    .global TCT_Unprotect_Specific
    .global TCT_Set_Current_Protect
    .global TCT_Protect_Switch
    .global TCT_Schedule_Protected
    .global TCT_Interrupt_Context_Save
    .global TCT_Interrupt_Context_Restore
    .global TCT_Activate_HISR
    .global TCT_HISR_Shell
    .global TMT_Set_Clock
    .global TMT_Retrieve_Clock
    .global TMT_Read_Timer
    .global TMT_Enable_Timer
    .global TMT_Adjust_Timer
    .global TMT_Disable_Timer
    .global TMT_Retrieve_TS_Task
    .global rtos_set_tick_cb
    .global TMT_Timer_Interrupt

/* 0x0000C680 */
.L_fatal_cb:         .word 0xA402830C
rtos_set_fatal_cb:
    push1   1  /* r1 */
    ldr     r1, .L_fatal_cb
    str     r0, [r1]
    pop1    1  /* r1 */
    b       TCT_Control_To_System

/* 0x0000C698 */
.L_idle_cb:          .word 0xA4028310
rtos_set_idle_cb:
    push1   1  /* r1 */
    ldr     r1, .L_idle_cb
    str     r0, [r1]
    pop1    1  /* r1 */
    bx      lr

/* 0x0000C6B0 */
.L_switch_cb:        .word 0xA4028314
rtos_set_switch_cb:
    push1   1  /* r1 */
    ldr     r1, .L_switch_cb
    str     r0, [r1]
    pop1    1  /* r1 */
    bx      lr

/* 0x0000C6C8: scheduler state pointer pool. */
.L_sys_stack_lim:    .word 0xA4028308
.L_irq_level_mask:   .word 0xA402FC48
.L_task_shell_addr:  .word TCC_Task_Shell
.L_sig_shell_addr:   .word 0x0000AA48
.L_cur_thread:       .word 0xA402FB98
.L_exec_task:        .word 0xA402F748
.L_exec_hisr:        .word 0xA402FC50
.L_slice_remain:     .word 0xA402FD64
.L_slice_active:     .word 0xA402FCD8
.L_sys_sp:           .word 0xA402FC44
.L_int_count:        .word 0xA402FC64
.L_hisr_tails:       .word 0xA402F73C
.L_hisr_heads:       .word 0xA402F730
.L_hisr_shell_addr:  .word TCT_HISR_Shell

/* 0x0000C700 */
TCT_Control_Interrupts:
    mrs     r3, cpsr
    and     r1, r0, #0xC0
    bic     r2, r3, #0xC0
    orr     r2, r2, r1
    msr     cpsr_fsxc, r2
    ands    r0, r3, #0xC0
    mvnne   r0, #0
    moveq   r0, #0
    bx      lr

/* 0x0000C724 */
TCT_Restore_Interrupts:
    mrs     r2, cpsr
    orr     r1, r2, #0xC0
    msr     cpsr_fsxc, r1
    bic     r2, r2, #0xC0
    ldr     r1, .L_irq_level_mask
    ldr     r0, [r1]
    orr     r2, r2, r0
    msr     cpsr_fsxc, r2
    bx      lr

/* 0x0000C748 */
TCT_Build_Task_Stack:
    ldr     r2, [r0, #0x24]
    ldr     r1, [r0, #0x30]
    add     r3, r1, r2
    bic     r3, r3, #7
    sub     r3, r3, #8
    str     r3, [r0, #0x28]
    ldr     r2, .L_task_shell_addr
    bic     r2, r2, #1
    str     r2, [r3], #-4
    mov     r2, #0
    str     r2, [r3], #-4
    add     r2, r3, #8
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    ldr     r2, [r0, #0x24]
    str     r2, [r3], #-4
    mov     r2, #0
    str     r9, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    msr     cpsr_f, r2
    mrs     r2, cpsr
    bic     r2, r2, #0xC0
    ldr     r1, .L_task_shell_addr
    tst     r1, #1
    orrne   r2, r2, #0x20
    str     r2, [r3], #-4
    mov     r2, #1
    str     r2, [r3]
    str     r3, [r0, #0x2C]
    ldr     r1, [r0, #0x30]
    mov     r2, #0x48
    sub     r1, r1, r2
    str     r1, [r0, #0x34]
    bx      lr

/* 0x0000C7F4 */
TCT_Build_HISR_Stack:
    ldr     r2, [r0, #0x24]
    ldr     r1, [r0, #0x30]
    add     r3, r1, r2
    bic     r3, r3, #7
    sub     r3, r3, #8
    str     r3, [r0, #0x28]
    ldr     r2, .L_hisr_shell_ref
    str     r2, [r3], #-4
    add     r2, r3, #4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    ldr     r2, [r0, #0x24]
    str     r2, [r3], #-4
    mov     r2, #0
    str     r9, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    msr     cpsr_f, r2
    mrs     r1, cpsr
    bic     r1, r1, #0xC0
    str     r1, [r3], #-4
    str     r2, [r3]
    str     r3, [r0, #0x2C]
    mov     r2, #0x30
    ldr     r1, [r0, #0x30]
    sub     r1, r1, r2
    str     r1, [r0, #0x34]
    bx      lr

/* 0x0000C870 */
TCT_Build_Signal_Frame:
    ldr     r3, [r0, #0x2C]
    sub     r3, r3, #8
    ldr     r2, .L_sig_shell_addr
    bic     r2, r2, #1
    str     r2, [r3], #-4
    add     r2, r3, #4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    ldr     r2, [r0, #0x24]
    str     r2, [r3], #-4
    mov     r2, #0
    str     r9, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    str     r2, [r3], #-4
    msr     cpsr_f, r2
    mrs     r1, cpsr
    bic     r1, r1, #0xC0
    ldr     r2, .L_sig_shell_addr
    tst     r2, #1
    orrne   r1, r1, #0x20
    str     r1, [r3], #-4
    mov     r2, #0
    str     r2, [r3]
    str     r3, [r0, #0x2C]
    bx      lr

/* 0x0000C8E0 */
TCT_Check_Stack:
    ldr     r0, .L_cur_thread
    ldr     r0, [r0]
    cmp     r0, #0
    mov     r3, #0
    beq     3f
    ldr     r2, [r0, #0x24]
    cmp     sp, r2
    blt     1f
    ldr     r1, [r0, #0x28]
    cmp     sp, r1
    ble     2f
1:  mov     r0, #3
    bl      fatal_error_handler
2:  sub     r3, sp, r2
    cmp     r3, #0x48
    bge     4f
    mov     r0, #3
    bl      fatal_error_handler
4:  ldr     r2, [r0, #0x34]
    cmp     r3, r2
    strcc   r3, [r0, #0x34]
3:  mov     r0, r3
    bx      lr

/* 0x0000C93C: scheduler loop and context restore. */
TCT_Schedule:
    ldr     r1, .L_irq_level_mask
    ldr     r1, [r1]
    mrs     r0, cpsr
    bic     r0, r0, #0xC0
    orr     r0, r0, r1
    msr     cpsr_fsxc, r0
    ldr     r0, .L_fatal_cb
    ldr     r1, [r0]
    cmp     r1, #0
    beq     1f
    mov     r2, #0
    str     r2, [r0]
    blx     r1
1:  ldr     r2, .L_exec_task
    ldr     r3, .L_exec_hisr
    ldr     r0, [r2]
    cmp     r0, #0
    bne     2f
    ldr     r0, [r3]
    cmp     r0, #0
    bne     2f
    ldr     r0, .L_idle_cb
    ldr     r0, [r0]
    cmp     r0, #0
    blxne   r0
    b       1b
2:  mrs     r1, cpsr
    orr     r1, r1, #0xC0
    msr     cpsr_fsxc, r1
.L_sched_resume:
    push1   0  /* r0 */
    ldr     r0, .L_switch_cb
    ldr     r0, [r0]
    cmp     r0, #0
    blxne   r0
    pop1    0  /* r0 */
    ldr     r1, .L_cur_thread
    str     r0, [r1]
    ldr     r2, [r0, #0x1C]
    add     r2, r2, #1
    str     r2, [r0, #0x1C]
    ldr     r3, [r0, #0x20]
    cmp     r3, #0
    beq     3f
    ldr     r2, .L_slice_remain
    str     r3, [r2]
    ldr     r1, .L_slice_active
    mov     r2, #0
    str     r2, [r1]
3:  ldr     sp, [r0, #0x2C]
    ldr     r1, [sp], #4
    ldr     r0, [sp], #4
    cmp     r1, #1
    beq     4f
    msr     spsr_fsxc, r0
    ldmia   sp!, {r4-r12, pc}^
4:  msr     spsr_fsxc, r0
    ldmia   sp, {r0-r15}^

/* 0x0000CA20 */
TCT_Control_To_System:
    mrs     r0, cpsr
    orr     r1, r0, #0xC0
    msr     cpsr_fsxc, r1
    stmdb   sp!, {r4-r12, lr}
    tst     lr, #1
    orrne   r0, r0, #0x20
    str     r0, [sp, #-4]!
    mov     r2, #0
    str     r2, [sp, #-4]!
    ldr     r1, .L_cur_thread
    ldr     r0, [r1]
    str     r2, [r1]
    ldr     r3, .L_slice_active
    ldr     r1, [r3]
    cmp     r1, #0
    bne     1f
    ldr     r1, [r0, #0x40]
    str     r1, [r0, #0x20]
    mov     r2, #1
    str     r2, [r3]
1:  str     sp, [r0, #0x2C]
    ldr     r1, [r0, #0x38]
    mov     r2, #0
    str     r2, [r0, #0x38]
    str     r2, [r1]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       TCT_Schedule

/* 0x0000CA98 */
TCT_Signal_Exit:
    mrs     r3, cpsr
    orr     r3, r3, #0xC0
    msr     cpsr_fsxc, r3
    ldr     r1, .L_cur_thread
    ldr     r0, [r1]
    mov     r2, #0
    str     r2, [r1]
    ldr     r3, .L_slice_active
    ldr     r1, [r3]
    cmp     r1, #0
    bne     1f
    ldr     r1, [r0, #0x40]
    str     r1, [r0, #0x20]
    mov     r2, #1
    str     r2, [r3]
1:  ldr     r1, [r0, #0x3C]
    str     r1, [r0, #0x2C]
    ldr     r1, [r0, #0x38]
    mov     r2, #0
    str     r2, [r0, #0x38]
    str     r2, [r1]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       TCT_Schedule

/* 0x0000CB00 */
TCT_Current_Thread:
    ldr     r0, .L_cur_thread
    ldr     r0, [r0]
    bx      lr

/* 0x0000CB0C */
TCT_Set_Execute_Task:
    ldr     r1, .L_exec_hisr
    str     r0, [r1]
    bx      lr

/* 0x0000CB18 */
TCT_Protect:
    ldr     r1, .L_cur_thread
    ldr     r1, [r1]
    cmp     r1, #0
    beq     3f
    mrs     r2, cpsr
    push1   2  /* r2 */
1:  orr     r2, r2, #0xC0
    msr     cpsr_fsxc, r2
    ldr     r2, [r0]
    cmp     r2, #0
    beq     2f
    mov     r3, #1
    str     r3, [r0, #4]
    stmdb   sp!, {r0, r1, lr}
    mov     r0, r2
    bl      TCT_Schedule_Protected
    ldmia   sp!, {r0, r1, lr}
    mrs     r2, cpsr
    b       1b
2:  str     r1, [r0]
    mov     r3, #0
    str     r3, [r0, #4]
    str     r0, [r1, #0x38]
    pop1    2  /* r2 */
    msr     cpsr_fsxc, r2
3:  bx      lr

/* 0x0000CB80 */
TCT_Unprotect:
    ldr     r1, .L_cur_thread
    ldr     r1, [r1]
    cmp     r1, #0
    beq     3f
    mrs     r2, cpsr
    push1   2  /* r2 */
    orr     r2, r2, #0xC0
    msr     cpsr_fsxc, r2
    ldr     r0, [r1, #0x38]
    cmp     r0, #0
    beq     2f
    ldr     r2, [r0, #4]
    cmp     r2, #0
    beq     1f
    push1   14  /* lr */
    bl      TCT_Control_To_System
    pop1    14  /* lr */
    b       2f
1:  mov     r2, #0
    str     r2, [r0]
    str     r2, [r1, #0x38]
2:  pop1    1  /* r1 */
    msr     cpsr_fsxc, r1
3:  bx      lr

/* 0x0000CBE0 */
TCT_Unprotect_Specific:
    ldr     r1, .L_cur_thread
    ldr     r3, [r1]
    cmp     r3, #0
    beq     3f
    mrs     r3, cpsr
    orr     r2, r3, #0xC0
    msr     cpsr_fsxc, r2
    mov     r2, #0
    str     r2, [r0]
    ldr     r2, [r0, #4]
    cmp     r2, #0
    beq     2f
    stmdb   sp!, {r4-r12, lr}
    tst     lr, #1
    orrne   r3, r3, #0x20
    str     r3, [sp, #-4]!
    mov     r2, #0
    str     r2, [sp, #-4]!
    ldr     r1, .L_cur_thread
    ldr     r0, [r1]
    str     r2, [r1]
    ldr     r3, .L_slice_active
    ldr     r1, [r3]
    cmp     r1, #0
    bne     1f
    ldr     r1, [r0, #0x40]
    str     r1, [r0, #0x20]
    mov     r2, #1
    str     r2, [r3]
1:  str     sp, [r0, #0x2C]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       TCT_Schedule
2:  msr     cpsr_fsxc, r3
3:  bx      lr

/* 0x0000CC74 */
TCT_Set_Current_Protect:
    ldr     r1, .L_cur_thread
    ldr     r1, [r1]
    cmp     r1, #0
    strne   r0, [r1, #0x38]
    bx      lr

/* 0x0000CC88 */
TCT_Protect_Switch:
    mrs     r1, cpsr
    push1   1  /* r1 */
1:  orr     r1, r1, #0xC0
    msr     cpsr_fsxc, r1
    ldr     r1, [r0, #0x38]
    cmp     r1, #0
    beq     2f
    mov     r2, #1
    str     r2, [r1, #4]
    stmdb   sp!, {r0, lr}
    ldr     r0, [r1]
    bl      TCT_Schedule_Protected
    ldmia   sp!, {r0, lr}
    mrs     r1, cpsr
    b       1b
2:  pop1    1  /* r1 */
    msr     cpsr_fsxc, r1
    bx      lr

/* 0x0000CCD0 */
TCT_Schedule_Protected:
    stmdb   sp!, {r4-r12, lr}
    mrs     r1, cpsr
    tst     lr, #1
    orrne   r1, r1, #0x20
    str     r1, [sp, #-4]!
    mov     r2, #0
    str     r2, [sp, #-4]!
    ldr     r3, .L_cur_thread
    ldr     r1, [r3]
    str     r2, [r3]
    ldr     r3, .L_slice_active
    ldr     r2, [r3]
    cmp     r2, #0
    bne     1f
    ldr     r2, [r1, #0x40]
    str     r2, [r1, #0x20]
    mov     r2, #1
    str     r2, [r3]
1:  str     sp, [r1, #0x2C]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       .L_sched_resume

/* 0x0000CD30: save interrupted context on entry to an ISR. */
TCT_Interrupt_Context_Save:
    ldr     r1, .L_int_count
    ldr     r2, [r1]
    add     r2, r2, #1
    str     r2, [r1]
    cmp     r2, #1
    bne     1f
    b       2f
1:  mov     r1, sp
    mov     r2, lr
    mrs     r3, spsr
    add     sp, sp, #24
    mrs     r5, cpsr
    bic     r5, r5, #0x1F
    orr     r5, r5, #0x13
    msr     cpsr_fsxc, r5
    mov     r5, sp
    stmdb   r5!, {r4}
    stmdb   r5!, {r6-r14}
    mov     sp, r5
    ldmia   r1!, {r5-r10}
    stmdb   sp!, {r5-r10}
    push1   3  /* r3 */
    sub     sp, sp, #4
    bx      r2
2:  ldr     r1, .L_cur_thread
    ldr     r1, [r1]
    cmp     r1, #0
    beq     4f
    mov     r1, sp
    mov     r2, lr
    mrs     r3, spsr
    add     sp, sp, #24
    mrs     r5, cpsr
    bic     r5, r5, #0x1F
    orr     r5, r5, #0x13
    msr     cpsr_fsxc, r5
    mov     r5, sp
    stmdb   r5!, {r4}
    stmdb   r5!, {r6-r14}
    mov     sp, r5
    ldmia   r1!, {r5-r10}
    stmdb   sp!, {r5-r10}
    push1   3  /* r3 */
    mov     r1, #1
    push1   1  /* r1 */
    ldr     r1, .L_cur_thread
    ldr     r3, [r1]
    str     sp, [r3, #0x2C]
    ldr     r1, .L_sys_sp
    ldr     r4, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r4]
    ldr     r4, .L_slice_active
    ldr     r1, [r4]
    cmp     r1, #0
    bne     3f
    ldr     r5, .L_slice_remain
    ldr     r5, [r5]
    str     r5, [r3, #0x20]
    mov     r1, #1
    str     r1, [r4]
3:  bx      r2
4:  mov     r2, lr
    add     sp, sp, #24
    mrs     r1, cpsr
    bic     r1, r1, #0x1F
    orr     r1, r1, #0x13
    msr     cpsr_fsxc, r1
    bx      r2

/* 0x0000CE44: leave ISR, restoring nested frame or entering scheduler. */
TCT_Interrupt_Context_Restore:
    ldr     r1, .L_int_count
    ldr     r2, [r1]
    sub     r2, r2, #1
    str     r2, [r1]
    cmp     r2, #0
    bne     1f
    b       2f
1:  add     sp, sp, #4
    ldr     r1, [sp], #4
    msr     spsr_fsxc, r1
    ldmia   sp, {r0-r15}^
2:  mov     r2, #0
    ldr     r1, .L_cur_thread
    str     r2, [r1]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       TCT_Schedule

/* 0x0000CE90: enqueue a high-level interrupt service routine (HISR). */
TCT_Activate_HISR:
    str     r4, [sp, #-4]!
    mrs     r4, cpsr
    orr     r1, r4, #0xC0
    msr     cpsr_fsxc, r1
    ldr     r1, [r0, #0x40]
    cmp     r1, #0
    beq     1f
    adds    r1, r1, #1
    mvneq   r1, #0
    str     r1, [r0, #0x40]
    b       4f
1:  mov     r1, #1
    str     r1, [r0, #0x40]
    ldr     r2, .L_hisr_tails
    ldrb    r1, [r0, #0x1A]
    mov     r1, r1, lsl #2
    ldr     r3, [r2, r1]
    cmp     r3, #0
    beq     2f
    str     r0, [r3, #0x3C]
    str     r0, [r2, r1]
    b       4f
2:  ldr     r3, .L_hisr_heads
    str     r0, [r2, r1]
    str     r0, [r3, r1]
    ldr     r1, [r3]
    cmp     r1, #0
    ldreq   r1, [r3, #4]
    cmpeq   r1, #0
    ldreq   r1, [r3, #8]
    ldr     r0, .L_exec_task
    str     r1, [r0]
4:  msr     cpsr_fsxc, r4
    mov     r0, #0
    ldr     r4, [sp], #4
    bx      lr

/* 0x0000CF20: HISR dispatch shell. */
TCT_HISR_Shell:
    ldr     r0, .L_cur_thread
    ldr     r5, [r0]
1:  ldr     r2, .L_irq_level_mask
    ldr     r3, [r2]
    mrs     r1, cpsr
    bic     r1, r1, #0xC0
    orr     r1, r1, r3
    msr     cpsr_fsxc, r1
    ldr     r4, [r5, #0x44]
    tst     r4, #1
    mov     lr, pc
    bx      r4
    mrs     r1, cpsr
    orr     r1, r1, #0xC0
    bic     r1, r1, #0x20
    msr     cpsr_fsxc, r1
    ldr     r0, [r5, #0x40]
    subs    r0, r0, #1
    str     r0, [r5, #0x40]
    bne     1b
    ldr     r1, .L_hisr_heads
    ldr     r2, .L_exec_task
    ldr     r4, .L_hisr_tails
    ldrb    r3, [r5, #0x1A]
    mov     r3, r3, lsl #2
    ldr     r6, [r4, r3]
    cmp     r6, r5
    bne     2f
    mov     ip, #0
    str     ip, [r1, r3]
    str     ip, [r4, r3]
    ldr     r4, [r1]
    cmp     r4, #0
    ldreq   r4, [r1, #4]
    cmpeq   r4, #0
    ldreq   r4, [r1, #8]
    b       3f
2:  ldr     r4, [r5, #0x3C]
    str     r4, [r1, r3]
3:  str     r4, [r2]
    ldr     lr, .L_hisr_shell_ref
    stmdb   sp!, {r4-r12, lr}
    mov     r2, #0
    msr     cpsr_f, r2
    mrs     r1, cpsr
    bic     r1, r1, #0xC0
    str     r1, [sp, #-4]!
    str     r2, [sp, #-4]!
    ldr     r1, .L_cur_thread
    str     r2, [r1]
    str     sp, [r5, #0x2C]
    ldr     r1, .L_sys_sp
    ldr     r2, .L_sys_stack_lim
    ldr     sp, [r1]
    ldr     sl, [r2]
    b       TCT_Schedule

/* 0x0000D000: timer state literal pool. */
.L_hisr_shell_ref:   .word TCT_HISR_Shell
.L_tick_clock:       .word 0xA402FD58
.L_timer_val:        .word 0xA402FCDC
.L_timer_state:      .word 0xA402FD68
.L_slice_state:      .word 0xA402FCD8
.L_slice_count:      .word 0xA402FD64
.L_cur_thread_2:     .word 0xA402FB98
.L_active_timer:     .word 0xA402FD54
.L_timer_hisr:       .word 0xA402FCF0
                     .word 0xA4028270

/* 0x0000D028 */
TMT_Set_Clock:
    ldr     r1, .L_tick_clock
    str     r0, [r1]
    bx      lr

/* 0x0000D034 */
TMT_Retrieve_Clock:
    ldr     r0, .L_tick_clock
    ldr     r0, [r0]
    bx      lr

/* 0x0000D040 */
TMT_Read_Timer:
    ldr     r0, .L_timer_val
    ldr     r0, [r0]
    bx      lr

/* 0x0000D04C */
TMT_Enable_Timer:
    ldr     r1, .L_timer_val
    str     r0, [r1]
    mov     r0, #0
    ldr     r1, .L_timer_state
    str     r0, [r1]
    bx      lr

/* 0x0000D064 */
TMT_Adjust_Timer:
    mrs     r3, cpsr
    orr     r2, r3, #0xC0
    msr     cpsr_fsxc, r2
    ldr     r1, .L_timer_val
    ldr     r2, [r1]
    cmp     r2, r0
    strcs   r0, [r1]
    msr     cpsr_fsxc, r3
    bx      lr

/* 0x0000D088 */
TMT_Disable_Timer:
    mov     r1, #1
    ldr     r0, .L_timer_state
    str     r1, [r0]
    bx      lr

/* 0x0000D098 */
TMT_Retrieve_TS_Task:
    ldr     r1, .L_active_timer
    ldr     r0, [r1]
    bx      lr

/* 0x0000D0A4 */
.L_tick_cb:          .word 0xA4028318
rtos_set_tick_cb:
    push1   1  /* r1 */
    ldr     r1, .L_tick_cb
    str     r0, [r1]
    pop1    1  /* r1 */
    bx      lr

/* 0x0000D0BC: system tick timer ISR (SP804 timer2 + VIC EOI). */
TMT_Timer_Interrupt:
    ldr     r0, .L_tick_clock
    ldr     r1, [r0]
    add     r1, r1, #1
    str     r1, [r0]
    stmdb   sp!, {r0-r3, ip, lr}
    ldr     r0, .L_tick_cb
    ldr     r0, [r0]
    cmp     r0, #0
    blxne   r0
    ldmia   sp!, {r0-r3, ip, lr}
    ldr     r1, .L_timer_state
    ldr     r0, [r1]
    cmp     r0, #0
    bne     2f
    ldr     r0, .L_timer_val
    ldr     r2, [r0]
    cmp     r2, #0
    beq     1f
    subs    r2, r2, #1
    str     r2, [r0]
    bne     2f
1:  mov     r3, #2
    str     r3, [r1]
2:  ldr     r0, .L_slice_state
    ldr     r2, [r0]
    cmp     r2, #0
    bne     4f
    ldr     r2, .L_slice_count
    ldr     r3, [r2]
    cmp     r3, #0
    beq     3f
    subs    r3, r3, #1
    str     r3, [r2]
    bne     4f
3:  mov     r3, #2
    str     r3, [r0]
    ldr     r2, .L_cur_thread_2
    ldr     r2, [r2]
    ldr     r3, .L_active_timer
    str     r2, [r3]
    mov     r3, #1
    str     r3, [r2, #0x20]
4:  ldr     r1, [r1]
    cmp     r1, #2
    ldrne   r0, [r0]
    cmpne   r0, #2
    bne     5f
    mov     r4, lr
    bl      TCT_Interrupt_Context_Save
    ldr     r0, .L_timer_hisr
    bl      TCT_Activate_HISR
    ldr     r3, .L_tick_tmr2
    mov     r0, #1
    str     r0, [r3, #0x0C]
    push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    b       TCT_Interrupt_Context_Restore
5:  ldr     r3, .L_tick_tmr2
    mov     r0, #1
    str     r0, [r3, #0x0C]
    push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    ldmia   sp!, {r0-r5}
    push1   14  /* lr */
    ldmia   sp!, {pc}^

.L_tick_tmr2:        .word 0x900D0000
