![Klax - unofficial PC port](art/readme_banner.png)

# Klax — native PC port

An unofficial native Windows/Linux port of the Commodore 64 version of **Klax** (Domark / Tengen, 1990; the arcade
game by Atari Games, designed by Mark Pierce and Dave Akers; C64 code by Dave Vout and JJS, graphics by Dave
Colledge, music by Matt Furniss).

> **This repository contains no game data.** You need your own copy of the original cassette.
> The port reads what it needs from your `.tap` image the first time you run it.

- **Exact:** the game runs on a cycle-exact C64 core, so it plays exactly like the 1990 tape. Even the cassette's
  own turbo loader runs as it would on a real C64. A static recompiler can also turn the game's 6502 code into C that
  makes every bus cycle the original makes (checked byte for byte against the emulator). That generated code is made
  from your own copy and is not published here.
- **No Commodore ROMs:** the game needs no ROM at all once loaded; the few KERNAL entry points around the start are
  the port's own (see [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)).
- **Instant start:** the tape is read once, on the first start (a few seconds), and after that the game starts at once.
- **Sound:** reSID, the reference SID chip emulation (6581 or 8580).
- **Modern controls:** any controller or keyboard, all remappable in `klax.ini` (see
  [`docs/CONTROLS.md`](docs/CONTROLS.md)). The C64 game is played with the keyboard or, after pressing F1, a
  joystick; the port answers both with your controller, so neither has to be chosen.
- **Extras** (optional): the top scores kept between sessions, a pause menu, a CRT filter and integer scaling.

## Playing (Windows)

1. Download `Klax-<version>-Windows-x64.zip` from the [Releases](../../releases) page and unzip it.
2. Put **your own image of the original Domark / Tengen cassette** (the `.tap` file, any name) in the same folder as
   `Klax.exe`, and start `Klax.exe`. The first time, the port plays the tape internally (a progress bar shows; a few
   seconds) and creates `klax_tape.bin`. Dragging the file onto `Klax.exe`, running `Klax.exe klax.tap`, or
   `--game <folder>` pointing at a folder that holds it, also works.
3. After that, just run `Klax.exe`. Controls, sound and window options are in `klax.ini` (created on first start)
   and in the pause menu (Esc / Start).

You can also extract separately: `klax-extract-tape klax.tap [folder]`.

### With RecompLauncher
The release ships a [`recomplauncher.json`](recomplauncher.json), so [RecompLauncher](https://recomplauncher.com) can
install it, ask for the `.tap` file (with a "verified" badge for the known dump below), and show every setting on the
game's page. Under the launcher, settings, saves and the prepared game data live in the launcher's `recompdata`
folder (`--data <folder>` or `RECOMPLAUNCHER_DATA`). The launcher reads the cassette once during setup
(`--prepare --data <folder> <tape>`, no window), so the first start is instant.

### Requirements
- Windows 10 or 11, 64-bit, or a current 64-bit Linux (AppImage; it runs on the Steam Deck too).
- Graphics: any GPU with Direct3D 11 or OpenGL 2.1 (SDL2 picks automatically).
- Any XInput / DirectInput / PlayStation / Switch Pro controller supported by SDL2, or keyboard.
- A sound device is optional (without one the game runs silently at the correct speed).

## Supported game images

The port is built on the **original 1990 Domark / Tengen cassette** (version 1.03, as its title screen says). It runs
that tape's own boot and turbo loader to obtain the game, so no cracked copy is needed. After reading the tape, the
extractor prints a fingerprint of the game it found (its memory from `$0200` up, without the bytes that depend on
tape timing).

| Image | Size | SHA-1 | CRC32 | Fingerprint |
|---|---|---|---|---|
| Klax (1990)(Domark - Tengen).tap | 555287 | `c5724a9c3d826fe05b4960b16e2e1a2212a35483` | `80e9ac6a` | `6d303b51` (reference) |

Other recordings of the same cassette should give the same fingerprint. If yours doesn't, please open an issue with
its size, checksums and fingerprint.

## Building

Requirements: CMake 3.16+, a C11/C++11 compiler (Visual Studio 2019+, GCC, Clang), Git.

```sh
git clone <this repo> && cd klax-recomp
cmake -S . -B build -DKLAX_FETCH_SDL=ON     # on Windows SDL2 is fetched automatically
cmake --build build --config Release
```

- **SDL2**: found via `find_package`, or downloaded and built with `-DKLAX_FETCH_SDL=ON` (default on Windows).
- **reSID** (SID sound emulation, GPL): downloaded from `github.com/daglem/reSID` by default, or point
  `-DKLAX_RESID_DIR=<dir>` at any reSID source folder containing `sid.cc` (for example VICE's `src/resid`).
- Without SDL2, only `klax-extract-tape` and `klax-headless` are built (useful for tests and CI).

### Tests
```sh
ctest --test-dir build -C Release
```
`test_input`, `test_settings`, `test_menu`, `test_keymatrix` and `test_kernal` always run. `tape_check`, which plays
the cassette, checks the game's fingerprint and runs its title, needs your own cassette: set `KLAX_TEST_TAP` to the
`.tap` file before configuring.

### Recompiled code and the identity check
See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md). In short:

```sh
MODE=cov OUT=cov tools/identity_check.sh build/klax-headless klax_tape.bin 4   # coverage of many situations
python3 tools/recomp.py src/game/recomp_gen.c cov/title.img cov/title.cov ...     # every .img/.cov pair
cmake --build build && tools/identity_check.sh build/klax-headless klax_tape.bin 4   # every line: 0 diff
```

### Headless runs
`klax-headless klax_tape.bin 3000 -i input.txt -shot 1500:frame.ppm -sidlog sid.txt` runs the game without
a window, with scripted input, saving frames and SID register logs. The options are listed at the top of
`src/main_headless.c`.

## Contributing
Never commit game data, memory dumps, the generated `recomp_gen.c` or disassembly listings containing the game's
bytes. `.gitignore` blocks the common file types.

## Licence
GPL-3.0-or-later (see `LICENSE`); reSID is GPL as well. Klax is © Atari Games; the C64 version © 1990 Tengen,
published by Domark. This project is not affiliated with or endorsed by any rights holder, and distributes none of
their data.
