/* Snake for the Digni Flip menu. Arrows or 2/4/6/8 steer, middle = pause, red = back to the menu. */
#include <stdint.h>
#include "maxvi_abi.h"

#define COLS 15
#define ROWS 18
#define CELL 16
#define TOP  32
#define MAXLEN (COLS * ROWS)
#ifndef RED_HELD
#define RED_HELD() ((*(volatile uint16_t *)0xA0700A80u & 0x4000u) == 0u)
#endif

static uint8_t used[MAXLEN];         /* 1 = snake here */
static uint16_t body[MAXLEN];        /* cell numbers, ring buffer */
static int head, len, dir, food, score, best;
static int queue[2], queued;
static uint32_t rng;

static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

static void cell(mv_api_t *a, int c, uint16_t color, int inset)
{
    int x = 0, y = 0, r = c;

    while (r >= COLS) { r -= COLS; y++; }
    x = r;
    a->lcd_fill_rect(a, x * CELL, TOP + y * CELL, CELL, CELL, 0x0841);
    if (color != 0x0841) {
        a->lcd_fill_rect(a, x * CELL + inset, TOP + y * CELL + inset, CELL - 2 * inset, CELL - 2 * inset, color);
    }
}

static void put_num(char *p, int v)     /* three digits */
{
    int h = 0, t = 0;

    while (v >= 100) { v -= 100; h++; }
    while (v >= 10) { v -= 10; t++; }
    p[0] = (char)('0' + h); p[1] = (char)('0' + t); p[2] = (char)('0' + v); p[3] = 0;
}

static void show_score(mv_api_t *a)
{
    static char s[] = "SCORE 000", b[] = "BEST 000";

    put_num(s + 6, score); put_num(b + 5, best);
    a->lcd_fill_rect(a, 0, 0, 240, TOP - 2, 0x0000);
    a->lcd_fill_rect(a, 0, TOP - 2, 240, 2, 0x07E0);
    a->lcd_draw_text(a, 8, 11, s, 0xFFFF, 0x0000);
    a->lcd_draw_text(a, 168, 11, b, 0xFFE0, 0x0000);
}

static void place_food(mv_api_t *a)
{
    int skip, c;

    if (len >= MAXLEN) { food = -1; return; }
    skip = (int)(rnd() % (uint32_t)(MAXLEN - len));     /* the skip-th free cell */
    for (c = 0; c < MAXLEN; c++) {
        if (!used[c] && skip-- == 0) break;
    }
    food = c;
    cell(a, food, 0xF800, 3);
}

static void new_game(mv_api_t *a)
{
    int i;

    a->lcd_fill_rect(a, 0, TOP, 240, ROWS * CELL, 0x0841);
    for (i = 0; i < MAXLEN; i++) used[i] = 0;
    len = 3; head = 2; dir = 1; score = 0; queued = 0;
    for (i = 0; i < 3; i++) {
        body[i] = (uint16_t)(9 * COLS + 4 + i);
        used[body[i]] = 1;
        cell(a, body[i], i == 2 ? 0xAFE5 : 0x07E0, 1);
    }
    show_score(a);
    place_food(a);
    a->lcd_flush(a);
}

/* dir: 0 up, 1 right, 2 down, 3 left.  Returns 0 when the snake dies, 2 when the board is full. */
static int step(mv_api_t *a)
{
    int c = body[head], n, tail, x = c, y = 0;

    while (x >= COLS) { x -= COLS; y++; }
    if (queued) { dir = queue[0]; queue[0] = queue[1]; queued--; }
    if (dir == 0) y--; else if (dir == 2) y++; else if (dir == 1) x++; else x--;
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return 0;
    n = y * COLS + x;
    tail = head - len + 1; if (tail < 0) tail += MAXLEN;
    if (n != food) {                    /* the tail moves away first, so following it is allowed */
        used[body[tail]] = 0;
        if (used[n]) { used[body[tail]] = 1; return 0; }
        cell(a, body[tail], 0x0841, 0);
    }
    cell(a, c, 0x07E0, 1);
    if (++head == MAXLEN) head = 0;
    body[head] = (uint16_t)n; used[n] = 1;
    cell(a, n, 0xAFE5, 1);
    if (n == food) {
        len++; score++; if (score > best) best = score;
        show_score(a);
        place_food(a);
        if (food < 0) { a->lcd_flush(a); return 2; }
    }
    a->lcd_flush(a);
    return 1;
}

static int key_dir(int32_t k)
{
    switch (k) {
    case MV_KEY_UP: case MV_KEY_2: return 0;
    case MV_KEY_RIGHT: case MV_KEY_6: return 1;
    case MV_KEY_DOWN: case MV_KEY_8: return 2;
    case MV_KEY_LEFT: case MV_KEY_4: return 3;
    }
    return -1;
}

static void turn(int d)
{
    int last = queued ? queue[queued - 1] : dir;

    if (d >= 0 && queued < 2 && d != last && ((d ^ last) & 1)) queue[queued++] = d;   /* no turning back on itself */
}

static void banner(mv_api_t *a, const char *t1, const char *t2)
{
    a->lcd_fill_rect(a, 20, 140, 200, 56, 0x07E0);
    a->lcd_fill_rect(a, 22, 142, 196, 52, 0x0000);
    a->lcd_draw_text(a, 40, 152, t1, 0xFFFF, 0x0000);
    a->lcd_draw_text(a, 40, 172, t2, 0xFFE0, 0x0000);
    a->lcd_flush(a);
}

static void redraw(mv_api_t *a)
{
    int i, p = head;

    a->lcd_fill_rect(a, 0, TOP, 240, ROWS * CELL, 0x0841);
    for (i = 0; i < len; i++) { cell(a, body[p], i ? 0x07E0 : 0xAFE5, 1); if (--p < 0) p = MAXLEN - 1; }
    if (food >= 0) cell(a, food, 0xF800, 3);
    a->lcd_flush(a);
}

int32_t app_main(mv_app_ctx_t *ctx)
{
    mv_api_t *a = ctx->api;
    int state = 0;                      /* 0 waiting, 1 playing, 2 paused */
    uint32_t next = 0;

    rng = a->millis(a) * 2654435761u + 1u; if (!rng) rng = 1;
    new_game(a);
    banner(a, "SNAKE", "MIDDLE = START");
    for (;;) {
        int32_t k = a->key_poll(a);
        uint32_t now = a->millis(a);

        if (RED_HELD()) {
            while (RED_HELD()) a->delay_ms(a, 5);
            return 0;
        }
        rng += now;  if (!rng) rng = 1;
        if (k == MV_KEY_OK) {
            if (state == 0) { new_game(a); state = 1; next = now + 400; }
            else if (state == 1) { state = 2; banner(a, "PAUSED", "MIDDLE = GO ON"); }
            else { state = 1; redraw(a); next = a->millis(a) + 400; }
        } else if (state == 1) {
            turn(key_dir(k));
        }
        if (state == 1 && (int32_t)(now - next) >= 0) {
            int r = step(a), wait = 260 - score * 4;

            if (wait < 130) wait = 130;
            next = now + (uint32_t)wait;
            if (r != 1) { state = 0; banner(a, r ? "YOU WIN!" : "GAME OVER", "MIDDLE = AGAIN"); }
        }
        a->delay_ms(a, 5);
    }
}
