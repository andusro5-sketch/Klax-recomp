#ifndef KLAX_GAME_H
#define KLAX_GAME_H
#include "../assets/tape.h"

/* start the game from the captured state: the machine as the cassette's loader jumps to the game ($0800) */
void game_boot_tape(const TapeAssets *A);
#endif
