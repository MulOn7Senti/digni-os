ENTRY(_start)
SECTIONS {
	. = 0x70009000;
	.text : { *(.text._start) *(.text*) *(.rodata*) . = ALIGN(4); LONG(0) LONG(0) } /* padding: ROM can mangle the last byte */
	.bad : { *(.data*) *(.bss*) *(COMMON) }
	ASSERT(SIZEOF(.bad) == 0, "no globals allowed")
	ASSERT(. <= 0x7000a000, "too big")
	/DISCARD/ : { *(.comment) *(.ARM*) *(.note*) }
}
