/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 CHRYSALITH */
/* ALLOY (2026-12-09, stage 1: the chain skeleton), engine 13 (the slot SLICE left): a voice that is a short chain, our own, written from published maths
 * (SUPER's two-sample PolyBLEP and 2x half-band; a 12 dB TPT state-variable filter after Zavalishin). docs/ENGINE-PROPOSAL-MEGA.md has the plan.
 *   sources  SAWS: 1 to 5 detuned saws; BASIC: one oscillator an octave down (saw, square, triangle, sine); both are rendered at 88.2 kHz and halved.
 *   stages   two slots, each OFF, FILTER, DRIVE or FOLD, run in slot order: the ORDER is which module sits in which slot.
 *            Every stage is a function of one amount; the filter's resonance is fixed (stage 2 lays the controls out properly).
 * Voice state (all of the voice_t): ph[0..2], s[0], s[1] the five saws' phases, s[2] BASIC's, s[3], s[4] slot 1's filter (floats), s[5], s[6] slot 2's.
 * Stage 1 limits: no run-time labels (the enum names are fixed), five saws not seven (the state), no packed settings, no unit cost yet. */
#include "fastmath.h"
#include "alloy_data.h"                                /* ALLOY_PT, ALLOY_TRIM (tools/alloy_presets.py) */
_Static_assert(sizeof ALLOY_PT == ALLOY_NP + 1u, "a type a preset");
#define AL_CH 64u
#define AL_TAPS 31u
static const float AL_HB[8] = {0.313737466f, -0.0930905437f, 0.0439889791f, -0.0215919023f, 0.00980408201f, -0.00377247227f, 0.00106450368f, -0.000125861305f};
static const float AL_OFF[5] = {0.0f, -0.0195f, 0.0199f, -0.0629f, 0.0622f};   /* (Szabo's inner offsets, centre first: SAWS n uses the first n) */
static uint32_t al_rng = 0x2545F491u;
static inline uint32_t al_rand(void)
{
    al_rng = al_rng * 1664525u + 1013904223u;
    return al_rng;
}
static inline float al_f(int32_t bits)
{
    union { int32_t i; float f; } u = {bits};
    return u.f;
}
static inline int32_t al_bits(float f)
{
    union { int32_t i; float f; } u;
    u.f = f;
    return u.i;
}
/* the saw's step residual at phase u (0..1), step d: the unit step smoothed by a cubic B-spline two samples wide (as SUPER's) */
static inline float al_blep(float u, float d)
{
    if (u < d + d) {
        float r = u / d;
        return r < 1.0f ? -1.0f + r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f))
                        : -(2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
    }
    if (u > 1.0f - d - d) {
        float r = (1.0f - u) / d;
        return r < 1.0f ? 1.0f - r * (1.3333334f + r * r * (-0.6666667f + r * 0.25f))
                        : (2.0f - r) * (2.0f - r) * (2.0f - r) * (2.0f - r) * 0.083333336f;
    }
    return 0.0f;
}
static inline float al_saw(float u, float d) { return u + u - 1.0f - al_blep(u, d); }

/* the fold's shape: z -> w(s) with s a triangle wave of z (period 4, slope 1 round 0) and w(s) = s (1.5 - 0.5 s^2); and its antiderivative (periodic: w has no mean) */
static inline float al_fold_s(float z, int32_t *second)
{
    float u = z * 0.25f + 0.25f;
    u -= (float)(int32_t)(u + 64.0f) - 64.0f;                         /* the fraction, 0 .. 1 */
    *second = u >= 0.5f;
    return u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u;
}
static inline float al_fold_f(float z)
{
    int32_t sec;
    float s = al_fold_s(z, &sec);
    return s * (1.5f - 0.5f * s * s);
}
static inline float al_fold_F(float z)
{
    int32_t sec;
    float s = al_fold_s(z, &sec), s2 = s * s, P = s2 * (0.75f - 0.125f * s2);
    return sec ? 1.25f - P : P;
}

static void al_note_on(track_t *t, voice_t *v)
{
    uint32_t i;
    (void)t;
    if (!v->env && !v->env_out) {
        for (i = 0; i < 3u; i++)
            v->ph[i] = al_rand();
        for (i = 0; i < 3u; i++)
            v->s[i] = (int32_t)al_rand();
        for (i = 3; i < 8u; i++)
            v->s[i] = 0;
    }
}

enum { AM_OFF, AM_FILTER, AM_DRIVE, AM_FOLD };

static void al_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const uint32_t ns = (uint32_t)p[P_E0], wave = (uint32_t)p[P_E3], mod[2] = {(uint32_t)p[P_E4], (uint32_t)p[P_E5]}, amt[2] = {(uint32_t)p[P_E6], (uint32_t)p[P_E7]};
    const float x = (float)p[P_E1] * (1.0f / 127.0f), lvl = (float)p[P_E2] * (1.0f / 127.0f);
    const float incf = (float)m->inc, norm = 12000.0f / fm_sqrtf((float)ns + lvl * lvl);
    uint32_t ph[6], inc[6], i, j, k, c0, sl;
    float dt[6], gn[6], fg[2] = {0, 0}, fk[2], fs[2][2], dg[2], fc = 2.0f / (24000.0f * 24000.0f);
    float yb[2u * AL_CH + AL_TAPS - 1u];
    for (k = 0; k < 3u; k++)
        ph[k] = v->ph[k];
    ph[3] = (uint32_t)v->s[0];
    ph[4] = (uint32_t)v->s[1];
    ph[5] = (uint32_t)v->s[2];                                        /* BASIC's */
    for (k = 0; k < 5u; k++) {
        float f = incf * (1.0f + AL_OFF[k] * x * 0.85f);
        inc[k] = (uint32_t)(f * 0.5f);
        dt[k] = f * 0.5f * 2.3283064e-10f;
        gn[k] = k < ns ? 1.0f : 0.0f;
    }
    inc[5] = (uint32_t)(incf * 0.25f);                                /* an octave down, at twice the rate */
    dt[5] = incf * 0.25f * 2.3283064e-10f;
    gn[5] = lvl;
    for (sl = 0; sl < 2u; sl++) {
        fs[sl][0] = al_f(v->s[3u + 2u * sl]);
        fs[sl][1] = al_f(v->s[4u + 2u * sl]);
        fk[sl] = 0.36f;                                               /* the damping: a clear peak, not singing */
        dg[sl] = 1.0f + (float)amt[sl] * (1.0f / 16.0f);
        if (mod[sl] == AM_FILTER)
            fg[sl] = (float)fmod_g((int32_t)(amt[sl] << 8) + m->cutoff + (v->pitch16 - 60 * 16) * 9) * (1.0f / 4096.0f);
    }
    for (c0 = 0; c0 < n; c0 += AL_CH) {
        const uint32_t m2 = n - c0 < AL_CH ? n - c0 : AL_CH, cnt = 2u * m2 + AL_TAPS - 1u;
        for (j = 0; j < cnt; j++)
            yb[j] = 0.0f;
        for (k = 0; k < 6u; k++) {
            uint32_t q = ph[k] - (AL_TAPS - 1u) * inc[k];
            const float d = dt[k], g = gn[k];
            if (g == 0.0f) {
                ph[k] += m2 * 2u * inc[k];
                continue;
            }
            for (j = 0; j < cnt; j++) {
                float u = (float)q * 2.3283064e-10f, s;
                if (k < 5u || wave == 0u) {
                    s = al_saw(u, d);
                } else if (wave == 1u) {                              /* square: a saw less the same saw half a cycle on */
                    float u2 = u + 0.5f;
                    if (u2 >= 1.0f)
                        u2 -= 1.0f;
                    s = al_saw(u, d) - al_saw(u2, d);
                } else if (wave == 2u) {                              /* triangle (not band-limited: its harmonics fall as 1 / n^2) */
                    s = u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u;
                } else {                                              /* sine: the parabola, corrected */
                    float z = u + u - 1.0f, a;                        /* -1 .. 1 */
                    a = 4.0f * z * (1.0f - (z < 0.0f ? -z : z));
                    s = 0.225f * (a * (a < 0.0f ? -a : a) - a) + a;
                    s = -s;                                           /* (the parabola of z runs from -pi to pi: negate for a rising start) */
                }
                yb[j] += s * g;
                q += inc[k];
            }
            ph[k] += m2 * 2u * inc[k];
        }
        for (i = 0; i < m2; i++) {
            const float *w = yb + 2u * i + (AL_TAPS - 1u) / 2u;
            float h = 0.499971497f * w[0];
            int32_t o;
            for (j = 1; j < 16u; j += 2u)
                h += AL_HB[j >> 1] * (w[j] + w[-(int32_t)j]);
            h *= norm;
            for (sl = 0; sl < 2u; sl++) {
                if (mod[sl] == AM_FILTER) {
                    float kk = fk[sl] + fc * fs[sl][0] * fs[sl][0], hpf, bp, lp;
                    hpf = (h - (kk + fg[sl]) * fs[sl][0] - fs[sl][1]) / (1.0f + fg[sl] * (fg[sl] + kk));
                    bp = fg[sl] * hpf + fs[sl][0];
                    lp = fg[sl] * bp + fs[sl][1];
                    fs[sl][0] = fg[sl] * hpf + bp;
                    fs[sl][1] = fg[sl] * bp + lp;
                    h = lp;
                } else if (mod[sl] == AM_DRIVE) {                     /* a soft clip faded in over the dry signal: amount 0 is a bypass (it was not: the clip bends
                                                                       * a signal at 12000 even at gain 1), amount 127 the full clip at 8.9 x */
                    float da = (float)amt[sl] * (1.0f / 127.0f), y = h * (1.0f + 7.9f * da);
                    y = y / (1.0f + (y < 0.0f ? -y : y) * (1.0f / 14000.0f));
                    h += da * (y - h);
                } else if (mod[sl] == AM_FOLD) {                      /* a triangle fold, its corners rounded; the part is 12000 = 1. First-order antiderivative
                                                                       * antialiasing: the average of the fold between the last sample and this one, so the
                                                                       * harmonics it makes beyond the half rate are not folded back (fs[sl][0] is the last z) */
                    float z = h * (dg[sl] * (1.0f / 12000.0f)), z1 = fs[sl][0], d = z - z1;
                    h = 12000.0f * (d > 1.0e-4f || d < -1.0e-4f ? (al_fold_F(z) - al_fold_F(z1)) / d : al_fold_f(0.5f * (z + z1)));
                    fs[sl][0] = z;
                }
            }
            o = (int32_t)h;
            if (o > 16000 || o < -16000)
                o = soft_knee(o, 16000);
            out[c0 + i] += mulq15(mulq15(o << 1, amp_at(m, c0 + i)), VOICE_FS) << 1;
        }
    }
    for (k = 0; k < 3u; k++)
        v->ph[k] = ph[k];
    v->s[0] = (int32_t)ph[3];
    v->s[1] = (int32_t)ph[4];
    v->s[2] = (int32_t)ph[5];
    for (sl = 0; sl < 2u; sl++) {
        v->s[3u + 2u * sl] = al_bits(fs[sl][0]);
        v->s[4u + 2u * sl] = al_bits(fs[sl][1]);
    }
}

static const char *const N_ALLOY_WAVE[] = {"SAW", "SQUARE", "TRI", "SINE"};
static const char *const N_ALLOY_MOD[] = {"OFF", "FILTER", "DRIVE", "FOLD"};
static const sound_row_t ALLOY_ROWS[] = {
    {"SOURCE", {P_E0, P_E1, P_E2}, {0, 0, 0}},
    {"BASIC", {P_E3, 0xFF, 0xFF}, {0, 0, 0}},
    {"STAGE 1", {P_E4, P_E6, 0xFF}, {0, 0, 0}},
    {"STAGE 2", {P_E5, P_E7, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_ALLOY = {
    .rows = ALLOY_ROWS,
    .nrows = (uint8_t)(sizeof ALLOY_ROWS / sizeof ALLOY_ROWS[0]),
    .name = "ALLOY",
    .page_title = {"SOURCE", "STAGES"},
    .edit = {
        {"SAWS", F_INT, 0, 1, 5, 5, 0},
        {"SPREAD", F_PCT, 0, 0, 127, 64, 0},
        {"BASIC", F_PCT, 0, 0, 127, 0, 0},
        {"WAVE", F_ENUM, 0, 0, 3, 0, N_ALLOY_WAVE},
        {"STAGE 1", F_ENUM, 0, 0, 3, 0, N_ALLOY_MOD},
        {"STAGE 2", F_ENUM, 0, 0, 3, 0, N_ALLOY_MOD},
        {"AMT 1", F_PCT, 0, 0, 127, 64, 0},
        {"AMT 2", F_PCT, 0, 0, 127, 64, 0},
    },
    .pk = ALLOY_PK,
    .pool = PKP_RES,
    .npresets = ALLOY_NP,
    .ptype = ALLOY_PT,
    .trim = ALLOY_TRIM,
    .poly = 6,
    .note_on = al_note_on,
    .render = al_render,
    .knob = {P_E4, P_E6, P_E5, P_E7},
};
