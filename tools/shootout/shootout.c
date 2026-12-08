/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The reverb shootout: the same phrases played by CHRYSALITH's synth (app/synth/synth.c, as the FM-1 renders it), written
 * as WAV files for listening side by side. (2026-11-21: the plate, Mutable Instruments' reverb, chosen by ear over
 * FRASIL's CLOUD; this now tunes it.)
 *   tools/shootout/build.sh && build/shootout/shootout OUTDIR
 * Each phrase: a sound, its notes or chords, then a tail. Three versions of each:
 *   0-dry       the synth with its reverb off (synth_reverb_mix 0)
 *   1-plate     the dry render through the plate here, its tail WET_DB under the dry (RMS over the phrase): the
 *               balance the shootout was judged at
 *   2-firmware  the synth as the FM-1 plays it: its own sends, plate and mix (synth.c SYN_PLATE, SYN_WET)
 * Each file is brought to -20 dBFS RMS (peaks under -1 dBFS); the firmware's tail level against the dry is printed,
 * to compare with WET_DB. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "synth.h"
#include "mi_reverb.h"

#define FS 44100
#define BLK 256
#define MAXS (FS * 40)

typedef struct { float at; int kind; int a, b; } ev_t;   /* kind 0: chord on (id, root), 1: chord off, 2: note on,
                                                         * 3: note off */
typedef struct {
    const char *name;
    int preset;
    float len, send;                                     /* seconds; the reverb send 0..1 (1-plate's) */
    const ev_t *ev;
    int nev;
} phrase_t;

/* the chords: HARP's MAJ1 set (chord ids 0..11), C */
static const ev_t PAD[] = {   /* SOFT PAD: four chords, a long tail */
    {0.0f, 0, 0, 0}, {2.6f, 1, 0, 0}, {2.6f, 0, 5, 0}, {5.2f, 1, 5, 0}, {5.2f, 0, 3, 0}, {7.8f, 1, 3, 0},
    {7.8f, 0, 4, 0}, {10.4f, 1, 4, 0}};
static const ev_t BELLS[] = {   /* GLASS BELL: a slow pentatonic line, notes left to ring */
    {0.0f, 2, 72, 100}, {0.7f, 3, 72, 0}, {0.8f, 2, 76, 90}, {1.5f, 3, 76, 0}, {1.6f, 2, 79, 95}, {2.3f, 3, 79, 0},
    {2.4f, 2, 84, 80}, {3.1f, 3, 84, 0}, {3.6f, 2, 81, 90}, {4.3f, 3, 81, 0}, {4.4f, 2, 79, 85}, {5.1f, 3, 79, 0},
    {5.6f, 2, 76, 95}, {6.3f, 3, 76, 0}, {6.4f, 2, 74, 80}, {7.1f, 3, 74, 0}, {7.6f, 2, 72, 100}, {8.6f, 3, 72, 0}};
static const ev_t KEYS[] = {   /* TINE EP: short chords, then one held */
    {0.0f, 0, 0, 0}, {0.35f, 1, 0, 0}, {1.0f, 0, 5, 0}, {1.35f, 1, 5, 0}, {2.0f, 0, 3, 0}, {2.35f, 1, 3, 0},
    {3.0f, 0, 4, 0}, {3.35f, 1, 4, 0}, {4.0f, 0, 0, 0}, {6.0f, 1, 0, 0}};
#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))
static const phrase_t PHRASES[] = {
    {"pad", 4, 22.0f, 0.55f, PAD, N(PAD)},
    {"bells", 1, 16.0f, 0.55f, BELLS, N(BELLS)},
    {"keys", 0, 12.0f, 0.35f, KEYS, N(KEYS)},
};
#define WET_DB -5.0                                    /* 1-plate's tail this far under the dry, RMS */

static float dl[MAXS], dr[MAXS], fl[MAXS], fr[MAXS], ol[MAXS], or_[MAXS], al[MAXS], ar[MAXS], sl[BLK], sr[BLK];

static int render(const phrase_t *p, float wet, float *l, float *r)   /* the phrase through the synth */
{
    int32_t lr[2 * BLK];
    int n = (int)(p->len * FS) / BLK * BLK, i, j, e = 0;
    synth_init();
    synth_reverb_mix(wet);
    synth_sound(0, SYN_FM6, (uint32_t)p->preset);
    for (i = 0; i < n; i += BLK) {
        float t = (float)i / FS;
        for (; e < p->nev && p->ev[e].at <= t; e++) {
            const ev_t *v = &p->ev[e];
            if (v->kind == 0) synth_chord_on(0, (uint32_t)v->a, (uint32_t)v->b, 90);
            else if (v->kind == 1) synth_chord_off(0, (uint32_t)v->a, (uint32_t)v->b);
            else if (v->kind == 2) synth_note_on(0, (uint32_t)v->a, (uint32_t)v->b);
            else synth_note_off(0, (uint32_t)v->a);
        }
        synth_render(lr, BLK, 4096);
        for (j = 0; j < BLK; j++) {
            l[i + j] = (float)lr[2 * j] / 8388608.0f;
            r[i + j] = (float)lr[2 * j + 1] / 8388608.0f;
        }
    }
    return n;
}

static double energy(const float *l, const float *r, int n)
{
    double s = 0.0;
    int i;
    for (i = 0; i < n; i++)
        s += (double)l[i] * l[i] + (double)r[i] * r[i];
    return s;
}

static void write_wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    uint32_t data = (uint32_t)n * 4u, v32;
    uint16_t v16;
    int i;
    if (!f) { perror(path); exit(1); }
    fwrite("RIFF", 1, 4, f); v32 = 36 + data; fwrite(&v32, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v32 = 16; fwrite(&v32, 4, 1, f); v16 = 1; fwrite(&v16, 2, 1, f); v16 = 2; fwrite(&v16, 2, 1, f);
    v32 = FS; fwrite(&v32, 4, 1, f); v32 = FS * 4; fwrite(&v32, 4, 1, f); v16 = 4; fwrite(&v16, 2, 1, f);
    v16 = 16; fwrite(&v16, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    for (i = 0; i < n; i++) {
        int16_t s[2];
        float x = l[i] * 32767.0f, y = r[i] * 32767.0f;
        s[0] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
        s[1] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
        fwrite(s, 2, 2, f);
    }
    fclose(f);
}

static void normalise_write(const char *out, const char *name, const char *ver, float *l, float *r, int n)
{
    char path[512];
    double pk = 0.0, g;
    int i;
    for (i = 0; i < n; i++)
        pk = fmax(pk, fmax(fabs(l[i]), fabs(r[i])));
    g = 0.1 / sqrt(energy(l, r, n) / (2.0 * n) + 1e-20);   /* -20 dBFS RMS */
    if (pk * g > 0.89)                                    /* (peaks under -1 dBFS) */
        g = 0.89 / pk;
    for (i = 0; i < n; i++) {
        l[i] *= (float)g;
        r[i] *= (float)g;
    }
    snprintf(path, sizeof path, "%s/%s-%s.wav", out, name, ver);
    write_wav(path, l, r, n);
    printf("%s\n", path);
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : ".";
    int pi;
    for (pi = 0; pi < N(PHRASES); pi++) {
        const phrase_t *p = &PHRASES[pi];
        int n = render(p, 0.0f, dl, dr), i, j;
        double ed = energy(dl, dr, n), gw;
        mi_reverb_params_t m = {.time = 0.9f, .diffusion = 0.625f, .lp = 0.6f, .input_gain = 0.2f};
        render(p, 0.6f, fl, fr);                          /* (the firmware's: synth.c SYN_WET) */
        printf("%-6s firmware tail vs dry: %+5.1f dB (the shootout's: %+.1f)\n", p->name,
               10.0 * log10(fmax(energy(fl, fr, n) - ed, 1e-20) / ed), WET_DB);
        mi_reverb_init();
        mi_reverb_set(&m);
        for (i = 0; i < n; i += BLK) {
            for (j = 0; j < BLK; j++) {
                sl[j] = dl[i + j] * p->send;
                sr[j] = dr[i + j] * p->send;
            }
            mi_reverb_process(sl, sr, al + i, ar + i, BLK);
        }
        gw = sqrt(ed / energy(al, ar, n)) * pow(10.0, WET_DB / 20.0);
        for (i = 0; i < n; i++) {
            ol[i] = dl[i] + al[i] * (float)gw;
            or_[i] = dr[i] + ar[i] * (float)gw;
        }
        normalise_write(out, p->name, "0-dry", dl, dr, n);
        normalise_write(out, p->name, "1-plate", ol, or_, n);
        normalise_write(out, p->name, "2-firmware", fl, fr, n);
    }
    return 0;
}
