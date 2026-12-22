/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 CHRYSALITH */
/* ALLOY (2026-12-09), engine 13 (the slot SLICE left): a voice that is a list of eight slots, each one module, our own, written from published maths
 * (SUPER's two-sample PolyBLEP and 2x half-band; a 12 dB TPT state-variable filter after Zavalishin). docs/ENGINE-PROPOSAL-MEGA.md has the plan.
 *   sources  SAWS: 1 to 7 detuned saws; BASIC: one oscillator an octave down (saw, square, triangle, sine); both are rendered at 88.2 kHz and halved.
 *   stages   two slots, each OFF, FILTER, DRIVE or FOLD, run in slot order: the ORDER is which module sits in which slot.
 *            Every stage is a function of one amount; the filter's resonance is fixed (stage 2 lays the controls out properly).
 * Voice state: a 12-entry pool of its own (al_vs_t, below). Limits so far: no run-time labels (the enum names are fixed), no packed settings, no unit cost yet.
#include "fastmath.h" */
#include "alloy_data.h"
#include "alloy_table2.h"                              /* AL_TAB9 ..: the region tables' places; AL_TAB8 (bank 1's 8 KB 512-sample copy) is no longer read (2026-12-18, the flash went to the chord work: bank 1 under 437 Hz reads its 24-harmonic table, SYNC TABLE a little duller there), so it is not in the image */
#include "alloy_table.h"                               /* AL_TAB[mip][frame][sample]: the wavetable (tools/alloy_tables.py) */                                /* ALLOY_PT, ALLOY_TRIM (tools/alloy_presets.py) */
_Static_assert(sizeof ALLOY_PT == ALLOY_NP + 1u, "a type a preset");
static int32_t drift_noise(uint32_t seed, uint32_t clk, uint32_t lg);   /* (mod.c: a smooth value noise, no state; was declared by the retired eng_super.c) */
#define AL_CH 64u
#define AL_MAXSAWS 7                   /* (2026-12-09 the user capped it at 5: seven cost 12 to 15 % of the processor a voice. 2026-12-12, the user: 7 as an option, the default stays 5 (SAWS' field default) so SUPER can be matched) */
#define AL_TAPS 15u                    /* (2026-12-09: 15 taps, was 31: about 22 % less for the saws; a bare saw gains 2 to 3 dB of aliasing, the top loses 0.8 dB at 15 kHz; the user listened to renders, tools/renders/taps) */
static const float AL_HB[4] = {0.297828278f, -0.056935395f, 0.00939858692f, -0.00026969468f};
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
/* 1 / x with no divide (the unit's divide is dear: CPU-LEDGER): the exponent trick (12 % off), three Newton steps (to the float's last digits) */
static inline float al_rcp(float x)
{
    const float a = x < 0.0f ? -x : x;
    float r = al_f(0x7EF311C7 - al_bits(a));
    r = r * (2.0f - a * r);
    r = r * (2.0f - a * r);
    r = r * (2.0f - a * r);
    return x < 0.0f ? -r : r;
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


/* the slots (docs/ENGINE-PROPOSAL-MEGA.md, "Free routing"): eight, each holding one module, run in list order on two buses (A, B) that are summed at the end. A source module renders
 * its own oversampled signal (88.2 kHz), halves it and adds it to its bus; a processor changes its bus. A slot's settings: the packed fields (core.h FX_ALB: MODULE, ROUTE, S1..S4;
 * the AMOUNT is the engine setting P_E0 + slot, so the matrix's E1..E8 and the knobs reach it). */
typedef struct { int32_t w[7]; } al_ss_t;       /* a slot's state: SAWS the seven phases; a basic source its phase, the modulator's phase, its last output (bits), the table position and warp of the last block (bits);
                                                 * FILTER / LADDER four floats' bits; FOLD the last z; HIPASS two integrators */
typedef struct {
    uint32_t tag;                                /* AL_TAG: an entry another part left is cleared (a part that changed engine under a sounding voice) */
    al_ss_t ss[8];
    uint32_t tick;                               /* the voice's blocks so far: DRIFT's clock (a note's own, not the part's) */
    uint8_t mod[8];                              /* the module each slot's state is for */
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

/* a slot's state for its module: a source's phases at random, a table's position "none yet", a processor's at zero (also when a module is changed under a sounding note) */
static void al_ss_init(al_vs_t *vs, uint32_t s, uint32_t mod, uint32_t sync)
{
    al_ss_t *ss = &vs->ss[s];
    uint32_t i;
    for (i = 0; i < 7u; i++)
        ss->w[i] = 0;
    vs->mod[s] = (uint8_t)mod;
    if (!AL_SRC(mod))
        return;
    ss->w[0] = (int32_t)al_rand();
    if (mod == ALM_NOISE)
        return;
    if (mod == ALM_SAWS || mod == ALM_ADD)
        for (i = 1; i < 7u; i++)
            ss->w[i] = (int32_t)al_rand();
    else {
        ss->w[1] = (int32_t)al_rand();           /* (a basic source's modulator phase) */
        if (mod == ALM_TABLE) {                  /* (UNISON's copies' phases) */
            ss->w[2] = (int32_t)al_rand();
            ss->w[5] = (int32_t)al_rand();
            ss->w[6] = (int32_t)al_rand();
        }
        ss->w[3] = al_bits(-1.0f);               /* the table position: none yet */
    }
    if (sync)                                    /* KEY SYNC: the phases start together at the note (a punchy start), not at random */
        for (i = 0; i < 2u + 5u * (mod == ALM_SAWS); i++)
            ss->w[i] = 0;
    if (sync && mod == ALM_TABLE)
        ss->w[2] = ss->w[5] = ss->w[6] = 0;
}

__attribute__((minsize)) static void al_note_on(track_t *t, voice_t *v)
{
    al_vs_t *vs;
    uint32_t i, s;
    if (t < &trk[0] || t >= &trk[NPART])
        return;
    vs = al_voice(t, v);
    if (!vs) {                                   /* no entry (or another engine's): a new one, cleared */
        vs = al_take(t, v);
    } else if (v->env || v->env_out) {
        return;                                  /* a note taken again while it sounds: the phases run on */
    }
    for (s = 0; s < 8u; s++)
        al_ss_init(vs, s, (uint32_t)fmx_get(t->p, AL_FLD(s, ALF_MOD)), (uint32_t)fmx_get(t->p, AL_TUN(s, ALT_SYNC)));
    vs->tick = 0;
}

/* the 31-tap half-band: yb (2 x m2 + 30 samples at 88.2 kHz) to m2 samples, times scale, added to dst */
static void al_dec(const float *yb, uint32_t m2, float *dst, float scale)
{
    uint32_t i, j;
    for (i = 0; i < m2; i++) {
        const float *w = yb + 2u * i + (AL_TAPS - 1u) / 2u;
        float h = 0.499956451f * w[0];
        for (j = 1; j < 8u; j += 2u)
            h += AL_HB[j >> 1] * (w[j] + w[-(int32_t)j]);
        dst[i] += h * scale;
    }
}

/* cnt samples of the saw from phase q (step inc, correction width d), each times g, added to yb: al_saw's samples exactly, the stretches away from the edge (where the correction is 0 and
 * the saw is u + u - 1) run with no tests (2026-12-22, the CPU: the margin 1e-5 of a turn covers the float's rounding; a stretch's length from a reciprocal of inc, no divide, one short) */
static void al_saw_run(uint32_t q, uint32_t inc, float d, float g, float *yb, uint32_t cnt)
{
    uint32_t j = 0;
    if (inc && d + d < 0.0625f) {
        const uint32_t qlo = (uint32_t)((d + d + 1e-5f) * 4294967296.0f), qhi = (uint32_t)((1.0f - d - d - 1e-5f) * 4294967296.0f);
        const float rinc = al_rcp((float)inc);
        while (j < cnt) {
            uint32_t n = 0;
            if (q >= qlo && q <= qhi) {
                n = (uint32_t)((float)(qhi - q) * rinc);
                n = n > 1u ? n - 1u : 0u;
                n = n < cnt - j ? n : cnt - j;
            }
            if (n >= 4u) {
                const uint32_t e = j + n;
                for (; j < e; j++, q += inc) {
                    const float u = (float)q * 2.3283064e-10f;
                    yb[j] += (u + u - 1.0f) * g;
                }
            } else {
                yb[j++] += al_saw((float)q * 2.3283064e-10f, d) * g;
                q += inc;
            }
        }
        return;
    }
    for (; j < cnt; j++, q += inc)
        yb[j] += al_saw((float)q * 2.3283064e-10f, d) * g;
}

/* SAWS: up to seven detuned saws (SUPER's oscillator) */
static void al_src_saws(al_ss_t *ss, const int16_t *sv, uint32_t s, const al_vs_t *vs, const voice_t *v, float incf, uint32_t m2, float *yb, float g, uint32_t wave, float *lo)
{
    const uint32_t ns = (uint32_t)clamp(sv[0], 0, AL_MAXSAWS), cnt = 2u * m2 + AL_TAPS - 1u;
    const float x = (float)clamp(sv[1], 0, 127) * (1.0f / 127.0f), sidm = (float)clamp(sv[2], 0, 127) * (1.0f / 64.0f);
    const float dr = (float)clamp(sv[3], 0, 127) * (0.006f / (127.0f * 32768.0f));   /* DRIFT: each saw's pitch wanders slowly, up to about +-10 cents (as SUPER's) */
    const float cen = -0.55366f * x + 0.99785f, sid = (-0.73764f * x * x + 1.2841f * x + 0.044372f) * sidm;   /* SUPER's centre / side level curves (Szabo's analysis) */
    uint32_t k, j;
    for (k = 0; k < ns; k++) {
        float f = incf * (1.0f + AL_OFF[k] * x * 0.5f + (dr != 0.0f ? (float)drift_noise((uint32_t)(uint16_t)v->mrnd * 7919u + k * 1013u + s * 77u, vs->tick, 10u) * dr : 0.0f));
        const uint32_t inc = (uint32_t)(f * 0.5f);
        const float d = f * 0.5f * 2.3283064e-10f, gg = g * (k ? sid : cen);
        uint32_t q = (uint32_t)ss->w[k] - (AL_TAPS - 1u) * inc;
        if (lo && k) {                                                  /* the side saws at the note rate: half the work, the top end a little softer (the centre keeps the doubled rate) */
            const uint32_t inc1 = inc + inc;
            const float d1 = d + d;
            uint32_t q1 = (uint32_t)ss->w[k];
            for (j = 0; j < m2; j++) {
                lo[j] += al_saw((float)q1 * 2.3283064e-10f, d1) * gg;
                q1 += inc1;
            }
            ss->w[k] = (int32_t)((uint32_t)ss->w[k] + m2 * 2u * inc);
            continue;
        }
        if (wave == 0u) {
            al_saw_run(q, inc, d, gg, yb, cnt);
        } else
        for (j = 0; j < cnt; j++) {
            const float u = (float)q * 2.3283064e-10f;                  /* (WAVE: a saw, a square (a saw less its half-cycle copy), a triangle, a sine: all at the saw's RMS) */
            float u2 = u + 0.5f;
            if (u2 >= 1.0f)
                u2 -= 1.0f;
            yb[j] += (wave == 0u ? al_saw(u, d) : wave == 1u ? (al_saw(u, d) - al_saw(u2, d)) * 0.57735f : wave == 2u ? (u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u) : al_sinu(u) * 0.81650f) * gg;
            q += inc;
        }
        ss->w[k] = (int32_t)((uint32_t)ss->w[k] + m2 * 2u * inc);
    }
}

/* TABLE's banks 2 to 5 (2026-12-15): ORGAN (128 samples, harmonics to 8, one copy), EPIANO and CLAV (128 samples of 12 harmonics under 1.6 kHz, 64 of 6 above), SWEEP (256 samples of 24 harmonics
 * under 875 Hz, from the resource region; 64 of 6 above, and when the region is missing) */
__attribute__((noinline)) static const int16_t *al_xtab(uint32_t bk, float fhz, uint32_t *tl)
{
    *tl = 128u;
    if (bk == 2u)
        return &AL_TAB9[0][0];
    if (bk == 3u || bk == 4u) {
        if (fhz >= 1600.0f) {
            *tl = 64u;
            return bk == 3u ? &AL_TAB11[0][0] : &AL_TAB13[0][0];
        }
        return bk == 3u ? &AL_TAB10[0][0] : &AL_TAB12[0][0];
    }
    if (fhz < 875.0f) {
        const int16_t *w = (const int16_t *)YH_TAB(AL_TAB15);
        if (w) {
            *tl = 256u;
            return w;
        }
    }
    *tl = 64u;
    return &AL_TAB14[0][0];
}

/* the basic sources: SAW, SQUARE, TRI, SINE, TABLE (a wavetable with a position and a warp), FM (a sine carrier, a modulator, feedback): one oscillator at twice the rate */
static void al_src_basic(al_ss_t *ss, uint32_t mod, const int16_t *sv, const vmod_t *m, float incf, uint32_t m2, float *yb, float g, const float *pm, float pmd, uint32_t bank)
{   /* (bank: bit 0 the table's bank, bits 1..2 its position curve) */
    const uint32_t cnt = 2u * m2 + AL_TAPS - 1u;
    const int32_t s1 = sv[0], s2 = sv[1], s3 = sv[2], s4 = sv[3];
    const int32_t oct = clamp(mod == ALM_TABLE || mod == ALM_FM || mod == ALM_SYNC ? s4 : s1, -2, 1);   /* the octave, -2 .. +1 */
    const float octf = oct < 0 ? 1.0f / (float)(1 << -oct) : (float)(1 << oct);
    const float pos = (float)clamp(mod == ALM_TABLE || mod == ALM_FM || mod == ALM_SYNC ? s1 : 0, 0, 127);   /* POS (TABLE), INDEX (FM), WIDTH (PULSE), RATIO (SYNC) */
    const float tx = (float)clamp((int32_t)pos * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * (1.0f / (127.0f * 256.0f));   /* (0..1; the slot's CURVE, 2026-12-15, shapes it: LIN EXP LOG S) */
    const uint32_t cvn = bank >> 3, bk = bank & 7u;
    const float tpos = (cvn == 1u ? tx * tx : cvn == 2u ? tx * (2.0f - tx) : cvn == 3u ? tx * tx * (3.0f - 2.0f * tx) : tx) * (float)(AL_TNF - 1);   /* (the matrix's SHP moves it: an LFO or an envelope sweeps the table) */
    const uint32_t wmode = (uint32_t)clamp(s2, 0, 7);                 /* TABLE: BEND MIRROR SYNC WRAP ASYM PWM FM RIPPLE */
    const float wtgt = (float)clamp(s3, 0, 127) * (1.0f / 127.0f);
    const float fmrat = AL_RAT[clamp(s2, 0, 15)], fbk = (float)clamp(s3, 0, 63) * (0.12f / 63.0f);   /* FM: RATIO, FEEDBACK */
    const float fhz = incf * octf * 1.0268e-5f * (1.0f + wtgt * (wmode == 0u ? 2.0f : wmode == 1u ? 1.0f : wmode == 4u || wmode == 5u ? 3.0f : wmode >= 6u ? 1.6f : 7.0f));   /* (a warp reads the table faster: its harmonics land higher by the warp's steepest slope) */
    const uint32_t mip = fhz < 875.0f ? 0u : fhz < 1750.0f ? 1u : 2u;
    const int16_t *lo2 = bk == 0u && fhz < 218.75f ? (const int16_t *)YH_TAB(AL_TAB7) : 0;   /* (2026-12-15: bank 0 under 219 Hz: 96 harmonics of 1024 samples) */
    const int16_t *lo = lo2 ? lo2 : bk >= 2u || fhz >= 437.5f ? 0 : bk == 0u ? (const int16_t *)YH_TAB(AL_TAB6) : 0;   /* (under 437 Hz: bank 0 48 harmonics of 512; bank 1 and the missing region: the 24) */
    uint32_t tl = lo2 ? 1024u : lo ? 512u : 256u >> mip;   /* 24, 12, 6 harmonics: with a cubic read, a table of L samples is clean to about L / 10 harmonics */
    const int16_t *tab = lo ? lo : bk >= 2u ? al_xtab(bk, fhz, &tl) : (bank & 1u) ? (mip == 0u ? (const int16_t *)YH_TAB(AL_TAB3) : mip == 1u ? (const int16_t *)YH_TAB(AL_TAB4) : (const int16_t *)YH_TAB(AL_TAB5)) :   /* (the BANK: 0 the key spectra, 1 VOCAL DIGITAL METAL SYNC) */
        mip == 0u ? (const int16_t *)YH_TAB(AL_TAB0) : mip == 1u ? (const int16_t *)YH_TAB(AL_TAB1) : (const int16_t *)YH_TAB(AL_TAB2);
    static const int16_t al_none[256];
    const int16_t *ta = al_none, *tb = al_none;
    const uint32_t inc = (uint32_t)(incf * 0.5f * octf), minc = (uint32_t)((float)inc * fmrat);
    const float d = incf * 0.5f * octf * 2.3283064e-10f;
    float ilim = (14000.0f - incf * octf * 1.0268e-5f) / (incf * octf * 1.0268e-5f * fmrat + 1.0f) - 1.0f;   /* FM: the sidebands stay under 14 kHz, so the sine approximation's third harmonic of them stays under the 44.1 kHz fold */
    float tprev = al_f(ss->w[3]), wprev = al_f(ss->w[4]), dtf = 0.0f, dwf = 0.0f, fp = 0.0f, wcur = 0.0f, fbcur = al_f(ss->w[2]), fbs1;
    uint32_t q, mq, j;
    ilim = ilim < 0.2f ? 0.2f : ilim > 10.0f ? 10.0f : ilim;
    if (tprev < 0.0f) {
        tprev = tpos;
        wprev = wtgt;
    }
    fbs1 = fbcur;
    if (mod == ALM_TABLE || mod == ALM_FM || mod == ALM_SYNC) {   /* the position follows its setting with a slew (about 30 ms), a step of it every 64 samples */
        float tc;
        uint32_t fa;
        dtf = (tpos - tprev) * 0.05f;
        dwf = (wtgt - wprev) * 0.05f;
        tc = tprev += dtf;
        wprev += dwf;
        wcur = wprev;
        fa = (uint32_t)tc < AL_TNF - 1u ? (uint32_t)tc : AL_TNF - 2u;
        fp = tc - (float)fa;
        ta = tab ? tab + fa * tl : al_none;
        tb = tab ? tab + (fa + 1u) * tl : al_none;
    }
    if (!pm && (mod == ALM_SAW || mod == ALM_SQUARE || mod == ALM_TRI || mod == ALM_SINE)) {   /* the plain waves, no modulation: a loop each, nothing decided a sample */
        q = (uint32_t)ss->w[0] - (AL_TAPS - 1u) * inc;
        if (mod == ALM_SAW) {
            al_saw_run(q, inc, d, g, yb, cnt);
        } else if (mod == ALM_SQUARE) {
            for (j = 0; j < cnt; j++, q += inc) {
                const float u = (float)q * 2.3283064e-10f;
                float u2 = u + 0.5f;
                if (u2 >= 1.0f)
                    u2 -= 1.0f;
                yb[j] += (al_saw(u, d) - al_saw(u2, d)) * g;
            }
        } else if (mod == ALM_TRI) {
            for (j = 0; j < cnt; j++, q += inc) {
                const float u = (float)q * 2.3283064e-10f;
                yb[j] += (u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u) * g;
            }
        } else {
            for (j = 0; j < cnt; j++, q += inc)
                yb[j] += al_sinu((float)q * 2.3283064e-10f) * g;
        }
    } else {
        float wstep = 0.0f;                                           /* SYNC and MIRROR leave the phase at a different place of the table at the cycle's end than at its start: a step, once a cycle */
        if (mod == ALM_TABLE && wcur > 0.001f && wmode >= 1u && wmode <= 3u) {
            float xe = wmode == 1u ? 1.0f - wcur : (1.0f + 7.0f * wcur) - (float)(int32_t)(1.0f + 7.0f * wcur);
            float x0 = xe * (float)tl, x1 = (float)(uint32_t)x0, e;
            uint32_t e0 = (uint32_t)x1 & (tl - 1u), e1 = (e0 + 1u) & (tl - 1u);
            e = x0 - x1;
            wstep = (((float)ta[0] * (1.0f - fp) + (float)tb[0] * fp)
                     - (((float)ta[e0] + e * (float)(ta[e1] - ta[e0])) * (1.0f - fp) + ((float)tb[e0] + e * (float)(tb[e1] - tb[e0])) * fp)) * ((wmode == 3u ? 1.0f - wcur : 1.0f) * (0.5f / 32768.0f));
        }
        q = (uint32_t)ss->w[0] - (AL_TAPS - 1u) * inc;
        mq = (uint32_t)ss->w[1] - (AL_TAPS - 1u) * minc;
        for (j = 0; j < cnt; j++) {
            float u = (float)q * 2.3283064e-10f, sm, s0u = u;
            const float tau1 = 1.0f - ((float)j - (float)(AL_TAPS - 1u)) * (1.0f / (float)(2u * m2)), wj = wcur - dwf * tau1, fpj = fp - dtf * tau1;   /* (the warp and the position run along a line through the block, not a step each) */
            if (pm) {                                                 /* FM from the slot before (its join FM): its signal moves this one's phase, pmd turns for a full-scale wave */
                u += pmd * pm[j];
                u -= (float)(int32_t)u;
                u += u < 0.0f ? 1.0f : 0.0f;
                s0u = u;
            }
            if (mod == ALM_SAW) {
                sm = al_saw(u, d);
            } else if (mod == ALM_FM) {                               /* a sine carrier phase-modulated by the modulator (a sine, with feedback) */
                float mu = (float)mq * 2.3283064e-10f + fbk * fbcur, md, ix;
                mu -= (float)(int32_t)mu;
                mu += mu < 0.0f ? 1.0f : 0.0f;
                md = al_sinu(mu);
                fbcur = md;
                if (j + 1u == 2u * m2)
                    fbs1 = md;
                ix = (tprev - dtf * tau1) * (10.0f / (float)(AL_TNF - 1u));     /* INDEX 0..127 -> 0..10 rad, held under what the note's band allows */
                ix = ix < 0.0f ? 0.0f : ix > ilim ? ilim : ix;
                sm = al_sinu(u + ix * 0.15915494f * md);
                mq += minc;
            } else if (mod == ALM_TABLE) {                            /* the position's two frames, each read with a cubic step between samples */
                float wn = 1.0f, xx, fr, ya, yb2, c1, c2;
                uint32_t i0, im, i1, i2;
                if (wj > 0.001f) {                                    /* the read phase bent before the table is read: a warp of the oscillator's phase, not of the waves */
                    if (wmode == 0u) {                                /* BEND: the phase squeezed toward the start of the cycle (u -> u^3 blended in) */
                        u += wj * (u * u * u - u);
                    } else if (wmode == 1u) {                         /* MIRROR: blended toward the cycle read forwards then backwards */
                        float tri = u < 0.5f ? u + u : 2.0f - u - u;
                        u += wj * (tri - u);
                    } else if (wmode >= 4u) {                         /* (2026-12-15) the new warps: each maps the cycle onto itself (0 to 0, 1 to 1), so no step at the cycle's end */
                        if (wmode == 4u) {                            /* ASYM: the cycle's middle moved off centre (the table's halves a short and a long one) */
                            const float dd = 0.5f - 0.35f * wj;
                            u = u < dd ? 0.5f * u / dd : 0.5f + 0.5f * (u - dd) / (1.0f - dd);
                        } else if (wmode == 5u) {                     /* PWM: the whole table in the first part of the cycle, the rest held at its end */
                            const float dd = 1.0f - 0.75f * wj;
                            u = u < dd ? u / dd : 1.0f;
                        } else {                                      /* FM: the phase moved by a sine of itself (the table's own FM); RIPPLE: by a faster one, four to the cycle */
                            u += wmode == 6u ? wj * 0.25f * al_sinu(u) : wj * 0.06f * al_sinu(4.0f * u);
                            u -= (float)(int32_t)u;
                            u += u < 0.0f ? 1.0f : 0.0f;
                        }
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
                i0 = (uint32_t)xx;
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
                sm = (ya * (1.0f - fpj) + yb2 * fpj) * (wn * (1.0f / 32768.0f));
                if (wstep != 0.0f)
                    sm += wstep * al_blep(s0u, d);
            } else if (mod == ALM_SYNC) {                             /* a saw at (1 .. 8) x the note, restarted by the note's own cycle (hard sync); SLAVE BELOW: 1 down to 1/4 x, the saw cut off by each restart */
                const float rx = (tprev - dtf * tau1) * (1.0f / (float)(AL_TNF - 1u)), rt = s2 > 0 ? 1.0f - 0.75f * rx : 1.0f + 7.0f * rx, rv = u * rt, v = rv - (float)(int32_t)rv, fr = rt - (float)(int32_t)rt;
                sm = (u < d + d ? v + v - 1.0f : al_saw(v, d * rt)) - fr * al_blep(u, d);   /* (the step the restart makes: from the saw's phase at the cycle's end back to its start; just after it the saw has not wrapped, so it has no wrap's residual of its own) */
                if (rt < 1.0f)
                    sm = (sm + 1.0f - rt) * al_rcp(rt);              /* (SLAVE BELOW: the cut-off saw's mean taken out and its height made up: -1 .. 1) */
            } else if (mod == ALM_SQUARE) {                           /* a saw less the same saw half a cycle on */
                float u2 = u + 0.5f;
                if (u2 >= 1.0f)
                    u2 -= 1.0f;
                sm = al_saw(u, d) - al_saw(u2, d);
            } else if (mod == ALM_TRI) {                              /* triangle (not band-limited: its harmonics fall as 1 / n^2) */
                sm = u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u;
            } else {                                                  /* sine: the parabola, corrected */
                sm = al_sinu(u);
            }
            yb[j] += sm * g;
            q += inc;
        }
    }
    ss->w[0] = (int32_t)((uint32_t)ss->w[0] + m2 * 2u * inc);
    ss->w[1] = (int32_t)((uint32_t)ss->w[1] + m2 * 2u * minc);
    ss->w[2] = al_bits(fbs1);
    ss->w[3] = al_bits(tprev);
    ss->w[4] = al_bits(wprev);
}

/* TABLE's UNISON (2026-12-15): the other voices are the same source read again, each from its own phase (the state's words 1, 2, 5, 6: a TABLE has no use for them else), at a step a little off the note's;
 * every voice at 1 / sqrt(n) of the level. (The first build had the copies inside al_src_basic's loop: the unit read TABLE 18.0 % a voice against 13.4, and FM and SYNC 1 to 1.5 dearer; this leaves that function as it was.) */
__attribute__((noinline)) static void al_src_uni(al_ss_t *ss, const int16_t *sv, const vmod_t *m, float incf, uint32_t m2, float *yb, float g, const float *pm, float pmd, uint32_t bank, uint32_t uni)
{
    static const uint8_t XW[4] = {1, 2, 5, 6};
    static const int8_t UOFF[4][4] = {{0, 0, 0, 0}, {2, 0, 0, 0}, {-2, 2, 0, 0}, {-2, 2, -1, 1}};   /* (half the detune, by the voices' count: 1 2 3 5) */
    const uint32_t ui = uni & 3u, nu = ui == 3u ? 5u : ui + 1u;
    const float dsp = (float)(uni >> 2 & 15u) * (0.5f * 4.0f * 5.776e-4f), gg = g * (ui == 0u ? 1.0f : ui == 1u ? 0.70710678f : ui == 2u ? 0.57735027f : 0.4472136f);   /* (DETUNE: steps of 4 cents the widest voice) */
    uint32_t k;
    int32_t p1, p2;
    for (k = 0; k + 1u < nu; k++) {
        al_ss_t t = *ss;
        t.w[0] = ss->w[XW[k]];
        al_src_basic(&t, ALM_TABLE, sv, m, incf * (1.0f + (float)UOFF[ui][k] * dsp), m2, yb, gg, pm, pmd, bank);
        ss->w[XW[k]] = t.w[0];
    }
    p1 = ss->w[1];                                                    /* (the main voice's block end writes words 1 and 2 for FM: kept) */
    p2 = ss->w[2];
    al_src_basic(ss, ALM_TABLE, sv, m, incf, m2, yb, gg, pm, pmd, bank);
    ss->w[1] = p1;
    ss->w[2] = p2;
}

/* MULTI (2026-12-12, docs/ALLOY-MULTIWAVE-PROPOSAL.md): a mix of SAW, TRI and PULSE in one pass: one oscillator, one decimation (three slots cost three of each). S1 WIDTH (the pulse's, moved by the matrix's SHP as
 * PULSE's is: the width runs from the last block's to this one's), S2 WAVES (SAW TRI SAW+T PULSE SAW+P TRI+P ALL), S4 OCT. Each wave at its natural level, summed; then made to a saw's power (the sum's own power:
 * the saw and the pulse are in phase, the pulse and the triangle are not: with mn = min(width, 1 - width), the saw 1/3, the triangle 1/3, the pulse mn / mx, saw x pulse mn, triangle x pulse -+ 2 mn (1 - 2 mn) k) */
__attribute__((noinline)) static void al_src_mwave(al_ss_t *ss, const int16_t *sv, const vmod_t *m, float incf, uint32_t m2, float *yb, float g, const float *pm, float pmd, uint32_t mod)
{
    const uint32_t cnt = 2u * m2 + AL_TAPS - 1u, mk = mod == ALM_PULSE ? 4u : (uint32_t)clamp(sv[1], 0, 6) + 1u;   /* (PULSE is this with the pulse alone, at its own unit peak) */
    const int32_t oct = clamp(sv[3], -2, 1);
    const float f2 = incf * 0.5f * al_f((127 + oct) << 23);           /* (2 ^ oct, from its exponent) */
    const uint32_t inc = (uint32_t)f2;
    const float d = f2 * 2.3283064e-10f;
    const float wc = 0.02f + 0.96f * (float)clamp(sv[0] * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * (1.0f / (127.0f * 256.0f));
    const int32_t bal = mod == ALM_PULSE ? 0 : clamp(sv[2], -63, 63);   /* S3 BALANCE (0 the middle): the first wave (the saw, else the triangle) softer below it, the second (the pulse, else the triangle) above */
    const float ga = bal < 0 ? 1.0f + (float)bal * (1.0f / 63.0f) : 1.0f, gb = bal > 0 ? 1.0f - (float)bal * (1.0f / 63.0f) : 1.0f;
    const float gs = mk & 1u ? ga : 0.0f, gp = mk & 4u ? gb : 0.0f, gt = mk & 2u ? (mk & 1u ? (mk & 4u ? 1.0f : gb) : ga) : 0.0f;
    float wp = al_f(ss->w[3]), wn, wm, mn, mx, k, cr, pw, w0, dw;
    uint32_t q = (uint32_t)ss->w[0] - (AL_TAPS - 1u) * inc, j, nsw = (mk & 4u) ? 2u : (mk & 1u);
    wp = wp < 0.0f ? wc : wp;
    wn = wp + (wc - wp) * 0.05f;                                      /* the width follows its setting with a slew (about 30 ms, a step of it a block), the line from the last block's to this one's */
    wm = 0.5f * (wp + wn);
    mn = wm < 0.5f ? wm : 1.0f - wm;
    mx = 1.0f - mn;
    k = 0.5f / mx;
    cr = 4.0f * mn * (1.0f - mn - mn) * k;
    pw = (gs * gs + gt * gt) * (1.0f / 3.0f) + gp * (gp * (k + k) * mn + (gs + gs) * mn + (wm < 0.5f ? -cr : cr) * gt);
    if (mod != ALM_PULSE)
        g *= 0.57735027f / fm_sqrtf(pw > 0.01f ? pw : 0.01f);
    w0 = wp;
    dw = (wn - wp) * (1.0f / (float)cnt);
    for (j = 0; j < cnt; j++, q += inc, w0 += dw) {
        float u = (float)q * 2.3283064e-10f, y = 0.0f, sw[2], uu;
        uint32_t n;
        if (pm) {
            u += pmd * pm[j];
            u -= (float)(int32_t)u;
            u += u < 0.0f ? 1.0f : 0.0f;
        }
        for (n = 0, uu = u; n < nsw; n++) {                               /* (the saw, then the saw a width on: one copy of the band-limiting) */
            sw[n] = al_saw(uu, d);
            uu = u + w0;
            uu -= uu >= 1.0f ? 1.0f : 0.0f;
        }
        if (mk & 1u)
            y = sw[0] * gs;
        if (mk & 2u)
            y += (u < 0.5f ? 4.0f * u - 1.0f : 3.0f - 4.0f * u) * gt;
        if (mk & 4u)
            y += (sw[0] - sw[1]) * (k * gp);
        yb[j] += y * g;
    }
    ss->w[0] = (int32_t)((uint32_t)ss->w[0] + m2 * 2u * inc);
    ss->w[3] = al_bits(wn);
}

/* ENS (2026-12-12, after eng_strings.c's ensemble): three saws (the taps) whose pitch two LFOs move, 120 degrees apart from tap to tap: a slow one (about 0.6 Hz, up to +-14 cents) and a fast one (6 Hz, +-4 cents) at
 * DEPTH 127; RATE scales both x 0.25 .. x 2; COLOR blends each toward a square (as STRINGS' SHP). The taps start together; the LFOs pull them apart. The LFOs are the PART's (2026-12-13, as STRINGS'): they run free
 * on the part's block clock (al_pclk), every voice of the part reads the same phases, so a chord sweeps together and a note joins a sweep already under way. S4 OCT. */
static uint32_t al_pclk[NPART];                                       /* each part's blocks so far (al_block): the ensemble LFOs' clock */
static void al_block(track_t *t)
{
    al_pclk[(uint32_t)(t - trk) % NPART]++;
}
__attribute__((noinline)) static void al_src_ens(al_ss_t *ss, const int16_t *sv, float incf, uint32_t m2, float *yb, float g, uint32_t clk)
{
    const uint32_t cnt = 2u * m2 + AL_TAPS - 1u;
    const float f2 = incf * 0.5f * al_f((127 + clamp(sv[3], -2, 1)) << 23);
    const float ens = (float)clamp(sv[0], 0, 127) * (1.0f / 127.0f) * 5.776e-4f, shp = (float)clamp(sv[2], 0, 127) * (1.0f / 127.0f);
    const float kr = 0.25f + 0.0138f * (float)clamp(sv[1], 0, 127);   /* (0.6 Hz at 44.1 kHz, x the rate) */
    const uint32_t d0 = (uint32_t)(kr * (float)CTL * 1.3605e-5f * 4294967296.0f);   /* the slow LFO's turn a block, 32 bits; the fast one's is ten times that */
    const float l0 = (float)(uint32_t)(clk * d0) * 2.3283064e-10f, l1 = (float)(uint32_t)(clk * d0 * 10u) * 2.3283064e-10f;
    uint32_t k, j;
    if (al_f(ss->w[3]) < 0.0f) {                                      /* the first block: the taps together */
        ss->w[1] = ss->w[2] = ss->w[0];
        ss->w[3] = 0;
    }
    for (k = 0; k < 3u; k++) {
        const float ph = (float)k * (1.0f / 3.0f), fk = f2 * (1.0f + (al_sinu(l0 + ph) * 14.0f + al_sinu(l1 + ph) * 4.0f) * ens), d = fk * 2.3283064e-10f;
        const uint32_t inc = (uint32_t)fk;
        uint32_t q = (uint32_t)ss->w[k] - (AL_TAPS - 1u) * inc;
        for (j = 0; j < cnt; j++, q += inc) {
            const float u = (float)q * 2.3283064e-10f;
            float y = al_saw(u, d), u2 = u + 0.5f;
            if (shp > 0.0f) {
                u2 -= u2 >= 1.0f ? 1.0f : 0.0f;
                y += shp * ((y - al_saw(u2, d)) * 0.5f - y);
            }
            yb[j] += y * g * 0.57735027f;
        }
        ss->w[k] = (int32_t)((uint32_t)ss->w[k] + m2 * 2u * inc);
    }
}

/* VPS (2026-12-12, after eng_vps.c: vector phaseshaping): a sine read through a bent phase. The phase u goes by a line through (D, V): u < D to V u / D, then on to 1; the output is -cos of that. V below 1 a pulse-like wave, above 1 V
 * cycles squeezed into the first D of the period (a formant at V x the note, as a hard sync or a vowel sweep). A whole number of cycles only: the output crosses floor(V) and floor(V) + 1 by V's fraction. S1 D (the matrix's SHP moves it),
 * S2 V (0 .. 7.9 cycles), S3 VENV (the note's envelope on V, +-4 cycles), S4 OCT. V is held so the formant stays under 14 kHz. */
__attribute__((noinline)) static void al_src_vps(al_ss_t *ss, const int16_t *sv, const vmod_t *m, float incf, uint32_t m2, float *yb, float g, const float *pm, float pmd)
{
    const uint32_t cnt = 2u * m2 + AL_TAPS - 1u;
    const float f2 = incf * 0.5f * al_f((127 + clamp(sv[3], -2, 1)) << 23);   /* (2 ^ oct, from its exponent) */
    const uint32_t inc = (uint32_t)f2;
    const float d = 0.02f + 0.96f * (float)clamp(sv[0] * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * (1.0f / (127.0f * 256.0f)), r1 = 1.0f / (1.0f - d), r0 = 1.0f / d;
    float v = (float)clamp(sv[1], 0, 127) * (1.0f / 16.0f) + (float)sv[2] * (float)m->envq15 * (1.0f / (16.0f * 32768.0f)), vmax = 14000.0f / (f2 * 2.0f * 1.0268e-5f), vn, fr;
    uint32_t q = (uint32_t)ss->w[0] - (AL_TAPS - 1u) * inc, j;
    vmax = vmax > 7.9f ? 7.9f : vmax;
    v = v < 0.0f ? 0.0f : v > vmax ? vmax : v;
    vn = (float)(int32_t)v;
    fr = v - vn;
    for (j = 0; j < cnt; j++, q += inc) {
        float u = (float)q * 2.3283064e-10f, a, b;
        if (pm) {
            u += pmd * pm[j];
            u -= (float)(int32_t)u;
            u += u < 0.0f ? 1.0f : 0.0f;
        }
        if (u < d) {
            a = vn * u * r0;
            b = a + u * r0;
        } else {
            const float x = (u - d) * r1;
            a = vn + (1.0f - vn) * x;
            b = a + 1.0f - x;
        }
        {
            float r[2];
            uint32_t n;
            for (n = 0; n < 2u; n++)                                       /* (one copy of the sine: flash) */
                r[n] = al_sinu((n ? b : a) + 0.75f);
            yb[j] += (r[0] + (r[1] - r[0]) * fr) * g;
        }
    }
    ss->w[0] = (int32_t)((uint32_t)ss->w[0] + m2 * 2u * inc);
}

static const float AL_NZ[10] = {1.414f, 1.4f, 1.361f, 1.304f, 1.235f, 1.166f, 1.101f, 1.046f, 1.001f, 1.001f};   /* the noise's power below half of 88.2 kHz, as a gain to put the rest back, by COLOR in eighths */
/* NOISE: white (a uniform, RMS 0.577 of the peak) run through a one-pole low-pass for COLOR (0 white .. 127 dark: -6 dB / octave above a cutoff that falls), the level kept by the filter's noise gain */
static void al_src_noise(al_ss_t *ss, const int16_t *sv, uint32_t m2, float *yb, float g)
{
    const uint32_t cnt = 2u * m2 + AL_TAPS - 1u;
    const float c = (float)clamp(sv[0], 0, 127) * (1.0f / 127.0f), a = 1.0f - 0.995f * c * c, ci = c * 8.0f, cf = ci - (float)(int32_t)ci, gn = fm_sqrtf((2.0f - a) / a) * g * (AL_NZ[(int32_t)ci] + cf * (AL_NZ[(int32_t)ci + 1] - AL_NZ[(int32_t)ci]));   /* (AL_NZ: what the half-band takes off) */
    uint32_t r = (uint32_t)ss->w[0], j;
    float y = al_f(ss->w[1]);
    for (j = 0; j < cnt; j++) {
        r = r * 1664525u + 1013904223u;
        y += a * ((float)(int32_t)r * 4.656613e-10f - y);
        yb[j] += y * gn;
    }
    ss->w[0] = (int32_t)r;
    ss->w[1] = al_bits(y);
}

/* 2^x (|x| < 20): the integer part into the exponent, a cubic for the fraction (error under 1e-4) */
static float al_pow2(float x)
{
    const int32_t n = (int32_t)(x < 0.0f ? x - 1.0f : x);
    const float f = x - (float)n, y = 1.0f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * 0.0096181f)));
    union { uint32_t u; float f; } c;
    c.u = (uint32_t)(127 + n) << 23;
    return y * c.f;
}

/* ADD (2026-12-13, after eng_drift.c): six sine partials, each wandering on its own. PARTS picks their ratios to the note (HARM 1 .. 6, ODD 1 3 .. 11, OCT, 5TH, BELL and GLASS: DRIFT's own sets, STRETCH: a stiff string's
 * sharpened harmonics); TILT weighs them dark (the fundamental) to bright (the top ones) and, unlike DRIFT's, the matrix's SHP moves it: an envelope on TILT is a bloom (the upper partials arriving later) whatever time
 * you give it, an LFO a slow shimmer between dark and bright, velocity a brighter hard note; WANDER is each partial's pitch (up to 40 cents) and level (a fade up to 85 %) drifting on its own random walk, SPEED how fast.
 * The walks are stateless value noise (drift_noise on the voice's block clock, a stream a partial), so the state is the six phases. The sines are oversampled with the rest; a partial past the top is silent. */
static const float AL_AR[7][6] = {{1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}, {1.0f, 3.0f, 5.0f, 7.0f, 9.0f, 11.0f}, {0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f}, {1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f},
                                  {1.0f, 2.756f, 5.404f, 8.933f, 13.34f, 0.5f}, {1.0f, 2.32f, 4.25f, 6.63f, 9.38f, 2.0f}, {1.0f, 2.003f, 3.011f, 4.026f, 5.05f, 6.087f}};
static const float AL_AL[7][6] = {{0.0f, 1.0f, 1.585f, 2.0f, 2.322f, 2.585f}, {0.0f, 1.585f, 2.322f, 2.807f, 3.17f, 3.459f}, {-1.0f, 0.0f, 1.0f, 2.0f, 3.0f, 4.0f}, {0.0f, 0.585f, 1.0f, 1.585f, 2.0f, 2.585f},
                                  {0.0f, 1.462f, 2.435f, 3.159f, 3.738f, -1.0f}, {0.0f, 1.214f, 2.087f, 2.729f, 3.229f, 1.0f}, {0.0f, 1.002f, 1.589f, 2.009f, 2.336f, 2.605f}};   /* (log2 of the ratios) */
__attribute__((noinline)) static void al_src_add(al_ss_t *ss, const int16_t *sv, const vmod_t *m, const al_vs_t *vs, const voice_t *v, float incf, uint32_t m2, float *yb, float g)
{
    const uint32_t ps = (uint32_t)clamp(sv[0], 0, 6), clk = (vs->tick * (16u + (uint32_t)clamp(sv[3], 0, 127))) >> 4, seed = (uint32_t)(uint16_t)v->mrnd * 7919u;
    const float f2 = incf, tilt = 2.6f - 2.4f * (float)clamp(sv[1] * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * (1.0f / (127.0f * 256.0f)), wd = (float)clamp(sv[2], 0, 127) * (1.0f / 127.0f);
    float a[6], sum2 = 0.0f, k;
    uint32_t inc[6], j, i;
    for (j = 0; j < 6u; j++) {
        const float fr = f2 * AL_AR[ps][j] * al_pow2((float)drift_noise(seed + j * 1013u, clk, 10u) * (wd * 40.0f / (1200.0f * 32768.0f)));
        float b = al_pow2(-tilt * AL_AL[ps][j]);
        b = b > 1.0f ? 1.0f : b;
        sum2 += b * b;
        a[j] = b * (1.0f - 0.85f * wd * (0.5f + (float)drift_noise(seed + j * 1013u + 0x5bd1u, clk, 10u) * (0.5f / 32768.0f)));
        inc[j] = fr < 1.9e9f ? (uint32_t)fr : 0u;                     /* (past the top: silent) */
    }
    k = g * fm_sqrtf(1.0f / (sum2 + 1.0e-6f)) * 1.0f;
    for (j = 0; j < 6u; j++) {
        uint32_t q = (uint32_t)ss->w[j];
        const float aj = a[j] * 2.0f * k;
        if (inc[j])                                                   /* (sines need no oversampling: the base rate's sample goes where the half-band's centre tap reads it, the rest stay 0) */
            for (i = 0; i < m2; i++, q += inc[j])
                yb[2u * i + (AL_TAPS - 1u) / 2u] += aj * al_sinu((float)q * 2.3283064e-10f);
        ss->w[j] = (int32_t)((uint32_t)ss->w[j] + m2 * inc[j]);
    }
}

/* the processors, on a bus's block x[0..m2) */
static void al_proc(uint32_t mod, al_ss_t *ss, const int16_t *p, uint32_t s, const int16_t *sv, const vmod_t *m, const voice_t *v, float incf, uint32_t m2, float *x)
{
    const uint32_t amt = (uint32_t)clamp(p[P_E0 + s], 0, 127);
    const int32_t s1 = sv[0], s2 = sv[1], fmode = clamp(sv[2], 0, 3);   /* the filter's mode: LP BP HP NOTCH */
    uint32_t i;
    if (mod == ALM_FILTER || mod == ALM_LADDER) {
        const float rr = 1.0f - 1.15f * (float)clamp(s1, 0, 127) * (1.0f / 127.0f), fk0 = 2.0f * rr * (rr < 0.0f ? -rr : rr),   /* RES: the SVF's damping, 2 (no peak) to -0.045 (it sings) */
                    kres = 3.9f * (float)clamp(s1, 0, 127) * (1.0f / 127.0f);   /* and the ladder's feedback, 0 to 3.9 (4 sings) */
        const float fg = (float)fmod_g((int32_t)(amt << 8) + m->cutoff + (v->pitch16 - 60 * 16) * ((clamp(s2, 0, 127) * 9) >> 6)) * (1.0f / 4096.0f);   /* KEY: the cutoff's follow, 64 = 9 (SUPER's), 127 = 18 */
        const float fc = 2.0f / (24000.0f * 24000.0f);
        float st0 = al_f(ss->w[0]), st1 = al_f(ss->w[1]), st2 = al_f(ss->w[2]), st3 = al_f(ss->w[3]);
        const float lG = fg / (1.0f + fg), lG2 = lG * lG, lrc = 1.0f / (1.0f + kres * lG2 * lG2);   /* (the ladder's divisor is the chunk's: one divide a chunk, not a sample: the unit's divide is dear) */
        float rc = 1.0f / (1.0f + fg * (fg + fk0 + fc * st0 * st0));       /* (the filter's 1 / (1 + g (g + k)): exact at the chunk's start, then one Newton step a sample from the last: k moves a little between samples) */
        for (i = 0; i < m2; i++) {
            float h = x[i];
            if (mod == ALM_FILTER) {
                float kk = fk0 + fc * st0 * st0, hpf, bp, lp;
                const float dn = 1.0f + fg * (fg + kk);
                rc = rc * (2.0f - dn * rc);
                rc = rc * (2.0f - dn * rc);
                hpf = (h - (kk + fg) * st0 - st1) * rc;
                bp = fg * hpf + st0;
                lp = fg * bp + st1;
                st0 = fg * hpf + bp;
                st1 = fg * bp + lp;
                h = fmode == 0 ? lp : fmode == 1 ? bp * kk : fmode == 2 ? hpf : lp + hpf;   /* (the band-pass at unit peak: its damping times it) */
            } else {                                                  /* a 24 dB ladder (four TPT one-poles, the feedback solved without a delay; Zavalishin), the input softly limited */
                const float G = fg / (1.0f + fg), a = 1.0f - G, G2 = G * G;
                float Sx = G2 * G * a * st0 + G2 * a * st1 + G * a * st2 + a * st3, u, y1, y2, y3, y4;
                u = (h - kres * Sx) * lrc;
                u = u > 60000.0f ? 60000.0f : u < -60000.0f ? -60000.0f : u;           /* a cubic limiter, flat to the 12000 of a full signal */
                u -= u * u * u * (1.0f / (3.0f * 60000.0f * 60000.0f));
                y1 = G * u + a * st0;
                y2 = G * y1 + a * st1;
                y3 = G * y2 + a * st2;
                y4 = G * y3 + a * st3;
                st0 = 2.0f * y1 - st0;
                st1 = 2.0f * y2 - st1;
                st2 = 2.0f * y3 - st2;
                st3 = 2.0f * y4 - st3;
                h = y4 * (1.0f + 0.5f * kres);                        /* half of the loss the feedback makes below the cutoff (1 / (1 + k)) put back */
            }
            x[i] = h;
        }
        ss->w[0] = al_bits(st0);
        ss->w[1] = al_bits(st1);
        ss->w[2] = al_bits(st2);
        ss->w[3] = al_bits(st3);
    } else if (mod == ALM_DRIVE) {                                    /* a soft clip faded in over the dry signal: amount 0 is a bypass, amount 127 the full clip at 8.9 x */
        const float da = (float)amt * (1.0f / 127.0f), so = (float)clamp(sv[2], 0, 127) * (1.0f / 127.0f),   /* SOFT: less drive into a later, rounder knee (up to twice the level): fewer harmonics at the same amount, a little louder */
                    pg = 1.0f + 7.9f * da * (1.0f - 0.55f * so), ik = 1.0f / (14000.0f * (1.0f + so));
        for (i = 0; i < m2; i++) {
            float h = x[i], y = h * pg;
            y = y * al_rcp(1.0f + (y < 0.0f ? -y : y) * ik);
            x[i] = h + da * (y - h);
        }
    } else if (mod == ALM_FOLD) {                                     /* a triangle fold, its corners rounded; 12000 = 1. First-order antiderivative antialiasing: the average of the fold between the last sample and this one */
        const float dg = 1.0f + (float)amt * (1.0f / 16.0f), fa = amt >= 24u ? 1.0f : (float)amt * (1.0f / 24.0f);   /* (fa: amount 0 is a bypass, the fold fades in over the first 24: the curve is not a straight line at small levels) */
        float z1 = al_f(ss->w[0]);
        for (i = 0; i < m2; i++) {
            float z = x[i] * (dg * (1.0f / 12000.0f)), d = z - z1, y = 12000.0f * (d > 1.0e-4f || d < -1.0e-4f ? (al_fold_F(z) - al_fold_F(z1)) * al_rcp(d) : al_fold_f(0.5f * (z + z1)));
            x[i] += fa * (y - x[i]);
            z1 = z;
        }
        ss->w[0] = al_bits(z1);
    } else if (mod == ALM_CRUSH) {                                    /* a bit and sample-rate reducer: AMOUNT 0 off .. 127 about 2 bits; RATE 0 .. 127 holds each sample for 1 .. 32 */
        const float lv = amt ? 12000.0f / (float)(1u << (15u - (amt * 13u) / 127u)) * 0.5f : 0.0f, hold = 1.0f + (float)clamp(s1, 0, 127) * 0.25f;
        float held = al_f(ss->w[0]), cn = al_f(ss->w[1]);
        const float ilv = lv > 0.0f ? 1.0f / lv : 0.0f;
        for (i = 0; i < m2; i++) {
            cn += 1.0f;
            if (cn >= hold) {
                cn -= hold;
                held = lv > 0.0f ? lv * (float)(int32_t)(x[i] * ilv + (x[i] < 0.0f ? -0.5f : 0.5f)) : x[i];
            }
            x[i] = held;
        }
        ss->w[0] = al_bits(held);
        ss->w[1] = al_bits(cn);
    } else if (mod == ALM_TUBE) {                                     /* an asymmetric clip: the drive in (AMOUNT, 0 a bypass), BIAS moves the signal off centre first (even harmonics), TYPE soft or hard; the peak is held */
        const float dg = 1.0f + (float)amt * (1.0f / 8.0f), b = (float)clamp(s1, 0, 127) * (1.0f / 127.0f), fa = amt >= 24u ? 1.0f : (float)amt * (1.0f / 24.0f);
        const int hard = clamp(s2, 0, 1);
        const float f0 = hard ? (b > 1.0f ? 1.0f : b) : b / (1.0f + b), fp = hard ? (dg + b > 1.0f ? 1.0f : dg + b) : (dg + b) / (1.0f + dg + b),
                    fn = hard ? (b - dg < -1.0f ? -1.0f : b - dg) : (b - dg) / (1.0f - (b - dg)), pa = fp - f0, pn = f0 - fn, pk = pa > pn ? pa : pn;
        const float gm = 1.0f / (pk > 0.01f ? pk : 0.01f);          /* (the gain that keeps the bigger peak at full scale: the clip squeezes the level, it does not drop it) */
        float dx = al_f(ss->w[0]), dy = al_f(ss->w[1]);               /* (a DC blocker after: an off-centre clip has a mean) */
        for (i = 0; i < m2; i++) {
            const float z = x[i] * (dg * (1.0f / 12000.0f)) + b, yv = hard ? (z > 1.0f ? 1.0f : z < -1.0f ? -1.0f : z) : z * al_rcp(1.0f + (z < 0.0f ? -z : z)), t = 12000.0f * gm * (yv - f0);
            dy = t - dx + 0.9985f * dy;
            dx = t;
            x[i] += fa * (dy - x[i]);
        }
        ss->w[0] = al_bits(dx);
        ss->w[1] = al_bits(dy);
    } else if (mod == ALM_FORMANT) {                                  /* three band-passes in parallel at a vowel's formants (a male voice's, after the usual tables), AMOUNT = VOWEL (A E I O U, morphed), RES the peaks' width, SHIFT moves all three (64: none, an octave each way) */
        static const float FV[5][6] = {{800.0f, 1150.0f, 2900.0f, 80.0f, 90.0f, 120.0f}, {400.0f, 1600.0f, 2700.0f, 60.0f, 80.0f, 120.0f}, {350.0f, 1700.0f, 2700.0f, 50.0f, 100.0f, 120.0f},
                                       {450.0f, 800.0f, 2830.0f, 70.0f, 80.0f, 100.0f}, {325.0f, 700.0f, 2530.0f, 50.0f, 60.0f, 170.0f}};
        static const float FA[3] = {1.0f, 0.5f, 0.25f};               /* the peaks' levels (0, -6, -12 dB) */
        const float vp = (float)amt * (4.0f / 127.0f), vf = vp - (float)((uint32_t)vp > 3u ? 3 : (int32_t)vp), sh = al_pow2((float)(clamp(s2, 0, 127) - 64) * (1.0f / 64.0f)),
                    bw = 2.0f * al_pow2(-2.47f * (float)clamp(s1, 0, 127) * (1.0f / 127.0f)), mk = 4.0f;   /* (the width's scale, 2 .. 0.36; mk: the make-up for the narrow bands) */
        const uint32_t v0 = (uint32_t)vp > 3u ? 3u : (uint32_t)vp;
        float gg[3], kk[3], rr[3], st[6];
        uint32_t b;
        for (b = 0; b < 3u; b++) {
            const float f = (FV[v0][b] + vf * (FV[v0 + 1u][b] - FV[v0][b])) * sh, w0 = f * (1.0f / 44100.0f) * 3.14159265f, w = w0 > 1.2f ? 1.2f : w0,
                        b0 = (FV[v0][3u + b] + vf * (FV[v0 + 1u][3u + b] - FV[v0][3u + b])) * bw;
            gg[b] = w * (1.0f + w * w * (0.33333334f + w * w * 0.13333334f));
            kk[b] = b0 / (f > 50.0f ? f : 50.0f);
            rr[b] = 1.0f / (1.0f + gg[b] * (gg[b] + kk[b]));
            st[2u * b] = al_f(ss->w[2u * b]);
            st[2u * b + 1u] = al_f(ss->w[2u * b + 1u]);
        }
        for (i = 0; i < m2; i++) {
            const float h = x[i];
            float o = 0.0f;
            for (b = 0; b < 3u; b++) {
                const float g = gg[b], k = kk[b], hp = (h - (k + g) * st[2u * b] - st[2u * b + 1u]) * rr[b], bp = g * hp + st[2u * b], lp = g * bp + st[2u * b + 1u];
                st[2u * b] = g * hp + bp;
                st[2u * b + 1u] = g * bp + lp;
                o += FA[b] * k * bp;
            }
            x[i] = o * mk;
        }
        for (b = 0; b < 6u; b++)
            ss->w[b] = al_bits(st[b]);
    } else if (mod == ALM_PHASER) {                                   /* four first-order all-passes swept by a sine LFO (RATE .05 .. 6.4 Hz, DEPTH 0 .. 3 octaves about CENTER 200 .. 3200 Hz), FDBK feeds the output back; AMOUNT = MIX: 0 a bypass,
                                                                       * 127 half dry and half all-passed (the deepest notches) */
        const float mix = (float)amt * (0.5f / 127.0f), fb = (float)clamp(sv[3], 0, 127) * (0.9f / 127.0f), depth = (float)clamp(sv[1], 0, 127) * (3.0f / 127.0f),
                    cen = 200.0f * al_pow2((float)clamp(sv[2], 0, 127) * (4.0f / 127.0f)), rate = 0.05f * al_pow2((float)clamp(sv[0], 0, 127) * (7.0f / 127.0f));
        const uint32_t pinc = (uint32_t)(rate * (4294967296.0f / 44100.0f));
        float z[4], yl = al_f(ss->w[5]);
        uint32_t lp = (uint32_t)ss->w[4], b;
        float aa, f, w, gg;
        for (b = 0; b < 4u; b++)
            z[b] = al_f(ss->w[b]);
        f = cen * al_pow2(depth * al_sinu((float)lp * 2.3283064e-10f));          /* (the sweep: constant over the chunk) */
        f = f > 12000.0f ? 12000.0f : f;
        w = f * (1.0f / 44100.0f) * 3.14159265f;
        gg = w * (1.0f + w * w * (0.33333334f + w * w * 0.13333334f));              /* tan(w) */
        aa = (gg - 1.0f) / (gg + 1.0f);
        for (i = 0; i < m2; i++) {
            const float xi = x[i];
            float y = xi + fb * yl;
            for (b = 0; b < 4u; b++) {
                const float o = aa * y + z[b];
                z[b] = y - aa * o;
                y = o;
            }
            yl = y;
            x[i] = xi + mix * (y - xi);
        }
        for (b = 0; b < 4u; b++)
            ss->w[b] = al_bits(z[b]);
        ss->w[4] = (int32_t)(lp + m2 * pinc);
        ss->w[5] = al_bits(yl);
    } else if (mod == ALM_HIPASS) {                                   /* the 12 dB high-pass at (AMOUNT / 64) x the note's frequency (SUPER's, TPT after Zavalishin) */
        float fc0 = incf * 2.3283064e-10f * (float)amt * (1.0f / 64.0f) * (float)(1 << clamp(sv[2], 0, 3)),   /* RANGE: the top of AMOUNT at 2, 4, 8 or 16 x the note */ w = fc0 * 3.14159265f, gg, a1, a2, a3, ic1 = al_f(ss->w[0]), ic2 = al_f(ss->w[1]);
        if (w > 1.2f)
            w = 1.2f;
        gg = w * (1.0f + w * w * (0.33333334f + w * w * 0.13333334f));   /* tan(w) */
        const float bst = (float)clamp(s2, 0, 127) * (2.0f / 127.0f), g1 = gg / (1.0f + gg);   /* BOOST: a one-pole low shelf at the corner in front of the high-pass (up to +9.5 dB below it): the pair is a bump at the corner, the high-pass with its bass boost */
        float ic3 = al_f(ss->w[2]);
        a1 = 1.0f / (1.0f + gg * (gg + 1.41421356f));
        a2 = gg * a1;
        a3 = gg * a2;
        if (clamp(s1, 0, 1) == 1) {                                   /* SLOPE 6 dB: one pole */
            for (i = 0; i < m2; i++) {
                float h0 = x[i], vb = g1 * (h0 - ic3), lb = vb + ic3, h = h0 + bst * lb, v = g1 * (h - ic1), lp = v + ic1;
                ic3 = lb + vb;
                ic1 = lp + v;
                x[i] = h - lp;
            }
        } else {
            for (i = 0; i < m2; i++) {
                float h0 = x[i], vb = g1 * (h0 - ic3), lb = vb + ic3, h = h0 + bst * lb, v3, v1, v2;
                ic3 = lb + vb;
                v3 = h - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = v1 + v1 - ic1;
                ic2 = v2 + v2 - ic2;
                x[i] = h - 1.41421356f * v1 - v2;
            }
        }
        ss->w[0] = al_bits(ic1);
        ss->w[1] = al_bits(ic2);
        ss->w[2] = al_bits(ic3);
    }
}

/* each source's RMS squared per unit of peak (a saw 1/3, a square 1, a triangle 1/3, a sine 1/2, the table's frames 0.3^2), so the sources are matched by RMS; AL_OUTG brings the
 * whole voice down 5.2 dB (the wave with the most crest, the table's brightest frame, then stays under the knee; ANALOG and SUPER INIT are 6 dB under ALLOY's old level) */
static const float AL_RMS2[ALM_N] = {0.0f, 1.0f / 3.0f, 1.0f / 3.0f, 1.0f, 1.0f / 3.0f, 0.5f, 0.09f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f / 3.0f, 1.0f, 1.0f / 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f / 3.0f, 0.5f, 1.0f / 3.0f, 0.5f};   /* (MULTI: made to a saw's power, al_src_mwave; VPS a sine's; ENS three saws made to one's) */
#define AL_OUTG 0.5476f
static const param_desc_t *al_fdesc(const track_t *t, uint32_t k);
typedef struct { int8_t s[8][4], semi[8], fine[8]; uint8_t mod[8], route[8], wave[8], sync[8], curve[8], un[8], us[8], ok; } al_pc_t;   /* a part's slot settings, decoded once a block (al_modx k 4): every voice of the part reads them */
static al_pc_t al_pc[NPART];
static void al_decode(const int16_t *p, al_pc_t *c)
{
    uint32_t s, i;
    for (s = 0; s < 8u; s++) {
        for (i = 0; i < 4u; i++)
            c->s[s][i] = (int8_t)fmx_get(p, AL_FLD(s, ALF_S1 + i));
        c->mod[s] = (uint8_t)fmx_get(p, AL_FLD(s, ALF_MOD));
        c->route[s] = (uint8_t)fmx_get(p, AL_FLD(s, ALF_ROUTE));
        c->semi[s] = (int8_t)fmx_geta(p, AL_TUN(s, ALT_SEMI));
        c->fine[s] = (int8_t)fmx_geta(p, AL_TUN(s, ALT_FINE));
        c->wave[s] = (uint8_t)fmx_get(p, AL_TUN(s, ALT_WAVE));
        c->sync[s] = (uint8_t)fmx_get(p, AL_TUN(s, ALT_SYNC));
        c->curve[s] = (uint8_t)fmx_get(p, FX_ALCV + s);
        c->un[s] = (uint8_t)fmx_get(p, FX_ALUN + s);
        c->us[s] = (uint8_t)fmx_get(p, FX_ALUS + s);
    }
    c->ok = 1;
}
static int16_t al_xo[NPART][8];                                       /* the matrix's X1..X4 this block, per part (a fraction of the target's range, Q15: mod.c) */
static void al_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    al_vs_t *vs = al_voice(t, v);
    const al_pc_t *pc = &al_pc[(uint32_t)(t - trk) % NPART];
    al_pc_t pcl;
    const float incf = (float)m->inc;
    uint32_t mo[8], bu[8], jn[8], s, c0, i, wv = 0;
    int16_t sve[8][4];
    float incs = incf;
    float g[8], gsq = 0.0f, norm, pmd = 0.0f;
    int32_t pcent[8];
    float yb[2u * AL_CH + AL_TAPS - 1u], pmb[2u * AL_CH + AL_TAPS - 1u], bus[2][AL_CH], tmp[AL_CH], lo1[AL_CH];
    int pmon = 0;
    if (!vs)
        return;                                                       /* (its entry was taken by another voice) */
    if (!pc->ok) {                                                    /* (no block start seen for this part: decode here) */
        al_decode(p, &pcl);
        pc = &pcl;
    }
    for (s = 0; s < 8u; s++)                                          /* each slot's four settings, as set */
        for (i = 0; i < 4u; i++)
            sve[s][i] = pc->s[s][i];
    {                                                                 /* the matrix's X1..X4 move the settings they are aimed at, by a fraction of the setting's range */
        const int16_t *xo = al_xo[(uint32_t)(t - trk) % NPART];
        for (i = 0; i < 8u; i++)
            pcent[i] = 0;
        for (i = 0; i < 8u; i++) {
            const int32_t xv = (int32_t)xo[i] + m->x[i];                 /* (the track's sources + this voice's own) */
            const int32_t tg = xv ? fmx_get(p, i < 4u ? FX_ALX + i : FX_ALX5 + i - 4u) : 0;
            if (tg > 32 && tg <= 48)                                      /* a source's pitch: VIB +-100 cents, PIT +-1200 at full */
                pcent[(tg - 33) & 7] += (xv * (tg <= 40 ? 100 : 1200) + 16384) >> 15;
            else if (tg > 0 && tg <= 32) {
                const uint32_t ts = (uint32_t)(tg - 1) >> 2, tf = (uint32_t)(tg - 1) & 3u;
                const param_desc_t *d = al_fdesc(t, AL_FLD(ts, ALF_S1 + tf));
                if (d && d->max > d->min)
                    sve[ts][tf] = (int16_t)clamp(sve[ts][tf] + ((xv * (d->max - d->min) + 16384) >> 15), d->min, d->max);
            }
        }
    }
    for (s = 0; s < 8u; s++) {
        const int32_t md = pc->mod[s];
        mo[s] = md > 0 && md < (int32_t)ALM_N ? (uint32_t)md : 0u;
        if (vs->mod[s] != mo[s])
            al_ss_init(vs, s, mo[s], (uint32_t)pc->sync[s]);   /* (the slot's module changed under the note) */
        bu[s] = (uint32_t)pc->route[s] & 1u;
        jn[s] = AL_SRC(mo[s]) ? ((uint32_t)pc->route[s] >> 1) & 3u : 0u;   /* ADD, MULT (ring), FM (into the next source) */
        if (jn[s] > 2u)
            jn[s] = 0u;
        g[s] = (float)clamp(p[P_E0 + s], 0, 127) * (1.0f / 127.0f);
        if (jn[s])
            ;                                                         /* (a source that is not added: not in the level) */
        else if (mo[s] == ALM_SAWS) {                                 /* the level of the stack the normalisation counts: the centre and the sides' powers */
            const uint32_t ns = (uint32_t)clamp(sve[s][0], 0, AL_MAXSAWS);
            const float x = (float)clamp(sve[s][1], 0, 127) * (1.0f / 127.0f), sidm = (float)clamp(sve[s][2], 0, 127) * (1.0f / 64.0f);
            const float cen = -0.55366f * x + 0.99785f, sid = (-0.73764f * x * x + 1.2841f * x + 0.044372f) * sidm;
            gsq += g[s] * g[s] * (ns ? cen * cen + (float)(ns - 1u) * sid * sid : 0.0f) * AL_RMS2[ALM_SAWS];
        } else if (mo[s] == ALM_PULSE) {                              /* a pulse of unit peak: its RMS falls as it narrows */
            const float xw = (float)clamp(sve[s][0] * 256 + (m->shape - (64 << 8)), 0, 127 * 256) * (1.0f / (127.0f * 256.0f)), wd = 0.02f + 0.96f * xw, mx = wd > 0.5f ? wd : 1.0f - wd;
            gsq += g[s] * g[s] * wd * (1.0f - wd) / (mx * mx);
        } else if (AL_SRC(mo[s])) {
            gsq += g[s] * g[s] * AL_RMS2[mo[s]];
        }
    }
    norm = 12000.0f * 0.57735027f / fm_sqrtf(gsq + 1.0e-6f);          /* the sources' level whatever their number or kind: matched by RMS (a saw's, 12000 peak), their balance is the amounts */
    for (c0 = 0; c0 < n; c0 += AL_CH) {
        const uint32_t m2 = n - c0 < AL_CH ? n - c0 : AL_CH, cnt = 2u * m2 + AL_TAPS - 1u;
        for (i = 0; i < m2; i++)
            bus[0][i] = bus[1][i] = 0.0f;
        for (s = 0; s < 8u; s++) {
            if (!mo[s])
                continue;
            if (AL_SRC(mo[s])) {
                const int basic = AL_BASIC(mo[s]);
                const float *pmp = pmon && basic ? pmb : 0;
                const float pd = pmd;
                if (basic)
                    pmon = 0;                                         /* (the modulation is for the one source after it) */
                if (g[s] == 0.0f)
                    continue;
                if (jn[s] == 2u) {                                    /* FM: rendered at full scale, kept for the next basic source; depth: the amount in 0..10 rad */
                    uint32_t t2;
                    for (t2 = s + 1u; t2 < 8u && !AL_BASIC(mo[t2]); t2++)
                        ;
                    if (t2 == 8u)
                        continue;
                }
                {
                    const int32_t semi = pc->semi[s], fine = pc->fine[s] + pcent[s];   /* the source's own tuning: semitones and cents off the note, and the matrix's pitch */
                    incs = semi || fine ? incf * al_pow2((float)(semi * 100 + fine) * (1.0f / 1200.0f)) : incf;
                }
                for (i = 0; i < cnt; i++)
                    yb[i] = i < m2 ? lo1[i] = 0.0f : 0.0f;                  /* (and the side saws' buffer) */
                wv = pc->wave[s];
                if (mo[s] == ALM_SAWS)
                    al_src_saws(&vs->ss[s], sve[s], s, vs, v, incs, m2, yb, jn[s] ? 1.0f : g[s], wv, jn[s] || wv ? 0 : lo1);
                else if (mo[s] == ALM_NOISE)
                    al_src_noise(&vs->ss[s], sve[s], m2, yb, jn[s] ? 1.0f : g[s]);
                else if (mo[s] == ALM_ADD)
                    al_src_add(&vs->ss[s], sve[s], m, vs, v, incs, m2, yb, jn[s] ? 1.0f : g[s]);
                else if (mo[s] == ALM_ENS)
                    al_src_ens(&vs->ss[s], sve[s], incs, m2, yb, jn[s] ? 1.0f : g[s], al_pclk[(uint32_t)(t - trk) % NPART]);
                else if (mo[s] == ALM_VPS)
                    al_src_vps(&vs->ss[s], sve[s], m, incs, m2, yb, jn[s] ? 1.0f : g[s], pmp, pd);
                else if (mo[s] == ALM_MULTI || mo[s] == ALM_PULSE)
                    al_src_mwave(&vs->ss[s], sve[s], m, incs, m2, yb, jn[s] ? 1.0f : g[s], pmp, pd, mo[s]);
                else if (mo[s] == ALM_TABLE && pc->un[s])
                    al_src_uni(&vs->ss[s], sve[s], m, incs, m2, yb, jn[s] ? 1.0f : g[s], pmp, pd, wv & 7u | (uint32_t)pc->curve[s] << 3, (uint32_t)pc->un[s] | (uint32_t)pc->us[s] << 2);
                else
                    al_src_basic(&vs->ss[s], mo[s], sve[s], m, incs, m2, yb, jn[s] ? 1.0f : g[s], pmp, pd, wv & 7u | (uint32_t)pc->curve[s] << 3);
                if (jn[s] == 2u) {
                    for (i = 0; i < cnt; i++)
                        pmb[i] = yb[i];
                    pmd = g[s] * 1.5915494f;                          /* 10 rad = 1.59 turns at amount 127 */
                    pmon = 1;
                } else if (jn[s] == 1u) {                             /* MULT: the bus times the source (a ring modulator at amount 127, a tremolo of that depth below) */
                    for (i = 0; i < m2; i++)
                        tmp[i] = 0.0f;
                    al_dec(yb, m2, tmp, 1.0f);
                    for (i = 0; i < m2; i++)
                        bus[bu[s]][i] *= 1.0f - g[s] + g[s] * tmp[i];
                } else {
                    al_dec(yb, m2, bus[bu[s]], norm);
                    if (mo[s] == ALM_SAWS && !wv)
                        for (i = 0; i < m2; i++)
                            bus[bu[s]][i] += lo1[i] * norm;
                }
            } else {
                al_proc(mo[s], &vs->ss[s], p, s, sve[s], m, v, incf, m2, bus[bu[s]]);
            }
        }
        for (i = 0; i < m2; i++) {
            float of = (bus[0][i] + bus[1][i]) * AL_OUTG;
            int32_t o;
            of = of > 2.0e8f ? 2.0e8f : of < -2.0e8f ? -2.0e8f : of == of ? of : 0.0f;   /* (a filter driven to blow up (RES near 127, NOTCH, a wide sweep) must not overflow the int: soft_knee's table index went negative and the host crashed) */
            o = (int32_t)of;
            if (o > 16000 || o < -16000)
                o = soft_knee(o, 16000);
            out[c0 + i] += mulq15(mulq15(o << 1, amp_at(m, c0 + i)), VOICE_FS) << 1;
        }
    }
    vs->tick++;
}

/* the module names, and what a slot's AMOUNT and four settings are for each (the engine's desc and fdesc hooks) */
static const char *const N_ALLOY_MOD[ALM_N] = {"OFF", "SAWS", "SAW", "SQUARE", "TRI", "SINE", "TABLE", "FM", "FILTER", "DRIVE", "FOLD", "LADDER", "HIPASS", "NOISE", "PULSE", "SYNC", "CRUSH", "TUBE", "FORMANT", "PHASER", "MULTI", "VPS", "ENS", "ADD"};
static const char *const N_ALLOY_BUS[] = {"A", "B", "A MULT", "B MULT", "A > FM", "B > FM"};
static const char *const N_ALLOY_RATIO[] = {"0.5", "0.75", "1", "1.41", "1.5", "2", "2.76", "3", "3.5", "4", "5", "5.4", "6", "7", "8", "11"};
static const char *const N_ALLOY_CURVE[] = {"LIN", "EXP", "LOG", "S"};
static const char *const N_ALLOY_UNI[] = {"1", "2", "3", "5"};
static const char *const N_ALLOY_WARP[] = {"BEND", "MIRROR", "SYNC", "WRAP", "ASYM", "PWM", "FM", "RIPPLE"};
static const char *const N_ALLOY_WAVES[] = {"SAW", "TRI", "SAW+T", "PULSE", "SAW+P", "TRI+P", "ALL"};
static const char *const N_ALLOY_CLIP[] = {"SOFT", "HARD"};
static const char *const N_ALLOY_RESET[] = {"FREE", "KEY"};
static const char *const N_ALLOY_STACKW[] = {"SAW", "SQUARE", "TRI", "SINE"};
static const char *const N_ALLOY_BANK[] = {"BASIC", "VOCAL+", "ORGAN", "EPIANO", "CLAV", "SWEEP"};
static const char *const N_ALLOY_FMODE[] = {"LP", "BP", "HP", "NOTCH"};
static const char *const N_ALLOY_SLOPE[] = {"12 dB", "6 dB"};
static const char *const N_ALLOY_SLAVE[] = {"ABOVE", "BELOW"};
static const char *const N_ALLOY_RANGE[] = {"2 x", "4 x", "8 x", "16 x"};
static const char *const N_ALLOY_PARTS[] = {"HARM", "ODD", "OCT", "5TH", "BELL", "GLASS", "STRETCH"};
static const param_desc_t AL_AMT[] = {   /* the AMOUNT cell by what the module does (AL_AMX: the entry each module takes) */
    {"AMOUNT", F_PCT, 0, 0, 127, 0, 0}, {"LEVEL", F_PCT, 0, 0, 127, 127, 0}, {"CUT", F_PCT, 0, 0, 127, 64, 0}, {"DRIVE", F_PCT, 0, 0, 127, 0, 0}, {"FOLD", F_PCT, 0, 0, 127, 36, 0},
    {"FREQ", F_PCT, 0, 0, 127, 40, 0}, {"BITS", F_PCT, 0, 0, 127, 0, 0}, {"VOWEL", F_PCT, 0, 0, 127, 0, 0}, {"MIX", F_PCT, 0, 0, 127, 100, 0},
};
static const uint8_t AL_AMX[ALM_N] = {0, 1, 1, 1, 1, 1, 1, 1, 2, 3, 4, 2, 5, 1, 1, 1, 6, 3, 7, 8, 1, 1, 1, 1};
__attribute__((minsize)) static uint32_t al_mod_of(const track_t *t, uint32_t s)
{
    const uint32_t m = (uint32_t)fmx_get(t->p, AL_FLD(s, ALF_MOD));
    return m < ALM_N ? m : 0u;
}
static const param_desc_t *al_desc(const track_t *t, uint32_t k)       /* k: P_E0 + k, the slot's amount */
{
    return k < 8u ? &AL_AMT[AL_AMX[al_mod_of(t, k)]] : 0;
}
static const param_desc_t AL_F[] = {
    {"MODULE", F_ENUM, 0, 0, ALM_N - 1, 0, N_ALLOY_MOD}, {"ROUTE", F_ENUM, 0, 0, 5, 0, N_ALLOY_BUS},
    {"SAWS", F_INT, 0, 0, AL_MAXSAWS, 5, 0}, {"SPREAD", F_PCT, 0, 0, 127, 64, 0}, {"SIDES", F_PCT, 0, 0, 127, 64, 0}, {"DRIFT", F_PCT, 0, 0, 127, 0, 0},    /* 2 .. 5 */
    {"OCT", F_INT, 0, -2, 1, -1, 0}, {"POS", F_PCT, 0, 0, 127, 0, 0}, {"WARP", F_ENUM, 0, 0, 7, 0, N_ALLOY_WARP}, {"WARP AMT", F_PCT, 0, 0, 127, 0, 0},   /* 6 .. 9 */
    {"INDEX", F_PCT, 0, 0, 127, 0, 0}, {"RATIO", F_ENUM, 0, 0, 15, 2, N_ALLOY_RATIO}, {"FEEDBACK", F_INT, 0, 0, 63, 0, 0},                          /* 10 .. 12 */
    {"RES", F_PCT, 0, 0, 127, 64, 0}, {"KEY", F_PCT, 0, 0, 127, 64, 0}, {"-", F_INT, 0, 0, 0, 0, 0},                                                  /* 13 .. 15 */
    {"COLOR", F_PCT, 0, 0, 127, 0, 0}, {"WIDTH", F_PCT, 0, 0, 127, 64, 0}, {"RATIO", F_PCT, 0, 0, 127, 40, 0}, {"RATE", F_PCT, 0, 0, 127, 0, 0},        /* 16 .. 19 */
    {"BIAS", F_PCT, 0, 0, 127, 0, 0}, {"CLIP", F_ENUM, 0, 0, 1, 0, N_ALLOY_CLIP}, {"MODE", F_ENUM, 0, 0, 3, 0, N_ALLOY_FMODE},                       /* 20 .. 22 */
    {"SHIFT", F_PCT, 0, 0, 127, 64, 0},
    {"SEMI", F_INT, 0, -12, 12, 0, 0}, {"FINE", F_INT, 0, -50, 50, 0, 0}, {"RESET", F_ENUM, 0, 0, 1, 0, N_ALLOY_RESET}, {"WAVE", F_ENUM, 0, 0, 3, 0, N_ALLOY_STACKW},   /* 24 .. 27 */
    {"RATE", F_PCT, 0, 0, 127, 40, 0}, {"DEPTH", F_PCT, 0, 0, 127, 70, 0}, {"CENTER", F_PCT, 0, 0, 127, 64, 0}, {"FDBK", F_PCT, 0, 0, 127, 40, 0},   /* 28 .. 31 */                                                                                                              /* 23 */
    {"BANK", F_ENUM, 0, 0, 5, 0, N_ALLOY_BANK},   /* 32 (TABLE's, in the WAVE field) */
    {"WAVES", F_ENUM, 0, 0, 6, 4, N_ALLOY_WAVES}, {"BALANCE", F_INT, 0, -63, 63, 0, 0},   /* 33, 34 (MULTI's) */
    {"V", F_INT, 0, 0, 127, 32, 0}, {"V ENV", F_INT, 0, -63, 63, 0, 0},   /* 35, 36 (VPS's) */
    {"SLAVE", F_ENUM, 0, 0, 1, 0, N_ALLOY_SLAVE}, {"SLOPE", F_ENUM, 0, 0, 1, 0, N_ALLOY_SLOPE}, {"BOOST", F_PCT, 0, 0, 127, 0, 0}, {"SOFT", F_PCT, 0, 0, 127, 0, 0}, {"RANGE", F_ENUM, 0, 0, 3, 0, N_ALLOY_RANGE},   /* 37 .. 41 (SYNC's slave, HIPASS's slope, boost and range, DRIVE's soft) */
    {"PARTS", F_ENUM, 0, 0, 6, 0, N_ALLOY_PARTS}, {"TILT", F_PCT, 0, 0, 127, 50, 0}, {"WANDER", F_PCT, 0, 0, 127, 40, 0}, {"SPEED", F_PCT, 0, 0, 127, 40, 0},   /* 42 .. 45 (ADD's) */
    {"CURVE", F_ENUM, 0, 0, 3, 0, N_ALLOY_CURVE},   /* 46 (TABLE's POS response) */
    {"UNISON", F_ENUM, 0, 0, 3, 0, N_ALLOY_UNI}, {"DETUNE", F_INT, 0, 0, 15, 6, 0},   /* 47, 48 (TABLE's) */
};
/* the packed settings (core.h FX_ALB..): a slot's MODULE and BUS, and the four S settings named for the module */
/* RANDOM (2026-12-09): a seed (1..127, 0 off) and a size (2..8 slots) fill the slot list with a chain that makes a sound: sources first (one to three: a stack of saws, a basic wave, the table, FM,
 * noise, a pulse, a sync saw), sometimes joined by a ring or FM into the next, sometimes one on the second bus, then processors (a filter or a ladder first, then drive, fold, tube, crush, the high-pass),
 * settings in ranges that sound, kept under a cost of 10 (alloy_cost). The same seed and size always fill the same chain (a saved patch keeps the seed; the edits after it go over it). */
/* a patch that is loaded or generated holds as many voices as its allowance fits, at most four (the part's VOICES; the user can set fewer or, if it fits, more) */
__attribute__((minsize)) static void al_fit(int16_t *p)
{
    uint32_t n = (uint32_t)ALLOY_ALLOW / alloy_vcost(p);
    fmx_set(p, FX_ALV, (int32_t)(n < 1u ? 1u : n > 4u ? 4u : n));
}
/* the TYPES (2026-12-11): what a roll may draw for a bass, a lead, a pad, keys, a pluck, an effect or an arp: the sources and processors it picks from, the amp envelope (ATK DEC SUS REL), the part's voice mode and the VOICES a roll draws (lo..hi). ANY (0) is the whole list. */
typedef struct { uint8_t src[7], proc[7], env[4], mono, vlo, vhi; } al_ty_t;
static const al_ty_t AL_TY[9] = {
    {{0}, {0}, {0, 0, 0, 0}, 0, 1, 4},
    {{ALM_SAW, ALM_SQUARE, ALM_SINE, ALM_MULTI, ALM_TRI, ALM_SAWS, ALM_SAWS}, {ALM_FILTER, ALM_LADDER, ALM_DRIVE, ALM_FOLD, ALM_TUBE, ALM_FILTER, ALM_LADDER}, {0, 70, 90, 25}, V_MONO, 1, 2},
    {{ALM_SAWS, ALM_VPS, ALM_SYNC, ALM_PULSE, ALM_SQUARE, ALM_FM, ALM_MULTI}, {ALM_FILTER, ALM_LADDER, ALM_DRIVE, ALM_PHASER, ALM_TUBE, ALM_FILTER, ALM_HIPASS}, {2, 70, 100, 35}, V_MONO, 1, 2},
    {{ALM_SAWS, ALM_ENS, ALM_ADD, ALM_TABLE, ALM_SQUARE, ALM_TRI, ALM_MULTI}, {ALM_FILTER, ALM_PHASER, ALM_FILTER, ALM_FORMANT, ALM_HIPASS, ALM_FILTER, ALM_PHASER}, {70, 90, 100, 90}, V_POLY, 3, 4},   /* PAD: three to four voices, a chord (2026-12-22; was two to four) */
    {{ALM_FM, ALM_TABLE, ALM_SINE, ALM_ENS, ALM_MULTI, ALM_VPS, ALM_ADD}, {ALM_FILTER, ALM_DRIVE, ALM_TUBE, ALM_PHASER, ALM_FILTER, ALM_FILTER, ALM_DRIVE}, {0, 90, 40, 45}, V_POLY, 3, 3},   /* KEYS: three voices (was two to three) */
    {{ALM_SAW, ALM_SQUARE, ALM_TABLE, ALM_FM, ALM_PULSE, ALM_MULTI, ALM_SAWS}, {ALM_FILTER, ALM_LADDER, ALM_DRIVE, ALM_FILTER, ALM_FILTER, ALM_LADDER, ALM_DRIVE}, {0, 72, 0, 45}, V_POLY, 1, 3},
    {{ALM_NOISE, ALM_VPS, ALM_SYNC, ALM_TABLE, ALM_SAWS, ALM_ADD, ALM_FM}, {ALM_CRUSH, ALM_FOLD, ALM_FORMANT, ALM_PHASER, ALM_FILTER, ALM_TUBE, ALM_LADDER}, {40, 100, 70, 100}, V_POLY, 1, 2},
    {{ALM_SAW, ALM_SQUARE, ALM_PULSE, ALM_SYNC, ALM_SAWS, ALM_SAW, ALM_MULTI}, {ALM_FILTER, ALM_LADDER, ALM_DRIVE, ALM_FILTER, ALM_HIPASS, ALM_LADDER, ALM_CRUSH}, {0, 50, 30, 20}, V_POLY, 1, 2},
    {{ALM_NOISE, ALM_SINE, ALM_FM, ALM_SQUARE, ALM_TABLE, ALM_NOISE, ALM_VPS}, {ALM_CRUSH, ALM_FOLD, ALM_FILTER, ALM_HIPASS, ALM_DRIVE, ALM_FILTER, ALM_LADDER}, {0, 40, 0, 20}, V_POLY, 1, 2},   /* PERC: a hit */
};
static uint32_t al_g_rng;
__attribute__((minsize)) static uint32_t al_g_r(uint32_t n)                                    /* 0 .. n - 1 */
{
    al_g_rng ^= al_g_rng << 13;
    al_g_rng ^= al_g_rng >> 17;
    al_g_rng ^= al_g_rng << 5;
    return (al_g_rng >> 8) % n;
}
__attribute__((minsize)) static uint32_t al_g_pick(const uint8_t *tab, uint32_t n)             /* tab: module numbers, repeated by weight */
{
    return tab[al_g_r(n)];
}
static const int8_t GT[ALM_N][5][2] = {
    [ALM_SAWS] = {{127, 0}, {1, 7}, {20, 90}, {40, 70}, {0, 60}}, [ALM_SAW] = {{127, 0}, {-2, 4}}, [ALM_SQUARE] = {{127, 0}, {-2, 4}}, [ALM_TRI] = {{127, 0}, {-2, 4}}, [ALM_SINE] = {{127, 0}, {-2, 4}},
    [ALM_TABLE] = {{127, 0}, {0, 127}, {0, 4}, {0, 127}, {-1, 3}}, [ALM_FM] = {{127, 0}, {10, 80}, {0, 16}, {0, 40}, {-1, 3}}, [ALM_NOISE] = {{127, 0}, {0, 127}},
    [ALM_MULTI] = {{127, 0}, {15, 100}, {0, 7}, {-20, 40}, {-1, 3}}, [ALM_VPS] = {{127, 0}, {10, 100}, {20, 80}, {-20, 60}, {-1, 3}}, [ALM_ENS] = {{127, 0}, {30, 90}, {20, 90}, {0, 60}, {-1, 3}}, [ALM_ADD] = {{127, 0}, {0, 7}, {30, 80}, {20, 70}, {10, 80}},
    [ALM_PULSE] = {{127, 0}, {15, 100}, {0, 0}, {0, 0}, {-1, 3}}, [ALM_SYNC] = {{127, 0}, {10, 110}, {0, 2}, {0, 0}, {-1, 3}},
    [ALM_FILTER] = {{55, 60}, {10, 90}, {40, 50}}, [ALM_LADDER] = {{55, 55}, {10, 105}, {40, 50}}, [ALM_DRIVE] = {{20, 70}, {0, 0}, {0, 0}, {0, 100}}, [ALM_FOLD] = {{30, 70}},
    [ALM_TUBE] = {{25, 75}, {0, 127}, {0, 2}}, [ALM_CRUSH] = {{15, 75}, {0, 50}}, [ALM_HIPASS] = {{10, 50}, {0, 2}, {0, 60}, {0, 4}},
    [ALM_PHASER] = {{80, 48}, {10, 70}, {30, 80}, {30, 70}, {0, 80}}, [ALM_FORMANT] = {{0, 127}, {40, 60}, {64, 0}},
};
__attribute__((minsize)) static void al_g_set(int16_t *p, uint32_t s, uint32_t m)              /* a module's settings and amount in ranges that sound: per module (base, random range) for AMOUNT, S1 .. S4 */
{
    int32_t v[5], f;
    for (f = 0; f < 5; f++)
        v[f] = GT[m][f][0] + (GT[m][f][1] ? (int32_t)al_g_r((uint32_t)GT[m][f][1]) : 0);
    if (m == ALM_FILTER) {                                            /* (a band-pass or a high-pass up high leaves nothing) */
        v[3] = al_g_r(10) < 7 ? 0 : (int32_t)al_g_r(4);
        if (v[3] == 1 || v[3] == 2)
            v[0] = 20 + (int32_t)al_g_r(55);
    }
    if ((m == ALM_LADDER || (m == ALM_FILTER && v[3] == 0)) && al_g_r(6) == 0u)   /* (2026-12-15: a low-pass now and then starts nearly closed, and al_g_move opens it with an envelope: a burst, a wah or a swell; 2026-12-16: one in six, not nearly shut: the host rolls with it were the quietest) */
        v[0] = 15 + (int32_t)al_g_r(30);
    {
    const int32_t a = AL_SRC(m) && s != 0u ? 35 + (int32_t)al_g_r(93) : v[0];
    fmx_set(p, AL_FLD(s, ALF_MOD), (int32_t)m);
    p[P_E0 + s] = (int16_t)a;
    for (f = 1; f < 5; f++)
        fmx_set(p, AL_FLD(s, ALF_S1 + f - 1), v[f]);
    }
}
/* MOVEMENT (2026-12-11): what a roll adds so the sound is not static: one to three matrix routes (an LFO or the note's envelope or velocity on a table position, a pulse width, a sync ratio, an FM index, a saw spread or a filter's cutoff), a second
 * source tuned a fifth or an octave off, the table's bank, and the sends. Drawn after the chain, so the chain of a seed is as it was. By type: mv bit 0 LFO routes allowed, bit 1 envelope and velocity routes; the LFO's RATE range; CHORUS DELAY REVERB. */
static const uint8_t AL_TX[8][6] = {{3, 40, 75, 15, 10, 20}, {2, 0, 0, 0, 0, 0}, {3, 55, 75, 10, 25, 20}, {1, 15, 42, 45, 15, 45},
                                    {3, 40, 60, 25, 10, 25}, {2, 0, 0, 10, 25, 20}, {3, 30, 90, 15, 30, 45}, {3, 45, 70, 0, 30, 15}};
typedef struct { uint8_t s[32], d[32], t[32], f[32], n; int8_t a[32]; } al_cs_t;   /* the candidate routes of one al_g_move (on its stack: a static one cost 160 B of SRAM) */
static al_cs_t *al_cp;
__attribute__((minsize)) static void al_g_add(uint32_t src, uint32_t d, uint32_t t, int32_t a)   /* a candidate route */
{
    if (al_cp->n >= 30u)
        return;
    al_cp->s[al_cp->n] = (uint8_t)src;
    al_cp->d[al_cp->n] = (uint8_t)d;
    al_cp->t[al_cp->n] = (uint8_t)t;
    al_cp->f[al_cp->n] = 0;
    al_cp->a[al_cp->n++] = (int8_t)a;
}
__attribute__((minsize)) static void al_g_c(uint32_t mv, uint32_t d, uint32_t t, int32_t sc)   /* a route the chain offers, to destination d (0xFF: an X on setting t) at sc percent of a drawn depth: a source of the classes the type allows (LFO 1 or 2; the second envelope, the amp one, velocity, a value per note, the key) */
{
    static const uint8_t ES[6] = {18, 18, 2, 3, 5, 4};
    const uint32_t l = (mv & 1u) || al_g_r(3) == 0u, e = (mv & 2u) != 0u;
    int32_t a = al_g_r(4) == 0u ? 2 + (int32_t)al_g_r(16) : al_g_r(4) == 0u ? 50 + (int32_t)al_g_r(50) : 18 + (int32_t)al_g_r(34);   /* (a pulse a few units deep, the usual, or a deep one) */
    uint32_t src;
    if (al_cp->n >= 30u || !(l | e))
        return;
    src = l && (!e || al_g_r(2)) ? (al_g_r(3) ? 1u : 15u) : ES[al_g_r(6)];
    a = a * sc / 100;
    al_g_add(src, d, t, (src == 1u || src == 15u ? al_g_r(2) : d == 0xFFu && al_g_r(4) == 0u) ? -a : a);   /* (2026-12-16: an envelope or velocity route to a slot knob (a cutoff) is no longer turned down: the velocity closing a filter was the roll gone silent) */
}
#define AL_MV(p) (fmx_get(p, FX_ALMA) != 1 ? (uint32_t)fmx_get(p, FX_ALMV) % 10u : 0u)   /* the kind of motion asked for; AMOUNT 0 (stored 1) asks for none */
/* MOVE (2026-12-16): the kind of motion a roll is asked for. Per kind: the LFOs' rate range and waves (a bit each of SIN TRI SAW SQR S&H), a low-pass starting closed (base, range) with a resonance, ENV 2's attack and decay ranges and sustain top, the amp attack, and up to four routes
 * (source, destination, chance of four, depth range; the first always). AMOUNT (0..15) scales the depths (none at 0, the draw at 8, 1.6 times at 13 and up) and the chance of each route. */
enum { GD_CUT, GD_RES, GD_S0, GD_S1, GD_PR, GD_L1, GD_PIT, GD_AMP, GD_PAN };
typedef struct { uint8_t src, dst, ch; int8_t lo, hi; } al_mr_t;
typedef struct { uint8_t lr0, lr1, wm, cb, cbw, rs, rsw, a0, a1, d0, d1, sh, aa; al_mr_t r[4]; } al_mg_t;
static const al_mg_t AL_MG[9] = {
    {8, 40, 3, 0, 0, 0, 0, 0, 30, 30, 80, 100, 0, {{1, GD_CUT, 4, 10, 28}, {15, GD_S0, 3, 10, 35}, {15, GD_PIT, 2, 2, 4}, {1, GD_S1, 2, 10, 30}}},               /* DRIFT */
    {50, 80, 3, 8, 24, 55, 40, 15, 60, 60, 100, 30, 0, {{18, GD_CUT, 4, 55, 100}, {18, GD_S0, 2, 15, 45}, {1, GD_CUT, 1, 10, 30}, {18, GD_PR, 1, 10, 30}}},    /* WAH */
    {20, 50, 3, 8, 20, 30, 40, 85, 120, 70, 120, 100, 60, {{18, GD_CUT, 4, 60, 110}, {18, GD_L1, 3, 30, 90}, {1, GD_CUT, 1, 8, 20}, {18, GD_S0, 2, 15, 40}}}, /* SWELL */
    {55, 95, 3, 0, 0, 0, 0, 0, 5, 35, 75, 0, 0, {{1, GD_PIT, 4, 3, 9}, {18, GD_PIT, 3, 15, 50}, {15, GD_PIT, 1, 2, 5}, {18, GD_CUT, 1, 15, 40}}},             /* PITCH */
    {70, 105, 11, 0, 0, 0, 0, 0, 30, 40, 90, 100, 0, {{1, GD_AMP, 4, 25, 65}, {15, GD_AMP, 1, 10, 30}, {1, GD_CUT, 2, 10, 30}, {15, GD_PAN, 1, 15, 40}}},    /* TREM */
    {35, 75, 3, 0, 0, 0, 0, 0, 30, 40, 90, 100, 0, {{1, GD_PAN, 4, 40, 100}, {15, GD_PAN, 2, 20, 60}, {15, GD_S0, 2, 10, 30}, {15, GD_PIT, 2, 2, 3}}},      /* WIDE */
    {25, 75, 7, 0, 0, 0, 0, 0, 60, 50, 110, 70, 0, {{18, GD_S0, 3, 40, 100}, {1, GD_S0, 2, 30, 90}, {15, GD_S1, 3, 20, 70}, {18, GD_S1, 1, 20, 60}}},       /* MORPH */
    {40, 85, 3, 0, 0, 70, 40, 0, 40, 40, 90, 70, 0, {{1, GD_PR, 4, 20, 60}, {18, GD_CUT, 3, 20, 60}, {15, GD_PR, 2, 10, 40}, {1, GD_RES, 1, 10, 30}}},      /* GRIT */
    {55, 95, 16, 0, 0, 0, 0, 0, 30, 40, 90, 100, 0, {{1, GD_CUT, 4, 30, 80}, {15, GD_S0, 3, 20, 60}, {5, GD_CUT, 2, 20, 60}, {15, GD_PR, 1, 15, 40}}},      /* STEPS */
};
__attribute__((minsize)) static void al_g_gest(int16_t *p, uint32_t mv, uint32_t am, uint32_t ns, uint32_t np, const uint32_t *m)   /* the kind's routes (flagged: always drawn) and its low-pass base */
{
    const al_mg_t *G = &AL_MG[mv - 1u];
    int32_t sc;
    am = am ? am - 1u : 3u + al_g_r(11);                              /* (AMOUNT ANY: one drawn with the roll, 3 .. 13) */
    sc = (int32_t)am < 13 ? (int32_t)am * 100 / 8 : 160;   /* (AMOUNT 8 is the draw, 0 is none: AL_MV) */
    uint32_t fs = 0xFFu, s, i, f0, f1, s1 = 0;
    for (s = ns; s < ns + np && fs == 0xFFu; s++)
        if (m[s] == ALM_FILTER || m[s] == ALM_LADDER)
            fs = s;
    for (f0 = 1; f0 < 5u && GT[m[0]][f0][1] < 30; f0++)
        ;
    for (f1 = f0 + 1u; f1 < 5u && GT[m[0]][f1][1] < 30; f1++)
        ;
    if (f1 >= 5u && ns >= 2u) {
        s1 = 1;
        for (f1 = 1; f1 < 5u && GT[m[1]][f1][1] < 30; f1++)
            ;
    }
    if (G->cb && fs != 0xFFu) {
        p[P_E0 + fs] = (int16_t)(G->cb + al_g_r(G->cbw + 1u));
        if (m[fs] == ALM_FILTER)
            fmx_set(p, AL_FLD(fs, ALF_S3), 0);
    }
    if (G->rs && fs != 0xFFu)
        fmx_set(p, AL_FLD(fs, ALF_S1), (int32_t)(G->rs + al_g_r(G->rsw + 1u)));
    for (i = 0; i < 4u; i++) {
        const al_mr_t *R = &G->r[i];
        uint32_t d = 0xFFu, t = 0;
        int32_t a;
        if (i && (int32_t)al_g_r(4) >= (int32_t)R->ch + (int32_t)(am >> 2) - 1)
            continue;
        switch (R->dst) {
        case GD_CUT: d = fs == 0xFFu ? 0u : 12u + fs; break;
        case GD_RES: t = fs == 0xFFu ? 0u : 1u + 4u * fs; break;
        case GD_S0: t = f0 >= 5u ? 0u : f0; break;
        case GD_S1: t = f1 >= 5u ? 0u : 1u + 4u * s1 + f1 - 1u; break;
        case GD_PR: d = 12u + ns + (np > 1u); break;
        case GD_L1: d = ns < 2u ? 0u : 13u; break;
        default: d = R->dst == GD_PIT ? 1u : R->dst == GD_AMP ? 4u : 5u;
        }
        if (d == 0u || (d == 0xFFu && t == 0u))
            continue;
        a = (R->lo + (int32_t)al_g_r((uint32_t)(R->hi - R->lo + 1))) * sc / 100;
        al_g_add(R->src, d, t, a > 127 ? 127 : a);
        al_cp->f[al_cp->n - 1u] = 1;
    }
}
__attribute__((minsize)) static void al_g_gpar(int16_t *p, uint32_t mv)   /* the kind's LFO rates and waves, ENV 2 and amp attack, over what the roll drew */
{
    const al_mg_t *G = &AL_MG[mv - 1u];
    uint32_t w;
    p[P_LRATE] = (int16_t)(G->lr0 + al_g_r(G->lr1 - G->lr0 + 1u));
    p[P_LF2_RATE] = (int16_t)(G->lr0 + al_g_r(G->lr1 - G->lr0 + 1u));
    do
        w = al_g_r(5);
    while (!(G->wm >> w & 1u));
    p[P_LWAVE] = (int16_t)w;
    do
        w = al_g_r(5);
    while (!(G->wm >> w & 1u));
    p[P_LF2_WAVE] = (int16_t)w;
    p[P_EN2_ATK] = (int16_t)(G->a0 + al_g_r(G->a1 - G->a0 + 1u));
    p[P_EN2_DEC] = (int16_t)(G->d0 + al_g_r(G->d1 - G->d0 + 1u));
    p[P_EN2_SUS] = (int16_t)al_g_r(G->sh + 1u);
    p[P_EN2_REL] = (int16_t)(20 + al_g_r(60));
    if (G->aa)
        p[P_ATK] = (int16_t)(G->aa + al_g_r(20));
}
__attribute__((minsize)) static void al_g_move(int16_t *p, uint32_t ty, uint32_t ns, uint32_t np, const uint32_t *m)
{
    static const int8_t SEMI[16] = {0, 0, 7, 12, -12, 5, 3, 4, -5, -7, 19, -24, 2, 10, -3, 24};
    const uint8_t *X = AL_TX[ty];
    const uint32_t mv = AL_MV(p);
    uint32_t s, i, k, nx = 0, nm = 0, lfo = 0, lf2 = 0, e2 = 0, mc;
    al_cs_t C;
    al_cp = &C;
    C.n = 0;
    for (i = 0; i < 8u; i++) {                                        /* the matrix and the targets are the roll's */
        const uint32_t b = i < 4u ? P_M1SRC + 3u * i : P_M5SRC + 3u * (i - 4u);
        p[b] = p[b + 1u] = p[b + 2u] = 0;
        fmx_set(p, i < 4u ? FX_ALX + i : FX_ALX5 + i - 4u, 0);
    }
    for (s = 1; s < ns; s++) {                                        /* a second or third source tuned off the first */
        const int32_t sm = ty == 1u ? SEMI[al_g_r(6) & 3u ? 0 : 4] : SEMI[al_g_r(16)];
        const int32_t fn = ((int32_t)al_g_r(3) - 1) * (3 + (int32_t)al_g_r(32));
        if (m[s] != ALM_NOISE) {
            fmx_seta(p, AL_TUN(s, ALT_SEMI), sm);
            fmx_seta(p, AL_TUN(s, ALT_FINE), fn);
        }
    }
    if (mv)
        al_g_gest(p, mv, (uint32_t)fmx_get(p, FX_ALMA), ns, np, m);
    for (s = 0; s < ns + np; s++) {                                   /* the routes this chain offers: per slot its cutoff or first setting, another setting, its amount; from the first slot also pitch, amp and pan */
        const uint32_t md = m[s], mv = X[0], before = al_cp->n;
        uint32_t f, g;
        for (f = 1; f < 5u && !(md >= ALM_FILTER && md <= ALM_LADDER) && GT[md][f][1] < 30; f++)
            ;
        if (md == ALM_FILTER || md == ALM_LADDER || md == ALM_FORMANT || md == ALM_FOLD || md == ALM_DRIVE)
            al_g_c(mv, 12u + s, 0, 100);
        else if (f < 5u)
            al_g_c(mv, 0xFFu, 1u + 4u * s + f - 1u, 100);
        if (!mv && al_cp->n > before && p[P_E0 + s] < 45 && (md == ALM_FILTER || md == ALM_LADDER)) {   /* a nearly closed low-pass: an envelope opens it, whatever the type allows */
            al_cp->s[before] = al_g_r(4) ? 18u : 2u;
            al_cp->a[before] = (int8_t)(45 + (int32_t)al_g_r(55));
            al_cp->f[before] = 1;
        }
        for (g = 1u + al_g_r(4); g < 5u && GT[md][g][1] < 30; g++)   /* another setting of the slot, if it has one that sounds moving */
            ;
        if (g < 5u)
            al_g_c(mv, 0xFFu, 1u + 4u * s + g - 1u, 100);
        al_g_c(mv, 12u + s, 0, 100);
        if (s == 0u) {
            al_g_c(mv, 1, 0, 25);
            al_g_c(mv, 4, 0, 60);
            al_g_c(mv, 5, 0, 100);
        }
    }
    for (i = 0, mc = 0; i < al_cp->n; i++)
        mc += al_cp->f[i];
    k = mv ? mc + al_g_r(2) : 1u + al_g_r(ns + np >= 6u ? 4u : 3u);   /* one to three of them (four for a long chain); a kind of motion: its routes, and one more now and then */
    if (ty == 0u && k < 2u && !mv)
        k = 2u;
    while (k-- && al_cp->n && nm < 8u) {
        uint32_t j = 0;
        const uint32_t b = nm < 4u ? P_M1SRC + 3u * nm : P_M5SRC + 3u * (nm - 4u);
        uint32_t d;
        while (j < al_cp->n && !al_cp->f[j])
            j++;
        if (j >= al_cp->n)
            j = al_g_r(al_cp->n);
        d = al_cp->d[j];
        if (d == 0xFFu) {
            if (nx >= 8u) {
                al_cp->n--;
                al_cp->s[j] = al_cp->s[al_cp->n], al_cp->d[j] = al_cp->d[al_cp->n], al_cp->t[j] = al_cp->t[al_cp->n], al_cp->a[j] = al_cp->a[al_cp->n], al_cp->f[j] = al_cp->f[al_cp->n];
                continue;
            }
            fmx_set(p, nx < 4u ? FX_ALX + nx : FX_ALX5 + nx - 4u, (int32_t)al_cp->t[j]);
            d = nx < 4u ? 20u + nx : 34u + nx - 4u;
            nx++;
        }
        p[b] = al_cp->s[j];
        p[b + 1u] = (int16_t)d;
        p[b + 2u] = al_cp->a[j];
        lfo |= al_cp->s[j] == 1u;
        lf2 |= al_cp->s[j] == 15u;
        e2 |= al_cp->s[j] == 18u;
        nm++;
        al_cp->n--;
        al_cp->s[j] = al_cp->s[al_cp->n], al_cp->d[j] = al_cp->d[al_cp->n], al_cp->t[j] = al_cp->t[al_cp->n], al_cp->a[j] = al_cp->a[al_cp->n], al_cp->f[j] = al_cp->f[al_cp->n];
    }
    if (lfo | lf2) {                                                  /* the LFOs: rates wider than the type's own, any wave */
        const uint32_t lo = X[1] > 20u ? X[1] - 18u : 5u, hi = X[2] ? X[2] + 22u : 100u;
        if (lfo) {
            p[P_LRATE] = (int16_t)(lo + al_g_r(hi - lo + 1u));
            p[P_LWAVE] = (int16_t)al_g_r(5);
        }
        if (lf2) {
            p[P_LF2_RATE] = (int16_t)(lo + al_g_r(hi - lo + 1u));
            p[P_LF2_WAVE] = (int16_t)al_g_r(5);
        }
    }
    if (e2) {                                                         /* the second envelope: from a pluck's decay to a slow swell, held or not */
        p[P_EN2_ATK] = (int16_t)(al_g_r(3) == 0u ? 25 + al_g_r(100) : al_g_r(40));
        p[P_EN2_DEC] = (int16_t)(25 + al_g_r(102));
        p[P_EN2_SUS] = (int16_t)al_g_r(100);
        p[P_EN2_REL] = (int16_t)(20 + al_g_r(90));
    }
    for (s = 0; s < ns; s++)
        if (m[s] == ALM_TABLE)
            fmx_set(p, AL_TUN(s, ALT_WAVE), (int32_t)al_g_r(2));
        else if (m[s] == ALM_SAWS && al_g_r(4) == 0u)                  /* now and then a stack of squares, triangles or sines */
            fmx_set(p, AL_TUN(s, ALT_WAVE), (int32_t)al_g_r(4));
    p[P_CHOR] = (int16_t)(X[3] ? X[3] + (int32_t)al_g_r(20) : 0);
    p[P_DLY] = (int16_t)(X[4] ? X[4] + (int32_t)al_g_r(15) : 0);
    p[P_REV] = (int16_t)(X[5] ? X[5] + (int32_t)al_g_r(20) : 0);
}
__attribute__((minsize)) static void al_gen(track_t *t)
{
    static const uint8_t SRCS[] = {ALM_SAWS, ALM_SAWS, ALM_SAWS, ALM_SAW, ALM_SAW, ALM_SQUARE, ALM_TRI, ALM_SINE, ALM_TABLE, ALM_TABLE, ALM_FM, ALM_FM, ALM_PULSE, ALM_PULSE, ALM_SYNC, ALM_NOISE, ALM_MULTI, ALM_MULTI, ALM_MULTI, ALM_VPS, ALM_ENS, ALM_ADD};
    static const uint8_t BASICS[] = {ALM_SAW, ALM_SQUARE, ALM_TRI, ALM_SINE, ALM_SINE, ALM_TABLE, ALM_PULSE, ALM_FM, ALM_MULTI, ALM_VPS};
    static const uint8_t PROCS[] = {ALM_FILTER, ALM_FILTER, ALM_FILTER, ALM_LADDER, ALM_LADDER, ALM_DRIVE, ALM_FOLD, ALM_TUBE, ALM_CRUSH, ALM_HIPASS, ALM_FORMANT, ALM_PHASER};
    int16_t *p = t->p;
    const uint32_t seed = (uint32_t)clamp(p[P_ALSD], 0, 32767) | (uint32_t)clamp(p[P_ALSH], 0, 32767) << 15, size = (uint32_t)clamp(p[P_ALSZ], 2, 8);
    const uint32_t ty = (uint32_t)fmx_get(p, FX_ALY) & 15u, mv = AL_MV(p);
    const al_ty_t *T = &AL_TY[ty];
    uint32_t ns, np, s, m[8], bus[8], join[8], i, guard;
    if (!seed)
        return;
    al_g_rng = seed * 0x9E3779B1u + size * 0x85EBCA6Bu + 0x2545F491u;
    for (i = 0; i < 4u; i++)
        al_g_r(2);
    ns = size <= 3u ? 1u : size <= 5u ? 2u : size <= 6u ? 2u + al_g_r(2) : 2u + al_g_r(3);   /* (up to four sources from size 7) */
    if (ns > size - 1u)
        ns = size - 1u;
    np = size - ns;
    for (s = 0; s < 8u; s++)
        m[s] = bus[s] = join[s] = 0;
    for (s = 0; s < ns; s++)
        m[s] = ty ? T->src[al_g_r(7)] : al_g_pick(SRCS, sizeof SRCS);
    if (ns >= 2u) {
        const uint32_t roll = al_g_r(10), t = 1u + al_g_r(ns - 1u);   /* the source the roll acts on: any but the first */
        if (roll < 3u) {                                              /* the one before it moves its phase (FM): both basic */
            m[t - 1u] = al_g_pick(BASICS, sizeof BASICS);
            m[t] = al_g_pick(BASICS, sizeof BASICS);
            join[t - 1u] = 2u;
        } else if (roll < 5u) {                                       /* it multiplies the bus (ring) */
            join[t] = 1u;
        } else if (roll < 7u) {                                       /* it is on the other bus, with the first processor */
            bus[t] = 1u;
        } else if (roll < 8u) {                                       /* both: the other bus, multiplied in there */
            bus[t] = 1u;
            join[t] = 1u;
        }
    }
    for (s = ns; s < ns + np; s++)
        m[s] = ty ? T->proc[s == ns ? al_g_r(3) : al_g_r(7)] : s == ns ? (al_g_r(10) < 7u ? ALM_FILTER : ALM_LADDER) : al_g_pick(PROCS, sizeof PROCS);
    if (mv) {                                                         /* a kind of motion wants a filter first, a source that morphs, a fold or drive to grit */
        static const uint8_t MS[4] = {ALM_TABLE, ALM_VPS, ALM_MULTI, ALM_FM};
        if (m[ns] != ALM_FILTER && m[ns] != ALM_LADDER)
            m[ns] = al_g_r(3) ? ALM_FILTER : ALM_LADDER;
        if (mv == 7u && GT[m[0]][1][1] < 30 && m[0] != ALM_SAWS)
            m[0] = MS[al_g_r(4)];
        if (mv == 8u && np >= 2u)
            m[ns + 1u] = al_g_r(2) ? ALM_DRIVE : ALM_FOLD;
    }
    if (np >= 2u && !mv && al_g_r(10) < 2u) {                         /* now and then a processor before the last source: it works on the sources before it only */
        const uint32_t last = ns - 1u, pr = ns;
        if (join[last] == 0u && bus[last] == 0u) {
            const uint32_t tm = m[last];
            m[last] = m[pr];
            m[pr] = tm;
        }
    }
    for (s = ns, i = 0; s < ns + np; s++)                            /* no more than two filters in a row: three low cutoffs leave nothing */
        if ((m[s] == ALM_FILTER || m[s] == ALM_LADDER || m[s] == ALM_FORMANT) && ++i > 2u)
            m[s] = al_g_r(2) ? ALM_DRIVE : ALM_FOLD;
    for (s = 0; s < ns + np; s++) {
        al_g_set(p, s, m[s]);
        fmx_set(p, AL_FLD(s, ALF_ROUTE), (int32_t)(bus[s] | join[s] << 1));
        if (join[s] == 2u)
            p[P_E0 + s] = (int16_t)(25 + al_g_r(55));                 /* (an FM index: not the whole range) */
    }
    for (s = 1, i = 0; s < ns; s++)
        i |= bus[s];
    if (i) {
        fmx_set(p, AL_FLD(ns, ALF_ROUTE), 1);                         /* (the first processor after: on the second bus, and a second one now and then: a chain of its own) */
        if (np >= 3u && al_g_r(2))
            fmx_set(p, AL_FLD(ns + 1u, ALF_ROUTE), 1);
    }
    for (s = ns + np; s < 8u; s++) {
        fmx_set(p, AL_FLD(s, ALF_MOD), 0);
        fmx_set(p, AL_FLD(s, ALF_ROUTE), 0);
        p[P_E0 + s] = 0;
    }
    {                                                                 /* the cost budget: what the part's VOICES leave of its allowance for a voice. Over it: fewer saws, a ladder or formant to a filter, FM to a sine, a table or pulse or sync
                                                                       * to a saw, the last extra processor off, a filter or fold to a drive, then the stack down to one saw */
        const uint32_t vc = alloy_voices(p), wt = (uint32_t)fmx_get(p, FX_ALWT), md0 = (uint32_t)fmx_get(p, FX_ALMD),
                       mono = md0 == 1u || (md0 == 0u && ty && T->mono == V_MONO), vmin = wt == 1u ? 3u : wt == 2u ? 1u : mono ? 1u : ty && T->vlo > 2u ? T->vlo : 2u, bud = (uint32_t)ALLOY_ALLOW / (vc < vmin ? vc : vmin);   /* (the budget is for the type's fewest voices, two for a poly type and one for a mono one: a rich sound holds fewer notes rather than being thinned) */
        const uint32_t bud2 = vmin == 2u && vc >= 2u ? (uint32_t)ALLOY_ALLOW * 2u / 3u : bud;   /* (2026-12-14: a poly sound may cost up to two thirds of the allowance, so a rich source stays and holds one voice, not a saw) */
        for (guard = 0; alloy_vcost(p) > bud2 && guard < 40u; guard++) {
            uint32_t c, done = 0, md;
            for (c = 0; c < 8u && !done; c++)
                if ((uint32_t)fmx_get(p, AL_FLD(c, ALF_MOD)) == ALM_SAWS && fmx_get(p, AL_FLD(c, ALF_S1)) > 2) {
                    fmx_set(p, AL_FLD(c, ALF_S1), fmx_get(p, AL_FLD(c, ALF_S1)) - 1);
                    done = 1;
                }
            for (c = 0; c < 8u && !done; c++) {
                md = (uint32_t)fmx_get(p, AL_FLD(c, ALF_MOD));
                if (md == ALM_LADDER || md == ALM_FORMANT || md == ALM_FM || md == ALM_TABLE || md == ALM_PULSE || md == ALM_SYNC || md == ALM_VPS || md == ALM_ENS || md == ALM_ADD) {
                    al_g_set(p, c, md == ALM_LADDER || md == ALM_FORMANT ? ALM_FILTER : md == ALM_FM ? ALM_SINE : ALM_SAW);
                    done = 1;
                }
            }
            for (c = 8u; c-- > 1u && !done;) {
                md = (uint32_t)fmx_get(p, AL_FLD(c, ALF_MOD));
                if (md >= ALM_FILTER && md != ALM_NOISE && !AL_SRC(md) && c > ns) {       /* (a processor after the first of them) */
                    fmx_set(p, AL_FLD(c, ALF_MOD), 0);
                    fmx_set(p, AL_FLD(c, ALF_ROUTE), 0);
                    p[P_E0 + c] = 0;
                    done = 1;
                }
            }
            for (c = 8u; c-- > 0 && !done;) {
                md = (uint32_t)fmx_get(p, AL_FLD(c, ALF_MOD));
                if (md == ALM_FOLD || md == ALM_FILTER) {
                    fmx_set(p, AL_FLD(c, ALF_MOD), ALM_DRIVE);
                    done = 1;
                }
            }
            for (c = 0; c < 8u && !done; c++)
                if ((uint32_t)fmx_get(p, AL_FLD(c, ALF_MOD)) == ALM_SAWS && fmx_get(p, AL_FLD(c, ALF_S1)) > 1) {
                    fmx_set(p, AL_FLD(c, ALF_S1), fmx_get(p, AL_FLD(c, ALF_S1)) - 1);
                    done = 1;
                }
            if (!done)
                break;
        }
        {
            const uint32_t n = (uint32_t)ALLOY_ALLOW / alloy_vcost(p);      /* (a patch that still does not fit holds fewer voices; else the user's VOICES stays) */
            fmx_set(p, FX_ALV, (int32_t)(n < vc ? (n < 1u ? 1u : n) : vc));
        }
    }
    if (ty) {                                                         /* (the type's amp envelope) */
        for (i = 0; i < 4u; i++)                                      /* (the type's envelope, each time a little different) */
            p[P_ATK + i] = (int16_t)clamp((int32_t)T->env[i] + (int32_t)al_g_r(33) - 16, 0, 127);
    }
    if (fmx_get(p, FX_ALMD))                                          /* (the voice mode: the type's, or the one asked for) */
        p[P_VOICE] = fmx_get(p, FX_ALMD) == 1 ? V_MONO : V_POLY;
    else if (ty)
        p[P_VOICE] = T->mono;
    al_g_move(p, ty, ns, np, m);
    if (!ty) {                                                        /* (ANY: an envelope of its own, so a roll is not always an instant attack) */
        p[P_ATK] = (int16_t)(al_g_r(4) ? al_g_r(12) : 30 + al_g_r(60));
        p[P_ATK + 1] = (int16_t)(40 + al_g_r(60));
        p[P_ATK + 2] = (int16_t)(30 + al_g_r(97));
        p[P_ATK + 3] = (int16_t)(20 + al_g_r(70));
    }
    if (mv)
        al_g_gpar(p, mv);
}
/* ROLL ON OTHER ENGINES (2026-12-16, docs/RANDOM-ALL-ENGINES-SCOPE.md phase 1): the sound stays the preset's and a seed gives it movement: MOVE and AMOUNT as
 * ALLOY's, routes from the LFOs and ENV 2 to the engine's own knobs. Per engine the knobs that mean cutoff, resonance, the one that morphs, another that moves and a
 * grit one (an engine with no row here does not roll) */
static const struct { uint8_t eng, k[5]; } GEN_T[] = {{ENGI_ANALOG, {4, 5, 2, 1, 6}}};   /* ANALOG: CUT RES MIX DTN DRV */
/* the engines that roll: ANALOG DIGITAL PHASE LOFI FORMANT WHEEL NOISE ALLOY JUNO OMNI KALIMBA GUITAR ACID DRIFT PLAITS STRINGS VPS MODAL PROPHET (and DRUM, WSEQ, FM6, FMINI, with rules of their own in gen_common and gen_auto; not the retired) */
#define GEN_OK (1u << 0 | 1u << 1 | 1u << 2 | 1u << 3 | 1u << 5 | 1u << 7 | 1u << 11 | 1u << 13 | 1u << 15 | 1u << 16 | 1u << 17 | 1u << 19 | 1u << 20 | 1u << 21 | 1u << 22 | 1u << 23 | 1u << 24 | 1u << 25 | 1u << 30 | 1u << ENGI_DRUM | 1u << ENGI_WSEQ | 1u << ENGI_FM6 | 1u << ENGI_MINI)
uint32_t alloy_roll_ok(uint32_t ei)
{
    return ei < 32u && (GEN_OK >> ei & 1u);
}
/* ANALOG's own sound, from the seed (2026-12-16, the user: movement alone is not as interesting as ALLOY's rolls): the oscillators and their mix, OSC 2's range and
 * wave, sync, ring, poly mod, the sub, the filter model, cutoff, resonance, drive, the filter envelope and the amplitude's, the voice mode, the sends. By TYPE
 * (ANY BASS LEAD PAD KEYS PLUCK FX ARP) */
__attribute__((minsize)) static void gen_analog(int16_t *p, uint32_t ty)
{
    static const uint8_t FMS[8] = {1, 2, 2, 3, 4, 5, 5, 7};
    const uint32_t bass = ty == 1u, pad = ty == 3u, plk = ty == 5u || ty == 4u, fx = ty == 6u;
    uint32_t w, fe, sub, a, d, s, r;
    w = al_g_r(5);
    p[P_E0] = (int16_t)(pad && al_g_r(2) ? 4u : w);                   /* WAVE: SAW SQR TRI SIN PWM */
    p[P_E1] = (int16_t)(bass ? al_g_r(25) : fx ? al_g_r(128) : 6u + al_g_r(60));   /* DTN */
    p[P_E2] = (int16_t)(bass ? 30u + al_g_r(70) : al_g_r(128));       /* MIX of OSC 2 */
    p[P_E3] = (int16_t)(fx ? al_g_r(70) : al_g_r(8) == 0u ? 5u + al_g_r(30) : 0u);   /* NOISE */
    p[P_E4] = (int16_t)(bass ? 25u + al_g_r(60) : pad ? 30u + al_g_r(70) : 35u + al_g_r(93));   /* CUT */
    p[P_E5] = (int16_t)(al_g_r(3) ? al_g_r(70) : 50u + al_g_r(60));    /* RES */
    p[P_E6] = (int16_t)(al_g_r(3) == 0u ? 20u + al_g_r(75) : 0u);      /* DRV */
    p[P_E7] = (int16_t)(20u + al_g_r(80));                            /* KTR */
    p[P_FMODEL] = (int16_t)FMS[al_g_r(8)];
    fmx_set(p, FX_A_RNG, al_g_r(2) ? 0 : (int32_t)al_g_r(8));
    fmx_set(p, FX_A_WAV, (int32_t)al_g_r(6));
    fmx_set(p, FX_A_SYN, al_g_r(6) == 0u);
    fmx_set(p, FX_A_PW, (int32_t)al_g_r(60) - 30);
    fmx_set(p, FX_MM, al_g_r(4) == 0u ? 10 + (int32_t)al_g_r(50) : 0);
    fmx_set(p, FX_TU, al_g_r(5) == 0u ? ((int32_t)al_g_r(2) ? 1 : -1) * (10 + (int32_t)al_g_r(25)) : 0);
    fmx_set(p, FX_A_RING, al_g_r(6) == 0u ? 30 + (int32_t)al_g_r(60) : 0);
    fmx_set(p, FX_A_PWM, p[P_E0] == 4 || fmx_get(p, FX_A_WAV) == 5 ? (int32_t)al_g_r(80) - 40 : 0);
    fe = plk || bass ? 1u : al_g_r(2);                                /* the filter envelope: on for a bass or a pluck */
    sub = bass ? 30u + al_g_r(70) : al_g_r(3) == 0u ? 25u + al_g_r(60) : 0u;
    a = pad ? 30u + al_g_r(60) : al_g_r(30);
    d = 30u + al_g_r(80);
    s = plk ? al_g_r(40) : al_g_r(90);
    r = 20u + al_g_r(60);
    p[P_LN2] = (int16_t)(a | d << 8);
    p[P_LN3] = (int16_t)(s | r << 8);
    p[P_LN4] = (int16_t)(fe | sub << 8);
    p[P_ED_FLT] = (int16_t)(fe ? 30u + al_g_r(90) : 0u);
}
/* what every rolling engine shares (2026-12-16): the amplitude's ADSR, the voice mode and the sends by TYPE, and now and then glide, drift and the unison detune */
uint32_t alloy_rnd(uint32_t n)                                      /* the roll's next number, 0 .. n - 1 (edit.c: the packed settings of the engines) */
{
    return al_g_r(n);
}
/* (2026-12-16) the shared settings every engine has (the part's filter, OSC +, EQ, COMP, FLANGER, UNISON, FX ORDER): all of them set by every roll (so one roll does not carry over to the
 * next), mostly to what leaves the sound alone, one time in three or four to something heard; EQ and COMP kept to what does not change the level much. TUNING stays the user's */
__attribute__((minsize)) static void gen_shared(int16_t *p, uint32_t ty, uint32_t ei)
{
    const uint32_t lead = ty == 2u, plk = ty == 4u || ty == 5u || ty == 8u, bass = ty == 1u, own = ei == ENGI_ANALOG || ei == ENGI_PROPHET, drum = ei == ENGI_DRUM;
    uint32_t i, s0;
    if (own) {                                                        /* (their own filter: the knobs the roll draws) */
        p[P_FTYPE] = p[P_FSLP] = p[P_FDRV] = p[P_VELF] = 0;
    } else {
        p[P_FTYPE] = 0;                                                                  /* LP (HP and BP took most of the sound out in the host rolls) */
        p[P_FCUT] = (int16_t)( al_g_r(3) ? 105u + al_g_r(23) : (bass ? 60u : lead || plk ? 70u : 80u) + al_g_r(48));
        p[P_FRES] = (int16_t)(al_g_r(3) ? 0u : 10u + al_g_r(45));
        p[P_FSLP] = (int16_t)al_g_r(2);
        p[P_FDRV] = (int16_t)(al_g_r(4) == 0u ? 15u + al_g_r(40) : 0u);
        p[P_VELF] = (int16_t)(al_g_r(4) == 0u ? 15u + al_g_r(40) : 0u);
    }
    if (drum) {
        p[P_OX_LVL] = p[P_FL_AMT] = 0;
    } else {                                                          /* OSC +: one in four a second oscillator */
        p[P_OX_LVL] = (int16_t)(al_g_r(4) == 0u ? 25u + al_g_r(45) : 0u);
        p[P_OX_WAVE] = (int16_t)al_g_r(4);
        p[P_OX_OCT] = (int16_t)((int32_t)al_g_r(3) - 2);
        p[P_OX_FINE] = (int16_t)((int32_t)al_g_r(21) - 10);
        p[P_OX_PW] = (int16_t)(30u + al_g_r(70));
        p[P_OX_SYNC] = (int16_t)(al_g_r(5) == 0u ? 20u + al_g_r(60) : 0u);
        p[P_FL_AMT] = (int16_t)(al_g_r(4) == 0u ? 25u + al_g_r(55) : 0u);                  /* FLANGER */
        p[P_FL_RATE] = (int16_t)(10u + al_g_r(70));
        p[P_FL_DEP] = (int16_t)(65u + al_g_r(45));
        p[P_FL_MAN] = (int16_t)(20u + al_g_r(45));                                        /* (a high MANUAL and a strong negative FDBK took the level out: kept short of them) */
        p[P_FL_FB] = (int16_t)((int32_t)al_g_r(51) - 15);
        p[P_UPHASE] = (int16_t)al_g_r(3);                                                  /* UNISON */
        p[P_UBLEND] = (int16_t)(al_g_r(3) ? 100u : 80u + al_g_r(20));
    }
    p[P_EQ_LO] = (int16_t)(al_g_r(2) ? 0 : (int32_t)al_g_r(11) - 5);                       /* EQ: flat or a few dB */
    p[P_EQ_MID] = (int16_t)(al_g_r(2) ? 0 : (int32_t)al_g_r(11) - 5);
    p[P_EQ_HI] = (int16_t)(al_g_r(2) ? 0 : (int32_t)al_g_r(11) - 5);
    p[P_EQ_MF] = (int16_t)(20u + al_g_r(90));
    p[P_CP_RAT] = (int16_t)(al_g_r(3) == 0u ? 1u + al_g_r(2) : 0u);                        /* COMP: one in three, 2:1 or 4:1 */
    p[P_CP_THR] = (int16_t)(40u + al_g_r(50));
    p[P_CP_ATK] = (int16_t)(10u + al_g_r(80));
    p[P_CP_REL] = (int16_t)(20u + al_g_r(80));
    p[P_CP_MK] = (int16_t)(p[P_CP_RAT] ? 10u + al_g_r(30) : 0u);
    s0 = al_g_r(24);                                                  /* FX ORDER: PHASER EQ COMP FLANGER, each once (a permutation of four, 24) */
    {
        uint32_t u[4] = {0, 1, 2, 3}, f = s0;
        for (i = 0; i < 4u; i++) {
            const uint32_t j = i + f % (4u - i);
            const uint32_t x = u[i];
            f /= 4u - i, u[i] = u[j], u[j] = x;
            p[P_FXS0 + i] = (int16_t)u[i];
        }
    }
}
__attribute__((minsize)) static void gen_common(int16_t *p, uint32_t ty, uint32_t ei)
{
    const uint32_t bass = ty == 1u, lead = ty == 2u, pad = ty == 3u, plk = ty == 5u || ty == 4u;
    if (ei == ENGI_DRUM) {                                            /* hits: always poly, no glide, the voice ends itself; only the sends */
        p[P_CHOR] = (int16_t)(al_g_r(3) == 0u ? 20u + al_g_r(30) : 0u);
        p[P_DLY] = (int16_t)(al_g_r(4) == 0u ? 20u + al_g_r(25) : 0u);
        p[P_REV] = (int16_t)(al_g_r(2) ? 15u + al_g_r(30) : 0u);
        return;
    }
    if (ei == ENGI_FM6) {                                             /* the operators' envelopes are the voice's: the ADSR 0 0 127 0 leaves the patch as it is */
        p[P_ATK] = p[P_DEC] = p[P_REL] = 0;
        p[P_SUS] = 127;
        p[P_VOICE] = V_POLY;
        p[P_CHOR] = (int16_t)(al_g_r(3) == 0u ? 20u + al_g_r(30) : 0u);
        p[P_DLY] = (int16_t)(al_g_r(4) == 0u ? 20u + al_g_r(25) : 0u);
        p[P_REV] = (int16_t)(al_g_r(2) ? 15u + al_g_r(30) : 0u);
        return;
    }
    if (ty == 8u) {                                                   /* TYPE PERC: a hit from any engine: no attack, a short decay, nothing held, poly, no glide */
        p[P_ATK] = 0;
        p[P_DEC] = (int16_t)(18u + al_g_r(45));
        p[P_SUS] = 0;
        p[P_REL] = (int16_t)(5u + al_g_r(25));
        p[P_VOICE] = V_POLY;
        p[P_GLIDE] = 0;
        p[P_DRIFT] = 0;
        p[P_DETUNE] = 40;
        p[P_CHOR] = 0;
        p[P_DLY] = (int16_t)(al_g_r(4) == 0u ? 20u + al_g_r(25) : 0u);
        p[P_REV] = (int16_t)(al_g_r(2) ? 12u + al_g_r(30) : 0u);
        return;
    }
    p[P_ATK] = (int16_t)(pad ? 35u + al_g_r(65) : al_g_r(10));
    p[P_DEC] = (int16_t)(plk || bass ? 40u + al_g_r(60) : 60u + al_g_r(60));
    p[P_SUS] = (int16_t)(plk ? 20u + al_g_r(50) : pad || lead ? 70u + al_g_r(50) : 60u + al_g_r(60));
    p[P_REL] = (int16_t)(pad ? 50u + al_g_r(60) : 12u + al_g_r(40));
    p[P_VOICE] = (int16_t)((bass && al_g_r(2)) || (lead && al_g_r(3) == 0u) ? V_LEGATO : V_POLY);
    p[P_GLIDE] = (int16_t)(p[P_VOICE] == V_LEGATO && al_g_r(2) ? 10u + al_g_r(40) : 0u);
    p[P_DRIFT] = (int16_t)(al_g_r(3) == 0u ? 20u + al_g_r(60) : 0u);
    p[P_DETUNE] = (int16_t)(al_g_r(3) == 0u ? 8u + al_g_r(50) : 40u);
    p[P_CHOR] = (int16_t)(al_g_r(3) == 0u ? 20u + al_g_r(30) : 0u);
    p[P_DLY] = (int16_t)(al_g_r(4) == 0u ? 20u + al_g_r(25) : 0u);
    p[P_REV] = (int16_t)(al_g_r(2) ? 15u + al_g_r(30) : 0u);
}
static int gen_lab(const char *l, const char *w)   /* the label l has the word w */
{
    uint32_t i, j;
    for (i = 0; l[i]; i++) {
        for (j = 0; w[j] && l[i + j] == w[j]; j++)
            ;
        if (!w[j])
            return 1;
    }
    return 0;
}
/* the other engines (no table of their own): the knob that means cutoff, resonance, the first two others and drive by their labels; every knob but a level
 * drawn over its range (now and then near the preset's), so an engine rolls with nothing written for it */
/* (2026-12-16) knob ranges the host rolls showed took the level out (100 rolls each: a third of the rolls with the knob in the range were 10 dB under the engine's median, against
 * under a tenth elsewhere): the engine, the knob (P_E0 + n) and the range kept to */
static const struct { uint8_t eng, k, lo, hi; } GEN_R[] = {{ENGI_MINI, 0, 0, 85}, {ENGI_MINI, 1, 50, 127}, {ENGI_VPS, 7, 20, 127}};
__attribute__((minsize)) static void gen_auto(int16_t *p, const engine_t *e, uint8_t *K, uint32_t ei)
{
    uint32_t i, o = 0, j;
    K[0] = K[1] = K[4] = 0xFFu;
    K[2] = K[3] = 0xFFu;
    for (i = 0; i < 8u; i++) {
        const param_desc_t *d = &e->edit[i];
        const char *l = d->label ? d->label : "";
        int32_t lo = d->min, hi = d->max, v;
        if (!l[0] || gen_lab(l, "LEVEL") || gen_lab(l, "LVL") || gen_lab(l, "VOL") || gen_lab(l, "GAIN") || gen_lab(l, "OUT") || gen_lab(l, "VEL")) {
            continue;
        }
        if (gen_lab(l, "SLOT")) {                                      /* FM6: another factory patch, F1 .. F8 (not OWN) */
            p[P_E0 + i] = (int16_t)al_g_r(8);
            continue;
        }
        if (d->fmt == F_ENUM) {
            p[P_E0 + i] = (int16_t)(lo + (int32_t)al_g_r((uint32_t)(hi - lo + 1)));
            continue;
        }
        for (j = 0; j < sizeof GEN_R / sizeof GEN_R[0]; j++)
            if (GEN_R[j].eng == ei && GEN_R[j].k == i)
                lo = lo > GEN_R[j].lo ? lo : GEN_R[j].lo, hi = hi < GEN_R[j].hi ? hi : GEN_R[j].hi;
        if (gen_lab(l, "TUNE") || gen_lab(l, "PITCH") || gen_lab(l, "RATIO"))   /* (what moves the pitch: the middle third) */
            lo += (hi - lo) / 3, hi -= (hi - lo) / 2;
        if (gen_lab(l, "CUT") || gen_lab(l, "BRI") || gen_lab(l, "TONE"))
            K[0] = (uint8_t)i, lo += (hi - lo) / 4;
        else if (gen_lab(l, "RES"))
            K[1] = (uint8_t)i, hi -= (hi - lo) / 5;
        else if (gen_lab(l, "DRV") || gen_lab(l, "DRIVE"))
            K[4] = (uint8_t)i;
        else if (K[2] == 0xFFu)
            K[2] = (uint8_t)i;
        else if (K[3] == 0xFFu)
            K[3] = (uint8_t)i;
        v = lo + (int32_t)al_g_r((uint32_t)(hi - lo + 1));
        if (al_g_r(4) == 0u) {
            const int32_t c = p[P_E0 + i], w = (hi - lo) / 6;
            v = c + (int32_t)al_g_r((uint32_t)(2 * w + 1)) - w;
        }
        p[P_E0 + i] = (int16_t)clamp(v, lo, hi);
        o++;
    }
    for (i = 0; i < 5u; i++)                                           /* a movement needs somewhere to go: the first knob that rolled */
        if (K[i] == 0xFFu)
            K[i] = K[2] != 0xFFu ? K[2] : 0u;
    (void)o;
}
/* (2026-12-16) the loudness of a roll: what its engine's rolls come out louder or quieter than the others' (1/2 dB; measured on the host: the median of 24 rolls of one note, the rms of the
 * sustained types toward -38 dB, or the peak of a PERC hit toward -24 dB). edit.c puts it on the part's trim (P_TRIM holds the offset in force); what is left between one roll and the next stays.
 * FM6 and MINI trim themselves, DRUM's kit has its levels */
static const int8_t TRIM_SUS[32] = {0, -14, -16, -14, 0, 2, 0, 4, 0, 0, 0, 2, 0, -4, 0, 0, 0, 2, 0, 12, -2, 6, 6, 0, -8, 10, 2, 0, 0, 0, -8, 0};
static const int8_t TRIM_PRC[32] = {0, -4, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 4, 0, 0, -8, -4, 0, -8, 16, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0};
__attribute__((minsize)) int32_t alloy_roll_off(const track_t *t)
{
    const uint32_t ei = t->eng_req;
    if (!t->p[P_ALSD] || ei >= 32u || ei == ENGI_FM6 || ei == ENGI_MINI || ei == ENGI_DRUM)
        return 0;
    return (fmx_get(t->p, FX_ALY) & 15) == 8 ? TRIM_PRC[ei] : TRIM_SUS[ei];
}
__attribute__((minsize)) void alloy_gen_other(track_t *t, const engine_t *e)
{
    int16_t *p = t->p;
    const uint32_t seed = (uint32_t)clamp(p[P_ALSD], 0, 32767) | (uint32_t)clamp(p[P_ALSH], 0, 32767) << 15, ei = t->eng_req;
    const int32_t ar = fmx_get(p, FX_ALMA);
    uint32_t i, mv, nm = 0, am;
    const uint8_t *K = 0;
    uint8_t KA[5];
    const al_mg_t *G;
    int32_t sc;
    for (i = 0; i < sizeof GEN_T / sizeof GEN_T[0]; i++)
        if (GEN_T[i].eng == ei)
            K = GEN_T[i].k;
    if (!seed || !alloy_roll_ok(ei))
        return;
    al_g_rng = seed * 0x9E3779B1u + (uint32_t)clamp(p[P_ALSZ], 2, 8) * 0x85EBCA6Bu + 0x2545F491u;
    for (i = 0; i < 4u; i++)
        al_g_r(2);
    for (i = 0; i < 8u; i++) {                                        /* the matrix is the roll's */
        const uint32_t b = i < 4u ? P_M1SRC + 3u * i : P_M5SRC + 3u * (i - 4u);
        p[b] = p[b + 1u] = p[b + 2u] = 0;
    }
    if (ei == ENGI_ANALOG)
        gen_analog(p, (uint32_t)fmx_get(p, FX_ALY) & 15u);
    else
        gen_auto(p, e, KA, ei), K = KA;
    gen_common(p, (uint32_t)fmx_get(p, FX_ALY) & 15u, ei);
    gen_shared(p, (uint32_t)fmx_get(p, FX_ALY) & 15u, ei);
    if (ei == ENGI_DRUM)                                              /* hits: a route does nothing over a hit (the kit is the roll: play.c roll_new) */
        return;
    if (ar == 1)                                                      /* AMOUNT 0: no motion */
        return;
    mv = (uint32_t)fmx_get(p, FX_ALMV) % 10u;
    if (!mv)
        mv = 1u + al_g_r(9);                                          /* (MOVE ANY: a kind drawn with the seed) */
    G = &AL_MG[mv - 1u];
    am = ar > 1 ? (uint32_t)ar - 1u : 3u + al_g_r(11);
    sc = (int32_t)am < 13 ? (int32_t)am * 100 / 8 : 160;
    if (G->cb)                                                        /* (a low-pass starting nearly closed, to be opened) */
        p[P_E0 + K[0]] = (int16_t)(G->cb + al_g_r(G->cbw + 1u));
    if (G->rs)
        p[P_E0 + K[1]] = (int16_t)(G->rs + al_g_r(G->rsw + 1u));
    for (i = 0; i < 4u; i++) {
        const al_mr_t *R = &G->r[i];
        const uint32_t b = nm < 4u ? P_M1SRC + 3u * nm : P_M5SRC + 3u * (nm - 4u);
        int32_t a;
        if (i && (int32_t)al_g_r(4) >= (int32_t)R->ch + (int32_t)(am >> 2) - 1)
            continue;
        a = (R->lo + (int32_t)al_g_r((uint32_t)(R->hi - R->lo + 1))) * sc / 100;
        p[b] = R->src;
        p[b + 1u] = R->dst == GD_PIT ? 1 : R->dst == GD_AMP ? 4 : R->dst == GD_PAN ? 5 :
                    (int16_t)(12u + K[R->dst == GD_CUT ? 0 : R->dst == GD_RES ? 1 : R->dst == GD_S0 || R->dst == GD_L1 ? 2 : R->dst == GD_S1 ? 3 : 4]);
        p[b + 2u] = (int16_t)(a > 127 ? 127 : a);
        nm++;
    }
    al_g_gpar(p, mv);
}
uint32_t plat_ticks24(void);
/* ROLL (2026-12-10): a new random sound: a seed (30 bits: SEED 1..32767 and SEED 2 0..32767; the old 1..9999 with SEED 2 at 0 are the old sounds), a size (3..8) and VOICES (1..4) from the clock and the last draw, the chain built inside the allowance they leave. The seed stays in SEED, so the sound can be asked for again */
__attribute__((minsize)) void alloy_roll(track_t *t)
{
    uint32_t r = plat_ticks24() * 2654435761u ^ al_rng * 2246822519u;
    r ^= r >> 15;
    r *= 2246822519u;
    r ^= r >> 13;
    al_rng = r;
    t->p[P_ALSD] = (int16_t)(1u + r % 32767u);
    t->p[P_ALSH] = (int16_t)(((r * 2246822519u) ^ (r >> 11) ^ (plat_ticks24() * 40503u)) & 32767u);   /* (the seed's other 15 bits: 30 in all) */
    t->p[P_ALSZ] = (int16_t)(3u + (r >> 14) % 6u);
    {
        const al_ty_t *T = &AL_TY[(uint32_t)fmx_get(t->p, FX_ALY) & 15u];
        const uint32_t wt = (uint32_t)fmx_get(t->p, FX_ALWT);          /* (WEIGHT: LITE asks for three voices of a light sound, HEAVY one voice of the richest) */
        fmx_set(t->p, FX_ALV, wt == 1u ? 3 : wt == 2u ? 1 : (int32_t)(T->vlo + (r >> 20) % (T->vhi - T->vlo + 1u)));
    }
    if (t->eng_req == ENGI_ALLOY)
        al_gen(t);
}
__attribute__((minsize)) static void al_onput(track_t *t, uint32_t id)
{
    if (id == P_ALSD || id == P_ALSZ || id == P_ALSH)
        al_gen(t);
}
static const char *const N_ALLOY_XT[49] = {"OFF", "1 S1", "1 S2", "1 S3", "1 S4", "2 S1", "2 S2", "2 S3", "2 S4", "3 S1", "3 S2", "3 S3", "3 S4", "4 S1", "4 S2", "4 S3", "4 S4",
                                           "5 S1", "5 S2", "5 S3", "5 S4", "6 S1", "6 S2", "6 S3", "6 S4", "7 S1", "7 S2", "7 S3", "7 S4", "8 S1", "8 S2", "8 S3", "8 S4",
                                           "1 VIB", "2 VIB", "3 VIB", "4 VIB", "5 VIB", "6 VIB", "7 VIB", "8 VIB", "1 PIT", "2 PIT", "3 PIT", "4 PIT", "5 PIT", "6 PIT", "7 PIT", "8 PIT"};   /* (2026-12-13: a source's pitch, +-1 semitone and +-12) */
static const param_desc_t AL_X[8] = {
    {"X1", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X2", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X3", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X4", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X5", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X6", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X7", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
    {"X8", F_ENUM, 0, 0, 48, 0, N_ALLOY_XT},
};
__attribute__((minsize)) static void al_modx(track_t *t, uint32_t k, int32_t q15)
{
    int16_t *xo = al_xo[(uint32_t)(t - trk) % NPART];
    if (k >= 8u) {
        memset(xo, 0, 8u * sizeof xo[0]);
        al_decode(t->p, &al_pc[(uint32_t)(t - trk) % NPART]);
        return;
    }
    xo[k] = (int16_t)clamp(xo[k] + q15, -32767, 32767);
}
static const char *al_modx_name(const track_t *t, uint32_t k)       /* the setting X(k) is aimed at, for the matrix's list */
{
    const int32_t tg = fmx_get(t->p, k < 4u ? FX_ALX + k : FX_ALX5 + k - 4u);
    const param_desc_t *d = tg > 0 && tg <= 32 ? al_fdesc(t, AL_FLD((uint32_t)(tg - 1) >> 2, ALF_S1 + ((uint32_t)(tg - 1) & 3u))) : 0;
    return tg > 32 && tg <= 48 ? N_ALLOY_XT[tg] : d && d->label && d->label[0] != '-' ? d->label : AL_X[k & 7u].label;   /* (a pitch target: "1 VIB", "3 PIT") */
}
__attribute__((minsize)) static const param_desc_t *al_fdesc(const track_t *t, uint32_t k)
{
    if (k >= FX_ALCV && k <= FX_ALCVEND)
        return &AL_F[46];
    if (k >= FX_ALUN && k <= FX_ALUSEND)
        return &AL_F[k >= FX_ALUS ? 48 : 47];
    if (k >= FX_ALX && k <= FX_ALXEND)
        return &AL_X[k - FX_ALX];
    if (k >= FX_ALX5 && k <= FX_ALX8)
        return &AL_X[4u + k - FX_ALX5];
    if (k >= FX_ALT && k <= FX_ALTEND) {                              /* the source's tuning: SEMI FINE RESET and, for a stack of waves, WAVE */
        const uint32_t f = (k - FX_ALT) % 4u;
        const uint32_t am = al_mod_of(t, (k - FX_ALT) / 4u);
        return f == 3u && am == ALM_TABLE ? &AL_F[32] : f == 3u && am != ALM_SAWS ? &AL_F[15] : &AL_F[24u + f];
    }
    uint32_t s, f, m;
    if (k < FX_ALB || k > FX_ALEND)
        return 0;
    s = (k - FX_ALB) / 7u;
    f = (k - FX_ALB) % 7u;
    if (f == ALF_MOD || f == ALF_ROUTE)
        return &AL_F[f];
    m = al_mod_of(t, s);
    f -= ALF_S1;                                                      /* 0..3 */
    if (m == ALM_SAWS)
        return &AL_F[2u + f];                                         /* SAWS SPREAD SIDES DRIFT */
    if (m >= ALM_SAW && m <= ALM_SINE)
        return f == 0u ? &AL_F[6] : &AL_F[15];
    if (m == ALM_TABLE)
        return f < 3u ? &AL_F[7u + f] : &AL_F[6];
    if (m == ALM_FM)
        return f < 3u ? &AL_F[10u + f] : &AL_F[6];
    if (m == ALM_FILTER)
        return f < 2u ? &AL_F[13u + f] : f == 2u ? &AL_F[22] : &AL_F[15];
    if (m == ALM_LADDER)
        return f < 2u ? &AL_F[13u + f] : &AL_F[15];
    if (m == ALM_NOISE || m == ALM_CRUSH)
        return f == 0u ? &AL_F[m == ALM_NOISE ? 16 : 19] : &AL_F[15];
    if (m == ALM_PULSE || m == ALM_SYNC)
        return f == 0u ? &AL_F[m == ALM_PULSE ? 17 : 18] : f == 3u ? &AL_F[6] : f == 1u && m == ALM_SYNC ? &AL_F[37] : &AL_F[15];
    if (m == ALM_HIPASS)
        return f == 0u ? &AL_F[38] : f == 1u ? &AL_F[39] : f == 2u ? &AL_F[41] : &AL_F[15];
    if (m == ALM_DRIVE)
        return f == 2u ? &AL_F[40] : &AL_F[15];
    if (m == ALM_MULTI)
        return f == 0u ? &AL_F[17] : f == 1u ? &AL_F[33] : f == 2u ? &AL_F[34] : f == 3u ? &AL_F[6] : &AL_F[15];
    if (m == ALM_ADD)
        return &AL_F[42u + f];
    if (m == ALM_ENS)
        return f == 0u ? &AL_F[29] : f == 1u ? &AL_F[28] : f == 2u ? &AL_F[16] : &AL_F[6];
    if (m == ALM_VPS)
        return f == 0u ? &AL_F[17] : f == 1u ? &AL_F[35] : f == 2u ? &AL_F[36] : &AL_F[6];
    if (m == ALM_PHASER)
        return &AL_F[28u + f];
    if (m == ALM_FORMANT)
        return f == 0u ? &AL_F[13] : f == 1u ? &AL_F[23] : &AL_F[15];
    if (m == ALM_TUBE)
        return f == 0u ? &AL_F[20] : f == 1u ? &AL_F[21] : &AL_F[15];
    return &AL_F[15];
}
/* a legacy preset (and its edits) names the fixed layout: P_E0..3 the four stages' modules, P_E4..7 their amounts; the settings in the old packed ids (alloy_data.h ALLOY_X).
 * They are converted to slots: 0 SAWS, 1 the basic source, 2 the high-pass, 4..7 the stages (so the matrix's AMT 1..4 destinations still reach the stage amounts) */
__attribute__((minsize)) static uint32_t al_pset(int16_t *p, uint32_t pi)
{
    static const uint8_t old_mod[5] = {ALM_OFF, ALM_FILTER, ALM_DRIVE, ALM_FOLD, ALM_LADDER};
    static const uint8_t old_wave[6] = {ALM_SAW, ALM_SQUARE, ALM_TRI, ALM_SINE, ALM_TABLE, ALM_FM};
    int16_t sm[4], sa[4];
    alloy_x_t x = {5, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0};
    uint32_t i, s;
    for (i = 0; i < 4u; i++) {
        sm[i] = p[P_E0 + i];
        sa[i] = p[P_E4 + i];
    }
    for (i = P_LN0; i <= P_LN7; i++)                                  /* (P_LN4..7: the slots' DETUNE, UNISON and CURVE) */
        p[i] = 0;
    for (i = 0; i < 8u; i++)
        fmx_set(p, FX_ALUS + i, 6);
    fmx_set(p, FX_ALMV, 0);
    fmx_set(p, FX_ALMA, 0);                                           /* (RANDOM's MOVE AMOUNT: ANY) */
    for (i = 0; i < 8u; i++)
        p[P_E0 + i] = 0;
    if (pi < ALLOY_NP)
        x = ALLOY_X[pi];
    fmx_set(p, AL_FLD(0, ALF_MOD), x.saws ? ALM_SAWS : ALM_OFF);
    p[P_E0] = x.saws ? 127 : 0;
    fmx_set(p, AL_FLD(0, ALF_S1), x.saws);
    fmx_set(p, AL_FLD(0, ALF_S2), x.spread);
    fmx_set(p, AL_FLD(0, ALF_S3), x.sides);
    fmx_set(p, AL_FLD(0, ALF_S4), x.drift);
    fmx_set(p, AL_FLD(1, ALF_MOD), x.basic ? old_wave[x.wave < 6u ? x.wave : 0u] : ALM_OFF);
    p[P_E1] = x.basic;
    if (x.wave == 4u || x.wave == 5u) {                               /* TABLE: POS, WARP, WARP AMT, OCT; FM: INDEX, RATIO, FEEDBACK, OCT */
        fmx_set(p, AL_FLD(1, ALF_S1), x.pos);
        fmx_set(p, AL_FLD(1, ALF_S2), x.wave == 4u ? x.warp & 7u : x.wamt);
        fmx_set(p, AL_FLD(1, ALF_S3), x.wave == 4u ? x.wamt : x.fb);
        fmx_set(p, AL_FLD(1, ALF_S4), x.oct);
        if (x.wave == 4u) {                                       /* (a TABLE's fb byte: bits 0..2 its BANK, 3..4 its CURVE, 5..6 its UNISON; its warp byte: bits 3..6 the unison's DETUNE + 1, 0 the default) */
            fmx_set(p, AL_TUN(1, ALT_WAVE), x.fb & 7u);
            fmx_set(p, FX_ALCV + 1u, x.fb >> 3 & 3u);
            fmx_set(p, FX_ALUN + 1u, x.fb >> 5 & 3u);
            if (x.warp >> 3 & 15u)
                fmx_set(p, FX_ALUS + 1u, (int32_t)(x.warp >> 3 & 15u) - 1);
        }
    } else {
        fmx_set(p, AL_FLD(1, ALF_S1), x.oct);
    }
    fmx_set(p, AL_FLD(2, ALF_MOD), x.hpf ? ALM_HIPASS : ALM_OFF);
    p[P_E2] = x.hpf;
    for (s = 0; s < 4u; s++) {
        const uint32_t sl = 4u + s, o = (uint32_t)clamp(sm[s], 0, 4);
        fmx_set(p, AL_FLD(sl, ALF_MOD), old_mod[o]);
        p[P_E0 + sl] = sa[s];
        fmx_set(p, AL_FLD(sl, ALF_S1), x.res);
        fmx_set(p, AL_FLD(sl, ALF_S2), x.key);
    }
    for (i = 0; i < sizeof ALLOY_PX / sizeof ALLOY_PX[0]; i++) {      /* (a preset the legacy layout cannot hold: alloy_presets.py PX) */
        if (ALLOY_PX[i].pi != pi)
            continue;
        if (ALLOY_PX[i].k & ALPX_VF)
            fmx_seta(p, ALLOY_PX[i].k & ~ALPX_VF, ALLOY_PX[i].v);
        else
            p[ALLOY_PX[i].k] = ALLOY_PX[i].v;
    }
    al_fit(p);
    return 0;
}

/* the EDIT page leaves out what an empty slot (and a module's unused fourth setting) holds: its settings (id: a VF id or a plain one). The edits stay. (edit.c ed_eng_skip) */
__attribute__((minsize)) uint32_t alloy_hidden(const track_t *t, uint32_t id)
{
    uint32_t s, f;
    if (IS_VF(id)) {
        const uint32_t k = VFK(id);
        if (k >= FX_ALCV && k <= FX_ALCVEND)
            return al_mod_of(t, k - FX_ALCV) != ALM_TABLE;                /* (a TABLE's only) */
        if (k >= FX_ALUN && k <= FX_ALUSEND)
            return al_mod_of(t, (k - FX_ALUN) & 7u) != ALM_TABLE;
        if (k >= FX_ALT && k <= FX_ALTEND) {                          /* tuning: for the sources that take it, WAVE for a stack */
            const uint32_t m = al_mod_of(t, (k - FX_ALT) / 4u);
            return !(AL_SRC(m) && m != ALM_NOISE) || ((k - FX_ALT) % 4u == 3u && m != ALM_SAWS && m != ALM_TABLE);
        }
        if (k < FX_ALB || k >= FX_ALB + 56u)
            return 0;
        s = (k - FX_ALB) / 7u, f = (k - FX_ALB) % 7u;
        if (f == ALF_MOD)
            return 0;
    } else if (id >= P_E0 && id < P_E0 + 8u) {
        s = id - P_E0, f = ALF_AMT;
    } else {
        return 0;
    }
    return (f >= ALF_S1 && al_mod_of(t, s) == ALM_OFF) || (f >= ALF_S1 && al_fdesc(t, FX_ALB + 7u * s + f) == &AL_F[15]);   /* (an empty slot keeps its MODULE, ROUTE and AMOUNT: its page is always there) */
}
/* the SLOTS grid's view of slot s (docs/ALLOY-SLOTS-PAGE-SPEC.md), packed: bits 0..1 the kind (0 empty, 1 a source, 2 a processor), bit 2 the bus (0 A, 1 B), bits 3..4 a source's join (0 ADD,
 * 1 MULT, 2 FM), bit 5 DEAD: a processor with no source before it on its bus (it changes only its own bus and only what slots before it put there, so it does nothing) */
__attribute__((minsize)) uint32_t alloy_slot_info(const track_t *t, uint32_t s)
{
    const uint32_t m = al_mod_of(t, s), r = (uint32_t)fmx_get(t->p, AL_FLD(s, ALF_ROUTE)), b = r & 1u;
    uint32_t i, dead = 1;
    if (!m)
        return 0;
    if (AL_SRC(m))
        return 1u | b << 2 | (((r >> 1) & 3u) % 3u) << 3;
    for (i = 0; i < s; i++)
        if (AL_SRC(al_mod_of(t, i)) && ((uint32_t)fmx_get(t->p, AL_FLD(i, ALF_ROUTE)) & 1u) == b)
            dead = 0;
    return 2u | b << 2 | dead << 5;
}
/* the sound assistant's slot-aware moves (tools/assistant/words.json, "AL_*"; edit.c as_run): code 0 the first filter's cutoff (a FILTER or LADDER; with none the part's filter), 1 its RES (else the
 * part's), 2 the first DRIVE, FOLD or TUBE amount (else the part's drive), 3 the first SAWS' SPREAD, 4 its SIDES, 5 its DRIFT, 6 the first FM's INDEX, 7 the first HIPASS's frequency, 8 the first CRUSH's bits */
__attribute__((minsize)) uint32_t alloy_target(const track_t *t, uint32_t code)
{
    uint32_t s;
    for (s = 0; s < 8u; s++) {
        const uint32_t m = al_mod_of(t, s), b = P_COUNT + FX_ALB + 7u * s;
        switch (code) {
        case 0: case 1: if (m == ALM_FILTER || m == ALM_LADDER) return code ? b + ALF_S1 : P_E0 + s; break;
        case 2: if (m == ALM_DRIVE || m == ALM_FOLD || m == ALM_TUBE) return P_E0 + s; break;
        case 3: case 4: case 5: if (m == ALM_SAWS) return b + ALF_S2 + (code - 3u); break;
        case 6: if (m == ALM_FM) return b + ALF_S1; break;
        case 7: if (m == ALM_HIPASS) return P_E0 + s; break;
        case 8: if (m == ALM_CRUSH) return P_E0 + s; break;
        default: return 0xFFFFu;
        }
    }
    return code == 0u ? P_FCUT : code == 1u ? P_FRES : code == 2u ? P_FDRV : 0xFFFFu;
}
/* a number that changes when the slots' modules do (edit.c's count of the rows is kept until it changes) */
__attribute__((minsize)) uint32_t alloy_sig(const track_t *t)
{
    uint32_t s, h = 0;
    for (s = 0; s < 8u; s++)
        h = h * 31u + al_mod_of(t, s);
    return h;
}
/* (2026-12-14) the SLOTS grid (view.c vw_sl_grid, edit.c synth_edit_slotcell) shows the 8 slots' settings; these rows are the pages after it: MOD TO, then RANDOM */
static const sound_row_t ALLOY_ROWS[] = {
    {"MOD TO", {VF(FX_ALX), VF(FX_ALX + 1), VF(FX_ALX + 2)}, {0, 0, 0}},
    {"MOD TO", {VF(FX_ALX + 3), 0xFF, 0xFF}, {0, 0, 0}},
    {"MOD TO", {VF(FX_ALX5), VF(FX_ALX5 + 1), VF(FX_ALX5 + 2)}, {0, 0, 0}},
    {"MOD TO", {VF(FX_ALX5 + 3), 0xFF, 0xFF}, {0, 0, 0}},
    {"RANDOM", {VF(FX_ALEG), VF(FX_ALY), VF(FX_ALMV)}, {0, 0, 0}},                /* (2026-12-16: what is turned most, together: ENGINE TYPE MOVE MODE; then AMOUNT WEIGHT SIZE VOICES; then COST LEFT SEED SEED 2. OCT+ on this page rolls) */
    {"RANDOM", {VF(FX_ALMD), VF(FX_ALMA), VF(FX_ALWT)}, {0, 0, 0}},
    {"RANDOM", {0x100u + P_ALSZ, VF(FX_ALV), VF(FX_ALC)}, {0, 0, 0}},
    {"RANDOM", {VF(FX_ALL), 0x100u + P_ALSD, 0x100u + P_ALSH}, {0, 0, 0}},
};

static const engine_t ENG_ALLOY = {
    .rows = ALLOY_ROWS,
    .nrows = (uint8_t)(sizeof ALLOY_ROWS / sizeof ALLOY_ROWS[0]),
    .name = "ALLOY",
    .page_title = {"SLOTS", "AMOUNTS"},
    .edit = {
        {"AMT 1", F_PCT, 0, 0, 127, 127, 0}, {"AMT 2", F_PCT, 0, 0, 127, 0, 0}, {"AMT 3", F_PCT, 0, 0, 127, 0, 0}, {"AMT 4", F_PCT, 0, 0, 127, 0, 0},
        {"AMT 5", F_PCT, 0, 0, 127, 64, 0}, {"AMT 6", F_PCT, 0, 0, 127, 64, 0}, {"AMT 7", F_PCT, 0, 0, 127, 64, 0}, {"AMT 8", F_PCT, 0, 0, 127, 64, 0},
    },
    .desc = al_desc,
    .fdesc = al_fdesc,
    .onput = al_onput,
    .modx = al_modx,
    .modx_name = al_modx_name,
    .pset = al_pset,
    .pk = ALLOY_PK,
    .pool = PKP_RES,
    .npresets = ALLOY_NP,
    .ptype = ALLOY_PT,
    .trim = ALLOY_TRIM,
    .poly = 6,
    .block = al_block,
    .note_on = al_note_on,
    .render = al_render,
    .knob = {P_E4, P_E5, P_E6, P_E7},
};
