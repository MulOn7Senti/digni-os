// Outer screen (128x160). Panel select = GPIO1 low, commands 0xA0450FA0, data 0xA0450FB0; start-up tables from this phone's ROM.
#include "screen.h"
#include "outer_tables.h"
extern const uint8_t mv_font8x8[96][8];
static void ocmd(unsigned c) { hw_w16(L + 0xfa0, c); }
static void odat(unsigned v) { hw_w16(L + 0xfb0, v); }
static void osel(int on) {
	idle(); ms(1);
	if (on) { hw_w32(L + 0x28, hw_r32(L + 0x28) & ~(1u << 24)); hw_w32(L + 0x2c, hw_r32(L + 0x2c) | 1); hw_w32(0xa0020300, hw_r32(0xa0020300) & ~2u); }
	else { hw_w32(0xa0020300, hw_r32(0xa0020300) | 2); hw_w32(L + 0x28, hw_r32(L + 0x28) | 1u << 24); }
}
static uint32_t outer_id(void) {                            // like ROM 0x1002a618 / 0x1002a694
	uint32_t a, b, clk = hw_r32(0xa001011c);
	hw_w32(0xa001011c, (clk & ~0x70u) | 0x50); osel(1); hw_w32(L + 0x28, hw_r32(L + 0x28) & ~0x700u);
	ocmd(0xdb); a = *(volatile uint8_t*)(L + 0xfb0); ocmd(0xdc); b = *(volatile uint8_t*)(L + 0xfb0);
	osel(0); hw_w32(0xa001011c, clk); return a << 8 | b;
}
static uint32_t outer_setup(void) {
	screen_on();                                        // clocks, pins, controller, shared reset (main screen stays usable)
	hw_w16(0xa0700c10, hw_r16(0xa0700c10) & ~0x7f); hw_w16(0xa0700c20, hw_r16(0xa0700c20) & ~0x7f);
	hw_w32(L + 0x20, 0x0022ee44);                       // second serial port timing (ROM 0x1002bd34)
	hw_w32(L + 0x28, hw_r32(L + 0x28) & ~0x700u);
	return outer_id();
}
static void owindow(unsigned x0, unsigned y0, unsigned x1, unsigned y1) { ocmd(0x2a); odat(0); odat(x0); odat(0); odat(x1); ocmd(0x2b); odat(0); odat(y0); odat(0); odat(y1); ocmd(0x2c); }
static void ochar(unsigned x, unsigned y, unsigned ch, unsigned s) {
	unsigned i, j; const uint8_t *g = mv_font8x8[ch - 32]; owindow(x, y, x + 8 * s - 1, y + 16 * s - 1 > 159 ? 159 : y + 16 * s - 1);
	for (j = 0; j < 16 * s; j++) for (i = 0; i < 8 * s; i++) { unsigned v = g[j / (2 * s)] >> (i / s) & 1 ? 0xffff : 0; odat(v >> 8); odat(v & 255); }
}
static void outer_show(unsigned which, unsigned madctl) {
	const uint8_t *t = which == 0 ? gc9102 : which == 1 ? gc9106 : nv3021; unsigned c, n, x, y;
	osel(1);
	for (;;) {
		c = t[0]; n = t[1];
		if (c == 0xff && n == 0) break;
		if (c == 0xff) { osel(0); ms(t[2] * 5); osel(1); t += 3; continue; }
		if (c == 0xfe && n == 0xfd) { c = 0xff; n = t[2]; t++; }           // a real 0xFF command
		t += 2; if (c != 0x2c && c != 0) { ocmd(c); while (n--) odat(*t++); } else t += n;
		if (c == 0x11) { osel(0); ms(130); osel(1); }
	}
	if (madctl) { ocmd(0x36); odat(madctl); }
	owindow(0, 0, 127, 159);
	for (y = 0; y < 160; y++) { c = y < 40 ? 0xf800 : y < 80 ? 0x07e0 : y < 120 ? 0x001f : 0xffff; for (x = 0; x < 128; x++) { odat(c >> 8); odat(c & 255); } }
	for (x = 0; x < 5; x++) ochar(4 + x * 24, 56, "12:34"[x], 3);
	osel(0);
	hw_w32(0xa0020300, hw_r32(0xa0020300) | 1); hw_w32(0xa0020c00, hw_r32(0xa0020c00) & ~15u); hw_w32(0xa0020000, hw_r32(0xa0020000) | 1);   // its light
}
