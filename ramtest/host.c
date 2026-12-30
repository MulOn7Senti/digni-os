// PC side of the RAM test. Reuses the USB code of mtk_dump.c but never calls
// any of its flash functions.
#define main static mtk_dump_main  // static + unused: the compiler drops it and all flash code
#include "../mediatek_flash/mtk_dump.c"
#undef main
#include <time.h>
#define LOAD_ADDR 0x70009000u

#ifdef KEYS
#include <time.h>
static uint32_t rpc(usbio_t *io, uint32_t x) { uint8_t b[4]; WRITE32_BE(b, x); usb_send(io, b, 4); return mtk_recv32(io); }
static void text(usbio_t *io, int row, int color, const char *s) {
	for (int c = 0; s[c] && c < 15; c++) if (rpc(io, 4u << 28 | c << 20 | row << 12 | color << 8 | (s[c] & 127)) != 4) ERR_EXIT("text failed\n");
}
static void clear_rows(usbio_t *io, int a, int b) { if (rpc(io, 3u << 28 | a << 8 | b) != 3) ERR_EXIT("clear failed\n"); }
static void keys(usbio_t *io, unsigned *k) { uint8_t b[4]; WRITE32_BE(b, 0x20000000u); usb_send(io, b, 4); for (int i = 0; i < 5; i++) k[i] = mtk_recv16(io); }
#endif

int main(int argc, char **argv) {
	libusb_device_handle *dev; usbio_t *io; unsigned i, id[4], pid[4]; int wait = 240;
	if (argc != 2) ERR_EXIT("usage: ramtest payload.bin\n");
	size_t sz; uint8_t *m = loadfile(argv[1], &sz);
	if (!m || !sz || sz > 0x1000) ERR_EXIT("bad payload file\n");
	free(m);
	if (libusb_init(NULL) < 0) ERR_EXIT("libusb_init failed\n");
	printf("Waiting for the phone (120 s). Plug it in now, same way as for the dumps.\n"); fflush(stdout);
	while (!(dev = libusb_open_device_with_vid_pid(NULL, 0x0e8d, 0x0003))) {
		if (!wait--) ERR_EXIT("phone did not appear\n");
		usleep(500000);
	}
	io = usbio_init(dev, 0); io->timeout = 3000;
	if (!mtk_handshake(io)) ERR_EXIT("phone is mid-session: pull its battery and start again\n");
	for (i = 0; i < 4; i++) {
		mtk_echo8(io, CMD_LEGACY_READ); mtk_echo32(io, 0x80000000 + i * 4); mtk_echo32(io, 1);
		id[i] = mtk_recv16(io);
	}
	printf("[1/4] Connected, chip %04X:%04X\n", id[2], id[3]);
	if (id[2] != 0x6261) ERR_EXIT("not an MT6261, stopping\n");
	mtk_write16(io, 0xa0030000, 0x2200);    // pause the watchdog until power-off
	mtk_send_da(io, argv[1], LOAD_ADDR, 0);
	printf("[2/4] Test program copied to RAM (%u bytes)\n", (unsigned)sz);
	mtk_echo8(io, CMD_JUMP_DA); mtk_echo32(io, LOAD_ADDR); mtk_status(io);
	if (mtk_recv32(io) != 0x4449474e) ERR_EXIT("unexpected greeting\n");
	for (i = 0; i < 4; i++) pid[i] = mtk_recv16(io);
	uint32_t pc = mtk_recv32(io), cpsr = mtk_recv32(io), tab = mtk_recv32(io);
	printf("[3/4] Our program is running at 0x%08x\n      it read chip %04X:%04X, software %04X:%04X, cpsr 0x%08x, ROM table 0x%08x\n",
		pc, pid[2], pid[3], pid[0], pid[1], cpsr, tab);
	if (memcmp(id, pid, sizeof(id)) || pc != LOAD_ADDR) ERR_EXIT("values do not match\n");
#ifdef HEALTH
	{
		uint8_t b[4]; uint32_t v, r[32], mv[3][3]; int k, j;
		#define CMD(x) do { WRITE32_BE(b, (uint32_t)(x)); usb_send(io, b, 4); } while (0)
		io->timeout = 30000; CMD(1); mtk_recv32(io);
		for (k = 0; k < 32; k++) { CMD(3 | k << 8); r[k] = mtk_recv32(io); }
		for (j = 0; j < 3; j++) {
			CMD(4 | (j == 1) << 8); mtk_recv32(io); sleep(getenv("KEYWAIT") ? 0 : 3);
			for (k = 0; k < 3; k++) { CMD(2 | k << 8); mv[j][k] = mtk_recv32(io); }
		}
		printf("\nSummary (copy this):\n");
		for (j = 0; j < 3; j++) printf("  %-10s battery %u mV, charge side %u mV, charger input %u\n", j == 1 ? "lights on" : "lights off", mv[j][0], mv[j][1], mv[j][2]);
		printf("  drop under load: %d mV\n", (int)mv[0][0] - (int)mv[1][0]);
		printf("  clock chip:"); for (k = 0; k < 32; k++) if (k != 1) printf("%s %02x=%04x", k % 8 ? "" : "\n   ", k * 4, r[k]); printf("\n");
		printf("  power keys: %s\n", r[20] == 0xa357 && r[21] == 0x67d2 ? "present" : "MISSING");
		CMD(5); v = mtk_recv32(io); (void)v;
		printf("\nThe phone now shows its battery voltage by itself.\nHold the INSIDE red key, unplug the cable, and KEEP holding for 60 seconds.\nNote NOW, LOW REST and LOW LOAD, or when it goes black.\nThen let go and take the battery out.\n");
		return 0;
	}
#elif defined(SENSE)
	{
		enum { N = 4 + 5 + 7 * 16 }; static uint16_t st[4][N], var[N]; uint8_t b[4]; uint32_t v, w2; int k, j, r, got = 0, pass; char a[64];
		static const uint32_t blk[7] = { 0xa0700a00, 0xa0700a40, 0xa0700a80, 0xa0700f00, 0xa0700f40, 0xa0700f80, 0xa0700fc0 };
		static const char *const ask[4] = { "OPEN the flip", "CLOSE the flip", "OPEN it again", "CLOSE it again" };
		#define CMD(x) do { WRITE32_BE(b, (uint32_t)(x)); usb_send(io, b, 4); } while (0)
		io->timeout = 10000; CMD(1); v = mtk_recv32(io); w2 = mtk_recv32(io);
		printf("\nBattery converter (sensing %04x, power %04x, status %04x):\n", v >> 16, v & 0xffff, w2);
		for (pass = 0; pass < 2 && !got; pass++) {
			if (pass) { CMD(4); mtk_recv32(io); printf("  trying the extra power setting\n"); usleep(100000); }
			for (k = 0; k < 9; k++) { CMD(2 | k << 8); v = mtk_recv32(io); if (v == 0xffffffffu) printf("  channel %d: no answer\n", k); else { printf("  channel %d: %4u.%u\n", k, v / 32, v % 32 * 10 / 32); if (k < 5 && v / 32 > 100 && v / 32 < 1020) got = 1; } }
		}
		printf("\nFlip sensor. Don't press any keys while doing this.\n");
		for (k = 0; k < 4; k++) {
			printf("  %s, then press Enter here: ", ask[k]); fflush(stdout); if (!fgets(a, sizeof(a), stdin)) printf("\n");
			for (r = 0; r < 12; r++) { CMD(3); for (j = 0; j < N; j++) { uint16_t q = mtk_recv16(io); if (!r) st[k][j] = q; else var[j] |= q ^ st[k][j]; } usleep(40000); }
		}
		printf("\nSummary (copy this):\n"); got = 0;
		for (j = 0; j < N; j++) for (r = 0; r < 16; r++) {
			int o1 = st[0][j] >> r & 1, c1 = st[1][j] >> r & 1, o2 = st[2][j] >> r & 1, c2 = st[3][j] >> r & 1;
			if ((var[j] >> r & 1) || o1 == c1 || o1 != o2 || c1 != c2) continue;
			got++;
			if (j < 4) printf("  pin %d: open %d, closed %d\n", j * 16 + r, o1, c1);
			else if (j < 9) printf("  key register %d bit %d: open %d, closed %d\n", j - 3, r, o1, c1);
			else printf("  power chip %08x bit %d: open %d, closed %d\n", blk[(j - 9) >> 4] + ((j - 9) & 15) * 4, r, o1, c1);
		}
		if (!got) printf("  nothing changed with the flip\n  pins now %04x%04x %04x%04x\n", st[3][1], st[3][0], st[3][3], st[3][2]);
		CMD(0);
	}
#elif defined(OUTER)
	{
		static const char *const nm[] = { "GC9102D", "GC9106", "NV3021" }; char a[3][80]; uint8_t b[4]; uint32_t pid; int first, t, k;
		io->timeout = 30000; printf("\nSetting up (a few seconds, the main screen may show old stripes)...\n"); fflush(stdout);
		WRITE32_BE(b, 1); usb_send(io, b, 4); pid = mtk_recv32(io); first = pid == 0x9102 ? 0 : pid == 0x9106 ? 1 : 2;
		printf("  outer screen answers %04x -> trying %s first\n\nClose the flip and look at the OUTER screen. It should show red, green, blue and white stripes with 12:34.\n", pid, nm[first]);
		for (t = 0; t < 3; t++) {
			if (t) { WRITE32_BE(b, 1); usb_send(io, b, 4); mtk_recv32(io); }       // reset before another type
			k = (first + t) % 3; WRITE32_BE(b, 2u | (uint32_t)k << 8); usb_send(io, b, 4); if (mtk_recv32(io) != 2) ERR_EXIT("no answer\n");
			printf("  %s: what do you see? (ok / mirrored / upside down / wrong colours / noise / nothing): ", nm[k]); fflush(stdout);
			if (!fgets(a[t], 80, stdin)) strcpy(a[t], "(no answer)\n");
			if (a[t][0] != 'n') { t++; break; }                    // nothing / noise: try the next panel type
		}
		printf("\nSummary (copy this):\n  id %04x\n", pid); for (k = 0; k < t; k++) printf("  %s: %s", nm[(first + k) % 3], a[k]);
		memset(b, 0, 4); usb_send(io, b, 4);
	}
#elif defined(PINS)
	{
		static const int pin[] = { 2, 0, 8, 3 }; char ans[8][60]; uint8_t b[4]; uint32_t r; int on, n = 0;
		printf("\nWatch the flashlight LED, the outer screen and the small lights. Listen too: one pin may be the speaker.\nType what happens (torch / outer / small light / sound / nothing) and press Enter.\n\n");
		for (i = 0; i < 4; i++) for (on = 1; on <= 2; on++, n++) {
			WRITE32_BE(b, 0x50490000u | (uint32_t)pin[i] << 8 | (uint32_t)on); usb_send(io, b, 4); r = mtk_recv32(io);
			printf("  pin %d %s: ", pin[i], on == 1 ? "HIGH" : "LOW "); fflush(stdout);
			if (!fgets(ans[n], 60, stdin)) strcpy(ans[n], "(no answer)\n");
			if ((r >> pin[i] & 1) != (on == 1)) printf("  note: the pin did not follow\n");
			WRITE32_BE(b, 0x50490000u | (uint32_t)pin[i] << 8); usb_send(io, b, 4); mtk_recv32(io);
		}
		printf("\nSummary (copy this):\n"); for (n = 0; n < 8; n++) printf("  pin %d %s: %s", pin[n / 2], n & 1 ? "LOW " : "HIGH", ans[n]);
		memset(b, 0, 4); usb_send(io, b, 4);
	}
#elif defined(BOOTTEST)
	{
		uint8_t b[4]; uint32_t ok; int t; io->timeout = 20000;
		ok = mtk_recv32(io); for (i = 0; i < 3; i++) id[i] = mtk_recv32(io);
		printf("\nStored in the phone: check %08x, menu %08x, %u bytes: %s\n", id[0], id[1], id[2], ok ? "complete and undamaged" : "NOT OK");
		if (!ok) ERR_EXIT("stopping, nothing was started\n");
		printf("Now HOLD the CAMERA button and keep holding until the menu appears (60 s)...\n"); fflush(stdout);
		for (t = 0; ; t++) {
			time_t now0 = time(NULL); static time_t start; if (!start) start = now0;
			if (now0 - start > (getenv("KEYWAIT") ? 1 : 60)) ERR_EXIT("camera button not seen, nothing was started\n");
			WRITE32_BE(b, 1); usb_send(io, b, 4); if (mtk_recv32(io)) break;
		}
		io->timeout = 3000;
		if (usb_recv(io, 4) == 4) ERR_EXIT("the button was let go too early. Pull the battery and try again.\n");
		printf("Started from the phone's own flash. The menu should be on the screen; you can unplug the cable.\n");
		return 0;
	}
#elif defined(MEM)
	{
		static const uint32_t blk[7] = { 0xa0700a00, 0xa0700a40, 0xa0700a80, 0xa0700f00, 0xa0700f40, 0xa0700f80, 0xa0700fc0 };
		uint16_t rest[112], noisy[112] = { 0 }, now[112], hit[112] = { 0 }; uint8_t b[4]; uint32_t r[3], bad = 0; int k, j, t, seen = 0;
		#define SNAP(dst) for (k = 0; k < 7; k++) { WRITE32_BE(b, 0x80000000u | (uint32_t)k); usb_send(io, b, 4); for (j = 0; j < 16; j++) (dst)[k * 16 + j] = mtk_recv16(io); }
		io->timeout = 60000; if (rpc(io, 0x10000000u) != 1) ERR_EXIT("screen start failed\n");
		text(io, 1, 1, "MEMORY TEST"); text(io, 3, 0, "Please wait..."); printf("\nTurning on the extra memory...\n"); fflush(stdout);
		r[0] = rpc(io, 0x60000000u); r[1] = mtk_recv32(io);
		printf("  mapping %x, ready %u\n", r[1], r[0]);
		if (!r[0]) { bad = 1; printf("  memory did not start, nothing was written to it\n"); }
		for (t = 0; t < 2 && r[0]; t++) {
			uint32_t q[3]; printf("  pass %d of 2, 4 MB: ", t + 1); fflush(stdout);
			q[0] = rpc(io, 0x70000000u | (uint32_t)t); q[1] = mtk_recv32(io); q[2] = mtk_recv32(io);
			if (q[0]) { bad += q[0]; printf("%u errors, first at %06x (read %08x)\n", q[0], q[1], q[2]); } else printf("OK\n");
		}
		clear_rows(io, 3, 4); text(io, 3, bad ? 3 : 1, bad ? "memory FAILED" : "4 MB memory OK");
		printf("\nRed key check. Hands off for a moment...\n"); fflush(stdout); text(io, 7, 0, "Hands off..."); sleep(1);
		SNAP(rest); for (t = 0; t < 12; t++) { usleep(100000); SNAP(now); for (j = 0; j < 112; j++) noisy[j] |= now[j] ^ rest[j]; }
		clear_rows(io, 7, 8); text(io, 7, 2, "Hold RED inside"); text(io, 8, 2, "for 1 second"); printf("Hold the INSIDE red key for about 1 second, then let go. (15 s)\n"); fflush(stdout);
		for (time_t end = time(NULL) + (getenv("KEYWAIT") ? 1 : 15); !seen && time(NULL) <= end; ) {
			SNAP(now); for (j = 0; j < 112; j++) if ((hit[j] = (now[j] ^ rest[j]) & ~noisy[j])) seen = 1;
		}
		if (!seen) printf("  no change seen\n");
		else {
			clear_rows(io, 7, 9); text(io, 7, 1, "Let go now"); printf("  seen, let go now\n"); fflush(stdout); usleep(getenv("KEYWAIT") ? 100000 : 2500000); SNAP(now);
			for (j = 0; j < 112; j++) for (int bit = 0; bit < 16; bit++) if (hit[j] >> bit & 1)
				printf("  %08x bit %d: %d -> %d, after release %d\n", blk[j / 16] + j % 16 * 4, bit, rest[j] >> bit & 1, !(rest[j] >> bit & 1), now[j] >> bit & 1);
		}
		clear_rows(io, 7, 9); text(io, 7, 1, "Done!"); sleep(1);
		memset(b, 0, 4); usb_send(io, b, 4);
	}
#elif defined(KEYS)
	{
		static const char *const name[] = { "TOP LEFT dash", "TOP RIGHT dash", "ARROW UP", "ARROW DOWN", "ARROW LEFT", "ARROW RIGHT", "MIDDLE button", "GREEN inside", "CAMERA", "ENVELOPE", "MUSIC", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#", "GREEN outside", "VOLUME UP", "VOLUME DOWN", "TORCH", "RED outside" };
		const int count = sizeof(name) / sizeof(*name); int k, j, found = 0; unsigned base[5], a[5], b2[5]; char line[64];
		const char *limit = getenv("KEYWAIT"); int secs = limit ? atoi(limit) : 10;
		printf("\nStarting the screen...\n"); fflush(stdout);
		io->timeout = 30000; if (rpc(io, 1u << 28) != 1) ERR_EXIT("screen start failed\n");
		text(io, 1, 1, "HELLO FROM"); text(io, 2, 1, "YOUR OWN CODE"); text(io, 5, 0, "Hands off keys"); usleep(1500000);
		keys(io, base); clear_rows(io, 5, 6); text(io, 5, 0, "Press this key:");
		printf("Follow the phone's screen. If you don't have a key, just wait %d seconds.\nDo not press the INSIDE red key (power).\n\n  resting: %04x %04x %04x %04x %04x\n", secs, base[0], base[1], base[2], base[3], base[4]);
		for (k = 0; k < count; k++) {
			time_t end = time(NULL) + secs; int hit = 0;
			clear_rows(io, 7, 12); text(io, 8, 2, name[k]); printf("  %-15s", name[k]); fflush(stdout);
			while (!hit && time(NULL) <= end) {
				keys(io, a); usleep(25000); keys(io, b2);
				hit = memcmp(a, base, sizeof(a)) && !memcmp(a, b2, sizeof(a));
			}
			if (!hit) { printf("-\n"); text(io, 10, 3, "skipped"); usleep(300000); continue; }
			for (j = 0; j < 5; j++) for (int bit = 0; bit < 16; bit++) if ((a[j] ^ base[j]) >> bit & 1) printf(" reg%d.bit%d", j + 1, bit);
			printf("\n"); fflush(stdout); found++; text(io, 10, 1, "got it");
			end = time(NULL) + 10; do { usleep(30000); keys(io, a); } while (memcmp(a, base, sizeof(a)) && time(NULL) <= end);
		}
		snprintf(line, sizeof(line), "%d keys found", found); clear_rows(io, 5, 12); text(io, 6, 1, line); printf("\n%s\n", line); usleep(2000000);
		{
			uint8_t z[4]; uint32_t id3[3];
			clear_rows(io, 0, 20); text(io, 2, 3, "RED"); text(io, 4, 1, "GREEN"); text(io, 6, 4, "BLUE"); text(io, 8, 2, "YELLOW");
			printf("\nThe phone now shows RED, GREEN, BLUE and YELLOW.\nIs the text readable and is each word in its own colour? "); fflush(stdout);
			if (!fgets(line, sizeof(line), stdin)) strcpy(line, "(no answer)\n");
			printf("  colours: %s", line);
			WRITE32_BE(z, 0x50000000u); usb_send(io, z, 4); for (j = 0; j < 3; j++) id3[j] = mtk_recv32(io);
			printf("  screen id A %06x, id B %04x, id C %06x\n", id3[0], id3[1], id3[2]); fflush(stdout);
			memset(z, 0, 4); usb_send(io, z, 4);
		}
	}
#elif defined(SCREEN)
	{
		uint8_t b[4]; char a[120]; uint32_t r[3];
		printf("\nStarting the main screen (a few seconds)...\n"); fflush(stdout);
		io->timeout = 30000;
		WRITE32_BE(b, 1); usb_send(io, b, 4); r[0] = mtk_recv32(io);
		printf("  screen controller setting %08x\nWhat do you see on the main screen, top to bottom? (colours / white / black / noise): ", r[0]); fflush(stdout);
		if (!fgets(a, sizeof(a), stdin)) strcpy(a, "(no answer)\n");
		printf("Asking the screen for its model...\n"); fflush(stdout);
		WRITE32_BE(b, 2); usb_send(io, b, 4); for (i = 0; i < 3; i++) r[i] = mtk_recv32(io);
		printf("\nSummary (copy this):\n  seen: %s  id A %06x, id B %04x, id C %06x\n", a, r[0], r[1], r[2]); fflush(stdout);
		memset(b, 0, 4); usb_send(io, b, 4);
	}
#elif defined(LIGHT)
	{
		static const int step[][2] = { {1, 2}, {1, 4}, {2, 2}, {2, 4} };   // channel, level
		char ans[1][4][80]; uint8_t b[4]; uint32_t r; int c;
		printf("\nWatch BOTH screens. After each step type what lit up (main / outer / keys / nothing) and press Enter.\n");
		for (i = 0; i < 4; i++) {
			c = step[i][0];
			WRITE32_BE(b, 0x4c490000u | c << 8 | step[i][1]); usb_send(io, b, 4); r = mtk_recv32(io);
			printf("  light %d, %s: registers %04x %04x. What lit up? ", c, step[i][1] == 2 ? "dim   " : "medium", r >> 16, r & 0xffff); fflush(stdout);
			if (!fgets(ans[0][i], 80, stdin)) strcpy(ans[0][i], "(no answer)\n");
			if ((r & 0x7f) != (((step[i][1] - 1u) << 4) | 9)) printf("  note: the setting did not stick\n");
			WRITE32_BE(b, 0x4c490000u | c << 8); usb_send(io, b, 4); mtk_recv32(io);
		}
		printf("\nSummary (copy this):\n");
		for (i = 0; i < 4; i++) printf("  light %d level %d: %s", step[i][0], step[i][1], ans[0][i]);
		memset(b, 0, 4); usb_send(io, b, 4);
	}
#else
	srand(getpid());
	for (i = 0; i < 4; i++) {
		uint32_t x = (uint32_t)rand() * 2654435761u, r; uint8_t b[4];
		WRITE32_BE(b, x); usb_send(io, b, 4); r = mtk_recv32(io);
		printf("      sent %08x, phone answered %08x %s\n", x, r, r == x * 3 + 0x6261 ? "ok" : "WRONG");
		if (r != x * 3 + 0x6261) ERR_EXIT("wrong answer\n");
	}
#endif
	if (mtk_recv32(io) != 0x444f4e45) ERR_EXIT("no DONE\n");
	printf("[4/4] SUCCESS: your own code ran on the phone. Unplug it and pull the battery to go back to normal.\n");
	usbio_free(io); libusb_exit(NULL);
	return 0;
}
