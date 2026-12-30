/* Runs the real boot/boot.c on a model: when does the menu start, and is the watchdog on when it does? */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
static uint8_t flash[0x6000], ram[0x5000]; static uint32_t reg[64], addr[64], tmp; static int nr, reads, started, sc; static jmp_buf J;
static void *map(uint32_t a) {
	if (a >= 0x10349000 && a < 0x10349000 + sizeof flash) return flash + (a - 0x10349000);
	if (a >= 0x70006800 && a < 0x7000ad00) return ram + (a - 0x70006800);
	if (a == 0xa00d0010) { reads++; tmp = sc == 1 || sc == 6 || sc == 7 ? 0x7fff : sc == 2 ? (reads % 1500 ? 0x7fff : 0xffff) : sc == 3 ? 0x7ffe : 0xffff; return &tmp; }
	if (a == 0xa0700a80) { tmp = 0; return &tmp; }                  /* POWER is always held in this test */
	for (int i = 0; i < nr; i++) if (addr[i] == a) return &reg[i];
	if (a >> 28 != 0xa) { printf("stray access %x\n", a); exit(3); }
	addr[nr] = a; reg[nr] = 0; return &reg[nr++];
}
#define MENU 0x10349000u
#define DEST 0x70006800u
#define ADDR(x) map(x)
#define START() (started = 1, longjmp(J, 1))
#include "../boot/boot.c"
static uint32_t val(uint32_t a) { for (int i = 0; i < nr; i++) if (addr[i] == a) return reg[i] & 0xffff; return 0xffffffff; }
int main(void) {
	static uint8_t a[0x10000]; FILE *f = fopen("boot/A_menu_at_0x348000.bin", "rb"); size_t n = fread(a, 1, sizeof a, f); int bad = 0;
	const char *nm[] = { "power only", "power + music", "music flickers", "music + another key", "", "", "damaged menu", "no menu stored" };
	for (sc = 0; sc < 8; sc++) { if (sc == 4 || sc == 5) continue;
		memcpy(flash, a + 0x1000, n - 0x1000); memset(ram, 0, sizeof ram); nr = reads = started = 0;
		if (sc == 6) flash[5000] ^= 1; if (sc == 7) memset(flash, 0xff, sizeof flash);
		if (!setjmp(J)) boot_main();
		int ok = started == (sc == 1) && (started ? !memcmp(ram, a + 0x100c, *(uint32_t *)(a + 0x1004)) && val(0xa0030000) == 0x2205 && val(0xa0030004) == (640 << 5 | 8) && val(0xa0030008) == 0x1971 : val(0xa0030000) == 0xffffffff && val(0xa0530000) == 0xffffffff);
		bad += !ok; printf("%-20s -> %s %s\n", nm[sc], started ? "menu, watchdog on" : "normal phone, nothing touched", ok ? "ok" : "WRONG"); }
	return bad; }
