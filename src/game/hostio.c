/* Answers the game's joystick and keyboard reads from the port's input, and the high-score table the port keeps.
 *
 * Klax reads the keyboard by default (each key checked both ways round through the matrix, $FA1E) and the joystick
 * once F1 has switched to it ($707E: port 2 ANDed with port 1). Both are answered with the same control, so the
 * game plays the same in either mode and nobody has to press F1:
 *   left Z, right X, up P, down L, fire Space - and the joystick bits for the same control.
 * The game's own pause is Q; it then waits at $FB83 until W is pressed. The port's pause button sends Q when the
 * game is running and W when it is waiting there. */
#include "../c64/machine.h"
#include "../input.h"
#include "hostio.h"
#include <string.h>

/* keys as (column, row) of the C64 keyboard matrix */
enum { K_Z, K_X, K_P, K_L, K_SPACE, K_Q, K_W, K_COUNT };
static const u8 key_pos[K_COUNT][2] = { {1, 4}, {2, 7}, {5, 1}, {5, 2}, {7, 4}, {7, 6}, {1, 1} };
static int pause_q, pause_w;        /* frames left of Q / W held for the pause button */
static int paused_seen;             /* frames since the game was last seen waiting in its pause */

static int key_held(int k) {
    u8 j = input_joy();
    switch (k) {
    case K_Z: return !(j & 0x04);
    case K_X: return !(j & 0x08);
    case K_P: return !(j & 0x01);
    case K_L: return !(j & 0x02);
    case K_SPACE: return !(j & 0x10);
    case K_Q: return pause_q > 0;
    case K_W: return pause_w > 0;
    }
    return 0;
}

static u8 read_joy2(u16 pc) { (void)pc; return input_joy(); }

static u8 read_keys(u8 col, u16 pc) {
    (void)pc;
    u8 rows = 0xFF;
    for (int k = 0; k < K_COUNT; k++)
        if (!(col & (1 << key_pos[k][0])) && key_held(k)) rows &= (u8)~(1 << key_pos[k][1]);
    return rows;
}

void hostio_install(void) { H.read_joy2 = read_joy2; H.read_keys = read_keys; pause_q = pause_w = 0; paused_seen = 99; }

/* the game spends nearly all of a paused frame in its two-instruction loop, so one look per frame finds it */
int hostio_game_paused(void) { return paused_seen < 3; }

void hostio_frame(void) {
    paused_seen = (M.pc >= GAME_PAUSE_LOOP && M.pc < GAME_PAUSE_LOOP + 4) ? 0 : paused_seen + 1;
    if (pause_q) pause_q--;
    if (pause_w) pause_w--;
    if (input_pause_pressed()) { if (hostio_game_paused()) pause_w = 3; else pause_q = 3; }
}

static int table_ok(const u8 *t) {
    for (int e = 0; e < 10; e++) {
        const u8 *r = t + e * GAME_HI_ENTRY;
        for (int i = 0; i < 7; i++) if (r[i] > 9) return 0;                       /* digits */
        if (r[7] != ' ') return 0;
        for (int i = 8; i < 11; i++) if (r[i] < 0x20 || r[i] > 0x5F) return 0;    /* letters, as the game writes them */
        if (e && memcmp(r - GAME_HI_ENTRY, r, 7) < 0) return 0;                  /* best first */
    }
    return 1;
}
int hostio_hiscores_get(uint8_t *out) {
    memcpy(out, M.ram + GAME_HI_TABLE, GAME_HI_BYTES);
    return table_ok(out);
}
int hostio_hiscores_set(const uint8_t *in) {
    if (!table_ok(in)) return 0;
    memcpy(M.ram + GAME_HI_TABLE, in, GAME_HI_BYTES);
    return 1;
}
