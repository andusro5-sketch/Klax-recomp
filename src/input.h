/* input.h - modern controls -> the C64 joystick and the keys Klax reads.
 *
 * Klax is played with one control throughout (the title, the wave choice and play): left/right move the paddle,
 * up flips the tile on the paddle back onto the belt, down hurries the tiles along, fire drops a tile. The game can
 * read either the keyboard (its default: Z, X, P, L and Space) or a joystick (F1 switches); the port answers both
 * with the same control, so it plays the same either way (src/game/hostio.c). Its own pause is Q, and W ends it.
 *
 * All returned joystick values are C64-style active-low: bit0 up, bit1 down, bit2 left, bit3 right, bit4 fire;
 * 0 = pressed. Upper bits are 1.
 */
#ifndef KLAX_INPUT_H
#define KLAX_INPUT_H
#include <stdint.h>

/* Abstract device state, filled by the platform layer (SDL) every frame. */
typedef struct {
    int dpad_up, dpad_down, dpad_left, dpad_right;
    int btn_flip;      /* = up: the tile on the paddle goes back up the belt; default: Y / Triangle ; keyboard W, Up */
    int btn_drop;      /* = fire: drop a tile; default: A / Cross, X / Square ; keyboard Space, Ctrl */
    int btn_confirm;   /* = fire on the title and the wave choice; default: A / Cross ; keyboard Enter, Space */
    int btn_start;     /* the game's own pause (Q, then W to go on); keyboard P */
    int btn_menu;      /* the port's pause menu (Esc / Start); not seen by the game */
    int stick_x, stick_y;   /* analogue, -32768..32767 (SDL range) */
} InputDevice;

typedef struct {
    int stick_deadzone;      /* default 8000 (~25%) */
} InputConfig;

void input_default_config(InputConfig *c);
void input_update(const InputDevice *d);       /* call once per frame */

uint8_t input_joy(void);            /* the joystick as the game sees it */
int     input_pause_pressed(void);  /* the pause button went down this frame */
int     input_confirm_held(void);

extern InputConfig input_cfg;
#endif
