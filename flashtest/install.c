// Digni Flip installer. Each mode may touch only its own flash range (guard), and always reads back and compares.
//   menu     store the menu in the empty area 0x348000-0x34cfff      (the phone starts exactly as before)
//   start    make the start button at power-on open it: 4 KB block at 0x00a000  (3 bytes really change)
//   restore  put the original 0x00a000 block back
//   upgrade  restore + menu + start in one go, for a new start-up check
//   remove   erase the menu area again (refused while "start" is active)
#define main static mtk_dump_main
#include "../mediatek_flash/mtk_dump.c"
#undef main
#define A_LO 0x348000u
#define B_LO 0x00a000u
#define SYS_END 0x3a9000u
static uint32_t g_lo, g_hi;
static void guard(uint32_t a, uint32_t n) { if (!g_hi || a < g_lo || n > 0x1000 || a + n > g_hi) ERR_EXIT("REFUSED: address %06x is not allowed in this mode\n", a); }
static void ready(usbio_t *io, unsigned mask, unsigned val, const char *what) {
	for (int i = 0; i < 4000; i++) { if ((sfi_read_status(io) & mask) == val) return; usleep(500); }
	ERR_EXIT("STOPPED: the flash chip did not respond during %s. Pull the battery.\n", what);
}
static void enable(usbio_t *io) { uint8_t m[] = { 0x06 }; ready(io, 1, 0, "waiting"); sfi_cmd(io, 0, m, 1, 0); ready(io, 2, 2, "write enable"); }
static void erase4k(usbio_t *io, uint32_t a) { guard(a, 0x1000); if (a & 0xfff) ERR_EXIT("bad erase\n"); enable(io); sfi_cmd_addr(io, 0x20, a, 3, 0); ready(io, 3, 0, "erase"); }
static void program(usbio_t *io, uint32_t a, const uint8_t *s, unsigned n) {   // n = 128, never crosses a 256-byte page
	uint8_t m[132]; guard(a, n); if ((a & 127) || n != 128) ERR_EXIT("bad program\n");
	m[0] = 0x02; m[1] = a >> 16; m[2] = a >> 8; m[3] = a; memcpy(m + 4, s, n);
	enable(io); sfi_cmd(io, 0, m, 4 + n, 0); ready(io, 3, 0, "write");
}
static uint8_t *now;
static void read_system(usbio_t *io, const char *label) {
	uint32_t off, i;
	for (off = 0; off < SYS_END; off += 1024) {
		mtk_echo8(io, CMD_READ32); mtk_echo32(io, off); mtk_echo32(io, 256); mtk_status(io);
		if (usb_recv(io, 1024) != 1024) ERR_EXIT("read stopped at %06x\n", off);
		for (i = 0; i < 1024; i += 4) { uint32_t v = READ32_BE(io->buf + i); WRITE32_LE(now + off + i, v); }
		mtk_status(io);
		if (!(off & 0x1ffff) || off + 1024 >= SYS_END) printf("\r%s: %u%% ", label, (unsigned)((uint64_t)(off + 1024) * 100 / SYS_END));
	}
	printf("\n");
}
static int blank(const uint8_t *p, size_t n) { while (n--) if (*p++ != 0xff) return 0; return 1; }
static int others_ok(const uint8_t *ref, size_t na) {   // everything except the two places must equal the backup
	for (uint32_t i = 0; i < SYS_END; i++) {
		if ((i >= A_LO && i < A_LO + na) || (i >= B_LO && i < B_LO + 0x1000)) continue;
		if (now[i] != ref[i]) { printf("difference at %06x\n", i); return 0; }
	}
	return 1;
}
static int put(usbio_t *io, uint32_t addr, const uint8_t *data, uint32_t n) {   // returns 1 when it reads back right
	static uint8_t b[0x1000]; uint32_t o, i; int t, ok;
	for (o = 0; o < n; o += 0x1000) {
		for (t = ok = 0; t < 3 && !ok; t++) {
			sfi_read(io, addr + o, b, 0x1000);
			if (!memcmp(b, data + o, 0x1000)) { ok = 1; break; }
			if (!blank(b, 0x1000)) erase4k(io, addr + o);
			for (i = 0; i < 0x1000; i += 128) if (!blank(data + o + i, 128)) program(io, addr + o + i, data + o + i, 128);
			sfi_read(io, addr + o, b, 0x1000); ok = !memcmp(b, data + o, 0x1000);
		}
		printf("  block %06x %s\n", addr + o, ok ? "ok" : "FAILED"); if (!ok) return 0;
	}
	return 1;
}
int main(int argc, char **argv) {
	libusb_device_handle *dev; usbio_t *io; uint8_t *ref, *p, *A, *B, *B0, *ff; size_t n, na, nb, n0; int wait = 240, mode = -1, i, ok, a_ok, a_blank, b_orig, b_new; uint32_t hw; unsigned id; char ans[32];
	static const char *const names[] = { "menu", "start", "restore", "remove", "upgrade" }, *const words[] = { "INSTALL", "START", "RESTORE", "REMOVE", "UPGRADE" };
	static const char *const what[] = { "store this version of the menu. How the phone starts does not change", "change how the phone starts: the start button held at power-on opens the menu", "put the original start-up block back", "erase the stored menu", "switch the start button off, store the new version, and switch it on again" };
	if (argc == 2) for (i = 0; i < 5; i++) if (!strcmp(argv[1], names[i])) mode = i;
	if (mode < 0) ERR_EXIT("usage: install menu | start | restore | remove | upgrade\n");
	p = loadfile("payload.bin", &n); ref = loadfile("../dumps/dump1.bin", &n0);
	A = loadfile("../digni/boot/A_menu_at_0x348000.bin", &na); B = loadfile("../digni/boot/B_start_at_0x00a000.bin", &nb);
	if (!p || !n || n > 0x2000 || !ref || n0 != 0x400000 || memcmp(ref, "SF_BOOT", 7) || !A || !na || (na & 0xfff) || na != 0x5000 || !B || nb != 0x1000) ERR_EXIT("a needed file is missing or wrong (run this inside the flashtest folder)\n");
	B0 = ref + B_LO; for (i = 0, ok = 1; i < 0x1000; i++) if (B[i] != B0[i] && (i < 0x5d0 || i > 0x5d3)) ok = 0;
	if (!ok || !memcmp(B, B0, 0x1000) || !blank(ref + A_LO, na)) ERR_EXIT("the image files do not fit this backup\n");
	now = malloc(SYS_END + 1024); ff = malloc(na); memset(ff, 0xff, na); setvbuf(stdout, NULL, _IONBF, 0);
	if (libusb_init(NULL) < 0) ERR_EXIT("libusb_init failed\n");
	printf("Waiting for the phone (120 s). Plug it in now, switched off.\n");
	while (!(dev = libusb_open_device_with_vid_pid(NULL, 0x0e8d, 0x0003))) { if (!wait--) ERR_EXIT("phone did not appear\n"); usleep(500000); }
	io = usbio_init(dev, 0); io->timeout = 5000;
	if (!mtk_handshake(io)) ERR_EXIT("phone is mid-session: pull its battery and start again\n");
	mtk_echo8(io, CMD_LEGACY_READ); mtk_echo32(io, 0x80000008); mtk_echo32(io, 1); hw = mtk_recv16(io);
	if (hw != 0x6261) ERR_EXIT("not an MT6261, stopping\n");
	mtk_write16(io, 0xa0030000, 0x2200);
	mtk_send_da(io, "payload.bin", 0x70008000, 0); mtk_echo8(io, CMD_JUMP_DA); mtk_echo32(io, 0x70008000); mtk_status(io);
	{ uint8_t m[] = { 0x9f }; sfi_cmd(io, 0, m, 1, 3); id = io->buf[0] << 16 | io->buf[1] << 8 | io->buf[2]; }
	if ((id & 0xff) != 0x16 || id >> 16 == 0 || id >> 16 == 0xff) ERR_EXIT("not the expected flash chip (%06x). Nothing was written.\n", id);
	{ uint32_t v = mtk_read32(io, 0xa0510000); if (!(v & 2)) mtk_write32(io, 0xa0510000, v | 2); }
	read_system(io, "[1/4] Reading the phone");
	a_ok = !memcmp(now + A_LO, A, na); a_blank = blank(now + A_LO, na); b_orig = !memcmp(now + B_LO, B0, 0x1000); b_new = !memcmp(now + B_LO, B, 0x1000);
	printf("[2/4] Menu area: %s. Start-up: %s.\n", a_ok ? "this menu is stored" : a_blank ? "empty" : "other contents", b_orig ? "original" : b_new ? "the start button opens the menu" : "damaged or unknown");
	if (!others_ok(ref, na)) ERR_EXIT("The rest of the firmware does not match the backup, stopping. Nothing was written.\n");
	if (mode != 2 && !b_orig && !b_new) ERR_EXIT("The start-up block is damaged. Run: install restore\n");
	if (mode == 0 && !b_orig && memcmp(now + A_LO, A, 0x1000)) ERR_EXIT("The start-up check itself would change. Run install restore first, then install menu, then install start.\n");
	if (mode == 1 && !a_ok) ERR_EXIT("The menu is not stored yet. Run: install menu\n");
	if (mode == 3 && !b_orig) ERR_EXIT("The start button still opens the menu. Run: install restore\n");
	if ((mode == 0 && a_ok) || (mode == 1 && b_new) || (mode == 2 && b_orig) || (mode == 3 && a_blank) || (mode == 4 && a_ok && b_new)) { printf("Already done, nothing to write.\n"); return 0; }
	printf("[3/4] This will %s.\n      Type %s to do it, anything else to stop: ", what[mode], words[mode]);
	if (!fgets(ans, sizeof(ans), stdin) || (ans[strcspn(ans, "\n")] = 0, strcmp(ans, words[mode]))) ERR_EXIT("Stopped. Nothing was written.\n");
	printf("\n      Do NOT unplug the phone now.\n");
	if (mode == 4) {                           // the phone starts normally at every point except during the two short 4 KB writes
		printf("  1. start button off\n"); g_lo = B_LO; g_hi = B_LO + 0x1000; ok = put(io, B_LO, B0, 0x1000);
		if (ok) { printf("  2. new version\n"); g_lo = A_LO; g_hi = A_LO + (uint32_t)na; ok = put(io, A_LO, A, (uint32_t)na); }
		if (ok) { printf("  3. start button on\n"); g_lo = B_LO; g_hi = B_LO + 0x1000; ok = put(io, B_LO, B, 0x1000); if (!ok) put(io, B_LO, B0, 0x1000); }
	} else if (mode == 0 && b_new) {              // start-up is active: update the menu only, never its start-up check
		g_lo = A_LO + 0x1000; g_hi = A_LO + (uint32_t)na; ok = put(io, A_LO + 0x1000, A + 0x1000, (uint32_t)na - 0x1000);
	} else if (mode == 0 || mode == 3) { g_lo = A_LO; g_hi = A_LO + (uint32_t)na; ok = put(io, A_LO, mode ? ff : A, (uint32_t)na); }
	else {
		g_lo = B_LO; g_hi = B_LO + 0x1000; ok = put(io, B_LO, mode == 1 ? B : B0, 0x1000);
		if (!ok && mode == 1) { printf("Putting the original back...\n"); if (put(io, B_LO, B0, 0x1000)) printf("The original start-up block is back.\n"); }
	}
	g_hi = 0;                                  // nothing may be written after this point
	read_system(io, "[4/4] Checking everything");
	ok = ok && others_ok(ref, na) && !memcmp(now + A_LO, mode == 3 ? ff : A, mode == 2 ? 0 : na) && !memcmp(now + B_LO, mode == 1 || mode == 4 ? B : mode == 0 && b_new ? B : B0, 0x1000);
	if (!ok && mode == 0 && b_new) printf("The start-up code was not touched: the phone still starts normally. Run install menu again.\n");
	printf(ok ? "SUCCESS: done, and everything else is unchanged.\n" : "PROBLEM: do not unplug yet if you can avoid it. Run install restore, and paste this output.\n");
	usbio_free(io); libusb_exit(NULL);
	return !ok;
}
