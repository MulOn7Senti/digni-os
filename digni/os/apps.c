/* Files, photos, offline page reader, calculator, stopwatch, light, settings, wallpapers. */
#include "os.h"
const char *const wall_names[WALLS] = { "Night hills", "Sunset sea", "Northern lights", "Green valley", "Retro sun", "Plain dark" };

static void vgrad(uint16_t *o, int y0, int y1, uint16_t a, uint16_t b) { int x, y; for (y = y0; y < y1; y++) { uint16_t c = mix(a, b, (y - y0) * 32 / (y1 - y0)); for (x = 0; x < W; x++) o[y * W + x] = c; } }
static void ridge(uint16_t *o, int base, int amp, int f1, int f2, int ph, uint16_t c, uint16_t c2)
{ int x, y; for (x = 0; x < W; x++) { int t = base - (isin(x * f1 / 10 + ph) * amp + isin(x * f2 / 10 + ph * 3) * amp / 2) / 256; if (t < 0) t = 0; for (y = t; y < H; y++) o[y * W + x] = mix(c, c2, (y - t) * 32 / (H - t + 1)); } }
static void odisc(uint16_t *o, int cx, int cy, int r, uint16_t a, uint16_t b, int cut)
{ int x, y; for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) if (x * x + y * y <= r * r && cx + x >= 0 && cx + x < W && cy + y >= 0 && cy + y < H) { if (cut && y > 0 && (y * 2 / 9) % 2 && (y % 9) < 2 + y / 14) continue; o[(cy + y) * W + cx + x] = mix(a, b, (y + r) * 32 / (2 * r + 1)); } }
void wall_make(int s, uint16_t *o)
{
	int i, x, y; uint32_t r = 12345;
	switch (s) {
	case 0: vgrad(o, 0, H, RGB(8, 10, 40), RGB(70, 60, 120));
		for (i = 0; i < 90; i++) { r = r * 1103515245u + 12345; x = (r >> 16) % W; r = r * 1103515245u + 12345; y = (r >> 16) % 190; o[y * W + x] = mix(o[y * W + x], WHITE, 10 + (r >> 8) % 22); }
		odisc(o, 185, 60, 20, RGB(255, 250, 225), RGB(225, 215, 190), 0); odisc(o, 177, 55, 17, RGB(24, 25, 60), RGB(26, 27, 64), 0);
		ridge(o, 215, 22, 17, 41, 30, RGB(60, 55, 110), RGB(40, 36, 80)); ridge(o, 250, 18, 24, 60, 100, RGB(36, 34, 78), RGB(20, 20, 48)); ridge(o, 285, 12, 30, 77, 200, RGB(16, 18, 40), RGB(8, 9, 22)); break;
	case 1: vgrad(o, 0, 190, RGB(60, 40, 110), RGB(255, 150, 90)); odisc(o, 120, 160, 42, RGB(255, 235, 150), RGB(255, 150, 80), 0); vgrad(o, 190, H, RGB(200, 100, 90), RGB(30, 25, 70));
		for (y = 192; y < H; y += 3) { int wd = 44 - (y - 190) / 5 + isin(y * 40) * 10 / 256; for (x = 120 - wd; x < 120 + wd; x++) if (x >= 0 && x < W && (x * 7 + y * 13) % 5) o[y * W + x] = mix(o[y * W + x], RGB(255, 220, 140), 16); } break;
	case 2: vgrad(o, 0, H, RGB(4, 8, 26), RGB(10, 30, 50));
		for (i = 0; i < 70; i++) { r = r * 1103515245u + 12345; x = (r >> 16) % W; r = r * 1103515245u + 12345; y = (r >> 16) % 240; o[y * W + x] = mix(o[y * W + x], WHITE, 14); }
		for (i = 0; i < 3; i++) for (x = 0; x < W; x++) { int c = 90 + i * 34 + isin(x * (13 + i * 5) / 10 + i * 100) * 22 / 256 + isin(x * 5 + i * 40) * 5 / 256, h = 70 + isin(x * 3 + i * 77) * 22 / 256; for (y = 0; y < h; y++) if (c - y >= 0) { uint16_t *p = &o[(c - y) * W + x]; *p = mix(*p, i == 1 ? RGB(150, 90, 230) : RGB(60, 240, 150), (h - y) * 15 / h); } }
		ridge(o, 280, 14, 21, 52, 60, RGB(6, 14, 22), RGB(2, 5, 10)); break;
	case 3: vgrad(o, 0, 210, RGB(90, 170, 240), RGB(215, 235, 250)); vgrad(o, 210, H, RGB(215, 235, 250), RGB(215, 235, 250)); odisc(o, 60, 62, 22, RGB(255, 245, 180), RGB(255, 225, 120), 0);
		for (i = 0; i < 9; i++) { static const uint8_t cx[9] = { 140, 156, 172, 148, 164, 190, 202, 212, 60 }, cy[9] = { 70, 62, 70, 74, 74, 110, 104, 111, 130 }, cr[9] = { 11, 14, 11, 9, 9, 8, 11, 8, 0 }; if (cr[i]) odisc(o, cx[i], cy[i], cr[i], WHITE, RGB(235, 242, 250), 0); }
		ridge(o, 205, 16, 15, 33, 40, RGB(120, 190, 140), RGB(90, 160, 110)); ridge(o, 240, 16, 20, 47, 130, RGB(80, 170, 90), RGB(50, 130, 70)); ridge(o, 280, 10, 26, 61, 220, RGB(50, 130, 60), RGB(24, 84, 40)); break;
	case 4: vgrad(o, 0, 200, RGB(20, 8, 50), RGB(170, 30, 120)); odisc(o, 120, 140, 62, RGB(255, 230, 90), RGB(255, 60, 140), 1); vgrad(o, 200, H, RGB(40, 6, 60), RGB(10, 2, 24));
		for (i = 0; i < 12; i++) { y = 200 + i * i * 120 / 121; if (y < H) for (x = 0; x < W; x++) o[y * W + x] = RGB(255, 80, 200); }
		for (i = -12; i <= 12; i++) for (y = 200; y < H; y++) { x = 120 + i * (8 + (y - 200) * 32 / 120); if (x >= 0 && x < W) o[y * W + x] = RGB(200, 60, 190); } break;
	default: vgrad(o, 0, H, RGB(28, 34, 52), RGB(10, 12, 20));
	}
}

/* ---- files ---------------------------------------------------------------- */
#define MAXF 200
static fs_item items[MAXF];
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int ends(const char *n, const char *x) { int a = slen(n), b = slen(x), i; if (a < b) return 0; for (i = 0; i < b; i++) if (lower(n[a - b + i]) != x[i]) return 0; return 1; }
static int kind(const fs_item *f) { return f->dir ? 1 : ends(f->name, ".jpg") || ends(f->name, ".jpeg") ? 2 : ends(f->name, ".htm") || ends(f->name, ".html") || ends(f->name, ".txt") || ends(f->name, ".md") ? 3 : ends(f->name, ".elf") ? 4 : ends(f->name, ".dgv") || ends(f->name, ".avi") ? 5 : 0; }
static int order(const fs_item *a, const fs_item *b) { int i; if (a->dir != b->dir) return b->dir - a->dir; for (i = 0; a->name[i] && lower(a->name[i]) == lower(b->name[i]); i++); return lower(a->name[i]) - lower(b->name[i]); }
static void join(char *out, const char *dir, const char *n, int max) { scopy(out, dir, max); if (slen(out) && out[slen(out) - 1] != '/') scat(out, "/", max); scat(out, n, max); }

static int photo_view(const char *dir, int n, int at)
{
	char p[160]; int k, r, i, info = 0;
	for (;;) {
		join(p, dir, items[at].name, sizeof p); center(150, "Loading...", 1, 2, WHITE); flush();
		r = fs_load(p, filebuf, filebuf_size); fill(0, 0, W, H, BLACK);
		if (r > 0) r = jpeg_draw(filebuf, (uint32_t)r, fb, W, H);
		dirty(0, 0, W, H);
		if (r) { center(140, r == -2 ? "This photo type or" : "Cannot open", 1, 2, WARN); center(164, r == -2 ? "size is not supported" : "this photo", 1, 2, WARN); }
		if (info) { blend(0, 296, W, 24, BLACK, 20); textn(6, 304, items[at].name, 28, 1, 1, WHITE); }
		flush();
		for (;;) {
			k = ev();
			if (k == K_RED || k == K_SOFTR) return at;
			if (k == K_OK) { info = !info; break; }
			if (k == K_SOFTL && !r) { uint16_t *w = wall_ptr(); for (i = 0; i < W * H; i++) w[i] = fb[i]; if (info) wall_refresh(); message("Wallpaper set", "until you switch off", "OK", ""); break; }
			if (k == K_LEFT || k == K_RIGHT || k == K_UP || k == K_DOWN) { int d = k == K_LEFT || k == K_UP ? n - 1 : 1, t = at; do t = (t + d) % n; while (kind(&items[t]) != 2 && t != at); if (t != at) { at = t; break; } }
			wait_ms(8);
		}
	}
}

/* ---- offline page reader --------------------------------------------------- */
typedef struct { uint32_t off; uint8_t len, st; short link; } line_t;   /* st: 0 text 1 heading 2 list 3 rule 4 code */
#define MAXL 6000
#define MAXLINK 300
static line_t L[MAXL]; static int nl; static uint32_t linkoff[MAXLINK]; static int nlink;
static char *tx; static uint32_t tn, tmax; static char wd[64]; static int wl, col, cols; static uint8_t st; static short lk; static uint32_t lstart; static int blank;
static void eol(int force) { if (col || force) { if (nl < MAXL && (col || !blank)) { L[nl].off = lstart; L[nl].len = (uint8_t)col; L[nl].st = st; L[nl].link = -1; nl++; } blank = !col; } lstart = tn; col = 0; }
static void outc(int c) { if (tn < tmax) tx[tn++] = (char)c; }
static void word(void)
{
	int i; if (!wl) return;
	if (col && col + 1 + wl > cols) eol(1);
	if (col) { outc(' '); col++; }
	for (i = 0; i < wl; i++) { if (col >= cols) eol(1); outc(wd[i]); col++; }
	wl = 0;
}
static int tagis(const char *t, const char *n) { int i; for (i = 0; n[i]; i++) if (lower(t[i]) != n[i]) return 0; return !((t[i] >= 'a' && t[i] <= 'z') || (t[i] >= 'A' && t[i] <= 'Z') || (t[i] >= '0' && t[i] <= '9')); }
static void putch(int c) { if (c <= 32) word(); else { if (wl == 63) word(); wd[wl++] = (char)c; } }
static int fold(int c)      /* letters the font does not have -> the plain letter */
{
	static const char t[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
	if (c < 127) return c;
	if (c == 160) return ' ';
	if (c >= 192 && c < 256) return t[c - 192];
	switch (c) { case 0x160: return 'S'; case 0x161: return 's'; case 0x17d: return 'Z'; case 0x17e: return 'z'; case 0x2013: case 0x2014: return '-'; case 0x2018: case 0x2019: return '\''; case 0x201c: case 0x201d: case 0x201e: return '"'; case 0x2022: return '*'; case 0x2026: return '.'; case 0x20ac: return 'E'; }
	return c > 255 ? '?' : ' ';
}
static void layout(const uint8_t *s, int n, int html)
{
	int i = 0, pre = 0, c; const char *skip = 0; short curlink = -1; int linkline = 0;
	nl = nlink = wl = col = 0; tn = lstart = 0; st = 0; lk = -1; cols = 29; blank = 1;
	while (i < n) {
		c = s[i];
		if (html && c == '<') {
			const char *t = (const char *)s + i + 1; int close = *t == '/', j = i + 1, q = 0;
			if (n - i > 4 && t[0] == '!' && t[1] == '-' && t[2] == '-') { j = i + 4; while (j + 2 < n && !(s[j] == '-' && s[j + 1] == '-' && s[j + 2] == '>')) j++; i = j + 3; continue; }
			while (j < n && (q || s[j] != '>')) { if (q) { if (s[j] == q) q = 0; } else if (s[j] == '"' || (s[j] == '\'' && s[j - 1] == '=')) q = s[j]; j++; }
			if (close) t++;
			if (skip) { if (close && tagis(t, skip)) skip = 0; i = j + 1; continue; }
			if (!close && tagis(t, "script")) skip = "script"; else if (!close && tagis(t, "style")) skip = "style"; else if (!close && tagis(t, "title")) skip = "title";
			else if ((t[0] == 'h' || t[0] == 'H') && t[1] >= '1' && t[1] <= '6') { word(); eol(0); eol(1); st = close ? 0 : 1; cols = close ? 29 : 14; }
			else if (tagis(t, "br")) { word(); eol(1); }
			else if (tagis(t, "hr")) { word(); eol(0); st = 3; col = 1; outc('-'); eol(1); st = 0; }
			else if (tagis(t, "li")) { word(); eol(0); if (!close) { wd[wl++] = '*'; word(); } }
			else if (tagis(t, "pre")) { word(); eol(0); pre = !close; st = close ? 0 : 4; }
			else if (tagis(t, "p") || tagis(t, "div") || tagis(t, "ul") || tagis(t, "ol") || tagis(t, "table") || tagis(t, "blockquote") || tagis(t, "section")) { word(); eol(0); if (!tagis(t, "div")) eol(1); }
			else if (tagis(t, "tr") || tagis(t, "dt") || tagis(t, "dd")) { word(); eol(0); }
			else if (tagis(t, "td") || tagis(t, "th")) word();
			else if (tagis(t, "a")) {
				if (close) { word(); if (curlink >= 0) { int a = linkline; if (a < nl || col) { eol(0); for (; a < nl; a++) L[a].link = curlink; } } curlink = -1; }
				else { int k = i; word(); for (; k + 5 < j; k++) if (lower(s[k]) == 'h' && lower(s[k + 1]) == 'r' && lower(s[k + 2]) == 'e' && lower(s[k + 3]) == 'f' && s[k + 4] == '=') break;
					if (k + 5 < j && nlink < MAXLINK) { int e = s[k + 5] == '"' || s[k + 5] == '\'' ? s[k + 5] : ' '; k += e == ' ' ? 5 : 6; eol(0); linkoff[nlink] = tn; while (k < j && s[k] != e) outc(s[k++]); outc(0); lstart = tn; curlink = (short)nlink++; linkline = nl; } }
			}
			i = j + 1; continue;
		}
		if (skip) { i++; continue; }
		if (html && c == '&') {
			static const struct { const char *n; char c; } en[] = { { "amp;", '&' }, { "lt;", '<' }, { "gt;", '>' }, { "quot;", '"' }, { "apos;", '\'' }, { "nbsp;", ' ' }, { "ndash;", '-' }, { "mdash;", '-' }, { "auml;", 'a' }, { "ouml;", 'o' }, { "uuml;", 'u' }, { "otilde;", 'o' } };
			unsigned k; int m, v = 0;
			for (k = 0; k < sizeof en / sizeof *en; k++) { for (m = 0; en[k].n[m] && i + 1 + m < n && s[i + 1 + m] == en[k].n[m]; m++); if (!en[k].n[m]) break; }
			if (k < sizeof en / sizeof *en) { putch(en[k].c); i += 1 + m; continue; }
			if (i + 2 < n && s[i + 1] == '#') { m = i + 2; if (lower(s[m]) == 'x') { m++; for (; m < n && s[m] != ';' && m < i + 9; m++) { int g = lower(s[m]); v = v * 16 + (g >= 'a' ? g - 87 : g - 48); } } else for (; m < n && s[m] >= '0' && s[m] <= '9' && m < i + 9; m++) v = v * 10 + s[m] - 48; putch(fold(v)); i = m + (m < n && s[m] == ';'); continue; }
		}
		if (c >= 0xc2 && c < 0xe0 && i + 1 < n) { c = (c & 31) << 6 | (s[i + 1] & 63); i += 2; }
		else if (c >= 0xe0 && c < 0xf0 && i + 2 < n) { c = (c & 15) << 12 | (s[i + 1] & 63) << 6 | (s[i + 2] & 63); i += 3; if (c == 0xfeff) continue; }
		else if (c >= 0xf0 && i + 3 < n) { c = 0xffff; i += 4; }
		else i++;
		c = fold(c);
		if (pre) { if (c == '\n') eol(1); else if (c >= 32) { if (col >= cols) eol(1); outc(c); col++; } }
		else if (!html && c == '\n') { word(); eol(1); }
		else putch(c);
	}
	word(); eol(0);
}
static int reader(const char *path0)
{
	static char hist[8][160]; static int hpos[8]; int hn = 0, top = 0, sel = -1, r, i, k, y, html; char path[160], *t;
	scopy(path, path0, sizeof path);
load:
	fill(0, 0, W, H, DARK); title_bar("Loading..."); flush();
	r = fs_load(path, filebuf, filebuf_size / 2 - 1);
	if (r < 0) { message(r == -2 ? "Page too big" : "Page not found", path, "OK", ""); if (!hn) return 0; hn--; scopy(path, hist[hn], 160); top = hpos[hn]; goto load; }
	filebuf[r] = 0; tx = (char *)filebuf + filebuf_size / 2; tmax = filebuf_size / 2 - 1;
	html = !(ends(path, ".txt") || ends(path, ".md")); layout(filebuf, r, html); tx[tn] = 0; sel = -1;
	for (;;) {
		if (top > nl - 5) top = nl - 5;
		if (top < 0) top = 0;
		fill(0, 0, W, H, RGB(248, 246, 238)); y = 30;
		for (i = top; i < nl && y < 286; i++) {
			uint16_t c = L[i].link >= 0 ? RGB(20, 80, 200) : L[i].st == 4 ? RGB(90, 60, 20) : RGB(25, 28, 36);
			if (L[i].link >= 0 && L[i].link == sel) fill(0, y - 1, W, 18, RGB(255, 225, 130));
			if (L[i].st == 3) { fill(8, y + 6, W - 16, 1, GREY); y += 14; continue; }
			if (L[i].st == 1) { textn(4, y, tx + L[i].off, L[i].len, 2, 2, L[i].link >= 0 ? c : RGB(160, 50, 30)); y += 20; }
			else { textn(4, y, tx + L[i].off, L[i].len, 1, 2, c); if (L[i].link >= 0) fill(4, y + 15, L[i].len * 8, 1, c); y += L[i].len ? 18 : 9; }
		}
		t = path; for (k = 0; path[k]; k++) if (path[k] == '/') t = path + k + 1;
		{ char b[29]; scopy(b, t, 29); title_bar(b); }
		if (nl > 14) { int bh = 260 * 14 / nl, by; if (bh < 10) bh = 10; by = 30 + (260 - bh) * top / (nl > 5 ? nl - 5 : 1); fill(W - 3, by, 3, bh, ACC); }
		hint_bar(sel >= 0 ? "OK = open link" : "UP/DOWN, 2/8 page", "Back"); flush();
		for (;;) {
			k = ev();
			if (k == K_RED) return 0;
			if (k == K_SOFTR || k == K_LEFT) { if (!hn) return 0; hn--; scopy(path, hist[hn], 160); top = hpos[hn]; goto load; }
			if (k == K_8 || k == K_VOLDN) { top += 13; sel = -1; break; }
			if (k == K_2 || k == K_VOLUP) { top -= 13; sel = -1; break; }
			if (k == K_DOWN) { int f = -1; for (i = top; i < nl && i < top + 14; i++) if (L[i].link > sel && L[i].link >= 0) { f = L[i].link; break; } if (f >= 0) sel = f; else top += 3; break; }
			if (k == K_UP) { int f = -1; for (i = top; i < nl && i < top + 14; i++) if (L[i].link >= 0 && L[i].link < sel) f = L[i].link; if (f >= 0) sel = f; else { sel = -1; top -= 3; } break; }
			if (k == K_OK && sel >= 0) {
				const char *u = tx + linkoff[sel]; char np[160], uu[120]; int q; scopy(uu, u, sizeof uu); for (q = 0; uu[q]; q++) if (uu[q] == '#' || uu[q] == '?') uu[q] = 0;
				for (q = 0; uu[q] && uu[q] != ':'; q++);
				if (uu[q] == ':') { message("That page is online.", "This phone has no internet", "OK", ""); break; }
				if (!uu[0]) { top = 0; break; }
				if (uu[0] == '/') scopy(np, uu, sizeof np);
				else { const char *v = uu; scopy(np, path, sizeof np); for (q = slen(np); q > 0 && np[q - 1] != '/'; q--); np[q] = 0; while (v[0] == '.' && (v[1] == '/' || (v[1] == '.' && v[2] == '/'))) { if (v[1] == '.') { q = slen(np); if (q > 1) { q--; while (q > 0 && np[q - 1] != '/') q--; np[q] = 0; } v += 3; } else v += 2; } scat(np, v, sizeof np); }
				if (hn == 8) { for (q = 0; q < 7; q++) { scopy(hist[q], hist[q + 1], 160); hpos[q] = hpos[q + 1]; } hn = 7; }
				scopy(hist[hn], path, 160); hpos[hn++] = top; scopy(path, np, sizeof path); top = 0; goto load;
			}
			wait_ms(8);
		}
	}
}
int open_file(const char *p) { if (ends(p, ".elf")) { if (hw_can_launch()) { fill(0, 0, W, H, BLACK); center(150, "Starting...", 1, 2, WHITE); flush(); hw_launch(p); } else message("Not from here yet", "Home, *, then pick it", "OK", ""); return 0; } return reader(p); }

void app_files(const char *start, const char *title)
{
	char cwd[160], p[160], sz[16]; int n, sel = 0, top = 0, i, k; fs_item t; int depth0;
	scopy(cwd, start, sizeof cwd); depth0 = slen(cwd);
again:
	fill(0, 0, W, H, DARK); title_bar("Loading..."); flush();
	n = fs_ready() ? fs_list(cwd, items, MAXF) : -1;
	if (n < 0) { message(fs_ready() ? "Folder not found" : "No SD card", fs_ready() ? cwd : "Put one in and try again", "OK", ""); return; }
	for (i = 0, k = 0; i < n; i++) if (items[i].name[0] != '.') items[k++] = items[i];
	n = k;
	for (i = 1; i < n; i++) { t = items[i]; for (k = i; k > 0 && order(&t, &items[k - 1]) < 0; k--) items[k] = items[k - 1]; items[k] = t; }
	if (sel >= n) sel = 0;
	for (;;) {
		if (sel < top) top = sel;
		if (sel > top + 8) top = sel - 8;
		fill(0, 0, W, H, DARK); title_bar(cwd[1] && !title ? cwd : title ? title : "Files");
		if (!n) center(150, "Nothing here", 1, 2, GREY);
		for (i = top; i < n && i < top + 9; i++) {
			static const uint16_t kc[6] = { GREY, WARN, RGB(120, 200, 255), RGB(240, 240, 240), GOOD, RGB(200, 140, 255) }; static const char *const kn[6] = { "?", "DIR", "IMG", "TXT", "APP", "VID" }; int y = 32 + (i - top) * 30, kd = kind(&items[i]);
			if (i == sel) rrect(4, y, W - 8, 28, 6, RGB(40, 90, 150));
			rrect(9, y + 5, 30, 18, 4, kc[kd]); text(24 - slen(kn[kd]) * 4, y + 10, kn[kd], 1, 1, BLACK);
			textn(46, y + 6, items[i].name, 18, 1, 2, WHITE);
			if (!items[i].dir) { num(sz, (int)((items[i].size + 1023) / 1024), 0, ' '); scat(sz, "K", 16); text(W - 10 - slen(sz) * 8, y + 10, sz, 1, 1, GREY); }
		}
		hint_bar("OK = open", "Back"); flush();
		for (;;) {
			k = ev();
			if (k == K_RED) return;
			if (k == K_SOFTR || k == K_LEFT) { i = slen(cwd); if (i <= depth0) return; while (i > 0 && cwd[i - 1] != '/') i--; if (i > 1) i--; cwd[i < 1 ? 1 : i] = 0; if (i <= 1) scopy(cwd, "/", sizeof cwd); sel = top = 0; goto again; }
			if (n && (k == K_DOWN || k == K_8)) { sel = (sel + 1) % n; break; }
			if (n && (k == K_UP || k == K_2)) { sel = (sel + n - 1) % n; break; }
			if (n && (k == K_OK || k == K_SOFTL || k == K_RIGHT)) {
				int kd = kind(&items[sel]); join(p, cwd, items[sel].name, sizeof p);
				if (kd == 1) { scopy(cwd, p, sizeof cwd); sel = top = 0; goto again; }
				if (kd == 2) sel = photo_view(cwd, n, sel); else if (kd == 5) { extern void awake(int); awake(1); video_play(p, items[sel].name); awake(0); } else if (kd) { open_file(p); goto again; } else message("Cannot open this", "type of file", "OK", "");
				break;
			}
			wait_ms(8);
		}
	}
}

/* ---- calculator: fixed point with 4 decimals ------------------------------- */
typedef long long i64;
static void fmt(char *o, i64 v) { char t[24]; int n = 0, neg = v < 0, d = 0, i; if (neg) v = -v; for (i = 0; i < 4; i++) { int g = (int)(v % 10); v /= 10; if (g || d) { t[n++] = (char)('0' + g); d = 1; } } if (d) t[n++] = '.'; do { t[n++] = (char)('0' + (int)(v % 10)); v /= 10; } while (v); if (neg) *o++ = '-'; while (n) *o++ = t[--n]; *o = 0; }
int calc_op(i64 a, i64 b, int op, i64 *r)          /* values are times 10000; 0 = error */
{
	const i64 M = 999999999LL * 10000; i64 x, y; int s = 1;
	if (op == '+') *r = a + b; else if (op == '-') *r = a - b;
	else { if (a < 0) { a = -a; s = -s; } if (b < 0) { b = -b; s = -s; }
		if (op == '*') { x = a / 10000; y = a % 10000; if (x && b > M / x) return 0; *r = s * (x * b + (y * b + 5000) / 10000); }
		else { if (!b) return 0; *r = s * ((a * 10000 + b / 2) / b); } }
	return *r <= M && *r >= -M;
}
void app_calc(void)
{
	i64 acc = 0, cur = 0; int op = 0, dec = 0, typed = 0, err = 0, k, neg = 0; char s[32], q[32];
	for (;;) {
		fill(0, 0, W, H, DARK); title_bar("Calculator"); rrect(8, 36, 224, 74, 8, RGB(210, 225, 205));
		q[0] = 0; if (op) { fmt(q, acc); k = slen(q); q[k] = ' '; q[k + 1] = (char)(op == '*' ? 'x' : op); q[k + 2] = 0; } text(222 - slen(q) * 8, 44, q, 1, 2, RGB(70, 90, 70));
		if (err) scopy(s, "Error", 32); else { fmt(s, typed || !op ? (neg ? -cur : cur) : 0); if (typed && dec == 1) scat(s, ".", 32); } k = slen(s) > 13 ? 1 : 2; text(222 - slen(s) * 8 * k, 74, s, k, 3, BLACK);
		{ static const char *const h[] = { "+", "UP", "-", "DOWN", "x", "LEFT", "/", "RIGHT", "=", "MIDDLE", ".", "STAR *", "+/-", "HASH #" }; int i; for (i = 0; i < 7; i++) { int x = 12 + (i & 1) * 112, y = 122 + (i >> 1) * 40; rrect(x, y, 104, 34, 6, PANEL); rrect(x + 4, y + 4, 30, 26, 5, RGB(70, 80, 110)); text(x + 19 - slen(h[i * 2]) * 4, y + 9, h[i * 2], 1, 2, WHITE); text(x + 40, y + 13, h[i * 2 + 1], 1, 1, GREY); } }
		hint_bar("Clear", "Back"); flush();
		do { k = ev(); if (!k) wait_ms(8); } while (!k);
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_SOFTL || err) { acc = cur = 0; op = dec = typed = err = neg = 0; if (k == K_SOFTL) continue; }
		if (k >= K_0 && k <= K_9) { int d = k - K_0; if (!typed) { cur = 0; dec = neg = 0; typed = 1; } if (dec) { static const int p[5] = { 0, 1000, 100, 10, 1 }; if (dec <= 4) { cur += (i64)d * p[dec]; dec++; } } else if (cur < 99999999LL * 10000) cur = cur * 10 + (i64)d * 10000; }
		else if (k == K_STAR) { if (!typed) { cur = 0; typed = 1; neg = 0; } if (!dec) dec = 1; }
		else if (k == K_HASH) { neg = !neg; typed = 1; }
		else {
			int o = k == K_UP ? '+' : k == K_DOWN ? '-' : k == K_LEFT ? '*' : k == K_RIGHT ? '/' : k == K_OK ? '=' : 0; i64 v = neg ? -cur : cur, r;
			if (!o) continue;
			if (op && typed) { if (calc_op(acc, v, op, &r)) acc = r; else err = 1; } else if (!op) acc = v;
			if (o == '=') { op = 0; cur = acc < 0 ? -acc : acc; neg = acc < 0; } else { op = o; neg = 0; }
			typed = 0; dec = 0;
		}
	}
}
void app_watch(void)
{
	uint32_t t0 = 0, acc = 0, lap[6], shown = ~0u; int run = 0, nlap = 0, k, i, full = 1; char s[16];
	for (;;) {
		uint32_t t = acc + (run ? ms() - t0 : 0);
		if (full) { fill(0, 0, W, H, DARK); title_bar("Stopwatch"); for (i = 0; i < nlap; i++) { char b[24]; scopy(b, "Lap ", 24); num(b + 4, i + 1, 0, ' '); text(30, 170 + i * 20, b, 1, 2, GREY); num(s, (int)(lap[i] / 60000), 2, '0'); s[2] = ':'; num(s + 3, (int)(lap[i] / 1000 % 60), 2, '0'); s[5] = '.'; num(s + 6, (int)(lap[i] / 100 % 10), 1, '0'); text(130, 170 + i * 20, s, 1, 2, WHITE); } hint_bar(run ? "OK stop  Lap" : "OK start  Reset", "Back"); shown = ~0u; full = 0; }
		if (t / 100 != shown) { shown = t / 100; num(s, (int)(t / 60000), 2, '0'); s[2] = ':'; num(s + 3, (int)(t / 1000 % 60), 2, '0'); s[5] = '.'; num(s + 6, (int)(t / 100 % 10), 1, '0'); fill(8, 70, 224, 60, DARK); center(76, s, 3, 5, run ? GOOD : WHITE); flush(); }
		k = ev();
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_OK) { if (run) { acc += ms() - t0; run = 0; } else { t0 = ms(); run = 1; } full = 1; }
		if (k == K_SOFTL) { if (run) { if (nlap == 6) { for (i = 0; i < 5; i++) lap[i] = lap[i + 1]; nlap = 5; } lap[nlap++] = t; } else { acc = 0; nlap = 0; } full = 1; }
		wait_ms(8);
	}
}
void app_torch(void)
{
	static const char *const n[4] = { "Flashlight", "Small light", "Outer screen", "White screen" }; int sel = 0, k, i;
	for (;;) {
		fill(0, 0, W, H, DARK); title_bar("Light");
		for (i = 0; i < 4; i++) {
			int y = 40 + i * 60, on = i < 3 && lamp_on[i]; rrect(8, y, 224, 52, 8, i == sel ? RGB(40, 90, 150) : PANEL); text(18, y + 18, n[i], 1, 2, WHITE);
			if (i < 3) { rrect(176, y + 14, 44, 24, 12, on ? GOOD : RGB(80, 88, 110)); disc(on ? 208 : 188, y + 26, 9, WHITE); } else text(204, y + 18, ">", 1, 2, WHITE);
		}
		center(286, "TORCH button works everywhere", 1, 1, GREY); hint_bar("OK = on/off", "Back"); flush();
		do { k = ev(); if (!k) wait_ms(8); if (k == K_TORCH) break; } while (!k);
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_DOWN || k == K_8) sel = (sel + 1) & 3;
		if (k == K_UP || k == K_2) sel = (sel + 3) & 3;
		if (k >= K_1 && k <= K_3) { sel = k - K_1; k = K_OK; }
		if (k == K_OK || k == K_SOFTL || k == K_5) {
			if (sel < 3) lamp(sel, !lamp_on[sel]);
			else { static const uint16_t col[4] = { WHITE, RGB(255, 200, 120), RGB(255, 40, 30), RGB(60, 120, 255) }; int c = 0; hw_light(8); for (;;) { fill(0, 0, W, H, col[c]); flush(); do { k = ev(); if (!k) wait_ms(8); } while (!k); if (k == K_LEFT || k == K_RIGHT) c = (c + (k == K_LEFT ? 3 : 1)) & 3; else if (k != K_TORCH) break; } hw_light(bright); }
		}
	}
}

extern int wall_style, sleep_s;
void app_settings(void)
{
	int sel = 0, k, i; char s[24];
	for (;;) {
		fill(0, 0, W, H, DARK); title_bar("Settings");
		for (i = 0; i < 5; i++) {
			static const char *const n[5] = { "Wallpaper", "Outer clock", "Brightness", "Screen off", "About" }; int y = 31 + i * 51;
			rrect(8, y, 224, 47, 8, i == sel ? RGB(40, 90, 150) : PANEL); text(18, y + 5, n[i], 1, 2, WHITE);
			if (i == 0) scopy(s, wall_style < WALLS ? wall_names[wall_style] : "Your photo", 24); else if (i == 1) scopy(s, outer_names[outer_style], 24); else if (i == 2) { num(s, bright, 0, ' '); scat(s, " of 8", 24); } else if (i == 3) { if (sleep_s) { num(s, sleep_s, 0, ' '); scat(s, " seconds", 24); } else scopy(s, "never", 24); } else scopy(s, "DigniOS 1.3", 24);
			text(18, y + 25, s, 1, 2, ACC); if (i < 4 && i == sel) { text(200, y + 16, "<", 1, 2, WHITE); text(216, y + 16, ">", 1, 2, WHITE); }
		}
		center(290, "Kept until you switch off", 1, 1, GREY); hint_bar("LEFT/RIGHT", "Back"); flush();
		do { k = ev(); if (!k) wait_ms(8); } while (!k);
		if (k == K_RED || k == K_SOFTR) return;
		if (k == K_DOWN) sel = (sel + 1) % 5;
		if (k == K_UP) sel = (sel + 4) % 5;
		if (k == K_LEFT || k == K_RIGHT || k == K_OK) {
			int d = k == K_LEFT ? -1 : 1;
			if (sel == 0) { int st = wall_style >= WALLS ? 0 : (wall_style + d + WALLS) % WALLS; uint16_t *w = wall_ptr(); wall_make(st, w); wall_style = st; for (i = 0; i < W * H; i++) fb[i] = w[i]; dirty(0, 0, W, H); shadow_center(270, wall_names[wall_style], 1, 2, WHITE); flush(); { uint32_t t = ms(); while (ms() - t < 900) wait_ms(20); } }
			if (sel == 1) { outer_style = (outer_style + d + OUTERS) % OUTERS; outer_redraw(); outer_light(1); }
			if (sel == 2) { bright += d; if (bright < 1) bright = 1; if (bright > 8) bright = 8; hw_light(bright); }
			if (sel == 3) { static const short o[5] = { 15, 30, 60, 120, 0 }; for (i = 0; i < 5 && o[i] != sleep_s; i++); sleep_s = o[(i + d + 5) % 5]; }
			if (sel == 4) { message("DigniOS 1.3", "Home-made, runs from SD", "OK", ""); }
		}
	}
}
