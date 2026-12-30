/* PC simulator: runs the OS from a script and saves screenshots. usage: sim <card folder> <script> <out prefix>
 * script words: key names press that key, HOLD:key:ms, w<ms> wait, s<name> screenshot */
#include "../os.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
static uint16_t shown[W * H], fbm[W * H]; uint16_t *fb = fbm; static uint8_t fbuf[0x7F000]; uint8_t *filebuf = fbuf; uint32_t filebuf_size = sizeof fbuf;
static uint32_t T = 1000, until; static uint32_t held; static int phase; static char *sc, *root; static const char *out; long pushed; static int light = -1;
static const char *const kn[K_COUNT] = { "", "softl", "softr", "up", "down", "left", "right", "ok", "call", "cam", "mail", "music", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "star", "hash", "volup", "voldn", "torch", "red", "outgreen", "outred" };
static void shot(const char *n) { char p[300]; FILE *f; int i; for (i = 0; i < W * H; i++) if (shown[i] != fbm[i]) { printf("NOT FLUSHED at %d,%d before %s\n", i % W, i / W, n); break; } snprintf(p, sizeof p, "%s%s.ppm", out, n); f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", W, H); for (i = 0; i < W * H; i++) { int c = shown[i]; fputc((c >> 11) * 255 / 31, f); fputc((c >> 5 & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); } fclose(f); }
static uint16_t oshown[128 * 160]; static int onum, flip;
static void oshot(const char *n);
static void next(void)
{
	char w[64]; int n = 0, i;
	while (T >= until) {
		if (phase == 1) { held = 0; until = T + 60; phase = 0; return; }
		while (*sc == ' ' || *sc == '\n') sc++;
		if (!*sc) { printf("done at %u ms, %ld pixels sent, light %d, outer drawn %d times\n", T, pushed, light, onum); exit(0); }
		for (n = 0; *sc && *sc != ' ' && *sc != '\n' && n < 63;) w[n++] = *sc++; w[n] = 0;
		if (w[0] == 'w' && w[1] >= '0' && w[1] <= '9') { until = T + atoi(w + 1); return; }
		if (!strcmp(w, "CLOSE")) { flip = 1; until = T + 5; return; }
		if (!strcmp(w, "OPEN")) { flip = 0; until = T + 5; return; }
		if (w[0] == 'o' && w[1] == '_') { oshot(w + 2); continue; }
		if (w[0] == 's' && w[1] == '_') { shot(w + 2); continue; }
		if (!strncmp(w, "HOLD:", 5)) { char *c = strchr(w + 5, ':'); *c = 0; for (i = 1; i < K_COUNT; i++) if (!strcmp(kn[i], w + 5)) held = 1u << i; until = T + atoi(c + 1); phase = 1; return; }
		for (i = 1; i < K_COUNT && strcmp(kn[i], w); i++); if (i == K_COUNT) { printf("bad word %s\n", w); exit(2); }
		held = 1u << i; until = T + 40; phase = 1; return;
	}
}
uint32_t hw_keys(void) { T++; if (T >= until) next(); return held; }
uint32_t ms(void) { return T; }
void wait_ms(uint32_t n) { T += n; }
void hw_push(int x, int y, int w, int h) { int i, j; if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > W || y + h > H) { printf("bad push\n"); exit(3); } for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) shown[j * W + i] = fbm[j * W + i]; pushed += w * h; T += (uint32_t)(w * h / 750); }
void hw_light(int l) { if (l != light) printf("LAMP main %d at %u\n", l, T); light = l; }
void hw_lamp(int n, int on) { printf("LAMP %s %s\n", n == 0 ? "torch" : n == 1 ? "small" : "outer", on ? "ON" : "off"); }
int hw_flip_closed(void) { return getenv("STUCK") ? 1 : flip; }
int hw_battery(int *p) { char *e = getenv("BAT"); *p = getenv("PLUG") != 0; return e ? atoi(e) + (int)(T / 7 % 9) - 4 : 3803; }
int hw_outer_init(void) { return !getenv("NOOUTER"); }
void hw_outer_push(const uint16_t *b) { memcpy(oshown, b, sizeof oshown); T += 60; onum++; }
static void oshot(const char *n) { char p[300]; FILE *f; int x, y; snprintf(p, sizeof p, "%s%s.ppm", out, n); f = fopen(p, "wb"); fprintf(f, "P6 240 320 255\n"); for (y = 0; y < 320; y++) for (x = 0; x < 240; x++) { int in = x >= 56 && x < 184 && y >= 80 && y < 240, c = in ? oshown[(y - 80) * 128 + x - 56] : 0x4208; fputc((c >> 11) * 255 / 31, f); fputc((c >> 5 & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); } fclose(f); }
int hw_clock(int *h, int *m, int *s, int *d, int *mo, int *y, int *w) { *h = 14; *m = 37 + (int)(T / 60000) % 20; *s = 5; *d = 29; *mo = 12; *y = 2026; *w = 2; return 1; }
void hw_restart(void) { printf("RESTART INTO PHONE\n"); exit(0); }
void hw_off(void) { printf("SWITCH OFF\n"); exit(0); }
int hw_can_launch(void) { return !getenv("OLDMENU"); }
void hw_launch(const char *p) { printf("LAUNCH %s\n", p); exit(0); }
int fs_ready(void) { return !getenv("NOCARD"); }
int fs_list(const char *d, fs_item *o, int max) { char p[500]; DIR *q; struct dirent *e; struct stat st; int n = 0; snprintf(p, sizeof p, "%s%s", root, d); if (!(q = opendir(p))) return -1; while ((e = readdir(q)) && n < max) { if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue; snprintf(p, sizeof p, "%s%s/%s", root, d, e->d_name); if (stat(p, &st)) continue; scopy(o[n].name, e->d_name, 48); o[n].size = (uint32_t)st.st_size; o[n].dir = S_ISDIR(st.st_mode); n++; } closedir(q); return n; }
int fs_load(const char *f, uint8_t *b, uint32_t max) { char p[500]; FILE *q; long n; struct stat st; snprintf(p, sizeof p, "%s%s", root, f); if (stat(p, &st) || S_ISDIR(st.st_mode) || !(q = fopen(p, "rb"))) return -1; fseek(q, 0, SEEK_END); n = ftell(q); if (n > (long)max) { fclose(q); return -2; } rewind(q); n = (long)fread(b, 1, (size_t)n, q); fclose(q); return (int)n; }
static FILE *vf; static uint32_t vs;
int fs_open(const char *f) { char p[500]; if (vf) fclose(vf); snprintf(p, sizeof p, "%s%s", root, f); if (!(vf = fopen(p, "rb"))) return -1; fseek(vf, 0, SEEK_END); vs = (uint32_t)ftell(vf); rewind(vf); return 0; }
int fs_read(void *b, uint32_t n) { T += n / 300; return (int)fread(b, 1, n, vf); }     /* pretend the card gives 300 KB/s */
int fs_seek(uint32_t p) { return fseek(vf, p, SEEK_SET); }
uint32_t fs_size(void) { return vs; }
int32_t app_main_os(void);
int main(int c, char **v) { (void)c; setvbuf(stdout, 0, _IONBF, 0); root = v[1]; sc = v[2]; out = v[3]; return app_main_os(); }
