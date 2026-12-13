/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The device's cost table (CPU-AUDIT.md Phase 0, item 3; only in tools/bench/devbench.sh's build: CHRYS_DEVBENCH,
 * included at synth.c's end). At power-on, the audio held silent (syn_bench_hold), timed by plat_ticks24 (24 a us)
 * in tenths of % of one core at 44.1 kHz; play.c shows it until a key (bn_draw). Brought back from 65b28df's
 * synth_bench, for the current lay_block:
 *   NONE   lay_block with no layer on (the last part)
 *   each layer alone at full on the last part (S5): a loud saw-ish tone in, 48 blocks to settle (its glide), then the
 *          least of 6 runs of 8 blocks
 *   ALL    every layer at half, the same way;  COLD  ALL's block with the cache emptied first (64 KB of code read)
 *   PLATE  the plate, a chunk of silence (its cost the same)
 *   each engine (S4), not DRUM: its first preset on part 0, C3 G3 C4 E4 held, 32 blocks to settle, the least of 6
 *          runs of 8 (part_block: the voices alone)
 * The interrupts are not held off: the least of 6 leaves most of them out. */
static volatile uint8_t syn_bench_hold;
static const char *const SYN_BN[SYN_NLAYERS] = {
    "WOW", "SAT", "WEAR", "DUST", "CRSH", "LPF", "CHO", "PAN", "DRV", "ECHO", "RES", "SHIM", "GRN", "FRZ", "RING",
    "PHS", "FOLD", "PAT", "", "DOWN", "AMP", "RAD", "PHON", "FORM", "SPUT", "GLT", "TSTP", "WARP", "COL", "SUB",
    "OCT", ""};
static uint32_t syn_bench_tenths(uint32_t ticks, uint32_t frames)   /* ticks over frames' time, in 1/10 % */
{
    return (uint32_t)((float)ticks * 1000.0f / ((float)frames * (24.0e6f / 44100.0f)) + 0.5f);
}
static uint32_t syn_bench_run(uint32_t k, const float *amt, uint32_t mode_pat)   /* a block's least, ticks */
{
    static int32_t in[CTL], ol[CTL], orr[CTL];
    uint32_t i, j, r, acc = 0, best = ~0u;
    memset(&ly[k], 0, sizeof ly[k]);                         /* (off: lay_block switches it on clean) */
    for (i = 0; i < SYN_NLAYERS; i++) {
        ly_tgt[k][i] = amt[i];
        ly_floor[k][i] = 0.0f;
    }
    ly_gen[k]++;
    ly_mode[k][SYN_LM_PAT] = (uint8_t)mode_pat;
    for (r = 0; r < 48u + 6u * 8u; r++) {
        uint32_t t0;
        for (j = 0; j < CTL; j++)                            /* (a loud saw-ish tone: never asleep) */
            in[j] = (int32_t)(((r * CTL + j) * 97u) & 0x3FFFu) - 8192;
        if (r >= 48u && (r - 48u) % 8u == 0u)
            acc = 0;
        YH_FAR(ly_pat_plan)(NTRK, 0);                                /* (its pattern buffer, as a chunk's start) */
        t0 = plat_ticks24();
        YH_FAR(lay_block)(k, in, ol, orr, 0u, ly_bar);
        if (r >= 48u) {
            acc += plat_ticks24() - t0;
            if ((r - 48u) % 8u == 7u && acc < best)
                best = acc;
        }
    }
    return best / 8u;
}
/* engine e's chord (S4) on part 0: its first preset, C3 G3 C4 E4 held, 32 blocks to settle, the least of 6 runs
 * of 8 (part_block: the voices alone), in tenths of % */
static uint32_t syn_bench_nv;
static uint32_t syn_bench_chord(track_t *t);
static uint32_t syn_bench_engine(uint32_t e)
{
    track_t *t = &trk[0];
    synth_sound(0u, e, 0u);
    return syn_bench_chord(t);
}
static uint32_t syn_bench_chord(track_t *t)                    /* the part's chord as it is set up: the engine's body below */
{
    static int32_t pb[CTL];
    static const uint8_t NT[4] = {48, 55, 60, 64};
    uint32_t best = ~0u, acc = 0, t0, r, q;
    trk_all_off(t);
    for (r = 0; r < 96u; r++) {                              /* (the engine switched, the old one faded) */
        memset(pb, 0, sizeof pb);
        YH_FAR(part_block)(t, pb);
    }
    for (q = 0; q < 4u; q++)
        trk_note_on(t, NT[q], 100u);
    for (r = 0; r < 32u + 48u; r++) {
        memset(pb, 0, sizeof pb);
        if (r >= 32u && (r - 32u) % 8u == 0u)
            acc = 0;
        t0 = plat_ticks24();
        YH_FAR(part_block)(t, pb);
        if (r >= 32u) {
            acc += plat_ticks24() - t0;
            if ((r - 32u) % 8u == 7u && acc < best)
                best = acc;
        }
    }
    syn_bench_nv = 0;                                        /* (the voices that were sounding: the cost cap sheds some) */
    for (q = 0; q < NVOICE; q++)
        syn_bench_nv += t->v[q].active && t->v[q].stage != 4u;
    trk_all_off(t);
    for (r = 0; r < 160u; r++) {                             /* (let go; all of it ~2 s at most: the watchdog, 8 s,
                                                              * is fed by the main loop) */
        memset(pb, 0, sizeof pb);
        YH_FAR(part_block)(t, pb);
    }
    return syn_bench_tenths(best / 8u, CTL);
}
#if CHRYS_DEVBENCH >= 3
#include "bench_alloy.c"                                     /* (devbench.sh --alloy: ALLOY's modules and rolled patches) */
#endif
#if CHRYS_DEVBENCH == 2
#include "bench_fm6.c"                                       /* (devbench.sh --fm6: where FM6's cycles go) */
#endif
uint32_t synth_devbench(const char **name, uint32_t *tenths, uint32_t max)
{
#if CHRYS_DEVBENCH >= 3
    return synth_devbench_alloy(name, tenths, max);
#endif
#if CHRYS_DEVBENCH == 2
    return synth_devbench_fm6(name, tenths, max);
#endif
    const uint32_t k = NTRK - 1u;
    float amt[SYN_NLAYERS], keep_t[SYN_NLAYERS], keep_f[SYN_NLAYERS];
    uint8_t keep_m = ly_mode[k][SYN_LM_PAT];
    uint32_t i, m = 0;
    for (i = 0; i < SYN_NLAYERS; i++) {
        keep_t[i] = ly_tgt[k][i];
        keep_f[i] = ly_floor[k][i];
        amt[i] = 0.0f;
    }
    syn_bench_hold = 1;                                      /* (the render, an interrupt here: silent from now) */
    if (m < max) {
        name[m] = "NONE";
        tenths[m++] = syn_bench_tenths(syn_bench_run(k, amt, 0u), CTL);
    }
    for (i = 0; i < SYN_NLAYERS && m < max; i++) {           /* each layer alone (S5) */
        if (!SYN_BN[i][0])
            continue;
        amt[i] = 1.0f;
        name[m] = SYN_BN[i];
        tenths[m++] = syn_bench_tenths(syn_bench_run(k, amt, i == SYN_LY_PATTERN ? 1u : 0u), CTL);
        amt[i] = 0.0f;
    }
    for (i = 0; i < SYN_NLAYERS; i++)
        amt[i] = SYN_BN[i][0] ? 0.5f : 0.0f;
    if (m < max) {
        name[m] = "ALL";
        tenths[m++] = syn_bench_tenths(syn_bench_run(k, amt, 1u), CTL);
    }
    {                                                        /* COLD: ALL's block after the cache is emptied, 8 times
                                                              * (ALL near COLD: the effects' code no longer fits the
                                                              * 32 KB flash cache; 65b28df's MISS was 0.3) */
        static int32_t in[CTL], ol[CTL], orr[CTL];
        static volatile uint32_t sink;
        const uint8_t *const ev = (const uint8_t *)(((uintptr_t)synth_devbench + 32u * 1024u) & ~(uintptr_t)31u);
        uint32_t j, a = 0, cold = 0, t0;
        for (j = 0; j < CTL; j++)
            in[j] = (int32_t)((j * 97u) & 0x3FFFu) - 8192;
        for (i = 0; i < 8u; i++) {
            for (j = 0; j < 64u * 1024u; j += 32u)              /* (64 KB of the code read: the cache refilled) */
                a += ev[j];
            sink = a;
            YH_FAR(ly_pat_plan)(NTRK, 0);
            t0 = plat_ticks24();
            YH_FAR(lay_block)(k, in, ol, orr, 0u, ly_bar);
            cold += plat_ticks24() - t0;
        }
        if (m < max) {
            name[m] = "COLD";
            tenths[m++] = syn_bench_tenths(cold / 8u, CTL);
        }
    }
    memset(&ly[k], 0, sizeof ly[k]);                         /* (the part's own layers again, from clean) */
    for (i = 0; i < SYN_NLAYERS; i++) {
        ly_tgt[k][i] = keep_t[i];
        ly_floor[k][i] = keep_f[i];
    }
    ly_mode[k][SYN_LM_PAT] = keep_m;
    ly_gen[k]++;
    {                                                        /* the plate: a chunk of silence */
        static float z[SYN_MAXN], a[SYN_MAXN], b[SYN_MAXN];
        uint32_t best = ~0u, t0, d;
        for (i = 0; i < 6u; i++) {
            t0 = plat_ticks24();
            YH_FAR(mi_reverb_process)(z, z, a, b, SYN_MAXN);
            d = plat_ticks24() - t0;
            best = d < best ? d : best;
        }
        if (m < max) {
            name[m] = "PLATE";
            tenths[m++] = syn_bench_tenths(best, SYN_MAXN);
        }
    }
    {                                                        /* each engine (S4), not DRUM */
        static char en[SYN_NENGINES][5];
        uint32_t e, q;
        for (e = 0; e < SYN_NENGINES && m < max; e++) {
            if (e == SYN_DRUM)
                continue;
            tenths[m] = syn_bench_engine(e);
            for (q = 0; q < 4u && synth_engine_name(e)[q]; q++)
                en[e][q] = synth_engine_name(e)[q];
            en[e][q] = 0;
            name[m++] = en[e];
        }
    }
    syn_bench_hold = 0;
    return m;
}
