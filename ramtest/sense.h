// Battery converter and flip sensor finder. Steps copied from this phone's ROM:
//   clock 0x10046de0 (0xA0730010 = 4), sensing switch 0x1000f43c (0xA0700A28 bits 6:4 = 7), set-up 0x1000cf62, read 0x100278c0.
#define S16(a) (*(volatile uint16_t*)(a))
#define S32(a) (*(volatile uint32_t*)(a))
#define ADC 0xa0790000u
#define SENSE_N (4 + 5 + 7 * 16)
static uint16_t adc_once(unsigned ch) {
	volatile unsigned w; unsigned t;
	S16(ADC + 4) = 0; for (w = 200; w--;);
	S16(ADC + 4) = (uint16_t)(1u << ch); for (w = 400; w--;);
	for (t = 0; t < 100000 && (S16(ADC + 12) & 1); t++);
	return t < 100000 ? S16(ADC + 16 + 4 * ch) & 0x3ff : 0xffff;
}
static uint32_t adc_avg(unsigned ch) {               // sum of 32 readings, or all ones if it never finished
	uint32_t s = 0, i; for (i = 0; i < 32; i++) { uint32_t v = adc_once(ch); if (v == 0xffff) return 0xffffffff; s += v; } return s;
}
static uint16_t sense_word(unsigned i) {
	static const uint32_t blk[7] = { 0xa0700a00, 0xa0700a40, 0xa0700a80, 0xa0700f00, 0xa0700f40, 0xa0700f80, 0xa0700fc0 };
	if (i < 4) return (uint16_t)(S32(0xa0020400 + (i >> 1) * 16) >> (i & 1) * 16);     // GPIO input levels, pins 0-55
	if (i < 9) return S16(0xa00d0004 + (i - 4) * 4);                                   // keypad
	i -= 9; return S16(blk[i >> 4] + (i & 15) * 4);                                     // power chip
}
