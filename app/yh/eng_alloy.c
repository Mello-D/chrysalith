/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 CHRYSALITH */
/* ALLOY (2026-12-09, stage 1: the chain skeleton), engine 13 (the slot SLICE left): a voice that is a short chain, our own, written from published maths
 * (SUPER's two-sample PolyBLEP and 2x half-band; a 12 dB TPT state-variable filter after Zavalishin). docs/ENGINE-PROPOSAL-MEGA.md has the plan.
 *   sources  SAWS: 1 to 7 detuned saws; BASIC: one oscillator an octave down (saw, square, triangle, sine); both are rendered at 88.2 kHz and halved.
 *   stages   two slots, each OFF, FILTER, DRIVE or FOLD, run in slot order: the ORDER is which module sits in which slot.
 *            Every stage is a function of one amount; the filter's resonance is fixed (stage 2 lays the controls out properly).
 * Voice state: a 12-entry pool of its own (al_vs_t, below). Limits so far: no run-time labels (the enum names are fixed), no packed settings, no unit cost yet.
#include "fastmath.h" */
#include "alloy_data.h"
#include "alloy_table.h"                               /* AL_TAB[mip][frame][sample]: the wavetable (tools/alloy_tables.py) */                                /* ALLOY_PT, ALLOY_TRIM (tools/alloy_presets.py) */
_Static_assert(sizeof ALLOY_PT == ALLOY_NP + 1u, "a type a preset");
#define AL_CH 64u
#define AL_TAPS 31u
static const float AL_HB[8] = {0.313737466f, -0.0930905437f, 0.0439889791f, -0.0215919023f, 0.00980408201f, -0.00377247227f, 0.00106450368f, -0.000125861305f};
static const float AL_OFF[7] = {0.0f, -0.01952356f, 0.01991221f, -0.06288439f, 0.06216538f, -0.11002313f, 0.10745242f};   /* (Szabo's offsets, centre first: SAWS n uses the first n) */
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
/* a sine of u turns (any u): the parabola, corrected (as BASIC's SINE), about 0.1 % off */
static inline float al_sinu(float u)
{
    float z, a;
    u -= (float)(int32_t)u;
    z = u + u - 1.0f + (u < 0.0f ? 2.0f : 0.0f);
    a = 4.0f * z * (1.0f - (z < 0.0f ? -z : z));
    return -(0.225f * (a * (a < 0.0f ? -a : a) - a) + a);
}
static const float AL_RAT[16] = {0.5f, 0.75f, 1.0f, 1.414f, 1.5f, 2.0f, 2.76f, 3.0f, 3.5f, 4.0f, 5.0f, 5.4f, 6.0f, 7.0f, 8.0f, 11.0f};   /* FM's ratios of the modulator to the note (2.76, 5.4: a bell's) */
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

/* the voice's state lives in a pool of 12 entries for all parts (the owner arrays, v->s[0] = entry + 1). (Until 2026-12-09 these were HYBRID's pool entries; HYBRID is retired.) */
typedef struct {
    uint32_t tag;                                /* AL_TAG: an entry another part left is cleared (a part that changed engine under a sounding voice) */
    uint32_t ph[8];                              /* the seven saws' phases, BASIC's (7) */
    int32_t st[4][4];                            /* a stage slot's state (a filter: two floats' bits; a fold: the last z) */
    int32_t hp[2];                               /* the high-pass's two integrators (floats' bits) */
    int32_t wp;                                  /* the warp amount of the last block (a float's bits, 0..1): it follows WARP through a slew too */
    int32_t tp;                                  /* the table position of the last block (a float's bits; negative: none yet): POS ramps from it, no steps */
    uint32_t mph;                                /* FM: the modulator's phase (BASIC's own clock: a ratio that is not whole drifts against the carrier) */
    int32_t fbs;                                 /* FM: the modulator's last output (its feedback), a float's bits */
    uint32_t tick;                               /* the voice's blocks so far: DRIFT's clock (a note's own, not the part's) */
} al_vs_t;
#define AL_TAG 0xA110A110u
#define AL_POOL 12u                              /* voices sounding at once, all parts (voice.c FULL_VOICES 12) */
static al_vs_t al_pool[AL_POOL] __attribute__((section(".pool")));   /* (zeroed at boot) */
static uint8_t al_owner[AL_POOL] __attribute__((section(".pool")));  /* part + 1 (0 free) */
static uint8_t al_vslot[AL_POOL] __attribute__((section(".pool")));  /* its voice */
static al_vs_t *al_voice(const track_t *t, const voice_t *v)
{
    uint32_t k = (uint32_t)v->s[0];
    if (t < &trk[0] || t >= &trk[NPART] || !k || k > AL_POOL)
        return 0;
    k--;
    return al_owner[k] == (uint8_t)(t - trk + 1) && al_vslot[k] == (uint8_t)(v - t->v) && al_pool[k].tag == AL_TAG ? &al_pool[k] : 0;
}
static int al_busy(uint32_t k)                       /* its voice still sounds (and is still its) */
{
    const track_t *t;
    const voice_t *v;
    if (!al_owner[k])
        return 0;
    t = &trk[(al_owner[k] - 1u) % NPART];
    v = &t->v[al_vslot[k] % NVOICE];
    return v->active && (uint32_t)v->s[0] == k + 1u && t->engine == ENGI_ALLOY;
}
static al_vs_t *al_take(track_t *t, voice_t *v)      /* a free entry, else one by the voice's age (seldom) */
{
    uint32_t k;
    for (k = 0; k < AL_POOL && al_busy(k); k++)
        ;
    if (k == AL_POOL)
        k = (v->age * 7u) % AL_POOL;
    al_owner[k] = (uint8_t)(t - trk + 1);
    al_vslot[k] = (uint8_t)(v - t->v);
    v->s[0] = (int32_t)k + 1;
    memset(&al_pool[k], 0, sizeof al_pool[k]);
    al_pool[k].tag = AL_TAG;
    return &al_pool[k];
}

static void al_note_on(track_t *t, voice_t *v)
{
    al_vs_t *vs;
    uint32_t i;
    if (t < &trk[0] || t >= &trk[NPART])
        return;
    vs = al_voice(t, v);
    if (!vs) {                                   /* no entry (or another engine's): a new one, cleared */
        vs = al_take(t, v);
    } else if (v->env || v->env_out) {
        return;                                  /* a note taken again while it sounds: the phases run on */
    }
    for (i = 0; i < 8u; i++)
        vs->ph[i] = al_rand();
    for (i = 0; i < 4u; i++)
        vs->st[i][0] = vs->st[i][1] = vs->st[i][2] = vs->st[i][3] = 0;
    vs->hp[0] = vs->hp[1] = 0;
    vs->mph = al_rand();
    vs->fbs = 0;
    vs->tick = 0;
    vs->tp = al_bits(-1.0f);
    vs->wp = 0;
}

enum { AM_OFF, AM_FILTER, AM_DRIVE, AM_FOLD, AM_LADDER };

static void al_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const uint32_t ns = (uint32_t)clamp(fmx_get(p, FX_R1), 0, 7), wave = (uint32_t)fmx_get(p, FX_R2) & 7u,
                   mod[4] = {(uint32_t)p[P_E0], (uint32_t)p[P_E1], (uint32_t)p[P_E2], (uint32_t)p[P_E3]}, amt[4] = {(uint32_t)p[P_E4], (uint32_t)p[P_E5], (uint32_t)p[P_E6], (uint32_t)p[P_E7]};
    const float x = (float)fmx_get(p, FX_L1) * (1.0f / 127.0f), lvl = (float)fmx_get(p, FX_L2) * (1.0f / 127.0f);   /* SPREAD, BASIC: packed settings (fdesc) */
    const uint32_t hpm = (uint32_t)fmx_get(p, FX_LN);
    const float dr = (float)fmx_get(p, FX_MM) * (0.006f / (127.0f * 32768.0f));   /* DRIFT: each saw's pitch wanders slowly, up to about +-10 cents (as SUPER's) */
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, ic1, ic2;
    const float cen = -0.55366f * x + 0.99785f, sid = (-0.73764f * x * x + 1.2841f * x + 0.044372f) * ((float)fmx_get(p, FX_L3) * (1.0f / 64.0f));   /* SUPER's centre / side level curves (Szabo's analysis): the centre
                                                                       * falls and the sides rise as SPREAD opens, so the stack stays mostly in tune */
    const float incf = (float)m->inc, norm = 12000.0f / fm_sqrtf((ns ? cen * cen + (float)(ns - 1u) * sid * sid : 0.0f) + lvl * lvl + 1.0e-6f);   /* (SAWS 0: BASIC alone) */
    al_vs_t *vs = al_voice(t, v);
    uint32_t ph[8], inc[8], i, j, k, c0, sl;
    float dt[8], gn[8], fg[4] = {0, 0, 0, 0}, fk[4], fs[4][4], dg[4], kmul[4], fc = 2.0f / (24000.0f * 24000.0f);
    float yb[2u * AL_CH + AL_TAPS - 1u];
    const float rr = 1.0f - 1.15f * (float)fmx_get(p, FX_P_PMB) * (1.0f / 127.0f), fk0 = 2.0f * rr * (rr < 0.0f ? -rr : rr),   /* RES: the SVF's damping, 2 (no peak) to -0.045 (it sings) */
                kres = 3.9f * (float)fmx_get(p, FX_P_PMB) * (1.0f / 127.0f);   /* and the ladder's feedback, 0 to 3.9 (4 sings) */
    const int32_t kf = (fmx_get(p, FX_P_AF) * 9) >> 6;                /* KEY: the cutoff's follow, 64 = 9 (SUPER's), 127 = 18 */
    const int32_t oct = clamp(fmx_get(p, FX_A_PW), -2, 1);              /* BASIC's octave, -2 .. +1 (-1 as before) */
    const float octf = oct < 0 ? 1.0f / (float)(1 << -oct) : (float)(1 << oct), tpos = (float)clamp(fmx_get(p, FX_A_RING) * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * ((float)(AL_TNF - 1) / (127.0f * 256.0f));   /* (the modulation matrix's SHP destination moves the position: an LFO or an envelope sweeps the table) */
    const uint32_t mtri = (uint32_t)fmx_get(p, FX_P_PDF) & 1u;
    const float fmrat = AL_RAT[clamp(fmx_get(p, FX_P_PMF), 0, 15)], fbk = (float)clamp(fmx_get(p, FX_A_PWM), 0, 63) * (0.12f / 63.0f);
    const uint32_t wmode = (uint32_t)fmx_get(p, FX_P_PDF) & 3u;          /* BEND MIRROR SYNC WRAP */
    const float wtgt = (float)clamp(fmx_get(p, FX_P_PMF), 0, 127) * (1.0f / 127.0f);
    const float fhz = incf * octf * 1.0268e-5f * (1.0f + wtgt * (wmode == 0u ? 2.0f : wmode == 1u ? 1.0f : 7.0f));   /* (a warp reads the table faster: its harmonics land higher by the warp's steepest slope) */                         /* BASIC's frequency: the copy whose last harmonic stays under about 21 kHz (the half-band takes the rest) */
    const uint32_t mip = fhz < 875.0f ? 0u : fhz < 1750.0f ? 1u : 2u, tl = 256u >> mip;   /* 24, 12, 6 harmonics: with a cubic read, a table of L samples is clean to about L / 10 harmonics */
    const int16_t *tab = mip == 0u ? (const int16_t *)YH_TAB(AL_TAB0) : mip == 1u ? (const int16_t *)YH_TAB(AL_TAB1) : (const int16_t *)YH_TAB(AL_TAB2);   /* (the resource region: the build moves them there, app/res/mkres.py) */
    static const int16_t al_none[256];
    float wprev, wcur = 0.0f, tprev = 0.0f, dwf = 0.0f, dtf = 0.0f, fbq, ilim;
    uint32_t mph, minc;
    const int16_t *ta = al_none, *tb = al_none;
    float fp = 0.0f;
    if (!vs)
        return;                                                       /* (its entry was taken by another voice) */
    ic1 = al_f(vs->hp[0]);
    ic2 = al_f(vs->hp[1]);
    if (hpm) {                                                        /* the 12 dB high-pass at (HPF / 64) x the note's frequency (SUPER's, TPT after Zavalishin) */
        float fc0 = incf * 2.3283064e-10f * (float)hpm * (1.0f / 64.0f), w = fc0 * 3.14159265f, gg;
        if (w > 1.2f)
            w = 1.2f;
        gg = w * (1.0f + w * w * (0.33333334f + w * w * 0.13333334f));   /* tan(w) */
        a1 = 1.0f / (1.0f + gg * (gg + 1.41421356f));
        a2 = gg * a1;
        a3 = gg * a2;
    }
    tprev = al_f(vs->tp) < 0.0f ? tpos : al_f(vs->tp);
    wprev = al_f(vs->tp) < 0.0f ? wtgt : al_f(vs->wp);
    mph = vs->mph;
    fbq = al_f(vs->fbs);
    for (k = 0; k < 8u; k++)
        ph[k] = vs->ph[k];                                            /* [7] BASIC's */
    for (k = 0; k < 7u; k++) {
        float f = incf * (1.0f + AL_OFF[k] * x * 0.5f + (dr ? (float)drift_noise((uint32_t)(uint16_t)v->mrnd * 7919u + k * 1013u, vs->tick, 10u) * dr : 0.0f));
        inc[k] = (uint32_t)(f * 0.5f);
        dt[k] = f * 0.5f * 2.3283064e-10f;
        gn[k] = k >= ns ? 0.0f : k ? sid : cen;
    }
    inc[7] = (uint32_t)(incf * 0.5f * octf);                          /* BASIC, at twice the rate */
    dt[7] = incf * 0.5f * octf * 2.3283064e-10f;
    gn[7] = lvl;
    minc = (uint32_t)((float)inc[7] * fmrat);
    ilim = (14000.0f - incf * octf * 1.0268e-5f) / (incf * octf * 1.0268e-5f * fmrat + 1.0f) - 1.0f;   /* the sidebands stay under 14 kHz, so the sine approximation's third harmonic of them (x3) stays under the 44.1 kHz fold */
    ilim = ilim < 0.2f ? 0.2f : ilim > 10.0f ? 10.0f : ilim;
    for (sl = 0; sl < 4u; sl++) {
        fs[sl][0] = al_f(vs->st[sl][0]);
        fs[sl][1] = al_f(vs->st[sl][1]);
        fs[sl][2] = al_f(vs->st[sl][2]);
        fs[sl][3] = al_f(vs->st[sl][3]);
        fk[sl] = fk0;
        kmul[sl] = kres;
        dg[sl] = 1.0f + (float)amt[sl] * (1.0f / 16.0f);
        if (mod[sl] == AM_FILTER || mod[sl] == AM_LADDER)
            fg[sl] = (float)fmod_g((int32_t)(amt[sl] << 8) + m->cutoff + (v->pitch16 - 60 * 16) * kf) * (1.0f / 4096.0f);
    }
    for (c0 = 0; c0 < n; c0 += AL_CH) {
        const uint32_t m2 = n - c0 < AL_CH ? n - c0 : AL_CH, cnt = 2u * m2 + AL_TAPS - 1u;
        for (j = 0; j < cnt; j++)
            yb[j] = 0.0f;
        if ((wave == 4u || wave == 5u) && lvl > 0.0f) {                   /* the position follows POS with a slew, a step of it every 64 samples */
            float tc;
            dtf = (tpos - tprev) * 0.05f;
            dwf = (wtgt - wprev) * 0.05f;
            tc = tprev += dtf;
            wprev += dwf;
            wcur = wprev;                   /* (a slew of about 30 ms: the sweep made by 40 steps a second still clicked at each step when it only ramped over a block) */
            const uint32_t fa = (uint32_t)tc < AL_TNF - 1u ? (uint32_t)tc : AL_TNF - 2u;
            fp = tc - (float)fa;
            ta = tab ? tab + fa * tl : al_none;
            tb = tab ? tab + (fa + 1u) * tl : al_none;
        }
        for (k = 0; k < 8u; k++) {
            uint32_t q = ph[k] - (AL_TAPS - 1u) * inc[k];
            const float d = dt[k], g = gn[k];
            if (g == 0.0f) {
                ph[k] += m2 * 2u * inc[k];
                continue;
            }
            uint32_t mq = mph - (AL_TAPS - 1u) * minc;
            float fbs1 = fbq, fbcur = fbq;
            float wstep = 0.0f;                                   /* SYNC and MIRROR leave the phase at a different place of the table at the cycle's end than at its start: a step, once a cycle */
            if (k == 7u && wave == 4u && wcur > 0.001f && wmode != 0u) {
                float xe = wmode == 1u ? 1.0f - wcur : (1.0f + 7.0f * wcur) - (float)(int32_t)(1.0f + 7.0f * wcur);
                float x0 = xe * (float)tl, x1 = (float)(uint32_t)x0, e;
                uint32_t e0 = (uint32_t)x1 & (tl - 1u), e1 = (e0 + 1u) & (tl - 1u);
                e = x0 - x1;
                wstep = (((float)ta[0] * (1.0f - fp) + (float)tb[0] * fp)
                         - (((float)ta[e0] + e * (float)(ta[e1] - ta[e0])) * (1.0f - fp) + ((float)tb[e0] + e * (float)(tb[e1] - tb[e0])) * fp)) * ((wmode == 3u ? 1.0f - wcur : 1.0f) * (0.5f / 32768.0f));
            }
            for (j = 0; j < cnt; j++) {
                float u = (float)q * 2.3283064e-10f, s, s0u = u;
                const float tau1 = 1.0f - ((float)j - (float)(AL_TAPS - 1u)) * (1.0f / (float)(2u * m2)), wj = wcur - dwf * tau1, fpj = fp - dtf * tau1;   /* (the warp and the position run along a line through the block, not a step each: a swept WARP gritted at the block rate) */
                if (k < 7u || wave == 0u) {
                    s = al_saw(u, d);
                } else if (wave == 5u) {                              /* FM: a sine carrier phase-modulated by the modulator (sine or triangle, with feedback) */
                    float mu = (float)mq * 2.3283064e-10f + fbk * fbcur, md;
                    mu -= (float)(int32_t)mu;
                    mu += mu < 0.0f ? 1.0f : 0.0f;
                    md = mtri ? (mu < 0.5f ? 4.0f * mu - 1.0f : 3.0f - 4.0f * mu) : al_sinu(mu);
                    fbcur = md;
                    if (j + 1u == 2u * m2)
                        fbs1 = md;
                    {
                        float ix = (tprev - dtf * tau1) * (10.0f / (float)(AL_TNF - 1u));     /* INDEX (POS) 0..127 -> 0..10 rad, held under what the note's band allows */
                        ix = ix < 0.0f ? 0.0f : ix > ilim ? ilim : ix;
                        s = 0.5f * al_sinu(u + ix * 0.15915494f * md);
                    }
                    mq += minc;
                } else if (wave == 4u) {                              /* the table: the position's two frames, each read with a linear step between samples */
                    float wn = 1.0f, xx, fr, ya, yb2, c1, c2;     /* (Catmull-Rom between samples: a linear step put images 26 dB under the harmonics at 880 Hz) */
                    if (wj > 0.001f) {                                  /* the read phase bent before the table is read: a warp of BASIC's phase, not of the waves */
                        if (wmode == 0u) {                                /* BEND: the phase squeezed toward the start of the cycle (u -> u^3 blended in) */
                            u += wj * (u * u * u - u);
                        } else if (wmode == 1u) {                         /* MIRROR: blended toward the cycle read forwards then backwards */
                            float tri = u < 0.5f ? u + u : 2.0f - u - u;
                            u += wj * (tri - u);
                        } else {                                          /* SYNC: the table read faster, restarted every cycle (ratio 1 .. 8); WRAP: the same, faded in and out by the cycle */
                            float r = 1.0f + 7.0f * wj;
                            u *= r;
                            u -= (float)(int32_t)u;
                            if (wmode == 3u) {                            /* WRAP: the cycle's own window, flat at its ends, mixed in by the amount */
                                float wq = s0u * (1.0f - s0u);
                                wn = 1.0f - wj * (1.0f - 16.0f * wq * wq);
                            }
                        }
                    }
                    xx = u * (float)tl;
                    uint32_t i0 = (uint32_t)xx, im, i1, i2;
                    fr = xx - (float)i0;
                    i0 &= tl - 1u;
                    im = (i0 - 1u) & (tl - 1u);
                    i1 = (i0 + 1u) & (tl - 1u);
                    i2 = (i0 + 2u) & (tl - 1u);
                    c1 = 0.5f * (float)(ta[i1] - ta[im]);
                    c2 = 0.5f * (float)(ta[i2] - ta[i0]);
                    ya = (float)ta[i0] + fr * (c1 + fr * ((float)(ta[i1] - ta[i0]) * 3.0f - 2.0f * c1 - c2 + fr * (c1 + c2 - (float)(ta[i1] - ta[i0]) * 2.0f)));
                    c1 = 0.5f * (float)(tb[i1] - tb[im]);
                    c2 = 0.5f * (float)(tb[i2] - tb[i0]);
                    yb2 = (float)tb[i0] + fr * (c1 + fr * ((float)(tb[i1] - tb[i0]) * 3.0f - 2.0f * c1 - c2 + fr * (c1 + c2 - (float)(tb[i1] - tb[i0]) * 2.0f)));
                    s = (ya * (1.0f - fpj) + yb2 * fpj) * (wn * (1.0f / 32768.0f));
                    if (wstep != 0.0f)
                        s += wstep * al_blep(s0u, d);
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
            if (k == 7u && wave == 5u) {
                mph += m2 * 2u * minc;
                fbq = fbs1;
            }
        }
        for (i = 0; i < m2; i++) {
            const float *w = yb + 2u * i + (AL_TAPS - 1u) / 2u;
            float h = 0.499971497f * w[0];
            int32_t o;
            for (j = 1; j < 16u; j += 2u)
                h += AL_HB[j >> 1] * (w[j] + w[-(int32_t)j]);
            h *= norm;
            if (hpm) {
                float v3 = h - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = v1 + v1 - ic1;
                ic2 = v2 + v2 - ic2;
                h = h - 1.41421356f * v1 - v2;
            }
            for (sl = 0; sl < 4u; sl++) {
                if (mod[sl] == AM_FILTER) {
                    float kk = fk[sl] + fc * fs[sl][0] * fs[sl][0], hpf, bp, lp;
                    hpf = (h - (kk + fg[sl]) * fs[sl][0] - fs[sl][1]) / (1.0f + fg[sl] * (fg[sl] + kk));
                    bp = fg[sl] * hpf + fs[sl][0];
                    lp = fg[sl] * bp + fs[sl][1];
                    fs[sl][0] = fg[sl] * hpf + bp;
                    fs[sl][1] = fg[sl] * bp + lp;
                    h = lp;
                } else if (mod[sl] == AM_LADDER) {                    /* a 24 dB ladder (four TPT one-poles, the feedback solved without a delay; Zavalishin), the input softly limited */
                    const float G = fg[sl] / (1.0f + fg[sl]), a = 1.0f - G, G2 = G * G, G4 = G2 * G2;
                    float Sx = G2 * G * a * fs[sl][0] + G2 * a * fs[sl][1] + G * a * fs[sl][2] + a * fs[sl][3], u, y1, y2, y3, y4;
                    u = (h - kmul[sl] * Sx) / (1.0f + kmul[sl] * G4);
                    u = u > 60000.0f ? 60000.0f : u < -60000.0f ? -60000.0f : u;           /* a cubic limiter, flat to the 12000 of a full signal (a 1 / (1 + |u|) clip bent it: its harmonics were a floor under the cutoff) */
                    u -= u * u * u * (1.0f / (3.0f * 60000.0f * 60000.0f));
                    y1 = G * u + a * fs[sl][0];
                    y2 = G * y1 + a * fs[sl][1];
                    y3 = G * y2 + a * fs[sl][2];
                    y4 = G * y3 + a * fs[sl][3];
                    fs[sl][0] = 2.0f * y1 - fs[sl][0];
                    fs[sl][1] = 2.0f * y2 - fs[sl][1];
                    fs[sl][2] = 2.0f * y3 - fs[sl][2];
                    fs[sl][3] = 2.0f * y4 - fs[sl][3];
                    h = y4 * (1.0f + 0.5f * kmul[sl]);                   /* half of the loss the feedback makes below the cutoff (1 / (1 + k)) put back */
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
    for (k = 0; k < 8u; k++)
        vs->ph[k] = ph[k];
    vs->mph = mph;
    vs->fbs = al_bits(fbq);
    vs->tp = al_bits(tprev);
    vs->wp = al_bits(wprev);
    vs->tick++;
    vs->hp[0] = al_bits(ic1);
    vs->hp[1] = al_bits(ic2);
    for (sl = 0; sl < 4u; sl++) {
        vs->st[sl][0] = al_bits(fs[sl][0]);
        vs->st[sl][1] = al_bits(fs[sl][1]);
        vs->st[sl][2] = al_bits(fs[sl][2]);
        vs->st[sl][3] = al_bits(fs[sl][3]);
    }
}

static const char *const N_ALLOY_MOD[] = {"OFF", "FILTER", "DRIVE", "FOLD", "LADDER"};
/* a stage's amount is named for the module in its slot (the engine's desc hook, params.c track_desc_ix) */
static const param_desc_t AL_AMT[5] = {
    {"-", F_PCT, 0, 0, 127, 64, 0}, {"CUT", F_PCT, 0, 0, 127, 64, 0}, {"DRIVE", F_PCT, 0, 0, 127, 0, 0}, {"FOLD", F_PCT, 0, 0, 127, 36, 0}, {"CUT", F_PCT, 0, 0, 127, 64, 0},
};
static const param_desc_t *al_desc(const track_t *t, uint32_t k)
{
    if (k >= 4u) {
        uint32_t m = (uint32_t)t->p[P_E0 + k - 4u];
        return &AL_AMT[m < 5u ? m : 0u];
    }
    return 0;
}
/* the packed settings (core.h FX_*; the slots ANALOG, MINI and PROPHET use for theirs: one engine's are live in a track) and how ALLOY shows them (engine_t.fdesc) */
static const char *const N_ALLOY_WAVE[] = {"SAW", "SQUARE", "TRI", "SINE", "TABLE", "FM"};
static const char *const N_ALLOY_RATIO[] = {"0.5", "0.75", "1", "1.41", "1.5", "2", "2.76", "3", "3.5", "4", "5", "5.4", "6", "7", "8", "11"};
static const char *const N_ALLOY_MW[] = {"SINE", "TRI"};
static const char *const N_ALLOY_WARP[] = {"BEND", "MIRROR", "SYNC", "WRAP"};
static const param_desc_t AL_X[17] = {
    {"SAWS", F_INT, 0, 0, 7, 5, 0}, {"WAVE", F_ENUM, 0, 0, 5, 0, N_ALLOY_WAVE}, {"SPREAD", F_PCT, 0, 0, 127, 64, 0}, {"BASIC", F_PCT, 0, 0, 127, 0, 0},
    {"SIDES", F_PCT, 0, 0, 127, 64, 0}, {"HPF", F_PCT, 0, 0, 127, 0, 0}, {"DRIFT", F_PCT, 0, 0, 127, 0, 0},
    {"RES", F_PCT, 0, 0, 127, 64, 0}, {"KEY", F_PCT, 0, 0, 127, 64, 0},
    {"OCT", F_INT, 0, -2, 1, -1, 0}, {"POS", F_PCT, 0, 0, 127, 0, 0},
    {"WARP", F_ENUM, 0, 0, 3, 0, N_ALLOY_WARP}, {"AMT", F_PCT, 0, 0, 127, 0, 0},
    {"INDEX", F_PCT, 0, 0, 127, 0, 0}, {"MOD", F_ENUM, 0, 0, 1, 0, N_ALLOY_MW}, {"RATIO", F_ENUM, 0, 0, 15, 2, N_ALLOY_RATIO}, {"FEEDBACK", F_INT, 0, 0, 63, 0, 0},
};
static const param_desc_t *al_fdesc(const track_t *t, uint32_t k)
{
    const int isfm = fmx_get(t->p, FX_R2) == 5;                       /* WAVE = FM: the table's three settings are FM's */
    if (isfm && k == FX_A_RING)
        return &AL_X[13];
    if (isfm && k == FX_P_PDF)
        return &AL_X[14];
    if (isfm && k == FX_P_PMF)
        return &AL_X[15];
    if (k == FX_A_PWM)
        return &AL_X[16];
    return k == FX_R1 ? &AL_X[0] : k == FX_R2 ? &AL_X[1] : k == FX_L1 ? &AL_X[2] : k == FX_L2 ? &AL_X[3] : k == FX_L3 ? &AL_X[4] : k == FX_LN ? &AL_X[5] : k == FX_MM ? &AL_X[6] : k == FX_P_PMB ? &AL_X[7] : k == FX_P_AF ? &AL_X[8] : k == FX_A_PW ? &AL_X[9] : k == FX_A_RING ? &AL_X[10] : k == FX_P_PDF ? &AL_X[11] : k == FX_P_PMF ? &AL_X[12] : 0;
}
/* a preset's packed settings (alloy_data.h ALLOY_X); the slots start at 0 */
static uint32_t al_pset(int16_t *p, uint32_t pi)
{
    uint32_t i;
    for (i = P_LN0; i <= P_LN6; i++)
        p[i] = 0;
    fmx_set(p, FX_R1, 5);
    fmx_set(p, FX_L1, 64);
    fmx_set(p, FX_L3, 64);
    fmx_set(p, FX_P_PMB, 64);
    fmx_set(p, FX_P_AF, 64);
    fmx_set(p, FX_A_PW, -1);
    fmx_set(p, FX_P_PMF, 0);
    fmx_set(p, FX_A_PWM, 0);
    if (pi < ALLOY_NP) {
        const alloy_x_t *x = &ALLOY_X[pi];
        fmx_set(p, FX_R1, x->saws);
        fmx_set(p, FX_R2, x->wave);
        fmx_set(p, FX_L1, x->spread);
        fmx_set(p, FX_L2, x->basic);
        fmx_set(p, FX_L3, x->sides);
        fmx_set(p, FX_LN, x->hpf);
        fmx_set(p, FX_MM, x->drift);
        fmx_set(p, FX_P_PMB, x->res);
        fmx_set(p, FX_P_AF, x->key);
        fmx_set(p, FX_A_PW, x->oct);
        fmx_set(p, FX_A_RING, x->pos);
        fmx_set(p, FX_P_PDF, x->warp);
        fmx_set(p, FX_P_PMF, x->wamt);
        fmx_set(p, FX_A_PWM, x->fb);
    }
    return 0;
}

static const sound_row_t ALLOY_ROWS[] = {
    {"SAWS", {VF(FX_R1), VF(FX_L1), 0xFF}, {0, 0, 0}},
    {"SHAPE", {VF(FX_L3), VF(FX_LN), VF(FX_MM)}, {0, 0, 0}},
    {"FILTER", {VF(FX_P_PMB), VF(FX_P_AF), 0xFF}, {0, 0, 0}},
    {"BASIC", {VF(FX_L2), VF(FX_R2), VF(FX_A_PW)}, {0, 0, 0}},
    {"TABLE", {VF(FX_A_RING), VF(FX_P_PDF), VF(FX_P_PMF)}, {0, 0, 0}},
    {"FM", {VF(FX_A_PWM), 0xFF, 0xFF}, {0, 0, 0}},
    {"STAGE 1", {P_E0, P_E4, 0xFF}, {0, 0, 0}},
    {"STAGE 2", {P_E1, P_E5, 0xFF}, {0, 0, 0}},
    {"STAGE 3", {P_E2, P_E6, 0xFF}, {0, 0, 0}},
    {"STAGE 4", {P_E3, P_E7, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_ALLOY = {
    .rows = ALLOY_ROWS,
    .nrows = (uint8_t)(sizeof ALLOY_ROWS / sizeof ALLOY_ROWS[0]),
    .name = "ALLOY",
    .page_title = {"MODULES", "AMOUNTS"},
    .edit = {
        {"STAGE 1", F_ENUM, 0, 0, 4, 0, N_ALLOY_MOD},
        {"STAGE 2", F_ENUM, 0, 0, 4, 0, N_ALLOY_MOD},
        {"STAGE 3", F_ENUM, 0, 0, 4, 0, N_ALLOY_MOD},
        {"STAGE 4", F_ENUM, 0, 0, 4, 0, N_ALLOY_MOD},
        {"AMT 1", F_PCT, 0, 0, 127, 64, 0},
        {"AMT 2", F_PCT, 0, 0, 127, 64, 0},
        {"AMT 3", F_PCT, 0, 0, 127, 64, 0},
        {"AMT 4", F_PCT, 0, 0, 127, 64, 0},
    },
    .desc = al_desc,
    .fdesc = al_fdesc,
    .pset = al_pset,
    .pk = ALLOY_PK,
    .pool = PKP_RES,
    .npresets = ALLOY_NP,
    .ptype = ALLOY_PT,
    .trim = ALLOY_TRIM,
    .poly = 6,
    .note_on = al_note_on,
    .render = al_render,
    .knob = {P_E4, P_E5, P_E6, P_E7},
};
