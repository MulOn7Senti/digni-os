/*
 * doom_input.c - keypad for Doom on MAXVI X10i (level-triggered events).
 *
 * api->key_poll() only reports new presses (edges, no release), which Doom
 * cannot use: the engine tracks held keys through ev_keydown/ev_keyup
 * (gamekeydown[]).  We therefore read the keypad matrix registers directly,
 * exactly like loader_shell does:
 *
 *   KP_REG(n) = *(volatile uint32_t *)(0xA00D0000 + 4*n), n = 1..5
 *   bit set = key held (active low; the loader has already set up the mux)
 *
 * Map confirmed on the phone (loader_shell, docs/sdk-apps.md):
 *   MEM1: bit0='0' bit3='2'  bit9='5'  bit12='8'  bit15='*'
 *   MEM2: bit2='1' bit8='4'  bit11='7' bit14=UP
 *   MEM3: bit1=RIGHT bit4=DOWN bit7=OK bit10=LEFT bit13='#'
 *   MEM4: bit0='3' bit6='6'  bit9='9'  bit12=LSOFT
 *   MEM5: bit5=RSOFT bit2=GREEN(CALL)
 *
 * Key translation follows fpdoom/keytrn.c (doom/port/doomkey.h):
 *   arrows, 2/4/6/5 -> arrows      OK -> RCTRL (fire)
 *   LSOFT -> ENTER (use/menu)      RSOFT -> ESCAPE (menu)
 *   GREEN(CALL) -> RSHIFT (auto-run toggle handled by patched I_StartTic)
 *   1 -> ',' (strafe left)         3 -> '.' (strafe right)
 *   8 -> ' ' (use)                 7 -> ';' (prev weapon)  9 -> '\'' (next)
 *   '0', '*', '#' are unmapped and ignored.
 *
 * AUTO-REPEAT: holding an arrow key (including 2/4/6/5) emits KEYUP-less
 * KEYDOWN repeats after DOOM_KEY_REPEAT_DELAY_MS, every
 * DOOM_KEY_REPEAT_MS.  This is for Doom menus; in the game movement is
 * level-triggered through gamekeydown[] so the repeats are harmless.
 * Other keys (fire, ENTER, ESCAPE, weapon cycle) never repeat.
 *
 * License: MIT (doom/port).
 */
#include <stdlib.h>
#include "doom_port.h"
#include "syscode.h"
#include "doomkey.h"

#ifndef DOOM_KEY_REPEAT
#define DOOM_KEY_REPEAT 1
#endif
#ifndef DOOM_KEY_REPEAT_DELAY_MS
#define DOOM_KEY_REPEAT_DELAY_MS 400u
#endif
#ifndef DOOM_KEY_REPEAT_MS
#define DOOM_KEY_REPEAT_MS 200u
#endif

#define KP_BASE 0xA00D0000u
#define KP_REG(n) (*(volatile uint32_t *)(KP_BASE + 4u * (n)))

typedef struct {
    uint8_t reg;        /* MEM1..MEM5 */
    uint8_t bit;        /* bit index in the register (1 = pressed) */
    uint8_t key[3];     /* Doom key code for each view */
    uint8_t repeat;     /* eligible for menu auto-repeat */
} kp_map_t;

/* Digni Flip, measured with ramtest/keytest.  One key code per view:
 *   0 = sideways, picture top at the phone's right edge
 *   1 = sideways the other way, 2 = upright (default).
 * The arrows and the 1-9 block turn together with the picture. */
int digni_view = 2;                     /* start upright */
static const kp_map_t kp_map[] = {
    { 2, 11, { KEY_LEFTARROW,  KEY_RIGHTARROW, KEY_UPARROW    }, 1 },   /* up */
    { 5,  6, { KEY_RIGHTARROW, KEY_LEFTARROW,  KEY_DOWNARROW  }, 1 },   /* down */
    { 5,  3, { KEY_DOWNARROW,  KEY_UPARROW,    KEY_LEFTARROW  }, 1 },   /* left */
    { 3,  8, { KEY_UPARROW,    KEY_DOWNARROW,  KEY_RIGHTARROW }, 1 },   /* right */
    { 4,  3, { KEY_LEFTARROW,  KEY_RIGHTARROW, KEY_UPARROW    }, 1 },   /* 2 */
    { 3,  7, { KEY_DOWNARROW,  KEY_UPARROW,    KEY_LEFTARROW  }, 1 },   /* 4 */
    { 3,  1, { KEY_UPARROW,    KEY_DOWNARROW,  KEY_RIGHTARROW }, 1 },   /* 6 */
    { 2,  5, { KEY_RIGHTARROW, KEY_LEFTARROW,  ' '            }, 0 },   /* 8 */
    { 3,  4, { ' ',            ' ',            KEY_DOWNARROW  }, 0 },   /* 5: use when sideways */
    { 4,  6, { ';',            '.',            ','            }, 0 },   /* 1 */
    { 4,  0, { ',',            '\'',           '.'            }, 0 },   /* 3 */
    { 2,  8, { '\'',           ',',            ';'            }, 0 },   /* 7 */
    { 2,  2, { '.',            ';',            '\''           }, 0 },   /* 9 */
    { 1, 12, { KEY_RCTRL,      KEY_RCTRL,      KEY_RCTRL      }, 0 },   /* middle = fire */
    { 5,  8, { KEY_ENTER,      KEY_ENTER,      KEY_ENTER      }, 0 },   /* left dash */
    { 3, 10, { KEY_ESCAPE,     KEY_ESCAPE,     KEY_ESCAPE     }, 0 },   /* right dash */
    { 3,  5, { KEY_RSHIFT,     KEY_RSHIFT,     KEY_RSHIFT     }, 0 },   /* green = auto-run */
};

#define KP_COUNT ((int)(sizeof(kp_map) / sizeof(kp_map[0])))

typedef struct {
    uint8_t type;
    uint8_t key;
} key_event_t;

#define Q_SIZE 64
static key_event_t q[Q_SIZE];
static uint8_t q_head, q_tail, q_count;

static uint8_t prev_state[KP_COUNT];
static uint8_t repeating[KP_COUNT];
static uint32_t next_repeat[KP_COUNT];
static int input_ready;

static void push_event(uint8_t type, uint8_t key)
{
    if (q_count >= Q_SIZE) {
        return;
    }
    q[q_tail].type = type;
    q[q_tail].key = key;
    q_tail = (uint8_t)((q_tail + 1) % Q_SIZE);
    q_count++;
}

static int scan_pressed(int i)
{
    return (int)((~KP_REG(kp_map[i].reg) >> kp_map[i].bit) & 1u);
}

static void input_init(void)
{
    int i;

    for (i = 0; i < KP_COUNT; i++) {
        /* Keys already held when Doom starts do not fire an event. */
        prev_state[i] = (uint8_t)scan_pressed(i);
        repeating[i] = 0;
        next_repeat[i] = 0;
    }
    input_ready = 1;
}

/*
 * Pop one key event.  Returns EVENT_KEYDOWN / EVENT_KEYUP with *key set to
 * the Doom key code, or EVENT_END when nothing is pending.
 */
int sys_event(int *key)
{
    uint32_t now;
    int i;

    if (!input_ready) {
        input_init();
    }
    if (q_count > 0) {
        uint8_t type = q[q_head].type;
        if (key != 0) {
            *key = q[q_head].key;
        }
        q_head = (uint8_t)((q_head + 1) % Q_SIZE);
        q_count--;
        return type;
    }

    /* Inside red key (hang up): leave the game and return to the menu. */
    if ((*(volatile uint16_t *)0xA0700A80u & 0x4000u) == 0u) {
        while ((*(volatile uint16_t *)0xA0700A80u & 0x4000u) == 0u) {
        }
        exit(0);
    }
    /* Envelope key: next view.  Release held keys first, their meaning changes. */
    {
        static int env_prev;
        int env = (int)((~KP_REG(5) >> 2) & 1u);

        if (env && !env_prev) {
            for (i = 0; i < KP_COUNT; i++) {
                if (prev_state[i]) {
                    push_event(EVENT_KEYUP, kp_map[i].key[digni_view]);
                }
                prev_state[i] = 0;
                repeating[i] = 0;
            }
            digni_view = (digni_view + 1) % 3;
        }
        env_prev = env;
    }
    now = sys_timer_ms();
    for (i = 0; i < KP_COUNT; i++) {
        int pressed = scan_pressed(i);

        if (pressed != (int)prev_state[i]) {
            prev_state[i] = (uint8_t)pressed;
            if (pressed) {
                push_event(EVENT_KEYDOWN, kp_map[i].key[digni_view]);
#if DOOM_KEY_REPEAT
                if (kp_map[i].repeat) {
                    repeating[i] = 1;
                    next_repeat[i] = now + DOOM_KEY_REPEAT_DELAY_MS;
                }
#endif
            } else {
                push_event(EVENT_KEYUP, kp_map[i].key[digni_view]);
                repeating[i] = 0;
            }
        } else if (pressed && repeating[i]
#if DOOM_KEY_REPEAT
                   && (int32_t)(now - next_repeat[i]) >= 0
#endif
        ) {
            push_event(EVENT_KEYDOWN, kp_map[i].key[digni_view]);
            next_repeat[i] = now + DOOM_KEY_REPEAT_MS;
        }
    }

    if (q_count > 0) {
        return sys_event(key);
    }
    return EVENT_END;
}
