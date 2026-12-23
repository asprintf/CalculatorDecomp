/* BASE: 0x0001FC40 SIZE: 0x30 */
/* Indirect SRAM veneer stubs at the end of BootROM .text. */

    .arm
    .syntax unified
    .section .text, "ax"

    .global sram_veneer_1fc40
    .global sram_veneer_1fc48
    .global sram_veneer_1fc50
    .global sram_veneer_1fc58
    .global sram_veneer_1fc60
    .global sram_veneer_1fc68

sram_veneer_1fc40:
    ldr     pc, [pc, #-4]
    .word   0xA4028BDC

sram_veneer_1fc48:
    ldr     pc, [pc, #-4]
    .word   0xA4028FCC

sram_veneer_1fc50:
    ldr     pc, [pc, #-4]
    .word   0xA4028DEC

sram_veneer_1fc58:
    ldr     pc, [pc, #-4]
    .word   0xA4028DCC

sram_veneer_1fc60:
    ldr     pc, [pc, #-4]
    .word   0xA4028DC0

sram_veneer_1fc68:
    ldr     pc, [pc, #-4]
    .word   0xA4028D90
