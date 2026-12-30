// Rehearsal: start the start-up check stored in flash at 0x10348000, exactly as the firmware's reset pointer would.
// Reads flash only. Jumps only while CAMERA is held, so the "carry on to the normal firmware" path is never taken.
#include "../vendor/maxvi-x10i-elf-loader/tools/stage2/hw_init.h"
#define CAMERA() ((hw_r16(0xa00d0014) & 0xffff) == 0xffdf)
static uint32_t boottest_prepare(uint32_t *r) {
	uint32_t i, n, sum = 0;
	hw_set_plls(); hw_enable_psram();                       // puts flash at 0x10000000, as at a real start
	r[0] = hw_r32(0x10348000); r[1] = hw_r32(0x10349000); r[2] = n = hw_r32(0x10349004);
	if (r[0] != 0xe92d5fff || r[1] != 0x4d474944 || n > 0x4500 || n & 3) return 0;
	for (i = 0; i < n; i += 4) sum = (sum << 1 | sum >> 31) ^ hw_r32(0x1034900c + i);
	hw_w32(0xa0020c10, 0x11111100); hw_w32(0xa0020c20, 0x11111111);
	return sum == hw_r32(0x10349008);
}
static uint32_t boottest_wait(void) {                       // 1 = held steadily, 0 = not yet
	uint32_t i; for (i = 0; i < 400000; i++) if (!CAMERA()) return 0;
	return 1;
}
