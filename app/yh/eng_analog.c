/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * From Clipper (isod89/clipper-fm1 fbd8434, firmware/src/eng_analog.c, GPL-3.0-only). Modifications (chord-harp
 * fork, 2026-10-30): Yehnah's engine_t (named fields), each preset's type and level trim (Clipper's
 * preset_trim_clipper.h), an INIT preset (the EDIT defaults, dry). */
/* ANALOG: two band-limited oscillators (saw / square / tri / sine / PWM),
 * noise, drive and a trapezoidal low-pass. */
#include "eng_fmini_filter.h"           /* the ladder's laws (also FMINI's): FMINI_K FMINI_TRIM for the MOOG model's resonance */
static const char *const N_ANALOG_WAVE[] = {"SAW", "SQR", "TRI", "SIN", "PWM"};

/* (2026-12-02) a FILTER envelope of its own (A D S R, the engine's: the ADSR stays the amplitude), the SUB oscillator (a square an
 * octave below OSC 1): a preset's, in the packed slots pset fills from ANALOG_X (P_LN2: A, D; P_LN3: S, R; P_LN4: bit 0 the filter
 * envelope on, bits 8..14 the SUB level; all 0 = as before). Voice state: an_fl (Q24) and an_fst (1 attack 2 decay 3 release). */
static int32_t an_fl[NPART][NVOICE];
static uint8_t an_fst[NPART][NVOICE];

static void analog_note_on(track_t *t, voice_t *v)
{
    if (!v->env && !v->env_out)
        v->ph[0] = v->ph[2] = 0;                                 /* a fresh note: from phase 0 (an 808 starts the same every time) */
    v->ph[1] = v->ph[0] + 0x40000000u;
    an_fl[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE] = 0;     /* the filter envelope: its attack */
    an_fst[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE] = 1;
    v->s[0] = v->s[1] = 0;                            /* filter */
    v->s[7] = 0;                                      /* (SYNC: the step of OSC 2 at the last reset) */
    v->s[3] = v->s[4] = v->s[5] = v->s[6] = 0;        /* (MOOG: the ladder's four stages) */
    if (!v->s[2])
        v->s[2] = 0x1234567 + (int32_t)v->age;        /* noise state */
}

/* (2026-11-18, fix B) 4-point polyBLEP: the residual of the cubic B-spline step (support 2 samples each side of the step, the
 * integral of dsp.c's 2-point triangle kernel's successor); 2 R(u) in Q15 (saw -= it), u the distance in samples after the step:
 *   0 <= u < 1: -1 + 4u/3 - 2u^3/3 + u^4/4      1 <= u < 2: -(2 - u)^4 / 12      before the step: minus the same at |u| */
static __attribute__((noinline)) int32_t an_b4(int32_t x)                /* x = u in Q15, 0 .. 65535 */
{
    int32_t x2, x3, x4;
    if (x < 32768) {
        x2 = (x * x) >> 15, x3 = (x2 * x) >> 15, x4 = (x2 * x2) >> 15;
        return -32768 + ((x * 43691) >> 15) - ((x3 * 21845) >> 15) + (x4 >> 2);
    }
    x = 65536 - x;
    if (x < 0)
        x = 0;
    x2 = (x * x) >> 15, x4 = (x2 * x2) >> 15;
    return -((x4 * 2731) >> 15);
}
static inline int32_t an_blep(uint32_t ph, uint32_t inc)
{
    uint32_t d = inc >> 15;
    if (!d)
        return 0;
    if (ph < (inc << 1))
        return an_b4((int32_t)(ph / d));
    if (ph > 0xFFFFFFFFu - (inc << 1))
        return -an_b4((int32_t)((0xFFFFFFFFu - ph) / d));
    return 0;
}
static inline int32_t an_saw(uint32_t ph, uint32_t inc)
{
    return ((int32_t)(ph >> 16) - 32768) - an_blep(ph, inc);
}
static inline int32_t an_pulse(uint32_t ph, uint32_t inc, uint32_t pw)
{
    return (an_saw(ph, inc) - an_saw(ph + pw, inc)) >> 1;
}

/* one oscillator of wave w (0 SAW 1 SQR 2 TRI 3 SIN 4 PWM); inc 0: the plain (naive) value, for the SYNC step */
static inline int32_t an_osc(uint32_t w, uint32_t ph, uint32_t inc, uint32_t pw)
{
    switch (w) {
    case 1: return an_pulse(ph, inc, 0x80000000u);
    case 2: return osc_tri_bl(ph, inc);               /* (Clipper 0.2: band-limited, dsp.c osc_tri_bl) */
    case 3: return osc_sine(ph);
    case 4: return an_pulse(ph, inc, pw);
    default: return an_saw(ph, inc);
    }
}
static const int8_t AN_RNG[8] = {0, -12, 5, 7, 12, 19, 24, -5};   /* OSC 2's RANGE: semitones from OSC 1 (FX_A_RNG) */

/* OSC 2's RANGE (bits 0..2, AN_RNG) and WAVE 2 (bits 3..5, 0 = as OSC 1) a preset sets: pset clears the packed extras after the
 * preset's own XP is applied, so these come from here, a preset by its position (the 2026-12-02 iconic-sound presets; the rest 0) */
static const uint8_t ANALOG_O2[ANALOG_NP] = {[43] = 5 | (4 << 3), [44] = 3 | (4 << 3), [37] = 4, [38] = 1 | (2 << 3), [39] = 1, [40] = 5 << 3, [41] = 4, [26] = 4};   /* PROTOVISION BASS: +1 oct saw; PROTO OPT 1: -1 oct square; NIGHTCALL BASS: -1 oct saw; NIGHTCALL PAD: PWM 2nd osc */

typedef struct { uint8_t sub, on, a, d, s, r; int8_t pmo, pme; uint8_t ring; int8_t pwm; } an_x_t;     /* SUB level; the filter envelope: on, A D S R (0..127); POLY MOD: OSC 2 > OSC 1 FM, the filter envelope > OSC 1 pitch */
static const an_x_t ANALOG_X[ANALOG_NP] = {
    [39] = {0, 1, 0, 105, 30, 40},      /* NIGHTCALL BASS: the filter decays over seconds, the notes hold */
    [40] = {0, 1, 30, 118, 20, 60},     /* NIGHTCALL PAD: the slow filter bloom */
    [41] = {50, 1, 0, 70, 10, 30},      /* PROTO SUB BASS: PROTOVISION BASS + a SUB, a filter pluck of its own, a little drift */
    [42] = {0, 1, 0, 60, 0, 30, 0, 30}, /* POLY ZAP: the filter envelope also drops OSC 1's pitch */
    [43] = {0, 0, 0, 0, 0, 0, 45, 0},   /* POLY BELL: OSC 2 (a sine, +19) frequency-modulates OSC 1 (a sine), silent itself */
    [44] = {0, 0, 0, 0, 0, 0, 0, 0, 110, 0},   /* RING BELL: OSC 1 x OSC 2 (sines, a fifth apart), OSC 2 itself silent */
    [45] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 40},    /* PWM PAD: OSC 2 sweeps OSC 1's pulse width */
    [4] = {0, 1, 0, 40, 0, 20},   /* ACID 303 (the preset review, 2026-12-02) */
    [6] = {60, 0, 0, 0, 0, 0},   /* REESE (the preset review, 2026-12-02) */
    [7] = {50, 0, 0, 0, 0, 0},   /* WOBBLE (the preset review, 2026-12-02) */
    [8] = {40, 0, 0, 0, 0, 0},   /* FUNK BASS (the preset review, 2026-12-02) */
    [10] = {0, 1, 0, 45, 0, 40, 0, 30},   /* TRAP PLUCK (the preset review, 2026-12-02) */
    [11] = {0, 1, 40, 70, 60, 40},   /* SYN BRASS (the preset review, 2026-12-02) */
    [13] = {0, 1, 70, 90, 80, 60},   /* WARM PAD (the preset review, 2026-12-02) */
    [18] = {45, 0, 0, 0, 0, 0},   /* MONO BASS (the preset review, 2026-12-02) */
    [19] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 40},   /* PWM LEAD (the preset review, 2026-12-02) */
    [20] = {0, 0, 0, 0, 0, 0, 0, 0, 30},   /* SINE PAD (the preset review, 2026-12-02) */
    [21] = {40, 0, 0, 0, 0, 0},   /* MINI BASS (the preset review, 2026-12-02) */
    [22] = {30, 0, 0, 0, 0, 0},   /* MINI LEAD (the preset review, 2026-12-02) */
    [23] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 40},   /* JUNO PAD (the preset review, 2026-12-02) */
    [24] = {0, 1, 35, 80, 70, 40},   /* OBX BRASS (the preset review, 2026-12-02) */
    [25] = {45, 0, 0, 0, 0, 0},   /* TAURUS (the preset review, 2026-12-02) */
    [26] = {0, 0, 0, 0, 0, 0, 20},   /* PROPH LEAD (the preset review, 2026-12-02) */
    [27] = {0, 1, 0, 55, 0, 30},   /* UNI STAB (the preset review, 2026-12-02) */
    [28] = {0, 1, 0, 55, 0, 40, 0, 20},   /* SQR PLUCK (the preset review, 2026-12-02) */
    [29] = {45, 0, 0, 0, 0, 0},   /* DYN BASS (the preset review, 2026-12-02) */
    [33] = {0, 1, 10, 70, 60, 40},   /* JUMP BRASS (the preset review, 2026-12-02) */
};

/* (2026-11-11) the packed extras start clear (OSC 2 as before: same wave, no offset, no sync, PW from SHAPE only) */
static uint32_t analog_pset(int16_t *p, uint32_t pi)
{
    uint32_t i;
    for (i = P_LN0; i <= P_LN6; i++)
        p[i] = 0;
    fmx_set(p, FX_A_PW, 0);
    fmx_set(p, FX_A_PWM, 0);
    fmx_set(p, FX_TU, 0);                                        /* (the poly mod's signed ENV>F1: 0 = off, not the cleared -64) */
    if (pi < ANALOG_NP) {
        fmx_set(p, FX_A_RNG, ANALOG_O2[pi] & 7);
        fmx_set(p, FX_A_WAV, (ANALOG_O2[pi] >> 3) & 7);
        p[P_LN2] = (int16_t)(ANALOG_X[pi].a | (ANALOG_X[pi].d << 8));
        p[P_LN3] = (int16_t)(ANALOG_X[pi].s | (ANALOG_X[pi].r << 8));
        p[P_LN4] = (int16_t)(ANALOG_X[pi].on | (ANALOG_X[pi].sub << 8));
        fmx_set(p, FX_MM, ANALOG_X[pi].pmo);
        fmx_set(p, FX_TU, ANALOG_X[pi].pme);
        fmx_set(p, FX_A_RING, ANALOG_X[pi].ring);
        fmx_set(p, FX_A_PWM, ANALOG_X[pi].pwm);
    }
    return 0;
}

/* the filter envelope (the same laws as env_tick's): from the ADSR's Q15, or the ADSR itself when the preset has none */
static int32_t analog_fenv(track_t *t, voice_t *v, int32_t adsr)
{
    const int16_t *p = t->p;
    int32_t *l = &an_fl[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE];
    uint8_t *st = &an_fst[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE];
    if (!(p[P_LN4] & 1))
        return adsr;
    if (!v->gate && *st < 3)
        *st = 3;
    switch (*st) {
    case 1:
        *l += (int32_t)ENV_LIN[p[P_LN2] & 127];
        if (*l >= (1 << 24)) {
            *l = 1 << 24;
            *st = 2;
        }
        break;
    case 2:
        *l += mulq16(((int32_t)(p[P_LN3] & 127) << 17) - *l, ENV_EXP[(p[P_LN2] >> 8) & 127]);
        break;
    default:
        *l -= mulq16(*l, ENV_EXP[(p[P_LN3] >> 8) & 127]);
    }
    return *l >> 9;
}

static void analog_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t wave = (uint32_t)p[P_E0], i;
    int32_t det = p[P_E1], mix = p[P_E2], noise = p[P_E3];
    int32_t st = AN_RNG[fmx_get(p, FX_A_RNG) & 7], pwo = fmx_get(p, FX_A_PW), sync = (int32_t)fmx_get(p, FX_A_SYN);
    uint32_t wave2 = fmx_get(p, FX_A_WAV) ? (uint32_t)fmx_get(p, FX_A_WAV) - 1u : wave;
    int32_t cut = (p[P_E4] << 8) + m->cutoff + (p[P_E7] * (v->pitch16 - 60 * 16) >> 4);
    fmod_t fm;                                                   /* Clipper: the filter MODEL (P_FMODEL, dsp.c) */
    int32_t model = fm_model(t);
    int32_t drive = 32768 + p[P_E6] * 768;                       /* 1x .. 4x */
    int32_t dw = p[P_E6] * 258;                                  /* DRV: dry -> driven (a clean range low) */
    uint32_t inc1 = m->inc;
    int32_t pmo = fmx_get(p, FX_MM), pme = fmx_get(p, FX_TU);   /* POLY MOD: OSC 2 > OSC 1's step (FM), the filter envelope > OSC 1's pitch
                                                         * (FMINI's MIX and TUNE ids, in the slots ANALOG leaves free: core.h has no byte left for new ones) */
    int32_t fa = 0, rmv = fmx_get(p, FX_A_RING), pwm = fmx_get(p, FX_A_PWM);
    /* DTN in cents: whole 1/16 semitones from the table, the rest as a fine factor */
    int32_t d16 = det * 16 / 100 + st * 16, rem = det * 16 - (det * 16 / 100) * 100;            /* rem: 1/1600 semitone */
    uint32_t inc2 = pitch_inc(clamp(m->pitch16 + d16, 0, 2047));
    inc2 += (uint32_t)((int32_t)(inc2 >> 12) * (rem * 2367 / 16000));
    int32_t psh = m->shape - (64 << 8);
    uint32_t pw, pw2;
    int32_t m2 = mix * 258, m1 = 32767 - m2;                    /* osc mix Q15 */
    int32_t nz = noise * 200, drv = p[P_E6];
    int32_t mg = 4096;                                           /* MOOG: the passband gain, Q12 */
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1];                  /* state in locals: out[] may alias v->s[] */
    int32_t sv[2] = {v->s[0], v->s[1]}, nst = v->s[2];
    int32_t ls[4] = {v->s[3], v->s[4], v->s[5], v->s[6]};      /* (MOOG's stages, in locals too) */
    int32_t dstep = v->s[7];                                   /* SYNC: OSC 2's step (value after the reset - before) of the reset in reach */
    uint32_t sy = sync && m2;
    int32_t sublv = ((int32_t)p[P_LN4] >> 8 & 127) * 200;      /* the SUB's level, Q15 (0 = off) */
    uint32_t ph2 = v->ph[2], inc3 = inc1 >> 1;
    int32_t own2 = wave2 == 0 ? -65536 : (wave2 == 1 || wave2 == 4) ? -32768 : 0;   /* the step a wrap of OSC 2's wave has (an_blep) */
    fmod_coef(&fm, model, cut, p[P_E5]);
    if (model == FM_MOOG) {   /* (2026-11-18) RES on FMINI's law: it sings from ~80 % of the knob (was the last 5 detents) and the
                           * passband keeps FMINI's loss (-1.4 dB at most; the plain ladder lost 4.5 dB) */
        int32_t ri = clamp(p[P_E5], 0, 127), kq = (int32_t)(((uint32_t)FMINI_K[ri] * 22453u) >> 14);   /* FMINI's k x 4 / its singing k */
        fm.lad.k = kq;
        fm.lad.inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + mul_sh(kq, fm.lad.G4, 12)));
        mg = (4096 + kq) * (int32_t)FMINI_TRIM[ri] / (4096 + (kq >> 1));
    }
    pw = 0x80000000u + (uint32_t)(clamp(psh, -(63 << 8), 63 << 8) << 15);              /* OSC 1's PW: SHAPE */
    if (pwo) {   /* OSC 2's: SHAPE + the PW row (2026-12-06: the row was +-12 % of the cycle and sounded the same either side; now up to ~48 %, as PROPHET's: no preset sets it) */
        int64_t o = ((int64_t)clamp(psh, -(63 << 8), 63 << 8) << 15) + ((int64_t)pwo << 25);
        pw2 = 0x80000000u + (uint32_t)(int32_t)(o < -2061584302LL ? -2061584302LL : o > 2061584302LL ? 2061584302LL : o);
    } else
        pw2 = pw;
    if (pme)                                                     /* the filter envelope (m->envq15) moves OSC 1's pitch: +-31 semitones */
        inc1 = pitch_inc(clamp(m->pitch16 + ((m->envq15 * pme) >> 12), 0, 2047));
    if (pmo)
        fa = (int32_t)(inc1 >> 8) * pmo;                         /* x b / 2^14: up to +-1 x the step at 127 */
    if (det == 0 && st == 0)
        inc2 = inc1;
    for (i = 0; i < n; i++) {
        int32_t a, b = 0, s;
        if (m2 || pmo || rmv || pwm)
            b = an_osc(wave2, ph1, inc2, pw2);
        if (pwm) {   /* OSC 2 > PW: OSC 1's pulse width moves with OSC 2 (kept short of the edges) */
            int32_t off = (int32_t)(pw - 0x80000000u) + (int32_t)((uint32_t)yh_l(b, pwm) << 9);
            a = an_osc(wave, ph0, inc1, 0x80000000u + (uint32_t)clamp(off, -(63 << 23), 63 << 23));
        } else
            a = an_osc(wave, ph0, inc1, pw);
        if (sy) {   /* the BLEP of the reset: OSC 2 jumps by dstep when OSC 1 wraps, 2 samples before .. 2 after it */
            uint32_t d1 = inc1 >> 15;
            if (d1) {
                if (ph0 > 0xFFFFFFFFu - (inc1 << 1)) {          /* the wrap is ahead, t samples (Q15): OSC 2's phase there is ph1 + t inc2 */
                    uint32_t t = (0xFFFFFFFFu - ph0) / d1;
                    uint32_t pz = ph1 + (uint32_t)(yh_ul(t, inc2) >> 15); /* (CHRYSALITH: yh_l, CPU.md) */
                    dstep = an_osc(wave2, 0, 0, pw) - an_osc(wave2, pz, 0, pw);
                    b -= (int32_t)(yh_l(dstep, an_b4((int32_t)t)) >> 16);   /* R(-t) = -R(t) = -b4 / 2 */
                } else if (ph0 < (inc1 << 1)) {                 /* the wrap was ph0 / inc1 samples ago */
                    b += (int32_t)(yh_l(dstep - own2, an_b4((int32_t)(ph0 / d1))) >> 16);   /* (OSC 2's own wrap residual, keyed on its phase near 0, already did the step of its own wrap) */
                }
            }
        }
        {
            uint32_t o0 = ph0;
            ph0 += inc1;
            if (fa)
                ph0 += (uint32_t)(int32_t)(yh_l(b, fa) >> 14);
            ph1 += inc2;
            if (sync && ph0 < o0)                     /* (SOUND > OSC 2 SYNC) osc 2 restarts with osc 1: at the wrap's time inside the sample */
                ph1 = (uint32_t)(yh_ul(ph0, inc2) / inc1); /* (CHRYSALITH: yh_l, CPU.md) */
        }
        s = m2 ? mulq15(a, m1) + mulq15(b, m2) : a;  /* (MIX 0, the 808s and subs: one oscillator) */
        if (rmv)                                      /* RING MOD: OSC 1 x OSC 2, on top of the mix */
            s += mulq15(mulq15(a, b), rmv << 8);
        if (sublv) {
            s += mulq15(an_pulse(ph2, inc3, 0x80000000u), sublv);
            ph2 += inc3;
        }
        if (nz)
            s += mulq15((int32_t)(noise32(&nst) >> 17) - 16384, nz);
        if (drv)                                      /* pre-shifts: drive is up to 4x, no overflow */
            s += mulq15(softclip(((s >> 2) * (drive >> 2)) >> 11) - s, dw);
        {   /* filter: linear up to half scale, then a soft knee (only resonance peaks saturate) */
            int32_t y = model == FM_SVF ? tsvf_lp(&fm.sv, s >> 1, &sv[0], &sv[1]) : fmod_tick(&fm, mg == 4096 ? s : (int32_t)(yh_l(s, mg) >> 12), sv, ls); /* (CHRYSALITH: yh_l, CPU.md) */
            int32_t a = y < 0 ? -y : y;
            if (a > 16000) {
                a = 16000 + (softclip((a - 16000) * 2) >> 1);
                y = y < 0 ? -a : a;
            }
            s = y << 1;
        }
        out[i] += mulq15(mulq15(s, amp_at(m, i)), VOICE_FS) << 1;
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[7] = dstep;
    v->s[0] = sv[0];
    v->s[1] = sv[1];
    v->s[3] = ls[0], v->s[4] = ls[1], v->s[5] = ls[2], v->s[6] = ls[3];
    v->s[2] = nst;
}

#if YEHNAH_PACK_SRC   /* the plain table: the source of the packed one (preset_pack.h: tools/gen_presets.py via tests/pack_test.c; edit this, then repack) */
static const preset_src_t ANALOG_PRESETS[] = {
    /* SLOOP hip-hop / drum & bass bank. {WAVE, DTN, MIX, NOIS, CUT, RES, DRV, KTR}, {A D S R}, fenv, mono */
    /* 808s: a sine that decays (SUS 0) with a little pitch drop (ENV -> PITCH) and slides (GLIDE, legato) */
    {"808 BOOM", {3, 0, 0, 0, 127, 0, 48, 0}, {0, 112, 0, 52}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 59, P_GLMODE + 1, 1, P_ED_PIT + 1, 18, P_TRANS + 1, -24)},
    {"808 DIRTY", {3, 0, 0, 0, 96, 12, 118, 30}, {0, 108, 0, 46}, 0, 1, FX(24, 0, 0, 0), XP(P_GLIDE + 1, 56, P_GLMODE + 1, 1, P_ED_PIT + 1, 24, P_TRANS + 1, -24)},
    {"SUB BASS", {3, 0, 0, 0, 127, 0, 10, 0}, {0, 60, 118, 24}, 0, 1, FX(0, 0, 0, 0), XP(P_GLIDE + 1, 40, P_TRANS + 1, -24)},
    {"808 SLIDE", {3, 0, 0, 0, 127, 0, 72, 0}, {0, 118, 0, 60}, 0, 1, FX(30, 0, 0, 0), XP(P_GLIDE + 1, 82, P_GLMODE + 1, 1, P_ED_PIT + 1, 12, P_TRANS + 1, -24)},
    /* acid: one saw, high resonance, the envelope on the filter, slides where notes overlap */
    {"ACID 303", {0, 0, 0, 0, 36, 112, 44, 64}, {0, 56, 24, 20}, 52, 1, FX(28, 0, 22, 10), XP(P_GLIDE + 1, 34, P_GLMODE + 1, 1, P_TRANS + 1, -12)},
    /* plugg / soft trap: a round triangle bass */
    {"PLUGG BASS", {2, 0, 0, 0, 92, 0, 30, 0}, {0, 96, 92, 34}, 0, 1, FX(0, 0, 0, 6), XP(P_GLIDE + 1, 52, P_GLMODE + 1, 1, P_TRANS + 1, -24)},
    /* drum & bass: two detuned saws, slowly moving filter */
    {"REESE", {0, 22, 64, 0, 56, 22, 36, 40}, {0, 70, 118, 28}, 0, 1, FX(0, 22, 0, 6), XP(P_LRATE + 1, 22, P_LD_FLT + 1, 10, P_TRANS + 1, -24)},
    {"WOBBLE", {0, 9, 64, 0, 38, 72, 62, 30}, {0, 64, 127, 22}, 0, 1, FX(10, 0, 0, 4), XP(P_LRATE + 1, 74, P_LD_FLT + 1, 40, P_TRANS + 1, -24)},
    /* west coast: a square bass that slides, the high sine-ish lead with a delayed vibrato */
    {"FUNK BASS", {1, 6, 50, 0, 50, 30, 22, 64}, {0, 55, 62, 20}, 30, 1, FX(0, 0, 0, 4), XP(P_GLIDE + 1, 50, P_GLMODE + 1, 1, P_TRANS + 1, -24)},
    {"G-FUNK LD", {2, 0, 0, 0, 92, 0, 10, 64}, {6, 70, 112, 46}, 0, 1, FX(0, 0, 28, 30),
     XP(P_GLIDE + 1, 74, P_LD_PIT + 1, 2, P_LRATE + 1, 89, P_LFADE + 1, 50)},
    {"TRAP PLUCK", {0, 8, 64, 0, 52, 35, 20, 64}, {0, 80, 24, 45}, 48, 0, FX(0, 15, 34, 26)},
    {"SYN BRASS", {0, 10, 64, 0, 45, 20, 16, 64}, {12, 70, 96, 35}, 34, 0, FX(0, 15, 12, 24)},
    /* trance / EDM: eight detuned saw voices on one note */
    {"SUPERSAW", {0, 14, 64, 0, 96, 12, 10, 64}, {4, 70, 112, 46}, 10, 1, FX(0, 20, 30, 36), XP(P_VOICE + 1, 3, P_DETUNE + 1, 64, P_GLIDE + 1, 30)},
    {"WARM PAD", {4, 12, 64, 6, 52, 8, 0, 32}, {75, 90, 115, 90}, 0, 0, FX(0, 55, 20, 55), XP(P_LRATE + 1, 30, P_LD_SHP + 1, 20)},
    {"DARK STR", {0, 18, 64, 0, 48, 6, 0, 32}, {60, 90, 118, 85}, 0, 0, FX(0, 50, 18, 60)},
    {"ATMOS PAD", {4, 25, 64, 20, 60, 15, 0, 32}, {90, 100, 120, 100}, 0, 0, FX(0, 60, 30, 75), XP(P_LRATE + 1, 18, P_LD_PIT + 1, 1)},
    /* SLOOP 2.5: a breathy pan flute, a fat mono lead, a classic mono bass */
    {"PAN FLUTE", {2, 0, 0, 30, 70, 10, 0, 64}, {14, 70, 110, 40}, 0, 1, FX(0, 10, 24, 45),
     XP(P_LD_PIT + 1, 1, P_LRATE + 1, 80, P_LFADE + 1, 70)},
    {"FAT LEAD", {0, 8, 64, 0, 70, 30, 30, 64}, {2, 70, 110, 30}, 30, 1, FX(0, 0, 26, 20), XP(P_GLIDE + 1, 40)},
    {"MONO BASS", {0, 4, 64, 0, 48, 36, 30, 64}, {0, 60, 70, 20}, 44, 1, FX(10, 0, 0, 4), XP(P_TRANS + 1, -24)},
    {"PWM LEAD", {4, 0, 0, 0, 80, 20, 10, 64}, {2, 70, 110, 30}, 0, 1, FX(0, 10, 26, 22),
     XP(P_LD_PIT + 1, 1, P_LRATE + 1, 80, P_LFADE + 1, 60, P_GLIDE + 1, 30)},
    {"SINE PAD", {3, 10, 64, 4, 90, 0, 0, 32}, {80, 90, 118, 90}, 0, 0, FX(0, 60, 20, 65)},
    /* Clipper 0.2: the 24 dB ladder (FX > FILTER > MODL = MOOG; in the groovebox that slot is the slicer's pattern,
     * its slicer off): a fat mono bass and a 70s lead */
    {"MINI BASS", {0, 6, 64, 0, 42, 60, 40, 64}, {0, 64, 70, 24}, 46, 1, FX(0, 0, 0, 4),
     XP(P_FMODEL + 1, FM_MOOG, P_GLIDE + 1, 26, P_TRANS + 1, -24)},
    {"MINI LEAD", {0, 9, 64, 0, 62, 80, 30, 64}, {2, 70, 110, 40}, 26, 1, FX(0, 0, 26, 24),
     XP(P_FMODEL + 1, FM_MOOG, P_GLIDE + 1, 36, P_LD_PIT + 1, 1, P_LRATE + 1, 82)},
    /* Clipper 0.3 */
    {"JUNO PAD", {4, 14, 64, 4, 62, 10, 0, 40}, {60, 100, 118, 88}, 8, 0, FX(0, 60, 20, 60), XP(P_LRATE + 1, 30, P_LD_SHP + 1, 30)},
    {"OBX BRASS", {0, 16, 64, 0, 50, 20, 10, 64}, {14, 74, 100, 40}, 34, 0, FX(0, 20, 10, 30), XP(P_VOICE + 1, V_PUNI2, P_DETUNE + 1, 50)},
    {"TAURUS", {0, 6, 64, 0, 40, 40, 50, 64}, {0, 80, 100, 30}, 30, 1, FX(0, 0, 0, 4),
     XP(P_FMODEL + 1, FM_MOOG, P_TRANS + 1, -24, P_GLIDE + 1, 20)},
    {"PROPH LEAD", {1, 10, 64, 0, 74, 40, 20, 64}, {2, 70, 110, 40}, 20, 1, FX(0, 10, 26, 24), XP(P_GLIDE + 1, 30, P_FMODEL + 1, FM_MOOG)},
    {"UNI STAB", {0, 20, 64, 0, 70, 30, 10, 64}, {0, 62, 20, 30}, 40, 0, FX(0, 10, 30, 30), XP(P_VOICE + 1, V_PUNI4, P_DETUNE + 1, 60)},
    {"SQR PLUCK", {1, 4, 64, 0, 48, 40, 0, 80}, {0, 70, 0, 50}, 50, 0, FX(0, 10, 30, 30)},
    {"DYN BASS", {0, 6, 64, 0, 40, 50, 30, 64}, {0, 64, 80, 24}, 30, 1, FX(0, 0, 0, 5),
     XP(P_VELF + 1, 40, P_TRANS + 1, -12, P_FMODEL + 1, FM_MOOG)},
    {"WAH LEAD", {0, 8, 64, 0, 60, 70, 20, 64}, {2, 70, 110, 40}, 0, 1, FX(0, 10, 26, 24),
     XP(P_MWDST + 1, MWD_WAH, P_LRATE + 1, 70, P_LD_FLT + 1, 20, P_GLIDE + 1, 30)},
    /* (Yehnah, 2026-11-12) synthwave / shoegaze, each brings an FX scene (engines.c PRESET_SCENE); not yet heard */
    {"NEON SAW", {0, 14, 64, 0, 90, 18, 12, 64}, {2, 70, 110, 46}, 12, 1, FX(0, 20, 50, 40), XP(P_VOICE + 1, 3, P_DETUNE + 1, 40, P_GLIDE + 1, 24)},
    {"GAZE FUZZ", {0, 14, 64, 0, 74, 20, 10, 64}, {50, 90, 115, 100}, 8, 0, FX(56, 30, 24, 70),
     XP(P_VOICE + 1, 3, P_DETUNE + 1, 80, P_DTYPE + 1, 6, P_DTONE + 1, -8)},
    /* iconic sounds (2026-12-01): built from what the artists / sources say; trims not levelled */
    {"JUMP BRASS", {0, 12, 64, 0, 60, 20, 20, 64}, {6, 80, 100, 40}, 34, 0, FX(0, 0, 10, 20)},
    {"DA FUNK LEAD", {0, 10, 64, 0, 70, 50, 90, 64}, {0, 70, 110, 30}, 30, 1, FX(20, 0, 0, 6)},
    {"FLAT BEAT", {1, 0, 0, 0, 34, 86, 40, 64}, {0, 60, 40, 14}, 60, 1, FX(0, 0, 0, 0), XP(P_TRANS + 1, -12)},
    {"BABY IM YOURS", {1, 3, 64, 0, 50, 20, 16, 64}, {0, 70, 70, 20}, 40, 1, FX(0, 0, 0, 4), XP(P_TRANS + 1, -12)},
    {"PROTOVISION BASS", {0, 15, 55, 0, 34, 50, 38, 80}, {0, 70, 25, 14}, 76, 1, FX(38, 25, 0, 0)},
    {"PROTO OPT 1", {0, 12, 55, 0, 34, 47, 45, 64}, {0, 30, 10, 10}, 80, 1, FX(45, 0, 0, 0)},
    {"NIGHTCALL BASS", {0, 6, 55, 0, 38, 40, 20, 64}, {0, 64, 127, 20}, 60, 1, FX(0, 0, 0, 0), XP(P_DRIFT + 1, 100)},
    {"NIGHTCALL PAD", {0, 12, 50, 0, 24, 20, 10, 64}, {10, 100, 100, 60}, 45, 0, FX(0, 60, 0, 30), XP(P_DRIFT + 1, 95)},
    {"PROTO SUB BASS", {0, 15, 55, 0, 34, 50, 38, 80}, {0, 70, 25, 14}, 76, 1, FX(38, 25, 0, 0), XP(P_DRIFT + 1, 105)},
    /* poly mod (2026-12-02): the Prophet-5's OSC B and filter envelope as modulators of OSC A */
    {"POLY ZAP", {0, 10, 40, 0, 70, 30, 20, 64}, {0, 60, 0, 30}, 0, 1, FX(12, 0, 14, 8)},
    {"POLY BELL", {3, 0, 0, 0, 127, 0, 0, 0}, {0, 75, 0, 45}, 0, 0, FX(0, 0, 0, 40)},
    {"RING BELL", {3, 0, 0, 0, 127, 0, 0, 0}, {0, 75, 0, 45}, 0, 0, FX(0, 0, 0, 40)},
    {"PWM PAD", {4, 6, 0, 0, 100, 10, 0, 0}, {40, 60, 100, 70}, 0, 0, FX(14, 0, 0, 20)},
    {"INIT", {0, 10, 64, 0, 90, 30, 0, 64}, {0, 64, 127, 30}, 0, 0, FX(0, 0, 0, 0)},   /* (chord-harp fork) the EDIT defaults, dry */
};
#endif
/* (chord-harp fork) each preset's sound type (ui.c PTYPE) and level trim (1/2 dB, P_TRIM: Clipper's
 * preset_trim_clipper.h, tools/level_presets.py over its whole mix) */
static const char ANALOG_PT[] = "BBBBBBBBBLURLPSPWLBLPBLPRBLKUBL" "LPRLBBBB" "BPB" "LL" "LP" "N";
_Static_assert(sizeof ANALOG_PT == ANALOG_NP + 1u, "a type a preset");
static const int8_t ANALOG_TRIM[] = {-9, -10, -10, -8, -4, -6, 3, 2, 6, -10, 7, 7, -18, -7, -4, -9, -7, -5, 4, -6, -23, 6, -8, -14, 8, 0, -4, 5, 9, 6, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
_Static_assert(sizeof ANALOG_TRIM == ANALOG_NP, "a trim a preset");
_Static_assert(ANALOG_NP <= 128u, "ANALOG's favourites");

/* (after Clipper 1.2) UNISON (voice.c unison_spread): both oscillators moved by r (Q32) of a turn of the note,
 * each by its share: as if started that much sooner (osc 2 took its phase from ph[0] before the spread: in phase) */
static void analog_spread(track_t *t, voice_t *v, uint32_t r)
{
    v->ph[0] += r;
    v->ph[1] += uni_turns(r, v->pitch16, t->p[P_E1] * 16 / 100);
}

/* (2026-11-11) the SOUND page's rows (core.h sound_row_t): the engine's eight settings, then params.c's generic rows */
static const sound_row_t ANALOG_ROWS[] = {
    {"OSC", {P_E0, P_E1, P_E2}, {0, 0, 0}},
    {"OSC 2", {VF(FX_A_RNG), VF(FX_A_WAV), VF(FX_A_SYN)}, {"RANGE", "WAVE 2", "SYNC"}},
    {"PW", {VF(FX_A_PW), 0xFF, 0xFF}, {0, 0, 0}},
    {"POLY MOD", {VF(FX_MM), VF(FX_TU), 0xFF}, {"OSC2>F1", "ENV>F1", ""}},
    {"RING PW", {VF(FX_A_RING), VF(FX_A_PWM), 0xFF}, {"RING", "OSC2>PW", ""}},
    {"NOISE", {P_E3, 0xFF, 0xFF}, {0, 0, 0}},
    {"FILTER", {P_FMODEL, P_E4, P_E5}, {0, 0, 0}},
    {"FLT KEY", {P_E6, P_E7, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_ANALOG = {
    .rows = ANALOG_ROWS,
    .nrows = (uint8_t)(sizeof ANALOG_ROWS / sizeof ANALOG_ROWS[0]),
    .name = "ANALOG",
    .pset = analog_pset,
    .page_title = {"OSC", "FLT"},
    .edit = {
        {"WAVE", F_ENUM, 0, 0, 4, 0, N_ANALOG_WAVE},
        {"DTN", F_INT, U_CT, 0, 127, 10, 0},
        {"MIX", F_PCT, 0, 0, 127, 64, 0},
        {"NOIS", F_PCT, 0, 0, 127, 0, 0},
        {"CUT", F_CUTOFF, 0, 0, 127, 90, 0},
        {"RES", F_PCT, 0, 0, 127, 30, 0},
        {"DRV", F_PCT, 0, 0, 127, 0, 0},
        {"KTR", F_PCT, 0, 0, 127, 64, 0},
    },
    .pk = ANALOG_PK,
    .pool = PKP_RES,
    .npresets = ANALOG_NP,
    .ptype = ANALOG_PT,
    .trim = ANALOG_TRIM,
    .fenv = analog_fenv,
    .note_on = analog_note_on,
    .render = analog_render,
    .knob = {P_E4, P_E5, P_ATK, P_REL},
    .keep = 0x03,            /* the filter */
};
