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
static int talking; 
static void byte(uint8_t c) {
	in[n++] = c;
	if (jumped) {
	static uint32_t want, sum2; static int ph; if (ph == 0 && n == 4) { want = r32(0); n = 0; ph = 1; if (want > 0x1140) exit(7); return; }
	if (ph == 1 && n == 4) { uint32_t w = r32(0); n = 0; sum2 = (sum2 << 1 | sum2 >> 31) ^ w; if (!--want) { o(getenv("BADSUM") ? 1 : sum2, 4); ph = 2; } return; }
	if (ph == 2 && n == 4) { if (r32(0) != 0x474f2121) exit(6); n = 0; ph = 3; talking = 1; const char *t = "\r\n[stage2] hello\r\n[stage2] READY: send 4-byte little-endian ELF size, then the ELF (max 5 bytes)\r\n"; while (*t) o(*t++, 1); return; }
	if (ph == 3 && n == 4) { want = in[0] | in[1] << 8 | in[2] << 16 | in[3] << 24; n = 0; ph = 4; const char *t = "[stage2] ELF size: 5\r\n[stage2] receiving ELF into PSRAM @0x00010000 ...\r\n"; while (*t) o(*t++, 1); return; }
	if (ph == 4) { n = 0; if (!--want) { const char *t = "GOT ELF\n"; while (*t) o(*t++, 1); ph = 5; } } return; }
	if (0) { if (n == 4) { o(r32(0) * 3 + 0x6261, 4); n = 0; if (++rounds == 4) o(0x444f4e45, 4); } return; }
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
	case 0xd5: o(c, 1); if (n == 5) { o(0, 2); jumped = 1; n = 0; o(0x44494731, 4); } break;
	default: fprintf(stderr, "FAKE: forbidden command %02x\n", in[0]); exit(9);
	}
}
int libusb_bulk_transfer(libusb_device_handle *h, unsigned char e, unsigned char *d, int l, int *r, unsigned t) {
	(void)h; (void)t;
	if (!(e & 0x80) && talking && ql) return LIBUSB_ERROR_TIMEOUT;
	if ((e & 0x80) && talking && l > 1) l = 1;
	if (e & 0x80) { if (!ql) return LIBUSB_ERROR_TIMEOUT; *r = ql < l ? ql : l; memcpy(d, q, *r); memmove(q, q + *r, ql - *r); ql -= *r; }
	else { for (int i = 0; i < l; i++) byte(d[i]); *r = l; }
	return 0;
}
