/* The core's own KERNAL area: the few KERNAL entry points C64 games of this core use (no ROM image).
 *
 * Written for the Creatures port, whose cassette boot clears the screen and resets the machine through the KERNAL.
 * Klax needs much less: its boot runs with the KERNAL banked in only from the end of the KERNAL's tape load until its
 * turbo loader banks it out, a few instructions later, and the game itself never banks it in. Each routine here does
 * to the machine what the C64 KERNAL routine does to it.
 *
 * The interrupt entries and exits ($FF48, $EA7E, $FE43, $FEBC), the hardware vectors and the default vector table
 * are code and data in the core's KERNAL area, run by the interpreter like the real ROM; longer routines are
 * native hooks. Every hook first checks that the KERNAL is banked in ($01 bit 1, HIRAM): the same addresses are ordinary RAM
 * holding the game's own code once it runs with $01 = $35, and there the hook steps aside. */
#ifndef KLAX_KERNAL_H
#define KLAX_KERNAL_H
#include "../c64/machine.h"

void kernal_install(void);   /* fill the KERNAL area (machine_kernal) and add the hooks (leaves other hooks alone) */
#endif
