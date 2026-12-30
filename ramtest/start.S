	.syntax unified
	.arm
	.section .text._start, "ax", %progbits
	.global _start
_start:
	sub	r0, pc, #8	@ our real address, reported to the PC
	ldr	sp, =0x7000aff0	@ top of on-chip RAM, clear of our image and the boot ROM data
	b	payload_main
