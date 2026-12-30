/* Receives the menu program into on-chip RAM at 0x70006800, checks it, starts it. */
#include "digni_usb.h"
void stage1_main(void) {
	usbio_t *io = find_usbio();
	uint32_t *p = (uint32_t*)0x70006800, n, sum = 0;
	io->send32(0x44494731, 1);		/* "DIG1" */
	n = io->recv32();
	if (n > 0x4500 / 4) for (;;);
	while (n--) { uint32_t w = io->recv32(); *p++ = w; sum = (sum << 1 | sum >> 31) ^ w; }
	io->send32(sum, 1);
	if (io->recv32() == 0x474f2121) ((void (*)(void))0x70006800)();	/* "GO!!" */
	for (;;);
}
