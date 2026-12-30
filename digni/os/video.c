/* Silent video player: .dgv (made by tools/make_video.py) and Motion-JPEG .avi. Skips frames to keep the right speed. */
#include "os.h"
int fs_open(const char *path); int fs_read(void *b, uint32_t n); int fs_seek(uint32_t pos); uint32_t fs_size(void);
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t pal[256];

/* the standard tables, for camera clips that leave them out */
static const uint8_t DHT[] = {
0xff,0xc4,0x01,0xa2,0x00,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,0x01,0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,
0x10,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,0x7d,0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,0x41,0x06,0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,0x23,0x42,0xb1,0xc1,0x15,0x52,0xd1,0xf0,0x24,0x33,0x62,0x72,0x82,0x09,0x0a,0x16,0x17,0x18,0x19,0x1a,0x25,0x26,0x27,0x28,0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,
0x11,0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,0x77,0x00,0x01,0x02,0x03,0x11,0x04,0x05,0x21,0x31,0x06,0x12,0x41,0x51,0x07,0x61,0x71,0x13,0x22,0x32,0x81,0x08,0x14,0x42,0x91,0xa1,0xb1,0xc1,0x09,0x23,0x33,0x52,0xf0,0x15,0x62,0x72,0xd1,0x0a,0x16,0x24,0x34,0xe1,0x25,0xf1,0x17,0x18,0x19,0x1a,0x26,0x27,0x28,0x29,0x2a,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa };
#define ROOM ((uint32_t)sizeof DHT)
static int has_dht(const uint8_t *p, uint32_t n) { uint32_t i = 2; while (i + 4 <= n && p[i] == 0xff) { if (p[i + 1] == 0xc4) return 1; if (p[i + 1] == 0xda) return 0; i += 2 + (uint32_t)(p[i + 2] << 8 | p[i + 3]); } return 0; }

static void bar(const char *name, uint32_t at, uint32_t all, int paused)
{ char s[24]; int x; fill(0, 276, W, 44, BLACK); textn(8, 281, name, 28, 1, 1, WHITE); fill(8, 296, 224, 4, GREY); x = all ? (int)((uint64_t)at * 224 / all) : 0; fill(8, 296, x > 224 ? 224 : x, 4, ACC); num(s, (int)(at / 60000), 0, ' '); scat(s, ":", 24); num(s + slen(s), (int)(at / 1000 % 60), 2, '0'); text(8, 306, s, 1, 1, WHITE); text(W - 8 - 8 * 8, 306, paused ? "OK=go on" : "OK=pause", 1, 1, GREY); }

typedef struct { int kind, w, h; uint32_t frames, us, first, end; } vid_t;     /* 1 dgv, 2 avi */
static int vopen(const char *path, vid_t *v)
{
	uint8_t *b = filebuf; uint32_t i, n;
	v->kind = 0; if (fs_open(path)) return -1;
	n = (uint32_t)fs_read(b, 16384); if ((int)n < 64) return -1;
	if (b[0] == 'D' && b[1] == 'G' && b[2] == 'V' && b[3] == '1') {
		v->w = b[4] | b[5] << 8; v->h = b[6] | b[7] << 8; v->us = rd32(b + 8); v->frames = rd32(b + 12);
		if (v->w != 160 || v->h < 1 || v->h > 160 || !v->us || n < 528) return -1;
		for (i = 0; i < 256; i++) pal[i] = (uint16_t)(b[16 + i * 2] | b[17 + i * 2] << 8);
		v->first = 528; v->end = fs_size(); i = (v->end - 528) / (uint32_t)(v->w * v->h); if (v->frames > i) v->frames = i; v->kind = 1; return v->frames ? 0 : -1;
	}
	if (rd32(b) != 0x46464952 || rd32(b + 8) != 0x20495641) return -1;
	v->us = 100000; v->frames = 0; v->first = 0;
	for (i = 12; i + 12 < n;) {
		uint32_t id = rd32(b + i), sz = rd32(b + i + 4);
		if (id == 0x5453494c) { if (rd32(b + i + 8) == 0x69766f6d) { v->first = i + 12; v->end = i + 8 + sz; break; } i += 12; continue; }
		if (id == 0x68697661 && i + 32 < n) { if (rd32(b + i + 8)) v->us = rd32(b + i + 8); v->frames = rd32(b + i + 24); }
		if (id == 0x68727473 && i + 60 < n && rd32(b + i + 8) == 0x73646976) { uint32_t c = rd32(b + i + 12) | 0x20202020; if (c != 0x67706a6d && c != 0x3467706a && rd32(b + i + 12)) return -2; }
		if (sz > 0x10000000) return -1;
		i += 8 + ((sz + 1) & ~1u);
	}
	if (!v->first) return -1;
	if (v->us < 10000 || v->us > 2000000) v->us = 100000;
	if (v->end > fs_size() || v->end <= v->first) v->end = fs_size();
	v->kind = 2; return 0;
}
/* sideways = 1 fills the screen with the picture turned */
static void draw_dgv(const vid_t *v, const uint8_t *s, int side)
{
	int x, y;
	if (!side) {                    /* 160 -> 240 wide: two source dots become three */
		int hh = v->h * 3 / 2, oy = (270 - hh) / 2; if (oy < 0) oy = 0;
		for (y = 0; y < hh; y++) { const uint8_t *r = s + y * 2 / 3 * 160; uint16_t *o = fb + (oy + y) * W; for (x = 0; x < 80; x++, r += 2, o += 3) { uint16_t a = pal[r[0]], b = pal[r[1]]; o[0] = a; o[1] = (x ^ y) & 1 ? a : b; o[2] = b; } }
		dirty(0, oy, W, hh);
	} else {                        /* 160 -> 320 along the phone, turned like Doom's sideways view */
		int ww = v->h * 2 > W ? W : v->h * 2, ox = (W - ww) / 2, sk = (v->h * 2 - ww) / 4;
		for (y = 0; y < H; y++) { uint16_t *o = fb + y * W + ox; const uint8_t *c = s + (y >> 1); for (x = 0; x < ww; x += 2) { uint16_t p = pal[c[(sk + (ww - 2 - x) / 2) * 160]]; o[x] = p; o[x + 1] = p; } }
		dirty(ox, 0, ww, H);
	}
}
int video_play(const char *path, const char *name)
{
	vid_t v; int r = vopen(path, &v), k, side = 0, paused = 0, show = 1, err = 0, step = 0; uint32_t f = 0, t0, pos, fsz, shown = 0, bar_t = 0;
	if (r) { message(r == -2 ? "Video type not known" : "Cannot play this", r == -2 ? "Convert it on your PC" : name, "OK", ""); return -1; }
	fsz = (uint32_t)(v.w * v.h); pos = v.first; fill(0, 0, W, H, BLACK); flush(); napped = 0; t0 = ms();
	for (;;) {
		uint32_t now, want;
		for (k = r = 0; r < 3 && !(k = ev()); r++) wait_ms(3);
		t0 += napped; napped = 0;                            /* flip was closed: go on where we were */
		now = ms();
		if (k == K_RED || k == K_SOFTR) return 0;
		if (k == K_OK || k == K_SOFTL) { paused = !paused; if (!paused) t0 = ms() - (uint32_t)((uint64_t)f * v.us / 1000); show = 1; bar_t = now; }
		if (k == K_MAIL && v.kind == 1) { side = !side; fill(0, 0, W, H, BLACK); show = 1; if (paused) step = 1; }
		if (v.kind == 1 && (k == K_LEFT || k == K_RIGHT)) { uint32_t j = 5000000 / v.us + 1; if (k == K_LEFT) f = f > j ? f - j : 0; else f = f + j < v.frames ? f + j : v.frames - 1; t0 = ms() - (uint32_t)((uint64_t)f * v.us / 1000); step = 1; show = 1; bar_t = now; }
		if (paused && !step) { if (show) { bar(name, (uint32_t)((uint64_t)f * v.us / 1000), (uint32_t)((uint64_t)v.frames * v.us / 1000), 1); flush(); show = 0; } wait_ms(10); continue; }
		want = (uint32_t)((uint64_t)(now - t0) * 1000 / v.us); if (step) want = f;
		if (f > want) { wait_ms(4); continue; }
		if (v.kind == 1) {
			if (want > f) f = want;                         /* late: jump ahead, frames are all the same size */
			if (f >= v.frames) break;
			if (fs_seek(v.first + f * fsz) || fs_read(filebuf, fsz) != (int)fsz) { err = 1; break; }
			draw_dgv(&v, filebuf, side); f++;
		} else {
			uint8_t h[12]; uint32_t id, sz; int got = 0;
			while (!got) {
				if (pos + 8 > v.end) goto end;
				if (fs_seek(pos) || fs_read(h, 8) != 8) { err = 1; goto end; }
				id = rd32(h); sz = rd32(h + 4);
				if (id == 0x5453494c) { pos += 12; continue; }                 /* LIST rec */
				if (id == 0x31786469 || sz > 0x1000000) goto end;             /* index: the pictures are over */
				if ((id >> 16) == 0x6364 || (id >> 16) == 0x6264) {           /* ##dc / ##db */
					if (f < want && want - f < 400) f++;                  /* late: skip this one */
					else { got = 1; if (sz > 4 && sz < filebuf_size - ROOM - 16) {
						uint8_t *p = filebuf + ROOM; if (fs_read(p, sz) != (int)sz) { err = 1; goto end; }
						if (p[0] == 0xff && p[1] == 0xd8) { if (!has_dht(p, sz)) { uint32_t i; filebuf[0] = 0xff; filebuf[1] = 0xd8; for (i = 0; i < ROOM; i++) filebuf[2 + i] = DHT[i]; /* overwrites the old FF D8 */ jpeg_draw(filebuf, sz + ROOM, fb, W, 270); } else jpeg_draw(p, sz, fb, W, 270); dirty(0, 0, W, 270); } }
						f++; }
				}
				pos += 8 + ((sz + 1) & ~1u);
			}
		}
		shown++; step = 0;
		if (show || (bar_t && now - bar_t < 2500 && !side)) { bar(name, (uint32_t)((uint64_t)f * v.us / 1000), (uint32_t)((uint64_t)v.frames * v.us / 1000), paused); show = 0; }
		else if (bar_t && !side) { fill(0, 276, W, 44, BLACK); bar_t = 0; }
		flush();
	}
end:
	if (err) message("Card read problem", name, "OK", "");
	(void)shown; return 0;
}
