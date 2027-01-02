/* BASE: 0x00000000 SIZE: 0x100 LOADER: 0x11200000 0x80 */
/* TI-Nspire CX II BootROM: ARM exception vector table and IRQ entry stub. */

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


    .global vector_table
    .global irq_entry
    .global irq_default_handler

vector_table:
    ldr     pc, [pc, #0x18]         /* 0x00: Reset */
    ldr     pc, [pc, #0x18]         /* 0x04: Undefined Instruction */
    ldr     pc, [pc, #0x18]         /* 0x08: Software Interrupt (SWI) */
    ldr     pc, [pc, #0x18]         /* 0x0C: Prefetch Abort */
    ldr     pc, [pc, #0x18]         /* 0x10: Data Abort */
    ldr     pc, [pc, #0x18]         /* 0x14: Reserved */
    ldr     pc, [pc, #0x18]         /* 0x18: IRQ */
    ldr     pc, [pc, #0x18]         /* 0x1C: FIQ */

    .word   reset_entry             /* 0x20 */
    .word   undef_entry             /* 0x24 */
    .word   swi_entry               /* 0x28 */
    .word   pabt_entry              /* 0x2C */
    .word   dabt_entry              /* 0x30 */
    .word   reserved_entry          /* 0x34 */
    .ifdef BOOTLOADER
    .word   irq_entry - vector_table    /* 0x38: the SRAM copy at address 0 */
    .else
    .word   irq_entry               /* 0x38 */
    .endif
    .word   fiq_entry               /* 0x3C */

/* IRQ entry — save r0-r5 and dispatch through PL190 VIC vector. */
irq_entry:
    stmdb   sp!, {r0-r5}
    mov     r0, #0xDC000000         /* PL190 VIC base */
    ldr     pc, [r0, #0x30]         /* VICVectAddr */

/* default IRQ handler — ack PMU wakeup/status and VIC EOI. */
irq_default_handler:
    ldr     r0, .L_pmu_base
    ldr     r1, [r0, #0x24]
    str     r1, [r0, #0x24]
    push1   0  /* r0 */
    mov     r0, #0xDC000000         /* PL190 VIC base */
    str     r0, [r0, #0x30]         /* VICVectAddr EOI */
    pop1    0  /* r0 */
    ldmia   sp!, {r0-r5}
    push1   14  /* lr */
    ldmia   sp!, {pc}^

.L_pmu_base:
    .word   0x90140000              /* Aladdin PMU base */

    .ifdef BOOTLOADER                       /* the sleep code follows */
    .space  0x80 - (. - vector_table), 0
    .else
    .space  0x100 - (. - vector_table), 0
    .endif
