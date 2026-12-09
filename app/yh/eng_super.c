/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 CHRYSALITH */
/* SUPER (2026-12-08, stage 1: the oscillator alone): a seven-saw voice for French house, electro and synthwave, our own,
 * written from published maths (a two-sample PolyBLEP, the step smoothed by a cubic B-spline; the relative detune offsets and the centre / side level curves of Adam Szabo's
 * analysis of the JP-8000 supersaw: numbers, not code; a 12 dB TPT high-pass after Zavalishin). docs/ENGINE-PROPOSAL-SUPERSAW.md
 * has the plan: the detune law, the mix, the high-pass and every range here are placeholders for the user's ear, stage by stage.
 *   EDIT 1  SPREAD  how far the six side saws sit from the centre (0 .. 127: 0 one saw's pitch, 127 about +-5 %)
 *           SIDES   the side saws' level against the centre (64 = the curve's own)
 *           HPF     the per-note high-pass on the stack, as a multiple of the note's frequency (0 off, 64 = 1 x)
 * Oscillator: the saws run at 88.2 kHz (a 15-tap half-band takes them down), in 64-sample chunks that replay their history from the phase: no state kept.
 * Voice state: ph[0..2] and s[0..3] the seven saws' phases (random at each fresh note), s[4], s[5] the high-pass's two integrators (floats).
 * No filter and no envelope of its own yet (stage 3): the part's ADSR is the amplitude. Mono; the width of the sketches is the part's chorus. */
#include "fastmath.h"
#include "super_data.h"                                /* SUPER_PT, SUPER_TRIM (tools/super_presets.py) */
_Static_assert(sizeof SUPER_PT == SUPER_NP + 1u, "a type a preset");
#define SP_N 7u
static uint32_t drift_clk[NTRK];                                      /* (voice.c's: the part's blocks, ticking for SUPER while its DRIFT is up) */
static int32_t drift_noise(uint32_t seed, uint32_t clk, uint32_t lg);   /* (mod.c: a smooth value noise, no state) */
#define SP_CH 64u
#define SP_TAPS 15u                                                  /* (2026-12-09: 15 taps, was 31, as ALLOY's: about 22 % less; a bare saw gains 2 to 3 dB of aliasing, the top is 0.8 dB down at 15 kHz) */
/* half-band 2 to 1: Kaiser (beta 7) window on a sinc, taps at offsets 1, 3, ... 15 (the centre is 0.499971497, the evens are zero) */
static const float SP_HB[4] = {0.297828278f, -0.056935395f, 0.00939858692f, -0.00026969468f};
static const float SP_OFF[SP_N] = {-0.11002313f, -0.06288439f, -0.01952356f, 0.0f, 0.01991221f, 0.06216538f, 0.10745242f};
static uint32_t sp_rng = 0x2545F491u;
static inline uint32_t sp_rand(void)
{
    sp_rng = sp_rng * 1664525u + 1013904223u;
    return sp_rng;
}
static inline float sp_f(int32_t bits)
{
    union { int32_t i; float f; } u = {bits};
    return u.f;
}
static inline int32_t sp_bits(float f)
{
    union { int32_t i; float f; } u;
    u.f = f;
    return u.i;
}

static void sp_note_on(track_t *t, voice_t *v)
{
    uint32_t i;
    (void)t;
    if (!v->env && !v->env_out) {
        for (i = 0; i < 3u; i++)
            v->ph[i] = sp_rand();
        for (i = 0; i < 4u; i++)
            v->s[i] = (int32_t)sp_rand();
        v->s[4] = v->s[5] = v->s[6] = v->s[7] = 0;
    }
}

static inline float sp_saw(float u, float d)                         /* a saw, the step smoothed by a cubic B-spline two samples wide (the 2x loop below has the same maths inline) */
{
    float b = 0.0f;
    if (u < d + d) {
        float r = u / d;
        b = r < 1.0f ? -1.0f + r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f)) : -(2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
    } else if (u > 1.0f - d - d) {
        float r = (1.0f - u) / d;
        b = r < 1.0f ? 1.0f - r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f)) : (2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
    }
    return u + u - 1.0f - b;
}
static void sp_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const float x = (float)p[P_E0] * (1.0f / 127.0f);
    const float cen = -0.55366f * x + 0.99785f;
    const float sid = (-0.73764f * x * x + 1.2841f * x + 0.044372f) * ((float)p[P_E1] * (1.0f / 64.0f));
    const float norm = 12000.0f / fm_sqrtf(cen * cen + 6.0f * sid * sid);   /* (equal power whatever the spread) */
    const float incf = (float)m->inc;
    float dt[SP_N], g8[SP_N], a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, ic1 = sp_f(v->s[4]), ic2 = sp_f(v->s[5]);
    uint32_t ph[SP_N], inc[SP_N], i, j, k, c0;
    float yb[2u * SP_CH + SP_TAPS - 1u], lo[SP_CH];
    const uint32_t hp = (uint32_t)p[P_E2], ti = (uint32_t)(t - trk) % NTRK;
    const float dr = (float)p[P_E3] * (0.006f / (127.0f * 32768.0f));   /* DRIFT: each saw's pitch wanders slowly, up to about +-10 cents: still in tune (a new point every 1.5 s) */
    const uint32_t form = (uint32_t)p[P_E6];                          /* 0 no filter of its own, 1 the filter, 2 the filter after a soft drive */
    float fg = 0.0f, fk = 0.0f, fc = 0.0f, f1 = sp_f(v->s[6]), f2 = sp_f(v->s[7]), dg = 1.0f;
    for (k = 0; k < 3u; k++)
        ph[k] = v->ph[k];
    for (k = 3; k < SP_N; k++)
        ph[k] = (uint32_t)v->s[k - 3u];
    for (k = 0; k < SP_N; k++) {
        float f = incf * (1.0f + SP_OFF[k] * x * 0.5f + (dr ? (float)drift_noise((uint32_t)(uint16_t)v->mrnd * 7919u + k * 1013u, drift_clk[ti], 10u) * dr : 0.0f));
        inc[k] = (uint32_t)(f * 0.5f);                                /* (the saws run at twice the rate: half the step) */
        dt[k] = f * 0.5f * 2.3283064e-10f;                            /* (1 / 2^32) */
        g8[k] = k == 3u ? cen : sid;
    }
    if (hp) {                                                         /* 12 dB high-pass at (hp / 64) x the note's frequency */
        float fc = incf * 2.3283064e-10f * (float)hp * (1.0f / 64.0f), w = fc * 3.14159265f, gg, kk = 1.41421356f;
        if (w > 1.2f)
            w = 1.2f;                                                 /* (a cutoff past the top of the range: held) */
        gg = w * (1.0f + w * w * (0.33333334f + w * w * 0.13333334f));   /* tan(w) */
        a1 = 1.0f / (1.0f + gg * (gg + kk));
        a2 = gg * a1;
        a3 = gg * a2;
    }
    if (form) {                                                       /* a 12 dB TPT state-variable low-pass (Zavalishin), the cutoff in the part's scale (dsp.c: SVF_G),
                                                                       * following the key at half (1/2 semitone per semitone) and the filter envelope (m->cutoff) */
        float u = (float)p[P_E5] * (1.0f / 127.0f), r = 1.0f - 1.15f * u;
        fg = (float)fmod_g((p[P_E4] << 8) + m->cutoff + (v->pitch16 - 60 * 16) * 9) * (1.0f / 4096.0f);
        fk = 2.0f * r * (r < 0.0f ? -r : r);                          /* the damping: 2 (no peak) to -0.045 (it grows: it sings) */
        fc = 2.0f / (24000.0f * 24000.0f);                            /* the damping grows with the band-pass's level: the singing settles (about 3600) */
        if (form == 2u)
            dg = 1.0f + (float)p[P_E7] * (1.0f / 16.0f);
    }
    for (c0 = 0; c0 < n; c0 += SP_CH) {                               /* 64 output samples at a time: the saws run at twice the rate */
        const uint32_t m2 = n - c0 < SP_CH ? n - c0 : SP_CH;           /* into yb (SP_TAPS - 1 samples of history first, replayed from */
        const uint32_t cnt = 2u * m2 + SP_TAPS - 1u;                   /* the phase: a saw is a pure function of it, so no state is kept) */
        for (j = 0; j < cnt; j++)
            yb[j] = 0.0f;
        for (j = 0; j < m2; j++)
            lo[j] = 0.0f;
        for (k = 0; k < SP_N; k++) {
            if (k != 3u) {                                            /* the six side saws at the note rate (the centre one keeps the doubled rate): half the work, the top end a little softer */
                uint32_t q1 = ph[k];
                const float d1 = dt[k] + dt[k], g1 = g8[k];
                for (j = 0; j < m2; j++) {
                    lo[j] += sp_saw((float)q1 * 2.3283064e-10f, d1) * g1;
                    q1 += inc[k] + inc[k];
                }
                ph[k] += m2 * 2u * inc[k];
                continue;
            }
            uint32_t q = ph[k] - (SP_TAPS - 1u) * inc[k];
            const float d = dt[k], g = g8[k];
            for (j = 0; j < cnt; j++) {
                float u = (float)q * 2.3283064e-10f, s = u + u - 1.0f, b = 0.0f;
                if (u < d + d) {                                      /* up to two samples after the wrap: the step's residual, */
                    float r = u / d;                                  /* the step smoothed by a cubic B-spline two samples wide (the */
                    b = r < 1.0f ? -1.0f + r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f))   /* saw falls by 2: twice the unit step's residual) */
                                 : -(2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
                } else if (u > 1.0f - d - d) {                        /* and two samples before it (the residual is odd) */
                    float r = (1.0f - u) / d;
                    b = r < 1.0f ? 1.0f - r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f))
                                 : (2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
                }
                yb[j] += (s - b) * g;
                q += inc[k];
            }
            ph[k] += m2 * 2u * inc[k];
        }
        for (i = 0; i < m2; i++) {                                    /* the 15-tap half-band: 2 to 1, the centre sample at 2i + 7 */
            const float *w = yb + 2u * i + (SP_TAPS - 1u) / 2u;
            float y = 0.49995645f * w[0] + lo[i], h;
            int32_t o;
            for (j = 1; j < 8u; j += 2u)
                y += SP_HB[j >> 1] * (w[j] + w[-(int32_t)j]);
            if (hp) {
                float v3 = y - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = v1 + v1 - ic1;
                ic2 = v2 + v2 - ic2;
                h = y - 1.41421356f * v1 - v2;
            } else {
                h = y;
            }
            if (form) {
                float x = h, kk = fk + fc * f1 * f1, hpf, bp, lp;
                if (form == 2u) {                                     /* DRIVE: a soft clip in front (x / (1 + |x| / 14000)) */
                    x *= dg;
                    x = x / (1.0f + (x < 0.0f ? -x : x) * (1.0f / 14000.0f));
                }
                hpf = (x - (kk + fg) * f1 - f2) / (1.0f + fg * (fg + kk));
                bp = fg * hpf + f1;
                lp = fg * bp + f2;
                f1 = fg * hpf + bp;
                f2 = fg * bp + lp;
                h = lp;
            }
            o = (int32_t)(h * norm);
            if (o > 16000 || o < -16000)
                o = soft_knee(o, 16000);
            out[c0 + i] += mulq15(mulq15(o << 1, amp_at(m, c0 + i)), VOICE_FS) << 1;
        }
    }
    for (k = 0; k < 3u; k++)
        v->ph[k] = ph[k];
    for (k = 3; k < SP_N; k++)
        v->s[k - 3u] = (int32_t)ph[k];
    v->s[4] = sp_bits(ic1);
    v->s[5] = sp_bits(ic2);
    v->s[6] = sp_bits(f1);
    v->s[7] = sp_bits(f2);
}

#if YEHNAH_PACK_SRC   /* the plain table: the source of the packed one (preset_pack.h: tools/super_presets.py; edit there) */
#endif

static const sound_row_t SUPER_ROWS[] = {
    {"SAWS", {P_E0, P_E1, P_E2}, {0, 0, 0}},
    {"DRIFT", {P_E3, 0xFF, 0xFF}, {0, 0, 0}},
    {"FILTER", {P_E4, P_E5, P_E6}, {0, 0, 0}},
    {"DRIVE", {P_E7, 0xFF, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_SUPER = {
    .rows = SUPER_ROWS,
    .nrows = (uint8_t)(sizeof SUPER_ROWS / sizeof SUPER_ROWS[0]),
    .name = "SUPER",
    .page_title = {"SAWS", "FILTER"},
    .edit = {
        {"SPREAD", F_PCT, 0, 0, 127, 64, 0},
        {"SIDES", F_PCT, 0, 0, 127, 64, 0},
        {"HPF", F_PCT, 0, 0, 127, 64, 0},
        {"DRIFT", F_PCT, 0, 0, 127, 0, 0},
        {"CUT", F_PCT, 0, 0, 127, 127, 0},
        {"RES", F_PCT, 0, 0, 127, 0, 0},
        {"FILTER", F_INT, 0, 0, 2, 0, 0},
        {"DRIVE", F_PCT, 0, 0, 127, 0, 0},
    },
    .pk = SUPER_PK,
    .pool = PKP_RES,
    .npresets = SUPER_NP,
    .ptype = SUPER_PT,
    .trim = SUPER_TRIM,
    .poly = 8,
    .note_on = sp_note_on,
    .render = sp_render,
    .knob = {P_E0, P_E1, P_E2, P_E3},
};
