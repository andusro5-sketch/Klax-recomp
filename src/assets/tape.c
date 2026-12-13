#include "tape.h"
#include "kernal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- TAP ---------------- */
static uint32_t *tap_read(const char *path, long *count, char *err, int errlen) {
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(err, errlen, "cannot open %s", path); return NULL; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc(n > 0 ? n : 1);
    if (n <= 0 || fread(d, 1, n, f) != (size_t)n) { fclose(f); free(d); snprintf(err, errlen, "read error %s", path); return NULL; }
    fclose(f);
    if (n < 20 || memcmp(d, "C64-TAPE-RAW", 12)) { free(d); snprintf(err, errlen, "%s is not a C64 .tap file", path); return NULL; }
    int ver = d[12];
    uint32_t *p = malloc(sizeof(uint32_t) * (n + 1)); long np = 0;
    for (long i = 20; i < n;) {
        uint8_t b = d[i++];
        if (b) p[np++] = b * 8u;
        else if (ver >= 1 && i + 3 <= n) { p[np++] = d[i] | d[i + 1] << 8 | d[i + 2] << 16; i += 3; }
        else p[np++] = 256 * 8u;
    }
    free(d); *count = np; return p;
}

/* ---------------- standard CBM tape blocks (the boot header the KERNAL loads) ---------------- */
typedef struct { long pos, end; int len; uint8_t data[256]; } CbmBlock;
static int cbm_blocks(const uint32_t *p, long n, CbmBlock *out, int max) {
    /* thresholds from the three histogram peaks of the first 50000 pulses */
    static long h[256]; memset(h, 0, sizeof h);
    long lim = n < 50000 ? n : 50000;
    for (long i = 0; i < lim; i++) { uint32_t v = p[i] / 8; if (v > 0x20 && v < 0x80) h[v]++; }
    int pk[3] = {0, 0, 0};
    for (int v = 0x21; v < 0x80; v++) if (h[v] > h[pk[0]]) pk[0] = v;
    for (int k = 1; k < 3; k++) for (int v = pk[k - 1] + 6; v < pk[k - 1] + 40 && v < 0x80; v++) if (h[v] > h[pk[k]]) pk[k] = v;
    if (!pk[0] || h[pk[1]] < 20 || h[pk[2]] < 20) return 0;
    uint32_t sm = (pk[0] + pk[1]) * 4, ml = (pk[1] + pk[2]) * 4;
    int nb = 0;
    for (long i = 0; i + 20 < lim && nb < max;) {
        #define CLS(x) ((x) < sm ? 0 : (x) < ml ? 1 : 2)
        if (!(CLS(p[i]) == 2 && CLS(p[i + 1]) == 1)) { i++; continue; }
        CbmBlock *b = &out[nb]; b->len = 0; b->pos = i;
        long j = i;
        while (j + 20 <= lim && CLS(p[j]) == 2 && CLS(p[j + 1]) == 1 && b->len < 256) {
            int v = 0, ok = 1;
            for (int k = 0; k < 9 && ok; k++) {
                int a = CLS(p[j + 2 + 2 * k]), c = CLS(p[j + 3 + 2 * k]);
                int bit = (a == 0 && c == 1) ? 0 : (a == 1 && c == 0) ? 1 : -1;
                if (bit < 0) ok = 0; else if (k < 8) v |= bit << k;
            }
            if (!ok) break;
            b->data[b->len++] = (uint8_t)v; j += 20;
        }
        b->end = j;
        if (b->len > 8) nb++;
        i = j > i ? j + 1 : i + 1;
        #undef CLS
    }
    return nb;
}

/* the boot header: "KLAX", loaded to $02A7-$0303 (its last four bytes are BASIC's error and main-loop vectors, the
 * main loop now pointing at $02A7); the header block itself carries the turbo loader, at $0351 in the cassette buffer */
static const char BOOT_NAME[] = "KLAX";
static int header_ok(const CbmBlock *blk, int nblk) {
    if (nblk < 3 || blk[0].len < 9 + 192 || blk[0].data[9] != 3) return 0;
    const uint8_t *hdr = blk[0].data + 9;
    if (memcmp(hdr + 5, BOOT_NAME, sizeof BOOT_NAME - 1) || hdr[5 + sizeof BOOT_NAME - 1] != ' ') return 0;
    if ((hdr[1] | hdr[2] << 8) != 0x02A7 || (hdr[3] | hdr[4] << 8) != 0x0304) return 0;
    const CbmBlock *d = &blk[2];
    return d->len >= 9 + 93 && d->data[9 + 93 - 2] == 0xA7 && d->data[9 + 93 - 1] == 0x02;
}

/* ---------------- running the tape ---------------- */
static int trapped;
void (*tape_frame_hook)(long frame);
static void on_trap(const char *why, u16 pc) { (void)why; (void)pc; trapped = 1; }

int tape_is_klax(const char *path) {
    long n; char err[64];
    uint32_t *p = tap_read(path, &n, err, sizeof err); if (!p) return 0;
    CbmBlock blk[8]; int ok = header_ok(blk, cbm_blocks(p, n, blk, 8));
    free(p);
    return ok;
}

static void extract_sid_write(u8 reg, u8 val, uint64_t cycle) { (void)reg; (void)val; (void)cycle; }

/* RAM at power-on: blocks of 64 bytes of $00 and $FF (as on real C64s and in VICE) */
static void power_on_ram(void) {
    for (int a = 0; a < 65536; a++) M.ram[a] = (u8)(((a & 64) ? 0xFF : 0) ^ ((a & 0x4000) ? 0xFF : 0));
}

int tape_extract(const char *tap, TapeAssets *A, TapeProgress cb, char *err, int errlen) {
    long n;
    uint32_t *p = tap_read(tap, &n, err, errlen); if (!p) return 1;
    CbmBlock blk[8]; int nblk = cbm_blocks(p, n, blk, 8);
    if (!header_ok(blk, nblk)) { snprintf(err, errlen, "not the Klax cassette (Domark / Tengen): boot header not found"); free(p); return 1; }

    /* The machine as the KERNAL's tape load has ended and BASIC has gone back to its main loop: header in the
     * cassette buffer ($033C), "KLAX" loaded at $02A7-$0303, motor off, interrupts on. The main loop's vector at
     * $0302 now points at $02A7: LDY #4 / JSR $0351 (four turbo blocks) / JMP $0800. */
    machine_reset();
    memset(machine_hooks, 0, sizeof(NativeHook) * 65536);
    H.trap = on_trap; H.read_joy2 = NULL; H.read_keys = NULL; H.end_of_line = NULL; H.sid_write = extract_sid_write; H.end_of_frame = NULL;
    trapped = 0;
    power_on_ram();
    memset(M.ram + 0x200, 0, 0x200);
    memset(M.ram + 0x400, 0x20, 1000);
    for (int i = 0; i < 1000; i++) M.colram[i] = 14;
    memcpy(M.ram + 0x033C, blk[0].data + 9, 192);
    memcpy(M.ram + 0x02A7, blk[2].data + 9, 93);
    M.ram[0x314] = 0x31; M.ram[0x315] = 0xEA;   /* the KERNAL's own IRQ, BRK and NMI vectors */
    M.ram[0x316] = 0x66; M.ram[0x317] = 0xFE; M.ram[0x318] = 0x47; M.ram[0x319] = 0xFE;
    M.ram[0x286] = 14;
    bus_write(0, 0x2F); bus_write(1, 0x37);     /* motor off (the KERNAL stops it at the end of a load) */
    M.vic[0x11] = 0x1B; M.vic[0x18] = 0x15; M.vic[0x20] = 14; M.vic[0x21] = 6;
    M.sp = 0xF8; M.fi = 0; M.pc = 0x02A7;
    kernal_install();
    machine_tape_insert(p, n, blk[nblk - 1].end); machine_tape_play(1);

    /* play the tape until the boot jumps to the game */
    long ended = -1;   /* frame the tape ran out */
    for (long fr = 0; ; fr++) {
        if (fr > 20000 || trapped) { snprintf(err, errlen, "the tape did not load (frame %ld, $%04X)", fr, M.pc); goto fail; }
        uint64_t f0 = M.frame; int reached = 0;
        while (M.frame == f0) {
            if (M.pc == TAPE_GAME_START && M.ram[0x0800] == 0x4C && M.ram[0x081F] == 0xD8 && M.ram[0x0820] == 0x78) { reached = 1; break; }
            if (cpu_step() < 0) { snprintf(err, errlen, "emulation trap at $%04X", M.pc); goto fail; }
        }
        if (reached) break;
        if (machine_tape_position() >= n - 1) {   /* the tape has run out and the loader still waits: a damaged block */
            if (ended < 0) ended = fr;
            if (fr - ended > 500) { snprintf(err, errlen, "the tape ended before the game was loaded"); goto fail; }
        }
        if (tape_frame_hook) tape_frame_hook(fr);
        if (cb && fr % 250 == 0) cb("Loading", (int)(machine_tape_position() * 100 / n));
    }
    A->start = M;
    A->start.take_irq = A->start.take_nmi = 0;
    machine_tape_insert(NULL, 0, 0);
    free(p);
    if (cb) cb("Done", 100);
    return 0;
fail:
    machine_tape_insert(NULL, 0, 0);
    free(p);
    return 1;
}

static const char TMAGIC[8] = { 'K','L','A','X','T','A','P','1' };
static int save_blob(const char *path, const char *magic, const void *p, uint32_t sz) {
    FILE *f = fopen(path, "wb"); if (!f) return 1;
    int ok = fwrite(magic, 1, 8, f) == 8 && fwrite(&sz, 4, 1, f) == 1 && fwrite(p, sz, 1, f) == 1;
    return (fclose(f) || !ok) ? 1 : 0;
}
static int load_blob(const char *path, const char *magic, void *p, uint32_t sz) {
    FILE *f = fopen(path, "rb"); if (!f) return 1;
    char m[8]; uint32_t s = 0;
    int ok = fread(m, 1, 8, f) == 8 && !memcmp(m, magic, 8) && fread(&s, 4, 1, f) == 1 && s == sz && fread(p, sz, 1, f) == 1;
    fclose(f); return ok ? 0 : 2;
}
int tape_assets_save(const char *path, const TapeAssets *a) { return save_blob(path, TMAGIC, a, sizeof *a); }
int tape_assets_load(const char *path, TapeAssets *a) { return load_blob(path, TMAGIC, a, sizeof *a); }
/* the game itself: memory from $0200 on (zero page and stack hold what the loader's interrupts happened to leave,
 * which depends on where a recording's pulses fall) */
uint32_t tape_assets_fingerprint(const TapeAssets *a) {
    uint32_t h = 2166136261u;
    for (int i = 0x200; i < 65536; i++) { h ^= a->start.ram[i]; h *= 16777619u; }
    return h;
}
