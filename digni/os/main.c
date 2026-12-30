/* DigniOS home screen, app menu, input and dialogs. */
#include "os.h"
int key_repeat = 1, bright = 5, wall_style = 0, sleep_s = 60;
static int no_sleep; static uint16_t wall[W * H];
uint8_t lamp_on[LAMPS]; void lamp(int n, int on) { lamp_on[n] = (uint8_t)(on != 0); hw_lamp(n, on); }
uint16_t *wall_ptr(void) { wall_style = WALLS; return wall; }
void wall_refresh(void) { }

static uint32_t prev, cand, rep_at, active; static int started, rep_key;
int bat_pct = -1, bat_plug; uint32_t napped;
void bat_tick(void)                     /* reads the battery every 10 seconds and smooths it */
{
	static const short mv[12] = { 3450, 3600, 3680, 3730, 3770, 3795, 3820, 3870, 3930, 4000, 4080, 4160 }, pc[12] = { 0, 5, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100 };
	static uint32_t at; static int avg, first = 1, plug; uint32_t now = ms(); int v, p, i, q;
	if (!first && now - at < 10000) return;
	at = now; first = 0; v = hw_battery(&plug);
	if (v < 2800 || v > 4600) { bat_pct = -1; return; }     /* nonsense: show nothing */
	{ static int low; low = v < 3500 && !plug ? low + 1 : 0;        /* half a minute below 3.5 V: stop before the battery is flat */
	  if (low >= 4) { hw_light(bright); fill(0, 0, W, H, BLACK); center(140, "Battery empty", 1, 2, WARN); center(166, "Charge in the phone", 1, 2, WHITE); flush(); outer_message("LOW", "Battery"); { uint32_t t = ms(); while (ms() - t < 3000) wait_ms(50); } hw_off(); } }
	if (bat_pct < 0 || plug != bat_plug) avg = v * 8; else avg += v - avg / 8;
	v = avg / 8; for (i = 1; i < 11 && v > mv[i]; i++);
	q = v <= mv[0] ? 0 : v >= mv[11] ? 100 : pc[i - 1] + (v - mv[i - 1]) * (pc[i] - pc[i - 1]) / (mv[i] - mv[i - 1]);
	p = bat_pct; if (p < 0 || plug != bat_plug || q > p + 2 || q < p - 2 || q == 0 || q == 100) bat_pct = q;    /* no flickering between two numbers */
	bat_plug = plug;
}
static int flip_ok;                     /* the sensor counts only after it has said "open" once */
static int flip_closed(void)
{
	static int n; if (!hw_flip_closed()) { flip_ok = 1; n = 0; return 0; }
	if (!flip_ok) return 0;
	if (n < 6) n++;
	return n >= 6;
}
static void nap(int flip)               /* main screen dark: after a while without keys (0) or because the flip is closed (1) */
{
	const uint32_t side = 1u << K_TORCH | 1u << K_OUTGREEN | 1u << K_OUTRED | 1u << K_VOLUP | 1u << K_VOLDN; uint32_t k, t0 = ms(), t1 = t0; int c;
	hw_light(0); if (flip) outer_light(1);
	for (;;) {
		k = hw_keys(); c = flip_closed(); outer_tick(); bat_tick();
		if (lamp_on[LAMP_TORCH] || bat_plug) t1 = ms();
		if (ms() - t1 > 20u * 60000) hw_off();               /* forgotten: do not drain the battery all night */
		if (flip && !c) break;
		if (!flip && c) { flip = 1; outer_light(1); }
		if (k & (1u << K_OUTGREEN | 1u << K_OUTRED)) outer_light(1);
		if ((k >> K_TORCH & 1) && !(prev >> K_TORCH & 1)) lamp(LAMP_TORCH, !lamp_on[LAMP_TORCH]);
		if (k & ~side) { if (flip) flip_ok = 0; break; }    /* an inside key works, so it is not really closed */
		prev = k; wait_ms(40);
	}
	if (flip) outer_light(0);
	hw_light(bright); prev = cand = hw_keys(); rep_key = 0; active = ms(); napped += active - t0;
}
int down(int k) { return (int)(prev >> k & 1); }
int ev(void)
{
	static uint32_t t_scan; uint32_t now = ms(), k, up; int i;
	if (!started) { prev = cand = hw_keys(); started = 1; active = now; }
	if (now - t_scan < 5) return 0;
	outer_tick(); bat_tick();
	i = now - t_scan > 30; t_scan = now; k = hw_keys();
	if (k != cand) { cand = k; if (!i) return 0; }              /* must read the same twice, unless we are busy and could miss a tap */
	up = k & ~prev; prev = k;
	if (k) active = now;
	if (up) {
		for (i = 1; !(up >> i & 1); i++);
		if (i == K_OUTGREEN || i == K_OUTRED) { outer_light(1); rep_key = 0; return 0; }
		if (i == K_TORCH) lamp(LAMP_TORCH, !lamp_on[LAMP_TORCH]);       /* works in every app */
		rep_key = i >= K_UP && i <= K_RIGHT ? i : i == K_2 || i == K_4 || i == K_6 || i == K_8 ? i : 0; rep_at = now + 380;
		return i;
	}
	if (rep_key && !(k >> rep_key & 1)) rep_key = 0;
	if (rep_key && key_repeat && (int32_t)(now - rep_at) >= 0) { rep_at = now + 90; return rep_key; }
	if (flip_closed()) nap(1);
	else if (sleep_s && !no_sleep && now - active > (uint32_t)sleep_s * 1000) nap(0);
	return 0;
}
int message(const char *a, const char *b, const char *l, const char *r)
{
	int k; blend(0, 0, W, H, BLACK, 14); rrect(12, 100, 216, 116, 10, PANEL); frame(20, 176, 200, 1, GREY);
	center(118, a, 1, 2, WHITE); textn(slen(b) > 26 ? 16 : (W - slen(b) * 8) / 2, 148, b, 26, 1, 1, GREY);
	if (l[0]) text(26, 188, l, 1, 2, GOOD);
	if (r[0]) text(214 - slen(r) * 8, 188, r, 1, 2, WARN);
	flush();
	for (;;) { k = ev(); if (k == K_SOFTL || k == K_OK) return 1; if (k == K_SOFTR || k == K_RED) return 0; wait_ms(8); }
}

typedef struct { const char *name; uint16_t c; void (*fn)(void); uint8_t awake; const char *art[12]; } app_t;
static void f_photos(void) { app_files("/Photos", "Photos"); }
void awake(int on) { no_sleep = on; active = ms(); }
static void f_videos(void) { app_files("/Videos", "Videos"); }
static void f_pages(void) { app_files("/Pages", "Pages"); }
static void f_files(void) { app_files("/", 0); }
static void f_doom(void) { open_file("/DOOM.ELF"); }
static void f_phone(void) { if (message("Go to the phone?", "For calls and texts", "Yes", "No")) { fill(0, 0, W, H, BLACK); center(140, "Going to the phone", 1, 2, WHITE); center(166, "If it goes off, hold POWER", 1, 1, GREY); flush(); wait_ms(1500); hw_restart(); } }
static void f_off(void) { if (message("Switch off?", "", "Yes", "No")) { fill(0, 0, W, H, BLACK); center(150, "Goodbye", 2, 2, WHITE); flush(); wait_ms(500); hw_off(); } }
static const app_t A[] = {
	{ "Phone", RGB(40, 170, 80), f_phone, 0, { "............", ".###........", ".####.......", ".####.......", "..##........", "..###.......", "...###......", "....###..##.", ".....#######", "......######", ".......####.", "............" } },
	{ "Photos", RGB(230, 120, 60), f_photos, 0, { "............", "...####.....", ".##########.", ".#........#.", ".#..####..#.", ".#.#....#.#.", ".#.#....#.#.", ".#.#....#.#.", ".#..####..#.", ".#........#.", ".##########.", "............" } },
	{ "Videos", RGB(150, 80, 210), f_videos, 0, { "############", "#.##.##.##.#", "############", "#..........#", "#...##.....#", "#...####...#", "#...######.#", "#...####...#", "#...##.....#", "############", "#.##.##.##.#", "############" } },
	{ "Pages", RGB(60, 120, 220), f_pages, 0, { "...#####....", "..#..#..#...", ".#...#...#..", "#....#....#.", "###########.", "#....#....#.", "#....#....#.", "###########.", ".#...#...#..", "..#..#..#...", "...#####....", "............" } },
	{ "Files", RGB(220, 170, 50), f_files, 0, { "............", ".####.......", ".#...#......", ".##########.", ".#........#.", ".#........#.", ".#........#.", ".#........#.", ".#........#.", ".##########.", "............", "............" } },
	{ "Snake", RGB(30, 130, 60), app_snake, 1, { "............", "..#######...", "..#.....#...", "..#.....#...", "........#...", "..#######...", "..#.........", "..#.........", "..########..", ".........##.", ".#.......#..", "............" } },
	{ "Blocks", RGB(130, 70, 200), app_blocks, 1, { "............", "....####....", "....####....", "....####....", "....####....", "############", "############", "############", "############", "............", "............", "............" } },
	{ "2048", RGB(225, 140, 70), app_2048, 1, { "............", "#####.#####.", "....#.#...#.", "#####.#...#.", "#.....#...#.", "#####.#####.", "............", "#.#.#####...", "#.#.#...#...", "###.#####...", "..#.#...#...", "..#.#####..." } },
	{ "Bricks", RGB(200, 60, 80), app_bricks, 1, { "###.####.###", "###.####.###", "............", ".####.####..", ".####.####..", "............", ".....##.....", ".....##.....", "............", "............", "...######...", "...######..." } },
	{ "Mines", RGB(80, 95, 125), app_mines, 1, { ".....##.....", ".#...##...#.", "..#######...", "..########..", ".###..#####.", "####..######", "############", ".##########.", "..########..", "..########..", ".#...##...#.", ".....##....." } },
	{ "Doom", RGB(120, 20, 20), f_doom, 0, { "...######...", "..########..", ".##########.", ".#..####..#.", ".#..####..#.", ".####..####.", "..###..###..", "..########..", "...#.##.#...", "...#.##.#...", "...######...", "............" } },
	{ "Calc", RGB(70, 80, 100), app_calc, 0, { ".##########.", ".#........#.", ".#........#.", ".##########.", ".#.##.##..#.", ".#.##.##..#.", ".#........#.", ".#.##.##..#.", ".#.##.##..#.", ".#........#.", ".##########.", "............" } },
	{ "Watch", RGB(30, 140, 150), app_watch, 1, { "....####....", ".....##.....", "...######...", "..#..#...#..", ".#...#....#.", ".#...#....#.", ".#...####.#.", ".#........#.", "..#......#..", "...######...", "............", "............" } },
	{ "Light", RGB(210, 180, 40), app_torch, 1, { "....####....", "...#....#...", "..#......#..", "..#......#..", "..#......#..", "...#....#...", "....#..#....", "....####....", "....####....", "....####....", ".....##.....", "............" } },
	{ "Settings", RGB(95, 100, 115), app_settings, 0, { ".....##.....", "..#.####.#..", ".##########.", "..###..###..", ".###....###.", "####....####", "####....####", ".###....###.", "..###..###..", ".##########.", "..#.####.#..", ".....##....." } },
	{ "Off", RGB(170, 40, 40), f_off, 0, { ".....##.....", ".....##.....", "..##.##.##..", ".##..##..##.", ".##..##..##.", "##...##...##", "##........##", "##........##", ".##......##.", ".###....###.", "...######...", "............" } },
};
#define NA ((int)(sizeof A / sizeof *A))

static void run(int i) { no_sleep = A[i].awake; A[i].fn(); no_sleep = 0; key_repeat = 1; active = ms(); }
static void paint_wall(void) { int i; for (i = 0; i < W * H; i++) fb[i] = wall[i]; dirty(0, 0, W, H); }
static void clock_str(char *o) { int h, m, s, d, mo, y, w; if (!hw_clock(&h, &m, &s, &d, &mo, &y, &w)) { scopy(o, "--:--", 8); return; } num(o, h, 2, '0'); o[2] = ':'; num(o + 3, m, 2, '0'); }

static void tile(int i, int top, int on)
{
	int x = ((i - top) % 3) * 80, y = 18 + (i - top) / 3 * 70, j, k;
	for (j = y; j < y + 70; j++) for (k = x; k < x + 80; k++) fb[j * W + k] = mix(wall[j * W + k], BLACK, 15);
	dirty(x, y, 80, 70);
	if (on) rrect(x + 4, y, 72, 68, 8, RGB(230, 240, 255));
	rrect(x + 18, y + 4, 44, 44, 9, A[i].c); art(x + 22, y + 8, A[i].art, 12, 3, WHITE);
	text(x + 40 - slen(A[i].name) * 4, y + 54, A[i].name, 1, 1, on ? BLACK : WHITE);
}
static void menu(void)
{
	static int sel; int i, k, top, old; char c[8];
full:
	paint_wall(); blend(0, 0, W, H, BLACK, 15); top = sel / 12 * 12;
	text(6, 5, "DigniOS", 1, 1, GREY); clock_str(c); text(W - 46, 5, c, 1, 1, WHITE); if (bat_pct >= 0) { char p[8]; num(p, bat_pct, 0, ' '); scat(p, "%", 8); battery(W - 80, 3); text(W - 86 - slen(p) * 8, 5, p, 1, 1, WHITE); }
	for (i = top; i < NA && i < top + 12; i++) tile(i, top, i == sel);
	hint_bar("Open", "Home"); if (NA > 12) { disc(114, 311, 3, top ? GREY : WHITE); disc(126, 311, 3, top ? WHITE : GREY); } flush();
	for (;;) {
		k = ev(); old = sel;
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_LEFT || k == K_4) sel = (sel + NA - 1) % NA;
		if (k == K_RIGHT || k == K_6) sel = (sel + 1) % NA;
		if (k == K_DOWN || k == K_8) sel = sel + 3 < NA ? sel + 3 : sel % 3;
		if (k == K_UP || k == K_2) { if (sel >= 3) sel -= 3; else while (sel + 3 < NA) sel += 3; }
		if (k == K_OK || k == K_SOFTL || k == K_5) { run(sel); goto full; }
		if (sel != old) { if (sel / 12 * 12 != top) goto full; tile(old, top, 0); tile(sel, top, 1); flush(); }
		wait_ms(5);
	}
}
static void home_draw(void)
{
	static const char *const dn[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }, *const mn[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
	char s[40]; int h, m, sec, d, mo, y, w;
	paint_wall(); if (bat_pct >= 0) { num(s, bat_pct, 0, ' '); scat(s, "%", 40); blend(W - 44 - slen(s) * 8, 4, 40 + slen(s) * 8, 19, BLACK, 14); text(W - 38 - slen(s) * 8, 10, s, 1, 1, WHITE); battery(W - 32, 8); }
	clock_str(s); shadow_center(64, s, 5, 7, WHITE);
	if (hw_clock(&h, &m, &sec, &d, &mo, &y, &w)) {
		static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; int yy = mo < 3 ? y - 1 : y; w = (yy + yy / 4 - yy / 100 + yy / 400 + t[mo - 1] + d) % 7;
		shadow_center(132, dn[w], 1, 2, WHITE); num(s, d, 0, ' '); scat(s, " ", 40); scat(s, mn[mo - 1], 40); shadow_center(152, s, 1, 2, WHITE);
	}
	blend(0, 296, W, 24, BLACK, 18); text(8, 304, "Menu", 1, 1, WHITE); text(W - 48, 304, "Phone", 1, 1, WHITE); flush();
}
int32_t app_main_os(void)
{
	int k, lm = -1, h, m, s, d, mo, y, w;
	if (wall_style >= WALLS || wall_style < 0) wall_style = 0;
	hw_light(bright); bat_tick();
	{ int r = fs_ready() ? fs_load("/WALL.JPG", filebuf, filebuf_size) : -1; if (wall_style == 0 && r > 0 && jpeg_draw(filebuf, (uint32_t)r, wall, W, H) == 0) wall_style = WALLS; else wall_make(wall_style, wall); }
	for (;;) {
		int bp = bat_pct, bg = bat_plug; home_draw(); if (hw_clock(&h, &m, &s, &d, &mo, &y, &w)) lm = m;
		for (;;) {
			k = ev();
			if (k == K_OK || k == K_SOFTL || k == K_DOWN || k == K_UP) { menu(); break; }
			if (k == K_SOFTR || k == K_RED || k == K_CALL) { run(0); break; }
			if (k == K_CAM) { run(1); break; }
			if (k == K_MAIL) { run(3); break; }
			if (k == K_MUSIC) { run(5); break; }
			if (k == K_STAR) { if (message("Start menu?", "Leaves DigniOS", "Yes", "No")) return 0; break; }
			if (k == K_LEFT || k == K_RIGHT) { int st = wall_style >= WALLS ? 0 : (wall_style + (k == K_LEFT ? WALLS - 1 : 1)) % WALLS; wall_make(st, wall); wall_style = st; break; }
			if (hw_clock(&h, &m, &s, &d, &mo, &y, &w) && m != lm) break;
			if (bp != bat_pct || bg != bat_plug) break;
			wait_ms(10);
		}
	}
}
