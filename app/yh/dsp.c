/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Shared DSP building blocks for the Felucca engines (all fixed point).
 * Voice output convention: add sample * amp to out[], where a full-scale
 * oscillator at amp = 1.0 (Q15 32767) contributes VOICE_FS. */
#define VOICE_FS 24000           /* per-voice level: one voice peaks near -6 dBFS before the master */

static inline int32_t mulq15(int32_t a, int32_t b) { return (a * b) >> 15; }
/* a * k / 65536 without 64-bit: a up to 2^31, k Q16 */
static inline int32_t mulq16(int32_t a, uint32_t k)
{
    return (int32_t)(((a >> 16) * (int32_t)k) + (int32_t)(((uint32_t)(a & 0xFFFF) * k) >> 16));
}
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

static const uint32_t SL_RATIO[49] = {                  /* 2^(s / 12), Q16, s = -24 .. 24 (the SLICER's pitch; fx.c GR_RATIO = [12 + s], eng_formant.c SEMI_Q16 = [24 + k]) */
    16384, 17358, 18390, 19484, 20643, 21870, 23170, 24548, 26008, 27554, 29193, 30929, 32768, 34716, 36781, 38968,
    41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858, 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193,
    104032, 110218, 116772, 123715, 131072, 138866, 147123, 155872, 165140, 174960, 185364, 196386, 208064, 220436,
    233544, 247431, 262144};

/* sine, linearly interpolated between the 1024 table points (plain lookup: THD -55 dB) */
static inline int32_t sine_i(uint32_t ph)
{
    uint32_t i = ph >> 22;
    int32_t a = SINE[i], b = SINE[(i + 1u) & 1023u];
    return a + (((b - a) * (int32_t)((ph >> 7) & 0x7FFFu)) >> 15);
}
static inline int32_t osc_sine(uint32_t ph) { return sine_i(ph); }

/* polyBLEP residual (Q15) around a wrap of a phase accumulator */
static inline int32_t blep(uint32_t ph, uint32_t inc)
{
    uint32_t d = inc >> 15;
    int32_t x;
    if (!d)
        return 0;
    if (ph < inc) {
        x = (int32_t)(ph / d);                       /* 0..32767 */
        return x + x - ((x * x) >> 15) - 32768;
    }
    if (ph > 0xFFFFFFFFu - inc) {
        x = -(int32_t)((0xFFFFFFFFu - ph) / d);       /* -32767..0 */
        return ((x * x) >> 15) + x + x + 32768;
    }
    return 0;
}

static inline int32_t osc_saw(uint32_t ph, uint32_t inc)
{
    return ((int32_t)(ph >> 16) - 32768) - blep(ph, inc);
}

/* (chord-harp fork: Clipper's eng_hybrid.c hy_saw, its engines' polyBLEP saw: the residual only near the wrap) */
static inline int32_t hy_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph + inc < (inc << 1))
        s -= blep(ph, inc);
    return s;
}

static inline int32_t osc_pulse(uint32_t ph, uint32_t inc, uint32_t pw)
{
    return (osc_saw(ph, inc) - osc_saw(ph + pw, inc)) >> 1;
}

static inline int32_t osc_tri(uint32_t ph)
{
    int32_t s = (int32_t)(ph >> 15);                 /* 0..131071 */
    return s < 65536 ? s - 32768 : 98303 - s;
}

/* (chord-harp fork: Clipper's dsp.c, fbd8434, 3dSam, GPL-3.0) Clipper 0.2: a band-limited triangle. Its corners (the slope turning at phase 0 and 1/2) get the polyBLAMP
 * residual (the integral of polyBLEP's: (1 - x)^3 / 6 on the two samples around a corner, x their distance from
 * it), scaled by the change of slope, 8 x 32768 x inc / 2^32 a sample. The naive one folds its partials back at
 * -12 dB an octave, audible from the 4th octave up; this one is as clean as the polyBLEP saw. */
static inline int32_t blamp_res(uint32_t dist, uint32_t d)       /* (1 - x)^3 / 6 Q15, x = dist / (d << 15) */
{
    int32_t c = 32768 - (int32_t)(dist / d);                     /* 1 - x, Q15 */
    c = (((c * c) >> 15) * c) >> 15;
    return (c * 5461) >> 15;                                     /* / 6 */
}
static inline int32_t osc_tri_bl(uint32_t ph, uint32_t inc)
{
    int32_t s = osc_tri(ph), D = (int32_t)(inc >> 14);           /* the change of slope at a corner */
    uint32_t d = inc >> 15, q;
    if (!d)
        return s;
    q = ph;                                                      /* the bottom corner (slope up: + D) */
    if (q < inc)
        s += (D * blamp_res(q, d)) >> 15;
    else if (~q < inc)
        s += (D * blamp_res(~q, d)) >> 15;
    q = ph - 0x80000000u;                                        /* the top corner (slope down: - D) */
    if (q < inc)
        s -= (D * blamp_res(q, d)) >> 15;
    else if (~q < inc)
        s -= (D * blamp_res(~q, d)) >> 15;
    return s;
}


/* tanh(x / 32768) * 32767, linearly interpolated (a plain lookup gives
 * 256-unit steps, audible on quiet signals) */
static inline int32_t softclip(int32_t x)
{
    int32_t a = x < 0 ? -x : x, i = a >> 8, y;
    if (i >= 256)
        y = TANH_Q15[256];                           /* continuous with the table */
    else
        y = TANH_Q15[i] + (((TANH_Q15[i + 1] - TANH_Q15[i]) * (a & 255)) >> 8);
    return x < 0 ? -y : y;
}

/* xorshift32 */
static inline uint32_t noise32(int32_t *st)
{
    uint32_t s = (uint32_t)*st;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    *st = (int32_t)s;
    return s;
}

/* Trapezoidal SVF (A. Simper), unconditionally stable. Coefficients per
 * block in Q13; signals stay within +-150000 so products fit in 32 bits. */
typedef struct { int32_t a1, a2, a3; } tsvf_t;
/* (2026-11-20 review: out of line, once a block and voice: -832 B of flash, the same sound) */
static YH_RAM __attribute__((noinline)) void tsvf_coef_k_ram(tsvf_t *c, int32_t cut, int32_t k)   /* cut: 0..127 << 8, k: damping Q12 (CHRYSALITH: in RAM) */
{
    int32_t i, g, den;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)                                       /* between table points: sweeps without 128 steps */
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
}
/* (CHRYSALITH, 2026-11-28) in RAM (yh_compat.h YH_RAM): the kit calls it a block a voice from RAM, nine engines from
 * XIP: every call far */
#define tsvf_coef_k(c, cut, k) YH_FAR(tsvf_coef_k_ram)(c, cut, k)
static inline void tsvf_coef(tsvf_t *c, int32_t cut, int32_t reso)   /* reso 0..127: damping 2.0 .. ~0.15 */
{
    tsvf_coef_k(c, cut, 8192 - reso * 7600 / 127);
}

static inline int32_t tsvf_lp(const tsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    return v2;
}

/* (chord-harp fork: Clipper 0.8's dsp.c, 3dSam, GPL-3.0; JUNO's and ACID's) a four-pole transistor ladder (the Moog
 * type), after V. Zavalishin's TPT ladder ("The Art of VA Filter Design", ch. 5): four one-pole trapezoidal
 * low-passes, the feedback solved in the same sample (zero-delay feedback: the cutoff and the resonance stay right up
 * to the top), and a tanh at the ladder's input (its differential pair): a hot signal drives it warm, the resonance
 * saturates softly, and from k = 4 it sings on its own. The passband is partly kept at high resonance (the input
 * x (1 + k / 2)), as on the later Moogs.
 * Inside: signals Q12 (no dead band even at 30 Hz, where G is 1/500), coefficients Q16, products and sums in
 * 64 bits (as FM6, PHYS), rounded; G <= 0.75 (g <= 3, 17.6 kHz): the states stay within 3 times the tanh's
 * ceiling (65536), 8e8 in Q12. */
typedef struct {
    int32_t G, H, G4, inv, k;                          /* G, 1 - G, G^4, 1 / (1 + k G^4): Q16; k: Q12 */
    float gf, hf, g4f, invf, kf;                       /* (CHRYSALITH: the same as floats, for ladder_tick) */
} ladder_t;
static inline int32_t mul_sh(int32_t a, int32_t b, int sh) { return (int32_t)(yh_l(a, b) >> sh); } /* (CHRYSALITH: yh_l, CPU.md) */
static __attribute__((noinline)) void ladder_coef(ladder_t *c, int32_t cut, int32_t res)   /* cut 0..127 << 8, res 0..127 */
{
    int32_t i, g, G, G2;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    g = clamp(g, 1, 3 * 4096);
    G = (int32_t)(((uint32_t)g << 16) / (uint32_t)(4096 + g));   /* g / (1 + g) */
    G2 = mul_sh(G, G, 16);
    c->G = G;
    c->H = 65536 - G;
    c->G4 = mul_sh(G2, G2, 16);
    c->k = clamp(res, 0, 127) * 16900 / 127;                     /* 0 .. 4.13 */
    c->inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + mul_sh(c->k, c->G4, 12)));   /* (32 bits: the FM-1 has
                                                                                      * no 64-bit divide) */
    c->gf = (float)c->G * (1.0f / 65536.0f);           /* (CHRYSALITH: ladder_tick in float) */
    c->hf = (float)c->H * (1.0f / 65536.0f);
    c->g4f = (float)c->G4 * (1.0f / 65536.0f);
    c->invf = (float)c->inv * (1.0f / 65536.0f);
    c->kf = (float)c->k * (1.0f / 4096.0f);
}
/* one sample: x (clamped to +-131072); s[4] the stages (Q12).
 * (CHRYSALITH, 2026-11-24, the CPU: the same sums in float, the stages kept as Q12 integers, rounded, as before: in
 * 64 bits it took ten products a sample out of line (CPU.md), JUNO's chord of four ~55 % of a core) */
/* round half away from zero: the half taken with v's own sign bit (no compare or branch; 2026-12-22, the CPU: the same result for every v, -0.0 included) */
static inline int32_t ly_rnd(float v)
{
    union { float f; uint32_t u; } a, h;
    a.f = v;
    h.u = (a.u & 0x80000000u) | 0x3F000000u;
    return (int32_t)(v + h.f);
}
static inline int32_t ly_flr(float v)
{
    int32_t i = (int32_t)v;
    return (float)i > v ? i - 1 : i;
}
static inline int32_t ladder_tick(const ladder_t *c, int32_t x, int32_t *s)
{
    const float G = c->gf;
    float in = (float)clamp(x, -131072, 131072) * 4096.0f, S, y, u, uq, v;
    int32_t h, j;
    in += in * c->kf * 0.5f;                                     /* x (1 + k / 2) */
    S = G * (float)s[0] + (float)s[1];
    S = G * S + (float)s[2];
    S = G * S + (float)s[3];
    S = c->hf * S;
    y = (c->g4f * in + S) * c->invf;                             /* the ladder's output, solved */
    u = in - c->kf * y;                                          /* the ladder's input (Q12) */
    h = ly_flr(u * (1.0f / 8192.0f));                            /* tanh at 65536: on u / 2 (softclip's range), the
                                                                  * bits below a unit added back (its slope ~1 there) */
    if (h <= -65536 || h >= 65536)
        uq = (float)(softclip(h < 0 ? -65536 : 65536) << 13);
    else
        uq = (float)(softclip(h) << 13) + (u - (float)h * 8192.0f);
    for (j = 0; j < 4; j++) {
        v = G * (uq - (float)s[j]);
        uq = v + (float)s[j];
        s[j] = ly_rnd(uq + v);
    }
    return ly_flr((uq + 2048.0f) * (1.0f / 4096.0f));
}

/* (chord-harp fork: Clipper's dsp.c, fbd8434) Clipper 0.9: the filter MODELs of FX > FILTER > MODL (P_FMODEL), for the engines with a low-pass of their own
 * (ANALOG, WAVE, VECTOR): their cutoff and resonance, another circuit. SVF and MOOG as before, bit for bit; then
 *   MS20   two one-pole low-passes (12 dB) with the feedback through a saturation, after the Korg MS-20's Sallen-Key
 *          (Zavalishin's Korg-35 idea, ZDF as the ladder): bright, a screaming resonance that bites back on loud notes
 *   DIODE  four poles, the first at half the cutoff (the diode ladder's coupled first stage, the TB-303's idea): 18 dB
 *          or so, a rubbery resonance, the input driven
 *   SEM    the state-variable low-pass driven softly, its resonance short of oscillating (the Oberheim SEM's)
 *   NOTCH BP HP  the same SVF's other outputs (the SEM's mode knob)
 * fmod_tick takes the engine's signal (full scale) and gives the filtered one at half scale, as tsvf_lp(x / 2) and
 * ladder_tick(x) / 2 did. State: sv[2] (the SVF family) and ls[4] (the ladder family), the engine's */
typedef struct { int32_t G, H, G1, H1, PG, inv, k; } zdf_t;   /* Q16; k Q12 */
typedef struct {
    uint8_t model;
    tsvf_t sv;
    int32_t k;                                         /* the SVF's damping (Q12) */
    ladder_t lad;
    zdf_t z;
    tsvf_t sv2;                                        /* FORM: the second formant's band-pass */
} fmod_t;
static inline int64_t clamp64(int64_t x, int64_t lo, int64_t hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int32_t zdf_sat(int64_t u)               /* the ladder's tanh, at 65536 (Q12) */
{
    int64_t h = u >> 13;
    if (h <= -65536 || h >= 65536)
        return softclip(h < 0 ? -65536 : 65536) << 13;
    return (softclip((int32_t)h) << 13) + (int32_t)(u - (h << 13));
}
static inline int32_t fmod_g(int32_t cut)              /* the prewarped gain g (Q12), as the ladder's */
{
    int32_t i, g;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    return clamp(g, 1, 3 * 4096);
}
static inline void fmod_coef(fmod_t *f, int32_t model, int32_t cut, int32_t res)   /* cut 0..127 << 8, res 0..127 */
{
    f->model = (uint8_t)model;
    res = clamp(res, 0, 127);
    if (model == FM_MOOG) {
        ladder_coef(&f->lad, cut, res);
    } else if (model == FM_MS20 || model == FM_DIODE) {
        zdf_t *z = &f->z;
        int32_t g = fmod_g(cut), G, G2;
        G = (int32_t)(((uint32_t)g << 16) / (uint32_t)(4096 + g));
        z->G = G, z->H = 65536 - G;
        G2 = mul_sh(G, G, 16);
        if (model == FM_MS20) {
            z->k = res * 9000 / 127;                   /* 0 .. 2.2: it sings from 2 */
            z->PG = G2;
        } else {
            int32_t g1 = g >> 1;
            z->G1 = (int32_t)(((uint32_t)g1 << 16) / (uint32_t)(4096 + g1));
            z->H1 = 65536 - z->G1;
            z->k = res * 19000 / 127;                  /* 0 .. 4.6 */
            z->PG = mul_sh(mul_sh(z->G1, G2, 16), G, 16);
        }
        z->inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + mul_sh(z->k, z->PG, 12)));
    } else if (model == FM_FORM) {
        /* FORM (2026-12-02, the user: "formant in ANALOG, single sweep"): CUT sweeps a vowel (U O A E I over its range), two band-passes
         * at its first two formants (Peterson-Barney male, in the SVF's cut scale: Hz = 27 x 1.0516^i), RES their sharpness */
        static const int32_t F1[5] = {12252, 14315, 16777, 15148, 11716}, F2[5] = {17669, 17430, 18817, 21481, 22594};
        int32_t c = clamp(cut, 0, 127 << 8), q = c / 8128, fr = ((c - q * 8128) << 8) / 8128, r = 100 + res * 27 / 127;
        if (q > 3)
            q = 3, fr = 256;
        tsvf_coef(&f->sv, F1[q] + (((F1[q + 1] - F1[q]) * fr) >> 8), r);
        tsvf_coef(&f->sv2, F2[q] + (((F2[q + 1] - F2[q]) * fr) >> 8), r);
        f->k = 8192 - r * 7600 / 127;
    } else {
        int32_t r = model == FM_SEM ? res * 100 / 127 : res;   /* (the SEM: short of oscillating) */
        tsvf_coef(&f->sv, cut, r);
        f->k = 8192 - r * 7600 / 127;
    }
}
static inline int32_t fmod_tick(const fmod_t *f, int32_t x, int32_t *sv, int32_t *ls)
{
    switch (f->model) {
    case FM_MOOG:
        return ladder_tick(&f->lad, x, ls) >> 1;
    case FM_MS20: {                                    /* two poles, the feedback saturated */
        const zdf_t *z = &f->z;
        int64_t in = (int64_t)clamp(x, -131072, 131072) << 12, S, y;
        int32_t u, v;
        in += yh_l(in, z->k) >> 14;                    /* (a little of the passband back) (CHRYSALITH: yh_l, CPU.md) */
        S = (yh_l(yh_l(z->G, ls[0]) >> 16, z->H) >> 16) + (yh_l(z->H, ls[1]) >> 16);
        y = yh_l((yh_l(z->PG, in) >> 16) + S, z->inv) >> 16;
        u = (int32_t)clamp64(in - (yh_l(z->k, zdf_sat(y)) >> 12), -(int64_t)400000000, 400000000);
        v = (int32_t)((yh_l(z->G, u - ls[0]) + 32768) >> 16);
        u = v + ls[0], ls[0] = u + v;
        v = (int32_t)((yh_l(z->G, u - ls[1]) + 32768) >> 16);
        u = v + ls[1], ls[1] = u + v;
        return (u + 4096) >> 13;
    }
    case FM_DIODE: {                                   /* four poles, the first at half the cutoff */
        const zdf_t *z = &f->z;
        int64_t in = (int64_t)clamp(x, -131072, 131072) << 12, S, T, y;
        int32_t u, v, j;
        in += yh_l(in, z->k) >> 13;                    /* (CHRYSALITH: yh_l, CPU.md) */
        T = (yh_l(z->G, ls[1]) >> 16) + ls[2];
        T = (yh_l(z->G, T) >> 16) + ls[3];
        T = yh_l(z->H, T) >> 16;
        S = mul_sh(mul_sh(mul_sh(z->G, z->G, 16), z->G, 16), z->H1, 16);
        S = (yh_l(S, ls[0]) >> 16) + T;
        y = yh_l((yh_l(z->PG, in) >> 16) + S, z->inv) >> 16;
        u = zdf_sat(in - (yh_l(z->k, y) >> 12));
        v = (int32_t)((yh_l(z->G1, u - ls[0]) + 32768) >> 16);
        u = v + ls[0], ls[0] = u + v;
        for (j = 1; j < 4; j++) {
            v = (int32_t)((yh_l(z->G, u - ls[j]) + 32768) >> 16); /* (CHRYSALITH: yh_l, CPU.md) */
            u = v + ls[j], ls[j] = u + v;
        }
        return (u + 4096) >> 13;
    }
    case FM_SVF:
        return tsvf_lp(&f->sv, x >> 1, &sv[0], &sv[1]);
    case FM_FORM: {                                    /* two band-passes in parallel (state: sv[0..1], ls[2..3]), made up in level */
        const tsvf_t *c = &f->sv, *d = &f->sv2;
        int32_t in = x >> 1, v1, v2, w1, w2, v3 = in - sv[1];
        v1 = (c->a1 * sv[0] + c->a2 * v3) >> 13;
        v2 = sv[1] + ((c->a2 * sv[0] + c->a3 * v3) >> 13);
        sv[0] = clamp(2 * v1 - sv[0], -150000, 150000);
        sv[1] = clamp(2 * v2 - sv[1], -150000, 150000);
        v3 = in - ls[3];
        w1 = (d->a1 * ls[2] + d->a2 * v3) >> 13;
        w2 = ls[3] + ((d->a2 * ls[2] + d->a3 * v3) >> 13);
        ls[2] = clamp(2 * w1 - ls[2], -150000, 150000);
        ls[3] = clamp(2 * w2 - ls[3], -150000, 150000);
        return ((f->k * v1) >> 12) * 3 + (((f->k * w1) >> 12) * 2);
    }
    default: {                                         /* SEM NOTCH BP HP: one SVF, its outputs */
        const tsvf_t *c = &f->sv;
        int32_t in = x >> 1, v1, v2, v3;
        if (f->model == FM_SEM) {                      /* (driven softly) */
            int32_t a = in < 0 ? -in : in;
            if (a > 12000)
                in = in < 0 ? -(12000 + (softclip((a - 12000) * 2) >> 1)) : 12000 + (softclip((a - 12000) * 2) >> 1);
        }
        v3 = in - sv[1];
        v1 = (c->a1 * sv[0] + c->a2 * v3) >> 13;
        v2 = sv[1] + ((c->a2 * sv[0] + c->a3 * v3) >> 13);
        sv[0] = clamp(2 * v1 - sv[0], -150000, 150000);
        sv[1] = clamp(2 * v2 - sv[1], -150000, 150000);
        switch (f->model) {
        case FM_NOTCH: return in - ((f->k * v1) >> 12);
        case FM_BP: return (f->k * v1) >> 12;
        case FM_HP: return in - ((f->k * v1) >> 12) - v2;
        default: return v2;
        }
    }
    }
}


/* amplitude ramp over the block. Blocks are always CTL long, so x / CTL is a
 * shift (rounded towards zero, as a division); the compiler at -Os keeps
 * even constant divisions as a hardware divide, once per sample and voice */
#define CTL_LOG2 5
#if (1 << CTL_LOG2) != CTL
#error "CTL_LOG2 does not match CTL"
#endif
static inline int32_t amp_at(const vmod_t *m, uint32_t i)
{
    int32_t x = (m->amp1 - m->amp0) * (int32_t)i;
    return m->amp0 + ((x + ((x >> 31) & (CTL - 1))) >> CTL_LOG2);
}

/* a voice's sample s (Q15) at the amplitude ramp's sample i, scaled to the voice level (VOICE_FS);
 * engines whose signal peaks near half scale add it << 1 */
static inline int32_t voice_amp(int32_t s, const vmod_t *m, uint32_t i)
{
    return mulq15(mulq15(s, amp_at(m, i)), VOICE_FS);
}

/* linear up to k, then a soft knee: only the peaks above k saturate (|y| - k must stay < 2^30) */
static inline int32_t soft_knee(int32_t y, int32_t k)
{
    int32_t a = y < 0 ? -y : y;
    if (a <= k)
        return y;
    a = k + (softclip((a - k) * 2) >> 1);
    return y < 0 ? -a : a;
}

/* phase increment of pitch16 (1/16 semitone) plus ct cents: whole 1/16 semitones from the table,
 * the rest (and fine, in 1/4096) as a factor (1 ct = 2.367 / 4096) */
static __attribute__((noinline)) uint32_t cents_inc(int32_t pitch16, int32_t ct, int32_t fine)
{
    int32_t d16 = ct * 16 / 100, rem = ct * 16 - d16 * 100;          /* rem: 1/1600 semitone */
    uint32_t inc = pitch_inc(clamp(pitch16 + d16, 0, 2047));
    return inc + (uint32_t)((int32_t)(inc >> 12) * (rem * 2367 / 16000 + fine));
}
