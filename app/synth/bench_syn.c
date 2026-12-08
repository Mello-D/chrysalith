/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The CPU bench's synth half (bench.h; only in tools/bench's host build, included at synth.c's end): the rows' sums,
 * the timer's own cost, and the script's "bench" commands (app.c app_host_cmd hands them here):
 *   bench start                       every row from 0 (the window opens)
 *   bench stop LABEL                  the window's rows as one JSON line onto $CHRYS_BENCH_OUT (else stdout)
 *   bench sound PART ENGINE PRESET    the part's sound (ENGINE a synth.h number or its name)
 *   bench fx PART LAYER AMOUNT        the part's layers all 0 but LAYER (a SYN_LY_ name's tail, or "none"), floors 0
 *   bench notes PART VEL N1 N2 ..     notes on (held until "bench up PART")
 *   bench up PART                     the part's held notes off
 *   bench presets                     every sound, a line each onto stdout: "preset ENGINE INDEX TYPE NAME"
 * The engines' rows are named here (Yehnah's numbers: ENGINES[i]->name). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

uint64_t bn_cyc[2][BN_NROWS], bn_last[2], bn_samp;
uint32_t bn_cnt[2][BN_NROWS];
static double bn_cal = -1.0;                                 /* one lap's own ticks (a lap timed against itself) */
static const char *const BN_NAME[BN_NROWS] = {
#define BN_ROW(id, name, lvl) name,
#include "bench_rows.h"
#undef BN_ROW
};
static const char *const BN_LY[SYN_NLAYERS] = {
    "WOBBLE", "SAT", "WEAR", "CRACKLE", "CRUSH", "LOWPASS", "CHORUS", "PAN", "DRIVE", "DELAY", "RES", "SHIMMER",
    "GRAINS", "FREEZE", "RING", "PHASER", "FOLD", "PATTERN", "RESLEN", "DOWNS", "AMP", "RADIO", "PHONE", "FORMANT",
    "SPUTTER", "GLITCH", "TAPESTOP", "WARP", "COLOUR", "SUBOCT", "OCTUP", "CHAOS"};
static uint8_t bn_held[NTRK][16], bn_nheld[NTRK];

static void bn_calibrate(void)
{
    uint32_t i;
    const uint32_t c = plat_core() & 1u;
    bn_cyc[c][BN_CAL] = 0;
    bn_cnt[c][BN_CAL] = 0;
    bn_last[c] = bn_tsc();
    for (i = 0; i < 200000u; i++)
        bn_lap(BN_CAL);
    bn_cal = (double)bn_cyc[c][BN_CAL] / (double)bn_cnt[c][BN_CAL];
}

static void bn_stop(const char *label)
{
    const char *path = getenv("CHRYS_BENCH_OUT");
    FILE *f = path ? fopen(path, "a") : stdout;
    uint32_t i;
    if (!f)
        return;
    fprintf(f, "{\"label\": \"%s\", \"level\": %d, \"samples\": %llu, \"cal\": %.2f, \"rows\": {", label, CHRYS_BENCH,
            (unsigned long long)bn_samp, bn_cal);
    for (i = 0; i < BN_NROWS; i++) {
        char nm[64];
        if (i >= BN_ENG0 && i < BN_ENG0 + NENGINES)
            snprintf(nm, sizeof nm, "voices.eng.%s", ENGINES[i - BN_ENG0] ? ENGINES[i - BN_ENG0]->name : "?");
        else
            snprintf(nm, sizeof nm, "%s", BN_NAME[i]);
        fprintf(f, "%s\"%s\": [%llu, %u, %llu, %u]", i ? ", " : "", nm, (unsigned long long)bn_cyc[0][i],
                bn_cnt[0][i], (unsigned long long)bn_cyc[1][i], bn_cnt[1][i]);
    }
    fprintf(f, "}}\n");
    if (f != stdout)
        fclose(f);
}

static int bn_engine(const char *w)
{
    uint32_t e;
    for (e = 0; e < SYN_NENGINES; e++)
        if (!strcmp(w, SYN_E(e)->name))
            return (int)e;
    return w[0] >= '0' && w[0] <= '9' ? atoi(w) : -1;
}

/* the line's words after "bench": 1 handled */
int synth_bench_cmd(const char *line)
{
    char w[8][32] = {{0}};
    int n = sscanf(line, "%*s %31s %31s %31s %31s %31s %31s %31s %31s", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
    uint32_t p = (uint32_t)atoi(w[1]) % NTRK, i;
    if (n < 1)
        return 0;
    if (!strcmp(w[0], "start")) {
        if (bn_cal < 0.0)
            bn_calibrate();
        memset(bn_cyc, 0, sizeof bn_cyc);
        memset(bn_cnt, 0, sizeof bn_cnt);
        bn_samp = 0;
    } else if (!strcmp(w[0], "stop")) {
        bn_stop(n > 1 ? w[1] : "");
    } else if (!strcmp(w[0], "presets")) {
        uint32_t e, q;
        for (e = 0; e < SYN_NENGINES; e++)
            for (q = 0; q < synth_npresets(e); q++)
                printf("preset %s %u %u %s\n", synth_engine_name(e), (unsigned)q, (unsigned)synth_preset_type(e, q),
                       synth_preset_name(e, q));
    } else if (!strcmp(w[0], "sound") && n >= 4) {
        const int e = bn_engine(w[2]);
        if (e < 0 || e >= SYN_NENGINES)
            return printf("bench: no engine %s\n", w[2]), 1;
        synth_sound(p, (uint32_t)e, (uint32_t)atoi(w[3]));
    } else if (!strcmp(w[0], "fx") && n >= 4) {
        int L = -1;
        for (i = 0; i < SYN_NLAYERS; i++)
            if (!strcmp(w[2], BN_LY[i]))
                L = (int)i;
        if (L < 0 && strcmp(w[2], "none"))
            return printf("bench: no layer %s\n", w[2]), 1;
        for (i = 0; i < SYN_NLAYERS; i++) {
            ly_tgt[p][i] = (int)i == L ? (float)atof(w[3]) : 0.0f;
            ly_floor[p][i] = 0.0f;
        }
        ly_gen[p]++;
    } else if (!strcmp(w[0], "notes") && n >= 4) {
        const uint32_t vel = (uint32_t)atoi(w[2]);
        for (i = 3; i < (uint32_t)n && bn_nheld[p] < sizeof bn_held[p]; i++) {
            bn_held[p][bn_nheld[p]++] = (uint8_t)atoi(w[i]);
            synth_note_on(p, (uint32_t)atoi(w[i]), vel);
        }
    } else if (!strcmp(w[0], "up") && n >= 2) {
        for (i = 0; i < bn_nheld[p]; i++)
            synth_note_off(p, bn_held[p][i]);
        bn_nheld[p] = 0;
    } else {
        printf("bench: %s?\n", w[0]);
    }
    return 1;
}
