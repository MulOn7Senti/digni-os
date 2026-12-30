// Main-screen colour test. Sources: P = this phone's ROM/pin table, X = MAXVI X10i project (same SoC).
#include "../vendor/maxvi-x10i-elf-loader/tools/stage2/hw_init.h"   // hw_set_plls (X); PSRAM part unused
#define L 0xa0450000u
static void ms(unsigned n) { while (n--) { volatile unsigned i = 20000; while (i--); } }
static void idle(void) { unsigned i = 20000; while ((hw_r16(L) & 1) && --i); }
static void cmd(unsigned c) { hw_w16(L + 0xf80, c); }
static void dat(unsigned v) { hw_w16(L + 0xf90, v); }

__attribute__((unused)) static uint32_t screen_on(void) {
	unsigned p, y, x;
	hw_set_plls();
	hw_w32(0xa0020c00, hw_r32(0xa0020c00) & ~0xf0u);          // GPIO1: plain GPIO (P)
	hw_w32(0xa0020300, hw_r32(0xa0020300) | 2);               // GPIO1 high = outer screen not selected (P)
	hw_w32(0xa0020000, hw_r32(0xa0020000) | 2);               // GPIO1 output (P)
	for (p = 45; p <= 49; p++) {                              // LCD pins, mode 1 (P, X)
		uint32_t a = 0xa0020c00u + (p >> 3) * 16, s = (p & 7) * 4;
		hw_w32(a, (hw_r32(a) & ~(15u << s)) | 1u << s);
	}
	hw_w32(0xa0020810, (hw_r32(0xa0020810) & ~0x700u) | 0x300); // LCD clock select 3 (P)
	hw_w16(0xa0010320, 0x81);                                 // power up LCD blocks, write-1 register (X)
	hw_w32(0xa001011c, hw_r32(0xa001011c) & ~0x70u);          // LCD clock (P)
	hw_w16(L + 0x0c, 1); hw_w16(L + 0x0c, 0); hw_w16(L + 4, 0); // controller reset, no interrupts (X)
	hw_w32(L + 0x40, 0); hw_w32(L + 0x50, 0); hw_w32(L + 0x240, 0); hw_w32(L + 0x80, 0); // (X)
	hw_w16(L + 0x18, (hw_r16(L + 0x18) & ~0xc7u) | 0x12);     // pixel config (X; P clears bits 6,7)
	hw_w32(L + 0x1c, (hw_r32(L + 0x1c) & ~0xffffffu) | 0x0011ff11); // timing (P)
	hw_w32(L + 0x28, (hw_r32(L + 0x28) & ~0x1fu) | 1u << 24); // 4-wire, 8-bit, hardware CS (P)
	hw_w16(L + 0x10, 1); ms(20); hw_w16(L + 0x10, 0); ms(20); hw_w16(L + 0x10, 1); ms(140); // panel reset (P)
	cmd(0x11); ms(130);                                       // standard commands only from here
	cmd(0x36); dat(0x48); cmd(0x3a); dat(0x55); cmd(0x29); ms(20);
	cmd(0x2a); dat(0); dat(0); dat(0); dat(239);
	cmd(0x2b); dat(0); dat(0); dat(1); dat(63);
	cmd(0x2c);
	for (y = 0; y < 320; y++) {
		unsigned c = y < 80 ? 0xf800 : y < 160 ? 0x07e0 : y < 240 ? 0x001f : 0xffff;
		for (x = 0; x < 240; x++) { dat(c >> 8); dat(c & 255); }
	}
	idle();
	hw_w16(0xa0700c00, hw_r16(0xa0700c00) | 1);               // backlight, level tested earlier
	hw_w16(0xa0700c10, (hw_r16(0xa0700c10) & ~0x7f) | 0x39);
	hw_w16(0xa0700c20, (hw_r16(0xa0700c20) & ~0x7f) | 0x39);
	return hw_r32(L + 0x28);
}

// Same method as the ROM: chip select held low by hand, short reads.
__attribute__((unused)) static uint32_t rd(unsigned c, int same) { cmd(c); return *(volatile uint8_t*)(L + (same ? 0xf80 : 0xf90)); }
__attribute__((unused)) static void screen_ids(uint32_t *r) {
	unsigned i; uint32_t con = hw_r32(L + 0x28), cs = hw_r32(L + 0x2c);
	idle();
	hw_w32(L + 0x28, con & ~(1u << 24 | 0x710u)); hw_w32(L + 0x2c, cs & ~1u);
	r[0] = rd(0xda, 0) << 16 | rd(0xdb, 0) << 8 | rd(0xdc, 0);
	r[1] = rd(0xdb, 1) << 8; r[1] |= rd(0xdc, 1);             // ROM 0x1002a758, GC9306 = 9306
	r[2] = 0;
	for (i = 0x11; i <= 0x13; i++) { cmd(0xd9); dat(i); ms(2); cmd(0xd3); ms(2); r[2] = r[2] << 8 | *(volatile uint8_t*)(L + 0xf90); } // ROM 0x1002a820, ILI9341 = 9341
	cmd(0xd9); dat(0);
	idle(); hw_w32(L + 0x2c, cs | 1); hw_w32(L + 0x28, con);
}
