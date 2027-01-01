/* BASE: 0x000156FC SIZE: 0xD4 */
/* Hand-written ARM word/block copy routine (0x000156FC..0x000157CF). */

    .arm
    .syntax divided
    .section .text, "ax"

    .global memcpy_words
    .type   memcpy_words, %function

memcpy_words:
    stmfd   sp!, {r0, r4, lr}
    eor     r3, r1, r0
    ands    r3, r3, #3
    bne     .L_bytes
    ands    r4, r0, #3
    beq     .L_aligned
    cmp     r2, #5
    blt     .L_bytes
    mov     r3, #4
    sub     r3, r3, r4
    sub     r2, r2, r3
.L_align_loop:
    ldrb    ip, [r1], #1
    strb    ip, [r0], #1
    subs    r3, r3, #1
    bne     .L_align_loop
.L_aligned:
    cmp     r2, #4
    blt     .L_bytes
    cmp     r2, #8
    blt     .L_copy_4
    cmp     r2, #16
    blt     .L_copy_8
    cmp     r2, #32
    blt     .L_copy_16
.L_loop_32:
    ldmia   r1!, {r3, r4, ip, lr}
    stmia   r0!, {r3, r4, ip, lr}
    ldmia   r1!, {r3, r4, ip, lr}
    stmia   r0!, {r3, r4, ip, lr}
    sub     r2, r2, #32
    cmp     r2, #32
    bge     .L_loop_32
    cmp     r2, #16
    blt     .L_check_8
.L_copy_16:
    ldmia   r1!, {r3, r4, ip, lr}
    stmia   r0!, {r3, r4, ip, lr}
    sub     r2, r2, #16
.L_check_8:
    cmp     r2, #8
    blt     .L_check_4
.L_copy_8:
    ldmia   r1!, {r3, lr}
    stmia   r0!, {r3, lr}
    sub     r2, r2, #8
.L_check_4:
    cmp     r2, #4
    blt     .L_bytes
.L_copy_4:
    ldr     ip, [r1], #4
    str     ip, [r0], #4
    sub     r2, r2, #4
.L_bytes:
    cmp     r2, #0
    beq     .L_done
.L_byte_loop:
    ldrb    r3, [r1], #1
    strb    r3, [r0], #1
    subs    r2, r2, #1
    bne     .L_byte_loop
.L_done:
    ldmfd   sp!, {r0, r4, lr}
    bx      lr
    .size   memcpy_words, . - memcpy_words
