	.syntax unified
	.arm
	.section .text._start, "ax", %progbits
	.global _start
_start:
	push	{r0-r12, lr}
	bl	boot_main		@ returns unless the menu was started
	pop	{r0-r12, lr}
	ldr	pc, =0x1000a670		@ the firmware's own start
	.ltorg
