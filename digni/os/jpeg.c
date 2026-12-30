/* Small baseline JPEG decoder (grey, 4:4:4, 4:2:2, 4:2:0, restart markers). Scales down to fit and centres. */
#include "os.h"
typedef struct { uint8_t bits[17], val[256]; int maxc[18], first[17], mincode[17]; } huff;
static huff HT[2][4]; static uint16_t QT[4][64]; static uint8_t qok, hok;
static const uint8_t *P, *E; static uint32_t bb; static int bn, bad;
static const uint8_t ZZ[64] = { 0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63 };

static int bit(void)
{
	if (!bn) { int c = 0; if (P < E) { c = *P; if (c == 0xff) { if (P + 1 < E && P[1] == 0) P += 2; else { c = 0; if (++bad > 64) return 0; } } else P++; } else if (++bad > 64) return 0; bb = (uint32_t)c; bn = 8; }
	return bb >> --bn & 1;
}
static int getn(int n) { int v = 0; while (n--) v = v << 1 | bit(); return v; }
static int ext(int v, int n) { return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
static int sym(const huff *h) { int c = 0, i; for (i = 1; i <= 16; i++) { c = c << 1 | bit(); if (h->bits[i] && c <= h->maxc[i]) { int k = h->first[i] + c - h->mincode[i]; if (k < 0 || k > 255) break; return h->val[k]; } } bad += 100; return 0; }
static void build(huff *h) { int i, c = 0, k = 0; for (i = 1; i <= 16; i++) { h->first[i] = k; h->mincode[i] = c; c += h->bits[i]; k += h->bits[i]; h->maxc[i] = c - 1; c <<= 1; } }

static void idct1(int *p, int st, int sh)       /* the usual 13-bit integer transform */
{
	int r = 1 << (sh - 1), z1, z2, z3, z4, z5, t0, t1, t2, t3, a0, a1, a2, a3;
	z2 = p[2 * st]; z3 = p[6 * st]; z1 = (z2 + z3) * 4433; t2 = z1 - z3 * 15137; t3 = z1 + z2 * 6270;
	t0 = (p[0] + p[4 * st]) * 8192; t1 = (p[0] - p[4 * st]) * 8192;
	a0 = t0 + t3; a3 = t0 - t3; a1 = t1 + t2; a2 = t1 - t2;
	t0 = p[7 * st]; t1 = p[5 * st]; t2 = p[3 * st]; t3 = p[st];
	z1 = t0 + t3; z2 = t1 + t2; z3 = t0 + t2; z4 = t1 + t3; z5 = (z3 + z4) * 9633;
	t0 *= 2446; t1 *= 16819; t2 *= 25172; t3 *= 12299; z1 *= -7373; z2 *= -20995; z3 = z3 * -16069 + z5; z4 = z4 * -3196 + z5;
	t0 += z1 + z3; t1 += z2 + z4; t2 += z2 + z3; t3 += z1 + z4;
	p[0] = (a0 + t3 + r) >> sh; p[7 * st] = (a0 - t3 + r) >> sh; p[st] = (a1 + t2 + r) >> sh; p[6 * st] = (a1 - t2 + r) >> sh;
	p[2 * st] = (a2 + t1 + r) >> sh; p[5 * st] = (a2 - t1 + r) >> sh; p[3 * st] = (a3 + t0 + r) >> sh; p[4 * st] = (a3 - t0 + r) >> sh;
}
static uint8_t c8(int v) { return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v; }
static void block(int *pred, const huff *dc, const huff *ac, const uint16_t *q, uint8_t *out, int stride)
{
	int b[64], i, k, s, rs, any = 0; for (i = 0; i < 64; i++) b[i] = 0;
	s = sym(dc) & 15; *pred += ext(getn(s), s); b[0] = *pred * q[0];
	for (k = 1; k < 64; k++) { rs = sym(ac); s = rs & 15; if (!s) { if (rs >> 4 != 15) break; k += 15; continue; } k += rs >> 4; if (k > 63) { bad += 100; break; } b[ZZ[k]] = ext(getn(s), s) * q[k]; any = 1; }
	if (!any) { uint8_t v = c8(((b[0] + 4) >> 3) + 128); for (i = 0; i < 64; i++) out[(i >> 3) * stride + (i & 7)] = v; return; }
	for (i = 0; i < 64; i++) if (b[i] > 16383 || b[i] < -16384) b[i] = 0;
	for (i = 0; i < 8; i++) idct1(b + i, 8, 11);
	for (i = 0; i < 8; i++) idct1(b + i * 8, 1, 18);
	for (i = 0; i < 64; i++) out[(i >> 3) * stride + (i & 7)] = c8(b[i] + 128);
}
int jpeg_draw(const uint8_t *d, uint32_t n, uint16_t *out, int ow, int oh)
{
	static uint8_t buf[3][16 * 16]; static short xm[W], ym[H];
	int w = 0, h = 0, nc = 0, hs[3], vs[3], tq[3], td[3], ta[3], id[3], hm = 1, vm = 1, ri = 0, i, j, x, y, dw, dh, ox, oy, pred[3] = { 0, 0, 0 }, cnt = 0, dy0, c;
	const uint8_t *p = d + 2, *e = d + n;
	if (n < 4 || d[0] != 0xff || d[1] != 0xd8) return -1;
	qok = hok = 0;
	for (;;) {
		int m, l;
		while (p < e && *p != 0xff) p++;
		while (p < e && *p == 0xff) p++;
		if (p + 3 > e) return -1;
		m = *p++; if (m == 0xd9) return -1;
		if ((m >= 0xd0 && m <= 0xd8) || m == 1) continue;
		l = p[0] << 8 | p[1]; if (l < 2 || p + l > e) return -1;
		if (m == 0xdb) { const uint8_t *q = p + 2; while (q < p + l) { int t = *q++; if ((t & 15) > 3 || q + (t >> 4 ? 128 : 64) > p + l) return -1; for (i = 0; i < 64; i++) { QT[t & 15][i] = t >> 4 ? (uint16_t)(q[0] << 8 | q[1]) : q[0]; q += t >> 4 ? 2 : 1; } qok |= 1 << (t & 15); } }
		else if (m == 0xc4) { const uint8_t *q = p + 2; while (q + 17 <= p + l) { int t = *q++, k = 0; huff *u; if ((t & 15) > 3 || t >> 4 > 1) return -1; u = &HT[t >> 4][t & 15]; for (i = 1; i <= 16; i++) { u->bits[i] = *q++; k += u->bits[i]; } if (k > 256 || q + k > p + l) return -1; for (i = 0; i < k; i++) u->val[i] = *q++; build(u); hok |= 1 << (t >> 4) * 4 + (t & 15); } }
		else if (m == 0xc0 || m == 0xc1) {
			if (l < 11 || p[2] != 8) return -1;
			h = p[3] << 8 | p[4]; w = p[5] << 8 | p[6]; nc = p[7]; if (!w || !h || w > 8000 || h > 8000 || (nc != 1 && nc != 3) || l < 8 + 3 * nc) return -1;
			for (i = 0; i < nc; i++) { id[i] = p[8 + i * 3]; hs[i] = p[9 + i * 3] >> 4; vs[i] = p[9 + i * 3] & 15; tq[i] = p[10 + i * 3] & 3; if (hs[i] < 1 || hs[i] > 2 || vs[i] < 1 || vs[i] > 2) return -1; if (hs[i] > hm) hm = hs[i]; if (vs[i] > vm) vm = vs[i]; }
			if (nc == 1) hs[0] = vs[0] = hm = vm = 1;
		} else if (m >= 0xc2 && m <= 0xcf && m != 0xc8 && m != 0xcc) return -2;       /* progressive and friends */
		else if (m == 0xdd) ri = p[2] << 8 | p[3];
		else if (m == 0xda) {
			if (!w || p[2] != nc || l < 6 + 2 * nc) return -1;
			for (i = 0; i < nc; i++) { for (j = 0; j < nc && id[j] != p[3 + i * 2]; j++); if (j == nc) return -1; td[j] = p[4 + i * 2] >> 4; ta[j] = p[4 + i * 2] & 15; if (td[j] > 3 || ta[j] > 3 || !(hok >> td[j] & 1) || !(hok >> (4 + ta[j]) & 1) || !(qok >> tq[j] & 1)) return -1; }
			p += l; break;
		}
		p += l;
	}
	dw = w; dh = h;
	if (dw > ow) { dh = dh * ow / dw; dw = ow; }
	if (dh > oh) { dw = dw * oh / dh; dh = oh; }
	if (dw < 1) dw = 1;
	if (dh < 1) dh = 1;
	ox = (ow - dw) / 2; oy = (oh - dh) / 2;
	for (i = 0; i < dw; i++) xm[i] = (short)(i * w / dw);
	for (i = 0; i < dh; i++) ym[i] = (short)(i * h / dh);
	P = p; E = e; bn = bad = 0; dy0 = 0;
	for (y = 0; y < h; y += 8 * vm) {
		int dx0 = 0, dy1 = dy0; while (dy1 < dh && ym[dy1] < y + 8 * vm) dy1++;
		for (x = 0; x < w; x += 8 * hm) {
			int dx1 = dx0, a, b;
			if (ri && cnt == ri) { bn = 0; cnt = 0; pred[0] = pred[1] = pred[2] = 0; while (P + 1 < E && !(P[0] == 0xff && P[1] >= 0xd0 && P[1] <= 0xd7)) P++; P += 2; }
			cnt++;
			for (c = 0; c < nc; c++) for (j = 0; j < vs[c]; j++) for (i = 0; i < hs[c]; i++) block(&pred[c], &HT[0][td[c]], &HT[1][ta[c]], QT[tq[c]], buf[c] + j * 128 + i * 8, 16);
			if (bad > 64) return y > h / 4 ? 0 : -1;
			while (dx1 < dw && xm[dx1] < x + 8 * hm) dx1++;
			for (b = dy0; b < dy1; b++) for (a = dx0; a < dx1; a++) {
				int sx = xm[a] - x, sy = ym[b] - y, Y = buf[0][(sy * vs[0] / vm) * 16 + sx * hs[0] / hm], r, g, l;
				if (nc == 3) { int u = buf[1][(sy * vs[1] / vm) * 16 + sx * hs[1] / hm] - 128, v = buf[2][(sy * vs[2] / vm) * 16 + sx * hs[2] / hm] - 128; r = c8(Y + ((v * 359 + 128) >> 8)); g = c8(Y - ((u * 88 + v * 183 + 128) >> 8)); l = c8(Y + ((u * 454 + 128) >> 8)); }
				else r = g = l = Y;
				out[(oy + b) * ow + ox + a] = RGB(r, g, l);
			}
			dx0 = dx1;
		}
		dy0 = dy1;
	}
	return 0;
}
