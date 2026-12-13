#ifndef KLAX_HOSTIO_H
#define KLAX_HOSTIO_H
#include <stdint.h>
/* answers the game's joystick and keyboard reads from the port's input (src/input.h) */
void hostio_install(void);

/* Game memory the port uses (original cassette, addresses once loaded) */
#define GAME_HI_TABLE  0x6DEB   /* top scores: 10 entries of 7 score digits (0-9), a space and 3 letters (ASCII) */
#define GAME_HI_ENTRY  11
#define GAME_HI_BYTES  (10 * GAME_HI_ENTRY)
#define GAME_PAUSE_LOOP 0xFB83  /* LDA $40 / BEQ $FB83: the game's pause, waiting for W */

/* once per frame before the frame runs (the pause button: Q to pause, W to go on) */
void hostio_frame(void);
int  hostio_game_paused(void);
/* the high-score table as it is in memory (GAME_HI_BYTES bytes); 0 if it does not look like one */
int  hostio_hiscores_get(uint8_t *out);
int  hostio_hiscores_set(const uint8_t *in);   /* puts a saved table back (checked first); 0 if refused */
#endif
