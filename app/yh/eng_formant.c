/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* VOICE: formant oscillator, sung vowels from the keyboard. 4 voices.
 * After D. H. Klatt, "Software for a cascade/parallel formant synthesizer",
 * JASA 67 (1980): a glottal source (derivative of a Rosenberg (1971) pulse,
 * no DC) into four two-pole resonators in cascade, F1 -> F2 -> F3 -> F4.
 * Design follows klattsch by Tony Gies (MIT, design reference only, no code
 * copied). Formant data from Klatt (1980) and Hillenbrand et al. (1995).
 *
 *   source  rising half-sine while opening (Tp), falling quarter-sine while
 *           closing (Tn), 0 while closed; the closure step goes through blep()
 *   BUZZ    open quotient 0.9 .. 0.35 and a one-pole spectral tilt
 *   BREATH  noise, louder while the glottis is open, mixed before the
 *           resonators; at the top the voicing fades out (whisper)
 *   F1..F4  y = A x + B y1 + C y2, C = -r^2, B = 2 r cos(2 pi F / FS),
 *           A = 1 - B - C (unity gain at DC), Q30 coefficients per block;
 *           F4 is fixed at 3300 Hz and moves only with SHIFT / key tracking
 *   PRES    out = y + k (y - y[-1]), a first-difference shelf; k follows BUZZ
 *
 * Voice state: ph[0] glottal phase, ph[1..2] F4 y1 / y2, s[0..5] F1..F3
 * y1 / y2, s[6] tilt, s[7] TALK progress (Q24, bits 0..24) and the note's
 * random vowel (bits 25..31). Formant key tracking is fixed at 30 / 127.
 *
 * (0.9.8) VOICE's glide an S-curve in pitch, as sung (glide_sung, fmt_sung). (The words, 0.8.5's sing.c, gone:
 * the chord-harp fork, 2026-11-02.) */
#define FMT_FOLOW 30
#ifndef VOICE_POLY
#define VOICE_POLY 8             /* engine_t.poly (chord-harp fork: a test build may set 6) */
#endif
#define FMT_TALK_MASK 0x01FFFFFF

/* formants (Hz) of A E I O U: adult male means, Hillenbrand et al., JASA 97
 * (1995) (/a/ hod, /E/ head, /i/ heed, /o/ hoed, /u/ who'd); bandwidths (Hz)
 * in the range of Klatt (1980) and of measured vowel bandwidths */
static const uint16_t VOWEL_F[5][3] = {
    {768, 1333, 2522}, {580, 1799, 2605}, {342, 2322, 3000}, {497, 910, 2459}, {378, 997, 2343},
};
static const uint8_t VOWEL_B[5][3] = {
    {90, 100, 160}, {70, 100, 170}, {50, 120, 200}, {70, 80, 150}, {60, 80, 150},
};

/* 2^(st16 / 192) in Q16 (st16 in 1/16 semitone), clamped to 1/16 .. 16.
 * Divisions by constants are written as multiplies: -Os keeps them as divides */
static uint32_t fmt_ratio(int32_t st16)
{
    int32_t o, k;
    uint32_t r;
    st16 = clamp(st16, -4 * 192, 4 * 192 - 1) + 4 * 192;   /* 0 .. 8 octaves */
    o = (st16 * 2731) >> 19;                            /* / 192, exact for 0 .. 1535 */
    k = st16 - o * 192;
    r = SL_RATIO[24 + (k >> 4)] + (((SL_RATIO[25 + (k >> 4)] - SL_RATIO[24 + (k >> 4)]) * (uint32_t)(k & 15)) >> 4);
    return o >= 4 ? r << (o - 4) : r >> (4 - o);
}

/* the three formants of vowel position pos (0..127 << 8, A E I O U), Hz * 16 */
static void vowel_at(int32_t pos, int32_t *f, int32_t *b)
{
    int32_t x = (clamp(pos, 0, 127 << 8) * 33027) >> 20, i = x >> 8, fr = x & 255, j;   /* * 4 / 127 */
    if (i >= 4) {
        i = 3;
        fr = 256;
    }
    for (j = 0; j < 3; j++) {
        f[j] = (VOWEL_F[i][j] << 4) + (((VOWEL_F[i + 1][j] - VOWEL_F[i][j]) * fr) >> 4);
        b[j] = (VOWEL_B[i][j] << 4) + (((VOWEL_B[i + 1][j] - VOWEL_B[i][j]) * fr) >> 4);
    }
}

/* (0.9.8) VOICE glides as a singer does: the glide's course (pitch_cur, linear in semitones: log frequency, its time
 * GLIDE's; with TIME's fraction carried, gacc) eased in and out, an S-curve (3u^2 - 2u^3 of the way from gfrom), so the
 * pitch leaves the note and lands on the next one gently. In 1/4096 semitone (1/16 st << 8: fmt_sung puts the fraction
 * in the fine tune, no 1/16 st staircase). The other engines: pitch_cur, as before (voice.c, untouched) */
static int32_t glide_sung(const voice_t *v)
{
    int32_t d = v->pitch16 - v->gfrom, u;
    if (!d || v->pitch_cur == v->pitch16)
        return v->pitch_cur << 8;
    u = ((((v->pitch_cur - v->gfrom) << 8) + (d > 0 ? v->gacc : -v->gacc)) << 4) / d;   /* Q12 (|d| < 2048) */
    if ((uint32_t)u > 4096u)                            /* (not this glide's: as it is) */
        return v->pitch_cur << 8;
    u = (((u * u) >> 12) * (3 * 4096 - 2 * u)) >> 12;
    return (v->gfrom << 8) + ((d * u) >> 4);
}
/* the phase increment of the pitch as sung: m's (voice.c: the glide's linear course and the rest) moved by the S-curve's
 * offset from that course; *p16 the pitch (1/16 st). Only while the voice glides (the renders' block header) */
static __attribute__((noinline)) uint32_t fmt_sung(const voice_t *v, const vmod_t *m, int32_t *p16)
{
    int32_t g = glide_sung(v) - (v->pitch_cur << 8), fine = m->fine + (((g & 255) * 237) >> 12);   /* (1/16 st: 14.8 / 4096) */
    uint32_t inc;
    *p16 = clamp(m->pitch16 + (g >> 8), 0, 2047);
    inc = pitch_inc(*p16);
    return fine ? inc + (uint32_t)((int32_t)(inc >> 12) * fine) : inc;
}

typedef struct { int32_t a, b, c; } fres_t;
/* (CHRYSALITH: the resonators' float state kept as its bits in the voice's int32 slots; 0 is 0.0) */
static inline float fmt_f(int32_t i)
{
    union { int32_t i; float f; } u;
    u.i = i;
    return u.f;
}
static inline int32_t fmt_i(float f)
{
    union { int32_t i; float f; } u;
    u.f = f;
    return u.i;
}
static int32_t formant_nz = 0x2545F491;                 /* breath noise, one xorshift for all voices */

/* Klatt resonator coefficients (Q30) for F, BW in Hz * 16 */
static void fres_coef(fres_t *r, uint32_t f16, uint32_t bw16)
{
    int32_t s = sine_i(f16 * 3044u);                    /* sin(pi F / FS), Q15 (2^32 / (2 FS) / 16) */
    int32_t x = (int32_t)(bw16 * 4781u);                /* pi BW / FS, Q30 (<= 0.2) */
    int32_t x2 = (int32_t)(yh_l(x, x) >> 30), x3 = (int32_t)(yh_l(x2, x) >> 30);   /* (CHRYSALITH: yh_l, CPU.md) */
    int32_t x4 = (int32_t)(yh_l(x3, x) >> 30);
    int32_t e = (1 << 30) - x + (x2 >> 1) - (int32_t)(yh_l(x3, 178956971) >> 30)   /* exp(-x): x^3 / 6, */
                + (int32_t)(yh_l(x4, 44739243) >> 30);                            /* x^4 / 24 */
    int32_t cs = (1 << 30) - 2 * s * s;                 /* cos(2 pi F / FS) = 1 - 2 sin^2, Q30 */
    r->b = (int32_t)(yh_l(e, cs) >> 29);               /* 2 r cos (CHRYSALITH: yh_l, CPU.md) */
    r->c = -(int32_t)(yh_l(e, e) >> 30);               /* -r^2 */
    r->a = (1 << 30) - r->b - r->c;
}

static void formant_note_on(track_t *t, voice_t *v)
{
    v->s[7] = (int32_t)((noise32(&formant_nz) >> 25) << 25);   /* TALK starts over; a random vowel (RAND) */
    if (!v->env && !v->env_out) {                       /* a fresh voice (not a retrigger): from rest */
        uint32_t i;
        v->ph[0] = 0;                                   /* the opening starts at zero: no click */
        v->ph[1] = v->ph[2] = 0;
        for (i = 0; i < 7u; i++)
            v->s[i] = 0;
    }
}

/* (2026-11-11) SOUND > RESON: F4 (2000 + 20 Hz x the value; 65 = the old 3300) and KEY TRK (30 / 127 as before) */
static uint32_t formant_pset(int16_t *p, uint32_t pi)
{
    uint32_t i;
    (void)pi;
    for (i = P_LN0; i <= P_LN6; i++)
        p[i] = 0;
    fmx_set(p, FX_F_F4, 65);
    fmx_set(p, FX_F_KT, FMT_FOLOW);
    return 0;
}

static void formant_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    fres_t r1, r2, r3, r4;
    int32_t fa[3], ba[3], fb[3], bb[3], k, j, buzz, oq, tilt, gv, gn, og, ogk;
    uint32_t inc = m->inc, i, te, tp, rp, rn, ratio, bws, f0;
    uint32_t ph = v->ph[0];
    /* (CHRYSALITH, 2026-11-24, the CPU: the resonators in float, their state the floats' bits in the same slots: in
     * Q30 they took 14 64-bit products a sample, out of line (CPU.md), ~14 % of a core a voice) */
    float y1 = fmt_f(v->s[0]), y2 = fmt_f(v->s[1]), y3 = fmt_f(v->s[2]), y4 = fmt_f(v->s[3]), y5 = fmt_f(v->s[4]);
    float y6 = fmt_f(v->s[5]), y7 = fmt_f((int32_t)v->ph[1]), y8 = fmt_f((int32_t)v->ph[2]);
    int32_t lp = v->s[6], nst = formant_nz;

    if (v->pitch_cur != v->pitch16) {                   /* (0.9.8) gliding: as sung, an S-curve */
        int32_t p16;
        inc = fmt_sung(v, m, &p16);
    }
    /* vowel: VOWEL -> VOWL2 over TALK after note-on; ENV / LFO -> FLT move both */
    k = 0;
    if (p[P_E2]) {
        uint32_t g = ((uint32_t)v->s[7] & FMT_TALK_MASK) + ENV_LIN[p[P_E2] & 127];
        g = g > (1u << 24) ? 1u << 24 : g;
        v->s[7] = (int32_t)(((uint32_t)v->s[7] & ~(uint32_t)FMT_TALK_MASK) | g);
        k = (int32_t)(g >> 9);                          /* Q15 */
        k = (k * (65536 - k)) >> 15;                    /* ease out: the mouth opens fast, then settles */
    }
    {   /* RAND: both vowels move towards this note's random vowel (0 = off, 127 = fully random) */
        int32_t rv = (int32_t)(((uint32_t)v->s[7] >> 25) << 8), v0 = p[P_E0] << 8, v1 = p[P_E1] << 8;
        v0 += ((rv - v0) * p[P_E7] * 258) >> 15;
        v1 += ((rv - v1) * p[P_E7] * 258) >> 15;
        vowel_at(v0 + m->cutoff, fa, ba);
        vowel_at(v1 + m->cutoff, fb, bb);
    }
    /* SHIFT (semitones) and FOLOW (key tracking around C4, fixed), one ratio for all four */
    ratio = fmt_ratio(p[P_E3] * 16 + (((int32_t)fmx_get(p, FX_F_KT) * (v->pitch_cur - 60 * 16) * 516) >> 16));   /* FOLOW / 127 */
    bws = fmt_ratio((64 - p[P_E6]) * 4);                /* Q: bandwidth x2.5 .. x0.4 */
    f0 = (uint32_t)(yh_ul(inc, 705600u) >> 32); /* (CHRYSALITH: yh_l, CPU.md) */   /* F0 in Hz * 16 */
    for (j = 0; j < 3; j++) {
        int32_t f = fa[j] + (((fb[j] - fa[j]) * k) >> 15), b = ba[j] + (((bb[j] - ba[j]) * k) >> 15);
        f = (int32_t)(yh_l(f, ratio) >> 16);
        b = (int32_t)(yh_l(yh_l(b, ratio) >> 16, bws) >> 16); /* (CHRYSALITH: yh_l, CPU.md) */
        if (j == 0 && (uint32_t)f < f0 + (f0 >> 4) && f > 0) {   /* sung high: F1 follows F0 (sopranos do), */
            b = (int32_t)(yh_l(b, (int32_t)(f0 + (f0 >> 4))) / f);   /* same Q: no boom on the fundamental */
            f = (int32_t)(f0 + (f0 >> 4));
        }
        fa[j] = clamp(f, 60 * 16, 7000 * 16);
        ba[j] = clamp(b, 20 * 16, 1500 * 16);
    }
    fres_coef(&r1, (uint32_t)fa[0], (uint32_t)ba[0]);
    fres_coef(&r2, (uint32_t)fa[1], (uint32_t)ba[1]);
    fres_coef(&r3, (uint32_t)fa[2], (uint32_t)ba[2]);
    fres_coef(&r4, (uint32_t)clamp((int32_t)(yh_ul((uint32_t)(2000 + 20 * fmx_get(p, FX_F_F4)) * 16u, ratio) >> 16), 60 * 16, 7000 * 16),
              (uint32_t)clamp((int32_t)(yh_ul(yh_ul(250u * 16u, ratio) >> 16, bws) >> 16), 20 * 16, 1500 * 16)); /* (CHRYSALITH: yh_l, CPU.md) */

    /* source: BUZZ (+ SHP modulation, + velocity) -> open quotient and tilt */
    buzz = clamp((p[P_E4] << 8) + m->shape - (64 << 8) + (v->vel - 96) * 40, 0, 127 << 8);
    oq = 58982 - ((buzz * 284) >> 8);                   /* Q16: 0.90 .. 0.35 */
    tilt = 2500 + ((buzz * 109) >> 8);                  /* one-pole coefficient Q14: dark .. open */
    te = (uint32_t)oq << 16;                            /* closure (end of the open phase) */
    tp = (te >> 8) * 166u;                              /* opening: 65 % of it, closing 35 % */
    rp = (1u << 30) / ((tp >> 16) | 1u);
    rn = (1u << 30) / (((te - tp) >> 16) | 1u);
    gv = 32767 - p[P_E5] * p[P_E5] * 2;                 /* BREATH: voicing fades at the top */
    gn = p[P_E5] * 258;                                 /* noise: Q15, up to 1.0 */
    og = 13000 - ((p[P_E6] - 64) * 50);                 /* output: narrower bands ring louder */
    og = (int32_t)(yh_l(og, fmt_ratio((60 * 16 - v->pitch_cur) / 4)) >> 16); /* (CHRYSALITH: yh_l, CPU.md) */   /* 1.5 dB / oct: low notes are sparse pulses */
    ogk = (og >> 2) * (4 + (buzz >> 10));               /* presence k = 1 .. 4.9 */
    const float c1a = (float)r1.a * (1.0f / 1073741824.0f), c1b = (float)r1.b * (1.0f / 1073741824.0f);
    const float c1c = (float)r1.c * (1.0f / 1073741824.0f), c2a = (float)r2.a * (1.0f / 1073741824.0f);
    const float c2b = (float)r2.b * (1.0f / 1073741824.0f), c2c = (float)r2.c * (1.0f / 1073741824.0f);
    const float c3a = (float)r3.a * (1.0f / 1073741824.0f), c3b = (float)r3.b * (1.0f / 1073741824.0f);
    const float c3c = (float)r3.c * (1.0f / 1073741824.0f), c4a = (float)r4.a * (1.0f / 1073741824.0f);
    const float c4b = (float)r4.b * (1.0f / 1073741824.0f), c4c = (float)r4.c * (1.0f / 1073741824.0f);
    const float ogf = (float)og, ogkf = (float)ogk;   /* (CHRYSALITH: the resonators in float) */

    for (i = 0; i < n; i++) {
        int32_t e, x, s;
        if (ph < tp)                                    /* opening: + sin(pi u) * Tn / Tp */
            e = (sine_i(((ph >> 16) * rp) << 1) * 17644) >> 15;
        else if (ph < te)                               /* closing: - sin(pi / 2 u) */
            e = -sine_i(((ph - tp) >> 16) * rn);
        else
            e = 0;
        e += blep(ph - te, inc) >> 1;                   /* the closure step, band-limited */
        lp += ((e - lp) * tilt) >> 14;
        x = (lp * gv) >> 15;
        if (gn) {
            int32_t nz = (((int32_t)(noise32(&nst) >> 16) - 32768) * gn) >> 15;
            x += ph < te ? nz : nz >> 1;                /* aspiration follows the glottal opening */
        }
        /* F1 -> F2 -> F3 -> F4 (CHRYSALITH: in float, the Q30 coefficients as they were; the signal x 64 inside
         * as before) */
        {
            float q = c1a * (float)(x << 6) + c1b * y1 + c1c * y2;
            y2 = y1;
            y1 = q;
            q = c2a * q + c2b * y3 + c2c * y4;
            y4 = y3;
            y3 = q;
            q = c3a * q + c3b * y5 + c3c * y6;
            y6 = y5;
            y5 = q;
            q = c4a * q + c4b * y7 + c4c * y8;
            y8 = y7;
            y7 = q < -268435456.0f ? -268435456.0f : q > 268435456.0f ? 268435456.0f : q;   /* (+-2^28, as before) */
            s = soft_knee(clamp((int32_t)((y7 * ogf + (y7 - y8) * ogkf) * (1.0f / 2097152.0f)), -200000, 200000), 24000);
        }
        ph += inc;
        out[i] += voice_amp(s, m, i) << 1;
    }
    v->ph[0] = ph;
    v->ph[1] = (uint32_t)fmt_i(y7);
    v->ph[2] = (uint32_t)fmt_i(y8);
    formant_nz = nst;
    v->s[0] = fmt_i(y1);
    v->s[1] = fmt_i(y2);
    v->s[2] = fmt_i(y3);
    v->s[3] = fmt_i(y4);
    v->s[4] = fmt_i(y5);
    v->s[5] = fmt_i(y6);
    v->s[6] = lp;
}

#if YEHNAH_PACK_SRC   /* the plain table: the source of the packed one (preset_pack.h: tools/gen_presets.py via tests/pack_test.c; edit this, then repack) */
static const preset_src_t FORMANT_PRESETS[] = {
    /* VOWEL VOWL2 TALK SHIFT | BUZZ BREATH Q RAND */
    {"CHOIR AAH", {0, 0, 0, 0, 40, 22, 60, 0}, {85, 90, 115, 95}, 0, 0, FX(0, 70, 15, 90), PAT(5)},
    {"VOX LEAD", {32, 0, 0, 2, 90, 8, 72, 0}, {6, 70, 105, 55}, 0, 1, FX(0, 20, 45, 40), PAT(4)},
    {"WOW BASS", {95, 0, 68, 0, 100, 0, 80, 0}, {0, 70, 70, 30}, 0, 1, FX(10, 0, 10, 10), PAT(8)},
    {"WHISPER", {0, 95, 88, 3, 50, 120, 50, 0}, {50, 90, 110, 90}, 0, 0, FX(0, 40, 30, 70), PAT(5)},
    /* (0.7.0) an OOH pad, a chant an octave down, a talk box lead */
    {"OOH PAD", {80, 100, 50, 0, 55, 25, 55, 0}, {70, 90, 115, 95}, 0, 0, FX(0, 60, 25, 85), PAT(5)},
    {"CHANT", {20, 60, 100, -12, 70, 15, 65, 10}, {30, 90, 110, 80}, 0, 0, FX(0, 30, 35, 75), PAT(5)},
    {"TALK BOX", {10, 110, 40, 0, 110, 4, 85, 0}, {2, 65, 95, 40}, 0, 1, FX(10, 10, 35, 30), PAT(4)},
    /* (chord-harp fork, appended) an airy choir (slow vowel drift), a male choir an octave down, a vocoder-ish chord
     * voice, a soft hum, a yodel-ish lead (TALK), a ghostly breath pad, a vowel bass */
    {"AIR CHOIR", {0, 80, 30, 0, 30, 60, 50, 10}, {100, 95, 120, 110}, 0, 0, FX(0, 70, 25, 100), PAT(5),
     XP(P_LRATE + 1, 10, P_LD_SHP + 1, 20)},
    {"MALE CHOIR", {20, 40, 20, -6, 50, 15, 60, 5}, {70, 90, 115, 95}, 0, 0, FX(0, 60, 20, 90), PAT(5),
     XP(P_TRANS + 1, -12)},
    {"VOCODER", {40, 90, 90, 0, 120, 5, 90, 0}, {2, 70, 110, 40}, 0, 0, FX(0, 30, 25, 40), PAT(6)},
    {"SOFT HUM", {85, 85, 0, 0, 40, 30, 45, 0}, {40, 90, 110, 80}, 0, 0, FX(0, 40, 20, 70), PAT(5)},
    {"YOI LEAD", {60, 10, 110, 0, 100, 5, 80, 0}, {4, 70, 100, 45}, 0, 1, FX(5, 10, 40, 35), PAT(4)},
    {"GHOST VOX", {0, 100, 60, 5, 20, 110, 40, 30}, {90, 100, 115, 110}, 0, 0, FX(0, 60, 50, 110), PAT(5)},
    {"VOWEL BASS", {95, 40, 50, -12, 110, 0, 75, 0}, {0, 70, 80, 30}, 0, 1, FX(10, 0, 10, 10), PAT(8)},
    {"INIT", {0, 64, 0, 0, 64, 10, 64, 0}, {0, 64, 127, 30}, 0, 0, FX(0, 0, 0, 0)},   /* (chord-harp fork) the EDIT defaults, dry */
};
#endif
static const char FORMANT_PT[] = "VVBVVVVVVVVVVBN";
_Static_assert(sizeof FORMANT_PT == FORMANT_NP + 1u, "a type a preset");
/* (Yehnah, 2026-11-09) each preset's level trim (P_TRIM, 1/2 dB): the loudest held back to -8 dBFS rms through the mix
 * (a note at C3 / C4 / C5, dry; tests-free measurement, 3 pitches' median), the rest 0 */
static const int8_t FORMANT_TRIM[] = {0, 0, -8, 0, 0, -6, -2, 0, 0, -4, 0, 0, 0, 0, -3};
_Static_assert(sizeof FORMANT_TRIM == FORMANT_NP, "a trim a preset");

/* (2026-11-11) the SOUND page's rows (core.h sound_row_t): the engine's eight settings, then params.c's generic rows */
static const sound_row_t FORMANT_ROWS[] = {
    {"VOWEL", {P_E0, P_E1, P_E2}, {0, 0, 0}},
    {"SOURCE", {P_E3, P_E4, P_E5}, {0, 0, 0}},
    {"RESON", {P_E6, VF(FX_F_F4), VF(FX_F_KT)}, {"Q", "FORMANT 4", "KEY TRACK"}},
    {"RANDOM", {P_E7, 0xFF, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_FORMANT = {
    .rows = FORMANT_ROWS,
    .nrows = (uint8_t)(sizeof FORMANT_ROWS / sizeof FORMANT_ROWS[0]),
    .name = "VOICE",
    .pset = formant_pset,
    .page_title = {"VOWL", "TONE"},
    .edit = {
        {"VOWEL", F_INT, 0, 0, 127, 0, 0},
        {"VOWEL2", F_INT, 0, 0, 127, 64, 0},
        {"TALK", F_TIME, 0, 0, 127, 0, 0},
        {"SHIFT", F_SEMI, 0, -12, 12, 0, 0},
        {"BUZZ", F_PCT, 0, 0, 127, 64, 0},
        {"BREATH", F_PCT, 0, 0, 127, 10, 0},
        {"Q", F_PCT, 0, 0, 127, 64, 0},
        {"RAND", F_PCT, 0, 0, 127, 0, 0},
    },
    .pk = FORMANT_PK,
    .pool = PKP_RES,
    .npresets = FORMANT_NP,
    .ptype = FORMANT_PT,
    .trim = FORMANT_TRIM,
    .note_on = formant_note_on,
    .render = formant_render,
    .knob = {P_E0, P_E4, P_E5, P_E2},
    .poly = VOICE_POLY,
};
