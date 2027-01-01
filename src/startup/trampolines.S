/* BASE: 0x0001FC40 SIZE: 0x30 */
/* Jumps to the sleep and clock code that pmu_install_sleep_code copies to SRAM (src/platform/sleep.S). */

    .arm
    .syntax unified
    .section .text, "ax"

    .global sram_deep_sleep
    .global sram_set_clock
    .global sram_set_clock_ddr_refresh
    .global sram_idle_ddr_refresh
    .global sram_idle
    .global sram_loop_forever

sram_deep_sleep:
    ldr     pc, [pc, #-4]
    .word   0xA4028BDC

sram_set_clock:
    ldr     pc, [pc, #-4]
    .word   0xA4028FCC

sram_set_clock_ddr_refresh:
    ldr     pc, [pc, #-4]
    .word   0xA4028DEC

sram_idle_ddr_refresh:
    ldr     pc, [pc, #-4]
    .word   0xA4028DCC

sram_idle:
    ldr     pc, [pc, #-4]
    .word   0xA4028DC0

sram_loop_forever:
    ldr     pc, [pc, #-4]
    .word   0xA4028D90
