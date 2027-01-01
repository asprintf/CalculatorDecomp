/* BASE: 0x0000D1D4 SIZE: 0x10C */
/* Early SoC / GPIO MMIO initialization (addr, value) tables used by startup.S. */

    .section .rodata, "a"
    .align  2

    .global soc_init_tbl_d1e0
    .global soc_init_tbl_d2b0

    /* 0x0000D1D4: padding up to the 16-byte aligned table. */
    .space  12

soc_init_tbl_d1e0:
    .word   0x9000000C, 0x000000FF
    .word   0x9000004C, 0x000000FF
    .word   0x9000008C, 0x000000FF
    .word   0x900000CC, 0x000000FF
    .word   0x9000014C, 0x000000FF
    .word   0x9000001C, 0x00000000
    .word   0x9000005C, 0x00000000
    .word   0x9000009C, 0x00000000
    .word   0x900000DC, 0x00000000
    .word   0x9000015C, 0x00000000
    .word   0x90000020, 0x000000FF
    .word   0x90000060, 0x000000FF
    .word   0x900000A0, 0x000000FF
    .word   0x900000E0, 0x000000FF
    .word   0x90000160, 0x000000FF
    .word   0x90000024, 0x000000FF
    .word   0x90000064, 0x000000FF
    .word   0x900000A4, 0x000000FF
    .word   0x900000E4, 0x000000FF
    .word   0x90000164, 0x000000FF
    .word   0x90000004, 0x000000FF
    .word   0x90000044, 0x000000FF
    .word   0x90000084, 0x000000FF
    .word   0x900000C4, 0x000000FF
    .word   0x90000144, 0x000000FF
    .word   0x00000000, 0x00000000

soc_init_tbl_d2b0:
    .word   0x900A0004, 0x0000034F
    .word   0x900F0020, 0x00000100
    .word   0xC0000018, 0x00000000
    .word   0x900B0018, 0x08002A4D
    .word   0x00000000, 0x00000000

    /* 0x0000D2D8: code padding (two nops) up to the next 16-byte boundary. */
    mov     r0, r0
    mov     r0, r0
