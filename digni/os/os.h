/* DigniOS: a small OS shell for the Digni Flip. Runs as an app from the SD card. */
#ifndef OS_H
#define OS_H
#include <stdint.h>
#include "maxvi_abi.h"
#define W 240
#define H 320
#define RGB(r,g,b) ((uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3)))
#define WHITE 0xFFFF
#define BLACK 0
#define GREY  RGB(140,150,165)
#define DARK  RGB(18,22,34)
#define PANEL RGB(34,40,58)
#define ACC   RGB(70,190,255)
#define GOOD  RGB(90,220,120)
#define WARN  RGB(255,190,60)
#define BAD   RGB(255,90,90)
enum { K_NONE, K_SOFTL, K_SOFTR, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_CALL, K_CAM, K_MAIL, K_MUSIC,
	K_0, K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8, K_9, K_STAR, K_HASH, K_VOLUP, K_VOLDN, K_TORCH, K_RED, K_OUTGREEN, K_OUTRED, K_COUNT };

/* hardware layer (hw_phone.c on the phone, host/sim.c on the PC) */
extern uint16_t *fb;                                /* 240x320 RGB565 */
extern uint8_t *filebuf; extern uint32_t filebuf_size;
uint32_t hw_keys(void);                             /* bit n = key n held */
uint32_t ms(void);
void wait_ms(uint32_t n);
void hw_push(int x, int y, int w, int h);           /* framebuffer rectangle -> screen */
enum { LAMP_TORCH, LAMP_SMALL, LAMP_OUTER, LAMPS };
void hw_lamp(int lamp, int on);
extern uint8_t lamp_on[LAMPS]; void lamp(int n, int on);
void hw_light(int level);                           /* 0..8, 0 = off */
int  hw_outer_init(void);                           /* 1 = outer screen ready */
void hw_outer_push(const uint16_t *buf);            /* 128x160 */
#define OUTERS 4
extern const char *const outer_names[OUTERS]; extern int outer_style;
void outer_tick(void); void outer_light(int on); void outer_redraw(void); void outer_message(const char *a, const char *b);
int  hw_flip_closed(void);
int  hw_battery(int *plugged);                      /* millivolts, -1 = cannot tell */
extern int bat_pct, bat_plug; void bat_tick(void); void hw_off(void); extern uint32_t napped;
int  hw_clock(int *h, int *m, int *s, int *day, int *mon, int *year, int *dow);
void hw_restart(void);
void hw_off(void);
int  hw_can_launch(void);
void hw_launch(const char *path);                   /* does not return when it works */
int  fs_ready(void);
typedef struct { char name[48]; uint32_t size; uint8_t dir; } fs_item;
int  fs_list(const char *dir, fs_item *out, int max);   /* count or -1 */
int  fs_load(const char *path, uint8_t *buf, uint32_t max);  /* bytes, -1 missing, -2 too big */

/* gfx.c */
void fill(int x, int y, int w, int h, uint16_t c);
void blend(int x, int y, int w, int h, uint16_t c, int a);   /* a 0..32 */
void rrect(int x, int y, int w, int h, int r, uint16_t c);
void frame(int x, int y, int w, int h, uint16_t c);
void disc(int cx, int cy, int r, uint16_t c);
void text(int x, int y, const char *s, int sx, int sy, uint16_t c);
void textn(int x, int y, const char *s, int n, int sx, int sy, uint16_t c);
void center(int y, const char *s, int sx, int sy, uint16_t c);
void shadow_center(int y, const char *s, int sx, int sy, uint16_t c);
void art(int x, int y, const char *const *rows, int n, int scale, uint16_t c);
void dirty(int x, int y, int w, int h);
void flush(void);
uint16_t mix(uint16_t a, uint16_t b, int t);        /* t 0..32: a..b */
int  isin(int deg);                                 /* -256..256 */
void num(char *out, int v, int width, char pad);
int  slen(const char *s);
void scopy(char *d, const char *s, int max);
void scat(char *d, const char *s, int max);
uint32_t rnd(void);
void battery(int x, int y);                         /* 24x11 icon */
void title_bar(const char *t);
void hint_bar(const char *l, const char *r);

/* input, main.c */
extern int key_repeat;
int  ev(void);
int  down(int k);
int  message(const char *a, const char *b, const char *l, const char *r);  /* 1 = left/OK, 0 = right/red */
extern int bright;
uint16_t *wall_ptr(void);
void wall_refresh(void);

/* apps */
int  jpeg_draw(const uint8_t *d, uint32_t n, uint16_t *out, int ow, int oh);  /* 0 ok, fits and centres */
void app_snake(void); void app_blocks(void); void app_2048(void); void app_bricks(void); void app_mines(void);
void app_files(const char *start, const char *title);
void app_calc(void); void app_watch(void); void app_torch(void); void app_settings(void);
int  open_file(const char *path);
int  video_play(const char *path, const char *name);
void wall_make(int style, uint16_t *out);
#define WALLS 6
extern const char *const wall_names[WALLS];
#endif
