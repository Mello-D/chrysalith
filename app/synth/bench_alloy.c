/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* ALLOY's cost on the device (only in tools/bench/devbench.sh --alloy's build: CHRYS_DEVBENCH 3, and --alloy-roll's: 4, the two apart because a build with both is over the app slot; included by bench_dev.c).
 * Every row is the part's chord (bench_dev.c syn_bench_chord: C3 G3 C4 E4 held, the least of 6 runs of 8 blocks) in tenths of
 * % of one core, ALLOY on part 0 with VOICES 4:
 *   a source alone (slot 0, amount 127, the others off): SAW, S2 S5 S7 (a stack of that many saws), SQR TRI SIN TAB FM NOI PUL
 *     SYN MUL VPS ENS
 *   a processor after a saw (slot 1): FLT DRV FLD LAD HPF CRU TUB FOR PHA   (the host's tools/bench numbers are the same rows, for the ratio)
 *   rolled patches (ROLL's generator, six sizes, the eight types in turn, a seed each): L = WEIGHT LITE, M = MID, H = HEAVY: the largest
 *     (X) and the mean (A) of ten, then the mean of the cost it thought it had in tenths of units (alloy_vcost x its voices, in tenths: the allowance is 24.0) */
static void syn_ba_slot(track_t *t, uint32_t s, const int8_t *v)   /* v: module, amount, S1..S4 */
{
    uint32_t f;
    fmx_set(t->p, AL_FLD(s, ALF_MOD), v[0]);
    fmx_set(t->p, AL_FLD(s, ALF_ROUTE), 0);
    for (f = 0; f < 5u; f++)
        fmx_set(t->p, AL_FLD(s, ALF_AMT + f), v[1u + f]);
}
static uint32_t syn_ba_row(track_t *t, uint32_t *tenths, uint32_t m)
{
    tenths[m] = syn_bench_chord(t);
    return m + 1u;
}
uint32_t synth_devbench_alloy(const char **name, uint32_t *tenths, uint32_t max)
{
    static const struct { char nm[4]; int8_t v[6]; } RW[] = {   /* the module, its amount and S1..S4; a processor (FLT on) follows a SAW in slot 0 */
        {"SAW", {ALM_SAW, 127, 0, 0, 0, 0}}, {"S5", {ALM_SAWS, 127, 5, 64, 64, 0}}, {"S7", {ALM_SAWS, 127, 7, 64, 64, 0}},
        {"TAB", {ALM_TABLE, 127, 60, 0, 0, 0}}, {"TU2", {ALM_TABLE, 127, 60, 0, 0, 0}}, {"TU3", {ALM_TABLE, 127, 60, 0, 0, 0}}, {"TU5", {ALM_TABLE, 127, 60, 0, 0, 0}},   /* (TU2 TU3 TU5: UNISON 2, 3, 5 voices, DETUNE 6: 2026-12-15) */
        {"FM", {ALM_FM, 127, 40, 2, 0, 0}}, {"PUL", {ALM_PULSE, 127, 64, 0, 0, 0}}, {"SYN", {ALM_SYNC, 127, 60, 0, 0, 0}},
        {"MUL", {ALM_MULTI, 127, 64, 6, 0, 0}}, {"VPS", {ALM_VPS, 127, 50, 70, 0, 0}}, {"ENS", {ALM_ENS, 127, 90, 50, 0, 0}},
        {"FLT", {ALM_FILTER, 80, 60, 64, 0, 0}}, {"FLD", {ALM_FOLD, 60, 0, 0, 0, 0}}, {"LAD", {ALM_LADDER, 80, 60, 64, 0, 0}},
        {"TUB", {ALM_TUBE, 60, 60, 0, 0, 0}}, {"FOR", {ALM_FORMANT, 60, 60, 64, 0, 0}},
        {"PHA", {ALM_PHASER, 60, 40, 70, 0, 0}}};
    static char nmb[24][5];
    static const char *const RN[9] = {"LX", "LA", "LC", "MX", "MA", "MC", "HX", "HA", "HC"};
    static const int8_t Z[6] = {0, 0, 0, 0, 0, 0}, SAW[6] = {ALM_SAW, 127, 0, 0, 0, 0};
    track_t *t = &trk[0];
    uint32_t i, s, m = 0, w, mx, sum, cs;
    syn_bench_hold = 1;
    synth_sound(0u, SYN_ALLOY, 0u);
#if CHRYS_DEVBENCH == 3
    static const char *const DN[4] = {"PC0", "CAP0", "DYN0", "PC1"};   /* the load and the cost caps, before the rows and after: what held voices back */
    uint32_t dv[4];
    dv[0] = syn_dbg_pc * 10u;
    dv[1] = ucap() * 10u;
    dv[2] = (cap_dyn == ~0u ? 0u : cap_dyn) * 10u;
#endif
#if CHRYS_DEVBENCH == 3
    for (i = 0; i < sizeof RW / sizeof RW[0] && m < max; i++) {
        for (s = 0; s < 8u; s++) {
            syn_ba_slot(t, s, Z);
            fmx_set(t->p, FX_ALUN + s, 0);
            fmx_set(t->p, FX_ALUS + s, 6);
        }
        fmx_set(t->p, FX_ALV, 4);
        syn_ba_slot(t, 0, i < 13u ? RW[i].v : SAW);
        if (i >= 13u)
            syn_ba_slot(t, 1, RW[i].v);
        if (RW[i].nm[0] == 'T' && RW[i].nm[1] == 'U')
            fmx_set(t->p, FX_ALUN, RW[i].nm[2] == '2' ? 1 : RW[i].nm[2] == '3' ? 2 : 3);
        tenths[m] = syn_bench_chord(t);
        if (syn_bench_nv)                                    /* (a voice's share: the cost cap holds some of the four back; the count follows the name) */
            tenths[m] /= syn_bench_nv;
        for (s = 0; RW[i].nm[s]; s++)
            nmb[i][s] = RW[i].nm[s];
        nmb[i][s] = (char)('0' + syn_bench_nv);
        name[m++] = nmb[i];
    }
#endif
#if CHRYS_DEVBENCH == 4
    for (w = 0; w < 3u; w++) {                               /* WEIGHT: 1 LITE, 0 MID, 2 HEAVY */
        const uint32_t wt = w == 0 ? 1u : w == 1 ? 0u : 2u;
        mx = sum = cs = 0;
        for (i = 0; i < 10u; i++) {
            uint32_t d;
            for (s = 0; s < 8u; s++)
                syn_ba_slot(t, s, Z);
            fmx_set(t->p, FX_ALWT, (int32_t)wt);
            fmx_set(t->p, FX_ALY, (int32_t)(i & 7u));
            fmx_set(t->p, FX_ALV, wt == 1u ? 3 : wt == 2u ? 1 : 2);
            t->p[P_ALSD] = (int16_t)(100u + i * 37u);
            t->p[P_ALSZ] = (int16_t)(3u + i % 6u);
            ENGINES[eng_idx(t->eng_req)]->onput(t, P_ALSD);
            d = syn_bench_chord(t);
            mx = d > mx ? d : mx;
            sum += d;
            cs += alloy_vcost(t->p) * alloy_voices(t->p);
        }
        tenths[m] = mx;
        tenths[m + 1u] = sum / 10u;
        tenths[m + 2u] = cs;
        for (i = 0; i < 3u; i++, m++)
            name[m] = RN[3u * w + i];
    }
#endif
#if CHRYS_DEVBENCH == 3
    dv[3] = syn_dbg_pc * 10u;
    for (i = 0; i < 4u; i++, m++) {
        name[m] = DN[i];
        tenths[m] = dv[i];
    }
#endif
    syn_bench_hold = 0;
    return m;
}
