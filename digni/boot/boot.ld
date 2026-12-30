ENTRY(_start)
SECTIONS {
	. = 0x10348000;
	.text : { *(.text._start) *(.text*) *(.rodata*) }
	.bad : { *(.data*) *(.bss*) *(COMMON) }
	ASSERT(SIZEOF(.bad) == 0, "no globals allowed")
	ASSERT(. <= 0x10349000, "too big")
	/DISCARD/ : { *(.comment) *(.ARM*) *(.note*) }
}
