	.syntax unified
	.arm
	.section .text._start, "ax", %progbits
	.global _start
_start:					@ loaded at 0x70009000, linked for the top of on-chip RAM
	mrs	r0, cpsr
	orr	r0, r0, #0xc0		@ interrupts off, as in the X10i loader
	msr	cpsr_c, r0
	sub	r0, pc, #20		@ = address of _start
	ldr	r1, =_start
	ldr	r2, =_end
1:	ldr	r3, [r0], #4
	str	r3, [r1], #4
	cmp	r1, r2
	blo	1b
	ldr	sp, =0x7000ae7c
	ldr	pc, =stage1_main
	.ltorg
