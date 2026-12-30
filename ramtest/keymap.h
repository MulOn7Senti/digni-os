// Digni Flip key map, measured on the phone 2026-12-29 with keytest. A cleared bit = pressed.
// X(name, register 1-5 (0xA00D0000 + 4*reg), bit)
#define DIGNI_KEYS(X) \
	X(SOFT_L,5,8) X(SOFT_R,3,10) X(UP,2,11) X(DOWN,5,6) X(LEFT,5,3) X(RIGHT,3,8) X(OK,1,12) X(CALL,3,5) \
	X(CAMERA,5,5) X(MAIL,5,2) X(MUSIC,4,15) \
	X(1,4,6) X(2,4,3) X(3,4,0) X(4,3,7) X(5,3,4) X(6,3,1) X(7,2,8) X(8,2,5) X(9,2,2) X(STAR,1,9) X(0,1,6) X(HASH,1,3) \
	X(OUT_CALL,2,9) X(OUT_END,2,6) X(VOL_UP,4,7) X(VOL_DOWN,4,10) X(TORCH,4,4)
// Inside red key (hang up / power): not in the matrix. Bit 14 of the 16-bit register 0xA0700A80, 0 = pressed
// (measured with memtest: 1 at rest, 0 while held, 1 after release).
#define DIGNI_RED_PRESSED() (!(*(volatile unsigned short *)0xA0700A80u & 0x4000u))
