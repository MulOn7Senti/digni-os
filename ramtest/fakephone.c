// Simulated phone: replaces libusb so the PC side can be tested offline.
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <libusb-1.0/libusb.h>
static uint8_t q[8192], in[8192]; static int ql, n, st, jumped, rounds; static uint32_t size;
static void o(uint32_t v, int b) { while (b--) q[ql++] = v >> (8 * b); }
static uint32_t r32(int p) { return in[p] << 24 | in[p+1] << 16 | in[p+2] << 8 | in[p+3]; }
static const int ids[] = { 0xcb01, 1, 0x6261, 0x8000 };
static struct libusb_endpoint_descriptor ep[2] = {{ .bEndpointAddress = 0x81, .bmAttributes = 2 }, { .bEndpointAddress = 1, .bmAttributes = 2 }};
static struct libusb_interface_descriptor id = { .bNumEndpoints = 2, .endpoint = ep };
static struct libusb_interface itf = { &id, 1 }; static struct libusb_config_descriptor cfg = { .bNumInterfaces = 1, .interface = &itf };
int libusb_init(libusb_context **c) { (void)c; return 0; }  void libusb_exit(libusb_context *c) { (void)c; }
const char *libusb_error_name(int e) { (void)e; return "err"; }
libusb_device_handle *libusb_open_device_with_vid_pid(libusb_context *c, uint16_t v, uint16_t p) { (void)c; return v == 0xe8d && p == 3 ? (void*)1 : 0; }
void libusb_close(libusb_device_handle *h) { (void)h; }  libusb_device *libusb_get_device(libusb_device_handle *h) { return (void*)h; }
int libusb_get_config_descriptor(libusb_device *d, uint8_t i, struct libusb_config_descriptor **c) { (void)d; (void)i; *c = &cfg; return 0; }
void libusb_free_config_descriptor(struct libusb_config_descriptor *c) { (void)c; }
int libusb_kernel_driver_active(libusb_device_handle *h, int i) { (void)h; (void)i; return 0; }
int libusb_detach_kernel_driver(libusb_device_handle *h, int i) { (void)h; (void)i; return 0; }
int libusb_claim_interface(libusb_device_handle *h, int i) { (void)h; (void)i; return 0; }
int libusb_control_transfer(libusb_device_handle *h, uint8_t a, uint8_t b, uint16_t c, uint16_t d, unsigned char *e, uint16_t f, unsigned g) { (void)h;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g; return -1; }
static void byte(uint8_t c) {
	in[n++] = c;
#ifdef HEALTH
	if (jumped) { static int ld; if (n == 4) { uint32_t x = r32(0), op = x & 255, a = x >> 8; n = 0; if (!x) o(0x444f4e45, 4); else if (op == 2) o((a ? a * 1000 : 3712) - (ld ? 85 : 0), 4); else if (op == 3) o(a == 20 ? 0xa357 : a == 21 ? 0x67d2 : a, 4); else if (op == 4) { ld = a; o(4, 4); } else if (op == 1 || op == 5) o(op, 4); else exit(9); } return; }
#endif
#ifdef SENSE
	if (jumped) { static int snaps; if (n == 4) { uint32_t x = r32(0), op = x & 255; int i; n = 0; if (!x) o(0x444f4e45, 4); else if (op == 1) { o(0x00001234, 4); o(0, 4); } else if (op == 4) { setenv("ADCOK", "1", 1); o(4, 4); }
		else if (op == 2) o(getenv("ADCOK") ? ((x >> 8) < 5 ? 730 * 32 + 5 : 0) : 0, 4);
		else if (op == 3) { int closed = !getenv("NOFLIP") && snaps / 12 & 1; for (i = 0; i < 121; i++) o(i == 0 ? (closed ? 0x0400 : 0) : i == 20 ? rand() & 0xffff : 0x5555, 2); snaps++; } else exit(9); } return; }
#endif
#ifdef OUTER
	if (jumped) { if (n == 4) { uint32_t x = r32(0); n = 0; if (!x) o(0x444f4e45, 4); else if (x == 1) o(getenv("PID") ? strtoul(getenv("PID"), 0, 16) : 0x9106, 4); else if ((x & 255) == 2 && x >> 8 < 3) o(2, 4); else exit(9); } return; }
#endif
#ifdef PINS
	if (jumped) { static uint32_t out; if (n == 4) { uint32_t x = r32(0), p = x >> 8 & 255, on = x & 255; n = 0; if (!x) { if (out) { fprintf(stderr, "FAKE: left on\n"); exit(9); } o(0x444f4e45, 4); return; }
		if (x >> 16 != 0x5049 || on > 2 || (p != 0 && p != 2 && p != 3 && p != 8)) exit(9); out = on == 1 ? out | 1u << p : out & ~(1u << p); if (out & (out - 1)) { fprintf(stderr, "FAKE: two at once\n"); exit(9); } o(out, 4); } return; }
#endif
#ifdef BOOTTEST
	if (jumped) { static int k; if (n == 4) { uint32_t x = r32(0); n = 0; if (x != 1) exit(9); k++; int held = !getenv("NOKEY") && k > 5; o(held, 4); if (held && getenv("EARLY")) o(0x4e4f, 4); } return; }
#endif
#ifdef KEYS
	if (jumped) { static int t; static char scr[20][16]; if (n == 4) { uint32_t x = r32(0), op = x >> 28; n = 0;
		if (!x) { o(0x444f4e45, 4); return; }
		if (op == 1) o(1, 4);
		else if (op == 2) { t++; int k = t / 6; int press = t > 6 && t % 6 >= 3 && k != 4; for (int i = 0; i < 5; i++) o(press && i == k % 5 ? 0xffff & ~(1 << k % 16) : 0xffff, 2); }
		else if (op == 6) { o(!getenv("NOMEM"), 4); o(3, 4); }
		else if (op == 7) { if (getenv("NOMEM")) { fprintf(stderr, "FAKE: write without RAM\n"); exit(9); } o(getenv("BADMEM") ? 5 : 0, 4); o(0x1234, 4); o(0xbad, 4); }
		else if (op == 8) { static int s; s++; int down = s > 125 && s < 150; for (int i = 0; i < 16; i++) o((x & 15) == 1 && i == 2 ? (down ? 0x10 : 0x30) : (x & 15) == 7 && i == 3 ? s & 0xff : 7, 2); }
		else if (op == 5) { o(0x858552, 4); o(0x9306, 4); o(0x9341, 4); }
		else if (op == 3) { for (uint32_t r = x >> 8 & 31; r < (x & 31); r++) memset(scr[r], 0, 16); o(3, 4); }
		else if (op == 4) { int c = x >> 20 & 15, r = x >> 12 & 31; if (c > 14 || r > 19) { fprintf(stderr, "FAKE: off screen\n"); exit(9); }
			scr[r][c] = x & 127; if (getenv("SHOWSCR")) fprintf(stderr, "[%d,%d]%c", r, c, x & 127); o(4, 4); }
		else { fprintf(stderr, "FAKE: bad cmd %x\n", x); exit(9); } } return; }
#endif
#ifdef SCREEN
	if (jumped) { if (n == 4) { uint32_t x = r32(0); n = 0; if (x == 1) o(0x01000048, 4); else if (x == 2) { o(0x858552, 4); o(0x9306, 4); o(0x9341, 4); }
		else if (!x) o(0x444f4e45, 4); else { fprintf(stderr, "FAKE: bad cmd\n"); exit(9); } } return; }
#endif
#ifdef LIGHT
	if (jumped) { static int reg[2]; if (n == 4) { uint32_t x = r32(0); n = 0; int c = (x >> 8 & 255) - 1, l = x & 255;
		if (!x) { if (reg[0] | reg[1]) { fprintf(stderr, "FAKE: light left on\n"); exit(9); } o(0x444f4e45, 4); return; }
		if (x >> 16 != 0x4c49 || c < 0 || c > 1 || l > 4) { fprintf(stderr, "FAKE: bad light cmd %x\n", x); exit(9); }
		reg[c] = l ? (l - 1) << 4 | 9 : 0; o(1 << 16 | reg[c], 4); } return; }
#endif
	if (jumped) { if (n == 4) { o(r32(0) * 3 + 0x6261, 4); n = 0; if (++rounds == 4) o(0x444f4e45, 4); } return; }
	if (st < 4) { o(c ^ 0xff, 1); st++; n = 0; return; }
	switch (in[0]) {
	case 0xa2: o(c, 1); if (n == 9) { o(getenv("BADCHIP") ? 0x6260 : ids[(r32(1) & 15) / 4], 2); n = 0; } break;
	case 0xd2: o(c, 1); if (n == 5 && r32(1) != 0xa0030000) { fprintf(stderr, "FAKE: unexpected write %x\n", r32(1)); exit(9); }
		if (n == 9 || n == 11) o(0, 2);
		if (n == 11) n = 0;
		break;
	case 0xd7: if (n <= 13) o(c, 1);
		if (n == 13) { size = r32(5); o(0, 2); if (r32(1) != 0x70009000) exit(8); }
		if (n > 13 && (uint32_t)n == 13 + size) { uint32_t i, k = 0; for (i = 0; i < size; i++) k ^= in[13 + i] << (i & 1 ? 8 : 0); o(k, 2); o(0, 2); n = 0; } break;
	case 0xd5: o(c, 1); if (n == 5) { o(0, 2); jumped = 1; n = 0; o(0x4449474e, 4); for (int i = 0; i < 4; i++) o(ids[i], 2); o(0x70009000, 4); o(0xd3, 4); o(0xfff0dead, 4);
#ifdef BOOTTEST
		o(!getenv("BADMENU"), 4); o(0xe92d5fff, 4); o(0x4d474944, 4); o(13400, 4);
#endif
		 } break;
	default: fprintf(stderr, "FAKE: forbidden command %02x\n", in[0]); exit(9);
	}
}
int libusb_bulk_transfer(libusb_device_handle *h, unsigned char e, unsigned char *d, int l, int *r, unsigned t) {
	(void)h; (void)t;
	if (e & 0x80) { if (!ql) return LIBUSB_ERROR_TIMEOUT; *r = ql < l ? ql : l; memcpy(d, q, *r); memmove(q, q + *r, ql - *r); ql -= *r; }
	else { for (int i = 0; i < l; i++) byte(d[i]); *r = l; }
	return 0;
}
