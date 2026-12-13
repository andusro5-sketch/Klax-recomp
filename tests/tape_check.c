/* tape_check klax.tap
 * Plays your own cassette on the cycle-exact core (as the first start does), checks that the game it loads is the
 * known one (fingerprint), and that the game then runs its title for 12 seconds with its top-scores table in memory.
 * Needs your own cassette image. */
#include "assets/tape.h"
#include "game/game.h"
#include "game/hostio.h"
#include "c64/machine.h"
#include "c64/vic.h"
#include <stdio.h>
#include <string.h>

#define KLAX_REFERENCE_FINGERPRINT 0x6d303b51u   /* the game on the reference image (README, "Supported game images") */
static TapeAssets A;
static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)
int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s klax.tap\n", argv[0]); return 1; }
    char err[256] = "";
    CHECK(tape_is_klax(argv[1]), "boot header recognised");
    CHECK(tape_extract(argv[1], &A, NULL, err, sizeof err) == 0, "the tape loads to the game's start ($0800)");
    if (err[0]) printf("      %s\n", err);
    uint32_t fp = tape_assets_fingerprint(&A);
    printf("      fingerprint %08x\n", fp);
    CHECK(fp == KLAX_REFERENCE_FINGERPRINT, "the game loaded is the reference game");
    hostio_install();
    game_boot_tape(&A);
    vic_reset();
    H.end_of_line = vic_end_of_line;
    for (int f = 0; f < 600; f++) if (machine_run_frame() < 0) { printf("trap at $%04X\n", M.pc); fails++; break; }
    uint8_t t[GAME_HI_BYTES];
    CHECK(hostio_hiscores_get(t), "the top-scores table is where the port expects it");
    printf("%d failures\n", fails);
    return fails != 0;
}
