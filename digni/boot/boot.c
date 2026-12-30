/* Start-up check for the Digni Flip. Lives in the empty flash area at 0x10348000 and runs before the
 * phone's own firmware: MUSIC held -> copy the menu to on-chip RAM and start it, otherwise carry on as normal.
 * POWER alone never starts the menu, and the watchdog stays ON: if the menu freezes, the phone restarts by itself. */
#include <stdint.h>
#ifndef MENU
#define MENU  0x10349000u                  /* image: "DIGM", byte count, checksum, then the program */
#define DEST  0x70006800u
#define ADDR(x) (x)
#define START() ((void (*)(void))DEST)()
#endif
#define R16(a) (*(volatile uint16_t *)ADDR(a))
#define R32(a) (*(volatile uint32_t *)ADDR(a))

void boot_main(void)
{
	uint32_t i, n, sum = 0, seen = 0;

	R32(0xa0020c10) = 0x11111100;       /* key pins: the values the firmware itself sets a moment later */
	R32(0xa0020c20) = 0x11111111;
	for (i = 0; i < 120000 && seen < 2000; i++)          /* MUSIC = register 4, bit 15, low while held */
		seen = (R16(0xa00d0010) & 0xffff) == 0x7fff ? seen + 1 : 0;
	if (seen < 2000) return;

	n = R32(MENU + 4);                  /* anything wrong with the stored menu -> normal phone */
	if (R32(MENU) != 0x4d474944 || n > 0x4500 || n & 3 || !n) return;
	for (i = 0; i < n; i += 4) sum = (sum << 1 | sum >> 31) ^ R32(MENU + 12 + i);
	if (sum != R32(MENU + 8)) return;

	R16(0xa0030004) = 640 << 5 | 8;     /* watchdog: 10 seconds (512 / 32768 s each), feed, on. Same steps as ROM 0x10018cc8, 0x10018c78, 0x10018c04 */
	R16(0xa0030008) = 0x1971;
	R16(0xa0030000) = 0x2205;
	R32(0xa0530004) = 3;                /* cache and protection off: same steps as the bootloader (0x10002be4) */
	R16(0xa0530000) = R16(0xa0530000) & ~1;
	R32(0xa053002c) = 0;
	R16(0xa0530000) = 0;
	for (i = 0; i < n; i += 4) R32(DEST + i) = R32(MENU + 12 + i);
	START();
}
