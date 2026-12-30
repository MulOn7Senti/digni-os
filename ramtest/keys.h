// Text on the main screen + raw keypad reads, driven by the PC. Uses screen.h.
#include "screen.h"
extern const uint8_t mv_font8x8[96][8];
static void window(unsigned x0, unsigned y0, unsigned x1, unsigned y1) {
	cmd(0x2a); dat(x0 >> 8); dat(x0 & 255); dat(x1 >> 8); dat(x1 & 255);
	cmd(0x2b); dat(y0 >> 8); dat(y0 & 255); dat(y1 >> 8); dat(y1 & 255); cmd(0x2c);
}
static void fill(unsigned y0, unsigned y1, unsigned c) {
	unsigned n = (y1 - y0) * 240; window(0, y0, 239, y1 - 1);
	while (n--) { dat(c >> 8); dat(c & 255); }
}
static void glyph(unsigned col, unsigned row, unsigned ch, unsigned c) {   // 16x16 cells, 15 x 20
	unsigned x, y; const uint8_t *g;
	if (col >= 15 || row >= 20) return;
	if (ch < 0x20 || ch > 0x7f) ch = '?';
	g = mv_font8x8[ch - 0x20]; window(col * 16, row * 16, col * 16 + 15, row * 16 + 15);
	for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) { unsigned v = g[y >> 1] >> (x >> 1) & 1 ? c : 0; dat(v >> 8); dat(v & 255); }
}
static void keys_init(void) {               // same values as this phone's boot pin table (ROM 0x1009564c)
	hw_w32(0xa0020c10, 0x11111100); hw_w32(0xa0020c20, 0x11111111);
}
