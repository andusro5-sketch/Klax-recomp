/* klax-extract-tape klax.tap [out_dir]
 * Plays your own cassette on the emulated C64 and writes klax_tape.bin. */
#include "../assets/tape.h"
#include <stdio.h>
#include <string.h>
static void progress(const char *what, int pct) { fprintf(stderr, "\r%-20s %3d%%", what, pct); if (pct == 100) fputc('\n', stderr); }
int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s klax.tap [out_dir]\n", argv[0]); return 1; }
    static TapeAssets A; char err[256] = "";
    if (tape_extract(argv[1], &A, progress, err, sizeof err)) { fprintf(stderr, "\nerror: %s\n", err); return 2; }
    char p1[1024]; const char *d = argc > 2 ? argv[2] : ".";
    snprintf(p1, sizeof p1, "%s/klax_tape.bin", d);
    if (tape_assets_save(p1, &A)) { fprintf(stderr, "cannot write to %s\n", d); return 3; }
    fprintf(stderr, "fingerprint %08x\nwrote %s\n", tape_assets_fingerprint(&A), p1);
    return 0;
}
