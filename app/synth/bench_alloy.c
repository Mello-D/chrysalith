/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* ALLOY's cost on the device (only in tools/bench/devbench.sh --alloy's build: CHRYS_DEVBENCH 3, included by bench_dev.c).
 * Every row is the part's chord (bench_dev.c syn_bench_chord: C3 G3 C4 E4 held, the least of 6 runs of 8 blocks) in tenths of
 * % of one core, ALLOY on part 0 with VOICES 4:
 *   a source alone (slot 0, amount 127, the others off): SAW, S2 S5 S7 (a stack of that many saws), SQR TRI SIN TAB FM NOI PUL
 *     SYN MUL VPS ENS
 *   a processor after a saw (slot 1): FLT DRV FLD LAD HPF CRU TUB FOR PHA   (the host's tools/bench numbers are the same rows, for the ratio)
 *   rolled patches (ROLL's generator, six sizes, the eight types in turn, a seed each): L = WEIGHT LITE, M = MID, H = HEAVY: the largest
 *     (X) and the mean (A) of ten, then the mean of the cost it thought it had in tenths of units (alloy_vcost x its voices, in tenths: the allowance is 24.0) */
static void syn_ba_slot(track_t *t, uint32_t s, uint32_t md, int32_t a, int32_t s1, int32_t s2, int32_t s3, int32_t s4)
{
    fmx_set(t->p, AL_FLD(s, ALF_MOD), (int32_t)md);
    fmx_set(t->p, AL_FLD(s, ALF_ROUTE), 0);
    fmx_set(t->p, AL_FLD(s, ALF_AMT), a);
    fmx_set(t->p, AL_FLD(s, ALF_S1), s1);
    fmx_set(t->p, AL_FLD(s, ALF_S2), s2);
    fmx_set(t->p, AL_FLD(s, ALF_S3), s3);
    fmx_set(t->p, AL_FLD(s, ALF_S4), s4);
}
static void syn_ba_clear(track_t *t)
{
    uint32_t s;
    for (s = 0; s < 8u; s++)
        syn_ba_slot(t, s, 0, 0, 0, 0, 0, 0);
    fmx_set(t->p, FX_ALV, 4);
}
static uint32_t syn_ba_row(track_t *t, const char **name, uint32_t *tenths, uint32_t m, const char *nm)
{
    name[m] = nm;
    tenths[m] = syn_bench_chord(t);
    return m + 1u;
}
uint32_t synth_devbench_alloy(const char **name, uint32_t *tenths, uint32_t max)
{
    static const struct { const char *nm; uint8_t md; int8_t s1, s2, s3, s4; } SRC[] = {
        {"SAW", ALM_SAW, 0, 0, 0, 0}, {"S2", ALM_SAWS, 2, 64, 64, 0}, {"S5", ALM_SAWS, 5, 64, 64, 0}, {"S7", ALM_SAWS, 7, 64, 64, 0},
        {"SQR", ALM_SQUARE, 0, 0, 0, 0}, {"TRI", ALM_TRI, 0, 0, 0, 0}, {"SIN", ALM_SINE, 0, 0, 0, 0}, {"TAB", ALM_TABLE, 60, 0, 0, 0},
        {"FM", ALM_FM, 40, 2, 0, 0}, {"NOI", ALM_NOISE, 60, 0, 0, 0}, {"PUL", ALM_PULSE, 64, 0, 0, 0}, {"SYN", ALM_SYNC, 60, 0, 0, 0},
        {"MUL", ALM_MULTI, 64, 6, 0, 0}, {"VPS", ALM_VPS, 50, 70, 0, 0}, {"ENS", ALM_ENS, 90, 50, 0, 0}};
    static const struct { const char *nm; uint8_t md; int8_t amt, s1, s2; } PRC[] = {
        {"FLT", ALM_FILTER, 80, 60, 64}, {"DRV", ALM_DRIVE, 60, 0, 0}, {"FLD", ALM_FOLD, 60, 0, 0}, {"LAD", ALM_LADDER, 80, 60, 64},
        {"HPF", ALM_HIPASS, 40, 0, 0}, {"CRU", ALM_CRUSH, 40, 20, 0}, {"TUB", ALM_TUBE, 60, 60, 0}, {"FOR", ALM_FORMANT, 60, 60, 64},
        {"PHA", ALM_PHASER, 60, 40, 70}};
    static char nm[8][3][5];
    track_t *t = &trk[0];
    uint32_t i, m = 0, w, e = 0;
    syn_bench_hold = 1;
    synth_sound(0u, SYN_ALLOY, 0u);
    for (i = 0; i < sizeof SRC / sizeof SRC[0] && m < max; i++) {
        syn_ba_clear(t);
        syn_ba_slot(t, 0, SRC[i].md, 127, SRC[i].s1, SRC[i].s2, SRC[i].s3, SRC[i].s4);
        m = syn_ba_row(t, name, tenths, m, SRC[i].nm);
    }
    for (i = 0; i < sizeof PRC / sizeof PRC[0] && m < max; i++) {
        syn_ba_clear(t);
        syn_ba_slot(t, 0, ALM_SAW, 127, 0, 0, 0, 0);
        syn_ba_slot(t, 1, PRC[i].md, PRC[i].amt, PRC[i].s1, PRC[i].s2, 0, 0);
        m = syn_ba_row(t, name, tenths, m, PRC[i].nm);
    }
    for (w = 0; w < 3u; w++) {                               /* WEIGHT: 1 LITE, 0 MID, 2 HEAVY */
        const uint32_t wt = w == 0 ? 1u : w == 1 ? 0u : 2u;
        uint32_t mx = 0, sum = 0, cs = 0;
        for (i = 0; i < 10u; i++) {
            uint32_t d;
            syn_ba_clear(t);
            fmx_set(t->p, FX_ALWT, (int32_t)wt);
            fmx_set(t->p, FX_ALY, (int32_t)(i & 7u));
            fmx_set(t->p, FX_ALV, wt == 1u ? 3 : wt == 2u ? 1 : 2);
            t->p[P_ALSD] = (int16_t)(100u + i * 37u);
            t->p[P_ALSZ] = (int16_t)(3u + i % 6u);
            ENGINES[eng_idx(t->eng_req)]->onput(t, P_ALSD);
            d = syn_bench_chord(t);
            mx = d > mx ? d : mx;
            sum += d;
            cs += alloy_vcost(t->p) * alloy_voices(t->p) * 10u;   /* (units: tenths of them) */
        }
        for (e = 0; e < 3u; e++)
            nm[w][e][0] = "LMH"[w], nm[w][e][1] = "XAC"[e], nm[w][e][2] = 0;
        name[m] = nm[w][0];
        tenths[m++] = mx;
        name[m] = nm[w][1];
        tenths[m++] = sum / 10u;
        name[m] = nm[w][2];
        tenths[m++] = cs / 10u;                  /* (tenths of units: shown like a %, 24.0 = the allowance) */
    }
    syn_bench_hold = 0;
    return m;
}
