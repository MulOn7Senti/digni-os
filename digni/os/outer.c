/* Clock on the outer screen (128x160). Redrawn once a minute; the outside buttons light it for a few seconds. */
#include "os.h"
extern const uint8_t mv_font8x8[96][8];
#define OW 128
#define OH 160
static uint16_t ob[OW * OH]; int outer_style = 0; static int ready = -1, last = -1, lbat = -2; static uint32_t light_until, checked; static int lit;
const char *const outer_names[OUTERS] = { "Digital", "Analog", "Big numbers", "Off" };

static void of(int x, int y, int w, int h, uint16_t c) { int i, j; for (j = y < 0 ? 0 : y; j < y + h && j < OH; j++) for (i = x < 0 ? 0 : x; i < x + w && i < OW; i++) ob[j * OW + i] = c; }
static void ot(int x, int y, const char *s, int sx, int sy, uint16_t c) { int r, b; for (; *s; s++, x += 8 * sx) { const uint8_t *g = mv_font8x8[(*s < 32 || *s > 126 ? '?' : *s) - 32]; for (r = 0; r < 8; r++) for (b = 0; b < 8; b++) if (g[r] >> b & 1) of(x + b * sx, y + r * sy, sx, sy, c); } }
static void oc(int y, const char *s, int sx, int sy, uint16_t c) { ot((OW - slen(s) * 8 * sx) / 2, y, s, sx, sy, c); }
static void od(int cx, int cy, int r, uint16_t c) { int x, y; for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) of(cx + x, cy + y, 1, 1, c); }
static void hand(int deg, int len, int thick, uint16_t c) { int i; for (i = 0; i <= len * 2; i++) od(64 + isin(deg) * i / 512, 66 - isin(deg + 90) * i / 512, thick, c); }
static void grad(uint16_t a, uint16_t b) { int y; for (y = 0; y < OH; y++) of(0, y, OW, 1, mix(a, b, y * 32 / OH)); }
static int weekday(int d, int mo, int y) { static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; if (mo < 3) y--; return (y + y / 4 - y / 100 + y / 400 + t[mo - 1] + d) % 7; }

static void obat(int x, int y);
static void face(void)
{
	static const char *const dn[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }, *const mn[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	int h, m, s, d, mo, y, w, i, ok = hw_clock(&h, &m, &s, &d, &mo, &y, &w); char t[8], a[24];
	scopy(t, "--:--", 8); a[0] = 0;
	if (ok) { num(t, h, 2, '0'); t[2] = ':'; num(t + 3, m, 2, '0'); num(a, d, 0, ' '); scat(a, " ", 24); scat(a, mn[mo - 1], 24); w = weekday(d, mo, y); } else h = m = 0;
	if (outer_style == 0) { grad(RGB(16, 22, 60), RGB(70, 40, 110)); oc(42, t, 3, 5, WHITE); of(24, 90, 80, 2, ACC); if (ok) { oc(102, dn[w], 1, 2, WHITE); oc(124, a, 1, 2, RGB(190, 200, 235)); } }
	else if (outer_style == 1) {
		of(0, 0, OW, OH, RGB(10, 12, 20)); od(64, 66, 61, RGB(200, 205, 220)); od(64, 66, 58, RGB(24, 28, 44));
		for (i = 0; i < 60; i += 5) { int big = i % 15 == 0; od(64 + isin(i * 6) * 51 / 256, 66 - isin(i * 6 + 90) * 51 / 256, big ? 3 : 1, big ? WHITE : GREY); }
		if (ok) { hand((h % 12) * 30 + m / 2, 28, 2, WHITE); hand(m * 6, 44, 1, ACC); } od(64, 66, 4, ACC);
		if (ok) { scopy(t, dn[w], 4); scat(t, " ", 8); { char q[32]; scopy(q, t, 32); scat(q, a, 32); oc(138, q, 1, 2, WHITE); } }
	} else if (outer_style == 2) { of(0, 0, OW, OH, BLACK); t[2] = 0; oc(12, t, 7, 8, WHITE); oc(84, t + 3, 7, 8, ACC); }
	else { of(0, 0, OW, OH, BLACK); return; }
	if (outer_style == 0 && bat_pct >= 0) { num(t, bat_pct, 0, ' '); scat(t, "%", 8); ot(98 - slen(t) * 8, 7, t, 1, 1, WHITE); }
	if (outer_style == 2) obat(54, 150); else obat(outer_style ? 106 : 102, outer_style ? 2 : 6);
}
static void obat(int x, int y)
{
	uint16_t c = bat_plug ? ACC : bat_pct <= 15 ? BAD : bat_pct <= 30 ? WARN : GOOD; if (bat_pct < 0) return;
	of(x, y, 18, 9, WHITE); of(x + 1, y + 1, 16, 7, BLACK); of(x + 18, y + 2, 2, 5, WHITE); of(x + 2, y + 2, (bat_pct * 14 + 50) / 100, 5, c);
}
static void show(void) { hw_outer_push(ob); }
void outer_message(const char *a, const char *b) { if (ready != 1) return; of(0, 0, OW, OH, BLACK); oc(56, a, 2, 3, WHITE); oc(92, b, 1, 2, GREY); show(); last = -1; }
void outer_light(int on) { if (!on) { light_until = ms(); return; } if (ready == 1 && outer_style != OUTERS - 1) { light_until = ms() + 8000; if (!lit && !lamp_on[LAMP_OUTER]) hw_lamp(LAMP_OUTER, 1); lit = 1; } }
void outer_redraw(void) { last = -1; checked = 0; }
void outer_tick(void)                   /* called all the time from ev(); does something at most twice a second */
{
	uint32_t now = ms(); int h, m, s, d, mo, y, w;
	if (now - checked < 500 && last >= 0) return;
	checked = now;
	if (ready < 0) ready = hw_outer_init();
	if (ready != 1) { last = 0; return; }
	if (lit && (int32_t)(now - light_until) >= 0) { lit = 0; if (!lamp_on[LAMP_OUTER]) hw_lamp(LAMP_OUTER, 0); }
	m = hw_clock(&h, &m, &s, &d, &mo, &y, &w) ? m : 0;
	if (last == m && lbat == bat_pct * 2 + bat_plug) return;
	last = m; lbat = bat_pct * 2 + bat_plug; face(); show();
}
