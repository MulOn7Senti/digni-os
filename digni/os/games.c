/* Blocks, 2048, Bricks, Mines. Snake is the stand-alone app, reused through a small adapter. */
#include "os.h"
static int over(const char *t, int score) { char s[24]; scopy(s, "Score ", 24); num(s + 6, score, 0, ' '); return message(t, s, "Again", "Quit"); }
static void label(int x, int y, const char *t, int v) { char s[12]; fill(x, y, 72, 38, DARK); text(x, y, t, 1, 1, GREY); num(s, v, 0, ' '); text(x, y + 14, s, 1, 2, WHITE); }

/* ---- blocks ---- */
#define BW 10
#define BH 20
static uint8_t bd[BH][BW]; static int bx, by, bt, br, bnx, bscore, blines, blevel;
static const uint16_t SH[7][4] = { { 0x0F00, 0x2222, 0x00F0, 0x4444 }, { 0x6600, 0x6600, 0x6600, 0x6600 }, { 0x4E00, 0x4640, 0x0E40, 0x4C40 }, { 0x6C00, 0x4620, 0x06C0, 0x8C40 }, { 0xC600, 0x2640, 0x0C60, 0x4C80 }, { 0x8E00, 0x6440, 0x0E20, 0x44C0 }, { 0x2E00, 0x4460, 0x0E80, 0xC440 } };
static const uint16_t BC[8] = { RGB(24, 28, 42), RGB(70, 210, 230), RGB(240, 210, 70), RGB(180, 90, 220), RGB(100, 210, 100), RGB(230, 80, 80), RGB(80, 110, 230), RGB(240, 150, 60) };
static int fits(int t, int r, int x, int y) { int i; for (i = 0; i < 16; i++) if (SH[t][r] >> (15 - i) & 1) { int cx = x + (i & 3), cy = y + (i >> 2); if (cx < 0 || cx >= BW || cy >= BH || (cy >= 0 && bd[cy][cx])) return 0; } return 1; }
static void bcell(int x, int y, int c) { int px = 4 + x * 14, py = 32 + y * 14; if (y < 0) return; fill(px, py, 14, 14, BC[0]); if (c) { fill(px + 1, py + 1, 12, 12, BC[c]); fill(px + 1, py + 1, 12, 2, mix(BC[c], WHITE, 14)); } }
static void piece(int on) { int i; for (i = 0; i < 16; i++) if (SH[bt][br] >> (15 - i) & 1) bcell(bx + (i & 3), by + (i >> 2), on ? bt + 1 : 0); }
static void bside(void) { int i; label(160, 120, "SCORE", bscore); label(160, 170, "LINES", blines); label(160, 220, "LEVEL", blevel); fill(156, 40, 80, 64, PANEL); text(178, 44, "NEXT", 1, 1, GREY); for (i = 0; i < 16; i++) if (SH[bnx][0] >> (15 - i) & 1) fill(172 + (i & 3) * 12, 60 + (i >> 2) * 12, 11, 11, BC[bnx + 1]); }
static int spawn(void) { bt = bnx; bnx = (int)(rnd() % 7); br = 0; bx = 3; by = -1; bside(); if (!fits(bt, 0, bx, by)) return 0; piece(1); return 1; }
static int settle(void)
{
	int i, y, x, n = 0; static const int pts[5] = { 0, 40, 100, 300, 1200 };
	for (i = 0; i < 16; i++) if (SH[bt][br] >> (15 - i) & 1) { if (by + (i >> 2) < 0) return 0; bd[by + (i >> 2)][bx + (i & 3)] = (uint8_t)(bt + 1); }
	for (y = BH - 1; y >= 0; y--) { for (x = 0; x < BW && bd[y][x]; x++); if (x == BW) { int k; n++; for (k = y; k > 0; k--) for (x = 0; x < BW; x++) bd[k][x] = bd[k - 1][x]; for (x = 0; x < BW; x++) bd[0][x] = 0; y++; } }
	if (n) { bscore += pts[n] * blevel; blines += n; blevel = 1 + blines / 10; for (y = 0; y < BH; y++) for (x = 0; x < BW; x++) bcell(x, y, bd[y][x]); }
	return 1;
}
static void bdraw(void) { int x, y; fill(0, 0, W, H, DARK); title_bar("Blocks"); frame(3, 31, 142, 282, GREY); for (y = 0; y < BH; y++) for (x = 0; x < BW; x++) bcell(x, y, bd[y][x]); text(156, 276, "UP turn", 1, 1, GREY); text(156, 288, "OK drop", 1, 1, GREY); text(156, 300, "* pause", 1, 1, GREY); bside(); }
void app_blocks(void)
{
	uint32_t next; int k, x, y;
again:
	for (y = 0; y < BH; y++) for (x = 0; x < BW; x++) bd[y][x] = 0;
	bscore = blines = 0; blevel = 1; bnx = (int)(rnd() % 7); bdraw(); spawn(); flush(); next = ms() + 700;
	for (;;) {
		int moved = 0, drop = 0;
		k = ev();
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_STAR || k == K_SOFTL) { if (!message("Paused", "", "Go on", "Quit")) return; bdraw(); piece(1); flush(); next = ms() + 500; continue; }
		if ((k == K_LEFT || k == K_4) && fits(bt, br, bx - 1, by)) { piece(0); bx--; moved = 1; }
		if ((k == K_RIGHT || k == K_6) && fits(bt, br, bx + 1, by)) { piece(0); bx++; moved = 1; }
		if (k == K_UP || k == K_2 || k == K_5) { static const int kick[5] = { 0, 1, -1, 2, -2 }; int i, r = (br + 1) & 3; for (i = 0; i < 5; i++) if (fits(bt, r, bx + kick[i], by)) { piece(0); br = r; bx += kick[i]; moved = 1; break; } }
		if (k == K_DOWN || k == K_8) drop = 1;
		if (k == K_OK || k == K_0) { piece(0); while (fits(bt, br, bx, by + 1)) { by++; bscore++; } piece(1); drop = 1; }
		if (moved) piece(1);
		if (drop || (int32_t)(ms() - next) >= 0) {
			int sp = 700 - blevel * 60; if (sp < 90) sp = 90;
			next = ms() + (uint32_t)sp;
			if (fits(bt, br, bx, by + 1)) { piece(0); by++; piece(1); }
			else if (!settle() || !spawn()) { flush(); if (over("Game over", bscore)) goto again; return; }
			moved = 1;
		}
		if (moved) flush();
		wait_ms(6);
	}
}

/* ---- 2048 ---- */
static uint8_t g4[16]; static int s4;
int slide4(uint8_t *g, int dir, int *score)      /* 0 up 1 right 2 down 3 left; 1 = something moved */
{
	int l, i, mv = 0;
	for (l = 0; l < 4; l++) {
		int idx[4], o[4] = { 0, 0, 0, 0 }, n = 0, merged = 0;
		for (i = 0; i < 4; i++) idx[i] = dir == 0 ? i * 4 + l : dir == 2 ? (3 - i) * 4 + l : dir == 3 ? l * 4 + i : l * 4 + 3 - i;
		for (i = 0; i < 4; i++) { int v = g[idx[i]]; if (!v) continue; if (n && o[n - 1] == v && merged != n) { o[n - 1]++; *score += 1 << o[n - 1]; merged = n; } else o[n++] = v; }
		for (i = 0; i < 4; i++) { if (g[idx[i]] != o[i]) mv = 1; g[idx[i]] = (uint8_t)o[i]; }
	}
	return mv;
}
static void add4(void) { int n = 0, i, k; for (i = 0; i < 16; i++) n += !g4[i]; if (!n) return; k = (int)(rnd() % (unsigned)n); for (i = 0; i < 16; i++) if (!g4[i] && !k--) { g4[i] = rnd() % 10 ? 1 : 2; return; } }
static void draw4(void)
{
	int i; char s[12]; static const uint16_t c[12] = { RGB(60, 66, 86), RGB(238, 228, 218), RGB(237, 220, 190), RGB(242, 177, 121), RGB(245, 149, 99), RGB(246, 124, 95), RGB(246, 94, 59), RGB(237, 207, 114), RGB(237, 204, 97), RGB(237, 200, 80), RGB(237, 197, 63), RGB(237, 194, 46) };
	fill(0, 0, W, H, DARK); title_bar("2048"); center(36, "Score", 1, 1, GREY); num(s, s4, 0, ' '); center(48, s, 2, 2, WHITE); rrect(8, 74, 224, 224, 8, PANEL);
	for (i = 0; i < 16; i++) { int v = g4[i], x = 14 + (i & 3) * 54, y = 80 + (i >> 2) * 54, sx; rrect(x, y, 50, 50, 6, c[v > 11 ? 11 : v]); if (v) { num(s, 1 << v, 0, ' '); sx = slen(s) < 3 ? 2 : 1; text(x + 25 - slen(s) * 4 * sx, y + 17, s, sx, 2, v < 3 ? RGB(110, 100, 90) : BLACK); } }
	hint_bar("Arrows", "Quit"); flush();
}
void app_2048(void)
{
	int i, k, d, won;
again:
	for (i = 0; i < 16; i++) g4[i] = 0;
	s4 = won = 0; add4(); add4(); draw4();
	for (;;) {
		k = ev(); if (!k) { wait_ms(8); continue; }
		if (k == K_RED || k == K_SOFTR) return;
		d = k == K_UP || k == K_2 ? 0 : k == K_RIGHT || k == K_6 ? 1 : k == K_DOWN || k == K_8 ? 2 : k == K_LEFT || k == K_4 ? 3 : -1;
		if (d < 0 || !slide4(g4, d, &s4)) continue;
		add4(); draw4();
		for (i = 0; i < 16; i++) if (g4[i] >= 11 && !won) { won = 1; if (!message("You made 2048!", "", "Go on", "Quit")) return; draw4(); }
		for (d = 0; d < 4; d++) { uint8_t t[16]; int q = 0; for (i = 0; i < 16; i++) t[i] = g4[i]; if (slide4(t, d, &q)) break; }
		if (d == 4) { if (over("No moves left", s4)) goto again; return; }
	}
}

/* ---- bricks ---- */
void app_bricks(void)
{
	static uint8_t br2[6][8]; int px, bx8, by8, vx, vy, lives, score, left, i, j, k, stuck, lvl; char s[24]; uint32_t t;
	static const uint16_t c[6] = { BAD, RGB(255, 150, 60), WARN, GOOD, ACC, RGB(170, 120, 240) };
again:
	lives = 3; score = 0; lvl = 1;
level:
	left = 48; for (j = 0; j < 6; j++) for (i = 0; i < 8; i++) br2[j][i] = 1;
	px = 98; stuck = 1; bx8 = by8 = 0; vx = 0; vy = 0;
redraw:
	fill(0, 0, W, H, DARK); for (j = 0; j < 6; j++) for (i = 0; i < 8; i++) if (br2[j][i]) fill(i * 30 + 1, 40 + j * 14, 28, 12, c[j]);
	k = -1; t = ms();
	for (;;) {
		int sx, sy, n, e = ev(), opx = px, obx = bx8 >> 3, oby = by8 >> 3, spd = 14 + lvl * 2;
		if (e == K_RED || e == K_SOFTR) return;
		if (e == K_STAR || e == K_SOFTL) { if (!message("Paused", "", "Go on", "Quit")) return; goto redraw; }
		if (down(K_LEFT) || down(K_4)) px -= 6;
		if (down(K_RIGHT) || down(K_6)) px += 6;
		if (px < 0) px = 0;
		if (px > W - 44) px = W - 44;
		if (stuck) { bx8 = (px + 19) << 3; by8 = 290 << 3; if (e == K_OK || e == K_UP || e == K_5) { stuck = 0; vx = (rnd() & 1) ? spd * 2 / 3 : -spd * 2 / 3; vy = -spd; } }
		else for (n = 0; n < 2; n++) {          /* two half steps so the ball never jumps over a brick */
			bx8 += vx; sx = bx8 >> 3; sy = by8 >> 3;
			if (sx < 0) { bx8 = 0; vx = -vx; } else if (sx > W - 6) { bx8 = (W - 6) << 3; vx = -vx; }
			else { i = (vx > 0 ? sx + 5 : sx) / 30; j = (sy + 3 - 40) / 14; if (sy + 3 >= 40 && j < 6 && i < 8 && br2[j][i]) { br2[j][i] = 0; fill(i * 30, 40 + j * 14, 30, 14, DARK); left--; score += 10 * (6 - j); vx = -vx; } }
			by8 += vy; sx = bx8 >> 3; sy = by8 >> 3;
			if (sy < 24) { by8 = 24 << 3; vy = -vy; }
			else { i = (sx + 3) / 30; j = ((vy > 0 ? sy + 5 : sy) - 40) / 14; if (sy + 5 >= 40 && j >= 0 && j < 6 && i < 8 && br2[j][i]) { br2[j][i] = 0; fill(i * 30, 40 + j * 14, 30, 14, DARK); left--; score += 10 * (6 - j); vy = -vy; } }
			if (vy > 0 && sy + 5 >= 296 && sy < 302 && sx + 5 >= px && sx <= px + 44) { vy = -spd; vx = (sx + 3 - px - 22) * spd / 16; if (!vx) vx = 2; by8 = 290 << 3; }
			if (sy > 316) { lives--; stuck = 1; if (!lives) { if (over("Game over", score)) goto again; return; } break; }
		}
		if (!left) { lvl++; if (!message("Level cleared!", "", "Next", "Quit")) return; goto level; }
		fill(obx, oby, 6, 6, DARK); if (opx != px) fill(opx, 296, 44, 6, DARK);
		fill(px, 296, 44, 6, WHITE); fill(bx8 >> 3, by8 >> 3, 6, 6, WARN);
		if (k != score * 4 + lives) { k = score * 4 + lives; fill(0, 0, W, 22, PANEL); scopy(s, "Score ", 24); num(s + 6, score, 0, ' '); text(6, 4, s, 1, 2, WHITE); for (i = 0; i < lives; i++) disc(180 + i * 16, 11, 5, BAD); }
		flush(); { uint32_t el = ms() - t; if (el < 25) wait_ms(25 - el); t = ms(); }
	}
}

/* ---- mines ---- */
#define MX 8
#define MY 9
static uint8_t mm[MY][MX], mo[MY][MX];            /* mines; 0 hidden 1 open 2 flag */
static int near(int x, int y) { int i, j, n = 0; for (j = y - 1; j <= y + 1; j++) for (i = x - 1; i <= x + 1; i++) if (i >= 0 && j >= 0 && i < MX && j < MY) n += mm[j][i]; return n; }
static void mopen(int x, int y) { static uint8_t q[MX * MY]; int h = 0, t = 0; if (mo[y][x]) return; mo[y][x] = 1; q[t++] = (uint8_t)(y * MX + x); while (h < t) { int cx = q[h] % MX, cy = q[h] / MX, i, j; h++; if (near(cx, cy) || mm[cy][cx]) continue; for (j = cy - 1; j <= cy + 1; j++) for (i = cx - 1; i <= cx + 1; i++) if (i >= 0 && j >= 0 && i < MX && j < MY && !mo[j][i]) { mo[j][i] = 1; q[t++] = (uint8_t)(j * MX + i); } } }
static void mdraw(int cx, int cy, int show)
{
	int x, y, f = 0; char s[24]; static const uint16_t nc[9] = { 0, RGB(40, 90, 220), RGB(30, 140, 60), RGB(210, 50, 50), RGB(80, 40, 160), RGB(150, 60, 30), RGB(20, 140, 150), BLACK, GREY };
	fill(0, 0, W, H, DARK); title_bar("Mines");
	for (y = 0; y < MY; y++) for (x = 0; x < MX; x++) {
		int px = 4 + x * 29, py = 32 + y * 29, o = mo[y][x], n; f += o == 2; rrect(px, py, 27, 27, 4, o == 1 ? RGB(215, 220, 230) : RGB(75, 90, 130));
		if (o == 1 || (show && mm[y][x])) { if (mm[y][x]) { disc(px + 13, py + 13, 7, BAD); disc(px + 13, py + 13, 4, BLACK); } else if ((n = near(x, y))) { s[0] = (char)('0' + n); s[1] = 0; text(px + 6, py + 6, s, 2, 2, nc[n]); } }
		else if (o == 2) { fill(px + 8, py + 6, 2, 16, WHITE); fill(px + 10, py + 6, 10, 7, BAD); }
		if (x == cx && y == cy) { frame(px - 1, py - 1, 29, 29, WARN); frame(px, py, 27, 27, WARN); }
	}
	scopy(s, "OK open *flag ", 24); num(s + 14, 10 - f, 0, ' '); hint_bar(s, "Quit"); flush();
}
void app_mines(void)
{
	int x, y, k, n, first, cx, cy;
again:
	for (y = 0; y < MY; y++) for (x = 0; x < MX; x++) mm[y][x] = mo[y][x] = 0;
	first = 1; cx = 3; cy = 4; mdraw(cx, cy, 0);
	for (;;) {
		k = ev(); if (!k) { wait_ms(8); continue; }
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_LEFT || k == K_4) cx = (cx + MX - 1) % MX;
		if (k == K_RIGHT || k == K_6) cx = (cx + 1) % MX;
		if (k == K_UP || k == K_2) cy = (cy + MY - 1) % MY;
		if (k == K_DOWN || k == K_8) cy = (cy + 1) % MY;
		if (k == K_STAR || k == K_SOFTL || k == K_HASH) { if (mo[cy][cx] != 1) mo[cy][cx] = mo[cy][cx] ? 0 : 2; }
		if ((k == K_OK || k == K_5) && !mo[cy][cx]) {
			if (first) { for (n = 0; n < 10;) { x = (int)(rnd() % MX); y = (int)(rnd() % MY); if (!mm[y][x] && (x < cx - 1 || x > cx + 1 || y < cy - 1 || y > cy + 1)) { mm[y][x] = 1; n++; } } first = 0; }
			if (mm[cy][cx]) { mo[cy][cx] = 1; mdraw(-1, -1, 1); { uint32_t t = ms(); while (ms() - t < 1200) wait_ms(20); } if (message("Boom!", "You hit a mine", "Again", "Quit")) goto again; return; }
			mopen(cx, cy);
			for (n = 0, y = 0; y < MY; y++) for (x = 0; x < MX; x++) n += mo[y][x] == 1;
			if (n == MX * MY - 10) { mdraw(-1, -1, 1); if (message("Cleared!", "You found every mine", "Again", "Quit")) goto again; return; }
		}
		mdraw(cx, cy, 0);
	}
}

/* ---- snake: the tested stand-alone app, with our drawing and keys ---- */
#define rnd snake_rnd
#define cell snake_cell
#define body snake_body
#define used snake_used
#define step snake_step
#define food snake_food
#define app_main snake_main
static int red_seen;
#define RED_HELD() (red_seen)
#include "../apps/snake.c"
#undef rnd
static void a_fill(mv_api_t *a, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { (void)a; fill(x, y, w, h, c); }
static void a_text(mv_api_t *a, int32_t x, int32_t y, const char *t, uint16_t f, uint16_t b) { (void)a; (void)b; text(x, y, t, 1, 1, f); }
static void a_flush(mv_api_t *a) { (void)a; flush(); }
static uint32_t a_ms(mv_api_t *a) { (void)a; return ms(); }
static void a_wait(mv_api_t *a, uint32_t n) { (void)a; if (red_seen == 2) red_seen = 0; if (red_seen) red_seen = 2; wait_ms(n); }
static int32_t a_key(mv_api_t *a)
{
	int k = ev(); (void)a;
	if (k == K_RED || k == K_SOFTR) red_seen = 1;
	return k == K_UP ? MV_KEY_UP : k == K_DOWN ? MV_KEY_DOWN : k == K_LEFT ? MV_KEY_LEFT : k == K_RIGHT ? MV_KEY_RIGHT : k == K_OK || k == K_5 ? MV_KEY_OK : k == K_2 ? MV_KEY_2 : k == K_4 ? MV_KEY_4 : k == K_6 ? MV_KEY_6 : k == K_8 ? MV_KEY_8 : 0;
}
void app_snake(void) { static mv_api_t a; static mv_app_ctx_t c; a.lcd_fill_rect = a_fill; a.lcd_draw_text = a_text; a.lcd_flush = a_flush; a.millis = a_ms; a.delay_ms = a_wait; a.key_poll = a_key; c.api = &a; red_seen = 0; snake_main(&c); }
