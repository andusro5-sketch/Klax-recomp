# How the port works

## Runtime
The game runs on a cycle-exact C64 core (`src/c64/machine.c`, shared with the Flimbo's Quest and Creatures ports).
Every CPU bus access takes one cycle, including the 6510's dummy accesses. Devices are clocked every cycle, interrupts
are sampled as on the real chip, and the CIA timers follow the pipeline measured by Wolfgang Lorenz's test programs.
The VIC-II halts the CPU during badlines and sprite fetches. The 6510 I/O port and a cassette deck are modelled too.
A line-based renderer draws the screen, each character cell with the VIC registers as they were when it was fetched.

One addition came from this port: the keyboard matrix is read both ways round. Klax checks each key twice
(`$FA1E`): the usual way (a column driven low on port A, the key's row read on port B), then the other way (the row
driven low on port B, the column read on port A). A joystick in port 1 can only pass the first test, so this stops it
being taken for a key. The core used to answer port A with the joystick alone, so no key was ever seen; now a row
driven low on port B also pulls down the columns of the keys held in it (`tests/test_keymatrix.c`). Games that never
drive port B (the others built on this core) read exactly what they did before.

## No Commodore ROMs
Once loaded, Klax runs with every ROM banked out (`$01 = $35`) and has its own interrupt vectors at `$FFFA-$FFFF`,
so it needs no ROM at all. Only the moment between the KERNAL's tape load and the turbo loader runs with the KERNAL
banked in, and there the core's own KERNAL area (`src/assets/kernal.c`, from the Creatures port: the interrupt entry
and exit, the hardware vectors and a few native stand-ins) is enough. Executing anything else in the KERNAL area is a
trap ("KERNAL routine not provided"); a whole game never reaches one.

## The cassette
The tape starts with a standard KERNAL file, `KLAX` (`$02A7-$0303`). Its last four bytes land on BASIC's error and
main-loop vectors, so when the KERNAL's `LOAD` returns to BASIC, the main-loop vector (`$0302`) takes BASIC to `$02A7`:

    LDY #4 / LDA #0 / JSR $0351 / DEY / BNE / JMP $0800

`$0351` is the turbo loader, carried in the header block itself (it lands in the cassette buffer at `$033C`). It banks
everything but I/O out (`$01 = $05`, which also starts the motor), sets its own interrupt vector (`$FFFE = $035F`) and
reads the tape under interrupt: CIA 1's FLAG input on each pulse, timer A to tell short pulses from long ones. Four
such blocks hold the whole game; the screen stays blank while they load, and the border changes colour with every
pulse (`INC $D020` in the interrupt). It then banks I/O back
in (`$01 = $35`), stops the CIA interrupts and jumps to `$0800`, the game's cold start (`JMP $081F`: `CLD`, `SEI`,
`LDX #$FF`, `TXS`, ...). The game never reads the tape again.

`tape_extract` (`src/assets/tape.c`) sets up the machine as the KERNAL's load leaves it (the boot file and its header
in place, motor off, interrupts on), plays the rest of the tape on the cycle-exact core from `$02A7` until the game
reaches `$0800`, and keeps that machine. That is all the port needs: it is saved as `klax_tape.bin`, and every start
of the game (and every restart from the pause menu) begins from it (`src/game/boot_tape.c`). Reading the tape takes
about 9600 emulated frames (a little over three minutes of a real cassette) and a few seconds on a PC.

The fingerprint is a hash of that machine's memory from `$0200` up. Zero page and the stack are left out: what the
loader's interrupts leave there depends on where a recording's pulses fall.

## Input
The game reads its controls through one routine, called each frame:

- **Keyboard** (the default): `$FA1E` with X = a key's place in the table at `$FA60`: Z left, X right, P up, L down,
  Space fire, Q the game's pause, W to go on, F1 to switch to the joystick (`$7A` bit 0).
- **Joystick** (after F1): `$707E`, which reads `$DC00 AND $DC01` (port 2, or port 1), and still Q, W and F1 from the
  keyboard.

Both land in the same flags (`$3B` left, `$3C` right, `$3D` up, `$3E` down, `$41` fire), so the port answers both
with the same control and never needs F1 (`src/game/hostio.c`). Up flips the tile on the paddle back onto the belt
(`$49`), down moves the belt twice per frame (`$58`, `$0895`), fire drops a tile. The same flags drive the title, the
wave choice (a hand moved with left and right) and the initials for the top scores (left and right step through A-Z
and space, fire takes a letter, `$6EBD`).

The pause: when the main loop sees Q (`$FB7E`) it waits at `$FB83` (`LDA $40 / BEQ $FB83`) until the interrupt sees W.
The port's pause button sends Q for a few frames, or W when the game is waiting there. The game spends nearly all of
a paused frame in that two-instruction loop, so one look at the program counter per frame tells.

## The game's memory
- Top scores: 10 entries of 11 bytes at `$6DEB`, best first: 7 score digits (0-9), a space and 3 letters (ASCII). An
  11th slot at `$6E59` takes a new score before the table is sorted (`$6FCA`). The port keeps the table in
  `klax_save.txt` when it changes, checks it on the way back in, and puts it into memory at start.
- The main loop waits for raster line `$FF` at `$6DB3` once per frame.

## Recompiled code (static recompiler)
**Not in the public repository.** `src/game/recomp_gen.c` is the game's own code, translated, so it is generated
locally from your own copy (commands below) and ignored by git. Without it the build uses `recomp_none.c` and the
game runs on the cycle-exact 6502 core with identical results, far faster than real time. Release builds do not
need it.

`tools/recomp.py` translates the game's 6502 code into C: every known instruction becomes a labelled C block that
performs exactly the bus cycles the 6502 performs (fetches, dummy accesses, reads, writes, the double write of
read-modify-write), through the same machine functions the core uses.

Safety rules:
- Each instruction checks its opcode byte (for self-modified code).
- Operands are read from memory when executed.
- Branch, JSR and JMP targets must match. If the game rewrote one, the instruction is executed with the operand
  found in memory.
- JSR keeps the real return address on the C64 stack, and stack tricks hand control back to the emulator.
- Code at `$E000-$FFFF` hands over to the emulator while the KERNAL area is banked in.
- Unknown code is emulated.
- `-verify` replays every native chunk on the emulator and compares the whole machine.

Collect coverage and code images of many situations, generate, and check:

    MODE=cov OUT=cov tools/identity_check.sh build/klax-headless klax_tape.bin 4
    python3 tools/recomp.py src/game/recomp_gen.c cov/title.img cov/title.cov cov/wave1_1.img cov/wave1_1.cov ...
    cmake --build build
    OUT=check tools/identity_check.sh build/klax-headless klax_tape.bin 4

The check runs each situation twice, once pure 6502 and once recompiled, and compares the whole 64K RAM afterwards.
The situations are the title with its top scores, play from each of the three starting waves (1, 6 and 11) with
several random players, two long games through game over, the initials and back to the title, and the game's own
pause. Every line must say `0 diff`. With that coverage, all executed instructions run natively, also in games the
coverage never saw, and `-verify` over a whole game finds 0 mismatches.

Testing options in `klax-headless` (none of them change the game):
- `-i script`: scripted controls, `-r seed`: random play after the script (moves the paddle, drops, sometimes flips).
- `-watch ADDR`: print every write to ADDR with the instruction after it (exact with `-noport`).
- `-press FRAME`: fire for 10 frames from FRAME, over scripted or random play.

## Sound
SID register writes are recorded with their exact CPU cycle and replayed into reSID once per frame.
