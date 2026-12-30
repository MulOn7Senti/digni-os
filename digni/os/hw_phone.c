/* Digni Flip hardware layer. Every register used here was tested earlier with ramtest, except the clock (read only)
 * and switching off, which repeats the phone's own code at 0x10004532. */
#include "os.h"
#include "../tools/stage2/fat_ro.h"
#include "outer_tables.h"
#define R16(a) (*(volatile uint16_t *)(a))
#define R32(a) (*(volatile uint32_t *)(a))
static mv_api_t *api; uint16_t *fb; uint8_t *filebuf = (uint8_t *)0x00301000u; uint32_t filebuf_size = 0x7F000u;
#define SHARE 0x00001800u               /* agreed with the menu program: +0 word, +4 path; settings at +0x100 */
#define CAN_RUN 0x324C4744u             /* "DGL2" set by a menu that can start programs for us */
#define PLEASE  0x214E5552u             /* "RUN!" */
extern int bright, wall_style, sleep_s; int32_t app_main_os(void);

uint32_t hw_keys(void)
{
	static const uint8_t m[][3] = { { K_SOFTL, 5, 8 }, { K_SOFTR, 3, 10 }, { K_UP, 2, 11 }, { K_DOWN, 5, 6 }, { K_LEFT, 5, 3 }, { K_RIGHT, 3, 8 }, { K_OK, 1, 12 }, { K_CALL, 3, 5 }, { K_CAM, 5, 5 }, { K_MAIL, 5, 2 }, { K_MUSIC, 4, 15 },
		{ K_1, 4, 6 }, { K_2, 4, 3 }, { K_3, 4, 0 }, { K_4, 3, 7 }, { K_5, 3, 4 }, { K_6, 3, 1 }, { K_7, 2, 8 }, { K_8, 2, 5 }, { K_9, 2, 2 }, { K_STAR, 1, 9 }, { K_0, 1, 6 }, { K_HASH, 1, 3 }, { K_VOLUP, 4, 7 }, { K_VOLDN, 4, 10 }, { K_TORCH, 4, 4 }, { K_OUTGREEN, 2, 9 }, { K_OUTRED, 2, 6 } };
	uint32_t r = 0, v[6]; unsigned i;
	for (i = 1; i <= 5; i++) v[i] = ~(uint32_t)R16(0xA00D0000u + 4 * i);
	for (i = 0; i < sizeof m / sizeof *m; i++) if (v[m[i][1]] >> m[i][2] & 1) r |= 1u << m[i][0];
	if (!(R16(0xA0700A80u) & 0x4000u)) r |= 1u << K_RED;
	return r;
}
uint32_t ms(void) { return api->millis(api); }
void wait_ms(uint32_t n) { api->delay_ms(api, n); }
void hw_push(int x, int y, int w, int h)
{
	int i, j;
	if (api->struct_size >= 96) { api->lcd_push(api, x, y, w, h); return; }
	if (w * h > W * H / 2) { api->lcd_flush(api); return; }
#define C(v) R16(0xA0450F80u) = (uint16_t)(v)
#define D(v) R16(0xA0450F90u) = (uint16_t)(v)
	C(0x2A); D(0); D(x); D(0); D(x + w - 1); C(0x2B); D(y >> 8); D(y & 255); D((y + h - 1) >> 8); D((y + h - 1) & 255); C(0x2C);
	for (j = 0; j < h; j++) { const uint16_t *p = fb + (y + j) * W + x; for (i = 0; i < w; i++) { unsigned c = p[i]; D(c >> 8); D(c & 255); } }
}
void hw_light(int l)
{
	uint16_t v = l > 0 ? (uint16_t)(((l > 8 ? 8 : l) - 1) << 4 | 9) : 0;
	R16(0xA0700C00u) |= 1; R16(0xA0700C10u) = (uint16_t)((R16(0xA0700C10u) & ~0x7F) | v); R16(0xA0700C20u) = (uint16_t)((R16(0xA0700C20u) & ~0x7F) | v);
}
/* Pins found with ramtest/lightfind and confirmed by the owner: 3 = flashlight, 2 = small light, 0 = outer screen light. */
void hw_lamp(int n, int on)
{
	static const uint8_t pin[LAMPS] = { 3, 2, 0 }; uint32_t p = pin[n], bit = 1u << p;
	R32(0xA0020300u) = on ? R32(0xA0020300u) | bit : R32(0xA0020300u) & ~bit;
	R32(0xA0020C00u) &= ~(15u << (p * 4)); R32(0xA0020000u) |= bit;
}
/* Flip sensor: pin 52, 0 = closed (found with ramtest/sensetest). Needs its pull-up, which the normal phone sets later than we start. */
int hw_flip_closed(void)
{
	static int set;
	if (!set) { set = 1; R32(0xA0020510u) |= 1u << 20; R32(0xA0020110u) |= 1u << 20; wait_ms(2); }
	return !(R32(0xA0020410u) >> 20 & 1);
}
/* Battery converter, same steps as the phone's ROM (0x10046de0, 0x1000f43c, 0x100278c0). Sensing is only on while reading. */
#define ADC 0xA0790000u
static int adc(int ch)
{
	volatile uint32_t w; uint32_t t; int i, sum = 0;
	for (i = 0; i < 16; i++) {
		R16(ADC + 4) = 0; for (w = 1000; w--;);
		R16(ADC + 4) = (uint16_t)(1u << ch); for (w = 2000; w--;);
		for (t = 0; t < 100000 && (R16(ADC + 12) & 1); t++);
		if (t == 100000) return -1;
		sum += R16(ADC + 16 + 4 * ch) & 0x3FF;
	}
	return sum;                         /* 16 readings */
}
int hw_battery(int *plugged)
{
	uint16_t a28 = R16(0xA0700A28u), c3 = R16(ADC + 12); int v, c;
	R16(0xA0730010u) = 4; R16(0xA0700A28u) = (uint16_t)(a28 | 0x70); R16(ADC + 12) = 0x300; wait_ms(2);
	v = adc(0); c = adc(2);
	R16(ADC + 4) = 0; R16(ADC + 12) = c3; R16(0xA0700A28u) = a28; R16(0xA073000Cu) = 4;
	*plugged = c > 100 * 16;
	return v < 0 ? -1 : v * 350 / 1024; /* 5600 mV / 1024 per step */
}
/* Outer screen, a GC9106 (steps proven with ramtest/outertest). It shares the controller with the main screen, so each
 * use waits for the main picture to finish, selects the outer panel (GPIO1 low) and gives the main one back afterwards. */
#define LC 0xA0450000u
static void o_idle(void) { uint32_t i = 200000; while ((R16(LC) & 1) && --i); for (i = 0; i < 2000; i++) (void)R16(LC); }
static void o_sel(int on)
{
	o_idle();
	if (on) { R32(LC + 0x28) &= ~(1u << 24); R32(LC + 0x2C) |= 1; R32(0xA0020300u) &= ~2u; }
	else { R32(0xA0020300u) |= 2; R32(LC + 0x28) |= 1u << 24; }
}
#define OC(v) R16(LC + 0xFA0) = (uint16_t)(v)
#define OD(v) R16(LC + 0xFB0) = (uint16_t)(v)
int hw_outer_init(void)
{
	const uint8_t *t = gc9106; uint32_t a, b, clk = R32(0xA001011Cu); (void)gc9102; (void)nv3021;
	o_idle(); R32(LC + 0x20) = 0x0022EE44; R32(LC + 0x28) &= ~0x700u;
	R32(0xA001011Cu) = (clk & ~0x70u) | 0x50; o_sel(1); OC(0xDB); a = *(volatile uint8_t *)(LC + 0xFB0); OC(0xDC); b = *(volatile uint8_t *)(LC + 0xFB0); o_sel(0); R32(0xA001011Cu) = clk;
	if ((a << 8 | b) != 0x9106) return 0;
	o_sel(1);
	while (!(t[0] == 0xff && t[1] == 0)) {
		unsigned c = t[0], n = t[1];
		if (c == 0xff) { o_sel(0); wait_ms(t[2] * 5u); o_sel(1); t += 3; continue; }
		if (c == 0xfe && n == 0xfd) { c = 0xff; n = t[2]; t++; }
		t += 2; if (c != 0x2c) { OC(c); while (n--) OD(*t++); } else t += n;
		if (c == 0x11) { o_sel(0); wait_ms(130); o_sel(1); }
	}
	o_sel(0); return 1;
}
void hw_outer_push(const uint16_t *p)
{
	int i; o_sel(1); OC(0x2A); OD(0); OD(0); OD(0); OD(127); OC(0x2B); OD(0); OD(0); OD(0); OD(159); OC(0x2C);
	for (i = 0; i < 128 * 160; i++) { unsigned c = p[i]; OD(c >> 8); OD(c & 255); }
	o_sel(0);
}
int hw_clock(int *h, int *m, int *s, int *day, int *mon, int *year, int *dow)
{
	int t;
	do { *s = R16(0xA0710014u) & 63; *m = R16(0xA0710018u) & 63; *h = R16(0xA071001Cu) & 31; *day = R16(0xA0710020u) & 31; *dow = R16(0xA0710024u) & 7; *mon = R16(0xA0710028u) & 15; *year = 2000 + (R16(0xA071002Cu) & 127); t = R16(0xA0710014u) & 63; } while (t < *s);
	return *h < 24 && *m < 60 && *day >= 1 && *mon >= 1 && *mon <= 12;
}
static void save(void) { R32(SHARE + 0x100) = 0x53474944; R32(SHARE + 0x104) = (uint32_t)bright; R32(SHARE + 0x108) = (uint32_t)wall_style; R32(SHARE + 0x10C) = (uint32_t)sleep_s; R32(SHARE + 0x110) = ~((uint32_t)bright + (uint32_t)wall_style * 7 + (uint32_t)sleep_s * 31 + (uint32_t)outer_style * 131); R32(SHARE + 0x114) = (uint32_t)outer_style; }
static void load(void) { uint32_t b = R32(SHARE + 0x104), w = R32(SHARE + 0x108), s = R32(SHARE + 0x10C), o = R32(SHARE + 0x114); if (R32(SHARE + 0x100) == 0x53474944 && R32(SHARE + 0x110) == ~(b + w * 7 + s * 31 + o * 131) && o < OUTERS && b >= 1 && b <= 8 && w <= WALLS && s <= 600) { bright = (int)b; wall_style = (int)w; sleep_s = (int)s; outer_style = (int)o; } }
void outer_message(const char *a, const char *b);
static void lamps_off(void) { int i; for (i = 0; i < LAMPS; i++) lamp(i, 0); }
void hw_restart(void) { lamps_off(); R32(SHARE + 0x100) = 0; R32(0xA003001Cu) = 0x1209; for (;;); }
void hw_off(void)
{
	uint32_t t, i;
	lamps_off();
	R16(0xA0710000u) = (uint16_t)((R16(0xA0710000u) | 0x4308) & ~4); R16(0xA0710074u) = 1;
	for (i = 0; i < 200000 && (R16(0xA0710000u) & 0x40); i++);
	hw_light(0); t = ms(); while (ms() - t < 4000) wait_ms(50);
	hw_restart();                       /* still on: the charger keeps it powered */
}
int hw_can_launch(void) { return R32(SHARE) == CAN_RUN; }
void hw_launch(const char *p) { outer_message("BUSY", "Playing"); lamps_off(); save(); scopy((char *)(SHARE + 4), p, 120); R32(SHARE) = PLEASE; api->app_exit(api, 0); }
static int mounted;
int fs_ready(void) { if (!mounted) mounted = fat_mount() == FAT_OK; return mounted; }
static fs_item *lo; static int ln, lmax;
static int cb(const fat_entry_t *e, void *u) { (void)u; if (e->attr & (FAT_ATTR_HIDDEN | FAT_ATTR_SYS)) return 0; if (ln >= lmax) return 1; scopy(lo[ln].name, e->long_name[0] ? e->long_name : e->name, sizeof lo[ln].name); if (slen(e->long_name) >= (int)sizeof lo[ln].name) scopy(lo[ln].name, e->name, sizeof lo[ln].name); lo[ln].size = e->size; lo[ln].dir = (e->attr & FAT_ATTR_DIR) != 0; ln++; return 0; }
int fs_list(const char *d, fs_item *o, int max) { int r; lo = o; ln = 0; lmax = max; if (!fs_ready()) return -1; r = fat_list_dir(d, cb, 0); if (r != FAT_OK) { if (r == FAT_E_SD || r == FAT_E_IO) mounted = 0; return -1; } return ln; }
int fs_load(const char *p, uint8_t *b, uint32_t max)
{
	fat_file_t f; int r; if (!fs_ready()) return -1;
	r = fat_open(p, &f); if (r != FAT_OK) { if (r == FAT_E_SD || r == FAT_E_IO) mounted = 0; return -1; }
	if (f.size > max) return -2;
	r = fat_read(&f, b, f.size); return r == (int)f.size ? r : -1;
}
static fat_file_t vf;                   /* one streamed file, for videos */
int fs_open(const char *p) { return fs_ready() && fat_open(p, &vf) == FAT_OK ? 0 : -1; }
int fs_read(void *b, uint32_t n) { return fat_read(&vf, b, n); }
int fs_seek(uint32_t p) { return fat_seek(&vf, p) == FAT_OK ? 0 : -1; }
uint32_t fs_size(void) { return vf.size; }
int32_t app_main(mv_app_ctx_t *c) { api = c->api; fb = api->lcd_framebuffer(api); if (!fb) return 1; load(); (void)rnd(); { int32_t r = app_main_os(); outer_message("DIGNI", "Start menu"); lamps_off(); return r; } }
