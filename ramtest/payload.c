// Digni Flip RAM test. Runs at 0x70009000 in on-chip RAM. Default build only READS hardware;
// -DSCREEN drives the main screen (screen.h). -DLIGHT also writes the three backlight registers. Common to both:
// and talks through the boot ROM's own USB routines. Touches no flash,
// power, display or GPIO registers. Ends in an idle loop: pull the battery.
// Boot ROM table lookup follows ilyakurdyukov/mediatek_flash payload/entry.c.
#include <stdint.h>
typedef struct {
	int unknown[4];
	int (*recv8)(void);  int (*send8)(int, int);
	int (*recv16)(void); int (*send16)(int, int);
	int (*recv32)(void); int (*send32)(int, int);
	int (*recv_buf)(void*, int, int); int (*send_buf)(void*, int, int);
} usbio_t;                                  // 48 bytes, timer table before it is 48

static usbio_t *find_usbio(void) {
	const volatile uint32_t *p = (const uint32_t*)0xfff00000;
	const volatile uint32_t *end = p + 0x10000 / 4 - 1;
	for (; p < end; p++) {
		uint32_t a = p[0], b = p[1];
		if (a >> 16 == 0xfff0 && b - a == 48 && (uint32_t)p - b == 48) return (usbio_t*)b;
	}
	return 0;
}

#ifdef HEALTH
#include "health.h"
#elif defined(SENSE)
#include "sense.h"
#elif defined(OUTER)
#include "outer.h"
#elif defined(BOOTTEST)
#include "boottest.h"
#elif defined(KEYS)
#include "keys.h"
#ifdef MEM
#include "mem.h"
#endif
#elif defined(SCREEN)
#include "screen.h"
#endif

void payload_main(uint32_t pc) {
	usbio_t *io = find_usbio();
	uint32_t i, cpsr;
	if (!io) for (;;);
	__asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
	io->send32(0x4449474e, 1);              // "DIGN"
	for (i = 0; i < 4; i++)
		io->send16(((const volatile uint16_t*)0x80000000)[i * 2], 1);
	io->send32(pc, 1);
	io->send32(cpsr, 1);
	io->send32((uint32_t)io, 1);
#ifdef HEALTH
	for (;;) {                      // 1 set up, 2 | ch << 8 millivolts, 3 | i << 8 clock-chip register (read), 4 | on << 8 load, 5 live display
		uint32_t x = io->recv32(), op = x & 0xff, a = x >> 8 & 0xff;
		if (!x) break;
		if (op == 1) { h_setup(); io->send32(1, 1); }
		else if (op == 2 && a < 9) io->send32(h_mv(a), 1);
		else if (op == 3 && a < 32) io->send32(a == 1 ? 0xffff : S16(0xa0710000 + a * 4), 1);   // register 1 clears itself when read: skipped
		else if (op == 4) { h_load(a != 0); io->send32(4, 1); }
		else if (op == 5) { io->send32(5, 1); ms(50); h_live(); }
	}
#elif defined(SENSE)
	{
		uint16_t a28 = S16(0xa0700a28), r94 = S16(0xa0700094), c3 = S16(ADC + 12); uint32_t p1 = S32(0xa0020100), p1b = S32(0xa0020110), p5 = S32(0xa0020500), p5b = S32(0xa0020510), k1 = S32(0xa0020c10), k2 = S32(0xa0020c20);
		for (;;) {                      // 1 set up, 2 | ch << 8 battery channel, 3 snapshot, 4 extra power-chip setting, 0 restore and end
			uint32_t x = io->recv32(), op = x & 0xff;
			if (!x) break;
			if (op == 1) {
				S16(0xa0730010) = 4; S16(0xa0700a28) = (uint16_t)(a28 | 0x70); S16(ADC + 12) = 0x300;
				S32(0xa0020500) = 0x1f400; S32(0xa0020510) = 0x10113f; S32(0xa0020100) = 0x1f400; S32(0xa0020110) = 0x10113f;   // the ROM's own pulls
				S32(0xa0020c10) = 0x11111100; S32(0xa0020c20) = 0x11111111;                                                      // key pins, as in keytest
				io->send32((uint32_t)a28 << 16 | r94, 1); io->send32(c3, 1);
			} else if (op == 2 && (x >> 8) < 9) io->send32(adc_avg(x >> 8), 1);
			else if (op == 3) for (i = 0; i < SENSE_N; i++) io->send16(sense_word(i), 1);
			else if (op == 4) { S16(0xa0700094) = (uint16_t)((r94 & 0xff) | 0x6400); io->send32(4, 1); }
		}
		S16(0xa0700094) = r94; S16(0xa0700a28) = a28; S16(ADC + 12) = c3; S16(0xa073000c) = 4;
		S32(0xa0020100) = p1; S32(0xa0020110) = p1b; S32(0xa0020500) = p5; S32(0xa0020510) = p5b; S32(0xa0020c10) = k1; S32(0xa0020c20) = k2;
	}
#elif defined(OUTER)
	for (;;) {                              // 1 = set up + panel ID, 2 | table << 8 | direction << 16 = start and draw, 0 = light off and end
		uint32_t x = io->recv32(), op = x & 0xff;
		if (!x) break;
		if (op == 1) io->send32(outer_setup(), 1);
		else if (op == 2 && (x >> 8 & 0xff) < 3) { outer_show(x >> 8 & 0xff, x >> 16 & 0xff); io->send32(2, 1); }
	}
	hw_w32(0xa0020300, hw_r32(0xa0020300) & ~1u);
#elif defined(PINS)
	// Light finder: 0x50490000 | pin << 8 | 1 = on, 2 = off, 0 = as it was. Only the four pins below, one at a time.
	{
		volatile uint32_t *dir = (volatile uint32_t*)0xa0020000, *out = (volatile uint32_t*)0xa0020300, *mode = (volatile uint32_t*)0xa0020c00;
		uint32_t d0 = dir[0], o0 = out[0], m0 = mode[0], m1 = mode[4];
		for (;;) {
			uint32_t x = io->recv32(), p = x >> 8 & 0xff, on = x & 0xff;
			if (!x) break;
			if (x >> 16 == 0x5049 && on <= 2 && (p == 0 || p == 2 || p == 3 || p == 8)) {
				volatile uint32_t *m = p == 8 ? mode + 4 : mode; uint32_t s = (p & 7) * 4, bit = 1u << p;
				if (on) { out[0] = on == 1 ? out[0] | bit : out[0] & ~bit; *m &= ~(15u << s); dir[0] |= bit; }
				else { dir[0] = (dir[0] & ~bit) | (d0 & bit); *m = (*m & ~(15u << s)) | ((p == 8 ? m1 : m0) & 15u << s); out[0] = (out[0] & ~bit) | (o0 & bit); }
			}
			io->send32(out[0], 1);
		}
		dir[0] = d0; mode[0] = m0; mode[4] = m1; out[0] = o0;
	}
#elif defined(BOOTTEST)
	{
		uint32_t r[3], ok = boottest_prepare(r);
		io->send32(ok, 1); io->send32(r[0], 1); io->send32(r[1], 1); io->send32(r[2], 1);
		while (io->recv32() == 1) {
			uint32_t held = ok && boottest_wait();
			io->send32(held, 1);
			if (held) { volatile uint32_t w = 300000; while (w--); if (CAMERA()) ((void (*)(void))0x10348000)(); io->send32(0x4e4f, 1); }
		}
	}
#elif defined(KEYS)
#ifdef MEM
	uint32_t ready = 0;
#endif
	// 1 = screen on + clear; 2 = raw keypad registers; 3 = clear rows; 4 = one character; 5 = panel IDs; 0 = off and end
	for (;;) {
		uint32_t x = io->recv32(), op = x >> 28;
		if (!x) break;
		if (op == 1) { screen_on(); fill(0, 320, 0); keys_init(); io->send32(1, 1); }
		else if (op == 2) for (i = 1; i <= 5; i++) io->send16(hw_r16(0xa00d0000 + i * 4), 1);
		else if (op == 3) { unsigned a = x >> 8 & 31, b = x & 31; if (a < b && b <= 20) fill(a * 16, b * 16, 0); io->send32(3, 1); }
		else if (op == 4) { static const uint16_t col[8] = { 0xffff, 0x07e0, 0xffe0, 0xf800, 0x001f, 0xffff, 0xffff, 0xffff };
			glyph(x >> 20 & 15, x >> 12 & 31, x & 127, col[x >> 8 & 7]); io->send32(4, 1); }
#ifdef MEM
		else if (op == 6) { ready = mem_on(); io->send32(ready, 1); io->send32(hw_r32(0xa0510000), 1); }
		else if (op == 7) { uint32_t r[3] = { ~0u, 0, 0 }; if (ready) mem_test(x & 1, r); for (i = 0; i < 3; i++) io->send32(r[i], 1); }
		else if (op == 8) { unsigned k = x & 15; for (i = 0; i < 16; i++) io->send16(k < 7 ? hw_r16(pmu_block[k] + i * 4) : 0, 1); }
#endif
		else if (op == 5) { uint32_t r[3]; screen_ids(r); for (i = 0; i < 3; i++) io->send32(r[i], 1); }
	}
	hw_w16(0xa0700c10, hw_r16(0xa0700c10) & ~0x7f); hw_w16(0xa0700c20, hw_r16(0xa0700c20) & ~0x7f);
#elif defined(SCREEN)
	for (;;) {                              // 1 = show bars, 2 = read IDs, 0 = off and end
		uint32_t x = io->recv32(), r[3];
		if (!x) break;
		if (x == 1) io->send32(screen_on(), 1);
		else if (x == 2) { screen_ids(r); for (i = 0; i < 3; i++) io->send32(r[i], 1); }
	}
	hw_w16(0xa0700c10, hw_r16(0xa0700c10) & ~0x7f); hw_w16(0xa0700c20, hw_r16(0xa0700c20) & ~0x7f);
#elif defined(LIGHT)
	// Backlight current sinks (addresses and fields from this phone's ROM, table 0x10088df4).
	// Commands: 0x4c490000 | channel<<8 | level, channel 1..2, level 0 (restore) or 1..4. 0 ends.
	{
		volatile uint16_t *con = (volatile uint16_t*)0xa0700c00;
		volatile uint16_t *ch[2] = { (volatile uint16_t*)0xa0700c10, (volatile uint16_t*)0xa0700c20 };
		uint16_t con0 = *con, old[2];
		old[0] = *ch[0]; old[1] = *ch[1];
		for (;;) {
			uint32_t x = io->recv32(), c = (x >> 8 & 0xff) - 1, l = x & 0xff;
			if (!x) break;
			if (x >> 16 == 0x4c49 && c < 2 && l <= 4) {
				if (l) { *con = *con | 1; *ch[c] = (old[c] & ~0x7f) | (l - 1) << 4 | 9; }
				else *ch[c] = old[c];
			}
			io->send32((uint32_t)*con << 16 | *ch[c < 2 ? c : 0], 1);
		}
		*ch[0] = old[0]; *ch[1] = old[1]; *con = con0;
	}
#else
	for (i = 0; i < 4; i++) {               // PC sends a number, we compute a reply
		uint32_t x = io->recv32();
		io->send32(x * 3 + 0x6261, 1);
	}
#endif
	io->send32(0x444f4e45, 1);              // "DONE"
	for (;;);
}
