/* BASE: 0x11200080 SIZE: 0x520 */
/* Sleep, idle and clock change code. It runs from SRAM because the SDRAM may be in self-refresh. */

    .arm
    .syntax unified
    .section .text, "ax"

    .global pwr_deep_sleep
    .global pwr_suspend_resume
    .global pwr_loop_forever
    .global pwr_delay
    .global pwr_drain_wb
    .global pwr_idle
    .global pwr_idle_ddr_refresh
    .global pwr_set_clock_ddr_refresh
    .global pwr_ddr_self_refresh_enter
    .global pwr_ddr_self_refresh_exit
    .global pwr_lcd_standby_enter
    .global pwr_lcd_standby_exit
    .global pwr_irq_enable
    .global pwr_irq_disable
    .global pwr_set_clock

/* power off: caches and MMU off, then PMU sleep command 2. Only a reset follows. */
pwr_deep_sleep:
    mov     r0, #0
1:  mrc     p15, 0, pc, c7, c10, 3
    bne     1b
    mcr     p15, 0, r0, c7, c10, 4
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mrc     p15, 0, r5, c1, c0, 0
    bic     r1, r5, #0x1000
    bic     r1, r1, #0x0004
    bic     r1, r1, #0x0002
    bic     r1, r1, #0x0001
    mcr     p15, 0, r1, c1, c0, 0
    mcr     p15, 0, r0, c8, c7, 0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bl      pwr_ddr_self_refresh_enter
    bl      pwr_lcd_standby_enter
    bl      pwr_ddr_self_refresh_exit
    ldr     r0, .L_vic_base
    ldr     r2, [r0, #0x10]
    ldr     r3, .L_vic_wakeup_mask
    str     r3, [r0, #0x10]
    ldr     r3, .L_vic_wakeup_inv
    str     r3, [r0, #0x14]
    ldr     r3, .L_pmu_base
    ldr     r1, [r3, #0x04]
    bic     r1, r1, #0x10000
    str     r1, [r3, #0x04]
    ldr     r1, .L_pmu_sleep_cmd
    str     r1, [r3, #0x20]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    nop
    nop
    nop
    nop
2:  b       2b

/* suspend to RAM and resume on wake IRQ. */
pwr_suspend_resume:
    push    {r4-r7, lr}
    mov     r0, #0
1:  mrc     p15, 0, pc, c7, c10, 3
    bne     1b
    mcr     p15, 0, r0, c7, c10, 4
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mrc     p15, 0, r5, c1, c0, 0
    bic     r1, r5, #0x1000
    bic     r1, r1, #0x0004
    bic     r1, r1, #0x0002
    bic     r1, r1, #0x0001
    mcr     p15, 0, r1, c1, c0, 0
    mcr     p15, 0, r0, c8, c7, 0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bl      pwr_ddr_self_refresh_enter
    bl      pwr_lcd_standby_enter
    ldr     r0, .L_vic_base
    ldr     r3, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_inv
    str     r2, [r0, #0x14]
    ldr     r0, .L_pmu_base
    ldr     r1, .L_pmu_suspend_cmd
    str     r1, [r0, #0x20]
    mov     r0, #0
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    nop
    nop
    nop
    nop
    bl      pwr_ddr_self_refresh_exit
    mrc     p15, 0, r5, c1, c0, 0
    orr     r1, r5, #0x1000
    orr     r1, r1, #0x0004
    orr     r1, r1, #0x0002
    orr     r1, r1, #0x0001
    mcr     p15, 0, r1, c1, c0, 0
    ldr     r1, .L_pmu_base
    ldr     r2, [r1, #0x24]
    str     r2, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x14]
    str     r3, [r0, #0x10]
    bl      pwr_lcd_standby_exit
    pop     {r4-r7, pc}

/* not expected to return */
pwr_loop_forever:
    b       pwr_deep_sleep

pwr_delay:
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bx      lr

/* drain the write buffer. */
pwr_drain_wb:
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    bx      lr

/* wait for an interrupt. */
pwr_idle:
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    bx      lr

/* wait for an interrupt with the SDRAM in self-refresh. */
pwr_idle_ddr_refresh:
    push    {r4-r7, lr}
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    bl      pwr_ddr_self_refresh_enter
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    bl      pwr_ddr_self_refresh_exit
    pop     {r4-r7, pc}

/* write r1 to the PMU clock register with the SDRAM in self-refresh, then r0 and r2 to SDRAM
   registers 0x74 and 0x1C.
   Returns the old clock value. */
pwr_set_clock_ddr_refresh:
    push    {r4-r6, lr}
    mov     r6, r2
    mov     r2, r1
    mov     r4, r0
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    ldr     r1, .L_pmu_base
    ldr     r5, [r1, #0x30]
    str     r2, [r1, #0x30]
    ldr     r2, [r1, #0x24]
    str     r2, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r3, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_inv
    str     r2, [r0, #0x14]
    bl      pwr_ddr_self_refresh_enter
    ldr     r0, .L_pmu_sleep2_cmd
    str     r0, [r1, #0x20]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    ldr     r0, .L_sdram_base
    str     r4, [r0, #0x74]
    str     r6, [r0, #0x1C]
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bl      pwr_ddr_self_refresh_exit
    ldr     r1, .L_pmu_base
    ldr     r2, [r1, #0x24]
    str     r2, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x14]
    str     r3, [r0, #0x10]
    mov     r0, r5
    pop     {r4-r6, pc}

pwr_ddr_self_refresh_enter:
    ldr     r0, .L_sdram_base
    ldr     r2, .L_sdram_sr_enter
    str     r2, [r0, #0x04]
1:  ldr     r1, [r0, #0x04]
    ldr     r2, .L_sdram_sr_enter
    tst     r1, r2
    bne     1b
    bx      lr

pwr_ddr_self_refresh_exit:
    ldr     r0, .L_sdram_base
    ldr     r1, [r0, #0x04]
    ldr     r2, .L_sdram_sr_mask
    ands    r1, r1, r2
    ldr     r2, .L_sdram_sr_exit
    strne   r2, [r0, #0x04]
1:  ldr     r1, [r0, #0x04]
    ldr     r2, .L_sdram_sr_exit
    tst     r1, r2
    bne     1b
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bx      lr

pwr_lcd_standby_enter:
    ldr     r0, .L_vic_base
    ldr     r3, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_inv
    str     r2, [r0, #0x14]
    ldr     r1, .L_lcd_base
    ldr     r2, [r1, #0x08]
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x14
    str     r0, [r1, #0x08]
    ldr     r1, .L_pmu_base
    ldr     r0, [r1, #0x30]
    bic     r0, r0, #0xFF
    orr     r0, r0, #0x10
    str     r0, [r1, #0x30]
    ldr     r0, .L_pmu_lcd_off
    str     r0, [r1, #0x20]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    ldr     r1, .L_lcd_base
    str     r2, [r1, #0x08]
    ldr     r1, .L_pmu_base
    ldr     r0, [r1, #0x24]
    str     r0, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x14]
    str     r3, [r0, #0x10]
    bx      lr

pwr_lcd_standby_exit:
    ldr     r0, .L_vic_base
    ldr     r3, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_inv
    str     r2, [r0, #0x14]
    ldr     r1, .L_lcd_base
    ldr     r2, [r1, #0x08]
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x14
    str     r0, [r1, #0x08]
    ldr     r1, .L_pmu_base
    ldr     r0, [r1, #0x30]
    bic     r0, r0, #0xFF
    orr     r0, r0, #0x01
    str     r0, [r1, #0x30]
    ldr     r0, .L_pmu_lcd_on
    str     r0, [r1, #0x20]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    ldr     r1, .L_lcd_base
    str     r2, [r1, #0x08]
    ldr     r1, .L_pmu_base
    ldr     r0, [r1, #0x24]
    str     r0, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x14]
    str     r3, [r0, #0x10]
    bx      lr

pwr_irq_enable:
    mrs     r2, cpsr
    bic     r2, r2, #0xC0
    msr     cpsr_fsxc, r2
    bx      lr

pwr_irq_disable:
    mrs     r2, cpsr
    orr     r2, r2, #0xC0
    msr     cpsr_fsxc, r2
    bx      lr

/* write r0 to the PMU clock register, wait until it applies, then r1 and r2 to SDRAM registers 0x74
   and 0x1C. The SDRAM is in self-refresh meanwhile. */
pwr_set_clock:
    push    {r4-r5, lr}
    mov     ip, r1
    mov     r4, r2
    ldr     r1, .L_pmu_base
    str     r0, [r1, #0x30]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    bl      pwr_ddr_self_refresh_enter
    ldr     r0, .L_vic_base
    ldr     r3, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x10]
    ldr     r2, .L_vic_wakeup_inv
    str     r2, [r0, #0x14]
    ldr     r1, .L_pmu_base
    ldr     r0, .L_pmu_reconfig_cmd
    str     r0, [r1, #0x20]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    ldr     r1, .L_sdram_base
    str     ip, [r1, #0x74]
    str     r4, [r1, #0x1C]
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    bl      pwr_ddr_self_refresh_exit
    ldr     r1, .L_pmu_base
    ldr     r0, [r1, #0x24]
    str     r0, [r1, #0x24]
    ldr     r0, .L_vic_base
    ldr     r2, .L_vic_wakeup_mask
    str     r2, [r0, #0x14]
    str     r3, [r0, #0x10]
    pop     {r4-r5, pc}

.L_pmu_base:         .word 0x90140000
.L_vic_base:         .word 0xDC000000
.L_sdram_base:       .word 0x90120000
.L_lcd_base:         .word 0xC0000000
.L_bl_reg:           .word 0x90130014
.L_pmu_lcd_off:      .word 0x80000040
.L_pmu_lcd_on:       .word 0x80000040
.L_pmu_sleep_cmd:    .word 0x00000002
.L_pmu_suspend_cmd:  .word 0x80000008
.L_vic_wakeup_mask:  .word 0x00008000
.L_vic_wakeup_inv:   .word 0xFFFF7FFF
.L_pmu_sleep2_cmd:   .word 0x80000040
.L_pmu_reconfig_cmd: .word 0x10000100
.L_sdram_sr_mask:    .word 0x00000400
.L_sdram_sr_enter:   .word 0x00000004
.L_sdram_sr_exit:    .word 0x00000008
