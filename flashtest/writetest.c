// Harmless flash test for the Digni Flip: writes a pattern to ONE empty 4 KB block, reads it back, erases it again.
// Every erase and program goes through guard(), which refuses anything outside 0x350000-0x350fff.
#define main static mtk_dump_main
#include "../mediatek_flash/mtk_dump.c"
#undef main
#define BLOCK 0x350000u
#define SYS_END 0x3a9000u                 // everything below is firmware or empty; above is the owner's data

static void guard(uint32_t a, uint32_t n) { if (a < BLOCK || n > 0x1000 || a + n > BLOCK + 0x1000) ERR_EXIT("REFUSED: address %06x is outside the test block\n", a); }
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
static uint32_t compare_system(usbio_t *io, const uint8_t *ref, const char *label) {
	uint32_t off, i, bad = 0, first = 0;
	for (off = 0; off < SYS_END; off += 1024) {
		mtk_echo8(io, CMD_READ32); mtk_echo32(io, off); mtk_echo32(io, 256); mtk_status(io);
		if (usb_recv(io, 1024) != 1024) ERR_EXIT("read stopped at %06x\n", off);
		for (i = 0; i < 1024; i += 4) { uint32_t v = READ32_BE(io->buf + i); if (v != (uint32_t)(READ32_LE(ref + off + i)) && !bad++) first = off + i; }
		mtk_status(io);
		if (!(off & 0x1ffff) || off + 1024 >= SYS_END) printf("\r%s: %u%% ", label, (unsigned)((uint64_t)(off + 1024) * 100 / SYS_END));
	}
	if (bad) printf("- %u differences, first at %06x\n", bad, first); else printf("- identical to the backup\n");
	return bad;
}
int main(int argc, char **argv) {
	libusb_device_handle *dev; usbio_t *io; uint8_t *ref, *p, b[0x1000], pat[0x1000]; size_t n; int wait = 240; uint32_t i, hw; unsigned id; char ans[32];
	if (argc != 3) ERR_EXIT("usage: writetest payload.bin dump1.bin\n");
	p = loadfile(argv[1], &n); if (!p || !n || n > 0x2000) ERR_EXIT("bad payload\n");
	free(p);
	ref = loadfile(argv[2], &n); if (!ref || n != 0x400000 || memcmp(ref, "SF_BOOT", 7)) ERR_EXIT("bad backup file\n");
	for (i = 0; i < 0x1000; i++) if (ref[BLOCK + i] != 0xff) ERR_EXIT("the test block is not empty in the backup\n");
	for (i = 0; i < 0x1000; i++) pat[i] = (uint8_t)(i * 7 + (i >> 8) * 31 + 5);
	setvbuf(stdout, NULL, _IONBF, 0);
	if (libusb_init(NULL) < 0) ERR_EXIT("libusb_init failed\n");
	printf("Waiting for the phone (120 s). Plug it in now.\n");
	while (!(dev = libusb_open_device_with_vid_pid(NULL, 0x0e8d, 0x0003))) { if (!wait--) ERR_EXIT("phone did not appear\n"); usleep(500000); }
	io = usbio_init(dev, 0); io->timeout = 5000;
	if (!mtk_handshake(io)) ERR_EXIT("phone is mid-session: pull its battery and start again\n");
	mtk_echo8(io, CMD_LEGACY_READ); mtk_echo32(io, 0x80000008); mtk_echo32(io, 1); hw = mtk_recv16(io);
	if (hw != 0x6261) ERR_EXIT("not an MT6261, stopping\n");
	mtk_write16(io, 0xa0030000, 0x2200);
	mtk_send_da(io, argv[1], 0x70008000, 0); mtk_echo8(io, CMD_JUMP_DA); mtk_echo32(io, 0x70008000); mtk_status(io);
	{ uint8_t m[] = { 0x9f }; sfi_cmd(io, 0, m, 1, 3); id = io->buf[0] << 16 | io->buf[1] << 8 | io->buf[2]; }
	printf("[1/6] Flash chip %06x, status %02x\n", id, sfi_read_status(io));
	if ((id & 0xff) != 0x16 || id >> 16 == 0 || id >> 16 == 0xff) ERR_EXIT("not the expected 4 MB flash chip, stopping. Nothing was written.\n");
	{ uint32_t v = mtk_read32(io, 0xa0510000); if (!(v & 2)) mtk_write32(io, 0xa0510000, v | 2); }
	if (compare_system(io, ref, "[2/6] Checking the phone against the backup")) ERR_EXIT("This phone does not match the backup, stopping. Nothing was written.\n");
	sfi_read(io, BLOCK, b, 0x1000);
	for (i = 0; i < 0x1000; i++) if (b[i] != 0xff) ERR_EXIT("the test block is not empty, stopping. Nothing was written.\n");
	printf("[3/6] The test block (4 KB at %06x) is empty.\n      Type WRITE to write a test pattern there and erase it again, anything else to stop: ", BLOCK);
	if (!fgets(ans, sizeof(ans), stdin) || strcmp(ans, "WRITE\n")) ERR_EXIT("Stopped. Nothing was written.\n");
	for (i = 0; i < 0x1000; i += 128) program(io, BLOCK + i, pat + i, 128);
	sfi_read(io, BLOCK, b, 0x1000);
	printf("[4/6] Writing: %s\n", memcmp(b, pat, 0x1000) ? "FAILED, pattern did not read back" : "works, pattern reads back correctly"); hw = !!memcmp(b, pat, 0x1000);
	erase4k(io, BLOCK); sfi_read(io, BLOCK, b, 0x1000);
	for (i = 0; i < 0x1000 && b[i] == 0xff; i++);
	printf("[5/6] Erasing: %s\n", i < 0x1000 ? "FAILED, block is not empty" : "works, block is empty again"); hw |= i < 0x1000;
	hw |= !!compare_system(io, ref, "[6/6] Checking everything again");
	printf(hw ? "PROBLEM: see above. Do not write anything else.\n" : "SUCCESS: writing and erasing work, and the phone is exactly as before.\n");
	usbio_free(io); libusb_exit(NULL);
	return hw;
}
