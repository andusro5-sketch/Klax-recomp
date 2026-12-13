/* Runtime for the original cassette. The game is a single load, so the port starts from the machine state the
 * original reaches when its loader has read the whole tape and jumps to the game's cold start ($0800). From there
 * everything is the original program. */
#include "game.h"
#include "../c64/machine.h"
#include "../assets/kernal.h"
#include <string.h>

void game_boot_tape(const TapeAssets *A) {
    M = A->start;
    M.take_irq = M.take_nmi = 0;
    machine_tape_insert(NULL, 0, 0);
    memset(machine_hooks, 0, sizeof machine_hooks);
    kernal_install();                       /* only active while the KERNAL is banked in (the game never banks it in) */
}
