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
static uint8_t *fl; static int wel, busy; static long erases, progs;
static unsigned csum(const uint8_t *p, int l) { uint32_t c = 0; for (; l >= 2; l -= 2, p += 2) c += p[0] | p[1] << 8; c = (c >> 16) + (c & 0xffff); c += c >> 16; return ~c & 0xffff; }
static void save(void) { if (getenv("SAVE")) { FILE *f = fopen(getenv("SAVE"), "wb"); fwrite(fl, 1, 0x400000, f); fclose(f); } }
static void inrange(uint32_t a, int l) { static uint32_t lo, hi; if (!hi) { lo = getenv("LO") ? strtoul(getenv("LO"), 0, 16) : 0x350000; hi = getenv("HI") ? strtoul(getenv("HI"), 0, 16) : 0x351000; } static uint32_t lo2, hi2; if (getenv("LO2")) { lo2 = strtoul(getenv("LO2"), 0, 16); hi2 = strtoul(getenv("HI2"), 0, 16); } if ((a < lo || a + l > hi) && (a < lo2 || a + l > hi2)) { fprintf(stderr, "FAKE: WRITE OUTSIDE TEST BLOCK %x\n", a); exit(99); } }
static void sfi(uint8_t *m, int ml, int rl) {
	uint32_t a = m[1] << 16 | m[2] << 8 | m[3]; uint8_t r[300] = { 0 }; int i;
	if (busy > 0) busy--;
	if (m[0] == 0x9f) { r[0] = 0xc2; r[1] = 0x25; r[2] = getenv("SMALL") ? 0x15 : 0x36; if (!getenv("SMALL")) r[2] = 0x16; }
	else if (m[0] == 5) r[0] = (getenv("STUCK") && erases + progs ? 1 : busy > 0) | wel << 1;
	else if (m[0] == 6) wel = 1;
	else if (m[0] == 3) { if (busy > 0) exit(98); memcpy(r, fl + a, rl); }
	else if (m[0] == 2) { if (!wel || busy > 0) exit(97); inrange(a, ml - 4); if ((a & 255) + ml - 4 > 256) exit(96); if (!getenv("PROTECT")) for (i = 4; i < ml; i++) fl[a + i - 4] &= m[i]; if (getenv("FLAKY") && progs == 5) fl[a] ^= 1; if (getenv("BADB") && m[4] == 0x4d && a == 0xa000 && progs < 200) fl[a + 9] = 0; wel = 0; busy = 2; progs++; }
	else if (m[0] == 0x20) { if (!wel || busy > 0) exit(95); inrange(a, 4096); memset(fl + a, 255, 4096); if (getenv("CUT") && erases + 1 >= atoi(getenv("CUT"))) save(), exit(90); if (getenv("CORRUPT")) fl[0x12345] ^= 1; wel = 0; busy = 3; erases++; }
	else exit(94);
	i = rl; if (i & 1) r[i++] = 0; unsigned c = csum(r, i); r[i++] = c; r[i++] = c >> 8; memcpy(q + ql, r, i); ql += i;
}
static void byte(uint8_t c) {
	in[n++] = c;
	if (jumped) {
	if (!fl) { FILE *f = fopen(getenv("DUMP"), "rb"); fl = malloc(0x400000); if (fread(fl, 1, 0x400000, f) != 0x400000) exit(93); atexit(save); if (getenv("OTHER")) fl[0x20000] ^= 1; if (getenv("USED")) fl[0x350010] = 0; }
	if (in[0] == 0xd1) { o(c, 1); if (n == 9) { uint32_t a = r32(1), k = r32(5); o(0, 2); if (a == 0xa0510000) o(2, 4); else while (k--) { o(fl[a] | fl[a+1] << 8 | fl[a+2] << 16 | (uint32_t)fl[a+3] << 24, 4); a += 4; } o(0, 2); n = 0; } return; }
	if (in[0] == 0x55) { if (n == 1) o(c, 1); if (n >= 5) { int ml = (in[1] | in[2] << 8) & 0x7fff, rl = in[3] | in[4] << 8, m2 = (ml + 3) & ~1; if (n == 5 + m2) { if (csum(in + 1, 4 + m2)) exit(92); n = 0; uint8_t m[300]; memcpy(m, in + 5, ml); sfi(m, ml, rl); } } return; }
	fprintf(stderr, "FAKE: bad payload cmd %02x\n", in[0]); exit(91); }
	if (0) { if (n == 4) { o(r32(0) * 3 + 0x6261, 4); n = 0; if (++rounds == 4) o(0x444f4e45, 4); } return; }
	if (st < 4) { o(c ^ 0xff, 1); st++; n = 0; return; }
	switch (in[0]) {
	case 0xa2: o(c, 1); if (n == 9) { o(getenv("BADCHIP") ? 0x6260 : ids[(r32(1) & 15) / 4], 2); n = 0; } break;
	case 0xd2: o(c, 1); if (n == 5 && r32(1) != 0xa0030000) { fprintf(stderr, "FAKE: unexpected write %x\n", r32(1)); exit(9); }
		if (n == 9 || n == 11) o(0, 2);
		if (n == 11) n = 0;
		break;
	case 0xd7: if (n <= 13) o(c, 1);
		if (n == 13) { size = r32(5); o(0, 2); if (r32(1) != 0x70008000) exit(8); }
		if (n > 13 && (uint32_t)n == 13 + size) { uint32_t i, k = 0; for (i = 0; i < size; i++) k ^= in[13 + i] << (i & 1 ? 8 : 0); o(k, 2); o(0, 2); n = 0; } break;
	case 0xd5: o(c, 1); if (n == 5) { o(0, 2); jumped = 1; n = 0;  } break;
	default: fprintf(stderr, "FAKE: forbidden command %02x\n", in[0]); exit(9);
	}
}
int libusb_bulk_transfer(libusb_device_handle *h, unsigned char e, unsigned char *d, int l, int *r, unsigned t) {
	(void)h; (void)t;
	if (e & 0x80) { if (!ql) return LIBUSB_ERROR_TIMEOUT; *r = ql < l ? ql : l; memcpy(d, q, *r); memmove(q, q + *r, ql - *r); ql -= *r; }
	else { for (int i = 0; i < l; i++) byte(d[i]); *r = l; }
	return 0;
}
