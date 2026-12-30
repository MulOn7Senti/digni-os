// Power check: battery voltage at rest and under load, clock-chip registers (READ ONLY), then a live display that
// keeps running from RAM so the cable can be pulled while POWER is held. No flash, no RTC writes.
#include "keys.h"
#include "sense.h"
static void h_setup(void) { screen_on(); fill(0, 320, 0); S16(0xa0730010) = 4; S16(0xa0700a28) |= 0x70; S16(ADC + 12) = 0x300; ms(5); }
static void h_load(int on) {                                 // both backlights full, flashlight, small light, outer light
	uint16_t v = on ? 0x79 : 0x09;
	S16(0xa0700c10) = (uint16_t)((S16(0xa0700c10) & ~0x7f) | v); S16(0xa0700c20) = (uint16_t)((S16(0xa0700c20) & ~0x7f) | v);
	S32(0xa0020c00) &= ~0xff0fu; S32(0xa0020300) = on ? S32(0xa0020300) | 0xd : S32(0xa0020300) & ~0xdu; S32(0xa0020000) |= 0xd;
}
static uint32_t h_mv(unsigned ch) { uint32_t s = 0, i; for (i = 0; i < 32; i++) { uint32_t v; S16(ADC + 4) = 0; { volatile unsigned w = 1000; while (w--); } v = adc_once(ch); if (v == 0xffff) return 0; s += v; } return s * 175 >> 10; }
static void h_text(unsigned row, const char *t, unsigned c) { unsigned i; for (i = 0; t[i]; i++) glyph(i, row, (unsigned char)t[i], c); }
static void h_num(unsigned row, uint32_t v, unsigned c) { static const uint16_t p[4] = { 1000, 100, 10, 1 }; unsigned i; for (i = 0; i < 4; i++) { unsigned d = '0'; while (v >= p[i] && d < '9') { v -= p[i]; d++; } glyph(9 + i, row, d, c); } }
static __attribute__((noreturn)) void h_live(void) {
	uint32_t n = 0, v, low[2] = { 9999, 9999 };
	h_text(1, "POWER CHECK", 0x07e0); h_text(4, "NOW", 0xffff); h_text(6, "LOW REST", 0xffff); h_text(8, "LOW LOAD", 0xffff);
	h_text(12, "HOLD RED KEY", 0xffe0); h_text(13, "THEN UNPLUG", 0xffe0); h_text(14, "KEEP HOLDING", 0xffe0);
	for (;; n++) {
		unsigned on = n >> 4 & 1; h_load((int)on); h_text(10, on ? "LIGHTS ON " : "LIGHTS OFF", 0xffff); ms(60);
		v = h_mv(0); if (v < low[on]) low[on] = v;
		h_num(4, v, v < 3500 ? 0xf800 : 0x07e0); h_num(on ? 8 : 6, low[on], 0xffff);
	}
}
