/* USB through the boot ROM's own function table, found at run time (method proven on this phone by ramtest). */
#ifndef DIGNI_USB_H
#define DIGNI_USB_H
#include <stdint.h>
typedef struct {
	int unknown[4];
	int (*recv8)(void);  int (*send8)(int, int);
	int (*recv16)(void); int (*send16)(int, int);
	int (*recv32)(void); int (*send32)(int, int);
	int (*recv_buf)(void*, int, int); int (*send_buf)(void*, int, int);
} usbio_t;
static usbio_t *find_usbio(void) {
	const volatile uint32_t *p = (const uint32_t*)0xfff00000, *end = p + 0x10000 / 4 - 1;
	for (; p < end; p++) {
		uint32_t a = p[0], b = p[1];
		if (a >> 16 == 0xfff0 && b - a == 48 && (uint32_t)p - b == 48) return (usbio_t*)b;
	}
	for (;;);
}
#endif
