ENTRY(_start)
SECTIONS {
	. = 0x7000ae80;
	.text : { *(.text._start) *(.text*) *(.rodata*) . = ALIGN(4); _end = .; LONG(0) LONG(0) }
	.bad : { *(.data*) *(.bss*) *(COMMON) }
	ASSERT(SIZEOF(.bad) == 0, "no globals allowed")
	ASSERT(_end <= 0x7000b000, "stage 1 too big")
	/DISCARD/ : { *(.comment) *(.ARM*) *(.note*) }
}
