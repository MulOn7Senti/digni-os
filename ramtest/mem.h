// PSRAM (4 MB, inside the chip) test and read-only power-chip snapshots.
// Writes only to RAM at 0..0x3fffff, and only after checking that flash is NOT mapped there.
static uint32_t mem_on(void) {
	hw_enable_psram();                      // MAXVI X10i sequence, same SoC
	return (hw_r32(0xa0510000) & 3) == 3 && hw_r32(0x10000000) == 0x425f4653;   // 1 = flash ("SF_B") moved away, RAM at 0
}
static void mem_test(unsigned pass, uint32_t *r) {   // r: errors, first bad address, value read there
	volatile uint32_t *p = (volatile uint32_t*)0; uint32_t i, flip = pass & 1 ? 0xffffffff : 0, v;
	r[0] = r[1] = r[2] = 0;
	__asm__("" : "+r"(p));                  // address 0 is valid here, hide it from the optimiser
	for (i = 0; i < 0x100000; i++) p[i] = (i * 0x9e3779b1u) ^ flip;
	for (i = 0; i < 0x100000; i++) if ((v = p[i]) != ((i * 0x9e3779b1u) ^ flip) && !r[0]++) { r[1] = i * 4; r[2] = v; }
}
static const uint32_t pmu_block[7] = { 0xa0700a00, 0xa0700a40, 0xa0700a80, 0xa0700f00, 0xa0700f40, 0xa0700f80, 0xa0700fc0 };
