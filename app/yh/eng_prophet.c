/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* PROPHET (2026-12-02): a Sequential Prophet-5, after the machine's panel (our own; ANALOG's band-limited oscillators, sync and
 * ladder, eng_analog.c, are the parts it is built from).
 *   OSC A    any of SAW, TRIANGLE, PULSE (the mean of them), A FRQ (semitones, 24 = the note), PW A (the SHAPE, the LFO and the envelope on SHAPE
 *            move it too: 2 % .. 98 %); the slave of SYNC
 *   OSC B    the same waves, B FRQ, FINE (DTN) and PW B; MODE: KEY (follows the keys), FIXED (one pitch), LOW (a low-frequency oscillator,
 *            a few Hz: the Prophet's OSC B LOW FREQ); SYNC (OSC A restarts with OSC B, band-limited)
 *   MIXER    A, B (MIX) and NOISE; DRV
 *   POLY MOD the FILTER ENVELOPE (FE AMT, bipolar) and OSC B (B AMT) as sources, the Prophet-600's laws (Guru-600's eng_p600.c, GPL-3.0):
 *            FREQ A in semitones (up to 5 octaves from the envelope, 4 from OSC B), the cutoff, PW A (up to 45 %); here also FREQ B and PW B
 *            (OSC B's own is one sample late as a source)
 *   FILTER   the 4-pole ladder (MOOG, the CEM3320's idea), CUT RES KTR, its own ADSR (the amplitude's is the part's) and its amount
 *            (the part's ENV > FILTER)
 *   LFO, GLIDE, UNISON, VINTG (each voice a little its own: the Prophet's drifting oscillators) are the part's own
 * A voice: ph[0] OSC A, ph[1] OSC B, ph[2] OSC B's last sample (the poly mod source); s[0..1] the SVF, s[2] noise, s[3..6] the ladder,
 * s[7] OSC A's step at the last SYNC reset (as ANALOG). The filter envelope's state is ANALOG's an_fl / an_fst (one engine a part). */
static const char *const N_PROPHET_WAVE[] = {"OFF", "SAW", "TRI", "SAW+T", "PLS", "SAW+P", "TRI+P", "ALL"};   /* bit 0 saw, 1 triangle, 2 pulse */

/* a preset's packed extras (tools/prophet_presets.py). full: a Prophet-600 patch (the LFO, glide, VINTG and unison set as it holds
 * them: the part's own parameters, which a plain preset's row sets itself) */
typedef struct { uint8_t af, bf, bw, bm, sync, pdf, pdp, pdc, fa, fd, fs, fr, pmb; int8_t pwb, pwa, pmf;
                 uint8_t full, lrate, lwave; int8_t ldpit, ldshp, ldflt; uint8_t ldamp, glide, vint, uni, detune; } prophet_x_t;
#include "prophet_data.h"                               /* PROPHET_XB[], PROPHET_PT, PROPHET_TRIM (tools/prophet_presets.py) */
_Static_assert(sizeof PROPHET_PT == PROPHET_NP + 1u, "a type a preset");
_Static_assert(PROPHET_NP <= 255u, "a preset's number is a byte");

/* the extras a preset sets in the packed slots (a pset clears them to 0, and the signed ones must be set again) */
static uint32_t prophet_pset(int16_t *p, uint32_t pi)
{
    uint32_t i;
    for (i = P_LN0; i <= P_LN6; i++)
        p[i] = 0;
    fmx_set(p, FX_A_PW, 0);
    fmx_set(p, FX_P_PWA, 0);
    fmx_set(p, FX_P_PMF, 0);
    fmx_set(p, FX_P_AF, 24);
    fmx_set(p, FX_P_BF, 24);
    fmx_set(p, FX_P_BW, 1);
    fmx_set(p, FX_P_FD, 60);
    fmx_set(p, FX_P_FR, 30);
    p[P_FMODEL] = FM_MOOG;
    const int8_t *xb = YH_TAB(PROPHET_XB);                    /* (the extras are in the resource region: missing, the defaults) */
    const int8_t *xt = YH_TAB(PROPHET_XT);                    /* (the last 6 bytes: the region too, 2026-12-15) */
    if (pi < PROPHET_NP && xb && xt) {
        prophet_x_t xl;
        const prophet_x_t *x = &xl;
        __builtin_memcpy(&xl, xb + pi * 21u, 21u);                /* (the first 21 bytes: the region's; the last 6, the image's) */
        __builtin_memcpy((uint8_t *)&xl + 21, &xt[pi * 6u], 6u);
        fmx_set(p, FX_P_AF, x->af);
        fmx_set(p, FX_P_BF, x->bf);
        fmx_set(p, FX_P_BW, x->bw);
        fmx_set(p, FX_P_BM, x->bm);
        fmx_set(p, FX_A_SYN, x->sync);
        fmx_set(p, FX_P_PDF, x->pdf);
        fmx_set(p, FX_P_PDP, x->pdp);
        fmx_set(p, FX_P_PDC, x->pdc);
        fmx_set(p, FX_P_FA, x->fa);
        fmx_set(p, FX_P_FD, x->fd);
        fmx_set(p, FX_P_FS, x->fs);
        fmx_set(p, FX_P_FR, x->fr);
        fmx_set(p, FX_A_PW, x->pwb);
        fmx_set(p, FX_P_PWA, x->pwa);
        fmx_set(p, FX_P_PMF, x->pmf);
        fmx_set(p, FX_P_PMB, x->pmb);
        if (x->full) {                                         /* a Prophet-600 patch: its LFO, glide, VINTG and unison */
            p[P_LRATE] = x->lrate;
            p[P_LWAVE] = x->lwave;
            p[P_LD_PIT] = x->ldpit;
            p[P_LD_SHP] = x->ldshp;
            p[P_LD_FLT] = x->ldflt;
            p[P_LD_AMP] = x->ldamp;
            p[P_GLIDE] = x->glide;
            p[P_VINT] = x->vint;
            if (x->uni) {
                p[P_VOICE] = V_UNISON;
                p[P_DETUNE] = x->detune;
            }
        }
    }
    return 0;
}

static void prophet_note_on(track_t *t, voice_t *v)
{
    if (!v->env && !v->env_out)
        v->ph[0] = 0;                                          /* a fresh note: from phase 0 (the same every time) */
    v->ph[1] = v->ph[0] + 0x40000000u;
    v->ph[2] = 0;
    an_fl[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE] = 0;     /* the filter envelope: its attack */
    an_fst[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE] = 1;
    v->s[0] = v->s[1] = 0;
    v->s[7] = 0;
    v->s[3] = v->s[4] = v->s[5] = v->s[6] = 0;
    if (!v->s[2])
        v->s[2] = 0x1234567 + (int32_t)v->age;
}

/* the filter envelope: A D S R (FX_P_FA .. FR), the same laws as env_tick's, always on */
static int32_t prophet_fenv(track_t *t, voice_t *v, int32_t adsr)
{
    const int16_t *p = t->p;
    int32_t *l = &an_fl[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE];
    uint8_t *st = &an_fst[(uint32_t)(t - trk) % NPART][(uint32_t)(v - t->v) % NVOICE];
    (void)adsr;
    if (!v->gate && *st < 3)
        *st = 3;
    switch (*st) {
    case 1:
        *l += (int32_t)ENV_LIN[fmx_get(p, FX_P_FA) & 127];
        if (*l >= (1 << 24)) {
            *l = 1 << 24;
            *st = 2;
        }
        break;
    case 2:
        *l += mulq16(((int32_t)fmx_get(p, FX_P_FS) << 17) - *l, ENV_EXP[fmx_get(p, FX_P_FD) & 127]);
        break;
    default:
        *l -= mulq16(*l, ENV_EXP[fmx_get(p, FX_P_FR) & 127]);
    }
    return *l >> 9;
}

/* an oscillator: the waves w selects (bit 0 saw, 1 triangle, 2 pulse), the mean of them; inc 0 gives the plain value (the SYNC step) */
static inline int32_t pr_osc(uint32_t w, uint32_t ph, uint32_t inc, uint32_t pw)
{
    int32_t s = 0, sa = 0;
    uint32_t n = (w & 1u) + ((w >> 1) & 1u) + ((w >> 2) & 1u);
    if (w & 5u)
        sa = an_saw(ph, inc);
    if (w & 1u)
        s += sa;
    if (w & 2u)
        s += osc_tri_bl(ph, inc);
    if (w & 4u)
        s += (sa - an_saw(ph + pw, inc)) >> 1;
    return n < 2u ? s : n == 2u ? s >> 1 : mulq15(s, 10923);
}
/* the step a wrap of the oscillator's wave has (an_blep): the saw -65536, the pulse -32768, the triangle none; their mean */
static int32_t pr_wrap(uint32_t w)
{
    int32_t s = ((w & 1u) ? -65536 : 0) + ((w & 4u) ? -32768 : 0);
    uint32_t n = (w & 1u) + ((w >> 1) & 1u) + ((w >> 2) & 1u);
    return n < 2u ? s : n == 2u ? s >> 1 : s / 3;
}

/* the ladder's coefficients for cut (0..127 << 8) and res; returns the passband gain (Q12, ANALOG's MOOG law: it sings from ~80 % of RES) */
static inline int32_t pr_coef(fmod_t *fm, int32_t model, int32_t cut, int32_t res)
{
    int32_t mg = 4096;
    fmod_coef(fm, model, cut, res);
    if (model == FM_MOOG) {
        int32_t ri = clamp(res, 0, 127), kq = (int32_t)(((uint32_t)FMINI_K[ri] * 22453u) >> 14);
        fm->lad.k = kq;
        fm->lad.inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + mul_sh(kq, fm->lad.G4, 12)));
        mg = (4096 + kq) * (int32_t)FMINI_TRIM[ri] / (4096 + (kq >> 1));
    }
    return mg;
}

/* a pulse width (Prophet-600's knob: 64 square): the offset from half a turn, Q32, of SHAPE (the LFO's and envelope's, 64 << 8 centre) plus the row
 * (v - 64 << 8), and dyn, the poly mod's (Q32 turn); 2 % .. 98 % of the cycle */
#define PR_PWMAX 2061584302
static inline int32_t pr_pwbase(int32_t sh) { return clamp(sh, -16383, 16383) * 131072; }
static inline uint32_t pr_pw(int32_t base, int32_t dyn)
{
    int64_t o = (int64_t)base + dyn;
    return 0x80000000u + (uint32_t)(int32_t)(o < -PR_PWMAX ? -PR_PWMAX : o > PR_PWMAX ? PR_PWMAX : o);
}

static void prophet_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t wa = (uint32_t)p[P_E0] & 7u, wb = fmx_get(p, FX_P_BW) & 7u, bm = fmx_get(p, FX_P_BM), i;
    int32_t mix = p[P_E1], noise = p[P_E2], det = p[P_E6], drv = p[P_E7], res = p[P_E4];
    int32_t sync = fmx_get(p, FX_A_SYN);
    int32_t pwa = fmx_get(p, FX_P_PWA), pwb = fmx_get(p, FX_A_PW);
    int32_t pmf = fmx_get(p, FX_P_PMF), pmb = fmx_get(p, FX_P_PMB);
    uint32_t pdf = fmx_get(p, FX_P_PDF), pdp = fmx_get(p, FX_P_PDP), pdc = fmx_get(p, FX_P_PDC);
    int32_t kq = p[P_E5] * 512 / 127;                              /* KTR: 127 = the Prophet-600's FULL */
    int32_t cut = (p[P_E3] << 8) + m->cutoff + ((((kq >> 4) * (v->pitch16 - 36 * 16)) * 150) >> 8);
    fmod_t fm;
    int32_t model = fm_model(t);
    int32_t drive = 32768 + drv * 768, dw = drv * 258;
    int32_t pmenv = (m->envq15 * pmf) >> 7;                        /* the filter envelope's poly mod, Q15 (a block's) */
    int32_t pa = m->pitch16 + (fmx_get(p, FX_P_AF) - 24) * 16, pb = (fmx_get(p, FX_P_BF) - 24) * 16 + det * 16 / 100;
    int32_t rem = det * 16 - (det * 16 / 100) * 100;               /* DTN in cents, as ANALOG */
    int32_t psh = m->shape - (64 << 8);
    int32_t m2 = mix * 258, m1 = 32767 - m2, nz = noise * 200;
    int32_t mg, bprev = (int32_t)v->ph[2], bs = 0, dstep = v->s[7];
    uint32_t phA = v->ph[0], phB = v->ph[1], sy = sync && bm != 2u, incA, incB;
    int32_t sv[2] = {v->s[0], v->s[1]}, nst = v->s[2];
    int32_t ls[4] = {v->s[3], v->s[4], v->s[5], v->s[6]};
    int32_t ownA = pr_wrap(wa);
    int32_t baseA = pr_pwbase(psh + (pwa << 8)), baseB = pr_pwbase(psh + (pwb << 8));
    int32_t dynA = 0, dynB = 0, pae = pa, pbe;
    uint32_t pwA, pwB;
    if (pdf & 1u)                                                  /* FREQ A: the envelope's, up to 5 octaves */
        pae += (pmenv * 960) >> 15;
    pbe = bm == 0u ? m->pitch16 + pb : bm == 1u ? 60 * 16 + pb : 12 * 16 + pb;
    if (pdf & 2u)
        pbe += (pmenv * 960) >> 15;
    if (pdp & 1u)                                                  /* PW A, B: the envelope's, up to 45 % of the cycle */
        dynA = (int32_t)((uint32_t)((pmenv * 29491) >> 15) << 16);
    if (pdp & 2u)
        dynB = (int32_t)((uint32_t)((pmenv * 29491) >> 15) << 16);
    if (pdc)
        cut += pmenv;
    incA = pitch_inc((uint32_t)clamp(pae, 0, 2047));
    incA += (uint32_t)((int32_t)(incA >> 12) * m->fine);
    incB = pitch_inc((uint32_t)clamp(pbe, 0, 2047));
    if (bm == 2u)
        incB >>= 3;                                                /* LOW: a few Hz */
    incB += (uint32_t)((int32_t)(incB >> 12) * (rem * 2367 / 16000));
    pwA = pr_pw(baseA, dynA);
    pwB = pr_pw(baseB, dynB);
    mg = pr_coef(&fm, model, cut, res);
    for (i = 0; i < n; i++) {
        int32_t a, s, d = 0;
        uint32_t ia = incA, ib = incB, oB;
        if (pmb)
            d = (bprev * pmb) >> 7;                                /* OSC B's last sample, B AMT: +-32767 at full */
        if (d) {
            if (pdf & 1u) {                                        /* FREQ A: up to +-4 octaves */
                ia = pitch_inc((uint32_t)clamp(pae + ((d * 768) >> 15), 0, 2047));
                ia += (uint32_t)((int32_t)(ia >> 12) * m->fine);
            }
            if (pdf & 2u)
                ib = pitch_inc((uint32_t)clamp(pbe + ((d * 768) >> 15), 0, 2047)) >> (bm == 2u ? 3 : 0);
            if (pdp & 1u)
                pwA = pr_pw(baseA, dynA + (int32_t)((uint32_t)((d * 29491) >> 15) << 16));
            if (pdp & 2u)
                pwB = pr_pw(baseB, dynB + (int32_t)((uint32_t)((d * 29491) >> 15) << 16));
        }
        if (pdc && !(i & 3u))                                      /* the cutoff every 4 samples */
            mg = pr_coef(&fm, model, cut + (d >> 1), res);
        if (m2 || pmb)
            bs = wb ? pr_osc(wb, phB, ib, pwB) : osc_tri_bl(phB, ib);
        a = pr_osc(wa, phA, ia, pwA);
        if (sy) {   /* the BLEP of the reset: OSC A jumps by dstep when OSC B wraps, 2 samples before .. 2 after it */
            uint32_t d1 = ib >> 15;
            if (d1) {
                if (phB > 0xFFFFFFFFu - (ib << 1)) {                /* the wrap is ahead, t samples (Q15): OSC A's phase there is phA + t ia */
                    uint32_t tt = (0xFFFFFFFFu - phB) / d1;
                    uint32_t pz = phA + (uint32_t)(yh_ul(tt, ia) >> 15);
                    dstep = pr_osc(wa, 0, 0, pwA) - pr_osc(wa, pz, 0, pwA);
                    a -= (int32_t)(yh_l(dstep, an_b4((int32_t)tt)) >> 16);
                } else if (phB < (ib << 1)) {                      /* the wrap was phB / ib samples ago */
                    a += (int32_t)(yh_l(dstep - ownA, an_b4((int32_t)(phB / d1))) >> 16);
                }
            }
        }
        oB = phB;
        phB += ib;
        phA += ia;
        if (sy && phB < oB)                                        /* OSC A restarts with OSC B, at the wrap's time inside the sample */
            phA = ib ? (uint32_t)(yh_ul(phB, ia) / ib) : 0u;
        bprev = bs;
        s = m2 ? mulq15(a, m1) + mulq15(bs, m2) : a;
        {   /* NOISE, and the circuit's hiss: what a self-oscillating filter starts from (the Prophet-600's: -48 dB) */
            uint32_t r = noise32(&nst);
            s += (int32_t)(r >> 24) - 128;
            if (nz)
                s += mulq15((int32_t)(r >> 17) - 16384, nz);
        }
        if (drv)
            s += mulq15(softclip(((s >> 2) * (drive >> 2)) >> 11) - s, dw);
        {   /* filter: linear up to half scale, then a soft knee (only resonance peaks saturate) */
            int32_t y = model == FM_SVF ? tsvf_lp(&fm.sv, s >> 1, &sv[0], &sv[1]) : fmod_tick(&fm, mg == 4096 ? s : (int32_t)(yh_l(s, mg) >> 12), sv, ls);
            int32_t ay = y < 0 ? -y : y;
            if (ay > 16000) {
                ay = 16000 + (softclip((ay - 16000) * 2) >> 1);
                y = y < 0 ? -ay : ay;
            }
            s = y << 1;
        }
        out[i] += mulq15(mulq15(s, amp_at(m, i)), VOICE_FS) << 1;
    }
    v->ph[0] = phA;
    v->ph[1] = phB;
    v->ph[2] = (uint32_t)bprev;
    v->s[7] = dstep;
    v->s[0] = sv[0];
    v->s[1] = sv[1];
    v->s[3] = ls[0], v->s[4] = ls[1], v->s[5] = ls[2], v->s[6] = ls[3];
    v->s[2] = nst;
}

/* UNISON (voice.c unison_spread): both oscillators moved by r (Q32) of a turn of the note */
static void prophet_spread(track_t *t, voice_t *v, uint32_t r)
{
    (void)t;
    v->ph[0] += r;
    v->ph[1] += r;
}

/* the SOUND page's rows (core.h sound_row_t): the engine's own, then params.c's generic rows from its DRIVE row on (ANALOG's way) */
static const sound_row_t PROPHET_ROWS[] = {
    {"OSC A", {P_E0, VF(FX_P_AF), VF(FX_P_PWA)}, {0, 0, 0}},
    {"OSC B", {VF(FX_P_BF), VF(FX_P_BW), P_E6}, {0, 0, "FINE"}},
    {"B MODE", {VF(FX_P_BM), VF(FX_A_SYN), VF(FX_A_PW)}, {"MODE", "SYNC", "PW B"}},
    {"MIXER", {P_E1, P_E2, P_E7}, {0, 0, 0}},
    {"POLY MOD", {VF(FX_P_PMF), VF(FX_P_PMB), VF(FX_P_PDC)}, {"FE AMT", "B AMT", "FILT"}},
    {"PM DEST", {VF(FX_P_PDF), VF(FX_P_PDP), 0xFF}, {"FREQ", "PW", ""}},
    {"FILTER", {P_FMODEL, P_E3, P_E4}, {0, 0, 0}},
    {"FLT KEY", {P_E5, 0xFF, 0xFF}, {0, 0, 0}},
    {"FLT ENV", {VF(FX_P_FA), VF(FX_P_FD), VF(FX_P_FS)}, {"ATK", "DEC", "SUS"}},
    {"FLT REL", {VF(FX_P_FR), 0xFF, 0xFF}, {"REL", "", ""}},
};

static const engine_t ENG_PROPHET = {
    .rows = PROPHET_ROWS,
    .nrows = (uint8_t)(sizeof PROPHET_ROWS / sizeof PROPHET_ROWS[0]),
    .name = "PROPHET",
    .pset = prophet_pset,
    .page_title = {"OSC", "FLT"},
    .edit = {
        {"A WAV", F_ENUM, 0, 0, 7, 1, N_PROPHET_WAVE},
        {"MIX", F_PCT, 0, 0, 127, 64, 0},
        {"NOIS", F_PCT, 0, 0, 127, 0, 0},
        {"CUT", F_CUTOFF, 0, 0, 127, 90, 0},
        {"RES", F_PCT, 0, 0, 127, 20, 0},
        {"KTR", F_PCT, 0, 0, 127, 64, 0},
        {"DTN", F_INT, U_CT, 0, 127, 8, 0},
        {"DRV", F_PCT, 0, 0, 127, 0, 0},
    },
    .pk = PROPHET_PK,
    .pool = PKP_RES,
    .npresets = PROPHET_NP,
    .ptype = PROPHET_PT,
    .trim = PROPHET_TRIM,
    .fenv = prophet_fenv,
    .note_on = prophet_note_on,
    .render = prophet_render,
    .knob = {P_E3, P_E4, P_ATK, P_REL},
    .keep = 0x03,            /* the filter */
};
