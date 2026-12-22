/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Voice allocation, envelopes, LFO and per-track rendering.
 * Runs in the audio ISR.
 *
 * Each synth part has its own NVOICE voices (so MONO / LEGATO / UNISON keep using
 * v[0..]), but all parts share a measured-load budget (8 by default, up to 12 in FULL): a part that starts
 * a voice while the budget is full takes one from any part (voice_victim): the oldest
 * released voice, else the oldest extra UNISON voice, else the oldest held voice of a
 * POLY part that is not its lowest note. A voice taken from another part fades out
 * over one block (stage 4: the envelope goes to 0, the block's amplitude ramp
 * declicks it); one of the part's own is restarted in place, as before. Extra UNISON
 * voices only start when there is room. */
static uint32_t vage;                                   /* voice ages: one clock for every part */
/* (MOD-PLAN Phase 3) a drawn curve read straight from its parameters q (8 nodes 0..127, then the interpolation) at x16
 * (0..65535): LIN or SMOOTH (smoothstep) between the two nodes around x; Q15 out. No table: nothing to rebuild or keep */
static inline int32_t cv_at(const int16_t *q, uint32_t x16)
{
    uint32_t pos = x16 * 7u, j = pos >> 16, f = (pos & 0xFFFFu) >> 1;   /* the node below; the way to the next, Q15 */
    int32_t a = q[j], b = q[j < 7u ? j + 1u : 7u], y;
    if (q[8]) {
        uint32_t t = (f * f) >> 15;
        f = (t * (98304u - 2u * f)) >> 15;
    }
    y = ((a << 15) + (b - a) * (int32_t)f) / 127;
    return y > 32767 ? 32767 : y;
}
static int32_t lfo_wave_of(int32_t wave, uint32_t ph, uint32_t rnd, const int16_t *q)
{
    switch (wave) {
    case 5:
        return cv_at(q, ph >> 16) * 2 - 32768;
    case 1:
        return osc_tri(ph);
    case 2:
        return (int32_t)(ph >> 16) - 32768;
    case 3:
        return ph < 0x80000000u ? 32767 : -32767;
    case 4:
        return (int32_t)(rnd >> 16) - 32768;
    default:
        return osc_sine(ph);
    }
}
static int32_t lfo_wave(track_t *t, uint32_t ph) { return lfo_wave_of(t->p[P_LWAVE], ph, t->lfo_rnd, &t->p[P_CV(0, 0)]); }

/* the S&H value of a new LFO cycle. Parts 1..3 draw it from the shared generator (rng); part 4 has its
 * own xorshift, so the shared sequence, which also seeds the engines' noise (PHYS, VOICE, ..), does not
 * depend on part 4's LFO (the golden renders rely on it) */
#define LFO_SHARED_RNG 3u
static uint32_t lfo_rand(track_t *t)
{
    uint32_t s = t->lfo_rnd ? t->lfo_rnd : 0x9E3779B9u;
    if ((uint32_t)(t - trk) < LFO_SHARED_RNG)
        return rng();
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* (0.5) ANALOG's FILTER TYPE COMB: the part's sum through a feedback comb, tuned to its newest note moved by
 * CUT (+-32 semitones; 64: the note: a resonance at the pitch), RES its feedback (up to ~0.99: long metallic rings);
 * the level kept about the dry's. One line a part (1024 samples: down to ~43 Hz) */
#ifndef COMB_LEN                 /* (CHRYSALITH: no preset picks COMB, yh_compat.h) */
#define COMB_LEN 1024u
#endif
static int16_t comb_buf[NTRK][COMB_LEN] __attribute__((section(".pool")));   /* (0.6: six tracks, in the pool) */
static uint16_t comb_w[NTRK];
static int16_t comb_p16[NTRK];
static __attribute__((noinline)) void track_comb(track_t *t, int32_t *out, uint32_t n, int32_t cut, int32_t res)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, per, age = 0, w = comb_w[ti];
    int32_t p16 = comb_p16[ti], fb = 16000 + res * 130, g = 32768 - fb;
    int16_t *b = comb_buf[ti];
    for (i = 0; i < NVOICE; i++)                        /* the newest note sounding */
        if (t->v[i].active && t->v[i].age >= age) {
            age = t->v[i].age;
            p16 = t->v[i].pitch_cur;
        }
    comb_p16[ti] = (int16_t)p16;
    p16 = clamp(p16 + (cut - 64) * 8, 0, 2047);
    per = 0xFFFFFFFFu / ((pitch_inc((uint32_t)p16) >> 8) | 1u);   /* the period, Q8 */
    per = per < (2u << 8) ? 2u << 8 : per > ((COMB_LEN - 2u) << 8) ? (COMB_LEN - 2u) << 8 : per;
    for (i = 0; i < n; i++) {
        uint32_t d = per >> 8;
        int32_t a = b[(w - d) & (COMB_LEN - 1u)], c = b[(w - d - 1u) & (COMB_LEN - 1u)];
        int32_t x = (a + (((c - a) * (int32_t)(per & 255u)) >> 8)) << 1, y = out[i] + mulq15(x, fb);
        b[w & (COMB_LEN - 1u)] = (int16_t)clamp(y >> 1, -32768, 32767);
        w++;
        y = clamp(y, -262000, 262000);                  /* (0.6.81: y * g overflowed with a loud part, ~96000 in: the
                                                         * sign flipped, a full-scale crackle; a quarter first) */
        out[i] = soft_knee((((y >> 2) * g) >> 15) * 8 + (out[i] >> 2), 24000);
    }
    comb_w[ti] = (uint16_t)w;
}

/* (0.5) the FILTER of every engine but ANALOG (its own, per voice): the part's sum through a drive (DRV: x1 ..
 * x4 into the soft clip, the level kept) and a state-variable filter, LP HP BP at CUT (moved by the LFO and the loudest
 * voice's envelope through LFO DEST / ENV DEST FLT) and RES; COMB the comb above (CUT about the newest note, RES its
 * feedback). LP open (127), no drive: out of the chain.
 * (0.6.8, the crackles turning CUT / RES) going in and out of the chain, and from one TYPE to another, crossfade
 * over the block, the state taken from the input on the way in (it was stale: a step each time CUT or RES crossed the
 * open LP) */
static int32_t tf_ic1[NTRK], tf_ic2[NTRK];
enum { LOAD_FULL, LOAD_LITE, LOAD_ECO };          /* (GLO > PLAY's LOAD: see sys_load's comment further on) */
static volatile uint8_t sys_load;
static int32_t tf_ic3[NTRK], tf_ic4[NTRK];       /* (the filter gap) SLOPE 24 dB: the second SVF stage's state */
static uint8_t tf_s2[NTRK];                      /* .. it ran the last block */
static int32_t tf_side[NTRK][4];                /* (0.6.81) a DRUM part's IMAGE sides' filter states (L ic1 ic2, R) */
/* (0.6.81) a DRUM part's IMAGE: what each side gives up (eng_drum.c dx_sl dx_sr) filtered as the part is, or the side
 * taken out of the filtered sum was unfiltered: its highs back in raw, a grit like a bitcrusher. The same filter, linear,
 * in and out with the part's fades */
YH_RAM static __attribute__((noinline)) void tf_sides(uint32_t ti, const tsvf_t *c, int32_t k, uint32_t ft, uint32_t was,
                                               uint32_t on, uint32_t n)
{
    uint32_t sd, i;
    for (sd = 0; sd < 2u; sd++) {
        int32_t *b = sd ? dx_sr : dx_sl, ic1 = tf_side[ti][sd * 2u], ic2 = tf_side[ti][sd * 2u + 1u];
        if (!was) {
            ic1 = 0;
            ic2 = b[0];
        }
        for (i = 0; i < n; i++) {
            int32_t x = b[i], y, w = (int32_t)((i + 1u) << (12 - CTL_LOG2));
            int32_t v3 = x - ic2, v1 = (c->a1 * ic1 + c->a2 * v3) >> 13, v2 = ic2 + ((c->a2 * ic1 + c->a3 * v3) >> 13);
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            y = ft == FT_HP ? x - v2 - ((k * v1) >> 12) : ft == FT_BP ? (k * v1) >> 12 : v2;
            if (!was)
                y = x + (((y - x) * w) >> 12);
            else if (!on)
                y = y + (((x - y) * w) >> 12);
            b[i] = y;
        }
        tf_side[ti][sd * 2u] = ic1;
        tf_side[ti][sd * 2u + 1u] = ic2;
    }
}
static uint8_t tf_on[NTRK], tf_ft[NTRK];        /* the SVF in the chain the last block; the TYPE playing (0.6.71: a
                                                 * byte a track, not a bit: two cores write two tracks at once) */
static uint8_t tf_cmb[NTRK];                    /* (0.6.81) the COMB ran the last block (its line live) */
static uint8_t tf_xb[NTRK], tf_fo[NTRK];        /* (0.6.81) a TYPE's crossfade: its blocks left, the TYPE from (TF_DRY:
                                                 * no filter) */
#define TF_XB 8u                                /* (~5 ms: one block's fade between two filters was a tick) */
#define TF_DRY 0xFFu
/* the filter of TYPE ft on a part's block; fo (not TF_DRY, an SVF TYPE): from fo's output to ft's, w0 + (i + 1) dw
 * (Q12) of the way (the SVF's three outputs from one state); own: the engine filters its notes itself (ANALOG, LOFI):
 * only the COMB here, at cut / res */
YH_RAM static __attribute__((noinline)) void tf_run(track_t *t, int32_t *out, uint32_t n, uint32_t ft, uint32_t fo, int32_t w0,
                                             int32_t dw, uint32_t own, int32_t ccut, int32_t cres)
{
    const int16_t *p = t->p;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i;
    int32_t cut = p[P_FCUT] << 8, envq = 0, ic1 = tf_ic1[ti], ic2 = tf_ic2[ti], ic3 = tf_ic3[ti], ic4 = tf_ic4[ti], k;
    int32_t drv = sys_load == LOAD_ECO ? 0 : p[P_FDRV], dg = 256 + drv * 6, dc = 65536 / (256 + (dg - 256) / 2);   /* (DRIVE: x1 .. x4 into a soft knee, the level kept) */
    uint32_t s2 = p[P_FSLP] != 0 && !sys_load;
    tsvf_t c;
    if (ft == FT_COMB) {
        if (!tf_cmb[ti])                                /* (0.6.81) in: its line cleared (the last time's, stale) */
            memset(comb_buf[ti], 0, sizeof comb_buf[ti]);
        YH_FAR(track_comb)(t, out, n, ccut, cres);   /* (CHRYSALITH: far; no preset's COMB) */
        tf_cmb[ti] = 1;
        return;
    }
    if (own)
        return;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].stage && t->v[i].stage < 4u && (t->v[i].env >> 9) > envq)
            envq = t->v[i].env >> 9;
    {   /* (0.6.81) the sweep kept where it is heard: CUT moved down so its top stays open at most (an open filter swept
         * up did nothing: half an LFO's cycle, a whole ENV, lost) */
        int32_t span = (p[P_LD_FLT] < 0 ? -p[P_LD_FLT] : p[P_LD_FLT]) * 256 + (p[P_ED_FLT] > 0 ? p[P_ED_FLT] * 256 : 0);
        if (cut + span > (127 << 8))
            cut = (127 << 8) - span > 0 ? (127 << 8) - span : 0;
    }
    cut += ((mulq15(t->lfo_val, t->lfo_fade) * p[P_LD_FLT]) >> 7) + ((envq * p[P_ED_FLT]) >> 7);
    {
        uint32_t on = !(ft == FT_LP && fo == TF_DRY && cut >= (127 << 8) && !p[P_FRES] && !drv), was = tf_on[ti], s2was = tf_s2[ti] && was;
        if (!on && !was)
            return;                                     /* (open: nothing to filter) */
        if (!was) {                                     /* in: the state as the input (no step) */
            ic1 = 0;
            ic2 = out[0];
        }
        if (!on)
            s2 = 0;
        tsvf_coef(&c, cut, p[P_FRES]);
        k = 8192 - p[P_FRES] * 7600 / 127;
        for (i = 0; i < n; i++) {
            int32_t x0 = out[i], x = x0, y, w = (int32_t)((i + 1u) << (12 - CTL_LOG2));   /* 0 .. 1 over the block, Q12 */
            int32_t v3, v1, v2;
            if (drv)                                    /* DRIVE: into a soft knee, the level kept (the dry x0 for the fades) */
                x = (soft_knee((x * dg) >> 8, 16000) * dc) >> 8;
            v3 = x - ic2, v1 = (c.a1 * ic1 + c.a2 * v3) >> 13, v2 = ic2 + ((c.a2 * ic1 + c.a3 * v3) >> 13);
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            y = ft == FT_HP ? x - v2 - ((k * v1) >> 12) : ft == FT_BP ? (k * v1) >> 12 : v2;
            if (fo != TF_DRY) {                         /* TYPE changed: from the old one's output */
                int32_t y0 = fo == FT_HP ? x - v2 - ((k * v1) >> 12) : fo == FT_BP ? (k * v1) >> 12 : v2;
                y = y0 + (((y - y0) * (w0 + (int32_t)(i + 1u) * dw)) >> 12);
            }
            if (s2 || s2was) {                          /* SLOPE 24 dB: a second stage of the same TYPE, crossfaded in / out over a block */
                int32_t y1 = y, u3, u1, u2;
                if (!s2was && i == 0u) {
                    ic3 = 0;
                    ic4 = y1;
                }
                u3 = y1 - ic4, u1 = (c.a1 * ic3 + c.a2 * u3) >> 13, u2 = ic4 + ((c.a2 * ic3 + c.a3 * u3) >> 13);
                ic3 = clamp(2 * u1 - ic3, -150000, 150000);
                ic4 = clamp(2 * u2 - ic4, -150000, 150000);
                y = ft == FT_HP ? y1 - u2 - ((k * u1) >> 12) : ft == FT_BP ? (k * u1) >> 12 : u2;
                if (!s2was)
                    y = y1 + (((y - y1) * w) >> 12);
                else if (!s2)
                    y = y + (((y1 - y) * w) >> 12);
            }
            y = soft_knee(y, 30000);                    /* (the dry part has no knee: the fades after it) */
            if (!was)
                y = x0 + (((y - x0) * w) >> 12);        /* in */
            else if (!on)
                y = y + (((x0 - y) * w) >> 12);         /* out */
            out[i] = y;
        }
        if ((dx_xon & 1u) && ENGINES[t->engine] == &ENG_DRUM)
            tf_sides(ti, &c, k, ft, was, on, n > CTL ? CTL : n);
        tf_on[ti] = (uint8_t)on;
        tf_s2[ti] = (uint8_t)s2;
    }
    tf_ic1[ti] = ic1;
    tf_ic2[ti] = ic2;
    tf_ic3[ti] = ic3;
    tf_ic4[ti] = ic4;
}

/* the FILTER after the voices. (0.6.81) A TYPE turned crossfades over TF_XB blocks from the one playing (the TYPE held
 * until it is done): between LP HP BP inside the SVF; into or out of the COMB (or into it from no filter) both run, the
 * old on a copy (was: one block, and the COMB left out: a step each way) */
static int32_t tf_tmp[CTL];
YH_RAM static __attribute__((noinline)) void track_filter(track_t *t, int32_t *out, uint32_t n, uint32_t own, int32_t ccut,
                                                   int32_t cres)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, r = (uint32_t)t->p[P_FTYPE] & 3u, ft, fo, i;
    uint32_t act = (tf_on[ti] && !own) || tf_cmb[ti];
    int32_t w0, dw;
    if (own && r != FT_COMB)
        r = FT_LP;                                      /* (an engine's own filter: COMB or nothing here) */
    if (!tf_xb[ti]) {
        if (r != tf_ft[ti] && (act || r == FT_COMB)) {
            tf_fo[ti] = (uint8_t)(act ? tf_ft[ti] : TF_DRY);
            tf_xb[ti] = TF_XB;
        }
        tf_ft[ti] = (uint8_t)r;
    }
    ft = tf_ft[ti];
    if (!tf_xb[ti]) {
        tf_run(t, out, n, ft, TF_DRY, 0, 0, own, ccut, cres);
        tf_cmb[ti] = ft == FT_COMB;
        return;
    }
    if (n > CTL)
        n = CTL;
    fo = tf_fo[ti];
    w0 = (int32_t)(((TF_XB - tf_xb[ti]) << 12) / TF_XB);
    dw = (4096 / (int32_t)TF_XB) >> CTL_LOG2;
    if (fo != TF_DRY && fo != FT_COMB && ft != FT_COMB && !own) {
        tf_run(t, out, n, ft, fo, w0, dw, own, ccut, cres);   /* (one SVF, two of its outputs) */
    } else {
        for (i = 0; i < n; i++)
            tf_tmp[i] = out[i];
        if (fo != TF_DRY)
            tf_run(t, tf_tmp, n, fo, TF_DRY, 0, 0, own, ccut, cres);   /* the old one */
        tf_run(t, out, n, ft, TF_DRY, 0, 0, own, ccut, cres);
        for (i = 0; i < n; i++)
            out[i] = tf_tmp[i] + (((out[i] - tf_tmp[i]) * (w0 + (int32_t)(i + 1u) * dw)) >> 12);
    }
    if (!--tf_xb[ti])
        tf_cmb[ti] = ft == FT_COMB;
}

/* the FILTER after the voices: every engine's but ANALOG's (its own, per voice: Clipper's MODL), the whole filter
 * (track_filter). Its own function: the audio ISR's loop stays as it was */
YH_RAM static __attribute__((noinline)) void track_post(track_t *t, const engine_t *e, int32_t *out, uint32_t n)
{
    if (e != &ENG_ANALOG && e != &ENG_PROPHET)
        track_filter(t, out, n, 0, t->p[P_FCUT], t->p[P_FRES]);
}

/* (chord-harp fork) FX > PHASER: four first-order allpass stages on the part's sum, swept by a triangle LFO of its own
 * (RATE as the LFO's), the break from 150 Hz to 3.2 kHz (the two notches at ~0.41 and ~2.4 times it, -39 / -31 dB);
 * FDBK the last stage's output back into the first (up to 0.71): resonance, peaks up to +6.5 dB between notches that
 * widen (~-13 dB). AMOUNT the wet half of the mix (127: (dry + wet) / 2, the notches deepest). Coefficients once a block. noinline, in the flash: the audio ISR's loop only tests AMOUNT */
static const int16_t PHS_A[33] = {-4009, -4001, -3991, -3981, -3970, -3957, -3943, -3928, -3912, -3894, -3874, -3853,
                                 -3829, -3803, -3775, -3744, -3710, -3674, -3634, -3590, -3542, -3491, -3435, -3374,
                                 -3308, -3236, -3159, -3076, -2986, -2889, -2785, -2673, -2553};   /* (a + 1/z) / (1 + a/z),
                                                         * Q12, at 150 * (3200 / 150)^(s / 32) Hz (44.1 kHz) */
static int32_t ph_w[NTRK][4], ph_y[NTRK];
static uint32_t ph_ph[NTRK];                            /* the sweep's phase (ui_lzfx.c draws it) */
YH_RAM static __attribute__((noinline)) void track_phaser(track_t *t, int32_t *out, uint32_t n)
{
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, k, tri;
    int32_t *w = ph_w[ti], y = ph_y[ti], a, fb = t->p[P_PHFB] * 23, m = t->p[P_PHAMT];   /* (fb Q12) */
    ph_ph[ti] += LFO_INC[clamp(t->p[P_PHRATE], 0, 127)] * (n >> CTL_LOG2);
    tri = (ph_ph[ti] >> 31 ? ~ph_ph[ti] : ph_ph[ti]) >> 16;   /* 0..32767 */
    a = PHS_A[tri >> 10] + (((PHS_A[(tri >> 10) + 1u] - PHS_A[tri >> 10]) * (int32_t)(tri & 1023u)) >> 10);
    for (i = 0; i < n; i++) {
        int32_t x = out[i], v = x + ((y * fb) >> 12);
        for (k = 0; k < 4u; k++) {                      /* w = v - a w', y = a w + w' */
            int32_t wk = clamp(v - ((a * w[k]) >> 12), -262143, 262143);
            v = ((a * wk) >> 12) + w[k];
            w[k] = wk;
        }
        y = clamp(v, -262143, 262143);
        out[i] = x + (((y - x) * m) >> 8);
    }
    ph_y[ti] = y;
}

/* (the effects gap, 2026-12-04) the part's insert effects after the phaser's place, in float (32-bit only): each does nothing
 * (and costs a test) at its default. EQ: LOW / HIGH shelves (corners 120 Hz, 5 kHz, a one-pole split each) and one MID bell
 * (a state-variable band, Q 1, MID F 200 Hz .. 6 kHz), -12..+12 dB. COMPRESSOR: a peak follower, the gain from a log2 /
 * exp2 estimate (no libm): above THRESH (-48 dB .. 0 dB FS) the level's excess is cut by 1 - 1/RATIO, MAKEUP up to +12 dB.
 * FLANGER: a 128-sample line (2.9 ms, 15-bit: the RAM, 1.5 KB for four parts), a triangle sweep round MANUAL, FDBK -90..+90 %, AMOUNT the wet half. */
static const float EQ_DB[25] = {0.25119f, 0.28184f, 0.31623f, 0.35481f, 0.39811f, 0.44668f, 0.50119f, 0.56234f, 0.63096f,
                                0.70795f, 0.79433f, 0.89125f, 1.0f, 1.12202f, 1.25893f, 1.41254f, 1.58489f, 1.77828f,
                                1.99526f, 2.23872f, 2.51189f, 2.81838f, 3.16228f, 3.54813f, 3.98107f};
static const float EQ_MF[33] = {0.02849f, 0.03169f, 0.03524f, 0.03919f, 0.04359f, 0.04848f, 0.05391f, 0.05996f, 0.06668f,
                                0.07415f, 0.08246f, 0.09170f, 0.10198f, 0.11340f, 0.12610f, 0.14022f, 0.15592f, 0.17336f,
                                0.19274f, 0.21428f, 0.23820f, 0.26476f, 0.29425f, 0.32696f, 0.36324f, 0.40344f, 0.44795f,
                                0.49718f, 0.55155f, 0.61151f, 0.67748f, 0.74987f, 0.82906f};
static float eq_s[NTRK][4];                             /* the two shelves' low-passes, the bell's low-pass and band */
YH_RAM static __attribute__((noinline)) void track_eq(track_t *t, int32_t *out, uint32_t n)
{
    const uint32_t ti = (uint32_t)(t - trk) % NTRK, mf = (uint32_t)clamp(t->p[P_EQ_MF], 0, 127), mi = mf >> 2;
    const float gl = EQ_DB[clamp(t->p[P_EQ_LO], -12, 12) + 12] - 1.0f, gm = EQ_DB[clamp(t->p[P_EQ_MID], -12, 12) + 12] - 1.0f,
                gh = EQ_DB[clamp(t->p[P_EQ_HI], -12, 12) + 12] - 1.0f,
                f = EQ_MF[mi] + (EQ_MF[mi + 1u] - EQ_MF[mi]) * (float)(mf & 3u) * 0.25f;
    float *s = eq_s[ti], l1 = s[0], l2 = s[1], bl = s[2], bb = s[3];
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float x = (float)out[i];
        float hp, y;
        l1 += 0.016952f * (x - l1);
        l2 += 0.509524f * (x - l2);
        hp = x - bl - bb;                               /* the bell: Chamberlin's state-variable, damping 1 */
        bb += f * hp;
        bl += f * bb;
        y = x + gl * l1 + gh * (x - l2) + gm * bb;
        out[i] = clamp((int32_t)y, -262143, 262143);
    }
    s[0] = l1, s[1] = l2, s[2] = bl, s[3] = bb;
}

static float cp_env[NTRK];
YH_RAM static __attribute__((noinline)) void track_comp(track_t *t, int32_t *out, uint32_t n)
{
    static const float SL[5] = {0.0f, 0.5f, 0.75f, 0.875f, 0.95f};
    const uint32_t ti = (uint32_t)(t - trk) % NTRK;
    const int32_t ra = clamp(t->p[P_CP_RAT], 0, 4);
    const float sl = SL[ra], thr = 18.0f - (float)(127 - clamp(t->p[P_CP_THR], 0, 127)) * (8.0f / 127.0f);
    const float am = (float)clamp(t->p[P_CP_ATK], 0, 127) * (1.0f / 127.0f), rm = (float)clamp(t->p[P_CP_REL], 0, 127) * (1.0f / 127.0f);
    const float ca = 1.0f / (1.0f + (0.5f + 50.0f * am * am) * 44.1f), cr = 1.0f / (1.0f + (20.0f + 800.0f * rm * rm) * 44.1f);
    const float mk = 1.0f + (float)clamp(t->p[P_CP_MK], 0, 127) * (3.0f / 127.0f);   /* up to ~ +12 dB (x4) */
    float env = cp_env[ti];
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float x = (float)out[i];
        const float a = x < 0.0f ? -x : x;
        union { float f; uint32_t u; } v, w;
        float m, lg, fr, g;
        int32_t e, y;
        env += (a - env) * (a > env ? ca : cr);
        v.f = env + 1.0f;                               /* log2 of the level */
        e = (int32_t)(v.u >> 23) - 127;
        v.u = (v.u & 0x7FFFFFu) | 0x3F800000u;
        m = v.f;
        lg = (float)e + (-0.34484843f * m + 2.02466578f) * m - 0.67487759f;
        g = 1.0f;
        if (lg > thr) {                                 /* 2^(-(lg - thr) * sl) */
            lg = (thr - lg) * sl;
            e = (int32_t)lg - (lg < 0.0f ? 1 : 0);      /* (floor) */
            fr = lg - (float)e;
            w.u = (uint32_t)(e + 127) << 23;
            g = w.f * (1.0f + fr * (0.6602f + 0.3398f * fr));
        }
        y = (int32_t)(x * g * mk);
        out[i] = clamp(y, -262143, 262143);
    }
    cp_env[ti] = env;
}

#define FL_N 128u
static int16_t fl_buf[NTRK][FL_N];
static uint32_t fl_ph[NTRK];
static uint8_t fl_w[NTRK];                              /* (the write place, mod 128: a byte is enough) */
static uint8_t fl_live[NTRK];
YH_RAM static __attribute__((noinline)) void track_flanger(track_t *t, int32_t *out, uint32_t n)
{
    const uint32_t ti = (uint32_t)(t - trk) % NTRK;
    int16_t *b = fl_buf[ti];
    uint32_t w = fl_w[ti], ph = fl_ph[ti], pinc = LFO_INC[clamp(t->p[P_FL_RATE], 0, 127)] >> CTL_LOG2, i;
    const float cen = 8.0f + (float)clamp(t->p[P_FL_MAN], 0, 127) * (80.0f / 127.0f);   /* 8 .. 88 samples */
    float dep = (float)clamp(t->p[P_FL_DEP], 0, 127) * (1.0f / 127.0f);
    const float fb = (float)clamp(t->p[P_FL_FB], -90, 90) * 0.01f, mx = (float)clamp(t->p[P_FL_AMT], 0, 127) * (1.0f / 254.0f);
    float room = cen - 3.0f;   /* (a line of 128: the sweep stays inside it) */
    if (124.0f - cen < room)
        room = 124.0f - cen;
    dep *= room;                                        /* the sweep's half-width, samples */
    for (i = 0; i < n; i++) {
        const uint32_t p = ph + i * pinc;
        const float x = (float)out[i], tri = (float)((p >> 31 ? ~p : p) >> 16) * (1.0f / 32768.0f);   /* 0..1 */
        float d = cen + dep * (tri * 2.0f - 1.0f), a, c, wet, wr;
        const int32_t di = (int32_t)d;
        d -= (float)di;
        a = (float)b[(w - (uint32_t)di) & (FL_N - 1u)];
        c = (float)b[(w - (uint32_t)di - 1u) & (FL_N - 1u)];
        wet = (a + (c - a) * d) * 8.0f;
        wr = (x + fb * wet) * 0.125f;
        b[w & (FL_N - 1u)] = (int16_t)(wr > 32767.0f ? 32767.0f : wr < -32767.0f ? -32767.0f : wr);
        w++;
        out[i] = clamp((int32_t)(x + (wet - x) * mx), -262143, 262143);
    }
    fl_ph[ti] = ph + n * pinc;
    fl_w[ti] = (uint8_t)w;
}

/* the insert slots in their order (P_FXS0..3: each effect once, the first slot naming it); the PHASER as before */
YH_RAM static __attribute__((noinline)) void track_fx(track_t *t, int32_t *out, uint32_t n)
{
    const uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t s, used = 0;
    for (s = 0; s < 4u; s++) {
        const uint32_t f = (uint32_t)clamp(t->p[P_FXS0 + s], 0, 3);
        if (used & (1u << f))
            continue;
        used |= 1u << f;
        if (f == 0u) {
            if (t->p[P_PHAMT] > 0)
                track_phaser(t, out, n);
        } else if (f == 1u) {
            if (t->p[P_EQ_LO] || t->p[P_EQ_MID] || t->p[P_EQ_HI])
                track_eq(t, out, n);
        } else if (f == 2u) {
            if (t->p[P_CP_RAT] && sys_load != LOAD_ECO)
                track_comp(t, out, n);
        } else if (t->p[P_FL_AMT] > 0 && !sys_load) {
            fl_live[ti] = 1;
            track_flanger(t, out, n);
        }
    }
    if ((!t->p[P_FL_AMT] || sys_load) && fl_live[ti]) {               /* (the line emptied: no old sound on the next switch-on) */
        for (s = 0; s < FL_N; s++)
            fl_buf[ti][s] = 0;
        fl_live[ti] = 0;
    }
}

/* (MOD-PLAN Phase 1) LFO SKEW: the cycle's turning point moves from the middle (0) to p = 1/2 + skew / 128 of the cycle
 * (a triangle becomes a ramp at the ends); the phase is warped piecewise linearly, in 16 bits (no 64-bit multiply) */
static uint32_t lfo_skew(uint32_t ph, int32_t skw)
{
    uint32_t x = ph >> 16, p = (uint32_t)(32768 + skw * 512), y;
    if (p < 512u)
        p = 512u;
    else if (p > 65024u)
        p = 65024u;
    y = x < p ? x * 32768u / p : 32768u + (x - p) * 32768u / (65536u - p);
    return y << 16;
}

static uint32_t beat_samples(void);                     /* (fx.c) */
/* an LFO in time while the transport plays: its phase from the transport's clock (flash, called YH_FAR from the RAM code) */
static __attribute__((noinline)) void lfo_grid_f(uint32_t *php, uint32_t len, int32_t phase)
{
    *php = (uint32_t)(((uint64_t)(ms_clock % len) << 32) / len) + (phase > 0 ? (uint32_t)phase << 25 : 0u);
}
/* one LFO's phase a block (LFO 1's and LFO 2..4's alike): r the RATE (< 0 in time), phase its PHASE */
YH_RAM static __attribute__((noinline)) void lfo_adv(uint32_t *php, int32_t r, int32_t phase)
{
    if (r < 0) {                                        /* (0.6.51) in time: 4BAR .. 1/32 (params.c N_LSYNC), on
                                                         * the transport's grid while it plays (PHASE its offset), free
                                                         * while it is stopped */
        static const uint16_t U[12] = {384, 192, 96, 48, 24, 18, 16, 12, 8, 6, 4, 3};   /* 1/24 of a quarter */
        uint32_t len = beat_samples() * U[(uint32_t)(-r - 1) % 12u] / 24u;
        if (len < 64u)
            len = 64u;
        if (song.playing)
            YH_FAR(lfo_grid_f)(php, len, phase);
        else
            *php += (uint32_t)(((uint64_t)CTL << 32) / len);
    } else
        *php += LFO_INC[r & 127];
}
/* (MOD-PLAN Phase 1, 2) one LFO's output from its phase: SKEW, the wave, SMOOTH (state *sm), the START / END levels, POLARITY,
 * RANDOM (this cycle's S&H value mixed in), DEPTH; each only when set, so a default is the plain wave bit for bit */
YH_RAM static __attribute__((noinline)) int32_t lfo_out(uint32_t ph, int32_t wave, uint32_t rnd, int32_t skw, int32_t smo, int32_t pol, int32_t rr,
                       int32_t dep, int32_t sta, int32_t end, int32_t *sm, const int16_t *q)
{
    int32_t val;
    if (skw)
        ph = lfo_skew(ph, skw);
    val = lfo_wave_of(wave, ph, rnd, q);
    if (smo) {
        int32_t a = 32767 / (1 + smo * smo / 11), d = val - *sm, st = (d * a) >> 15;
        *sm += st ? st : d > 0 ? 1 : d < 0 ? -1 : 0;
        val = *sm;
    } else
        *sm = val;
    if (sta || end != 127)                              /* the wave's lowest / highest point at START / END (% of the span) */
        val = (sta * 65535 + (val + 32768) * (end - sta)) / 127 - 32768;
    if (pol == 1)
        val = (val + 32768) >> 1;
    else if (pol == 2)
        val = -((val + 32768) >> 1);
    if (rr)
        val += (((int32_t)(rnd >> 16) - 32768 - val) * rr) >> 7;
    if (dep != 127)
        val = val * dep / 127;
    return val;
}
static inline void lfo_fade_step(int32_t *fade, int32_t f)
{
    if (*fade < 32767) {
        int32_t step = (int32_t)(ENV_LIN[f & 127] >> 9);
        *fade = f ? clamp(*fade + (step ? step : 1), 0, 32767) : 32767;
    }
}
/* RETRIG BAR: the phase restarts on each bar of the transport (4/4) while it plays */
static __attribute__((noinline)) int lfo_bar_f(uint32_t *bar)
{
    uint32_t b;
    if (!song.playing)
        return 0;
    b = ms_clock / (beat_samples() * 4u) + 1u;
    if (b == *bar)
        return 0;
    *bar = b;
    return 1;
}
#define lfo_bar(b) YH_FAR(lfo_bar_f)(b)
static void track_lfo_tick(track_t *t)
{
    uint32_t old = t->lfo_ph;
    const int16_t *p = t->p;
    uint32_t j;
    for (j = 0; j < NMSLOT; j++)
        if (p[msl(j)] == MS_STEP && p[msl(j) + 2u]) {
            ms_tick(t);                                 /* (the step sequence's level for the matrix, once a block, for every slot reading it; here, in flash: mod_begin is RAM) */
            break;
        }
    if (p[P_LF1_MOD] == 1 && t->lf1_done)
        old = t->lfo_ph = 0xFFFFFFFFu;                  /* (1SHOT: its cycle has run: held at the end) */
    else {
        if (p[P_LF1_RTG] == 3 && lfo_bar(&t->lf1_bar)) {
            t->lfo_ph = p[P_LPHASE] > 0 ? (uint32_t)p[P_LPHASE] << 25 : 0u;
            t->lfo_fade = 0;
            t->lf1_done = 0;
            old = t->lfo_ph;
        }
        lfo_adv(&t->lfo_ph, p[P_LRATE], p[P_LPHASE]);
        if (t->lfo_ph < old) {
            t->lfo_rnd = lfo_rand(t);
            if (p[P_LF1_MOD] == 1) {
                t->lf1_done = 1;
                t->lfo_ph = 0xFFFFFFFFu;
            }
        }
    }
    t->lfo_val = lfo_out(t->lfo_ph, p[P_LWAVE], t->lfo_rnd, p[P_LF1_SKW], p[P_LF1_SMO], p[P_LF1_POL], p[P_LF1_RND],
                         p[P_LF1_DEP], p[P_LF1_STA], p[P_LF1_END], &t->lfo_sm, &p[P_CV(0, 0)]);
    lfo_fade_step(&t->lfo_fade, p[P_LFADE]);
}
_Static_assert(P_LF3_RATE == P_LF2_RATE + 13 && P_LF4_RATE == P_LF3_RATE + 13 && P_LF2_END == P_LF2_RATE + 12 &&
               P_LF2_RTG == P_LF2_RATE + 7, "LFO 2..4: 13 ids each, RATE WAVE SKW PHASE FADE POL SMO RTG RND DEP MOD STA END");
/* (MOD-PLAN Phase 2) LFO 2..4 (k 0..2), once a block, only the ones a matrix slot reads (mod.c mod_srcs) */
YH_RAM static __attribute__((noinline)) void lfo_x_tick(track_t *t, uint32_t k)
{
    const int16_t *p = &t->p[P_LF2_RATE + 13u * k];
    lfox_t *l = &t->lx[k];
    uint32_t old = l->ph;
    if (p[10] == 1 && l->done)
        old = l->ph = 0xFFFFFFFFu;
    else {
        if (p[7] == 3 && lfo_bar(&l->bar)) {
            l->ph = p[3] > 0 ? (uint32_t)p[3] << 25 : 0u;
            l->fade = 0;
            l->done = 0;
            old = l->ph;
        }
        lfo_adv(&l->ph, p[0], p[3]);
        if (l->ph < old) {
            uint32_t s = l->rnd ? l->rnd : 0x9E3779B9u + k;   /* (its own xorshift: the shared rng() is untouched) */
            s ^= s << 13;
            s ^= s >> 17;
            s ^= s << 5;
            l->rnd = s;
            if (p[10] == 1) {
                l->done = 1;
                l->ph = 0xFFFFFFFFu;
            }
        }
    }
    l->val = lfo_out(l->ph, p[1], l->rnd, p[2], p[6], p[5], p[8], p[9], p[11], p[12], &l->sm, &t->p[P_CV(k + 1u, 0)]);
    lfo_fade_step(&l->fade, p[4]);
}

/* voices the engine may use (POLY and UNISON): its cap, else all of them */
/* (0.6.29, 0.6.30) GLO > SYSTEM > LOAD (MENU > SYSTEM > LOAD): how much of the CPU the heavy parts may take,
 * swapped while they sound, the project keeping its settings (ui.c ui_load, rp_apply). FULL: all as set. LITE: their
 * light kin: FM6 two voices, the reverb SHIMMER / CLOUD as ROOM, RESO as SPRING, the GRAIN delay plain (fx.c). ECO:
 * LITE, and every reverb a SPRING (0.6.70: its chain shortened, fx.c SP_N_ECO), no chorus, no SLICER (slicer.c: its
 * tracks straight to the mix, its pages hidden), at most ECO_POLY voices a track (an engine of hits, DRUM, as ever),
 * ECO_VOICES between all (voice_cap), the load budget sooner (audio.c TIGHT_ON_ECO) */
/* (the CPU work, 2026-12-05) GLO > PLAY's LOAD in this firmware (it was wired to nothing). Besides the above, the features of the gaps
 * lighten: LITE: UNI4 as UNI2, no 24 dB stage, no FLANGER; ECO: also no DRIVE, no COMPRESSOR, no OSC+. FULL: all as set, bit for bit */
void synth_set_load(uint32_t m) { sys_load = (uint8_t)(m > LOAD_ECO ? LOAD_FULL : m); }
uint32_t synth_get_load(void) { return sys_load; }
uint32_t synth_bass_split(uint32_t part) { return !sys_load && trk[part % NTRK].p[P_DTYPE] == 7; }
#define LITE_FM6_POLY 2u
#define ECO_POLY 4u
#define ECO_VOICES 6u            /* (0.6.70) LOAD ECO: the voices all parts share (NVOICE else) */
uint8_t voice_plate;
#define PLATE_RESERVE 1u         /* (2026-12-22) the voices a plate note may use beyond the part's cap: a note over a chord takes this one, not a chord voice */
static uint32_t trk_nvoice(const track_t *t)
{
    uint32_t c = ENGINES[t->engine]->poly;
    if (t->engine == ENGI_ALLOY)
        c = alloy_vnow(t->p);                           /* (ALLOY: the part's VOICES, as many as the patch affords) */
    if (sys_load && t->engine == ENGI_FM6 && c > LITE_FM6_POLY)
        c = LITE_FM6_POLY;
    if (sys_load == LOAD_ECO && !ENGINES[t->engine]->oneshot && (!c || c > ECO_POLY))
        c = ECO_POLY;
    return YH_PART_CAP(t, c && c < NVOICE ? c : NVOICE);   /* (CHRYSALITH: a part's cap, yh_compat.h) */
}

/* the part's voice mode: P_VOICE, POLY for an engine of hits (engine_t.oneshot: DRUM) */
static uint32_t trk_vmode(const track_t *t)
{
    return ENGINES[t->engine]->oneshot ? V_POLY : (uint32_t)t->p[P_VOICE];
}

/* ------------------------------------------------- the shared voice budget --- */
/* (0.6.16) the load budget: audio.c sets it when a half took more than 65 % of its time (the render), clears
 * it after a while under 60 %. While it is set the sound may not grow: a new note takes a voice (the oldest released
 * first) instead of adding one (voice_room), CLOUD spawns half its grains (fx.c). Ahead of the overload guard (80 %:
 * a voice faded) and of a late half (a click): the load stops climbing before it gets there */
static volatile uint8_t load_tight;
/* Extra shared voices are admitted only after the audio ISR establishes
 * sustained deadline headroom on two healthy cores. No extra per-part slots. */
static uint8_t voice_headroom;
#define FULL_VOICES 12u
/* (0.6.17) what the audio did since power-on, for MENU > ABOUT (audio.c fills it): the slowest half's share of its
 * time (%), the halves that came late (each a click), the voices the overload guard faded */
static struct { volatile uint32_t peak, late, shed, late_play; } load_diag;   /* (chord-harp fork) late_play: the late
                                                         * halves while the transport played (an erase's or a load's
                                                         * pause, in silence, counts only in late) */
/* (0.6.70) the budget shared by all parts: NVOICE, LOAD ECO ECO_VOICES (4 parts with reverb and delay still
 * crackled on ECO: the peaks are the voices, a tail ringing on each part as the next hits come) */
static uint32_t voice_cap(void)
{
    return sys_load == LOAD_ECO ? ECO_VOICES :
           sys_load == LOAD_FULL && voice_headroom ? FULL_VOICES : NVOICE;
}
static uint32_t voices_busy(void)                       /* sounding voices of all parts (not the fading ones) */
{
    uint32_t p, i, n = 0;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++)
            n += trk[p].v[i].active && trk[p].v[i].stage != 4u;
    return n;
}

/* (2026-11-09, the user's call after the CPU test song) the budget is also in COST: a voice weighs what it costs to
 * render, in quarter ANALOG voices (4 = one ANALOG voice; host ns a voice 9.7 ANALOG, 20 JUNO, ~20 DRIFT, 15.7 FM6,
 * ~16 PLAITS, ~15 HYBRID, 14.6 VOICE; the other engines count as ANALOG). The count caps stay (8, 12 with headroom);
 * the cost caps hold the heavy engines back: 40 (10 ANALOG voices, ~6 heavy ones) and, with headroom, 56 (12 ANALOG,
 * ~8 heavy). On the device (USB off, one section alone) six heavy parts at 8 voices peaked 108 % with ~100 late halves a
 * minute; the same engines in threes (8 voices) 78..94 % and clean. LOAD ECO: the count cap only, as before */
#define VCOST_ANALOG 4u
#define UCAP_BASE 40u
#define UCAP_FULL 56u
static int harp_on(const track_t *t);                   /* (seq.c) */
/* ALLOY's patch cost (2026-12-09), from the host's render time for six voices (ANALOG 0.2 %, SUPER 1.0 %, ALLOY with 1 saw 0.4 %, 7 saws 1.0 %, + a filter 1.1 %, + a filter and a fold 1.3 %): 2 + a half a saw
 * (a basic source counts as one), +1 for each FILTER or FOLD, +2 a LADDER. An estimate on the host's ratios: NOT benched on the unit */
__attribute__((minsize)) uint32_t alloy_cost(const int16_t *p)
{
    uint32_t c, h = 1u, k;                            /* (the slots, 2026-12-09: SAWS count a half each, a basic source a half, a FILTER or FOLD 1, a LADDER 2) */
        for (k = 0; k < 8u; k++) {
            const uint32_t m = (uint32_t)fmx_get(p, AL_FLD(k, ALF_MOD));
            h += m == ALM_SAWS ? (uint32_t)clamp(fmx_get(p, AL_FLD(k, ALF_S1)), 1, 7) : AL_SRC(m) ? 1u : 0u;
        }
        c = 2u + h / 2u;
        for (k = 0; k < 8u; k++) {
            const int32_t m = fmx_get(p, AL_FLD(k, ALF_MOD));
            c += m == ALM_FILTER || m == ALM_FOLD ? 1u : m == ALM_LADDER || m == ALM_FORMANT ? 2u : m == ALM_PHASER ? 1u : 0u;
        }
    return c < VCOST_ANALOG ? VCOST_ANALOG : c;
}
/* ALLOY's voice weight from the modules' cost ON THE DEVICE (2026-12-13, tools/bench/devbench.sh --alloy: a chord of four notes, each row a voice's share of a core; the saw's 5.7 % = 206 below, 50 below = a unit = ~1.4 % of a
 * core a voice; the host's bench had FM, VPS, LADDER, FILTER, FORMANT and PHASER dearer and PULSE, SYNC, MULTI and ENS cheaper than the unit shows). The voice's own setup and mix 112; a source: SAWS 133 + 20 each saw after the
 * first (39 when its WAVE is not the saw), SAW 94, SQUARE 133, TRI 95, SINE 89 (these four and NOISE not measured on the unit: the host's), NOISE 133, PULSE 238, SYNC 271, TABLE 372 (+60 with a warp amount; 13.4 % a voice on the unit 2026-12-15, SAW 5.7) + 335 for each extra UNISON voice (288edb9 on the unit: TAB 13.3, TU2 23.4, TU3 32.2, TU5 49.9 %, one voice playing: 9.3 % an extra voice), FM 300, MULTI 260, VPS 195,
 * ENS 249; a processor: FILTER 43, DRIVE 18, FOLD 76, LADDER 65, HIPASS 44, CRUSH 10, TUBE 43, FORMANT 54, PHASER 29 (DRIVE, HIPASS and CRUSH the host's too). One reading each, the photograph's: a figure is good to ~10 %. */
__attribute__((minsize)) uint32_t alloy_vcost(const int16_t *p)
{
    static const uint16_t TK[ALM_N] = {0, 0, 94, 133, 95, 89, 372, 300, 43, 18, 76, 65, 44, 133, 238, 271, 10, 43, 54, 29, 260, 195, 249, 250};   /* (SAWS: below; ADD 250: six base-rate sines + the half-band, an ESTIMATE from SINE 89, not a device reading) */
    uint32_t k, c = 112u;
    for (k = 0; k < 8u; k++) {
        const uint32_t m = (uint32_t)fmx_get(p, AL_FLD(k, ALF_MOD));
        if (m == ALM_SAWS) {
            const uint32_t n = (uint32_t)clamp(fmx_get(p, AL_FLD(k, ALF_S1)), 0, 7);
            c += n ? 133u + (n - 1u) * (fmx_get(p, AL_TUN(k, ALT_WAVE)) ? 39u : 20u) : 0u;
        } else if (m < ALM_N) {
            c += TK[m];
            if (m == ALM_TABLE && fmx_get(p, AL_FLD(k, ALF_S3)) > 0)
                c += 60u;
            if (m == ALM_TABLE)
                c += (uint32_t)(fmx_get(p, FX_ALUN + k) == 3 ? 4 : fmx_get(p, FX_ALUN + k)) * 335u;   /* (UNISON: each extra voice is the table read again, cubic: 9.3 % a voice on the unit) */
        }
    }
    c = (c + 49u) / 50u;
    return c < VCOST_ANALOG ? VCOST_ANALOG : c;
}
__attribute__((minsize)) uint32_t alloy_voices(const int16_t *p)
{
    const int32_t w = fmx_get(p, FX_ALV);
    return w == 0 ? 4u : w > 8 ? 8u : (uint32_t)w;
}
/* the voices the part plays NOW (2026-12-14, the user: "let the voices follow the patch"): VOICES as set, or as many as the allowance holds when the patch is dearer (VOICES x COST at most 24); never fewer than one */
__attribute__((minsize)) uint32_t alloy_vnow(const int16_t *p)
{
    const uint32_t v = alloy_voices(p), fit = (uint32_t)ALLOY_ALLOW / alloy_vcost(p);
    return v < fit ? v : fit ? fit : 1u;
}
static uint32_t vcost(const track_t *t)
{
    if (harp_on(t))                                     /* (2026-11-20) a part playing chords and the plate counts as ANALOG whatever
                                                         * its engine: the player wants all of them (the load guard still sheds) */
        return VCOST_ANALOG;
    switch (t->engine) {
    case ENGI_ALLOY: return alloy_vcost(t->p);
    case ENGI_JUNO: case ENGI_DRIFT: return 8u;
    case ENGI_FM6: case ENGI_PLAITS: return 7u;
    case ENGI_VOICE: case ENGI_PROPHET: return 6u;
    default: return VCOST_ANALOG;
    }
}
static uint32_t voices_cost(void)                       /* the sounding voices' weight (not the fading ones) */
{
    uint32_t p, i, n = 0;
    for (p = 0; p < NPART; p++) {
        uint32_t c = vcost(&trk[p]);
        for (i = 0; i < NVOICE; i++)
            n += c * (trk[p].v[i].active && trk[p].v[i].stage != 4u);
    }
    return n;
}
static uint32_t cap_dyn = ~0u;                           /* (2026-12-10) the cost budget the measured load allows now (synth_load lowers it, ~0u = none) */
static uint32_t ucap(void)
{
    const uint32_t c = sys_load == LOAD_FULL && voice_headroom ? UCAP_FULL : UCAP_BASE;
    return sys_load == LOAD_ECO ? ~0u : c < cap_dyn ? c : cap_dyn;
}
/* no room for a new voice of part t: the count budget or the cost budget is full */
static int voice_full(const track_t *t)
{
    return voices_busy() >= voice_cap() || voices_cost() + vcost(t) > ucap();
}

static uint32_t lowest_held(const track_t *t)           /* index of the lowest held note (the bass), NVOICE = none */
{
    uint32_t i, low = NVOICE;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate && (low == NVOICE || t->v[i].note < t->v[low].note))
            low = i;
    return low;
}

/* (2026-11-20) a voice of the part's latched chord (HARP's LATCH: the chord's notes are in t->held while the keys are up): the
 * last to give up. Playing the plate over a latched chord took its oldest notes (the oldest held voice goes) once the budget
 * was full and the plate's own were still down: the chord dropped out */
static int voice_latched(const track_t *t, const voice_t *v)
{
    uint32_t j;                                         /* (2026-12-21: t->held is filled by synth_latched, the UI's LATCH; nothing else wrote it) */
    for (j = 0; j < t->nheld; j++)
        if (t->held[j] == v->note)
            return 1;
    return 0;
}

/* the voice to give up for a new one (see the top); soft: only released voices and
 * extra voices of other non-POLY parts (also ones left after a mode change).
 * Returns its index, *pp its part; NVOICE = none */
static uint32_t voice_victim(const track_t *self, int soft, track_t **pp)
{
    uint32_t p, i, best = NVOICE, cat = 5;
    for (p = 0; p < NPART; p++) {
        track_t *t = &trk[p];
        uint32_t mode = trk_vmode(t);
        uint32_t low = voice_poly((int)mode) ? lowest_held(t) : NVOICE;
        if (soft && t == self)
            continue;
        for (i = 0; i < NVOICE; i++) {
            const voice_t *v = &t->v[i];
            uint32_t c;
            if (!v->active || v->stage == 4u)
                continue;
            if (!v->gate)
                c = 1;                                  /* released */
            else if (!voice_poly((int)mode) && i > 0)
                c = 2;                                  /* extra UNISON, or a voice left by a mode / cap change */
            else if (!soft && voice_poly((int)mode) && i != low)
                c = voice_latched(t, v) ? 4u : 3u;      /* held, not the bass (a latched chord's: after the others) */
            else
                continue;
            /* (2026-11-09) among the released the quietest tail goes (its cut is the smallest click), the oldest of equals;
             * the held ones as before: the oldest */
            if (c < cat || (c == cat && (c == 1 && v->env_out != (*pp)->v[best].env_out ? v->env_out < (*pp)->v[best].env_out
                                                                                        : v->age < (*pp)->v[best].age))) {
                cat = c;
                best = i;
                *pp = t;
            }
        }
    }
    return best;
}

/* (0.8.9) console status: voices_given_up counts events, one per voice faded out early, whatever asked (a voice
 * already fading is not counted again); voice_trims the share of them the load budget took: a released tail already
 * under -50 dB (inaudible, one per note while LOAD is tight); the overload guard's are audio.c shed_count; the rest
 * were taken for a new note with the budget of voices full (voices_stolen) */
static uint32_t voice_kills, voice_trims;               /* voices given up (budget, overload): console, hostsim */
static void voice_kill(voice_t *v)                      /* fade out over ~6 ms (env_tick stage 4; 0.6.74, was a block) */
{
    v->gate = 0;
    if (v->stage != 4u) {
        v->kfade = 0;                                   /* (0.6.74: the fade from its start) */
        voice_kills++;
    }
    v->stage = 4;
}

/* (0.6.18) the load budget takes only a tail that is nearly gone: the oldest released voice under -50 dB (any part; 0.6.19, was -30).
 * NVOICE = none: the new voice is added and the tails ring out (0.6.16-17 took the oldest released one, loud or not:
 * with a sequence running every note cut the tails; the overload guard at 80 % stays the last line) */
static uint32_t quiet_tail(track_t **pp)
{
    uint32_t p, i, best = NVOICE;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++) {
            const voice_t *v = &trk[p].v[i];
            if (!v->active || v->gate || v->stage == 4u || v->env_out >= 104)
                continue;
            if (best == NVOICE || v->age < (*pp)->v[best].age) {
                best = i;
                *pp = &trk[p];
            }
        }
    return best;
}

/* the budget is full: free a voice for part t. 0 = nothing to take (soft) */
static int voice_room(track_t *t, int soft)
{
    track_t *vp = 0;
    uint32_t k;
    if (!voice_full(t)) {
        if (load_tight && (k = quiet_tail(&vp)) < NVOICE) {
            voice_kill(&vp->v[k]);                      /* (the load budget: a dying tail makes the room) */
            voice_trims++;
        }
        return 1;
    }
    for (;;) {                                          /* (the cost budget: a cheap victim may not free enough: more) */
        k = voice_victim(t, soft, &vp);
        if (k == NVOICE)
            return !soft;                               /* hard: over the budget (cannot happen: each of the
                                                         * NPART < NVOICE parts protects one voice at most) */
        voice_kill(&vp->v[k]);
        if (!voice_full(t))
            return 1;
    }
}

static voice_t *voice_reuse(track_t *t, voice_t *v)
{
    if (v->stage == 4u)
        voice_room(t, 0);                               /* its budget was taken before this block */
    return v;
}

/* POLY allocation (within the engine's voice cap). DRUM: reuse its lane; other engines: the same note.
 * Else a free voice: ROTATE takes
 * the next one round-robin (release tails ring out), REUSE (or any GLIDE) takes
 * the free voice whose last pitch is closest, so poly portamento moves each
 * voice the shortest way. Steal: the oldest released voice, else the oldest
 * held one, never the lowest held note (the bass). A free voice needs room in the
 * shared budget: when the voice to give up is one of this part's, it is restarted
 * in place instead. */
static voice_t *voice_alloc(track_t *t, uint32_t note)
{
    const uint32_t np0 = trk_nvoice(t), nall = voice_plate && np0 + PLATE_RESERVE <= NVOICE ? np0 + PLATE_RESERVE : np0;   /* (a plate note: the reserve too) */
    uint32_t i, np = np0, best = np, low = np, nfree = 0;
    int32_t bd = 0x7FFFFFFF;
    if (t->engine == ENGI_DRUM) {
        voice_t *v = drum_reuse(t, note);
        if (v)
            return voice_reuse(t, v);
    }
    for (i = 0; i < nall; i++) {
        if (t->v[i].active && t->v[i].note == note)
            return voice_reuse(t, &t->v[i]);
        nfree += !t->v[i].active;
    }
    if (nfree && (voice_full(t) || load_tight)) {       /* (0.6.16: the load budget too; 0.6.18: a dying tail) */
        track_t *vp = 0;
        uint32_t full = voice_full(t), k = full ? voice_victim(t, 0, &vp) : quiet_tail(&vp);
        if (k < nall && vp == t)
            return &t->v[k];                            /* our own: restart it in place (no click) */
        if (k < NVOICE) {
            voice_kill(&vp->v[k]);
            voice_trims += !full;                       /* (the load budget's quiet tail, not a steal) */
        }
        while (full && voice_full(t) && (k = voice_victim(t, 0, &vp)) < NVOICE) {   /* (the cost budget: a cheaper victim) */
            if (k < nall && vp == t)
                return &t->v[k];
            voice_kill(&vp->v[k]);
        }
    }
    for (i = np; i < nall; i++)                         /* a plate note: the reserve voice first (the chord keeps its own) */
        if (!t->v[i].active)
            return &t->v[i];
    if (t->p[P_ALLOC] || t->p[P_GLIDE]) {
        for (i = 0; i < np; i++) {
            int32_t d = t->v[i].pitch_cur - (int32_t)note * 16;
            if (t->v[i].active)
                continue;
            d = d < 0 ? -d : d;
            if (!t->v[i].pitch_cur)
                d = 0x7FFFFFF0;                          /* never played: last choice */
            if (d < bd) {
                bd = d;
                best = i;
            }
        }
    } else {
        for (i = 0; i < np && best == np; i++) {
            uint32_t k = (t->rr + i) % np;
            if (!t->v[k].active)
                best = k;
        }
        t->rr = (uint8_t)((best == np ? t->rr : best) + 1u) % np;
    }
    if (best < np)
        return &t->v[best];
    np = nall;                                           /* (the steal: a plate note may also take the reserve voice's note) */
    low = best = np;
    for (i = 0; i < np; i++)                             /* the lowest held note is protected */
        if (t->v[i].gate && (low == np || t->v[i].note < t->v[low].note))
            low = i;
    for (i = 0; i < np; i++)                             /* oldest released (not one fading out for another part) */
        if (!t->v[i].gate && t->v[i].stage != 4u && (best == np || t->v[i].age < t->v[best].age))
            best = i;
    if (best == np)
        for (i = 0; i < np; i++)                         /* oldest held, not the bass, not the latched chord's */
            if (i != low && !voice_latched(t, &t->v[i]) && (best == np || t->v[i].age < t->v[best].age))
                best = i;
    if (best == np)
        for (i = 0; i < np; i++)                         /* .. else the latched chord's too */
            if (i != low && (best == np || t->v[i].age < t->v[best].age))
                best = i;
    return voice_reuse(t, &t->v[best == np ? 0 : best]);
}

/* (VOICE) a glide sets out from where the voice sounds: the S-curve (eng_formant.c glide_sung) folded into pitch_cur (a
 * new note mid-glide: no jump) */
static void glide_from(voice_t *v)
{
    v->pitch_cur = (glide_sung(v) + 128) >> 8;
    v->gfrom = (int16_t)v->pitch_cur;
}
static __attribute__((noinline)) void glide_from_trk(const track_t *t, voice_t *v)   /* (a legato note, a chord glide) */
{
    if (ENGINES[t->engine % NENGINES] == &ENG_FORMANT)
        glide_from(v);
}

/* glide: RATE = a fixed speed, TIME = the same time for any interval. (0.9.8) glide 2: VOICE singing words, a legato
 * note with GLIDE 0: a singer's ~60 ms */
static void glide_set(track_t *t, voice_t *v, int glide)
{
    if (!glide || !v->pitch_cur) {
        v->pitch_cur = v->pitch16;
        v->gstep = 0;
        return;
    }
    if (t->p[P_GLMODE] || glide == 2) {
        int32_t d = v->pitch16 - v->pitch_cur, ticks = glide == 2 ? 80 : 1 + t->p[P_GLIDE] * t->p[P_GLIDE] / 8;
        d = d < 0 ? -d : d;
        v->gstep = d * 256 / ticks > 0 ? d * 256 / ticks : 1;
    } else {
        v->gstep = 0;
    }
}

/* (0.6.81) SCL TRANS: the track's every note this many semitones up or down as it sounds (the keys, the
 * sequence, MIDI, the ARP alike; recorded as played: it was the keys' alone, the sequence did not follow). Kits: none */
static int32_t trk_trans(const track_t *t)
{
    const engine_t *e = ENGINES[t->engine % NENGINES];
    return e->oneshot || e->keys ? 0 : t->p[P_TRANS];
}
/* (chord-harp fork, 2026-10-29) SAVE > MORPH, the track BLEND: TRACK A and TRACK B (G_BLA, G_BLB) play one part, each
 * its own sound: a note to A goes to both, B's own steps stay silent while blended (its keys and MIDI play A: seq.c
 * input_on); BLEND shares the sound between them by their LEVELs (fx.c bl_block, mix_part). bl_a, bl_b: the pair the
 * audio plays (track + 1, 0 none); bl_g: each track's share, Q12 (4096 not in a blend); bl_now: where it is (0..127) */
#define NBL 3u                                          /* (2026-11-15) three morphs: three pairs of tracks (a track in one at most) */
static uint8_t bl_a[NBL], bl_b[NBL], bl_now[NBL], bl_any;   /* (each pair: its A, B, where it is; bl_any: some pair is on) */
static uint16_t bl_g[NTRK] = {4096, 4096, 4096, 4096, 4096, 4096};
static int bl_lane_of(uint32_t id1)                     /* the pair (0..2) track id1 (1..6) is in, or -1 */
{
    uint32_t k;
    for (k = 0; k < NBL; k++)
        if (bl_a[k] && (bl_a[k] == id1 || bl_b[k] == id1))
            return (int)k;
    return -1;
}
static track_t *bl_twin(const track_t *t)               /* an A's B */
{
    uint32_t id = (uint32_t)(t - trk) + 1u;
    int k = bl_lane_of(id);
    return k >= 0 && bl_a[k] == id ? &trk[bl_b[k] - 1u] : 0;
}
static int bl_is_b(const track_t *t)
{
    uint32_t id = (uint32_t)(t - trk) + 1u;
    int k = bl_lane_of(id);
    return k >= 0 && bl_b[k] == id;
}
static track_t *bl_main(const track_t *t)               /* a B's A (else the track itself) */
{
    int k = bl_lane_of((uint32_t)(t - trk) + 1u);
    return bl_is_b(t) ? &trk[bl_a[k] - 1u] : (track_t *)t;
}

static void voice_start(track_t *t, voice_t *v, uint32_t note, uint32_t vel, int glide)
{
    const engine_t *e = ENGINES[t->engine];
    int sounding = v->active && v->stage != 0;
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
    int32_t s0 = v->s[0], s1 = v->s[1], s4 = v->s[4], s5 = v->s[5], s6 = v->s[6], s7 = v->s[7];
    uint32_t keep = e->keep;
    v->note = (uint8_t)note;
    v->vel = (uint8_t)vel;
    v->gate = 1;
    v->active = 1;
    v->stage = 1;
    v->ecnt = 0;                                        /* (MOD-PLAN Phase 1) ENV 1's DELAY, D-CURVE */
    v->erraw = 0;
    v->age = ++vage;
    if (e == &ENG_FORMANT)
        glide_from(v);
    v->fin_d = 0;
    v->gacc = 0;
    v->pitch16 = ((int32_t)note + trk_trans(t)) * 16 + t->pfx_rpit;   /* (pfx.c RANDOM: 0 but while it is held) */
    v->mvel = t->m_vel;                                 /* mod.c: the note's VEL and RAND */
    v->mrnd = t->m_rnd;
    v->henv = t->hum_env;                               /* (0.6.92) HUMAN: this note's DEC / REL moved */
    t->m_vi = (uint8_t)(v - t->v);
    glide_set(t, v, glide);
    if (!sounding) {
        v->env = 0;
        v->env_out = 0;
        v->ex[0].env = v->ex[1].env = 0;
        v->oxph[0] = v->oxph[1] = 0, v->oxlv = 0;
    }                                                   /* sounding: the attack starts from the current level */
    v->ex[0].stage = v->ex[1].stage = 1;                /* (MOD-PLAN Phase 2) ENV 2, ENV 3 */
    v->ex[0].cnt = v->ex[1].cnt = 0;
    v->ex[0].raw0 = v->ex[1].raw0 = 0;
    e->note_on(t, v);
    if (sounding && !e->sampled) {                     /* retrigger / steal: keep phases and filter */
        v->ph[0] = ph0;                                 /* states (resetting them clicks) */
        v->ph[1] = ph1;
        v->ph[2] = ph2;
        if (keep & 0x01u)                               /* engine_t.keep: the slots the engines use */
            v->s[0] = s0;
        if (keep & 0x02u)
            v->s[1] = s1;
        if (keep & 0x10u)
            v->s[4] = s4;
        if (keep & 0x20u)
            v->s[5] = s5;
        if (keep & 0x40u)
            v->s[6] = s6;
        if (keep & 0x80u)
            v->s[7] = s7;
    }
}

/* (chord-harp fork: Clipper's voice.c, fbd8434) a UNISON voice's start phases moved by r (Q32: a turn of its note), as
 * if it had started that much of a period sooner: in phase the voices stack, spread they sum as noise. Each of
 * Clipper's engines moves its own oscillators; the others ph[0] (as before) */
static void unison_spread(track_t *t, voice_t *v, uint32_t r)
{
    const engine_t *e = ENGINES[t->engine];
    if (e == &ENG_ANALOG)
        analog_spread(t, v, r);
    else if (e == &ENG_PROPHET)
        prophet_spread(t, v, r);
    else if (e == &ENG_DIGITAL)
        digital_spread(t, v, r);
    else if (e == &ENG_PHASE)
        phase_spread(t, v, r);
    else if (e == &ENG_LOFI)
        lofi_spread(t, v, r);
#if YEHNAH_NOISE
    else if (e == &ENG_NOISE)
        noise_spread(t, v, r);
#endif
    else if (e == &ENG_STRINGS)
        strings_spread(t, v, r);
    else if (e == &ENG_VPS)
        vps_spread(t, v, r);
    else if (e == &ENG_JUNO)
        juno_spread(t, v, r);
    else if (e == &ENG_WSEQ)
        wseq_spread(t, v, r);
    else if (e == &ENG_FM6)
        fm6_spread(t, v, r);
    else
        v->ph[0] += r;
}

/* (the unison gap) P_UPHASE: RANDOM moves the voice's phases by a random turn (as before), ALIGNED leaves them stacked, EVEN
 * by its place j of n in a turn; P_UBLEND: a voice's level for its detune place pos (of +-max): 100 all alike, 0 only the middle */
static void unison_phase(track_t *t, voice_t *v, uint32_t j, uint32_t n, uint32_t *seed)
{
    uint32_t m = (uint32_t)t->p[P_UPHASE];
    if (m == 1u)
        return;
    if (m == 2u)
        unison_spread(t, v, j * (0xFFFFFFFFu / n));
    else {
        *seed = *seed * 1664525u + 1013904223u;
        unison_spread(t, v, *seed);
    }
}
static uint32_t unison_blend(const track_t *t, uint32_t vel, int32_t pos, int32_t max)
{
    int32_t a = pos < 0 ? -pos : pos, b = t->p[P_UBLEND];
    if (b >= 100 || max <= 0)
        return vel;
    return (uint32_t)((int32_t)vel * (100 - (100 - b) * a / max) / 100);
}

/* (chord-harp fork: Clipper 0.3's, voice.c fbd8434) UNI2 / UNI4, poly unison: each key 2 or 4 voices, spread by
 * DETUNE; the voices it takes: free ones, then the oldest released, then the oldest held that is not the bass. The same
 * note again restarts its own voices in place */
static int puni_taken(const uint32_t *idx, uint32_t n, uint32_t i)
{
    uint32_t j;
    for (j = 0; j < n; j++)
        if (idx[j] == i)
            return 1;
    return 0;
}
static uint32_t puni_pick(track_t *t, const uint32_t *idx, uint32_t n, uint32_t np)
{
    uint32_t i, best = np, low = lowest_held(t);
    if (voices_busy() < NVOICE)
        for (i = 0; i < np; i++)
            if (!t->v[i].active && !puni_taken(idx, n, i))
                return i;
    for (i = 0; i < np; i++)
        if (t->v[i].active && !t->v[i].gate && t->v[i].stage != 4u && !puni_taken(idx, n, i) &&
            (best == np || t->v[i].age < t->v[best].age))
            best = i;
    if (best < np)
        return best;
    if (voice_room(t, 1))                                /* another part gives one up (soft) */
        for (i = 0; i < np; i++)
            if (!t->v[i].active && !puni_taken(idx, n, i))
                return i;
    for (i = 0; i < np; i++)
        if (t->v[i].gate && !puni_taken(idx, n, i) && (low >= NVOICE || t->v[i].note != t->v[low].note) &&
            (best == np || t->v[i].age < t->v[best].age))
            best = i;
    return best;
}
static void puni_on(track_t *t, uint32_t note, uint32_t vel)
{
    static uint32_t seed = 0x2468ACEu;
    uint32_t np = trk_nvoice(t), k = t->p[P_VOICE] == V_PUNI2 || sys_load ? 2u : 4u, idx[4], n = 0, i, j;
    if (k > np)
        k = np;
    for (i = 0; i < np && n < k; i++)                  /* the same note: its voices again */
        if (t->v[i].active && t->v[i].note == note && t->v[i].stage != 4u)
            idx[n++] = i;
    while (n < k) {
        i = puni_pick(t, idx, n, np);
        if (i >= np)
            break;
        idx[n++] = i;
    }
    for (j = 0; j < n; j++) {
        voice_t *v = &t->v[idx[j]];
        int was = v->active && v->stage != 0;
        int32_t s = n > 1u ? (2 * (int32_t)j - (int32_t)(n - 1u)) * 7 : 0;   /* -7 .. 7 (x (n - 1)) */
        v->fine = n > 1u ? s * t->p[P_DETUNE] * 56 / (889 * (int32_t)(n - 1u)) : 0;
        voice_start(t, v, note, unison_blend(t, n >= 4u ? vel / 2u : n > 1u ? vel * 70u / 100u : vel, s, 7 * (int32_t)(n - 1u)),
                    t->p[P_GLIDE] != 0);
        if (j && !was)                                  /* start phases (random: in phase they stack) */
            unison_phase(t, v, j, n, &seed);
    }
}

/* MONO / LEGATO / UNISON: one note on one voice (eight for UNISON, or the
 * engine's voice cap, spread by DETUNE over the same width) */
static void mono_play(track_t *t, uint32_t note, uint32_t vel, int retrig, int glide)
{
    uint32_t mode = (uint32_t)t->p[P_VOICE], nv = mode == V_UNISON ? trk_nvoice(t) : 1u, i;
    for (i = 0; i < nv; i++) {
        voice_t *v = &t->v[i];
        int32_t k = 2 * (int32_t)i - (int32_t)(nv - 1u);   /* -7 .. 7 */
        if (nv > 1u && nv < NVOICE)
            k = k * (NVOICE - 1) / (int32_t)(nv - 1u);      /* fewer voices: the outer ones as wide */
        v->fine = nv > 1u ? k * t->p[P_DETUNE] * 56 / 889 : 0;   /* up to ~±40 cents */
        if (retrig || !v->active || !v->gate) {
            if ((!v->active || v->stage == 4u) && !voice_room(t, i > 0))
                continue;                                   /* no room for this extra UNISON voice */
            /* level: about the same sum for 8 or 4 voices at random phases */
            voice_start(t, v, note, unison_blend(t, nv >= NVOICE ? vel * 36u / 100u : nv > 1u ? vel / 2u : vel, k, NVOICE - 1),
                        glide);
            if (nv > 1u && i && !ENGINES[t->engine]->sampled) {   /* start phases: random, in phase they stack, */
                static uint32_t seed = 0x1234567u;          /* evenly spread they cancel */
                unison_phase(t, v, i, nv, &seed);           /* (Clipper's: every oscillator of the voice) */
            }
        } else {                                            /* legato: new pitch, same envelope */
            v->note = (uint8_t)note;
            glide_from_trk(t, v);
            v->pitch16 = ((int32_t)note + trk_trans(t)) * 16 + t->pfx_rpit;
            v->mvel = t->m_vel;
            v->mrnd = t->m_rnd;
            if (vel > v->vel && nv == 1u)
                v->vel = (uint8_t)vel;
            glide_set(t, v, glide);
        }
    }
    t->mono_note = (uint8_t)note;
}

/* the note the mono stack asks for (PRIO: LAST / LOW / HIGH), 0 = none */
static uint32_t mono_pick(const track_t *t)
{
    uint32_t i, n;
    if (!t->nmono)
        return 0;
    n = t->mono_stack[t->nmono - 1u];
    for (i = 0; i < t->nmono; i++) {
        if (t->p[P_PRIO] == 1 && t->mono_stack[i] < n)
            n = t->mono_stack[i];
        if (t->p[P_PRIO] == 2 && t->mono_stack[i] > n)
            n = t->mono_stack[i];
    }
    return n;
}

static void mono_remove(track_t *t, uint32_t note)
{
    uint32_t j, k = 0;
    for (j = 0; j < t->nmono; j++)
        if (t->mono_stack[j] != note)
            t->mono_stack[k++] = t->mono_stack[j];
    t->nmono = (uint8_t)k;
}

static int pfx_note(track_t *t, uint32_t note, uint32_t vel);   /* pfx.c (in fx.c) */
static uint8_t trk_hush;
static uint8_t trk_live = 4;
static volatile uint8_t asleep_hit;                     /* (0.6.28) a note went to a track asleep (ui_input: the hint) */                            /* (0.6.18) MENU > TRACKS: the tracks that play (4 LOW CPU, the
                                                         * default; 6 HIGH): the ones past it get no notes and stop,
                                                         * their sounds and steps kept (fx.c mix_part) */                                /* (0.6.15) bit k: track k muted by GLO's solo / the FX layer's
                                                         * black key (perform.c): no new notes, as MUTE (a MIDI mute: a
                                                         * silenced track's voices end, it costs nothing) */
static void trk_note_on1(track_t *t, uint32_t note, uint32_t vel)
{
    uint32_t any = 0, i, mode = trk_vmode(t);
    if ((uint32_t)(t - trk) >= trk_live && !t->p[P_MUTE]) {
        asleep_hit = 1;                                 /* (0.6.28) a note for a track asleep: the UI says so */
        return;
    }
    if (t->p[P_MUTE] || ((trk_hush >> ((uint32_t)(t - trk) % NTRK)) & 1u) ||
        (t->engine == ENGI_DRUM && drum_muted(note)))   /* (DRUM: its group mutes) */
        return;
    if (pfx_note(t, note, vel))                         /* the punch-in effects (pfx.c): a repeat holds the track */
        return;
    if (t->xf_on || t->eng_req != t->engine) {          /* engine switch under way: after the fade */
        for (i = 0; i < t->xp_n && t->xp_note[i] != note; i++)
            ;
        if (i == t->xp_n && t->xp_n < 4u)
            t->xp_n++;
        i = i < t->xp_n ? i : t->xp_n - 1u;             /* (full: the last one is replaced) */
        t->xp_note[i] = (uint8_t)note;
        t->xp_vel[i] = (uint8_t)vel;
        return;
    }
    mod_note(t, note, vel);                             /* the matrix's VEL / KEY / RAND */
    for (i = 0; i < NVOICE; i++)
        any |= t->v[i].gate;
    if (!any || t->p[P_LF1_RTG] == 2) {                 /* fresh phrase: LFO retrigger and fade (RETRIG NOTE: every note) */
        if (t->p[P_LPHASE] >= 0 && t->p[P_LF1_RTG] != 1)    /* (RETRIG FREE: it runs on) */                        /* (0.6.51: PHASE FREE: it runs on) */
            t->lfo_ph = (uint32_t)t->p[P_LPHASE] << 25;
        t->lfo_fade = 0;
    }
    {   /* (MOD-PLAN Phase 2) LFO 2..4 the same by their own RETRIG; 1SHOT starts again */
        uint32_t k;
        if (t->p[P_LF1_RTG] != 1 && (!any || t->p[P_LF1_RTG] == 2))
            t->lf1_done = 0;
        for (k = 0; k < 3u; k++) {
            const int16_t *q = &t->p[P_LF2_RATE + 13u * k];
            if (!any || q[7] == 2) {
                if (q[3] >= 0 && q[7] != 1)
                    t->lx[k].ph = (uint32_t)q[3] << 25;
                t->lx[k].fade = 0;
                if (q[7] != 1)
                    t->lx[k].done = 0;
            }
        }
    }
    if (voice_poly((int)mode)) {
        voice_t *v;
        t->nmono = 0;                                   /* no stale mono stack after a mode change */
        t->mono_note = 0;
        if (mode >= V_PUNI2) {                          /* (Clipper's) poly unison */
            puni_on(t, note, vel);
            return;
        }
        v = voice_alloc(t, note);
        v->fine = 0;
        voice_start(t, v, note, vel, t->p[P_GLIDE] != 0 && !ENGINES[t->engine]->oneshot);
        return;
    }
    {
        uint32_t sounding = t->mono_note && t->v[0].active && t->v[0].gate, want;
        mono_remove(t, note);
        if (t->nmono >= 8u)
            mono_remove(t, t->mono_stack[0]);
        t->mono_stack[t->nmono++] = (uint8_t)note;
        want = mono_pick(t);
        if (sounding && want == t->mono_note)
            return;                                     /* LOW / HIGH priority: this key does not win */
        if (mode == V_MONO)                             /* MONO: always retrigger, glide when GLIDE is set */
            mono_play(t, want, vel, 1, t->p[P_GLIDE] != 0 || t->slide_glide);
        else                                            /* LEGATO / UNISON: glide only between held notes */
            mono_play(t, want, vel, !sounding, sounding && (t->p[P_GLIDE] != 0 || t->slide_glide));
    }
}

static void trk_note_off1(track_t *t, uint32_t note)
{
    uint32_t i, k = 0, mode = trk_vmode(t);
    for (i = 0; i < t->xp_n; i++)                       /* not sounding yet (engine switch): forget it */
        if (t->xp_note[i] != note) {
            t->xp_note[k] = t->xp_note[i];
            t->xp_vel[k++] = t->xp_vel[i];
        }
    t->xp_n = (uint8_t)k;
    mono_remove(t, note);                              /* a mode change must not retain a released key */
    if (!voice_poly((int)mode)) {
        uint32_t nv = mode == V_UNISON ? trk_nvoice(t) : 1u;
        if (t->mono_note == note) {
            uint32_t next = mono_pick(t);
            if (next) {                                 /* fall back to a held note, legato */
                mono_play(t, next, t->v[0].vel, 0, t->p[P_GLIDE] != 0);
            } else {
                for (i = 0; i < nv; i++)
                    if (t->v[i].gate) {
                        t->v[i].gate = 0;
                        t->v[i].stage = 3;
                    }
                t->mono_note = 0;
            }
        }
    }
    for (i = 0; i < NVOICE; i++)                        /* a fallback above already has its new pitch */
        if (t->v[i].note == note && t->v[i].gate) {
            t->v[i].gate = 0;
            t->v[i].stage = 3;
        }
}

/* (2026-12-18, CHORD GLIDE) a held note of the chord on its way to the next chord's: the voice that sounds `old` slides to `nw` over about
 * 300 ms (its envelope goes on; poly parts only). first: a new set of pairs (a voice moved once is not moved again by a later pair) */
static uint8_t gl_moved[NTRK];
static int32_t gl_len = 413;                           /* the glide in 1/4 of a render tick: 413 about 300 ms (synth_glide_time) */
static void trk_glide1(track_t *t, uint32_t old, uint32_t nw, uint32_t first)
{
    const uint32_t ti = (uint32_t)(t - trk) % NTRK;
    uint32_t i;
    if (first)
        gl_moved[ti] = 0;
    if (!voice_poly((int)trk_vmode(t)))
        return;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &t->v[i];
        int32_t d;
        if (!v->active || !v->gate || v->note != old || (gl_moved[ti] >> i & 1u))
            continue;
        gl_moved[ti] = (uint8_t)(gl_moved[ti] | 1u << i);
        glide_from_trk(t, v);
        v->note = (uint8_t)nw;
        v->pitch16 = ((int32_t)nw + trk_trans(t)) * 16 + t->pfx_rpit;
        d = v->pitch16 - v->pitch_cur;
        d = d < 0 ? -d : d;
        v->gacc = 0;
        v->gstep = d ? (d * 256 / gl_len > 0 ? d * 256 / gl_len : 1) : 0;
        break;
    }
}

static void trk_all_off1(track_t *t)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++) {
        t->v[i].gate = 0;
        t->v[i].stage = t->v[i].active ? 3 : 0;
    }
    t->nmono = 0;
    t->mono_note = 0;
    t->xp_n = 0;
}

/* every note's way in (seq.c, midi_control.c): a blend's A plays B too, B alone nothing (its own steps silent) */
static void trk_note_on(track_t *t, uint32_t note, uint32_t vel)
{
    track_t *b = bl_twin(t);
    if (bl_is_b(t))
        return;
    YH_FAR(trk_note_on1)(t, note, vel);                 /* (CHRYSALITH: far, called from RAM) */
    if (b)
        YH_FAR(trk_note_on1)(b, note, vel);
}
static void trk_note_off(track_t *t, uint32_t note)
{
    track_t *b = bl_twin(t);
    if (bl_is_b(t))
        return;
    YH_FAR(trk_note_off1)(t, note);                     /* (CHRYSALITH: far, called from RAM) */
    if (b)
        YH_FAR(trk_note_off1)(b, note);
}
static void trk_all_off(track_t *t)
{
    track_t *b = bl_twin(t);
    trk_all_off1(t);
    if (b)
        trk_all_off1(b);
}

/* engine switch, at each block start (events_block), before any note of the block. The UI writes
 * eng_req and the new engine's P_E0..P_E7 together (IRQ off). The part's sounding voices (released by
 * the preset change) then fade out over XF_BLOCKS blocks on the old engine, rendered with its own
 * parameters (pe_old: an engine never reads another engine's values, which index its tables); only
 * then the engine switches and the notes that came during the fade start on it. A part with nothing
 * sounding switches at once. */
#define XF_BLOCKS 4u                                    /* 4 x 32 samples: 2.9 ms */
/* (0.6.41) smoother: an engine switch fades out over XF_ENG (11.6 ms) and what was held (keys, the sequencer's notes:
 * xf_held, before the load's release) starts on the new engine, fading in over XF_ENG; an engine's list value
 * (WAVE, CHIP, TYPE .. F_ENUM) changed while it sounds: a dip, XF_DIP out on the old value and in on the new one, the
 * voices going on (it clicked: the wave swapped mid-cycle); (0.6.81) a value with names too (FM6's ALG, its SLOT) */
#define XF_ENG 16u
#define XF_DIP 4u                                       /* (0.6.81: 2.7 ms each way, was 1.3: a tick) */
static int eng_kit(uint32_t e) { return ENGINES[e % NENGINES]->oneshot; }
static uint32_t xf_held(const track_t *t, uint8_t *nt, uint8_t *vl)   /* the notes held (up to 4): their count */
{
    uint32_t i, k, n = 0;
    if (eng_kit(t->engine) || eng_kit(t->eng_req))
        return 0;                                       /* (hits: nothing held) */
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &t->v[i];
        if (!v->active || !v->gate)
            continue;
        for (k = 0; k < n && nt[k] != v->note; k++)
            ;
        if (k == n && n < 4u) { nt[n] = v->note; vl[n++] = v->vel; }
    }
    return n;
}
static void engine_block(track_t *t)
{
    uint32_t i, any = 0;
    if (!t->xf_on && t->eng_req == t->engine && !eng_kit(t->engine)) {   /* a list value changed while it sounds */
        const engine_t *e = ENGINES[t->engine % NENGINES];
        for (i = 0; i < 8u; i++) {
            const param_desc_t *d = e->desc ? e->desc(t, i) : 0;
            if (t->p[P_E0 + i] != t->pe_old[i] && ((d ? d : &e->edit[i])->fmt == F_ENUM || (d ? d : &e->edit[i])->names))
                break;
        }
        for (any = 0; i < 8u && any < NVOICE; any++)
            if (t->v[any].active && t->v[any].env_out)
                break;
        if (i < 8u && any < NVOICE) {
            t->xf_on = 1; t->xf = t->xf_len = XF_DIP; t->xf_dip = 1;
            return;                                     /* (pe_old: the old value, for the dip's way out) */
        }
        any = 0;
    }
    if (t->xf_on || t->eng_req != t->engine) {
        if (!t->xf_on) {
            for (i = 0; i < NVOICE; i++)
                any |= t->v[i].active;
            if (any) {
                t->xf_on = 1;
                t->xf = t->xf_len = XF_ENG;
                t->xf_dip = 0;
                return;
            }
        } else if (t->xf) {
            return;                                     /* still fading (track_render counts down) */
        }
        if (t->xf_dip) {                                /* the dip's end: the same voices, in again on the new value */
            t->xf_on = t->xf_dip = 0;
            t->xin = t->xin_len = XF_DIP;
            for (i = 0; i < 8u; i++)
                t->pe_old[i] = t->p[P_E0 + i];
            return;
        }
        for (i = 0; i < NVOICE; i++) {                  /* faded to 0: gone */
            voice_t *v = &t->v[i];
            v->active = v->gate = 0;
            v->stage = 0;
            v->env = v->env_out = 0;
        }
        any = t->engine != eng_idx(t->eng_req);
        t->engine = eng_idx(t->eng_req);
        t->xf_on = 0;
        t->nmono = 0;
        t->mono_note = 0;
        {
            uint32_t n = t->xp_n;
            t->xp_n = 0;
            for (i = 0; i < n; i++)
                YH_FAR(trk_note_on1)(t, t->xp_note[i], t->xp_vel[i]);   /* (CHRYSALITH: far) */
            if (n && any)                               /* (0.6.41) on the new engine: in, not at once */
                t->xin = t->xin_len = XF_ENG;
        }
    }
    for (i = 0; i < 8u; i++)                            /* the engine's own values, for a later fade */
        t->pe_old[i] = t->p[P_E0 + i];
}

/* (0.6.13) the sound a track had before a load (ui.c load_begin, the main loop, before it writes the new values): the
 * fade renders with all of it, not only its engine's values (pe_old): the filter, its envelope, the LFO .. as they were.
 * One at a time (a load is one track's; a section's six: the others fade on pe_old as before) */
static int16_t xf_snap[P_COUNT];
static volatile uint8_t xf_snap_t = 0xFFu;              /* its track, 0xFF none */
/* (0.6.13) a sound loaded (a preset, a user preset, a section: seq.c panic_req): what still sounds fades out over
 * XF_BLOCKS on the values it had (as an engine switch does), not its release on the new sound's (its filter, its
 * levels: the old notes jumped bright and loud, sharp highs at every preset change); the notes asked for meanwhile
 * after it */
static void trk_fade_out(track_t *t)
{
    uint32_t i, any = 0;
    if (t->xf_on)
        return;
    for (i = 0; i < NVOICE; i++)
        any |= t->v[i].active;
    if (any) {
        t->xf_on = 1;
        t->xf = t->xf_len = t->eng_req != t->engine ? XF_ENG : XF_BLOCKS;   /* (0.6.41: another engine, longer) */
        t->xf_dip = 0;
    } else if (xf_snap_t == (uint32_t)(t - trk)) {
        xf_snap_t = 0xFFu;                              /* (nothing to fade: no snapshot left for a later one) */
    }
}

/* (chord-harp fork) a trim past LEVEL's 127 (fx.c: JUNO's 106 bank, up to +50 dB) lifts the release's end too: its
 * cut at -72 dB clicked, so such a voice fades out there as a stolen one does (stage 4, ~4.4 ms) */
static inline int rel_lifted(const int16_t *p)
{
    return p[P_LEVEL] && p[P_LEVEL] + p[P_TRIM] > 127;
}

/* (MOD-PLAN Phase 1) ENV 1's DELAY and HOLD: 0 .. 127 as d * d / 6 control ticks (0.73 ms): up to ~2 s */
static inline uint32_t env_wait(int32_t d) { return (uint32_t)(d * d) / 6u; }
/* .. A-CURVE / D-CURVE: y = x + c x (1 - x), x Q15, c = cv / 64: + bulges up, - sags (0: the line). Both ends stay put */
static inline int32_t env_bend(int32_t x, int32_t cv)
{
    int32_t y = x + (((cv * 512) * ((x * (32768 - x)) >> 15)) >> 15);
    return y < 0 ? 0 : y > 32767 ? 32767 : y;
}
static int32_t env_core(track_t *t, voice_t *v);
/* one control tick (CTL samples) of the amplitude envelope; returns Q15. ENV 1's new settings shape the core's value;
 * all at their defaults it IS the core's value, bit for bit */
static int32_t env_tick(track_t *t, voice_t *v)
{
    const int16_t *p = t->p;
    int32_t e = env_core(t, v), out = e;
    uint32_t st = v->stage;
    if (p[P_EN1_ACV] || p[P_EN1_DCV]) {
        if (st == 1u && p[P_EN1_ACV]) {
            out = env_bend(e, p[P_EN1_ACV]);
            v->erraw = (int16_t)e;
            v->erout = (int16_t)out;
        } else if (st == 2u && p[P_EN1_DCV]) {
            int32_t sus = (int32_t)p[P_SUS] << 8, den = 32767 - sus;
            if (den > 0 && e >= sus)
                out = sus + env_bend((e - sus) * 32767 / den, p[P_EN1_DCV]) * den / 32767;
            v->erraw = (int16_t)e;
            v->erout = (int16_t)out;
        } else if (st == 3u && p[P_EN1_DCV] && v->erraw > 0) {
            int32_t x = e * 32767 / v->erraw;
            out = env_bend(x > 32767 ? 32767 : x, p[P_EN1_DCV]) * v->erout / 32767;
        } else if (st == 1u && v->erraw == 0)
            v->erout = 0;
    }
    if (p[P_EN1_CRV])                                   /* (Phase 3) CURVE: the level through the drawn response */
        out = cv_at(&p[P_CV(4, 0)], (uint32_t)out << 1);
    if (p[P_EN1_VEL] && st >= 1u && st <= 3u)           /* VEL: 127 = a soft note's envelope is nearly flat 0 */
        out = mulq15(out, 32767 - p[P_EN1_VEL] * (127 - (int32_t)v->vel) * 2);
    return out;
}
static int32_t env_core(track_t *t, voice_t *v)
{
    const int16_t *p = t->p;
    int32_t sus = (int32_t)p[P_SUS] << 17;              /* Q24 */
    switch (v->stage) {
    case 1:
        if (p[P_EN1_DLY] && v->ecnt < env_wait(p[P_EN1_DLY])) {   /* DELAY: still, at the level it started from */
            v->ecnt++;
            break;
        }
        if (ENGINES[t->engine % NENGINES] == &ENG_MINI) {   /* (2026-11-11) FMINI, after FMini-1: the Minimoog's capacitor charges
                                                         * toward a level above full: a concave rise that ends in a corner */
            int32_t d = (int32_t)(yh_l(yh_l((5 << 22) - v->env, (int32_t)(ENV_LIN[p[P_ATK] & 127] >> 1)), 824) >> 32); /* (CHRYSALITH: yh_l, CPU.md) */
            v->env += d < 1 ? 1 : d;
        } else
            v->env += (int32_t)ENV_LIN[p[P_ATK] & 127];
        if (v->env >= (1 << 24)) {
            v->env = 1 << 24;
            v->stage = 2;
            v->ecnt = 0;                                /* (the HOLD counts from here) */
        }
        break;
    case 2:
        if (p[P_EN1_HLD] && v->ecnt < env_wait(p[P_EN1_HLD])) {   /* HOLD: at the top, before the decay */
            v->ecnt++;
            break;
        }
        v->env += mulq16(sus - v->env, ENV_EXP[clamp(p[P_DEC] + v->henv, 0, 127)]);
        if (p[P_ELOOP] > 0 && v->gate && v->env - sus < (1 << 18))   /* (0.4) LOOP: at the sustain (within
                                                         * 1/64), held: the attack again from here (an ADSR-shaped LFO) */
        {
            v->stage = 1;
            v->ecnt = 0xFFFFu;                          /* (a loop does not wait through the DELAY again) */
        }
        break;
    case 3:
        v->env -= mulq16(v->env, ENV_EXP[clamp(p[P_REL] + v->henv, 0, 127)]);
        if (v->env < (1 << 12)) {
            if (rel_lifted(p)) {                        /* (chord-harp fork) faded, not cut */
                v->kfade = 0;
                v->stage = 4;
            } else {
                v->env = 0;
                v->stage = 0;
                v->active = 0;
            }
        }
        break;
    case 4:                                             /* given up (another part, the load): it fades out. (Yehnah
                                                         * 0.6.74) A half cosine over 6 blocks (~4.4 ms), each block's
                                                         * ramp between (KFADE: each block's gain over the last's):
                                                         * gentle in and out. One block (0.7 ms, full to 0, as before)
                                                         * clicked on every steal, a bass note most; longer would keep
                                                         * more voices rendering under load */
    {
        static const uint8_t KFADE[6] = {239, 206, 171, 128, 69, 0};
        v->env = (int32_t)(yh_l(v->env, KFADE[v->kfade < 6u ? v->kfade : 5u]) >> 8); /* (CHRYSALITH: yh_l, CPU.md) */
        v->kfade++;
        if (v->kfade >= 6u || !v->env) {
            v->env = 0;
            v->stage = 0;
            v->active = 0;
        }
        break;
    }
    default:
        v->env = 0;
        break;
    }
    return v->env >> 9;
}

_Static_assert(P_EN3_DLY == P_EN2_DLY + 10 && P_EN2_LOOP == P_EN2_DLY + 9 && P_EN2_ACV == P_EN2_DLY + 6 &&
               P_EN2_SUS == P_EN2_DLY + 4, "ENV 2 / 3: DLY ATK HLD DEC SUS REL ACV DCV VEL LOOP");
/* (MOD-PLAN Phase 2) ENV 2 / ENV 3 (k 0 / 1) of a voice, one control tick: ENV 1's shape (DELAY ATK HOLD DEC SUS REL, the
 * curves, VEL, LOOP) on its own state; the release follows the voice's gate. Q15. Run only for a voice a matrix slot reads */
YH_RAM static __attribute__((noinline)) int32_t env_x(track_t *t, voice_t *v, uint32_t k)
{
    const int16_t *p = &t->p[P_EN2_DLY + 10u * k];
    envx_t *x = &v->ex[k];
    int32_t sus = (int32_t)p[4] << 17, e, out;
    uint32_t st = x->stage;
    if (!v->gate && st && st < 3u)
        x->stage = st = 3;
    switch (st) {
    case 1:
        if (p[0] && x->cnt < env_wait(p[0])) {
            x->cnt++;
            break;
        }
        x->env += (int32_t)ENV_LIN[p[1] & 127];
        if (x->env >= (1 << 24)) {
            x->env = 1 << 24;
            x->stage = 2;
            x->cnt = 0;
        }
        break;
    case 2:
        if (p[2] && x->cnt < env_wait(p[2])) {
            x->cnt++;
            break;
        }
        x->env += mulq16(sus - x->env, ENV_EXP[p[3] & 127]);
        if (p[9] > 0 && v->gate && x->env - sus < (1 << 18)) {   /* LOOP: the attack again from the sustain */
            x->stage = 1;
            x->cnt = 0xFFFFu;
        }
        break;
    case 3:
        x->env -= mulq16(x->env, ENV_EXP[p[5] & 127]);
        if (x->env < (1 << 12)) {
            x->env = 0;
            x->stage = 0;
        }
        break;
    default:
        x->env = 0;
        break;
    }
    e = out = x->env >> 9;
    st = x->stage;
    if (st == 1u && p[6]) {
        out = env_bend(e, p[6]);
        x->raw0 = (int16_t)e;
        x->out0 = (int16_t)out;
    } else if (st == 2u && p[7]) {
        int32_t s16 = (int32_t)p[4] << 8, den = 32767 - s16;
        if (den > 0 && e >= s16)
            out = s16 + env_bend((e - s16) * 32767 / den, p[7]) * den / 32767;
        x->raw0 = (int16_t)e;
        x->out0 = (int16_t)out;
    } else if (st == 3u && p[7] && x->raw0 > 0) {
        int32_t r = e * 32767 / x->raw0;
        out = env_bend(r > 32767 ? 32767 : r, p[7]) * x->out0 / 32767;
    }
    if (t->p[k ? P_EN3_CRV : P_EN2_CRV])               /* (Phase 3) CURVE */
        out = cv_at(&t->p[P_CV(5u + k, 0)], (uint32_t)out << 1);
    if (p[8] && st >= 1u && st <= 3u)                   /* VEL: as ENV 1's */
        out = mulq15(out, 32767 - p[8] * (127 - (int32_t)v->vel) * 2);
    return out;
}

/* (the shared oscillator section) OSC+: one more oscillator under a voice, at the voice's pitch (OCT, FINE), added to the part's
 * sum after the engine's render, under the same amplitude ramp: LEVEL, WAVE (SIN TRI SAW PULSE, PW the width 5..95 %), SYNC
 * (> 0: it is the slave of a master at the pitch, restarted at each master cycle, running up to 8 x faster: the hard-sync sweep) */
YH_RAM static __attribute__((noinline)) void ox_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t inc = p[P_OX_OCT] < 0 ? m->inc >> (uint32_t)-p[P_OX_OCT] : m->inc << (uint32_t)p[P_OX_OCT], i;
    uint32_t mph = v->oxph[1], sph = v->oxph[0], sinc, pw = 214748365u + (uint32_t)p[P_OX_PW] * 30432000u;
    int32_t g = p[P_OX_LVL] * 129, a = m->amp0, da = (m->amp1 - m->amp0) / (int32_t)n, wave = p[P_OX_WAVE];
    inc += (uint32_t)((int32_t)(inc >> 12) * (p[P_OX_FINE] * 2367 / 1000));
    sinc = p[P_OX_SYNC] ? inc + (inc >> 8) * (uint32_t)(p[P_OX_SYNC] * 7u * 256u / 127u) : inc;
    for (i = 0; i < n; i++) {
        int32_t s;
        a += da;
        if (p[P_OX_SYNC]) {
            uint32_t was = mph;
            mph += inc;
            sph += sinc;
            if (mph < was)
                sph = 0;
        } else
            sph += inc;
        s = wave == 1 ? osc_tri(sph) : wave == 2 ? osc_saw(sph, sinc) : wave == 3 ? osc_pulse(sph, sinc, pw) : osc_sine(sph);
        out[i] += mulq15(mulq15(s, g), a);
    }
    v->oxph[0] = sph;
    v->oxph[1] = mph;
}

/* (chord-harp fork: Clipper's voice.c, fbd8434) Clipper 0.9, VINTAGE (DRIFT > VINTG): the voices of an analog polysynth
 * are never quite alike (the Prophet-5's "slop"): each voice here has its own small tuning error and filter offset (its
 * "card", fixed), a slow drift of its pitch (a random walk, a new target every second or so) and each note a little of
 * its own. At 127: the card +-6 cents, the drift +-5, the note +-2, the filter +-1.5 steps; 0: nothing, bit for bit */
static int32_t vcard(uint32_t k, uint32_t salt)         /* the voice card's value, Q15 */
{
    uint32_t h = (k + 1u) * 0x9E3779B1u ^ (salt + 7u) * 0x85EBCA77u;
    h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12;
    return (int32_t)(h >> 16) - 32768;
}
static uint32_t vint_clk[NTRK];                         /* (chord-harp fork) the track's blocks: the drift's own clock, so a
                                                         * track drifts the same alone (a stem) as in the mix (no rng()) */
static int32_t vintage_pitch(voice_t *v, uint32_t k, int32_t vint)   /* 1/4096 semitone; once a block */
{
    int32_t h = vcard(k, vint_clk[(k / NVOICE) % NTRK] + 2u);
    if ((h & 1023) < 2)                                 /* (~1.4 s between targets) */
        v->vdtgt = (int16_t)vcard(k, vint_clk[(k / NVOICE) % NTRK] + 0x51EDu);
    v->vdrift = (int16_t)(v->vdrift + ((v->vdtgt - v->vdrift) >> 9));
    return ((((vcard(k, 0u) * 246) >> 15) + ((v->vdrift * 205) >> 15) + ((v->mrnd * 82) >> 15)) * vint) >> 7;
}

/* (0.7.8) DRIFT: each voice its own slow value noise (mod.c drift_noise), on the track's blocks */
static uint32_t drift_clk[NTRK];

/* render one block of a part into out (cleared here); returns the voices rendered */
/* Channel bend is live performance state, outside projects/presets. Q8 semitones. */
static int32_t midi_bend_q8[NTRK], midi_bend_target[NTRK];
/* (the microtuning gap) P_TEMPER: each note's offset from 12-TET by its degree above the part's ROOT, in 1/16 semitone (6.25 ct):
 * JUST 5-limit, PYTHAGOREAN, 1/4-comma MEANTONE, WERCKMEISTER III, maqam RAST (the 3rd and 7th a quarter tone down) */
static const int8_t TEMPER_OFF[5][12] = {
    {0, 2, 1, 3, -2, 0, -2, 0, 2, -3, 3, -2},
    {0, -2, 1, -1, 1, 0, 2, 0, -1, 1, -1, 2},
    {0, -4, -1, 2, -2, 1, -3, -1, -1, -2, 1, -3},
    {0, -2, -1, -1, -1, 0, -2, -1, -1, 0, -1, -2},
    {0, 0, 0, 0, -8, 0, 0, 0, 0, 0, 0, -8}};
/* what the main loop sets for every part: the current chord's notes and key (RESONATOR), a count of chord changes
 * (FREEZE takes the new chord), a 1/16 at the tempo (samples). Each core's layers read it through ly_gp[core]: the
 * live one, or a chunk's copy for a part split over the cores (synth.c split_fx: its layers a chunk behind) */
typedef struct {
    uint8_t ch[6], chn, key, chgen, root;   /* (root: the chord's root, a pitch class: TEMPER DYNAMIC, voice.c; in what was padding) */
    uint8_t ov[3];                          /* (TEMPER DYNAMIC's own tunings for a pitch class: its pitch class in the low four bits, 15 none, its tuning in
                                             * 1/16 semitone in the high four. [0] the 6th of a chord with a 5th and a 9th, the Pythagorean one (5th + 9:8);
                                             * [1] DYN+TOP's note over the top: the top's own tuning and the pure interval over it; [2] DYN SEPT's 7:4 seventh of a chord with a major third and a minor seventh) */
    uint16_t six;                           /* (a 1/16 in samples: 256 .. 16537 at 40 BPM, 16 bits: the ov table's third byte took the padding) */
} ly_gv_t;
static volatile ly_gv_t ly_gl = {.six = 7350};        /* (90 BPM) */
static int32_t temper_off(const track_t *t, int32_t pitch16)
{
    const int32_t m = t->p[P_TEMPER], k = ((pitch16 + 8) >> 4) + 120;
    int32_t d;
    if (m <= 0 || m > 8)
        return 0;
    if (m < 6)
        return TEMPER_OFF[m - 1][(k - t->p[P_ROOT]) % 12];
    /* (DYNAMIC, 6: the JUST row from the sounding chord's root, every chord pure and its root at its 12-TET pitch; 7 DYN+TOP too adds a note over each chord, app.c chord_notes; 8 DYN SEPT the dominant 7th as 7:4) */
    for (d = m - 6; d >= 0; d--)                           /* (the chord's own tunings, ov: 6 the first, 7 two, 8 all three) */
        if ((ly_gl.ov[d] & 15) == (uint32_t)k % 12u)
            return (int8_t)ly_gl.ov[d] >> 4;
    return TEMPER_OFF[0][(k - ly_gl.root) % 12];
}
/* (chord-harp fork) HARP / PROG's bend keys (seq.c harp_bend_k): the bend they hold (1/256 semitone), and where it is on
 * the way there (a short glide: ~1/12 of the way a block, ~30 ms) */
/* (2026-12-18, BEND) a chord's lowest and highest note bent on their own: the note + 1 (0 none), the bend now and its goal, in 1/16 semitone */
/* (NOTES) five roles by note (lowest, highest, third, fifth, colour) and INNER (between the lowest and the highest): the bend of each, 1/16 semitone */
static uint8_t nb_note[NTRK][5];
static int16_t nb_cur[NTRK][6];
static int16_t syn_lb[NTRK];                            /* the live bend (1/16 semitone: the bend keys' now) and what it bends (synth.c) */
static uint8_t syn_bt[NTRK];
/* the notes bent: TOP, LOW, TOP+LOW, SPREAD (the two apart), ALL (the part: not here), 3RD, 5TH, COLOUR, INNER; by role: lowest, highest, 3rd, 5th, colour, inner */
static const int8_t NB_W[9][6] = {{0, 1, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0}, {-1, 1, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0},
                                  {0, 0, 1, 0, 0, 0}, {0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 1, 0}, {0, 0, 0, 0, 0, 1}};
#define NB_GOAL(ti, j) (NB_W[syn_bt[ti]][j] * syn_lb[ti])
static __attribute__((noinline)) void nb_glide(uint32_t ti)
{
    uint32_t i;
    for (i = 0; i < 6u; i++) {
        int32_t d = NB_GOAL(ti, i) - nb_cur[ti][i];
        nb_cur[ti][i] = (int16_t)(nb_cur[ti][i] + (d > 0 ? (d < 4 ? d : (d + 7) / 8) : (d > -4 ? d : (d - 7) / 8)));
    }
}
static __attribute__((noinline)) int32_t nb_off(uint32_t ti, uint32_t note)   /* (flash: called far from the RAM render) */
{
    const uint8_t *q = nb_note[ti], n1 = (uint8_t)(note + 1u);
    int32_t s = 0;
    uint32_t j;
    for (j = 0; j < 5u; j++)
        if (q[j] == n1)
            s += nb_cur[ti][j];
    if (q[0] && n1 > q[0] && n1 < q[1])
        s += nb_cur[ti][5];
    return s;
}
static uint32_t track_render(track_t *t, int32_t *out, uint32_t n)
{
    const engine_t *e = ENGINES[t->engine];
    const int16_t *p = t->p;
    uint32_t i;
    int32_t lfo = mulq15(t->lfo_val, t->lfo_fade);
    /* TUNE in cents: whole 1/16 semitones in the pitch, the rest as a fine factor (no dead zone) */
    int32_t tune = song.g[G_TUNE] >= 0 ? song.g[G_TUNE] * 16 / 100 : -((-song.g[G_TUNE] * 16 + 99) / 100);
    int32_t tune_fine = (song.g[G_TUNE] * 16 - tune * 100) * 2367 / 16000;   /* rest, in 1/4096 (1 ct = 2.367) */
    int32_t bend, bend16, bend_fine;
    uint32_t ti = (uint32_t)(t - trk), gl_go = 1;
    if (ENGINES[eng_idx(t->eng_req)] == &ENG_DRUM) {
        midi_bend_q8[ti] = midi_bend_target[ti] = 0;
    } else {
        int32_t d = midi_bend_target[ti] - midi_bend_q8[ti];
        /* ~6 ms smoothing, with an exact landing (no permanent small offset). */
        midi_bend_q8[ti] += d > 0 ? (d < 4 ? d : (d + 3) / 4) : (d > -4 ? d : (d - 3) / 4);
    }
    YH_FAR(nb_glide)(ti);                               /* (BEND) the roles' bends glide to their goals */
    bend = midi_bend_q8[ti];
    bend16 = bend >= 0 ? bend / 16 : -((-bend + 15) / 16);
    bend_fine = (bend - bend16 * 16) * 2367 / 2560;
    uint32_t nr = 0, fade = t->xf_on && t->xf, snap = fade && xf_snap_t == ti;
    int32_t damt;
    int16_t pe_new[8], p_new[P_COUNT];
    for (i = 0; i < n; i++)
        out[i] = 0;
    if (snap) {                                         /* (0.6.13) a sound load: the whole sound as it was */
        memcpy(p_new, t->p, sizeof p_new);
        memcpy(t->p, xf_snap, sizeof p_new);
    } else if (fade)                                    /* engine switch: the old engine, its own values */
        for (i = 0; i < 8u; i++) {
            pe_new[i] = t->p[P_E0 + i];
            t->p[P_E0 + i] = t->pe_old[i];
        }
    track_lfo_tick(t);
    if (MOD.on && MOD.lmask) {                          /* (MOD-PLAN Phase 2) LFO 2..4: only the ones a matrix slot reads */
        uint32_t k;
        for (k = 0; k < 3u; k++)
            if (MOD.lmask >> k & 1u)
                lfo_x_tick(t, k);
    }
    dx_xon = 0;                                         /* (0.6.48) a DRUM part's IMAGE and SENDs (eng_drum.c) */
    if (e == &ENG_DRUM)
        drum_side_begin(t, n);
    {   /* (2026-11-11) FMINI: FMini-1's glide moves every 12th block (its build's GLIDE_SLOW: 12x slower than Felucca's, which the
         * other engines keep); gl_slow counts the blocks */
        static uint8_t gl_slow[NTRK];
        gl_slow[ti % NTRK] = (uint8_t)(gl_slow[ti % NTRK] >= 11u ? 0u : gl_slow[ti % NTRK] + 1u);
        gl_go = e != &ENG_MINI || gl_slow[ti % NTRK] == 0u;
    }
    if (e->block)                                       /* the engine's per-part work (WHEEL: bars, rotor) */
        e->block(t);
    BN2_LAP(BN_TR_PRE);
    damt = e == &ENG_DRUM ? 0 : 127 - clamp(p[P_DRIFT], 0, 127);   /* (0.7.8) DRIFT, 127 stored = 0 % */
    if (damt)
        drift_clk[ti]++;
    /* (chord-harp fork: Clipper 0.3's) the mod wheel's destination (P_MWDST; CC1, t->mw) and velocity to the cutoff
     * (P_VELF); VIB and TREM ride a vibrato LFO of their own (~5.5 Hz sine), WAH the sound's LFO. VINTAGE (P_VINT) */
    static uint32_t vib_ph[NTRK];
    int32_t mw = p[P_MWDST] ? t->mw : 0,
            vint = e == &ENG_DRUM ? 0 : clamp(p[P_VINT], 0, 127), vib = 0;
    if (vint)
        vint_clk[ti % NTRK]++;
    if (mw && (p[P_MWDST] == MWD_VIB || p[P_MWDST] == MWD_TREM)) {
        vib_ph[ti % NTRK] += 535642u * n;
        vib = osc_sine(vib_ph[ti % NTRK]);
    }
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &t->v[i];
        vmod_t m;
        int32_t env, pitch, dfine, dcut, fsum;
        if (!v->active)
            continue;
        {
            env = env_tick(t, v);
            if (e->ownenv && v->active) {               /* the engine's envelopes (FM6): they end the voice */
                if (e->done(t, v)) {
                    v->active = v->gate = 0;
                    v->stage = 0;
                    v->env = v->env_out = 0;
                    continue;
                }
                if (v->stage != 4u) {                   /* (0.6.74: given up, env_tick's fade) */
                    v->env = 1 << 24;                   /* (the ADSR's release never ends it) */
                    env = 32767;
                }
            }
            if (e->amp)                                 /* the engine's own amplitude curve */
                env = e->amp(t, v, env);
            m.envq15 = e->ownenv ? 0 : e->fenv ? e->fenv(t, v, env) : env;
            m.amp1 = e->ownenv ? env : mulq15(env, v->vel * 258);
            if (p[P_LD_AMP])
                m.amp1 = mulq15(m.amp1, 32767 - mulq15((lfo + 32768) >> 1, p[P_LD_AMP] * 258));
            if (mw && p[P_MWDST] == MWD_TREM)           /* (Clipper's) TREM: up to 60 % of the level away */
                m.amp1 = mulq15(m.amp1, 32767 - mulq15((vib + 32768) >> 1, mw * 155));
            if (fade)                                   /* linear to 0 over the fade */
                m.amp1 = m.amp1 * (int32_t)(t->xf - 1u) / (int32_t)(t->xf_len ? t->xf_len : XF_BLOCKS);
            else if (t->xin)                            /* (0.6.41) in, linear, after a switch or a dip */
                m.amp1 = m.amp1 * (int32_t)(t->xin_len - t->xin + 1u) / (int32_t)(t->xin_len + 1u);
            if (v->fin_d) {                             /* (0.6.81) a chord glide's new note, in as it glides */
                int32_t r = v->pitch16 - v->pitch_cur;
                r = r < 0 ? -r : r;
                if (r >= (int32_t)v->fin_d) r = v->fin_d - 1;
                m.amp1 = m.amp1 * ((int32_t)v->fin_d - r) / (int32_t)v->fin_d;
                if (!r) v->fin_d = 0;
            }
            m.amp0 = v->env_out;
            v->env_out = m.amp1;
        }
        if (v->pitch_cur != v->pitch16 && gl_go) {      /* glide (FMINI: every 12th block) */
            int32_t d = v->pitch16 - v->pitch_cur;
            int32_t st;
            if (v->gstep) {                             /* TIME: Q8, the fraction carried (0.6.82) */
                int32_t q = v->gacc + v->gstep;
                st = q >> 8;
                v->gacc = (uint8_t)(q & 255);
            } else {
                st = (int32_t)(ENV_LIN[(p[P_GLIDE] ? p[P_GLIDE] : 40) & 127] >> 14);   /* slide: ~45 ms */
                if (st < 1)
                    st = 1;
            }
            v->pitch_cur += d > 0 ? (d < st ? d : st) : (-d < st ? d : -st);
        }
        if (!env && !m.amp0 && v->stage == 2 && !e->sampled)
            continue;                                   /* held at a silent sustain (SUS 0): nothing to render */
        pitch = v->pitch_cur + temper_off(t, v->pitch16) + t->pfx_pit + tune + bend16 +
                YH_FAR(nb_off)(ti, v->note) + ((lfo * p[P_LD_PIT] * 3) >> 15) + ((m.envq15 * p[P_ED_PIT] * 3) >> 15);
        m.pitch16 = clamp(pitch, 0, 2047);
        m.inc = pitch_inc(m.pitch16);
        dfine = dcut = 0;
        if (damt) {                                     /* (0.7.8) DRIFT: up to ~27 ct, and the filter a little */
            dfine = (drift_noise(ti * 8u + i * 1013u, drift_clk[ti] + i * 397u, 10u) * damt) >> 16;   /* (~0.74 s) */
            dcut = (drift_noise(ti * 8u + i * 1013u + 0x5bd1u, drift_clk[ti] + i * 211u, 11u) * damt) >> 12;   /* (~1.5 s) */
        }
        fsum = v->fine + tune_fine + bend_fine + dfine;
        if (vint || (mw && p[P_MWDST] == MWD_VIB)) {    /* (Clipper's) VINTAGE, VIB (up to +-half a semitone): 1/4096
                                                         * semitone, as fine (1/16 st = 14.8) */
            int32_t q = (mw && p[P_MWDST] == MWD_VIB ? (vib * mw) >> 11 : 0) +
                        (vint ? vintage_pitch(v, ti * NVOICE + i, vint) : 0);
            fsum += (q * 3792) >> 16;
        }
        m.fine = fsum;
        memset(m.x, 0, sizeof m.x);
        if (fsum)                                       /* residual below 1/16 semitone */
            m.inc += (uint32_t)((int32_t)(m.inc >> 12) * fsum);
        m.cutoff = ((lfo * p[P_LD_FLT]) >> 7) + ((m.envq15 * p[P_ED_FLT]) >> 7) + dcut;
        if (v->vel > 110)                               /* accent opens the filter with the env */
            m.cutoff += (m.envq15 * 24) >> 7;
        m.shape = (64 << 8) + ((lfo * p[P_LD_SHP]) >> 7) + ((m.envq15 * p[P_ED_SHP]) >> 7);
        /* (Clipper's) VEL>F: around velocity 96, up to ~2 octaves up (127) and ~4.5 down (32); the wheel's CUT: up to ~4
         * octaves, WAH: the sound's LFO on the cutoff, up to ~+-2 octaves, SHP: the shape up to its top; VINTAGE: each
         * voice's filter a little off */
        if (p[P_VELF])
            m.cutoff += ((int32_t)v->vel - 96) * p[P_VELF] * 4;
        if (p[P_KTRK])                                  /* (chord-harp fork) KEY>F: 1:1 (100 %) = 14 cutoff steps an octave */
            m.cutoff += ((v->pitch16 - 60 * 16) * p[P_KTRK] * 48) >> 8;
        if (mw) {
            if (p[P_MWDST] == MWD_CUT)
                m.cutoff += mw * 120;
            else if (p[P_MWDST] == MWD_WAH)
                m.cutoff += (lfo * mw) >> 9;
            else if (p[P_MWDST] == MWD_SHP)
                m.shape = clamp(m.shape + mw * 128, 0, 127 << 8);
        }
        if (vint)
            m.cutoff += ((vcard(ti * NVOICE + i, 1u) * 400) >> 15) * vint >> 7;
        if (MOD.on)                                     /* the modulation matrix (mod.c) */
            mod_voice(t, v, &m, fsum);
        BN2_LAP(BN_TR_VMOD);
        if (p[P_OX_LVL] && sys_load != LOAD_ECO && !e->sampled && !e->oneshot) {  /* (the shared oscillator section) OSC+ */
            if (e->ownenv) {            /* an engine with its own envelope renders at 1.0: OSC+ follows what the engine put out (a held tone, then a click, without it) */
                int32_t pre[CTL], pk = 0, old = v->oxlv, nw;
                uint32_t j;
                vmod_t mo;
                mo.inc = m.inc, mo.pitch16 = m.pitch16, mo.amp0 = m.amp0, mo.amp1 = m.amp1, mo.cutoff = m.cutoff, mo.shape = m.shape, mo.envq15 = m.envq15, mo.fine = m.fine;   /* (field by field: the whole struct's copy became a call to memcpy in XIP, which RAM code may not make); x is for ALLOY, not read here */
                memset(mo.x, 0, sizeof mo.x);
                memcpy(pre, out, n * sizeof pre[0]);
                e->render(t, v, out, n, &m);
                for (j = 0; j < n; j++) {
                    int32_t d = out[j] - pre[j];
                    d = d < 0 ? -d : d;
                    pk = d > pk ? d : pk;
                }
                pk = pk > 32767 ? 32767 : pk;
                nw = pk > old ? pk : old - ((old + 127) >> 7);   /* (up at once, down over ~0.1 s: a bass note's waves are slower than a block) */
                v->oxlv = (int16_t)nw;
                mo.amp0 = old;
                mo.amp1 = nw;
                ox_render(t, v, out, n, &mo);
            } else {
                e->render(t, v, out, n, &m);
                ox_render(t, v, out, n, &m);
            }
        } else
            e->render(t, v, out, n, &m);
        BN2_LAP(BN_ENG0 + eng_idx(t->engine));
        nr++;
    }
    if (nr && e == &ENG_DRUM)                           /* (0.6.16) DRUM-X: DRV and the knee on the kit's sum */
        YH_FAR(drum_bus)(t, out, n);   /* (CHRYSALITH: YH_FAR) */
    if (nr && (t->p[P_FTYPE] || t->p[P_FCUT] < 127 || t->p[P_FRES] || t->p[P_FDRV] || tf_on[(uint32_t)(t - trk) % NTRK] ||
               ((e == &ENG_WHEEL || e == &ENG_DRUM) && (t->p[P_LD_FLT] || t->p[P_ED_FLT])) ||   /* (0.6.81: their
                                                         * only filter, for the LFO / ENV -> FILTER) */
               tf_xb[(uint32_t)(t - trk) % NTRK] || tf_cmb[(uint32_t)(t - trk) % NTRK]))
        /* (0.5) the FILTER (track_post); 0.6.8: and a block more to leave the chain (track_filter's fade) */
        track_post(t, e, out, n);
    if (nr)
        track_fx(t, out, n);                            /* (chord-harp fork) FX > PHASER; the effects gap: EQ, COMP, FLANGER, in order */
    if (snap)
        memcpy(t->p, p_new, sizeof p_new);
    else if (fade)
        for (i = 0; i < 8u; i++)
            t->p[P_E0 + i] = pe_new[i];
    if (!fade && t->xin)
        t->xin--;                                       /* (0.6.41) the fade-in's next block */
    if (fade && !--t->xf && snap)
        xf_snap_t = 0xFFu;                              /* (faded out: the snapshot done with) */
    BN2_LAP(BN_TR_POST);
    return nr;
}
