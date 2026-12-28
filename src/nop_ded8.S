/* BASE: 0x0000DED8 SIZE: 0x4 */
/* Release-stripped variadic log/assert stub (single `bx lr` in ROM).
 * GCC 4.4.1 unconditionally spills AAPCS vararg registers for `...` in C,
 * so this lives in assembly to match the exact 4-byte ROM stub. */
	.arm
	.syntax divided
	.section .text, "ax"

	.global nop_ded8
	.type   nop_ded8, %function
nop_ded8:
	bx	lr
