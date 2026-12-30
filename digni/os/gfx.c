#include "os.h"
extern const uint8_t mv_font8x8[96][8];
#define ND 10
static struct { short x0, y0, x1, y1; } dr[ND]; static int nd;

void dirty(int x, int y, int w, int h)
{
	int x1 = x + w, y1 = y + h, i, best = 0; long grow, bg = 0x7fffffff;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x1 > W) x1 = W;
	if (y1 > H) y1 = H;
	if (x >= x1 || y >= y1) return;
	for (i = 0; i < nd; i++) {
		int a = dr[i].x0 < x ? dr[i].x0 : x, b = dr[i].y0 < y ? dr[i].y0 : y, c = dr[i].x1 > x1 ? dr[i].x1 : x1, d = dr[i].y1 > y1 ? dr[i].y1 : y1;
		grow = (long)(c - a) * (d - b) - (long)(dr[i].x1 - dr[i].x0) * (dr[i].y1 - dr[i].y0);
		if (grow < bg) { bg = grow; best = i; }
	}
	if (nd < ND && bg > (long)(x1 - x) * (y1 - y) + 64) { dr[nd].x0 = x; dr[nd].y0 = y; dr[nd].x1 = x1; dr[nd].y1 = y1; nd++; return; }
	if (x < dr[best].x0) dr[best].x0 = x;
	if (y < dr[best].y0) dr[best].y0 = y;
	if (x1 > dr[best].x1) dr[best].x1 = x1;
	if (y1 > dr[best].y1) dr[best].y1 = y1;
}
void flush(void) { int i; for (i = 0; i < nd; i++) hw_push(dr[i].x0, dr[i].y0, dr[i].x1 - dr[i].x0, dr[i].y1 - dr[i].y0); nd = 0; }

uint16_t mix(uint16_t a, uint16_t b, int t)
{
	int r = (a >> 11) + ((((b >> 11) - (a >> 11)) * t) >> 5), g = (a >> 5 & 63) + ((((b >> 5 & 63) - (a >> 5 & 63)) * t) >> 5), l = (a & 31) + ((((b & 31) - (a & 31)) * t) >> 5);
	return (uint16_t)(r << 11 | g << 5 | l);
}
static int clip(int *x, int *y, int *w, int *h)
{
	if (*x < 0) { *w += *x; *x = 0; }
	if (*y < 0) { *h += *y; *y = 0; }
	if (*x + *w > W) *w = W - *x;
	if (*y + *h > H) *h = H - *y;
	return *w > 0 && *h > 0;
}
void fill(int x, int y, int w, int h, uint16_t c)
{
	int i, j; if (!clip(&x, &y, &w, &h)) return;
	for (j = 0; j < h; j++) { uint16_t *p = fb + (y + j) * W + x; for (i = 0; i < w; i++) p[i] = c; }
	dirty(x, y, w, h);
}
void blend(int x, int y, int w, int h, uint16_t c, int a)
{
	int i, j; if (!clip(&x, &y, &w, &h)) return;
	for (j = 0; j < h; j++) { uint16_t *p = fb + (y + j) * W + x; for (i = 0; i < w; i++) p[i] = mix(p[i], c, a); }
	dirty(x, y, w, h);
}
void rrect(int x, int y, int w, int h, int r, uint16_t c)
{
	int j;
	for (j = 0; j < h; j++) {
		int d = j < r ? r - j : j >= h - r ? r - (h - 1 - j) : 0, in = 0;
		if (d) { int k = r * r - d * d; while ((r - in) * (r - in) > k && in < r) in++; }
		fill(x + in, y + j, w - 2 * in, 1, c);
	}
}
void frame(int x, int y, int w, int h, uint16_t c) { fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c); fill(x, y, 1, h, c); fill(x + w - 1, y, 1, h, c); }
void disc(int cx, int cy, int r, uint16_t c) { int y, x = r; for (y = 0; y <= r; y++) { while (x > 0 && x * x + y * y > r * r + r / 2) x--; fill(cx - x, cy - y, 2 * x + 1, 1, c); if (y) fill(cx - x, cy + y, 2 * x + 1, 1, c); } }
void textn(int x, int y, const char *s, int n, int sx, int sy, uint16_t c)
{
	int i, r, b, k, q, x0 = x;
	for (i = 0; i < n && s[i]; i++, x += 8 * sx) {
		unsigned ch = (uint8_t)s[i]; const uint8_t *g; if (ch < 32 || ch > 126) ch = '?';
		if (x >= W) break;
		if (x + 8 * sx <= 0) continue;
		g = mv_font8x8[ch - 32];
		for (r = 0; r < 8; r++) for (b = 0; b < 8; b++) if (g[r] >> b & 1)
			for (k = 0; k < sy; k++) { int yy = y + r * sy + k; if (yy < 0 || yy >= H) continue; for (q = 0; q < sx; q++) { int xx = x + b * sx + q; if (xx >= 0 && xx < W) fb[yy * W + xx] = c; } }
	}
	dirty(x0, y, x - x0, 8 * sy);
}
void text(int x, int y, const char *s, int sx, int sy, uint16_t c) { textn(x, y, s, 1000, sx, sy, c); }
void center(int y, const char *s, int sx, int sy, uint16_t c) { text((W - slen(s) * 8 * sx) / 2, y, s, sx, sy, c); }
void shadow_center(int y, const char *s, int sx, int sy, uint16_t c) { int x = (W - slen(s) * 8 * sx) / 2; text(x + 1 + sx / 3, y + 1 + sy / 3, s, sx, sy, BLACK); text(x, y, s, sx, sy, c); }
void art(int x, int y, const char *const *rows, int n, int scale, uint16_t c) { int j, i; for (j = 0; j < n; j++) for (i = 0; rows[j][i]; i++) if (rows[j][i] == '#') fill(x + i * scale, y + j * scale, scale, scale, c); }
int isin(int d) { int s = 1, v; d %= 360; if (d < 0) d += 360; if (d >= 180) { d -= 180; s = -1; } v = d * (180 - d); return s * (4 * v * 256 / (40500 - v)); }
int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
void scopy(char *d, const char *s, int max) { int i = 0; while (i < max - 1 && s[i]) { d[i] = s[i]; i++; } d[i] = 0; }
void scat(char *d, const char *s, int max) { int n = slen(d); if (n < max) scopy(d + n, s, max - n); }
void num(char *o, int v, int width, char pad)
{
	char t[12]; int n = 0, neg = v < 0; unsigned u = neg ? 0u - (unsigned)v : (unsigned)v;
	do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
	if (neg) t[n++] = '-';
	while (width > n) { *o++ = pad; width--; }
	while (n) *o++ = t[--n];
	*o = 0;
}
static uint32_t rs = 2463534242u;
uint32_t rnd(void) { rs ^= ms(); if (!rs) rs = 1; rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
void battery(int x, int y)
{
	uint16_t c = bat_plug ? ACC : bat_pct <= 15 ? BAD : bat_pct <= 30 ? WARN : GOOD; if (bat_pct < 0) return;
	fill(x, y, 22, 11, WHITE); fill(x + 1, y + 1, 20, 9, BLACK); fill(x + 22, y + 3, 2, 5, WHITE); fill(x + 2, y + 2, (bat_pct * 18 + 50) / 100, 7, c);
}
void title_bar(const char *t) { fill(0, 0, W, 26, PANEL); fill(0, 26, W, 1, ACC); center(5, t, 1, 2, WHITE); }
void hint_bar(const char *l, const char *r) { fill(0, 302, W, 18, PANEL); text(6, 307, l, 1, 1, WHITE); text(W - 6 - slen(r) * 8, 307, r, 1, 1, WHITE); }
