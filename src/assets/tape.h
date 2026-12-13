/* Extraction from the ORIGINAL Domark / Tengen cassette (one .tap file).
 *
 * The cassette is played on the cycle-exact core. The KERNAL loads a short boot file, "KLAX", over the BASIC vectors;
 * BASIC's main loop vector then starts its turbo loader ($0351, in the cassette buffer), which reads the whole game
 * under interrupt and jumps to the game's cold start at $0800. The game is a single load: it never reads the tape
 * again.
 *
 * Result: the machine as the game reaches $0800 (everything loaded, the loader finished). */
#ifndef KLAX_TAPE_H
#define KLAX_TAPE_H
#include "../c64/machine.h"

#define TAPE_GAME_START 0x0800          /* the game's cold start: JMP $081F (CLD, SEI, LDX #$FF, TXS ...) */
typedef struct {
    Machine start;                      /* state as the boot jumps to TAPE_GAME_START */
} TapeAssets;

typedef void (*TapeProgress)(const char *what, int percent);
int tape_is_klax(const char *path);     /* quick check (reads only the boot header) */
int tape_extract(const char *tap, TapeAssets *out, TapeProgress cb, char *err, int errlen);
int tape_assets_save(const char *path, const TapeAssets *a);
int tape_assets_load(const char *path, TapeAssets *a);
uint32_t tape_assets_fingerprint(const TapeAssets *a);

/* research hooks (optional) */
extern void (*tape_frame_hook)(long frame);
#endif
