// Starts the Digni Flip menu from RAM and shows its log. Reuses the USB code of mtk_dump.c, no flash functions.
// usage: menu stage1.bin loader_shell.bin [program.elf]   (the .elf is only sent if the menu asks for a USB upload)
#define main static mtk_dump_main
#include "../../mediatek_flash/mtk_dump.c"
#undef main

static uint8_t *load(const char *fn, size_t max, size_t *n) {
	uint8_t *m = loadfile(fn, n);
	if (!m || !*n || *n > max) ERR_EXIT("cannot use %s\n", fn);
	return m;
}
static void put32(usbio_t *io, uint32_t x) { uint8_t b[4]; WRITE32_BE(b, x); usb_send(io, b, 4); }

int main(int argc, char **argv) {
	libusb_device_handle *dev; usbio_t *io; size_t n1, n2, n3 = 0, i; int wait = 240, sent = 0;
	uint32_t sum = 0, hw; uint8_t *m1, *m2, *m3 = NULL; char line[256] = "", done[256] = ""; size_t len = 0;
	if (argc < 3 || argc > 4) ERR_EXIT("usage: menu stage1.bin loader_shell.bin [program.elf]\n");
	m1 = load(argv[1], 0x200, &n1); m2 = load(argv[2], 0x4500 - 4, &n2); (void)m1;
	if (argc == 4) m3 = load(argv[3], 0x1f0000, &n3);
	setvbuf(stdout, NULL, _IONBF, 0);
	if (libusb_init(NULL) < 0) ERR_EXIT("libusb_init failed\n");
	printf("Waiting for the phone (120 s). Plug it in now, same way as before.\n");
	while (!(dev = libusb_open_device_with_vid_pid(NULL, 0x0e8d, 0x0003))) {
		if (!wait--) ERR_EXIT("phone did not appear\n");
		usleep(500000);
	}
	io = usbio_init(dev, 0); io->timeout = 5000;
	if (!mtk_handshake(io)) ERR_EXIT("phone is mid-session: pull its battery and start again\n");
	mtk_echo8(io, CMD_LEGACY_READ); mtk_echo32(io, 0x80000008); mtk_echo32(io, 1); hw = mtk_recv16(io);
	if (hw != 0x6261) ERR_EXIT("not an MT6261 (%04x), stopping\n", hw);
	mtk_write16(io, 0xa0030000, 0x2200);          // pause the watchdog until power-off
	mtk_send_da(io, argv[1], 0x70009000, 0);
	mtk_echo8(io, CMD_JUMP_DA); mtk_echo32(io, 0x70009000); mtk_status(io);
	if (mtk_recv32(io) != 0x44494731) ERR_EXIT("first stage did not answer\n");
	printf("First stage running, sending the menu (%u bytes)...\n", (unsigned)n2);
	n2 = (n2 + 3) / 4; m2 = realloc(m2, n2 * 4 + 4);
	{
		uint8_t *be = malloc(n2 * 4);
		for (i = 0; i < n2; i++) { uint32_t w = READ32_LE(m2 + i * 4); WRITE32_BE(be + i * 4, w); sum = (sum << 1 | sum >> 31) ^ w; }
		put32(io, n2); mtk_send_long(io, be, n2 * 4); free(be);
	}
	if (mtk_recv32(io) != sum) ERR_EXIT("the menu arrived damaged, not starting it\n");
	put32(io, 0x474f2121);
	printf("Menu started. Its log follows; press Ctrl+C to stop watching.\n");
	io->timeout = 300;
	for (;;) {
		if (usb_recv(io, 1) != 1) continue;
		if (io->buf[0] != '\r') putchar(io->buf[0]);
		if (io->buf[0] == '\n') { memcpy(done, line, sizeof(done)); len = 0; } else if (len < sizeof(line) - 1) line[len++] = io->buf[0];
		line[len] = 0;
		// Only send when the phone has finished a whole line: it cannot listen while it is still printing.
		if (io->buf[0] != '\n') continue;
		if (sent == 1 && strstr(done, "receiving ELF")) {
			size_t off, k; sent = 2; io->timeout = 10000;
			for (off = 0; off < n3; off += k) {
				k = n3 - off > 1024 ? 1024 : n3 - off; usb_send(io, m3 + off, (int)k);
				if (off / 32768 != (off + k) / 32768 || off + k == n3) printf("\rsent %u of %u KB ", (unsigned)((off + k) / 1024), (unsigned)(n3 / 1024));
			}
			putchar('\n'); io->timeout = 300; continue;
		}
		if (!sent && strstr(done, "READY: ")) {
			uint8_t b[4]; sent = 1;
			if (!m3) { printf("\n(no program given for USB upload; pull the battery to leave)\n"); continue; }
			WRITE32_LE(b, (uint32_t)n3); usb_send(io, b, 4);
		}
	}
}
