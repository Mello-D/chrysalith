/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's layers (docs/DESIGN.md §1.4): effects a track's controls add ON TOP of its untouched instrument, per
 * part, between the voices and the mix. Each is 0 (not there) .. 1; a part with every layer at 0 skips them all and
 * its sound is exactly the instrument's.
 *
 * The cheap set (float, 32-bit only: the CPU erratum), in this order along the chain:
 *   SATURATION    tape: compression, the highs rounded, a low head bump
 *   OVERDRIVE     soft clip, warmth to grit (the level kept)
 *   WAVEFOLDER    the wave folded back on itself: a metallic edge
 *   RING MOD      times a sine on the chord's root: bell-like sidebands
 *   PITCH WOBBLE  slow pitch drift and a fast flutter (a modulated delay)
 *   TAPE WEAR     the top fading, hiss, an occasional dropout
 *   BITCRUSH      fewer bits, a lower sample rate
 *   LOW-PASS      a low-pass closing, as through a wall
 *   CRACKLE       crackle and hiss that grow with the playing
 *   PHASER        six all-passes swept slowly over four octaves, fed back
 *   CHORUS        detuned copies spread wide (the part turns stereo here); a mode: I, II, I + II, ensemble, vibrato,
 *                 rotary slow and fast
 *   AUTO-PAN      left / right tremolo
 *   DOWNSAMPLE    the sample held: a lower rate, aliasing (no fewer bits)
 *   AMP           a valve amp: driven, asymmetric, through a speaker's band
 *   AM RADIO      a band (high-pass, low-pass narrowing), clipped, mains hum and static
 *   OLD PHONE     a narrower band, a carbon microphone's uneven clip, line hiss
 *   SPUTTER FUZZ  a fuzz that starves: notes cut out as they fade, and now and then a dropout
 *   FORMANT       vowels, "ooh" to "aah", the sound through two resonances, drifting a little
 *   (the grit above, from SATURATION to the band, is level-matched as a whole: no grit is a volume knob)
 *   PATTERN       K1, on the tempo (from the bar while playing, free-running when stopped), one of seven, each in
 *                 five rhythms (the tables below): CHOP (a
 *                 gate's pattern), ECHO TAPS (three taps: 1/32, 1/16, dotted 1/16), PULSE (a pump on each beat, the
 *                 sides by 1/8), RETRIGGER (the 1/32 at a step's start repeated, some up an octave or a fifth, one
 *                 down), RESONATOR STEPS (a narrow resonance stepping through the chord's notes by 1/8), FILTER STEPS
 *                 (a resonant low-pass's cutoff by 1/16), REVERSE (every other 1/8 the last one backwards)
 *   GLITCH        on a step now and then: the last 1/64 stuttered, the last 1/16 backwards, or a gap
 *   TAPE STOP     on a beat now and then: the sound brakes to a stop over 3/16, a 1/16 silent, then live again
 *   ECHO WARP     the delay's time wandering (its echoes bending in pitch), its feedback towards running away
 *   PLAY OF COLOUR  the shimmer on, its interval chosen again at random every 1/8 now and then
 *   SUB OCTAVE, OCTAVE UP  the octaver (HARMONY and VOICING on a mono preset, which plays one note at a time): a
 *                 flip-flop on the wave's crossings an octave down, as a pedal's; the wave rectified an octave up
 * (ENGINE CHAOS is synth.c's: the preset's own parameters, not a layer.)
 *   DELAY         tempo-synced ping-pong, darker with feedback; a mode: its rhythm, 1/16 .. dotted 1/4 (the lines store
 *                 every 2nd, 4th or 8th sample, so a 1/4 fits)
 * The pattern buffer (ECHO TAPS, RETRIGGER, REVERSE, PITCH STEPS, SCRATCH; GLITCH; TAPE STOP) is a pool of two for the
 * four parts (2026-11-28, the user: 32 KB of SRAM for code): a third part asking waits with those off, the sound
 * through as it is, until one lets go (or one asleep gives its own up): ly_pat_plan, at a chunk's start.
 * The heavy set shares ONE 8 KB ring a track (ly_ring, 4096 x 16 bits), so the pool holds (the WOW and CHORUS lines are
 * 16 bits too, which paid for it). A part's heavy layers take the ring one at a time: the strongest owns it (it keeps it
 * while above 1 %), the others are silent until it lets go. A crystal should put two of them on different controls
 * only where one is enough at a time.
 *   RESONATOR  four combs (1024 samples each, the ring in four) tuned to the current chord's notes (synth_chord_tune),
 *              each ringing as long (T60 0.6 .. 6 s: SYN_LY_RESLEN), at one level, bowed: noise at the
 *              sound's level, so a note the chord lacks rings too;
 *              a mode: which notes (the root, root and fifth, the root low, the chord, the chord two octaves up,
 *              the key's tonic and fifth, a cluster)
 *   SHIMMER    the sound shifted up (a mode: the interval; an octave by default), fed back through the ring, damped
 *   FREEZE     the ring's last 70 ms held as a drone: two crossfading heads, a random start each loop
 *   GRAINS     a cloud of short windowed grains (octave down .. up, panned) from the last 90 ms, before the echo
 * One unit with synth.c (included there, after the engines). Called from the audio interrupt (lay_block); the main
 * loop writes the targets (synth_layers). */
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#include <stdio.h>
#include <stdlib.h>
#endif
#ifdef __PI32V2__
#define LY_POOL __attribute__((section(".pool")))   /* (the FM-1: big zeroed buffers in the pool) */
#else
#define LY_POOL
#endif

#define LY_REF 16384.0f                              /* the layers' unity: a part's value of 1.0 */
#define LY_WN 512u                                   /* WOW's delay line (a mask + 1) */
#define LY_CN 1152u                                  /* CHORUS's (its taps reach 1062 back; it wraps by compare) */
#define LY_EN 4096u                                  /* ECHO's, two lines (ping-pong), 16 bits, every 2nd sample at least
                                                      * (2026-11-23: half the memory; the echoes darken anyway) */
#define LY_PN 8192u                                  /* the pattern buffer: the sound before the patterns, every 2nd
                                                      * sample (371 ms), for RETRIGGER, REVERSE, ECHO TAPS, GLITCH and
                                                      * TAPE STOP (a mask + 1) */
#define LY_NPAT 2u                                   /* pattern buffers for the four parts (2026-11-28, the user: SRAM
                                                      * for code; the tests never had more than none in use at once) */
#define LY_RVMAX ((float)(LY_PN - 256u))            /* backwards from a capture while the buffer records on: this
                                                      * many samples at most (its span, 186 ms) */
#define LY_PSW 2048.0f                               /* PITCH STEPS' window, samples (46 ms) */
#define LY_HN 4096u                                  /* the heavy ring (a mask + 1), 16 bits */
#define LY_RWET 0.032f                              /* the RESONATOR's level, every choice (RW) alike */
#define LY_RNZ 40.0f                                /* the RESONATOR's bow (noise at the level) */
#define LY_QUIET (3u * 44100u)                       /* a part's layers sleep this long after its last sound in .. */
#define LY_SLEEP_PK 24                               /* .. once their own sound is under this (LY_REF: -56 dB) */
#ifndef LY_RQ
#define LY_RQ 2u                                     /* RESONATOR's combs: 1 sample in LY_RQ (2 or 4; 4 duller: the
                                                      * user picked 2, 2026-11-27) */
#endif
#define LY_NG 6u                                     /* GRAINS' voices */
enum { HV_NONE, HV_RES, HV_SHIM, HV_GRAINS, HV_FREEZE };

typedef struct {
    float c[SYN_NLAYERS];                            /* where each layer is (glided to its target) */
    float sat_lp, sat_bump, wear_lp, wear_n, wear_g, mf1, mf2, d_env, d_click, ec_lp;
    float et_l, et_r;                                /* DELAY's repeats coloured (§1.3c's tone) */
    float dv_l1, dv_l2, dv_pl;                       /* BASS drive: the low end's two poles, the driven band's low-pass (2026-12-05, M-PYRE's track_bass) */
    float dv_lp, dv_h;                               /* OVERDRIVE's tone; its DC out (2026-12-05, after M-PYRE's amp.c amp_dc: ~9 Hz) */
    float gl_ch, ts_ch, ts_len, ts_still;            /* GLITCH's and TAPE STOP's chances x, the brake's length (1/16s),
                                                      * the stillness after it (1/16s) */
    uint8_t gl_grid, gl_kind, ts_grid;               /* .. their grids (1/16s, 0: as they were), GLITCH's kinds' lean */
    int32_t wear_left;
    uint32_t pw1, pw2, pf1, pf2, pc1, pc2, ps, rng;
    uint16_t wi, ci, ei;
    uint8_t on;
    int16_t wl[LY_WN], cl[LY_CN];                    /* (x 8192, 16 bits) */
    /* the heavy set */
    uint8_t hm, fz_on;                               /* the ring's owner (HV_*); FREEZE: latched */
    float fz_env;                                    /* FREEZE: the sound's level, followed (it takes a sound, not a
                                                      * silence: 2026-11-25) */
    uint32_t fz_wait;                                /* .. samples waited for one */
    float fz_pk, fz_o1;                              /* .. the level's recent peak; the held sound's last out */
    uint16_t hw, fz_rec, fz_base, fz_p[2], fz_s[2];  /* the ring's write index; FREEZE: recorded, loop base, heads */
    float rp[4], rg[4], rlp[4], renv, r_o1;
    uint8_t r_idle;                                  /* RESONATOR: the combs not run (a bit each) */          /* RESONATOR: each comb's period, gain, damping state; the level; the last out */
    float sh_p, sh_lp, sh_o1;                         /* SHIMMER: the heads' phase, damping state */
    int32_t gr_wait;                                 /* GRAINS: samples to the next grain */
    uint32_t rm_ph, pp;                              /* RING MOD's carrier, PHASER's sweep */
    float apx[6], apy[6], ap_fb, ap_a;                      /* PHASER: the all-passes' states, its feedback, coefficient */
    float sp;                                        /* the patterns' clock: where in the bar, 1/16s, 0 .. 16 */
    int8_t pst;                                      /* .. the step it was in (a new step: its events) */
    uint8_t pwc, gl_act, ts_on, rt_m, fz_gen, col_on;
    uint16_t pw;                                     /* the pattern buffer's write index (every 2nd sample) */
    float pacc, pt, pcap, chg, f_lp, f_bp, fco, fgo, r_lp, r_bp, r_f, pan_c, gl_t, gl_cap, ts_t, ts_T, ts_lag;
    float agc_i, agc_o, agc_g, ds_n, ds_held, bd_h1, bd_h2, bd_l1, bd_l2, amp_h, amp_l1, amp_l2;
    float fm1l, fm1b, fm2l, fm2b, fm_o1, sput_env, sput_g, col_r, wv, wv_t, lz[3], rm_f;
    uint32_t hum_ph, fm_ph;
    int32_t sput_left, wv_left;
    float oc_l1, oc_l2, oc_env, oc_ff, oc_sl, oc_dc, oc_prev, oc_s1;
    uint32_t qt;                                     /* asleep (zz): samples of silence coming in .. */
    uint8_t zz;                                      /* .. and nothing left sounding: the chain skipped (LY_QUIET) */
    uint32_t pfill;                                  /* the pattern buffer: samples recorded since it came on */
    uint8_t pm_cur, pb_on, pb_sl;                    /* K1: the pattern sounding (a new one waits for pfade at 0);
                                                      * the pattern buffer recording, which (ly_pslot's) */
    float pfade;                                     /* .. the pattern in and out across a change (~6 ms each way) */
    float ps_p, ps_r, sc_cap;                        /* PITCH STEPS' heads, its interval; SCRATCH's stroke's capture */
    uint32_t sk;                                     /* .. and which stroke */
    float lvg, pmp, rs_i, rs_o, rs_g, pat_a;         /* .., K1's amount at the last block's end (ramped from) */                /* K1: the live sound's gain (RETRIGGER, REVERSE: faded, never
                                                      * cut), PULSE's gain, RESONATOR STEPS' levels in and out */
    float eacc[2];                                   /* DELAY: the samples summed while the lines store one in eD */
    float eo[5];                                     /* DELAY at its storing rate: the repeats now L R, their steps a
                                                      * sample L R, the feedback for this store */
    uint8_t ecnt, eD;
    struct { float t, g, d0, r, pl, pr, il; uint16_t len; } gr[LY_NG];
    float cw[2];                                     /* CHORUS: the copies' last out (half the rate) */
    float gr_l1, gr_r1;                              /* GRAINS: the cloud's last out (half the rate) */
    uint32_t gseen;                                  /* the glide settled (2026-11-24, the CPU): ly_gen when it last ran, */
    float mxs;                                       /* .. the strongest layer then, and whether it moved nothing (then */
    uint8_t still;                                   /* .. with the same targets it would move nothing again: skipped) */
    uint8_t lok;                                     /* (2026-11-26, the CPU: the glide visits only these layers ..) */
    uint32_t lgen, lmask;                            /* .. those a target, a floor or a knob's route reaches (as of
                                                      * ly_gen lgen; lok 0: not yet) .. */
    uint32_t cm;                                     /* .. and those not yet at 0 (c[i] != 0): any other's target is 0
                                                      * and it stays at 0, as the full loops left it */
} ly_t;
static ly_t ly[NTRK] LY_POOL;
typedef char ly_fits_mask[SYN_NLAYERS <= 32 ? 1 : -1];   /* (lmask, cm: a bit a layer) */
static int16_t ly_echo[NTRK][2][LY_EN] LY_POOL;
static int16_t ly_ring[NTRK][LY_HN] LY_POOL;
static int16_t ly_pat[LY_NPAT][LY_PN] LY_POOL;     /* the pattern buffers, a pool (ly_pat_plan) */
static uint8_t ly_pslot[NTRK];                       /* each part's pattern buffer: 0 none, else ly_pat[n - 1] */
static const volatile ly_gv_t *ly_gp[2] = {&ly_gl, &ly_gl};
uint32_t plat_core(void);
#define LYG (ly_gp[YH_FAR(plat_core)() & 1u])
static volatile float ly_tgt[NTRK][SYN_NLAYERS];
static volatile float ly_floor[NTRK][SYN_NLAYERS];   /* the part's preset's own (its part effects: synth.c syn_fx_floor) */
static volatile float ly_bar = -1.0f;                /* the playhead, 1/16s modulo 12 bars (synth_bar_pos); < 0 free */
static volatile uint8_t ly_mode[NTRK][SYN_NMODES];   /* each part's modes (synth_layer_modes) */
static volatile uint8_t ly_jm[NTRK];                 /* (2026-12-06) JUNO's CHOR (0 off, 1 I, 2 II, 3 I + II; synth_juno_chorus): the chorus mode and floor it sets */
static volatile float ly_pfc[NTRK];                  /* the preset's own chorus floor (JUNO's raises the floor over it) */
static const float LY_JMD[4] = {0.0f, 0.40f, 0.50f, 0.30f};   /* the 106's I (0.5 Hz, shallow), II (0.86 Hz, deeper), I + II (9 Hz, shallow: LY_CHM 1, 2, 3) */
static volatile uint32_t ly_gen[NTRK];               /* a part's targets or floors written: bumped after (lay_block's glide) */

/* the gem's shaping (DESIGN.md §1.3b): each knob's routes and amount (synth_layer_shape), the gem, and the part's
 * notes as the shapers read them (ly_note, from synth_render's events: the same interrupt as lay_block) */
static volatile uint8_t ly_sw[NTRK][SYN_NKNOB][SYN_NLAYERS];
static volatile uint8_t ly_rk[NTRK][SYN_NLAYERS];   /* the knobs whose route reaches each layer (bit j: ly_sw[.][j][.] not
                                                      * 0): lay_block's glide and the character pass the rest by, as
                                                      * a zero route adds nothing (2026-11-26, the CPU: the same sums) */
static volatile float ly_sx[NTRK][SYN_NKNOB];
static volatile float ly_gn[NTRK][SYN_NKNOB];   /* the gem's shape on a knob this block, 0..1 of its amount (the note effects read it: synth_gem_gain) */
static volatile uint8_t ly_gem[NTRK];
static volatile float ly_chv[NTRK][SYN_NKNOB][SYN_NCHR];    /* each knob's character (§1.3c; crystal.h CH_*, -1000 unset) */
static volatile uint32_t ly_sgen[NTRK];              /* bumped as they are written */
typedef struct {
    uint32_t on_age, off_age;                        /* samples since a note began; since the last let go (none held) */
    uint32_t n_on;                                   /* notes begun (PYRITE's twins: odd and even) */
    int32_t held;                                    /* notes held */
    uint8_t vel, note;                               /* the last note's */
    uint8_t sgen_seen;
    float clk;                                       /* the free clock, 1/16s (stopped) */
    float r[SYN_NKNOB];                              /* a level held (DIAMOND's side, BISMUTH's stair, the shatter) */
    float e[SYN_NKNOB];                              /* a level glided (TOURMALINE's AGE, OPAL's colour) */
    int32_t rl[SYN_NKNOB];                           /* .. samples left of a burst or a shard */
    int32_t step[SYN_NKNOB];                         /* the grid step a draw was made on */
    uint32_t ph[2];                                  /* OBSIDIAN's drift */
    float nlo, nhi, vlo, vhi;                        /* the notes' and velocities' recent range (the shapes read a
                                                      * note against the part's own playing) */
    float pos;                                       /* the playhead this block, 1/16s (the character's wobble) */
    float sbt, sbv;                                  /* IMPURITY's side (DIAMOND, CALCITE): the dirt's balance, -1 R .. 1
                                                      * L, wanted and glided */
    float bm, bz1, bz2;                              /* AMETHYST's band: its mix, the resonance's state */
    float edm;                                       /* DELAY's time wobble, glided */
    uint32_t wph;                                    /* .. its smooth drift's phase */
    float wst, wrn;                                  /* .. its stepped (a 1/8) and random (a 1/32) levels, -1..1 */
    int32_t wsi, wri;                                /* .. the steps they were drawn on */
    float crh, crlp;                                 /* BITCRUSH: the sample held, its count; the smoothing */
    float cx_rate, cx_depth, cx_hold;                /* ENGINE CHAOS's character (synth.c syn_chaos reads it) */
    float cx_held[4];                                /* .. its outputs held (stepped) */
    int32_t cx_step;
    int32_t fz_st;                                   /* FREEZE: the grid step it was last taken on (§1.3c) */
    int32_t crn;
    uint32_t rng;
    uint32_t blk;                                    /* (the host's log: blocks since the start) */
} lsh_t;
static lsh_t lsh[NTRK];
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static int ly_plain(void)                            /* (the host: CHRYS_SHAPE_OFF, the effects plain: no shaping and no
                                                      * character, to compare against; tools/renders/gem_fx_charts.py) */
{
    static int off = -1;
    if (off < 0)
        off = getenv("CHRYS_SHAPE_OFF") != 0;
    return off;
}
#else
#define ly_plain() 0
#endif

float synth_gem_gain(uint32_t part, uint32_t knob)    /* the gem's shape on a knob now, 0..1 (1: none, or the host's plain) */
{
    if (ly_plain())
        return 1.0f;
    return ly_gn[part % NTRK][knob % SYN_NKNOB];
}

void synth_layer_shape(uint32_t part, uint32_t gem, const uint8_t (*w)[SYN_NLAYERS], const float *x,
                       const float (*ch)[SYN_NCHR])
{
    uint32_t i, j;
    part %= NTRK;
    for (i = 0; i < SYN_NKNOB; i++) {
        for (j = 0; j < SYN_NCHR; j++)
            ly_chv[part][i][j] = ch[i][j];
        for (j = 0; j < SYN_NLAYERS; j++)
            ly_sw[part][i][j] = w[i][j];
        ly_sx[part][i] = x[i] < 0.0f ? 0.0f : x[i] > 1.0f ? 1.0f : x[i];
    }
    for (j = 0; j < SYN_NLAYERS; j++)
        ly_rk[part][j] = (uint8_t)((w[0][j] ? 1u : 0u) | (w[1][j] ? 2u : 0u));
    ly_gem[part] = (uint8_t)gem;
    if (!lsh[part].rng)
        lsh[part].rng = 0x2468ACE1u + part * 0x9E3779B1u;
    ly_sgen[part]++;
    ly_gen[part]++;
}

YH_RAM __attribute__((noinline)) static void ly_note(uint32_t part, uint32_t note, uint32_t vel, int on)
{
    lsh_t *q = &lsh[part % NTRK];
    if (on) {
        const float n = (float)note, v = (float)vel;
        if (!q->n_on) {
            q->nlo = q->nhi = n;
            q->vlo = q->vhi = v;
        }
        q->nlo = n < q->nlo ? n : q->nlo + (n - q->nlo) * 0.05f;   /* (each note pulls the range in a little) */
        q->nhi = n > q->nhi ? n : q->nhi + (n - q->nhi) * 0.05f;
        q->vlo = v < q->vlo ? v : q->vlo + (v - q->vlo) * 0.05f;
        q->vhi = v > q->vhi ? v : q->vhi + (v - q->vhi) * 0.05f;
        q->on_age = 0;
        q->n_on++;
        q->held++;
        q->vel = (uint8_t)vel;
        q->note = (uint8_t)note;
    } else if (q->held > 0 && --q->held == 0) {
        q->off_age = 0;
    }
}

void synth_layers(uint32_t part, const float *a)
{
    uint32_t i;
    part %= NTRK;
    for (i = 0; i < SYN_NLAYERS; i++)
        ly_tgt[part][i] = a[i] < 0.0f ? 0.0f : a[i] > 1.0f ? 1.0f : a[i];
    ly_gen[part]++;
}

/* the layers' floors (the preset's part effects): a layer is at its floor with the control at 0, the control's
 * amount over the rest of the way (floor + (1 - floor) x amount) */
static void lay_floor(uint32_t part, const float *f)
{
    uint32_t i;
    for (i = 0; i < SYN_NLAYERS; i++)
        ly_floor[part % NTRK][i] = f[i] < 0.0f ? 0.0f : f[i] > 1.0f ? 1.0f : f[i];
    ly_pfc[part % NTRK] = ly_floor[part % NTRK][SYN_LY_CHORUS];
    if (ly_jm[part % NTRK] && LY_JMD[ly_jm[part % NTRK]] > ly_pfc[part % NTRK])
        ly_floor[part % NTRK][SYN_LY_CHORUS] = LY_JMD[ly_jm[part % NTRK]];
    ly_gen[part % NTRK]++;
}

/* JUNO's CHOR (eng_juno.c P_E7) on the part's chorus layer (the 106's I, II, I + II): its mode (LY_CHM 1, 2, 3, over the crystal's own: synth_layer_modes)
 * and its floor over the preset's. 0 (off, or another engine) gives both back */
void synth_juno_chorus(uint32_t part, uint32_t m)
{
    uint32_t k = part % NTRK;
    ly_jm[k] = (uint8_t)(m > 3u ? 0u : m);
    ly_floor[k][SYN_LY_CHORUS] = ly_jm[k] && LY_JMD[ly_jm[k]] > ly_pfc[k] ? LY_JMD[ly_jm[k]] : ly_pfc[k];
    if (ly_jm[k])
        ly_mode[k][SYN_LM_CHORUS] = ly_jm[k];
    ly_gen[k]++;
}

/* TEMPER DYN+TOP: the note a chord gets over its top, a major third up, a whole tone up when the chord has a 6th over its lowest note
 * (the m(add9) with the 5:4 over its 9th, the 6/9 with the 9:8, from a recording of the Alobend synth). Its pitch class, -1 for none (no
 * notes, or six already: the arrays are six); *xo its tuning in 1/16 semitone: the top's own (the JUST row from the chord's root) and the
 * pure interval over it (5:4 = -2, 9:8 = +1) */
int32_t synth_chord_xpc(uint32_t chord_id, uint32_t root, int32_t *xo)
{
    uint8_t nt[6];
    uint32_t i, lo = 127, top = 0, pcs = 0, n = synth_chord_notes(chord_id, root, nt), six;
    if (n == 0 || n >= 6u)
        return -1;
    for (i = 0; i < n; i++) {
        lo = nt[i] < lo ? nt[i] : lo;
        top = nt[i] > top ? nt[i] : top;
    }
    for (i = 0; i < n; i++)
        pcs |= 1u << (nt[i] + 120u - lo) % 12u;
    six = pcs >> 9 & 1u;
    if (!(pcs >> 2 & 1u) && !six)                /* (only a chord with a 9th or a 6th, as the recording's: on a triad or a sus4 the top's major third is a major 7th, a semitone off the root) */
        return -1;
    *xo = TEMPER_OFF[0][(top + 120u - synth_chord_root(chord_id, root) % 12u) % 12u] + (six ? 1 : -2);
    top += six ? 2u : 4u;
    for (i = 0; i < n && pcs >> 4 & 1u; i++)               /* (a chord with a major third: no note a semitone from one of its tones, the #11 over a 9th against the 5th) */
        if ((top + 121u - nt[i]) % 12u < 3u && (top + 121u - nt[i]) % 12u != 1u)
            return -1;
    return (int32_t)(top % 12u);
}

void synth_chord_tune(uint32_t chord_id, uint32_t root)   /* the resonators' notes */
{
    uint8_t nt[6];
    int32_t xo, xp;
    uint32_t i, pc, n = synth_chord_notes(chord_id, root, nt);
    for (i = 0; i < n; i++)
        ly_gl.ch[i] = nt[i];
    ly_gl.chn = (uint8_t)n;
    ly_gl.key = (uint8_t)(root % 12u);
    ly_gl.chgen++;
    ly_gl.root = (uint8_t)(synth_chord_root(chord_id, root) % 12u);   /* (TEMPER DYNAMIC follows the chord) */
    for (i = 0, pc = 0; i < n; i++)
        pc |= 1u << (nt[i] + 120u - ly_gl.root) % 12u;
    ly_gl.ov[0] = (pc & 0x84u) == 0x84u ? (uint8_t)((ly_gl.root + 9u) % 12u | 1u << 4) : 15u;   /* (a 6th over a 5th and a 9th: 5th + 9:8, 27:16, +1 step) */
    ly_gl.ov[2] = (pc & 0x410u) == 0x410u ? (uint8_t)((ly_gl.root + 10u) % 12u | 11u << 4) : 15u;   /* (DYN SEPT: a major third and a minor 7th, the seventh at 7:4, -5 steps: the 4:5:6:7 chord) */
    xp = synth_chord_xpc(chord_id, root, &xo);
    if (xp >= 0 && (pc >> (((uint32_t)xp + 120u - ly_gl.root) % 12u) & 1u))   /* (already one of the chord's tones: keep its own tuning) */
        xp = -1;
    ly_gl.ov[1] = xp < 0 ? 15u : (uint8_t)(xp | (xo & 15) << 4);
}

/* a part's settings from the main loop, as one chunk had them (synth.c split_fx: the split part's layers run a
 * chunk behind its voices, so on the settings its voices had; the same samples as unsplit) */
typedef struct {
    float tgt[SYN_NLAYERS], flo[SYN_NLAYERS], sx[SYN_NKNOB], chv[SYN_NKNOB][SYN_NCHR];
    uint32_t gen, sgen;
    uint8_t mode[SYN_NMODES], sw[SYN_NKNOB][SYN_NLAYERS], rk[SYN_NLAYERS], gem;
    ly_gv_t g;
} ly_view_t;
static void ly_view_take(uint32_t k, ly_view_t *v)
{
    uint32_t i, j;
    for (i = 0; i < SYN_NLAYERS; i++) {
        v->tgt[i] = ly_tgt[k][i];
        v->flo[i] = ly_floor[k][i];
        v->rk[i] = ly_rk[k][i];
        for (j = 0; j < SYN_NKNOB; j++)
            v->sw[j][i] = ly_sw[k][j][i];
    }
    for (j = 0; j < SYN_NKNOB; j++) {
        v->sx[j] = ly_sx[k][j];
        for (i = 0; i < SYN_NCHR; i++)
            v->chv[j][i] = ly_chv[k][j][i];
    }
    for (i = 0; i < SYN_NMODES; i++)
        v->mode[i] = ly_mode[k][i];
    v->gen = ly_gen[k];
    v->sgen = ly_sgen[k];
    v->gem = ly_gem[k];
    for (i = 0; i < 6u; i++)
        v->g.ch[i] = ly_gl.ch[i];
    v->g.chn = ly_gl.chn;
    v->g.key = ly_gl.key;
    v->g.chgen = ly_gl.chgen;
    v->g.six = ly_gl.six;
}
/* part k's settings and v's exchanged (twice: back as they were); this core's layers on v's shared ones meanwhile */
YH_RAM __attribute__((noinline)) static void ly_view_swap(uint32_t k, ly_view_t *v)
{
    uint32_t i, j;
    for (i = 0; i < SYN_NLAYERS; i++) {
        float f;
        uint8_t u;
        f = ly_tgt[k][i]; ly_tgt[k][i] = v->tgt[i]; v->tgt[i] = f;
        f = ly_floor[k][i]; ly_floor[k][i] = v->flo[i]; v->flo[i] = f;
        u = ly_rk[k][i]; ly_rk[k][i] = v->rk[i]; v->rk[i] = u;
        for (j = 0; j < SYN_NKNOB; j++) {
            u = ly_sw[k][j][i]; ly_sw[k][j][i] = v->sw[j][i]; v->sw[j][i] = u;
        }
    }
    for (j = 0; j < SYN_NKNOB; j++) {
        float f = ly_sx[k][j];
        ly_sx[k][j] = v->sx[j];
        v->sx[j] = f;
        for (i = 0; i < SYN_NCHR; i++) {
            f = ly_chv[k][j][i]; ly_chv[k][j][i] = v->chv[j][i]; v->chv[j][i] = f;
        }
    }
    for (i = 0; i < SYN_NMODES; i++) {
        uint8_t u = ly_mode[k][i];
        ly_mode[k][i] = v->mode[i];
        v->mode[i] = u;
    }
    {
        uint32_t a = ly_gen[k], b = ly_sgen[k];
        uint8_t c = ly_gem[k];
        ly_gen[k] = v->gen; v->gen = a;
        ly_sgen[k] = v->sgen; v->sgen = b;
        ly_gem[k] = v->gem; v->gem = c;
    }
    ly_gp[0] = ly_gp[0] == &ly_gl ? &v->g : &ly_gl;
}

void synth_echo_time(uint32_t samples)               /* a 1/16 at the tempo */
{
    ly_gl.six = samples < 256u ? 256u : samples;
    yh_six = ly_gl.six;                                  /* (Yehnah's tempo: the LFOs in time, the step sequence's DIV; it stayed 120 BPM) */
}

void synth_bar_pos(float six)
{
    ly_bar = six;
    song.playing = six >= 0.0f;                          /* (Yehnah's transport: LFOs in time lock to it, RETRIG BAR, the step sequence; none ran) */
    ms_clock = six >= 0.0f ? (uint32_t)(six * (float)yh_six) : 0u;   /* (samples since step 1, modulo 12 bars) */
}

void synth_layer_modes(uint32_t part, const uint8_t *mode)
{
    uint32_t i;
    for (i = 0; i < SYN_NMODES; i++)
        ly_mode[part % NTRK][i] = (uint8_t)(mode[i] > (i == SYN_LM_PAT ? SYN_PAT_N : 7u) ? 0u : mode[i]);
    if (ly_jm[part % NTRK])
        ly_mode[part % NTRK][SYN_LM_CHORUS] = ly_jm[part % NTRK];       /* (JUNO's CHOR keeps its mode) */
}

/* the modes' tables: DELAY's rhythm in 1/16s (x 3: 1/8T is 4/3); CHOP's pattern (period in 1/16s x 12, open share x 8,
 * offset in the period x 8); SHIMMER's interval (a ratio); CHORUS's kind (rates, base delay, depth, dry, rotary) */
static const uint8_t LY_DL3[8] = {3, 3, 4, 6, 9, 8, 12, 18};
/* the patterns (K1), three rhythms each (the user, 2026-11-23; ten patterns 2026-11-24): CHOP's open steps
 * (x.xx.xx.x.xxx.x., x.x.x.x.x.x.x.x., xx.xx.x.xx.xx.x.); ECHO TAPS' taps in 1/16s (1/32 1/16 dotted 1/16; 1/16 1/8
 * dotted 1/8; 1/16T 1/8T 1/8); PULSE's pump (each 1/4, each 1/8, 3-3-2); RETRIGGER's steps (0 live, 1 repeated, 2 an
 * octave up, 3 a fifth up, 4 an octave down); RESONATOR STEPS (the chord up by 1/8, up by 1/16, down by 1/8); FILTER
 * STEPS' cutoffs, Hz (scattered, rising each beat, a wah by 1/8); REVERSE's parts backwards (every other 1/8, every
 * other 1/16, the 3rd, 5th, 6th and 8th 1/8); PITCH STEPS' intervals a step (LY_PSR: 0 live; octaves by 1/8, an
 * arpeggio by 1/16, down); HALF-SPEED's parts (beats 2 and 4, every other 1/8, the 3rd 1/8 and the last beat);
 * SCRATCH's parts and strokes (beats 2 and 4 in 1/16 strokes, every other 1/8 in 1/16s, the last beat in 1/32s) */
static const uint16_t LY_CHOPM[SYN_PAT_RHY] = {0x5D6Du, 0x5555u, 0x5B5Bu};
static const float LY_TAPS[SYN_PAT_RHY][3] = {{0.5f, 1.0f, 1.5f}, {1.0f, 2.0f, 3.0f}, {0.6667f, 1.3333f, 2.0f}};
static const float LY_PUP[SYN_PAT_RHY] = {4.0f, 2.0f, 0.0f};   /* PULSE: the period, 1/16s (3-3-2: 0) .. */
static const float LY_PUI[SYN_PAT_RHY] = {0.25f, 0.5f, 0.0f};  /* .. 1 / the period */
static const float LY_PUS[SYN_PAT_RHY] = {0.5f, 1.0f, 0.0f};   /* .. the sides' rate, a 1/16 */
static const uint8_t LY_RTM[SYN_PAT_RHY][16] = {{0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 1, 0, 2, 2, 3, 4},
                                                {0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1},
                                                {0, 2, 0, 3, 0, 2, 3, 2, 0, 4, 0, 3, 2, 3, 2, 2}};
static const float LY_RTR[5] = {1.0f, 1.0f, 2.0f, 1.5f, 0.5f};
static const float LY_FSH[SYN_PAT_RHY][16] = {{350.0f, 2600.0f, 700.0f, 5200.0f, 450.0f, 1800.0f, 1100.0f, 4200.0f,
                                     380.0f, 3200.0f, 800.0f, 2200.0f, 600.0f, 5600.0f, 1400.0f, 3000.0f},
                                    {300.0f, 800.0f, 2000.0f, 5000.0f, 300.0f, 800.0f, 2000.0f, 5000.0f,
                                     300.0f, 800.0f, 2000.0f, 5000.0f, 350.0f, 1000.0f, 2600.0f, 6000.0f},
                                    {400.0f, 400.0f, 3600.0f, 3600.0f, 600.0f, 600.0f, 4800.0f, 4800.0f,
                                     400.0f, 400.0f, 3000.0f, 3000.0f, 900.0f, 900.0f, 5600.0f, 5600.0f}};
static const uint16_t LY_RVM[SYN_PAT_RHY] = {0x00AAu, 0xAAAAu, 0x00B4u};   /* REVERSE: which parts .. */
static const uint8_t LY_RVS[SYN_PAT_RHY] = {2, 1, 2};                          /* .. a part, 1/16s */
/* PITCH STEPS: 0 live, then an octave up, a fifth up, an octave down, a fourth down, a fourth up, a twelfth up */
static const float LY_PSR[7] = {1.0f, 2.0f, 1.4983f, 0.5f, 0.7491f, 1.3348f, 2.9966f};
static const uint8_t LY_PSI[SYN_PAT_RHY][16] = {{0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 3, 3},
                                                {0, 2, 1, 6, 0, 2, 1, 6, 0, 2, 1, 6, 0, 5, 2, 1},
                                                {0, 3, 0, 4, 0, 3, 4, 3, 0, 3, 0, 4, 3, 4, 3, 3}};
static const uint16_t LY_HSM[SYN_PAT_RHY] = {0x000Au, 0x00AAu, 0x00C4u};       /* HALF-SPEED: which parts .. */
static const uint8_t LY_HSS[SYN_PAT_RHY] = {4, 2, 2};                          /* .. a part, 1/16s */
static const uint16_t LY_SCM[SYN_PAT_RHY] = {0x000Au, 0x00AAu, 0x0008u};       /* SCRATCH: which parts .. */
static const uint8_t LY_SCS[SYN_PAT_RHY] = {4, 2, 4};                          /* .. a part, 1/16s .. */
static const float LY_SCT[SYN_PAT_RHY] = {1.0f, 1.0f, 0.5f};                   /* .. a stroke, 1/16s */
/* AM RADIO, OLD PHONE: {high-pass at 0, at 1; low-pass at 0, at 1; clip gain; its unevenness; hum; hiss} */
static const float LY_BAND[2][8] = {{120.0f, 450.0f, 5000.0f, 2400.0f, 3.0f, 0.15f, 0.006f, 0.004f},
                                    {350.0f, 800.0f, 3400.0f, 2000.0f, 5.0f, 0.45f, 0.0f, 0.003f}};
/* FORMANT's vowels, F1 and F2: oo, oh, ah */
static const float LY_VOW[3][2] = {{325.0f, 700.0f}, {450.0f, 800.0f}, {720.0f, 1150.0f}};
static const float LY_SHR[8] = {2.0f, 2.0f, 1.5f, 3.0f, 4.0f, 1.3333f, 0.5f, 1.2599f};
static const float LY_CHM[8][6] = {{0.43f, 0.31f, 760.0f, 1.0f, 1.0f, 0.0f}, {0.5f, 0.5f, 600.0f, 0.8f, 1.0f, 0.0f},
                                   {0.83f, 0.83f, 600.0f, 1.0f, 1.0f, 0.0f}, {9.0f, 9.0f, 300.0f, 0.25f, 1.0f, 0.0f},
                                   {0.6f, 0.37f, 900.0f, 1.4f, 1.0f, 0.0f}, {5.5f, 5.5f, 300.0f, 0.35f, 0.0f, 0.0f},
                                   {0.8f, 0.8f, 500.0f, 0.6f, 1.0f, 0.5f}, {6.4f, 6.4f, 400.0f, 0.5f, 1.0f, 0.5f}};

static float ly_rand(ly_t *y)                        /* -1 .. 1 (xorshift) */
{
    y->rng ^= y->rng << 13;
    y->rng ^= y->rng >> 17;
    y->rng ^= y->rng << 5;
    return (float)(int32_t)y->rng * (1.0f / 2147483648.0f);
}
static float ly_sin(uint32_t ph)                     /* a parabola: 4 x (1 - |x|) over a turn, -1 .. 1 */
{
    float x = (float)(int32_t)ph * (1.0f / 2147483648.0f), a = x < 0.0f ? -x : x;
    return 4.0f * x * (1.0f - a);
}
static float ly_tanh(float x)                        /* tanh, rational, clamped */
{
    float a = x < 0.0f ? -x : x, y;
    if (a > 3.0f)
        return x < 0.0f ? -1.0f : 1.0f;
    y = x * (27.0f + a * a) / (27.0f + 9.0f * a * a);
    return y;
}
static float ly_exp(float x)                         /* e^x for x in -4 .. 0, roughly ((1 + x/16)^16) */
{
    float y = 1.0f + x * (1.0f / 16.0f);
    y *= y;
    y *= y;
    y *= y;
    return y * y;
}
YH_RAM static __attribute__((noinline)) float ly_exp2c(float x)                       /* 2^x for x in -2 .. 2, roughly (e^(x ln 2)) */
{
    float a = x * 0.6931472f, r = a < 0.0f ? -a : a, y = 1.0f + r * (1.0f + r * (0.5f + r * (0.16666667f + r * 0.0416667f)));
    return a < 0.0f ? 1.0f / y : y;
}
static float ly_dec(float x) { return x < -4.0f ? 0.0f : ly_exp(x); }   /* e^x, 0 below e^-4 */
static float ly_s01(float x)                         /* smoothstep, clamped */
{
    x = x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
    return x * x * (3.0f - 2.0f * x);
}
static float ly_qr(lsh_t *q)                         /* -1 .. 1 (xorshift) */
{
    q->rng ^= q->rng << 13;
    q->rng ^= q->rng >> 17;
    q->rng ^= q->rng << 5;
    return (float)(int32_t)q->rng * (1.0f / 2147483648.0f);
}

/* one knob's amount x as the gem shapes it (§1.5's table: each gem one idea on both knobs), a block of CTL samples: s 0
 * AGE (how it moves), 1 IMPURITY (where the dirt lands); pos the playhead in 1/16s, six a 1/16 in samples. The gems in
 * crystal.h's CRY_* order. A gain h (0.05 .. 1: the knob is the peak, the gem dips below it; d full from x = 0.5) blends in with the knob (d:
 * low on the knob the plain effect, high the gem's); OBSIDIAN's shatter moves x itself. Pitch and velocity are read
 * against the part's own recent range. IMPURITY's stereo (DIAMOND, CALCITE: q->sbt, the dirt more on one side) and
 * band (AMETHYST: q->bm) are set here and done in the chain (lay_block). */
enum { LG_DIAMOND, LG_BISMUTH, LG_OBSIDIAN, LG_STIBNITE, LG_TOURMALINE, LG_OPAL, LG_PYRITE, LG_AMETHYST, LG_CALCITE,
       LG_N };
static float ly_pitchv(const lsh_t *q)               /* 0 .. 1: the note in the part's range, or (a range under 3
                                                      * semitones: a pedal bass) by its own height, C1 .. C6 */
{
    return q->nhi - q->nlo >= 3.0f ? ((float)q->note - q->nlo) / (q->nhi - q->nlo) : ((float)q->note - 24.0f) * (1.0f / 60.0f);
}
static float ly_shape(lsh_t *q, uint32_t g, uint32_t s, float x, float pos, float six)
{
    const float a = (float)q->on_age / six;           /* 1/16s since the note began */
    const int fresh = q->n_on != 0u;                  /* (no note yet: the shapes that read notes stay at 1) */
    float h = 1.0f, d = x * 2.0f > 1.0f ? 1.0f : x * 2.0f;   /* (the gem full from x = 0.5) */
    int32_t st;
    switch (g * SYN_NKNOB + s) {
    case LG_DIAMOND * SYN_NKNOB + 0u: {               /* glint: a short flare on each 1/16, strongest at the note's
                                                       * start, the rest of the note fainter */
        float u = pos - (float)(int32_t)pos, f = ly_dec(-6.0f * u);
        f = fresh && a >= 1.0f ? 0.55f * f : f;
        if (fresh && a < 1.0f) {
            const float n = ly_dec(-6.0f * a);
            f = n > f ? n : f;
        }
        h = 0.5f + 0.5f * f;                       /* (shallow: the flare dips to half) */
        break;
    }
    case LG_DIAMOND * SYN_NKNOB + 1u:                 /* highs strong and spread: the higher the note the more; L and R
                                                       * each their own on each 1/16 */
        h = fresh ? ly_pitchv(q) : 1.0f;
        h = h < 0.3f ? 0.3f : h > 1.0f ? 1.0f : h;
        st = (int32_t)pos;
        if (st != q->step[s]) {
            q->step[s] = st;
            q->r[s] = ly_qr(q);
        }
        q->sbt = 0.9f * d * q->r[s];
        break;
    case LG_BISMUTH * SYN_NKNOB + 0u: {               /* four stairs a note, a dotted 1/8 each (3 against 4) */
        float n = (float)(int32_t)(a * (1.0f / 3.0f));
        h = fresh ? 0.1f + 0.9f * (n > 3.0f ? 1.0f : n * (1.0f / 3.0f)) : 1.0f;
        break;
    }
    case LG_BISMUTH * SYN_NKNOB + 1u:                 /* higher notes more, the dirt stepped: four levels, moved only
                                                       * on the dotted 1/8s */
        st = (int32_t)(pos * (1.0f / 3.0f));
        if (st != q->step[s] || q->r[s] <= 0.0f) {
            float v = fresh ? ly_pitchv(q) : 1.0f;
            v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
            q->step[s] = st;
            q->r[s] = 0.3f + 0.7f * (float)(int32_t)(v * 3.0f + 0.5f) * (1.0f / 3.0f);
        }
        h = q->r[s];
        break;
    case LG_OBSIDIAN * SYN_NKNOB + 0u:                /* free drift: a smooth chaotic drift, no grid */
        q->ph[0] += (uint32_t)(0.29f * 4294967296.0f / 44100.0f * (float)CTL);
        q->ph[1] += (uint32_t)(0.71f * 4294967296.0f / 44100.0f * (float)CTL);
        h = 0.65f + 0.35f * (0.6f * ly_sin(q->ph[0]) + 0.4f * ly_sin(q->ph[1]));
        break;
    case LG_OBSIDIAN * SYN_NKNOB + 1u:                /* clean to 60 %, then it shatters: a new level at random every
                                                       * 40 .. 90 ms, on no grid, wilder to the top */
        if (x <= 0.6f)
            return x;
        q->rl[s] -= (int32_t)CTL;
        if (q->rl[s] <= 0) {
            q->r[s] = 0.5f + 0.5f * ly_qr(q);
            q->rl[s] = (int32_t)((65.0f + 25.0f * ly_qr(q)) * 44.1f);
        }
        return x * (1.0f - 0.75f * q->r[s] * (x - 0.6f) * 2.5f);
    case LG_STIBNITE * SYN_NKNOB + 0u:                /* the note's start only, falling back in ~80 ms */
        h = fresh ? 0.1f + 0.9f * ly_dec(-(float)q->on_age * (1.0f / 3528.0f)) : 1.0f;
        break;
    case LG_STIBNITE * SYN_NKNOB + 1u:                /* 1/64 jab trains: three jabs, starting on a 1/32 now and then
                                                       * (about one a beat) */
        st = (int32_t)(pos * 2.0f);
        if (st != q->step[s]) {
            q->step[s] = st;
            if (q->rl[s] <= 0 && ly_qr(q) > 0.75f)
                q->rl[s] = (int32_t)(six * 1.5f);
        }
        if (q->rl[s] > 0) {
            int32_t ph = (int32_t)((six * 1.5f - (float)q->rl[s]) / (six * 0.25f));
            h = (ph & 1) ? 0.4f : 1.0f;
        } else {
            h = 0.4f;
        }
        q->rl[s] -= (int32_t)CTL;
        break;
    case LG_TOURMALINE * SYN_NKNOB + 0u:              /* builds while held (two beats), falls back on release */
        q->e[s] += q->held > 0 ? (float)CTL / (8.0f * six) : -(float)CTL / (2.0f * six);
        q->e[s] = q->e[s] < 0.0f ? 0.0f : q->e[s] > 1.0f ? 1.0f : q->e[s];
        h = 0.1f + 0.9f * q->e[s];
        break;
    case LG_TOURMALINE * SYN_NKNOB + 1u:              /* the velocity: the hit's (in the part's range) sets it */
        h = !fresh ? 1.0f : q->vhi - q->vlo >= 2.0f ? 0.3f + 0.7f * ((float)q->vel - q->vlo) / (q->vhi - q->vlo)
                                                     : 0.3f + 0.7f * (float)q->vel * (1.0f / 127.0f);
        h = h < 0.3f ? 0.3f : h > 1.0f ? 1.0f : h;
        break;
    case LG_OPAL * SYN_NKNOB + 0u: {                  /* 1/8T pulses: a pulse on each 1/8 triplet */
        float u = pos * 0.75f;
        u -= (float)(int32_t)u;
        h = 0.05f + 0.95f * ly_dec(-2.5f * u);       /* (deep, a long tail) */
        break;
    }
    case LG_OPAL * SYN_NKNOB + 1u: {                  /* six patches a bar, each its own level (the seed's) */
        float u = pos * (1.0f / 16.0f);
        uint32_t p, z;
        u -= (float)(int32_t)u;
        p = (uint32_t)(u * 6.0f);
        z = (p + 1u) * 0x9E3779B1u ^ (uint32_t)(q - lsh) * 0x85EBCA77u;
        z ^= z >> 15;
        z *= 0x2C1B3C6Du;
        z ^= z >> 13;
        q->e[s] += (0.3f + 0.7f * (float)(z >> 24) * (1.0f / 255.0f) - q->e[s]) * 0.02f;
        h = q->e[s];
        break;
    }
    case LG_PYRITE * SYN_NKNOB + 0u:                  /* hard on and off on the 1/8s */
        h = ((int32_t)(pos * 0.5f) & 1) ? 0.1f : 1.0f;
        break;
    case LG_PYRITE * SYN_NKNOB + 1u:                  /* odd and even notes: strong and faint */
        h = !fresh ? 1.0f : (q->n_on & 1u) ? 1.0f : 0.35f;
        break;
    case LG_AMETHYST * SYN_NKNOB + 0u:                /* swells after release: low while held, glowing up over the
                                                       * tail, full a 1/2 after the release */
        {
            const float lo = 0.45f, hi = 1.3f;   /* (2026-12-08: held 0.45, was 0.1; the swell to 1.3, was 1) */
            if (q->held > 0 || !fresh)
                h = q->held > 0 ? lo : 1.0f;
            else
                h = lo + (hi - lo) * ly_s01((float)q->off_age / (8.0f * six)) *
                                  ly_dec(-(float)q->off_age * (1.0f / 176400.0f));
        }
        break;
    case LG_AMETHYST * SYN_NKNOB + 1u:                /* a ringing band round the root: the dirt through a narrow
                                                       * resonance at the chord's root, the rest clean (lay_block) */
        q->bm = d;
        break;
    case LG_CALCITE * SYN_NKNOB + 0u: {               /* every movement twice: a move on each 1/8, again a 1/16 later
                                                       * at half */
        float v = pos * 0.5f;
        v = (v - (float)(int32_t)v) * 2.0f;           /* (0 .. 2: 1/16s into the 1/8) */
        h = 0.15f + 0.85f * (v < 1.0f ? ly_dec(-4.0f * v) : 0.5f * ly_dec(-4.0f * (v - 1.0f)));
        break;
    }
    case LG_CALCITE * SYN_NKNOB + 1u: {               /* L and R differently: the dirt on one side on the 1/8s, the
                                                       * other a 1/16 later, at half (the second image) */
        float v = pos * 0.5f;
        v = (v - (float)(int32_t)v) * 2.0f;
        q->sbt = d * (v < 1.0f ? 0.8f : -0.4f);
        break;
    }
    default:
        break;
    }
    return x * (1.0f + d * (h - 1.0f));
}

static float ly_nrm(float g)                         /* the level kept: a 0.5 sine as loud, the small signal at most x3 */
{
    float n = 0.5f / ly_tanh(0.5f * g);
    return n > 3.0f / g ? 3.0f / g : n;
}
static uint32_t ly_back(uint32_t w, uint32_t d)     /* w - d around CHORUS's line (d < LY_CN) */
{
    return w >= d ? w - d : w + LY_CN - d;
}
static int16_t ly_q(float x)                         /* a delay line's sample: x 8192, clamped to +-4 */
{
    return (int16_t)((x < -3.99f ? -3.99f : x > 3.99f ? 3.99f : x) * 8192.0f);
}
static float ly_win(float u)                         /* a smooth crossfade window over u 0..1; w(u) + w(u + 1/2) = 1 */
{
    float t = u < 0.5f ? 2.0f * u : 2.0f - 2.0f * u;   /* a triangle 0 .. 1 .. 0 */
    return t * t * (3.0f - 2.0f * t);
}
static float ly_rd(const int16_t *r, uint32_t w, float d)   /* the ring d samples back (linear), 0 <= d < LY_HN - 1 */
{
    uint32_t i = (uint32_t)d;
    float f = d - (float)i;
    return ((float)r[(w - i) & (LY_HN - 1u)] * (1.0f - f) + (float)r[(w - i - 1u) & (LY_HN - 1u)] * f) * (1.0f / 8192.0f);
}
static float ly_r01(ly_t *y) { return (ly_rand(y) + 1.0f) * 0.5f; }
static float ly_svf_f(float hz)                      /* a state-variable filter's f: 2 sin(pi hz / fs), hz < 7 kHz */
{
    return 2.0f * ly_sin((uint32_t)(hz * (4294967296.0f / 88200.0f)));
}
static float ly_op(float hz)                         /* a one-pole's coefficient: 1 - e^(-2 pi hz / fs), hz < 25 kHz */
{
    return 1.0f - ly_exp(-6.2832f * hz * (1.0f / 44100.0f));
}
static float ly_pb(const int16_t *b, float pos)      /* the pattern buffer at pos (its samples, wrapped), linear */
{
    int32_t i = (int32_t)pos - (pos < 0.0f ? 1 : 0);
    float f = pos - (float)i;
    return ((float)b[(uint32_t)i & (LY_PN - 1u)] * (1.0f - f) + (float)b[(uint32_t)(i + 1) & (LY_PN - 1u)] * f) *
           (1.0f / 8192.0f);
}
static float ly_mn(float a, float b) { return a < b ? a : b; }
/* a parabola through d[0..2] at a block's samples 0, 16, 32, as forward steps: x the first sample's, then each sample
 * x += v; v += a */
static void ly_par(const float *d, float *x, float *v, float *a)
{
    const float c = (d[2] - 2.0f * d[1] + d[0]) * (1.0f / 512.0f);
    *x = d[0];
    *v = (d[1] - d[0]) * (1.0f / 16.0f) - 15.0f * c;
    *a = 2.0f * c;
}
/* the pattern buffer at pos, faded in where it reaches back past what was recorded since it came on (now: the newest;
 * a read crossing into the sound stepped from silence: K1 turned through ECHO TAPS crackled) */
static float ly_pbf(const ly_t *y, const int16_t *b, float pos, float now)
{
    float w = ((float)y->pfill - (now - pos)) * (1.0f / 128.0f);
    return w <= 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w) * ly_pb(b, pos);
}
static float ly_live(ly_t *y, int on)                /* K1's live sound in and out over 128 samples (3 ms), not cut */
{
    float v = y->lvg + (on ? 1.0f / 128.0f : -1.0f / 128.0f);
    y->lvg = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
    return y->lvg;
}
static const float LY_PC[12] = {2697.0f, 2545.6f, 2402.7f, 2267.9f, 2140.6f, 2020.5f,   /* C0..B0: a period, samples */
                                1907.1f, 1800.0f, 1699.0f, 1603.6f, 1513.6f, 1428.7f};
#define LY_INC(hz) ((uint32_t)((hz) * (4294967296.0f / 44100.0f)))

uint32_t plat_core(void);
/* what passes between lay_block's passes, a set each core (both cores run it at once; not on the second core's small
 * stack) */
typedef struct {
    float x[CTL], pj[CTL], sp[CTL], gl[CTL], gr[CTL], se[CTL], l[CTL], r[CTL];
    int8_t st[CTL];
    uint8_t ns[CTL];
} ly_ps_t;
static ly_ps_t ly_ps[2];

/* lay_block's head: the sound in, K1's amount (only for what reads it: K1's pattern, PULSE), the patterns' clock; the
 * state in registers over the block. A function of its own (2026-11-24, the CPU: inside lay_block it spilled, ~45
 * instructions a sample); the same sums */
YH_RAM static __attribute__((noinline)) void ly_head(ly_ps_t *restrict ps, const int32_t *restrict in, ly_t *restrict y,
                                              float pf_step, float inv_six, float pat)
{
    const int need_pj = pat > 0.0f;
    const float pa = y->pat_a;
    float pf = y->pfade, spc = y->sp;
    int32_t pst = y->pst;
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        int32_t st;
        pf += pf_step;
        pf = pf < 0.0f ? 0.0f : pf > 1.0f ? 1.0f : pf;
        if (need_pj)                                 /* (a sample at a time, faded across a change of pattern) */
            ps->pj[j] = (pa + (pat - pa) * (float)(j + 1u) * (1.0f / (float)CTL)) * pf;
        spc += inv_six;                              /* the patterns' clock, its steps */
        if (spc >= 16.0f)
            spc -= 16.0f;
        st = (int32_t)spc;
        ps->ns[j] = (uint8_t)(st != pst);
        pst = st;
        ps->x[j] = (float)in[j] * (1.0f / LY_REF);
        ps->sp[j] = spc;
        ps->st[j] = (int8_t)st;
    }
    y->pfade = pf;
    y->sp = spc;
    y->pst = (int8_t)pst;
}

/* the ring's pass, a function a heavy layer (2026-11-24, the CPU: inside lay_block one loop tested the owner each
 * sample and spilled); each the same sums a sample as before. The RESONATOR a comb at a time over the block: the combs
 * are apart (each its own quarter of the ring), the bow's noise drawn first (the same draws in the same order), each
 * comb's delay the same all block (its period glides a block at a time); what a comb adds summed in o in comb order, as
 * before. nz, o: the pass buffers GRAINS uses (not on with it) */
YH_RAM static __attribute__((noinline)) void ly_res(ly_t *restrict y, float *restrict xs, int16_t *restrict rg,
                                             const float *restrict rin, const float *restrict rnz,
                                             const float *restrict rfb, float rda, float rdd, float rwet,
                                             float *restrict nz, float *restrict o)
{
    /* (2026-11-27, the CPU: the combs at 1 sample in LY_RQ (half the rate): each LY_RQ samples in averaged, the
     * comb run once, its out linear between; the damping matched to the rate, rda and rdd the full rate's,
     * recomputed here) */
    const uint32_t w0 = y->hw, H = CTL / LY_RQ;
    const float rd1 = 1.0f - rda, rdn = LY_RQ == 4u ? rd1 * rd1 * rd1 * rd1 : rd1 * rd1, rda2 = 1.0f - rdn,
                rdd2 = (1.0f - rda2) / rda2, iq = 1.0f / (float)LY_RQ;
    float renv = y->renv, xh[CTL / 2u], o1;
    uint32_t i, j, q;
    (void)rdd;
    for (j = 0; j < H; j++) {
        float sx = 0.0f;
        nz[j] = ly_rand(y) * renv;
        for (q = 0; q < LY_RQ; q++) {
            const float x = xs[LY_RQ * j + q], ax = x < 0.0f ? -x : x;
            renv += 0.002f * (ax - renv);
            sx += x;
        }
        xh[j] = sx * iq;
        o[j] = 0.0f;
    }
    y->renv = renv;
    for (i = 0; i < 4u; i++) {                       /* four combs on the chord's notes: the sound rings in them */
        int16_t *restrict const sg = rg + 1024u * i;
        const float d = iq * y->rp[i] - rdd2;        /* (less the damping's own delay; the rate's samples) */
        const uint32_t di = (uint32_t)d;
        const float f = d - (float)di, f1 = 1.0f - f;
        const float ci = rin[i], cn = rnz[i], cf = rfb[i], g = y->rg[i];
        float lp = y->rlp[i];
        if (g < 0.001f) {                            /* (a comb the chord has no note for, faded out: not run, its
                                                      * line cleared once, as it was silent) */
            if (!(y->r_idle >> i & 1u)) {
                y->r_idle |= (uint8_t)(1u << i);
                memset(sg, 0, 1024u * sizeof *sg);
                y->rlp[i] = 0.0f;
            }
            continue;
        }
        y->r_idle &= (uint8_t)~(1u << i);
        for (j = 0; j < H; j++) {
            const uint32_t w = (w0 + j) & 1023u;
            const float dl = ((float)sg[(w - di) & 1023u] * f1 + (float)sg[(w - di - 1u) & 1023u] * f) * (1.0f / 8192.0f);
            float sm;
            lp += rda2 * (dl - lp);
            sm = ci * xh[j] + cn * nz[j] + cf * lp;
            sg[w] = ly_q(sm);
            o[j] += sm * g;
        }
        y->rlp[i] = lp;
    }
    o1 = y->r_o1;
    for (j = 0; j < H; j++) {
        const float oj = rwet * o[j], dd = (oj - o1) * iq;
        for (q = 0; q < LY_RQ; q++) {
            o1 += dd;
            xs[LY_RQ * j + q] += o1;
        }
        o1 = oj;
    }
    y->r_o1 = o1;
    y->hw = (uint16_t)((w0 + H) & (LY_HN - 1u));
}

/* SHIMMER: an octave up (two heads sweeping the ring, crossfaded), fed back: each pass another octave, damped */
/* (2026-11-27, the CPU: SHIMMER's and PLAY OF COLOUR's heads read once a pair of samples, their out damped at that
 * rate (0.45 a sample's: 1 - 0.55^2) and linear between pairs, the ring still written each sample. PLAY OF COLOUR's
 * x 3 and x 4 fold back a little at that rate: the user heard it and kept it, for the saving) */
static inline __attribute__((always_inline)) void ly_shim_k(ly_t *restrict y, float *restrict xs, int16_t *restrict rg,
                                                            const int8_t *restrict sts, const uint8_t *restrict nss,
                                                            float col, float sh_step, float shm, float shm_fb,
                                                            uint32_t sh_cg, const uint32_t R)
{
    const float dry = 1.0f - 0.3f * shm, wet = shm * 0.9f, kl = R == 2u ? 0.6975f : 0.45f;
    float p = y->sh_p, lp = y->sh_lp, o1 = y->sh_o1;
    uint32_t hw = y->hw, j, h;
    for (j = 0; j < CTL; j += R) {
        float pb, o;
        if (col > 0.0f) {                            /* PLAY OF COLOUR: the interval picked again, now and then */
            for (h = j; h < j + R; h++)
                if (nss[h] && !((uint32_t)sts[h] % sh_cg) && ly_r01(y) < 0.15f + 0.7f * col)
                    y->col_r = LY_SHR[1u + (uint32_t)(ly_r01(y) * 6.99f)];
            if (y->col_r > 0.0f)
                sh_step = (y->col_r - 1.0f) * (1.0f / 1024.0f);
        }
        pb = p >= 0.5f ? p - 0.5f : p + 0.5f;
        o = ly_win(p) * ly_rd(rg, hw, 1500.0f + 1024.0f * (1.0f - p)) +
            ly_win(pb) * ly_rd(rg, hw, 1500.0f + 1024.0f * (1.0f - pb));
        lp += kl * (o - lp);
        for (h = j; h < j + R; h++) {
            rg[hw] = ly_q(0.5f * xs[h] + shm_fb * lp);
            hw = (hw + 1u) & (LY_HN - 1u);
        }
        p += (float)R * sh_step;                     /* (the heads' speed: the interval, up or down) */
        p = p >= 1.0f ? p - 1.0f : p < 0.0f ? p + 1.0f : p;
        if (R == 2u)
            xs[j] = xs[j] * dry + wet * 0.5f * (o1 + o);
        xs[j + R - 1u] = xs[j + R - 1u] * dry + wet * o;
        o1 = o;
    }
    y->sh_p = p;
    y->sh_lp = lp;
    y->sh_o1 = o1;
    y->hw = (uint16_t)hw;
}
YH_RAM static __attribute__((noinline)) void ly_shim(ly_t *restrict y, float *restrict xs, int16_t *restrict rg,
                                              const int8_t *restrict sts, const uint8_t *restrict nss, float col,
                                              float sh_step, float shm, float shm_fb, uint32_t sh_cg)
{
    ly_shim_k(y, xs, rg, sts, nss, col, sh_step, shm, shm_fb, sh_cg, 2u);   /* (R 1: each sample, as before) */
}

/* GRAINS: record; the cloud reads it: short windowed grains from the last 90 ms, a rate from an octave down to an
 * octave up, each panned (into gls / grs) */
YH_RAM static __attribute__((noinline)) void ly_grains(ly_t *restrict y, const float *restrict xs, int16_t *restrict rg,
                                                float gra, float *restrict gls, float *restrict grs, float g_rate,
                                                float g_pitch, float g_w)
{
    /* (2026-11-27, the CPU: the cloud at half the rate: each grain read once a pair of samples (its window from its
     * length's inverse, not a divide), the cloud's out linear between pairs; the ring still written each sample. A
     * little duller and quieter by ear: the user kept it, for the saving) */
    const float gs = gra * 1.6f > 1.0f ? 1.4f : gra * 1.6f * 1.4f;
    float l1 = y->gr_l1, r1 = y->gr_r1;
    uint32_t j;
    for (j = 0; j < CTL; j += 2u) {
        float l = 0.0f, r = 0.0f;
        uint32_t gi;
        rg[y->hw] = ly_q(xs[j]);
        y->hw = (uint16_t)((y->hw + 1u) & (LY_HN - 1u));
        rg[y->hw] = ly_q(xs[j + 1u]);
        y->hw = (uint16_t)((y->hw + 1u) & (LY_HN - 1u));
        y->gr_wait -= 2;
        if (y->gr_wait <= 0) {
            static const float RATE[6] = {0.5f, 1.0f, 1.0f, 1.5f, 2.0f, 0.75f};
            for (gi = 0; gi < LY_NG && y->gr[gi].len; gi++)
                ;
            if (gi < LY_NG) {
                float rt = RATE[(uint32_t)((ly_rand(y) + 1.0f) * 2.99f)] * g_pitch, gl, lo, hi, pn;
                float len = 700.0f + (ly_rand(y) + 1.0f) * 400.0f;
                lo = rt > 1.0f ? (rt - 1.0f) * len + 64.0f : 64.0f;
                hi = 4080.0f - (rt < 1.0f ? (1.0f - rt) * len : 0.0f);
                rt = rt < 0.25f ? 0.25f : rt > 3.0f ? 3.0f : rt;
                pn = ly_rand(y) * g_w;
                gl = 1.1f;
                y->gr[gi].t = 0.0f;
                y->gr[gi].len = (uint16_t)len;
                y->gr[gi].il = 1.0f / (float)(uint16_t)len;
                y->gr[gi].r = rt;
                y->gr[gi].d0 = lo + (ly_rand(y) + 1.0f) * 0.5f * (hi - lo);
                y->gr[gi].g = gl;
                y->gr[gi].pl = 0.5f - 0.5f * pn;
                y->gr[gi].pr = 0.5f + 0.5f * pn;
            }
            y->gr_wait = (int32_t)((44100.0f / ((3.0f + 30.0f * gra) * g_rate)) * (0.4f + 0.6f * (ly_rand(y) + 1.0f)));
        }
        for (gi = 0; gi < LY_NG; gi++) {
            float u, v;
            if (!y->gr[gi].len)
                continue;
            u = y->gr[gi].t * y->gr[gi].il;
            v = ly_rd(rg, y->hw, y->gr[gi].d0 + (1.0f - y->gr[gi].r) * y->gr[gi].t) * ly_win(u) * y->gr[gi].g * gs;
            l += v * y->gr[gi].pl;
            r += v * y->gr[gi].pr;
            y->gr[gi].t += 2.0f;
            if (y->gr[gi].t >= (float)y->gr[gi].len)
                y->gr[gi].len = 0;
        }
        gls[j] = 0.5f * (l1 + l);
        grs[j] = 0.5f * (r1 + r);
        gls[j + 1u] = l1 = l;
        grs[j + 1u] = r1 = r;
    }
    y->gr_l1 = l1;
    y->gr_r1 = r1;
}

/* FREEZE: record until it is asked for, then hold the last 70 ms */
YH_RAM static __attribute__((noinline)) void ly_freeze(ly_t *restrict y, float *restrict xs, int16_t *restrict rg, float frz,
                                                float fz_sp)
{
    uint32_t j;
    if (y->fz_on) {                                  /* (2026-11-27, the CPU: held, its two heads read once a pair of
                                                      * samples, linear between pairs) */
        const float wl = frz * 1.25f, gw = (wl < 0.0f ? 0.0f : wl > 1.0f ? 1.0f : wl) * 1.2f * (1.0f / 8192.0f);
        float o1 = y->fz_o1;
        uint32_t h;
        for (j = 0; j < CTL; j += 2u) {
            float o = 0.0f;
            for (h = 0; h < 2u; h++) {
                o += ly_win((float)y->fz_p[h] * (1.0f / 2048.0f)) *
                     (float)rg[(y->fz_base + y->fz_s[h] + y->fz_p[h]) & (LY_HN - 1u)];
                y->fz_p[h] = (uint16_t)(y->fz_p[h] + 2u);
                if (y->fz_p[h] >= 2048u) {
                    y->fz_p[h] = (uint16_t)(y->fz_p[h] - 2048u);
                    y->fz_s[h] = (uint16_t)((ly_rand(y) + 1.0f) * 511.0f * fz_sp);
                }
            }
            o *= gw;
            xs[j] += 0.5f * (o1 + o);
            xs[j + 1u] += o;
            o1 = o;
        }
        y->fz_o1 = o1;
        return;
    }
    y->fz_o1 = 0.0f;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        if (!y->fz_on) {
            const float ax = x < 0.0f ? -x : x;
            rg[y->hw] = ly_q(x);
            y->hw = (uint16_t)((y->hw + 1u) & (LY_HN - 1u));
            if (y->fz_rec < LY_HN)
                y->fz_rec++;
            y->fz_env = ax > y->fz_env ? ax : y->fz_env * 0.9993f;   /* (~75 ms to -20 dB: within the 70 ms taken) */
            y->fz_pk = ax > y->fz_pk ? ax : y->fz_pk * 0.99999f;     /* (the recent peak: ~10 s to -40 dB) */
            if (frz > 0.02f && y->fz_rec >= 3072u && y->fz_wait < 44100u)
                y->fz_wait++;
            if (frz > 0.02f && y->fz_rec >= 3072u && ((y->fz_env > 0.5f * y->fz_pk && y->fz_env > 0.003f) ||
                                                      y->fz_wait >= 44100u)) {   /* (a sound near its recent peak in
                                                      * the last 70 ms: a note's start, not its tail; else, after a
                                                      * second, whatever is there) */
                y->fz_wait = 0;
                y->fz_on = 1;
                y->fz_base = (uint16_t)((y->hw - 3072u) & (LY_HN - 1u));
                y->fz_p[0] = 0;
                y->fz_p[1] = 1024;
                y->fz_s[0] = (uint16_t)((ly_rand(y) + 1.0f) * 511.0f * fz_sp);
                y->fz_s[1] = (uint16_t)((ly_rand(y) + 1.0f) * 511.0f * fz_sp);
            }
        } else {
            float o = 0.0f, wl = frz * 1.25f;
            uint32_t h;
            for (h = 0; h < 2u; h++) {
                o += ly_win((float)y->fz_p[h] * (1.0f / 2048.0f)) *
                     (float)rg[(y->fz_base + y->fz_s[h] + y->fz_p[h]) & (LY_HN - 1u)] * (1.0f / 8192.0f);
                if (++y->fz_p[h] >= 2048u) {
                    y->fz_p[h] = 0;
                    y->fz_s[h] = (uint16_t)((ly_rand(y) + 1.0f) * 511.0f * fz_sp);
                }
            }
            x += (wl < 0.0f ? 0.0f : wl > 1.0f ? 1.0f : wl) * 1.2f * o;
        }
        xs[j] = x;
    }
}

/* the pattern buffer and what reads it (K1's pattern, GLITCH, TAPE STOP): a function of its own (2026-11-24, the CPU:
 * inside lay_block it spilled); the same sums a sample as before */
#define LY_PATP_ARGS                                                                                                   \
    ly_t *restrict y, float *restrict xs, const float *restrict pjs, const int8_t *restrict sts,                       \
        const uint8_t *restrict nss, int16_t *restrict pq, int pbuf, float pat, uint32_t pv, const float *restrict tap, \
        float rL, float rvL, uint32_t rv_seg, float six, float pf_rs, float glt, float tsp
static inline __attribute__((always_inline)) void ly_patp_k(LY_PATP_ARGS, const uint32_t pm)
{
    const volatile ly_gv_t *const G = LYG;
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j], now;
        const float pj = pjs[j];
        const int32_t st = sts[j];
        const int nstep = nss[j];
        now = (float)y->pw - 1.0f + 0.5f * (float)y->pwc;   /* (the pattern buffer: the last sample in it) */
        if (pbuf) {                              /* the pattern buffer: what comes in, every 2nd sample */
            y->pacc += x;
            if (++y->pwc >= 2u) {
                pq[y->pw] = ly_q(0.5f * y->pacc);
                if (y->pfill < LY_PN)
                    y->pfill++;
                y->pw = (uint16_t)((y->pw + 1u) & (LY_PN - 1u));
                y->pwc = 0;
                y->pacc = 0.0f;
            }
        }
        if (pat > 0.0f && pm) {                  /* K1's pattern */
            float xp = x;
            if (pm == 1u) {                      /* CHOP */
                float g = LY_CHOPM[pv] >> st & 1u ? 1.0f : 0.08f;
                y->chg += (g - y->chg) * 0.015f;
                xp = x * y->chg;
            } else if (pm == 2u) {               /* ECHO TAPS */
                xp = 0.8f * x + 0.45f * ly_pbf(y, pq, now - 0.5f * tap[0], now) +
                     0.32f * ly_pbf(y, pq, now - 0.5f * tap[1], now) + 0.22f * ly_pbf(y, pq, now - 0.5f * tap[2], now);
            } else if (pm == 4u) {               /* RETRIGGER: a step's first 1/32, again (some pitched) */
                if (nstep) {
                    y->pcap = now;
                    y->pt = 0.0f;
                    y->rt_m = LY_RTM[pv][st & 15];
                }
                xp = ly_live(y, !(y->rt_m && y->pt >= rL)) * x;
                if (y->rt_m && y->pt >= rL) {    /* (each repeat faded in and out; a pitched one also where it
                                                  * starts its 1/32 again) */
                    float tm = y->pt - rL, u, w, r = LY_RTR[y->rt_m];
                    tm -= rL * (float)(int32_t)(tm / rL);
                    u = tm * r;
                    u -= rL * (float)(int32_t)(u / rL);
                    w = ly_mn(1.0f, ly_mn(tm, rL - tm) * (1.0f / 64.0f));
                    if (r > 1.0f)
                        w *= ly_mn(1.0f, ly_mn(u, rL - u) * (1.0f / 96.0f));
                    xp += w * ly_pbf(y, pq, y->pcap + 0.5f * u, now);
                }
                y->pt += 1.0f;
            } else if (pm == 5u) {               /* RESONATOR STEPS: a narrow resonance, the chord by 1/8 */
                float h;
                if ((nstep && (pv == 1u || !(st & 1))) || y->r_f <= 0.0f) {
                    uint32_t ix = pv == 1u ? (uint32_t)st : (uint32_t)st >> 1, cn = G->chn ? G->chn : 1u;
                    uint32_t n = G->chn ? G->ch[pv == 2u ? cn - 1u - ix % cn : ix % cn] : 60u;
                    float f = 44100.0f / LY_PC[n % 12u];
                    while (f < 260.0f)
                        f *= 2.0f;
                    if (ix / cn & 1u)
                        f *= 2.0f;
                    y->r_f = ly_svf_f(f);
                }
                h = x - y->r_lp - pf_rs * y->r_bp;
                y->r_bp += y->r_f * h;
                y->r_lp += y->r_f * y->r_bp;
                xp = 0.25f * x + pf_rs * y->r_bp;
                {                                /* its level matched to what comes in (a note the chord lacks
                                                  * rings quietly in the narrow band: brought up, x 6 at most) */
                    float g2, g = y->rs_g;
                    y->rs_i += 0.001f * (x * x - y->rs_i);
                    y->rs_o += 0.001f * (xp * xp - y->rs_o);
                    g2 = y->rs_o > 1.0e-10f ? y->rs_i / y->rs_o : 1.0f;
                    g2 = g2 < 0.25f ? 0.25f : g2 > 36.0f ? 36.0f : g2;
                    g = 0.5f * (g + g2 / g);
                    y->rs_g = g;
                    xp *= g;
                }
            } else if (pm == 6u) {               /* FILTER STEPS: a resonant low-pass, the cutoff by 1/16 */
                float h;
                if (nstep || y->fgo <= 0.0f)
                    y->fgo = ly_svf_f(LY_FSH[pv][st & 15]);
                y->fco += (y->fgo - y->fco) * 0.004f;
                h = x - y->f_lp - 0.3f * y->f_bp;
                y->f_bp += y->fco * h;
                y->f_lp += y->fco * y->f_bp;
                xp = 0.8f * y->f_lp;
            } else if (pm == 7u) {               /* REVERSE: every other part the last one backwards */
                if (nstep && (uint32_t)st % rv_seg == 0u) {
                    y->pcap = now;
                    y->pt = 0.0f;
                    y->rt_m = (uint8_t)(LY_RVM[pv] >> ((uint32_t)st / rv_seg & 15u) & 1u);
                }
                {                                /* (backwards, a note's attack comes last: the part fades out
                                                  * over 12 ms, the live sound coming in under it; a part longer
                                                  * than the buffer's span (LY_RVMAX) is backwards for that long) */
                    const float rvE = rvL < LY_RVMAX ? rvL : LY_RVMAX;
                    float tm = y->pt < rvE ? y->pt : rvE;
                    xp = ly_live(y, !y->rt_m || tm > rvE - 512.0f) * x;
                    if (y->rt_m)
                        xp += ly_mn(ly_mn(1.0f, tm * (1.0f / 128.0f)), (rvE - tm) * (1.0f / 512.0f)) *
                              ly_pbf(y, pq, y->pcap - 0.5f * tm, now);
                }
                y->pt += 1.0f;
            } else if (pm == 8u) {               /* PITCH STEPS: the sound at each step's interval (two heads
                                                  * sweeping the buffer, crossfaded); 0 live, crossfaded */
                if (nstep) {
                    y->rt_m = LY_PSI[pv][st & 15];
                    if (y->rt_m)
                        y->ps_r = LY_PSR[y->rt_m];
                }
                xp = ly_live(y, !y->rt_m) * x;
                if (y->lvg < 1.0f) {             /* (the last interval while it fades back to live) */
                    float q = y->ps_p, qb = q >= 0.5f ? q - 0.5f : q + 0.5f;
                    xp += (1.0f - y->lvg) *
                          (ly_win(q) * ly_pbf(y, pq, now - 0.5f * (64.0f + LY_PSW * (1.0f - q)), now) +
                           ly_win(qb) * ly_pbf(y, pq, now - 0.5f * (64.0f + LY_PSW * (1.0f - qb)), now));
                    q += (y->ps_r - 1.0f) * (1.0f / LY_PSW);
                    y->ps_p = q >= 1.0f ? q - 1.0f : q < 0.0f ? q + 1.0f : q;
                }
            } else if (pm == 9u) {               /* HALF-SPEED: a part played from its start at half speed (an
                                                  * octave down, falling behind), live again before it ends */
                const uint32_t sg = LY_HSS[pv];
                const float hL = (float)sg * six, hE = hL < 4.0f * LY_RVMAX ? hL : 4.0f * LY_RVMAX;
                if (nstep && (uint32_t)st % sg == 0u) {
                    y->pcap = now;
                    y->pt = 0.0f;
                    y->rt_m = (uint8_t)(LY_HSM[pv] >> ((uint32_t)st / sg & 15u) & 1u);
                }
                xp = ly_live(y, !y->rt_m || y->pt > hE - 256.0f) * x;
                if (y->rt_m && y->pt < hE)       /* (it starts where the live sound is: no seam) */
                    xp += (1.0f - y->lvg) * ly_pbf(y, pq, y->pcap + 0.25f * y->pt, now);
                y->pt += 1.0f;
            } else if (pm == 10u) {              /* SCRATCH: strokes back and forth over what came in as each
                                                  * began; silent where the record stops to turn, as vinyl */
                const uint32_t sg = LY_SCS[pv];
                const float Ts = LY_SCT[pv] * six, A0 = 0.51f * Ts, Am = 2.0f * LY_RVMAX - Ts;
                const float A = A0 < Am ? A0 : Am > 0.0f ? Am : 0.0f;   /* (its reach: within the span) */
                if (nstep && (uint32_t)st % sg == 0u) {
                    y->pt = 0.0f;
                    y->sk = 0xFFFFFFFFu;
                    y->rt_m = (uint8_t)(LY_SCM[pv] >> ((uint32_t)st / sg & 15u) & 1u);
                }
                xp = ly_live(y, !y->rt_m) * x;
                if (y->rt_m) {
                    uint32_t kk = (uint32_t)(y->pt / Ts);
                    float ph = (y->pt - Ts * (float)kk) / Ts, sn, sp2;
                    ph = ph < 0.0f ? 0.0f : ph > 0.9999f ? 0.9999f : ph;
                    if (kk != y->sk) {
                        y->sk = kk;
                        y->sc_cap = now;
                    }
                    sn = ly_sin((uint32_t)(ph * 2147483648.0f));            /* sin(pi ph): out and back */
                    sp2 = ly_sin((uint32_t)(ph * 4294967040.0f));           /* sin(2 pi ph): its speed */
                    sp2 = 3.0f * (sp2 < 0.0f ? -sp2 : sp2);
                    xp += (1.0f - y->lvg) * (sp2 > 1.0f ? 1.0f : sp2) *
                          ly_pbf(y, pq, y->sc_cap - 0.5f * A * sn * sn, now);
                }
                y->pt += 1.0f;
            }
            x += pj * (xp - x);
        }
        if (glt > 0.0f) {                        /* GLITCH: on a step now and then, for that step */
            if (nstep) {
                const int on_g = !y->gl_grid || !((uint32_t)st % y->gl_grid);
                const float gr_ = ly_r01(y);
                y->gl_act = (uint8_t)(on_g && ly_r01(y) < 0.6f * glt * y->gl_ch
                                          ? (y->gl_kind == 2u ? (gr_ < 0.75f ? 1u : 3u)       /* (bright: stutters) */
                                             : y->gl_kind == 1u ? (gr_ < 0.5f ? 2u : 3u)     /* (dark: back, gaps) */
                                                                : 1u + (uint32_t)(gr_ * 2.99f))
                                          : 0u);
                y->gl_cap = now;
                y->gl_t = 0.0f;
            }
            if (y->gl_act) {
                const float gE = y->gl_act == 2u && six > LY_RVMAX ? LY_RVMAX : six;   /* (backwards: the span) */
                float tm = y->gl_t, w = ly_mn(1.0f, ly_mn(tm, gE - tm) * (1.0f / 48.0f)), g = 0.0f;
                w = w < 0.0f ? 0.0f : w;
                if (y->gl_act == 1u) {           /* the last 1/64, stuttered */
                    float sl = 0.25f * six, u = tm - sl * (float)(int32_t)(tm / sl);
                    g = ly_mn(1.0f, ly_mn(u, sl - u) * (1.0f / 32.0f)) *
                        ly_pbf(y, pq, y->gl_cap - 0.5f * sl + 0.5f * u, now);
                } else if (y->gl_act == 2u) {    /* the last 1/16, backwards */
                    g = ly_pbf(y, pq, y->gl_cap - 0.5f * tm, now);
                }                                /* (3: a gap) */
                x += w * (g - x);
                y->gl_t += 1.0f;
            }
        }
        if (tsp > 0.0f) {                        /* TAPE STOP: on a beat now and then, braking, then a 1/16 still */
            if (nstep && (y->ts_grid ? !((uint32_t)st % y->ts_grid) : !(st & 3)) && !y->ts_on &&
                ly_r01(y) < 0.5f * tsp * y->ts_ch) {
                y->ts_on = 1;
                y->ts_t = y->ts_lag = 0.0f;
                y->ts_T = y->ts_len * six > 30000.0f ? 30000.0f : y->ts_len * six;
            }
            if (y->ts_on) {
                float v = 1.0f - y->ts_t / y->ts_T, end = y->ts_T + six * (y->ts_still > 1.0f ? y->ts_still : 1.0f), w, o;
                v = v < 0.0f ? 0.0f : v;
                y->ts_lag += 1.0f - v;
                o = ly_pbf(y, pq, now - 0.5f * y->ts_lag, now) * (v < 0.05f ? v * 20.0f : 1.0f);
                w = ly_mn(1.0f, ly_mn(y->ts_t, end - y->ts_t) * (1.0f / 64.0f));
                x += (w < 0.0f ? 0.0f : w) * (o - x);
                y->ts_t += 1.0f;
                if (y->ts_t >= end)
                    y->ts_on = 0;
            }
        }
        xs[j] = x;
    }
}
/* .. a copy a pattern (2026-11-24, the CPU: no test of K1's pattern a sample) */
static __attribute__((noinline)) void ly_patp(LY_PATP_ARGS, uint32_t pm)
{
#define LY_PATP_K(n) ly_patp_k(y, xs, pjs, sts, nss, pq, pbuf, pat, pv, tap, rL, rvL, rv_seg, six, pf_rs, glt, tsp, n)
    switch (pm) {
    case 0u: LY_PATP_K(0u); break;
    case 1u: LY_PATP_K(1u); break;
    case 2u: LY_PATP_K(2u); break;
    case 3u: LY_PATP_K(3u); break;
    case 4u: LY_PATP_K(4u); break;
    case 5u: LY_PATP_K(5u); break;
    case 6u: LY_PATP_K(6u); break;
    case 7u: LY_PATP_K(7u); break;
    case 8u: LY_PATP_K(8u); break;
    case 9u: LY_PATP_K(9u); break;
    default: LY_PATP_K(10u); break;                  /* (10: SCRATCH, the last) */
    }
#undef LY_PATP_K
}

/* PHASER, a function of its own (2026-11-24, the CPU: inside lay_block it spilled); the same sums */
#ifndef LY_PHN
#define LY_PHN 6u                                    /* PHASER's all-passes, two a notch (2026-11-27 4, the CPU; 2026-11-29
                                                      * 6 again, the user's A/B) */
#endif
YH_RAM static __attribute__((noinline)) void ly_phaser(ly_t *restrict y, float *restrict xs, float phs, uint32_t ph_inc,
                                               float ph_fb, float ph_c, float ph_d)
{
    /* phaser: six all-passes (three notches) swept 160 .. 2560 Hz (four octaves, even in pitch), fed back; the
     * notches full depth (an even mix) from half way, the sweep and feedback growing to the top. (2026-11-27, the
     * CPU: the all-passes' coefficient every 8 samples, ramped between, not a divide a sample; an all-pass one
     * multiply: o = x' + a (u - o'). Half the rate tried and taken back, 2026-11-29: the user's A/B) */
    const float mix = phs < 0.5f ? 2.0f * phs : 1.0f, dep = ly_mn(0.85f, (0.3f + 0.3f * phs) * ph_d),
                fbk = ph_fb * phs, wc = 3.14159f * ph_c * (1.0f / 44100.0f);
    float a0 = y->ap_a, fb = y->ap_fb, px[LY_PHN], py[LY_PHN];
    uint32_t j, n, st_;
    if (!(phs > 0.0f))
        return;
    for (st_ = 0; st_ < LY_PHN; st_++) {
        px[st_] = y->apx[st_];
        py[st_] = y->apy[st_];
    }
    for (n = 0; n < CTL; n += 8u) {
        float g, w, a1, da;
        y->pp += 8u * ph_inc;
        g = 1.0f + dep * ly_sin(y->pp);
        w = wc * g * g;
        a1 = (w - 1.0f) / (w + 1.0f);
        if (!(a0 < 0.0f))                            /* (a coefficient is < 0; none yet: no ramp) */
            a0 = a1;
        da = (a1 - a0) * 0.125f;
        for (j = n; j < n + 8u; j++) {
            const float x = xs[j];
            float u = x + fbk * fb;
            a0 += da;
            for (st_ = 0; st_ < LY_PHN; st_++) {
                const float o = px[st_] + a0 * (u - py[st_]);
                px[st_] = u;
                py[st_] = o;
                u = o;
            }
            fb = u;
            xs[j] = x + mix * (0.5f * (x + u) - x);
        }
        a0 = a1;
    }
    for (st_ = 0; st_ < LY_PHN; st_++) {
        y->apx[st_] = px[st_];
        y->apy[st_] = py[st_];
    }
    y->ap_fb = fb;
    y->ap_a = a0;
}

/* CHORUS, a function of its own (2026-11-24, the CPU: inside lay_block it spilled); the same sums. A copy with the
 * rotary's horn and one without (its wander's registers free) */
#define LY_CHO_ARGS                                                                                                    \
    ly_t *restrict y, const float *restrict xs, float *restrict ls, float *restrict rs, float cda, float cda_v,        \
        float cda_a, float cdb, float cdb_v, float cdb_a, float crs, float crs_v, float crs_a, float c_dry, float c_wet
static inline __attribute__((always_inline)) void ly_chorus_k(LY_CHO_ARGS, const int rot)
{
    /* (2026-11-27, the CPU: the two copies read once a pair of samples, linear between pairs; the line still written
     * and the dry, the wander and the horn each sample) */
    float wl1 = y->cw[0], wr1 = y->cw[1];
    uint32_t j, ci = y->ci;
    for (j = 0; j < CTL; j += 2u) {              /* two copies, each its own way, one a side */
        const float x0 = xs[j], x1 = xs[j + 1u];
        float fa, fb, wl, wr, l, r;
        uint32_t ia, ib;
        y->cl[ci] = ly_q(x0);
        ci = ci + 1u == LY_CN ? 0u : ci + 1u;
        cda += cda_v;
        cda_v += cda_a;
        cdb += cdb_v;
        cdb_v += cdb_a;
        y->cl[ci] = ly_q(x1);
        ia = (uint32_t)cda;
        ib = (uint32_t)cdb;
        fa = cda - (float)ia;
        fb = cdb - (float)ib;
        wl = c_wet * ((float)y->cl[ly_back(ci, ia)] * (1.0f - fa) + (float)y->cl[ly_back(ci, ia + 1u)] * fa);
        wr = c_wet * ((float)y->cl[ly_back(ci, ib)] * (1.0f - fb) + (float)y->cl[ly_back(ci, ib + 1u)] * fb);
        ci = ci + 1u == LY_CN ? 0u : ci + 1u;
        cda += cda_v;
        cda_v += cda_a;
        cdb += cdb_v;
        cdb_v += cdb_a;
        l = c_dry * x0 + 0.5f * (wl1 + wl);
        r = c_dry * x0 + 0.5f * (wr1 + wr);
        if (rot) {                               /* rotary: the horn passing, side to side */
            const float s1 = crs;
            crs += crs_v;
            crs_v += crs_a;
            l *= 1.0f - s1;
            r *= 1.0f + s1;
        }
        ls[j] = l;
        rs[j] = r;
        l = c_dry * x1 + wl;
        r = c_dry * x1 + wr;
        if (rot) {
            const float s1 = crs;
            crs += crs_v;
            crs_v += crs_a;
            l *= 1.0f - s1;
            r *= 1.0f + s1;
        }
        ls[j + 1u] = l;
        rs[j + 1u] = r;
        wl1 = wl;
        wr1 = wr;
    }
    y->cw[0] = wl1;
    y->cw[1] = wr1;
    y->ci = (uint16_t)ci;
}
YH_RAM static __attribute__((noinline)) void ly_chorus(LY_CHO_ARGS, int rot)
{
    if (rot)
        ly_chorus_k(y, xs, ls, rs, cda, cda_v, cda_a, cdb, cdb_v, cdb_a, crs, crs_v, crs_a, c_dry, c_wet, 1);
    else
        ly_chorus_k(y, xs, ls, rs, cda, cda_v, cda_a, cdb, cdb_v, cdb_a, crs, crs_v, crs_a, c_dry, c_wet, 0);
}

/* ECHO (the stereo end's), a function of its own (2026-11-24, the CPU: inside lay_block it spilled). D is 2, 4 or 8:
 * a copy for each D and with or without the repeats' tone (the switch out of the sample's registers; the state in
 * locals a block). */
/* ECHO at its storing rate (2026-11-26, the CPU: the lines hold one sample in D, so the repeats have no more than that
 * rate's band): once every D samples the lines are read (where this store starts and one store on), the repeats'
 * feedback filter and their tone run (their coefficients for the slower rate), and the repeats go out in straight lines
 * between; a sample only the input summed and the repeats mixed in */
static inline __attribute__((always_inline)) void ly_echo_dk(ly_t *restrict y, float *restrict ls, float *restrict rs,
                                                             int16_t *restrict eL, int16_t *restrict eR, float ed_f,
                                                             float e_send, float e_fb, float e_wet, float e_tc,
                                                             float e_w, float e_ta, float e_hb, const uint32_t D,
                                                             const int tone)
{
    const float wa = 0.5f + 0.5f * e_w, wb = 0.5f - 0.5f * e_w;
    const float iD = 1.0f / (float)D;
    float utc = (1.0f - e_tc) * (1.0f - e_tc), uta = (1.0f - e_ta) * (1.0f - e_ta);   /* (a pole to the D-th) */
    if (D >= 4u) {
        utc *= utc;
        uta *= uta;
    }
    if (D >= 8u) {
        utc *= utc;
        uta *= uta;
    }
    const float ktc = 1.0f - utc, kta = 1.0f - uta;
    float ec_lp = y->ec_lp, acc0 = y->eacc[0], sR = y->eacc[1], et_l = y->et_l, et_r = y->et_r;
    float oL = y->eo[0], oR = y->eo[1], dL = y->eo[2], dR = y->eo[3], fq = y->eo[4];
    const float wA = e_wet * wa, wB = e_wet * wb;
    uint32_t ei = y->ei, ecnt = y->ecnt, j;
    for (j = 0; j < CTL;) {
        uint32_t n, q;
        if (ecnt == 0u) {                        /* a store's start: the lines read here and one store on */
            const float kf = (float)ei - ed_f;
            const int32_t ki = (int32_t)kf - (kf < 0.0f ? 1 : 0);
            const uint32_t a0 = (uint32_t)ki & (LY_EN - 1u), a1 = (a0 + 1u) & (LY_EN - 1u), a2 = (a0 + 2u) & (LY_EN - 1u);
            const float f = kf - (float)ki;
            const float l0 = ((float)eL[a0] * (1.0f - f) + (float)eL[a1] * f) * (1.0f / 8192.0f);
            const float l1 = ((float)eL[a1] * (1.0f - f) + (float)eL[a2] * f) * (1.0f / 8192.0f);
            const float r0 = ((float)eR[a0] * (1.0f - f) + (float)eR[a1] * f) * (1.0f / 8192.0f);
            const float r1 = ((float)eR[a1] * (1.0f - f) + (float)eR[a2] * f) * (1.0f / 8192.0f);
            float o0L = l0, o1L = l1, o0R = r0, o1R = r1;
            ec_lp += ktc * (0.5f * (r0 + r1) - ec_lp);   /* (the right line's repeats, darkened, back into the left) */
            fq = e_fb * ec_lp;
            sR = l0 + (l1 - l0) * (0.5f * (float)(D - 1u) * iD);   /* (the left's repeats this store: the right's in) */
            if (tone) {
                o0L = et_l + e_hb * (l0 - et_l);
                o0R = et_r + e_hb * (r0 - et_r);
                et_l += kta * (l1 - et_l);
                et_r += kta * (r1 - et_r);
                o1L = et_l + e_hb * (l1 - et_l);
                o1R = et_r + e_hb * (r1 - et_r);
            }
            oL = o0L;
            oR = o0R;
            dL = (o1L - o0L) * iD;
            dR = (o1R - o0R) * iD;
        }
        n = D - ecnt;                            /* (2026-11-27, the CPU: the samples to the store's end in a
                                                  * loop of their own, no test a sample) */
        n = n < CTL - j ? n : CTL - j;
        for (q = 0; q < n; q++, j++) {
            const float l = ls[j], r = rs[j];
            acc0 += l + r;
            ls[j] = l + (wA * oL + wB * oR);
            rs[j] = r + (wA * oR + wB * oL);
            oL += dL;
            oR += dR;
        }
        ecnt += n;
        if (ecnt >= D) {
            float a = acc0 * (0.5f * iD) * e_send + fq, b = sR;
            a = a < -3.9f ? -3.9f : a > 3.9f ? 3.9f : a;
            b = b < -3.9f ? -3.9f : b > 3.9f ? 3.9f : b;
            eL[ei] = (int16_t)(a * 8192.0f);
            eR[ei] = (int16_t)(b * 8192.0f);
            ei = (ei + 1u) & (LY_EN - 1u);
            ecnt = 0;
            acc0 = 0.0f;
        }
    }
    y->ec_lp = ec_lp;
    y->eacc[0] = acc0;
    y->eacc[1] = sR;
    y->et_l = et_l;
    y->et_r = et_r;
    y->eo[0] = oL;
    y->eo[1] = oR;
    y->eo[2] = dL;
    y->eo[3] = dR;
    y->eo[4] = fq;
    y->ei = (uint16_t)ei;
    y->ecnt = (uint8_t)ecnt;
}
#define LY_ECHO_K(D, T) ly_echo_dk(y, ls, rs, eL, eR, ed_f, e_send, e_fb, e_wet, e_tc, e_w, e_ta, e_hb, (D), (T))
YH_RAM static __attribute__((noinline)) void ly_echo_p(ly_t *restrict y, float *restrict ls, float *restrict rs,
                                                int16_t *restrict eL, int16_t *restrict eR, float ed_f, float e_send,
                                                float e_fb, float e_wet, float e_tc, float e_w, float e_ta, float e_hb)
{
    const int tone = e_ta < 0.999f;                            /* (the repeats' colour: a low-pass, its highs
                                                                   * scaled: e_ta 1, e_hb 1 as it was) */
    switch (y->eD) {
    case 8u:
        if (tone) LY_ECHO_K(8u, 1); else LY_ECHO_K(8u, 0);
        break;
    case 4u:
        if (tone) LY_ECHO_K(4u, 1); else LY_ECHO_K(4u, 0);
        break;
    default:                                                   /* (2: the setup sets eD, 2 4 or 8, before the pass) */
        if (tone) LY_ECHO_K(2u, 1); else LY_ECHO_K(2u, 0);
        break;
    }
}
#undef LY_ECHO_K

/* the chain's passes that spilled inside lay_block, a function each (2026-11-24, the CPU); the same sums */
YH_RAM static __attribute__((noinline)) void ly_c_oct(ly_t *restrict y, float *restrict xs, float osub, float oup)
{
    /* (2026-11-27, the CPU: the level followed and the octave down a pair of samples at a time (its filters 250 Hz,
     * their coefficients for the rate), the down's out linear between pairs; the octave up each sample) */
    float env = y->oc_env, l1 = y->oc_l1, l2 = y->oc_l2, ff = y->oc_ff, sl = y->oc_sl, pv = y->oc_prev, dc = y->oc_dc;
    float s1 = y->oc_s1;
    uint32_t j;
    for (j = 0; j < CTL; j += 2u) {
        const float x0 = xs[j], x1 = xs[j + 1u], a0 = x0 < 0.0f ? -x0 : x0, a1 = x1 < 0.0f ? -x1 : x1;
        const float am = a0 > a1 ? a0 : a1;
        float o0 = 0.0f, o1 = 0.0f;
        env = am > env ? am : env * 0.998601f;    /* (0.9993^2) */
        if (osub > 0.0f) {                   /* down: the wave low-passed (twice, 250 Hz), a flip-flop on
                                              * each rising crossing (past a little hysteresis), at its level */
            const float h = 0.08f * env, x = 0.5f * (x0 + x1);
            float s;
            l1 += 0.068775f * (x - l1);          /* (1 - 0.965^2) */
            l2 += 0.068775f * (l1 - l2);
            if (l2 < -h)                     /* (armed below, fired above: a Schmitt trigger) */
                pv = 1.0f;
            else if (l2 > h && pv > 0.0f) {
                ff = ff > 0.0f ? -1.0f : 1.0f;
                pv = 0.0f;
            }
            sl += 0.1164f * (ff * env - sl);     /* (its square softened; 1 - 0.94^2) */
            s = 0.6f * osub * sl;
            o0 = 0.5f * (s1 + s);
            o1 = s;
            s1 = s;
        }
        if (oup > 0.0f) {                    /* up: rectified, its offset taken out */
            dc += 0.002f * (a0 - dc);
            o0 += 1.3f * oup * (a0 - dc);
            dc += 0.002f * (a1 - dc);
            o1 += 1.3f * oup * (a1 - dc);
        }
        xs[j] = x0 + o0;
        xs[j + 1u] = x1 + o1;
    }
    y->oc_env = env;
    y->oc_l1 = l1;
    y->oc_l2 = l2;
    y->oc_ff = ff;
    y->oc_sl = sl;
    y->oc_prev = pv;
    y->oc_dc = dc;
    y->oc_s1 = s1;
}

YH_RAM static __attribute__((noinline)) void ly_c_sat(ly_t *restrict y, float *restrict xs, float sat, float sat_a,
                                           float sat_g, float sat_n)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        float bump;
        y->sat_bump += 0.0142f * (x - y->sat_bump);
        bump = y->sat_bump;
        x = ly_tanh(sat_g * x) * sat_n;
        y->sat_lp += sat_a * (x - y->sat_lp);
        x = y->sat_lp + 0.6f * sat * bump;
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_drv(ly_t *restrict y, float *restrict xs, float drv_b, float drv_g,
                                           float drv_n, float drv_off, float dv_ta, float dv_hb)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        x = (ly_tanh(drv_g * (x + drv_b)) - drv_off) * drv_n;
        y->dv_h += 0.0013f * (x - y->dv_h);       /* (the bias and an uneven note leave an offset after the clip: out) */
        x -= y->dv_h;
        if (dv_ta < 0.999f) {                     /* (the tone: §1.3c) */
            y->dv_lp += dv_ta * (x - y->dv_lp);
            x = y->dv_lp + dv_hb * (x - y->dv_lp);
        }
        xs[j] = x;
    }
}

/* DIST type BASS (FULL load only): the bass amp's split (after M-PYRE's amp.c track_bass): the low end (two poles at ~220 Hz) stays clean,
 * the mids and highs above it are driven (tanh, 3x .. 190x with DIST) and rounded (one pole ~4.5 kHz), and added back to the low end:
 * the weight of a DI bass with the growl of an amp's. The part's DC out as the other drive's. */
static __attribute__((noinline)) void ly_c_drvs(ly_t *restrict y, float *restrict xs, float g, float k)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j], hi;
        y->dv_l1 += 0.0309f * (x - y->dv_l1);
        y->dv_l2 += 0.0309f * (y->dv_l1 - y->dv_l2);
        hi = x - y->dv_l2;
        y->dv_pl += 0.47f * (ly_tanh(g * hi) - y->dv_pl);
        x = y->dv_l2 + k * y->dv_pl;
        y->dv_h += 0.0013f * (x - y->dv_h);
        xs[j] = x - y->dv_h;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_amp(ly_t *restrict y, float *restrict xs, float amp_a, float amp_b,
                                           float amp_g, float amp_mix, float amp_n, float amp_off)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        float u = (ly_tanh(amp_g * (x + amp_b)) - amp_off) * amp_n;
        y->amp_h += 0.0128f * (u - y->amp_h);
        u -= y->amp_h;
        y->amp_l1 += amp_a * (u - y->amp_l1);
        y->amp_l2 += amp_a * (y->amp_l1 - y->amp_l2);
        x += amp_mix * (y->amp_l2 - x);
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_ring(ly_t *restrict y, float *restrict xs, const uint8_t *restrict nss,
                                            uint32_t rm_inc, float rng_, float rm_m, float rm_pk, float rm_dp)
{
    const volatile ly_gv_t *const G = LYG;
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        const int nstep = nss[j];
        if (nstep && ly_r01(y) < (0.2f + 0.6f * rng_) * rm_pk) {
            uint32_t n = G->chn ? G->ch[(uint32_t)(ly_r01(y) * 5.99f) % G->chn] : 60u, o = (uint32_t)(ly_r01(y) * 2.99f);
            float f = 44100.0f / LY_PC[(n + (o == 2u ? 7u : 0u)) % 12u] * (o == 1u ? 64.0f : 32.0f);
            y->rm_f = f;
            rm_inc = LY_INC(f * rm_m);
        }
        y->rm_ph += rm_inc;
        x *= 1.0f - rng_ * rm_dp + rng_ * rm_dp * 1.2f * ly_sin(y->rm_ph);
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_fuzz(ly_t *restrict y, float *restrict xs, float *restrict ses, float spt,
                                            float spt_g, float spt_mix, float spt_n, float spt_b)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        float a = x < 0.0f ? -x : x, u;
        y->sput_env = a > y->sput_env ? a : y->sput_env * 0.9995f;
        u = spt_g * (x + 0.05f * spt * spt_b);    /* (2026-11-27, the CPU: a cubic clip, not tanh's divide) */
        u = u < -1.5f ? -1.5f : u > 1.5f ? 1.5f : u;
        u = (u - 0.148148f * u * u * u) * spt_n;
        x += spt_mix * (u - x);
        ses[j] = y->sput_env;
        xs[j] = x;
    }
}

/* AM RADIO, OLD PHONE: the band and its clip, every sample (2026-11-27 at a half or a quarter of the rate, the CPU;
 * 2026-11-29 the full rate again, the user's A/B) */
YH_RAM static __attribute__((noinline)) void ly_c_band(ly_t *restrict y, float *restrict xs, float b_g, float b_hp, float b_lp,
                                            float b_mix, float b_n, float bnd, const float *restrict bp_)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        float u;
        y->bd_h1 += b_hp * (x - y->bd_h1);
        u = x - y->bd_h1;
        y->bd_h2 += b_hp * (u - y->bd_h2);
        u -= y->bd_h2;
        y->bd_l1 += b_lp * (u - y->bd_l1);
        y->bd_l2 += b_lp * (y->bd_l1 - y->bd_l2);
        u = y->bd_l2;
        u = ly_tanh(b_g * (u + bp_[5] * bnd * u * (u < 0.0f ? -u : u) * 4.0f)) * b_n;
        x += b_mix * (u - x);
        xs[j] = x;
    }
}

/* the grit's level out, matched to what came in (2026-11-27, the CPU: at the block's rate, was a sample's: a divide
 * and a Newton step a sample). The powers in and out one-pole at the block (the sample's 0.002 over CTL samples),
 * the gain the ratio's square root (a Newton step from the last, as a sample's did), smoothed at the block (0.0005 a sample's) and
 * ramped across the block. pin: the block's sum of squares in */
#define AGC_P  0.0621f                               /* 1 - 0.998^32 */
#define AGC_G  0.01588f                              /* 1 - 0.9995^32 */
YH_RAM static __attribute__((noinline)) void ly_c_agc(ly_t *restrict y, float *restrict xs, float pin)
{
    uint32_t j;
    float po = 0.0f, g2, g, g0 = y->agc_g, dg;
    for (j = 0; j < CTL; j++)
        po += xs[j] * xs[j];
    y->agc_i += AGC_P * (pin * (1.0f / CTL) - y->agc_i);
    y->agc_o += AGC_P * (po * (1.0f / CTL) - y->agc_o);
    g2 = y->agc_o > 1.0e-10f ? y->agc_i / y->agc_o : 1.0f;
    g2 = g2 < 0.0156f ? 0.0156f : g2 > 64.0f ? 64.0f : g2;
    g = g0;
    g = 0.5f * (g + g2 / g);
    g = g < 0.125f ? 0.125f : g > 8.0f ? 8.0f : g;
    y->agc_g = g0 + AGC_G * (g - g0);
    dg = (y->agc_g - g0) * (1.0f / CTL);
    for (j = 0; j < CTL; j++) {
        g0 += dg;
        xs[j] *= g0;
    }
}

/* FORMANT: two resonances (Q 8), the dry kept under. (2026-11-27, the CPU: at half the rate, the vowels are under
 * 1.2 kHz: each pair of samples in averaged, the filters run once a pair (fq1 / fq2 for 22.05 kHz), their out linear
 * between pairs; the state in registers, not y's) */
YH_RAM static __attribute__((noinline)) void ly_c_frm(ly_t *restrict y, float *restrict xs, float fq1, float fq2, float fmix)
{
    float b1 = y->fm1b, l1 = y->fm1l, b2 = y->fm2b, l2 = y->fm2l, o1 = y->fm_o1;
    uint32_t j;
    for (j = 0; j < CTL; j += 2u) {
        const float x0 = xs[j], x1 = xs[j + 1u], x = 0.5f * (x0 + x1);
        float h, o;
        h = x - l1 - 0.125f * b1;
        b1 += fq1 * h;
        l1 += fq1 * b1;
        h = x - l2 - 0.125f * b2;
        b2 += fq2 * h;
        l2 += fq2 * b2;
        o = 2.2f * 0.125f * (b1 + 0.6f * b2);
        xs[j] = x0 + fmix * (0.5f * (o1 + o) - 0.7f * x0);
        xs[j + 1u] = x1 + fmix * (o - 0.7f * x1);
        o1 = o;
    }
    y->fm1b = b1;
    y->fm1l = l1;
    y->fm2b = b2;
    y->fm2l = l2;
    y->fm_o1 = o1;
}

YH_RAM static __attribute__((noinline)) void ly_c_hum(ly_t *restrict y, float *restrict xs, float bnd,
                                           const float *restrict bp_)
{
    uint32_t j;                                      /* (every sample again, 2026-11-29: the user's A/B) */
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        y->hum_ph += LY_INC(60.0f);
        x += bp_[6] * bnd * (ly_sin(y->hum_ph) + 0.4f * ly_sin(y->hum_ph * 3u)) + bp_[7] * bnd * ly_rand(y);
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_starve(ly_t *restrict y, float *restrict xs, const float *restrict ses,
                                              float spt)
{
    uint32_t j;
    float thr = 0.0f;
    const int left = y->sput_left > 0;
    for (j = 0; j < CTL; j++) {
        float x = xs[j], gt;
        if (!(j & 3u))                               /* (2026-11-27, the CPU: the threshold's jitter every 4 samples) */
            thr = 0.012f * spt * (0.7f + 0.6f * ly_r01(y));
        gt = left || ses[j] < thr ? 0.0f : 1.0f;
        y->sput_g += (gt - y->sput_g) * 0.02f;
        x *= y->sput_g;
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_wow(ly_t *restrict y, float *restrict xs, float wd, float wd_a, float wd_v)
{
    uint32_t j;
    for (j = 0; j < CTL; j++) {
        float x = xs[j];
        float d = wd, f;
        uint32_t di;
        y->wl[y->wi] = ly_q(x);
        wd += wd_v;
        wd_v += wd_a;
        di = (uint32_t)d;
        f = d - (float)di;
        x = ((float)y->wl[(y->wi - di) & (LY_WN - 1u)] * (1.0f - f) + (float)y->wl[(y->wi - di - 1u) & (LY_WN - 1u)] * f) *
            (1.0f / 8192.0f);
        y->wi = (uint16_t)((y->wi + 1u) & (LY_WN - 1u));
        xs[j] = x;
    }
}

YH_RAM static __attribute__((noinline)) void ly_c_dust(ly_t *restrict y, float *restrict xs, float dust, float dust_p,
                                            float dust_s, float dust_c)
{
    /* (2026-11-27, the CPU: the level followed a block at a time, its peak; one draw a sample, its bits the test for
     * a click (an integer compare) and the hiss; was up to four draws and the level a sample) */
    const uint32_t thr = (uint32_t)(dust_p * 4294967296.0f);
    float pk = 0.0f, gp, hs, dc = y->d_click;
    uint32_t j, rng = y->rng;
    for (j = 0; j < CTL; j++) {
        const float a = xs[j] < 0.0f ? -xs[j] : xs[j];
        pk = a > pk ? a : pk;
    }
    y->d_env = pk > y->d_env * 0.99044f ? pk : y->d_env * 0.99044f;   /* (0.9997^32) */
    gp = y->d_env * 3.0f;
    gp = 0.25f + 0.75f * (gp > 1.0f ? 1.0f : gp);
    hs = 0.0025f * dust * gp * (1.0f / 2147483648.0f);
    for (j = 0; j < CTL; j++) {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        if (rng < thr) {
            float rr;
            y->rng = rng;
            rr = ly_r01(y);
            dc = (ly_rand(y) < 0.0f ? -1.0f : 1.0f) * (0.03f + 0.25f * dust) * rr * rr * gp * dust_s;
            rng = y->rng;
        }
        xs[j] += dc + hs * (float)(int32_t)rng;
        dc *= dust_c;                              /* (-0.55: a tick; towards +0.6: a thud) */
    }
    y->rng = rng;
    y->d_click = dc;
}

/* one control block of part k: in (CTL values of the part) into ol, or (stereo, mixer's scale). 0: no layer is on and
 * the sound is the instrument's (the caller adds it as it is) */
/* a block's shaping (§1.3b): the notes' ages, the playhead, the sound's level, then each knob's amount through the gem
 * (ly_shape) into sx; 0 when no knob moves a layer */
static int lay_shape(uint32_t k, const int32_t *in, uint32_t at, float lbar, float *sx)
{
    lsh_t *q = &lsh[k];
    const float six = (float)LYG->six;
    float pos;
    uint32_t j, g = ly_gem[k] % LG_N;
    int any = 0;
    q->on_age = q->on_age < 0x40000000u ? q->on_age + CTL : q->on_age;
    q->off_age = q->off_age < 0x40000000u ? q->off_age + CTL : q->off_age;
    if (lbar >= 0.0f) {
        pos = lbar + (float)at / six;
    } else {
        q->clk += (float)CTL / six;
        if (q->clk >= 192.0f)
            q->clk -= 192.0f;
        pos = q->clk;
    }
    q->pos = pos;
    q->sbt = q->bm = 0.0f;                           /* (IMPURITY's side and band: set by ly_shape below) */
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    q->blk++;
#endif
    for (j = 0; j < SYN_NKNOB; j++) {
        const float x = ly_sx[k][j];
        if (x > 0.0f) {
            sx[j] = ly_shape(q, g, j, x, pos, six);
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
            if (ly_plain())                          /* (the host: CHRYS_SHAPE_OFF, the plain effect) */
                sx[j] = x;
#endif
            sx[j] = sx[j] < 0.0f ? 0.0f : sx[j] > 1.0f ? 1.0f : sx[j];
            ly_gn[k][j] = sx[j] >= x ? 1.0f : sx[j] / x;
            any = 1;
        } else {
            sx[j] = 0.0f;
            ly_gn[k][j] = 1.0f;
        }
    }
    if (ly_plain())
        q->sbt = q->bm = 0.0f;
    q->sbv += (q->sbt - q->sbv) * 0.25f;             /* (the side glided: ~3 ms, no click at a step) */
    if (q->sbv < 0.002f && q->sbv > -0.002f && q->sbt == 0.0f)
        q->sbv = 0.0f;
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    {                                                /* (the host: CHRYS_SHAPE_LOG names a file for each knob's amount
                                                      * and its shaped amount, every 4th block: tools/renders/gem_fx_charts.py) */
        static FILE *lf;
        static int lon = -1;
        if (lon < 0) {
            const char *fn = getenv("CHRYS_SHAPE_LOG");
            lf = fn ? fopen(fn, "w") : 0;
            lon = lf != 0;
        }
        if (lon && any && !(q->blk & 3u))
            fprintf(lf, "%u %u %lu %.4f %.4f %.4f %.4f %.4f %.4f\n", (unsigned)k, (unsigned)g, (unsigned long)q->blk,
                    ly_sx[k][0], ly_sx[k][1], 0.0, sx[0], sx[1], 0.0);
    }
#endif
    return any;
}

/* one layer's character this block (§1.3c): each knob that moves it and says something, weighted by its routes and
 * shaped amount; the echo time the strongest knob's; else as it was (o: SYN_NCHR) */
static const float LY_CH0[SYN_NCHR] = {0.0f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f};
static void lay_chr(uint32_t k, const float *sx, int shaped, uint32_t layer, float *o)
{
    const uint32_t rk = ly_rk[k][layer];
    uint32_t p, j;
    for (p = 0; p < SYN_NCHR; p++) {
        float sw = 0.0f, sv = 0.0f, best = 0.0f;
        o[p] = LY_CH0[p];
        if (!shaped || !rk || ly_plain())
            continue;
        for (j = 0; j < SYN_NKNOB; j++) {
            float c, w;
            if (!(rk >> j & 1u))
                continue;
            c = ly_chv[k][j][p];
            w = (float)ly_sw[k][j][layer] * sx[j];
            if (w <= 0.0f || c < -999.0f)
                continue;
            if (p == 0u || p == 5u) {                /* (CH_TIME, CH_WKIND: not blended) */
                if (w > best) {
                    best = w;
                    o[p] = c;
                }
            } else {
                sw += w;
                sv += w * c;
            }
        }
        if (sw > 0.0f)
            o[p] = sv / sw;
    }
}

/* one character value of one layer (lay_chr's, one parameter) */
enum { LC_TIME, LC_TONE, LC_WIDTH, LC_FEED, LC_WOB, LC_WKIND, LC_RATE, LC_DEPTH, LC_HOLD };
YH_RAM static __attribute__((noinline)) float lay_c1(uint32_t k, const float *sx, int shaped, uint32_t layer, uint32_t p)
{
    float sw = 0.0f, sv = 0.0f, best = 0.0f, o = LY_CH0[p];
    const uint32_t rk = ly_rk[k][layer];
    uint32_t j;
    if (!shaped || !rk || ly_plain())
        return o;
    for (j = 0; j < SYN_NKNOB; j++) {
        float c, w;
        if (!(rk >> j & 1u))
            continue;
        c = ly_chv[k][j][p];
        w = (float)ly_sw[k][j][layer] * sx[j];
        if (w <= 0.0f || c < -999.0f)
            continue;
        if (p == LC_TIME || p == LC_WKIND) {
            if (w > best) {
                best = w;
                o = c;
            }
        } else {
            sw += w;
            sv += w * c;
        }
    }
    return sw > 0.0f ? sv / sw : o;
}

/* every sounding layer's character this block, once (the CPU, 2026-11-26: ~130 lay_c1 calls written out in lay_block
 * took 9 KB of code, and with many effects on the effects' code outgrew the device's 32 KB flash cache: ALL 33.5 ->
 * 64.8 %): row its LY_CH0 unless on and shaped (lay_c1's values), wv its wobble, pu AGE's pulse (lay_pulse, below);
 * one set a core (lay_block runs on both) */
typedef struct {
    const float *row[SYN_NLAYERS];
    float wv[SYN_NLAYERS], pu[SYN_NLAYERS], v[SYN_NLAYERS][SYN_NCHR];
    uint32_t set;                                /* the rows not their defaults (once all: row starts 0) */
} ly_chs_t;
static ly_chs_t ly_chs[2] = {{.set = 0xFFFFFFFFu >> (32u - SYN_NLAYERS)}, {.set = 0xFFFFFFFFu >> (32u - SYN_NLAYERS)}};
YH_RAM static __attribute__((noinline)) float lay_pulse(const lsh_t *q, float t, float hold);
YH_RAM static __attribute__((noinline)) void lay_chs(uint32_t k, const float *sx, int shaped, const ly_t *y, const float *w3,
                                              ly_chs_t *cs)
{
    uint32_t i, j, p, m;
    for (m = cs->set; m; m &= m - 1u) {          /* (the defaults again where the last block set them) */
        i = (uint32_t)__builtin_ctz(m);
        cs->row[i] = LY_CH0;
        cs->wv[i] = 0.0f;
        cs->pu[i] = 1.0f;
    }
    cs->set = 0;
    if (!shaped)                                 /* (lay_c1 gives LY_CH0 unless shaped) */
        return;
    float c3[SYN_NKNOB][SYN_NCHR];                       /* the knobs' character, read once a block (not once a layer) .. */
    uint32_t vm[SYN_NCHR];                       /* .. and which knobs set each value (bit j; -1000 unset) */
    for (p = 0; p < SYN_NCHR; p++) {
        vm[p] = 0;
        for (j = 0; j < SYN_NKNOB; j++) {
            c3[j][p] = ly_chv[k][j][p];
            vm[p] |= c3[j][p] < -999.0f ? 0u : 1u << j;
        }
    }
    for (m = y->cm; m; m &= m - 1u) {            /* (cm: every layer whose c is not 0) */
        const uint32_t rk = ly_plain() ? 0u : ly_rk[k][i = (uint32_t)__builtin_ctz(m)];
        const float *r = LY_CH0;
        float w[SYN_NKNOB];
        if (!(y->c[i] > 0.0f))                   /* (as LCH, LWV, LPU were: a layer on) */
            continue;
        cs->set |= 1u << i;
        if (rk) {                                /* lay_c1's values: the knobs that reach it with a weight, each
                                                  * value's weighted mean over those that set it (the same sums in the
                                                  * same order as lay_c1's; CPU, 2026-11-27) */
            float *const v = cs->v[i];
            float sws[8];
            uint32_t a = 0, sk = 0, va;
            for (j = 0; j < SYN_NKNOB; j++) {
                w[j] = rk >> j & 1u ? (float)ly_sw[k][j][i] * sx[j] : 0.0f;
                a |= w[j] > 0.0f ? 1u << j : 0u;
            }
            for (p = 0; p < SYN_NCHR; p++) {
                va = a & vm[p];
                if (!va) {
                    v[p] = LY_CH0[p];
                } else if (p == LC_TIME || p == LC_WKIND) {   /* (the strongest knob's; the first of equals) */
                    float best = 0.0f, o = LY_CH0[p];
                    for (j = 0; j < SYN_NKNOB; j++)
                        if (va >> j & 1u && w[j] > best) {
                            best = w[j];
                            o = c3[j][p];
                        }
                    v[p] = o;
                } else {
                    float sv = 0.0f;
                    if (!(sk >> va & 1u)) {      /* (each set of knobs' weight, once) */
                        float sw = 0.0f;
                        for (j = 0; j < SYN_NKNOB; j++)
                            if (va >> j & 1u)
                                sw += w[j];
                        sws[va] = sw;
                        sk |= 1u << va;
                    }
                    for (j = 0; j < SYN_NKNOB; j++)
                        if (va >> j & 1u)
                            sv += w[j] * c3[j][p];
                    v[p] = sv / sws[va];
                }
            }
            r = v;
        }
        cs->row[i] = r;
        cs->wv[i] = r[LC_WOB] * w3[(uint32_t)r[LC_WKIND] % 3u];
        if (r[LC_TIME] != 0.0f && (rk & 1u))     /* (lay_pulse: 1 with no time; AGE's only, §1.5: IMPURITY's effects
                                                  * take the timing where they have a time of their own) */
            cs->pu[i] = lay_pulse(&lsh[k], r[LC_TIME], r[LC_HOLD]);
    }
}

/* one layer's character this block: lay_chs's row when the layer is on (the same values: CPU, 2026-11-27), else
 * lay_chr's into o */
static const float *lay_row(uint32_t k, const float *sx, int shaped, const ly_t *y, const ly_chs_t *cs, uint32_t layer,
                            float *o)
{
    if (y->c[layer] > 0.0f)
        return cs->row[layer];
    lay_chr(k, sx, shaped, layer, o);
    return o;
}

/* AGE's pulse for an effect with no time of its own (§1.3c): 0.4 .. 1 on the gem's grid (t: 1/16s; < 0 free, ms),
 * smooth, or stepped on a heavy gem (hold > 0.6); 1 when no grid */
YH_RAM static __attribute__((noinline)) float lay_pulse(const lsh_t *q, float t, float hold)
{
    float u;
    if (t == 0.0f)
        return 1.0f;
    u = t > 0.0f ? q->pos / t : q->clk * (float)LYG->six / (-t * 44.1f);
    u -= (float)(int32_t)u;
    if (hold > 0.6f)
        return u < 0.5f ? 1.0f : 0.4f;
    return 0.7f + 0.3f * ly_sin((uint32_t)(u * 4294967295.0f) + 0x40000000u);
}

/* the character's wobble this block, -1..1, each kind: a smooth drift (0.6 Hz), stepped (a 1/8), random (a 1/32) */
static void lay_wob(lsh_t *q, float *w3)
{
    int32_t st;
    q->wph += (uint32_t)(0.6f * 4294967296.0f / 44100.0f * (float)CTL);
    st = (int32_t)(q->pos * 0.5f);
    if (st != q->wsi) {
        q->wsi = st;
        q->wst = ly_qr(q);
    }
    st = (int32_t)(q->pos * 2.0f);
    if (st != q->wri) {
        q->wri = st;
        q->wrn = ly_qr(q);
    }
    w3[0] = ly_sin(q->wph);
    w3[1] = q->wst;
    w3[2] = q->wrn;
}

/* the pattern buffers given out (LY_NPAT for the parts), before a chunk's layers run on either core (synth.c
 * render_chunk; the bench's before its own): a part that may record or read one this chunk keeps its own or takes a
 * free one: its PATTERN on in a mode that reads it (ECHO TAPS, RETRIGGER, REVERSE, PITCH STEPS, SCRATCH), GLITCH or
 * TAPE STOP, each where it is or where a target, a floor or a knob's route may take it (more than lay_block will use,
 * so a part never lacks one it had). v: the split part's settings (its layers this chunk run on them too), or 0. A part
 * asleep gives its buffer to one waiting; with none free, a part waits, those three off (lay_block: as the heavy set's,
 * one at a time) */
static int ly_pbm(uint32_t pmr)                      /* a pattern (K1's mode) that reads the buffer */
{
    const uint32_t pm = pmr ? (pmr - 1u) / SYN_PAT_RHY + 1u : 0u;
    return pm == 2u || pm == 4u || pm >= 7u;
}
static int ly_pwant(uint32_t k, const ly_view_t *v)
{
    static const uint8_t L[3] = {SYN_LY_PATTERN, SYN_LY_GLITCH, SYN_LY_TAPESTOP};
    const ly_t *const y = &ly[k];
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        const uint32_t l = L[i];
        int r = y->c[l] != 0.0f || ly_tgt[k][l] != 0.0f || ly_floor[k][l] != 0.0f || ly_rk[k][l];
        if (v)
            r |= v->tgt[l] != 0.0f || v->flo[l] != 0.0f || v->rk[l];
        if (r && (i || ly_pbm(y->pm_cur) || ly_pbm(ly_mode[k][SYN_LM_PAT]) || (v && ly_pbm(v->mode[SYN_LM_PAT]))))
            return 1;
    }
    return 0;
}
static void ly_pat_plan(uint32_t pe, const ly_view_t *v)   /* pe: the split part (NTRK none) */
{
    uint32_t k, q, used = 0, want = 0;
    for (k = 0; k < NTRK; k++)
        if (ly_pwant(k, k == pe ? v : 0))
            want |= 1u << k;
        else
            ly_pslot[k] = 0;
    for (k = 0; k < NTRK; k++)
        if (ly_pslot[k])
            used |= 1u << (ly_pslot[k] - 1u);
    for (k = 0; k < NTRK; k++) {
        if (!(want >> k & 1u) || ly_pslot[k])
            continue;
        for (q = 0; q < LY_NPAT && (used >> q & 1u); q++)
            ;
        if (q == LY_NPAT) {                          /* (none free: one asleep's, if any) */
            uint32_t h;
            for (h = 0; h < NTRK; h++)
                if (ly_pslot[h] && ly[h].zz && h != pe)
                    break;
            if (h == NTRK)
                continue;
            q = ly_pslot[h] - 1u;
            ly_pslot[h] = 0;
        }
        ly_pslot[k] = (uint8_t)(q + 1u);
        used |= 1u << q;
    }
}

YH_RAM __attribute__((noinline)) static int lay_block(uint32_t k, const int32_t *in, int32_t *ol, int32_t *orr, uint32_t at,
                     float lbar)   /* at: frames into the render; lbar: ly_bar then (synth.c: a part split, a chunk on) */
{
    ly_t *y = &ly[k];
    const volatile float *tg = ly_tgt[k], *fl = ly_floor[k];
    float t[SYN_NLAYERS];
    uint32_t i, j;
    float mx = 0.0f;
    const uint32_t lc = YH_FAR(plat_core)() & 1u;
    const volatile ly_gv_t *const G = ly_gp[lc];
    const uint32_t gen = ly_gen[k];                  /* (read before the targets: a write after it bumps it again) */
    float sx[SYN_NKNOB];
    BN2_MARK();
    const int shaped = lay_shape(k, in, at, lbar, sx);   /* the gem's shaping: each knob's amount this block (§1.3b) */
    if (ly_tgt[k][SYN_LY_CHAOS] > 0.0f || ly[k].c[SYN_LY_CHAOS] > 0.0f) {   /* ENGINE CHAOS's character (synth.c) */
        lsh[k].cx_rate = lay_c1(k, sx, shaped, SYN_LY_CHAOS, LC_RATE);
        lsh[k].cx_depth = lay_c1(k, sx, shaped, SYN_LY_CHAOS, LC_DEPTH) * (1.0f + 2.0f * lay_c1(k, sx, shaped, SYN_LY_CHAOS, LC_FEED));
        lsh[k].cx_hold = lay_c1(k, sx, shaped, SYN_LY_CHAOS, LC_HOLD);
    }
    BN2_LAP(BN_LY_SHAPE);
    if (y->still && y->gseen == gen && !shaped) {   /* settled, the same targets: the glide would move nothing */
        mx = y->mxs;
    } else {
        uint32_t moved = 0, m, lm;
        if (!y->lok || y->lgen != gen) {             /* (the layers a target, a floor or a route reaches: anew when
                                                      * one is written, ly_gen bumped) */
            for (lm = 0, i = 0; i < SYN_NLAYERS; i++)
                if (tg[i] != 0.0f || fl[i] != 0.0f || ly_rk[k][i])
                    lm |= 1u << i;
            y->lmask = lm;
            y->lgen = gen;
            y->lok = 1;
        }
        memset(t, 0, sizeof t);                      /* (a layer none reaches: its target 0, as the sum gave) */
        for (m = y->lmask; m; m &= m - 1u) {
            float a;
            uint32_t rk;
            i = (uint32_t)__builtin_ctz(m);
            a = tg[i];
            rk = shaped ? ly_rk[k][i] : 0u;
            for (j = 0; rk; j++, rk >>= 1)           /* (the knobs that reach it: a zero route adds nothing) */
                if (rk & 1u)
                    a += (float)ly_sw[k][j][i] * 0.01f * sx[j];
            a = a > 1.0f ? 1.0f : a;
            t[i] = fl[i] + (1.0f - fl[i]) * a;
        }
        for (m = y->lmask | y->cm; m; m &= m - 1u) {   /* glide the layers; ECHO lets go slowly (its tail rings) */
            float c0, r;
            i = (uint32_t)__builtin_ctz(m);
            c0 = y->c[i];
            if (c0 == 0.0f && t[i] == 0.0f)          /* (off and staying off: the glide would leave it at 0) */
                continue;
            r = i == SYN_LY_DELAY && t[i] < y->c[i] ? 0.01f : 0.1f;
            y->c[i] += (t[i] - y->c[i]) * r;
            if (y->c[i] < 0.002f && t[i] <= 0.0f)
                y->c[i] = 0.0f;
            y->cm = y->c[i] != 0.0f ? y->cm | 1u << i : y->cm & ~(1u << i);
            moved |= y->c[i] != c0;
            if (i != SYN_LY_RESLEN && i != SYN_LY_CHAOS) /* (a length alone sounds nothing; CHAOS is the engine's) */
                mx = y->c[i] > mx ? y->c[i] : mx;
        }
        y->still = (uint8_t)!moved;                  /* (a switch-on below clears it: y's memset) */
        y->gseen = gen;
        y->mxs = mx;
    }
    BN2_LAP(BN_LY_GLIDE);
    if (mx <= 0.0f) {
        y->on = 0;
        BN2_LAP(BN_LY_OFF);
        return 0;
    }
    if (!y->on) {                                    /* switching on: the lines and states clean */
        memset(y, 0, sizeof *y);
        memset(ly_echo[k], 0, sizeof ly_echo[k]);
        memset(ly_ring[k], 0, sizeof ly_ring[k]);   /* (its pattern buffer: cleaned as it comes on, below) */
        for (i = 0; i < SYN_NLAYERS; i++) {
            y->c[i] = t[i] * 0.1f;
            y->cm |= y->c[i] != 0.0f ? 1u << i : 0u;
        }
        y->rng = 0x1234567u + k * 0x9E3779B1u;
        y->wear_g = 1.0f;
        y->on = 1;
        y->pw2 = 0x55555555u;
        y->pf2 = 0x33333333u;
        y->pc2 = 0x80000000u;
        y->agc_g = y->sput_g = y->rs_g = y->lvg = y->pmp = 1.0f;
        y->pst = -1;
        y->lz[0] = 1.0f + (float)k;
        y->lz[1] = 1.0f;
        y->lz[2] = 20.0f;
    }
    {                                                /* asleep: a part silent with its layers' tails gone (a preset's
                                                      * own effects keep them on, idle parts too: 2026-11-24, the CPU) */
        int32_t any = 0;
        for (j = 0; j < CTL; j++)
            any |= in[j];
        if (any) {
            y->qt = 0;
            y->zz = 0;
        } else if (y->zz) {
            BN2_LAP(BN_LY_OFF);
            return 0;
        } else if (y->qt < LY_QUIET) {
            y->qt += CTL;
        }
    }
    {                                                /* the ring's owner: the strongest heavy layer (kept while > 1 %) */
        const float sm_ = y->c[SYN_LY_COLOUR] * 0.75f > y->c[SYN_LY_SHIMMER] ? y->c[SYN_LY_COLOUR] * 0.75f : y->c[SYN_LY_SHIMMER];
        const float ha[5] = {0.0f, y->c[SYN_LY_RES], sm_, y->c[SYN_LY_GRAINS], y->c[SYN_LY_FREEZE]};
        uint32_t m = y->hm, b = HV_NONE;
        if (m == HV_NONE || ha[m] <= 0.01f) {
            for (i = HV_RES; i <= HV_FREEZE; i++)
                if (ha[i] > 0.003f && (b == HV_NONE || ha[i] > ha[b]))
                    b = i;
            m = b;
        }
        if (m != y->hm) {                            /* a new owner: the ring and its states clean */
            y->hm = (uint8_t)m;
            y->fz_on = 0;
            y->fz_rec = 0;
            y->fz_env = 0.0f;
            y->sh_lp = 0.0f;
            y->gr_wait = 0;
            memset(y->gr, 0, sizeof y->gr);
            for (i = 0; i < 4u; i++)
                y->rp[i] = y->rg[i] = y->rlp[i] = 0.0f;
            y->renv = y->r_o1 = 0.0f;
            memset(ly_ring[k], 0, sizeof ly_ring[k]);
        }
    }
    {
        const uint8_t preq = ly_mode[k][SYN_LM_PAT];   /* K1 turned: the old pattern out, then the new one in (a
                                                        * switch in a sample clicked, turning through the choices) */
        if (preq != y->pm_cur && y->pfade <= 0.0f) {
            y->pm_cur = preq;
            y->rt_m = 0;                             /* (RETRIGGER, REVERSE: live until their next step or part) */
            y->lvg = y->pmp = y->chg = 1.0f;
            y->r_f = y->fgo = 0.0f;
        }
        float chd_[SYN_NCHR], chc_[SYN_NCHR], chb_[SYN_NCHR], w3[3] = {0.0f, 0.0f, 0.0f};   /* the character
                                                      * (§1.3c): DELAY's, CHORUS's, BITCRUSH's; the wobble of each kind */
        lsh_t *const qh = &lsh[k];
        if (shaped)
            lay_wob(qh, w3);
        ly_chs_t *const cs = &ly_chs[lc];
        lay_chs(k, sx, shaped, y, w3, cs);
        const float *const chD = lay_row(k, sx, shaped, y, cs, ly_sw[k][0][SYN_LY_DELAY] | ly_sw[k][1][SYN_LY_DELAY]
                                         ? SYN_LY_DELAY : SYN_LY_WARP, chd_);   /* (ECHO
                                                      * WARP: the delay's character) */
        const float *const chC = lay_row(k, sx, shaped, y, cs, SYN_LY_CHORUS, chc_);
        const float *const chB = lay_row(k, sx, shaped, y, cs, SYN_LY_CRUSH, chb_);
#define LCH(L, P) (cs->row[L][P])                    /* one layer's character value (lay_chs) */
#define LWV(L) (cs->wv[L])                           /* its wobble */
#define LPU(L) (cs->pu[L])                           /* AGE's pulse */
#define LTN(L, o) ly_exp2c((LCH(L, LC_TONE) - 0.5f) * (o))   /* the tone as a frequency's factor, o octaves a side */
        const float sat = y->c[SYN_LY_SAT], drv = y->c[SYN_LY_DRIVE], wow = y->c[SYN_LY_WOBBLE];
        const float wear = y->c[SYN_LY_WEAR], dust = y->c[SYN_LY_CRACKLE], crush = y->c[SYN_LY_CRUSH];
        const float muf = y->c[SYN_LY_LOWPASS], cho = y->c[SYN_LY_CHORUS], swy = y->c[SYN_LY_PAN];
        const float wrp = y->c[SYN_LY_WARP], ech = y->c[SYN_LY_DELAY] > 0.6f * wrp ? y->c[SYN_LY_DELAY] : 0.6f * wrp;
        const float amp = y->c[SYN_LY_AMP], dsm = y->c[SYN_LY_DOWNS], spt = y->c[SYN_LY_SPUTTER];
        const float frm = y->c[SYN_LY_FORMANT], glt0 = y->c[SYN_LY_GLITCH], tsp0 = y->c[SYN_LY_TAPESTOP];
        const float col = y->c[SYN_LY_COLOUR], pat0 = y->c[SYN_LY_PATTERN];
        const float osub = y->c[SYN_LY_SUBOCT], oup = y->c[SYN_LY_OCTUP];
        const float bnd = y->c[SYN_LY_RADIO] > 0.0f ? y->c[SYN_LY_RADIO] : y->c[SYN_LY_PHONE];
        const float *bp_ = LY_BAND[y->c[SYN_LY_RADIO] > 0.0f ? 0 : 1];
        const uint32_t pmr = y->pm_cur, pm = pmr ? (pmr - 1u) / SYN_PAT_RHY + 1u : 0u;   /* K1: the pattern .. */
        const uint32_t pv = pmr ? (pmr - 1u) % SYN_PAT_RHY : 0u;                                     /* .. and its rhythm */
        const uint32_t psl = ly_pslot[k];            /* the pattern buffer this part has (ly_pat_plan), 0 none: then
                                                      * what reads one is off, the sound through as it is */
        const int pbm = pm == 2u || pm == 4u || pm >= 7u, pneed = (pat0 > 0.0f && pbm) || glt0 > 0.0f || tsp0 > 0.0f;
        const float glt = pneed && !psl ? 0.0f : glt0, tsp = pneed && !psl ? 0.0f : tsp0;
        const float pat = pneed && !psl && pbm ? 0.0f : pat0;
        const int agc = frm > 0.0f || y->c[SYN_LY_SAT] > 0.0f || amp > 0.0f || y->c[SYN_LY_FOLD] > 0.0f || y->c[SYN_LY_RING] > 0.0f ||
                        spt > 0.0f || y->c[SYN_LY_CRUSH] > 0.0f || dsm > 0.0f || bnd > 0.0f;
        const int pbuf = pneed && psl;
        const float pf_step = preq == y->pm_cur && preq ? 1.0f / 256.0f : -1.0f / 256.0f;
        if (pbuf && (!y->pb_on || y->pb_sl != psl)) {   /* (the pattern buffer back on, or another: what it held is
                                                      * long gone, or another part's) */
            memset(ly_pat[psl - 1u], 0, sizeof ly_pat[0]);
            y->pfill = 0;
        }
        y->pb_on = (uint8_t)pbuf;
        y->pb_sl = (uint8_t)psl;
        const float amp_g = (1.0f + 18.0f * amp) * (amp > 0.0f ? LCH(SYN_LY_AMP, LC_DEPTH) * LPU(SYN_LY_AMP) *
                            (1.0f + 3.0f * LCH(SYN_LY_AMP, LC_FEED)) * (1.0f + 0.5f * LWV(SYN_LY_AMP)) : 1.0f);
        const float amp_b = 0.2f * amp, amp_off = amp > 0.0f ? ly_tanh(amp_g * amp_b) : 0.0f;
        const float amp_n = amp > 0.0f ? ly_nrm(amp_g) : 0.0f;
        const float amp_a = amp > 0.0f ? ly_op(ly_mn(15000.0f, (6500.0f - 3000.0f * amp) * LTN(SYN_LY_AMP, 2.0f))) : 0.0f;
        const float amp_mix = amp > 0.25f ? 1.0f : amp * 4.0f;
        const float ds_hold = (1.0f + 23.0f * dsm * dsm) *
                              (dsm > 0.0f ? (1.0f + 2.0f * LCH(SYN_LY_DOWNS, LC_HOLD)) * LCH(SYN_LY_DOWNS, LC_DEPTH) *
                                            (1.0f + 0.6f * LWV(SYN_LY_DOWNS)) / LPU(SYN_LY_DOWNS) : 1.0f);
        const uint32_t b_L = y->c[SYN_LY_RADIO] > 0.0f ? SYN_LY_RADIO : SYN_LY_PHONE;   /* (§1.3c: the band moved, the
                                                      * tuning drifting; its drive) */
        const float b_sh = bnd > 0.0f ? LTN(b_L, 2.0f) * ly_exp2c(0.7f * LWV(b_L)) : 1.0f;
        const float b_lz = (bp_[2] + (bp_[3] - bp_[2]) * bnd) * b_sh;   /* (the low-pass's Hz) */
        const float b_hp = bnd > 0.0f ? ly_op((bp_[0] + (bp_[1] - bp_[0]) * bnd) * b_sh) : 0.0f;   /* (each only when on) */
        const float b_lp = bnd > 0.0f ? ly_op(ly_mn(15000.0f, b_lz)) : 0.0f;
        const float b_g = (1.0f + bp_[4] * bnd) * (bnd > 0.0f ? LCH(b_L, LC_DEPTH) * LPU(b_L) * (1.0f + 3.0f * LCH(b_L, LC_FEED)) : 1.0f);
        const float b_n = bnd > 0.0f ? ly_nrm(b_g) : 0.0f, b_mix = bnd > 0.2f ? 1.0f : bnd * 5.0f;
        const float spt_g = (1.0f + 30.0f * spt) * (spt > 0.0f ? LCH(SYN_LY_SPUTTER, LC_DEPTH) * LPU(SYN_LY_SPUTTER) *
                            (1.0f + 2.0f * LCH(SYN_LY_SPUTTER, LC_FEED)) * (1.0f + 0.5f * LWV(SYN_LY_SPUTTER)) : 1.0f);
        const float spt_n = spt > 0.0f ? ly_nrm(spt_g) : 0.0f, spt_mix = spt > 0.2f ? 1.0f : spt * 5.0f;
        const float spt_b = spt > 0.0f ? 0.2f + 1.6f * LCH(SYN_LY_SPUTTER, LC_TONE) : 1.0f;   /* (the bias: the tone) */
        const float spt_dp = spt > 0.0f ? 1.0f + 4.0f * LCH(SYN_LY_SPUTTER, LC_FEED) : 1.0f;  /* (HEAT: more dropouts) */
        float fq1 = 0.0f, fq2 = 0.0f, fmix = frm > 0.25f ? 1.0f : frm * 4.0f, pf_rs = 0.0f;
        const float inv_six = 1.0f / (float)G->six;
        float tap[3], rL = 0.5f * (float)G->six, rvL;
        const uint32_t rv_seg = LY_RVS[pv];          /* REVERSE's part, 1/16s */
        const float sat_g = (1.0f + 8.0f * sat) * (sat > 0.0f ? LCH(SYN_LY_SAT, LC_DEPTH) * LPU(SYN_LY_SAT) *
                            (1.0f + 3.0f * LCH(SYN_LY_SAT, LC_FEED)) * (1.0f + 0.5f * LWV(SYN_LY_SAT)) : 1.0f);
        const float sat_n = sat > 0.0f ? ly_nrm(sat_g) : 0.0f;
        const float sat_a = ly_mn(0.98f, (0.9f - 0.65f * sat) * (sat > 0.0f ? 0.4f + 1.2f * LCH(SYN_LY_SAT, LC_TONE) : 1.0f));
        const float drv_g = (1.0f + 10.0f * drv) * (drv > 0.0f ? LCH(SYN_LY_DRIVE, LC_DEPTH) * LPU(SYN_LY_DRIVE) *
                            (1.0f + 6.0f * LCH(SYN_LY_DRIVE, LC_FEED)) * (1.0f + 0.7f * LWV(SYN_LY_DRIVE)) : 1.0f);
        const float dv_t = drv > 0.0f ? LCH(SYN_LY_DRIVE, LC_TONE) : 0.5f;   /* (IMPURITY: dark low-passed, bright
                                                      * its highs up, as DELAY's repeats) */
        const float dv_ta = dv_t < 0.5f ? 0.04f + 0.96f * (2.0f * dv_t) * (2.0f * dv_t) : dv_t > 0.5f ? 0.2f : 1.0f;
        const float dv_hb = dv_t < 0.5f ? 0.0f : 1.0f + 5.0f * (dv_t - 0.5f);
        const uint32_t drv_split = drv > 0.0f && YH_FAR(synth_bass_split)(k);   /* DIST type BASS (FULL load) */
        const float drv_n = drv > 0.0f ? ly_nrm(drv_g) : 0.0f;
        const float drv_b = 0.12f * drv * (drv > 0.0f ? 0.3f + 1.4f * LCH(SYN_LY_DRIVE, LC_TONE) : 1.0f);
        const float drv_off = drv > 0.0f ? ly_tanh(drv_g * drv_b) : 0.0f;
        const float wow_t = LCH(SYN_LY_WOBBLE, LC_TONE), wow_r = LCH(SYN_LY_WOBBLE, LC_RATE);   /* (§1.3c) */
        const float wow_d = 110.0f * wow * (1.5f - wow_t) * (1.0f + 3.0f * LCH(SYN_LY_WOBBLE, LC_FEED)) *
                            (1.0f + 0.6f * LWV(SYN_LY_WOBBLE));
        const float flt_d = 3.0f * wow * (0.3f + 1.4f * wow_t) * LCH(SYN_LY_WOBBLE, LC_DEPTH);
        const float wear_a = ly_mn(0.98f, (0.85f - 0.72f * wear) * (wear > 0.0f ? 0.4f + 1.2f * LCH(SYN_LY_WEAR, LC_TONE) : 1.0f));
        const float wear_dp = wear > 0.0f ? LCH(SYN_LY_WEAR, LC_RATE) * (1.0f + 4.0f * LCH(SYN_LY_WEAR, LC_FEED)) : 1.0f;
        float cr_L = 0.0f, mf_a = 0.0f, mf_mix = 0.0f;
        const float ch_d0 = (40.0f + 260.0f * cho) * LY_CHM[ly_mode[k][SYN_LM_CHORUS]][3] * chC[7];
        const float ch_dep = ly_mn(ch_d0, (float)(LY_CN - 4u) - LY_CHM[ly_mode[k][SYN_LM_CHORUS]][2]);   /* (within
                                                      * the line: the fifth mode's 900 + 420 reached past it, reading
                                                      * what lay before it; 2026-11-24) */
        const float dust_p = (2.0f + 70.0f * dust) * (1.0f / 44100.0f) *
                             (dust > 0.0f ? LCH(SYN_LY_CRACKLE, LC_RATE) * LPU(SYN_LY_CRACKLE) *
                              (1.0f + 3.0f * (LWV(SYN_LY_CRACKLE) > 0.0f ? LWV(SYN_LY_CRACKLE) : 0.0f)) : 1.0f);
        const float dust_s = dust > 0.0f ? LCH(SYN_LY_CRACKLE, LC_DEPTH) : 1.0f;   /* (the clicks' size, colour) */
        const float dust_c = dust > 0.0f ? ly_mn(0.6f, -0.55f + (0.5f - LCH(SYN_LY_CRACKLE, LC_TONE)) * 2.3f) : -0.55f;
        const float e_send = 0.8f * (ech > 0.6f ? 1.0f : ech * 1.6667f);
        const float e_fb = ly_mn(0.95f, 0.25f + 0.55f * ech + 0.13f * wrp + chD[3]);   /* (ECHO WARP: towards
                                                      * running away, 0.93; + HEAT's feedback) */
        const float e_tc = ly_mn(0.98f, 0.45f * ly_exp2c((chD[1] - 0.5f) * 4.0f));   /* (the repeats' tone) */
        const float e_w = chD[2];                    /* (ping-pong .. mono) */
        const float e_t2 = chD[1] < 0.5f ? 2.0f * chD[1] : 0.0f;   /* (dark: the repeats low-passed, to ~200 Hz at 0;
                                                      * bright: their highs over ~1 kHz up, x 4 at 1) */
        const float e_ta = chD[1] < 0.5f ? 0.03f + 0.97f * e_t2 * e_t2 : chD[1] > 0.5f ? 0.15f : 1.0f;
        const float e_hb = chD[1] < 0.5f ? 0.0f : 1.0f + 6.0f * (chD[1] - 0.5f);
        const float e_wet = 0.9f * (ech > 0.6f ? 1.0f : ech * 1.6667f);
        float ed_f = 256.0f;
        int16_t *eL = ly_echo[k][0], *eR = ly_echo[k][1];
        const uint32_t hm = y->hm;                   /* the heavy set: only the ring's owner sounds */
        const float res = hm == HV_RES ? y->c[SYN_LY_RES] : 0.0f;
        const float shm = hm == HV_SHIM ? (y->c[SYN_LY_SHIMMER] > 0.75f * y->c[SYN_LY_COLOUR] ? y->c[SYN_LY_SHIMMER] : 0.75f * y->c[SYN_LY_COLOUR]) : 0.0f;
        const float gra = hm == HV_GRAINS ? y->c[SYN_LY_GRAINS] : 0.0f, frz = hm == HV_FREEZE ? y->c[SYN_LY_FREEZE] : 0.0f;
        const uint32_t sh_L = y->c[SYN_LY_COLOUR] > y->c[SYN_LY_SHIMMER] ? SYN_LY_COLOUR : SYN_LY_SHIMMER;
        const float shm_fb = ly_mn(0.92f, (0.3f + 0.55f * shm + (shm > 0.0f ? LCH(sh_L, LC_FEED) : 0.0f)) *
                                              (shm > 0.0f ? 0.55f + 0.45f * LPU(sh_L) : 1.0f));   /* (long at the top,
                                                      * never running away; §1.3c: HEAT more, AGE blooming) */
        const float sh_t = shm > 0.0f ? LCH(sh_L, LC_TONE) : 0.5f;   /* (IMPURITY: the interval) */
        const float sh_ct = shm > 0.0f ? LCH(sh_L, LC_TIME) : 0.0f;
        const uint32_t sh_cg = sh_ct > 0.5f ? (uint32_t)(sh_ct + 0.5f) : 2u;   /* (COLOUR's grid, 1/16s) */
        float rfb[4] = {0.0f, 0.0f, 0.0f, 0.0f}, rin[4] = {0.0f, 0.0f, 0.0f, 0.0f}, rnz[4] = {0.0f, 0.0f, 0.0f, 0.0f}, rwet = 0.0f, rbow = 0.0f, rda = 0.55f, rdd = 0.818f;
        float sh_step = ((sh_t < 0.25f ? 0.5f : sh_t < 0.45f ? 1.5f : sh_t > 0.8f ? 4.0f : sh_t > 0.55f ? 2.0f
                                                                                           : LY_SHR[ly_mode[k][SYN_LM_SHIMMER]]) -
                         1.0f) * (1.0f / 1024.0f);
        const float rng_ = y->c[SYN_LY_RING], phs = y->c[SYN_LY_PHASER], fld = y->c[SYN_LY_FOLD];
        const float *cm = LY_CHM[ly_mode[k][SYN_LM_CHORUS]];
        const float six = (float)G->six;
        const float bar = lbar;
        float fld_g = 1.0f + 5.0f * fld, fld_o = 0.0f;
        int16_t *const pq = ly_pat[psl ? psl - 1u : 0u];   /* (none: not read, pbuf 0) */
        uint32_t rm_inc = 0;
        float rm_oct = 1.0f, rm_det = 1.0f, rm_pk = 1.0f, rm_dp = 1.0f;
        int16_t *const rg = ly_ring[k];
        if (hm == HV_RES) {                          /* each comb's period from a chord note (an octave up while its
                                                      * period would not fit 1024), the glide a block at a time */
            float goal[4];
            uint32_t nr = 0, seen = 0, n, o, nn[4], nn_n = 0, rm = ly_mode[k][SYN_LM_RES], r0 = G->chn ? G->ch[0] : 48u;
            static const int8_t RN[8][4] = {{0}, {0, -1, -1, -1}, {0, 7, -1, -1}, {0}, {0}, {0}, {0}, {0, 2, 3, 5}};
            if (rm == 0u || rm == 4u || rm == 5u) {  /* CHORD, HIGH: the chord's notes (HIGH: two octaves up) */
                for (i = 0; i < G->chn && nn_n < 4u; i++)
                    nn[nn_n++] = G->ch[i] + (rm == 5u ? 24u : 0u);
            } else if (rm == 3u) {                   /* LOW: the root as low as a comb reaches (44 .. 88 Hz) */
                nn[nn_n++] = r0 % 12u;
            } else if (rm == 6u) {                   /* KEY DRONE: the key's tonic and fifth, whatever the chord */
                nn[nn_n++] = 48u + G->key;
                nn[nn_n++] = 55u + G->key;
            } else {                                 /* ROOT, ROOT + 5TH, CLUSTER */
                for (i = 0; i < 4u && RN[rm][i] >= 0 && (i == 0u || RN[rm][i] > 0); i++)
                    nn[nn_n++] = r0 + (uint32_t)RN[rm][i];
            }
            for (i = 0; i < nn_n && nr < 4u; i++) {
                float pr;
                n = nn[i];
                if (seen >> (n % 12u) & 1u)
                    continue;
                seen |= 1u << (n % 12u);
                pr = LY_PC[n % 12u];
                for (o = n / 12u; o > 1u; o--)
                    pr *= 0.5f;
                while (pr > 1000.0f)
                    pr *= 0.5f;
                while (pr < 24.0f)
                    pr *= 2.0f;
                goal[nr++] = pr;
            }
            for (i = 0; i < 4u; i++) {
                if (i < nr) {
                    if (y->rg[i] < 0.01f)
                        y->rp[i] = goal[i];
                    y->rp[i] += 0.15f * (goal[i] * (1.0f + 0.01f * LWV(SYN_LY_RES) * (float)(i + 1u)) - y->rp[i]);
                }
                y->rg[i] += ((i < nr ? 1.0f : 0.0f) - y->rg[i]) * 0.1f;
            }
            {                                        /* a choice's level (LOW, HIGH, KEY DRONE ring notes the chord
                                                      * barely has: lifted to the others'), HIGH damped less */
                static const float RW[8] = {1.0f, 1.6f, 1.15f, 1.7f, 1.0f, 4.6f, 1.6f, 1.0f};
                static const float RB[8] = {1.0f, 1.6f, 1.15f, 1.0f, 1.0f, 1.15f, 1.0f, 0.85f};   /* the bow's (measured alike) */
                static const float RQ[5] = {1.0f, 1.0f, 0.707f, 0.577f, 0.5f};   /* 1 / sqrt(combs) */
                rwet = res * LY_RWET * RW[rm & 7u];     /* (res: 1 while on; 0 .. 1 only fading in and out) */
                rbow = LY_RNZ * RQ[nr] / RW[rm & 7u] * RB[rm & 7u];   /* the bow alike whatever the choice's level */
                rda = rm == 5u ? 0.85f : 0.55f;
                rdd = rm == 5u ? 0.176f : 0.818f;     /* the damping's own delay, (1 - rda) / rda */
                {                                     /* §1.3c: IMPURITY the ring bright or dark; AGE the bow pulsing */
                    const float rt_ = LCH(SYN_LY_RES, LC_TONE);
                    if (rt_ != 0.5f) {
                        rda = 0.3f + 0.6f * rt_;
                        rdd = (1.0f - rda) / rda;
                    }
                    rbow *= LPU(SYN_LY_RES);
                }
            }
            {                                        /* every comb rings as long (T60 0.6 .. 6 s by RING LENGTH, a low
                                                      * note no longer than a high one), its input scaled so its peak is the same */
                const float t60 = (0.6f + 5.4f * y->c[SYN_LY_RESLEN] * y->c[SYN_LY_RESLEN]) * 44100.0f *
                                  (1.0f + 3.0f * LCH(SYN_LY_RES, LC_FEED));   /* 0.6 .. 6 s (HEAT: longer) */
                for (i = 0; i < 4u; i++) {
                    float x = 6.9078f * y->rp[i] / t60;
                    rfb[i] = 1.0f - x * (1.0f - x * (0.5f - x * (1.0f / 6.0f)));   /* 10^(-3 period / T60) */
                    rin[i] = 0.06f + 0.5f * (1.0f - rfb[i]);
                    {                                /* the bow: noise at the sound's level, each comb's share
                                                      * sqrt(1 - fb^2) so all ring alike (Newton, 6 steps) */
                        float v = 1.0f - rfb[i] * rfb[i], s = 0.2f;
                        uint32_t j;
                        for (j = 0; j < 6u; j++)
                            s = 0.5f * (s + v / s);
                        rnz[i] = rbow * s;
                    }
                }
            }
        }
        if (rng_ > 0.0f) {                           /* the carrier: a chord note, around C5 (picked again at random on
                                                      * the steps, below) */
            const float rt_ = LCH(SYN_LY_RING, LC_TONE);   /* (§1.3c: the carrier's octave, its detune) */
            rm_oct = rt_ < 0.35f ? 0.5f : rt_ > 0.65f ? 2.0f : 1.0f;
            rm_det = 1.0f + 0.03f * LWV(SYN_LY_RING);
            rm_pk = LCH(SYN_LY_RING, LC_RATE);
            rm_dp = ly_mn(1.0f / 1.2f, LCH(SYN_LY_RING, LC_DEPTH) * 0.8f + 0.2f);
            if (y->rm_f <= 0.0f)
                y->rm_f = 44100.0f / LY_PC[(G->chn ? G->ch[0] : 60u) % 12u] * 32.0f;
            rm_inc = LY_INC(y->rm_f * rm_oct * rm_det);
        }
        if (fld > 0.0f) {                            /* WAVEFOLDER: its drive and bias on a Lorenz path (chaotic) */
            float *L = y->lz, x0 = L[0], y0 = L[1], z0 = L[2], dt = (0.0025f + 0.004f * fld) * LCH(SYN_LY_FOLD, LC_RATE), u;
            const float fk = LCH(SYN_LY_FOLD, LC_DEPTH) * LPU(SYN_LY_FOLD) * (1.0f + 2.0f * LCH(SYN_LY_FOLD, LC_FEED)) *
                             (1.0f + 0.4f * LWV(SYN_LY_FOLD));   /* (§1.3c: the drive; the bias by the tone) */
            dt = dt > 0.02f ? 0.02f : dt;
            L[0] = x0 + dt * 10.0f * (y0 - x0);
            L[1] = y0 + dt * (x0 * (28.0f - z0) - y0);
            L[2] = z0 + dt * (x0 * y0 - 2.6667f * z0);
            u = L[0] * (1.0f / 18.0f);
            u = u > 1.0f ? 1.0f : u < -1.0f ? -1.0f : u;
            fld_g = 1.0f + fld * (5.0f + 3.0f * u) * fk;
            u = L[1] * (1.0f / 25.0f);
            fld_o = 0.12f * fld * (u > 1.0f ? 1.0f : u < -1.0f ? -1.0f : u) * (0.3f + 1.4f * LCH(SYN_LY_FOLD, LC_TONE));
        }
        if (frm > 0.0f) {                            /* FORMANT: oo .. ah by the amount, drifting a little */
            float m, w;
            uint32_t vi;
            y->fm_ph += LY_INC(0.21f * LCH(SYN_LY_FORMANT, LC_RATE)) * CTL;   /* (§1.3c: the drift's speed, the vowel
                                                      * darker or brighter, the drift deeper, jumping) */
            m = 2.0f * frm + 0.18f * LCH(SYN_LY_FORMANT, LC_DEPTH) * ly_sin(y->fm_ph) +
                (LCH(SYN_LY_FORMANT, LC_TONE) - 0.5f) * 1.2f + 0.5f * LWV(SYN_LY_FORMANT);
            m = m < 0.0f ? 0.0f : m > 1.999f ? 1.999f : m;
            vi = (uint32_t)m;
            w = m - (float)vi;
            fq1 = ly_svf_f(2.0f * (LY_VOW[vi][0] + (LY_VOW[vi + 1u][0] - LY_VOW[vi][0]) * w));   /* (half the rate) */
            fq2 = ly_svf_f(2.0f * (LY_VOW[vi][1] + (LY_VOW[vi + 1u][1] - LY_VOW[vi][1]) * w));
            BN2_LAP(BN_L0 + SYN_LY_FORMANT);
        }
        if (wrp > 0.0f) {                            /* ECHO WARP: the time's random walk, a new aim every 1/4 .. 1 s */
            if (--y->wv_left <= 0) {
                y->wv_t = ly_rand(y);
                y->wv_left = (int32_t)((0.25f + 0.75f * ly_r01(y)) * 44100.0f / (float)CTL /
                                       (1.0f + 3.0f * LCH(SYN_LY_WARP, LC_FEED)));   /* (HEAT: the walk faster) */
            }
            y->wv += (y->wv_t - y->wv) * (0.004f + 0.02f * wrp);
        }
        if (glt > 0.0f) {                            /* GLITCH's character (§1.3c): its grid, its kinds' lean, chance */
            const float gt = LCH(SYN_LY_GLITCH, LC_TIME), gk = LCH(SYN_LY_GLITCH, LC_TONE);
            y->gl_grid = (uint8_t)(gt > 0.5f ? (uint32_t)(gt + 0.5f) : 0u);
            y->gl_kind = (uint8_t)(gk < 0.4f ? 1u : gk > 0.6f ? 2u : 0u);
            y->gl_ch = 1.0f + 3.0f * LCH(SYN_LY_GLITCH, LC_FEED);
        }
        if (tsp > 0.0f) {                            /* TAPE STOP's: its grid, the brake's length, chance */
            const float tt = LCH(SYN_LY_TAPESTOP, LC_TIME);
            y->ts_grid = (uint8_t)(tt > 0.5f ? (uint32_t)(tt + 0.5f) : 0u);
            y->ts_len = 1.0f + 4.0f * (1.0f - LCH(SYN_LY_TAPESTOP, LC_TONE));
            y->ts_ch = 1.0f + 3.0f * LCH(SYN_LY_TAPESTOP, LC_FEED);
            y->ts_still = 1.0f + 6.0f * LCH(SYN_LY_TAPESTOP, LC_FEED);   /* (HEAT: held still longer) */
        }
        if (pat > 0.0f) {                            /* the patterns' lengths: ECHO TAPS (never past the buffer),
                                                      * REVERSE's part (a 1/8, a 1/16 when slow) */
            float mxd = 2.0f * (float)(LY_PN - 128u), sc;
            tap[0] = LY_TAPS[pv][0] * six;
            tap[1] = LY_TAPS[pv][1] * six;
            tap[2] = LY_TAPS[pv][2] * six;
            sc = tap[2] > mxd ? mxd / tap[2] : 1.0f;
            tap[0] *= sc;
            tap[1] *= sc;
            tap[2] *= sc;
            pf_rs = 1.0f / 30.0f;
        }
        rvL = (float)rv_seg * six;
        if (ech > 0.0f) {                            /* the delay: its rhythm; the lines store every D-th sample */
            uint32_t want = chD[0] > 0.0f ? (uint32_t)((float)G->six * chD[0])          /* (AGE's time: §1.3c) */
                            : chD[0] < 0.0f ? (uint32_t)(-chD[0] * 44.1f)
                                            : G->six * LY_DL3[ly_mode[k][SYN_LM_DELAY]] / 3u, D = 2;
            while (want / D > LY_EN - 64u && D < 8u)
                D <<= 1;
            while (want / D > LY_EN - 64u)
                want >>= 1;
            if (D != y->eD) {                        /* a new storing rate: the lines clean */
                y->eD = (uint8_t)D;
                y->ecnt = 0;
                y->eacc[0] = y->eacc[1] = 0.0f;
                memset(y->eo, 0, sizeof y->eo);
                memset(ly_echo[k], 0, sizeof ly_echo[k]);
            }
            ed_f = (float)want / (float)D;
            if (wrp > 0.0f) {
                ed_f *= 1.0f + 0.3f * wrp * y->wv;
                ed_f = ed_f > (float)(LY_EN - 64u) ? (float)(LY_EN - 64u) : ed_f < 8.0f ? 8.0f : ed_f;
            }
            {                                        /* HEAT's wobble: the time bending, glided (~30 ms) */
                lsh_t *q = &lsh[k];
                q->edm += (0.06f * chD[4] * w3[(uint32_t)chD[5] % 3u] - q->edm) * 0.05f;
                if (q->edm != 0.0f) {
                    ed_f *= 1.0f + q->edm;
                    ed_f = ed_f > (float)(LY_EN - 64u) ? (float)(LY_EN - 64u) : ed_f < 8.0f ? 8.0f : ed_f;
                }
            }
        }
        if (crush > 0.0f) {                          /* bits 15 .. 4: levels = 2^(bits - 1), a hair interpolated */
            float b = 15.0f - 11.0f * crush + chB[4] * 4.0f * w3[(uint32_t)chB[5] % 3u];   /* (HEAT: jumping) */
            b = b < 2.0f ? 2.0f : b > 15.0f ? 15.0f : b;
            uint32_t bi = (uint32_t)b;
            cr_L = (float)(1u << (bi - 1u)) * (1.0f + (b - (float)bi));
        }
        if (muf > 0.0f) {                            /* 22 kHz down to 440 Hz, two poles; it blends in over the first 8 % */
            float x = 0.1425f * 22.0f * ly_exp(-3.9f * muf) * LTN(SYN_LY_LOWPASS, 2.5f) *
                      ly_exp2c(1.8f * LWV(SYN_LY_LOWPASS) - 6.0f * LCH(SYN_LY_LOWPASS, LC_FEED)) *
                      ly_exp2c(-3.0f * (1.0f - LPU(SYN_LY_LOWPASS)));   /* (§1.3c: AGE the cutoff pulsing ~2 octaves,
                                                      * HEAT lower and wobbling) */
            x = x > 3.0f ? 3.0f : x;
            mf_a = x / (1.0f + x);
            mf_mix = muf > 0.125f ? 1.0f : muf * 8.0f;
        }
        if (bar >= 0.0f) {                           /* playing: the patterns' clock from the bar, this block's start */
            float q = bar + (float)at / six;
            q -= 16.0f * (float)(int32_t)(q * (1.0f / 16.0f));
            y->sp = q < 0.0f ? 0.0f : q;
        }
        if (hm == HV_FREEZE && y->fz_on) {          /* §1.3c: AGE takes it again on the gem's grid (each 2 x its time),
                                                      * HEAT at random on the 1/8s */
            const float ft = LCH(SYN_LY_FREEZE, LC_TIME), fh = LCH(SYN_LY_FREEZE, LC_FEED);
            const int32_t fs = ft > 0.0f ? (int32_t)(qh->pos / (2.0f * ft)) : (int32_t)(qh->pos * 0.5f);
            if (fs != qh->fz_st && (ft > 0.0f || fh > 0.0f) && (ft > 0.0f || ly_r01(y) < 0.6f * fh)) {
                y->fz_on = 0;
                y->fz_rec = 0;
                y->fz_env = 0.0f;
            }
            qh->fz_st = fs;
        }
        if (hm == HV_FREEZE && y->fz_on && y->fz_gen != G->chgen) {   /* FREEZE: a new chord, taken again */
            y->fz_on = 0;
            y->fz_rec = 0;
            y->fz_env = 0.0f;
        }
        y->fz_gen = G->chgen;
        /* WOW's and CHORUS's wander, a block at a time (2026-11-24, the CPU): each one's delay at the block's samples
         * 0, 16 and 32, a parabola through them stepped across it (ly_par), the phases a block on (as CTL steps). The
         * waves are parabolas themselves: within ~1e-4 of a sample of each sample's own; the rest as before */
        float wd = 0.0f, wd_v = 0.0f, wd_a = 0.0f, cda = 0.0f, cda_v = 0.0f, cda_a = 0.0f, cdb = 0.0f, cdb_v = 0.0f;
        float cdb_a = 0.0f, crs = 0.0f, crs_v = 0.0f, crs_a = 0.0f, c_dry = 0.0f, c_wet = 0.0f;
        if (wow > 0.0f) {
            const uint32_t a1 = LY_INC(0.55f * wow_r), a2 = LY_INC(0.93f * wow_r), b1 = LY_INC(6.1f * wow_r),
                           b2 = LY_INC(9.7f * wow_r);
            float d[3];
            for (i = 0; i < 3u; i++) {
                const uint32_t n = 1u + 16u * i;
                d[i] = 150.0f + wow_d * (0.7f * ly_sin(y->pw1 + n * a1) + 0.3f * ly_sin(y->pw2 + n * a2)) +
                       flt_d * (0.6f * ly_sin(y->pf1 + n * b1) + 0.4f * ly_sin(y->pf2 + n * b2));
            }
            ly_par(d, &wd, &wd_v, &wd_a);
            y->pw1 += CTL * a1;
            y->pw2 += CTL * a2;
            y->pf1 += CTL * b1;
            y->pf2 += CTL * b2;
        }
        if (cho > 0.0f) {
            const float cr_ = chC[6] * (1.0f + 0.4f * chC[4] * w3[(uint32_t)chC[5] % 3u]);   /* (AGE's speed, HEAT's
                                                      * wandering) */
            const uint32_t a1 = LY_INC(cm[0] * cr_), a2 = LY_INC(cm[1] * cr_);
            float da[3], db[3], s[3], dn;
            for (i = 0; i < 3u; i++) {
                const uint32_t n = 1u + 16u * i;
                s[i] = ly_sin(y->pc1 + n * a1);
                da[i] = cm[2] + ch_dep * s[i];
                db[i] = cm[2] + ch_dep * ly_sin(y->pc2 + n * a2);
                s[i] *= 0.5f * cm[5] * cho;          /* (the rotary's horn) */
            }
            ly_par(da, &cda, &cda_v, &cda_a);
            ly_par(db, &cdb, &cdb_v, &cdb_a);
            ly_par(s, &crs, &crs_v, &crs_a);
            y->pc1 += CTL * a1;
            y->pc2 += CTL * a2;
            c_dry = 1.0f - cho * (1.0f - cm[4]);
            c_wet = cm[4] > 0.5f ? cho : 1.0f;
            dn = 1.0f / (c_dry + 0.5f * c_wet);      /* (the level kept: as the division was) */
            c_dry *= dn;
            c_wet *= dn * (1.0f / 8192.0f);
        }
        /* the loop a pass at a time over the block (2026-11-24, the CPU: lay_block is 24 KB of code run from the
         * flash; walking every on layer's part each sample fetched it again each sample): the head; the chain
         * (OCTAVER .. CRACKLE); the ring, the pattern buffer and what reads it, GRAINS' cloud; the stereo end. Each
         * layer's sums as before, in the same order; between the passes: the sound, the clock's step, K1's amount,
         * the clock, the cloud. (Two passes' random draws interleave differently: the same kind of noise) */
        float *restrict const xs = ly_ps[lc].x, *restrict const pjs = ly_ps[lc].pj, *restrict const sps = ly_ps[lc].sp;
        float *restrict const gls = ly_ps[lc].gl, *restrict const grs = ly_ps[lc].gr;
        float agc_pin = 0.0f;
        float *restrict const ses = ly_ps[lc].se, *restrict const ls = ly_ps[lc].l, *restrict const rs = ly_ps[lc].r;
        int8_t *restrict const sts = ly_ps[lc].st;
        uint8_t *restrict const nss = ly_ps[lc].ns;          /* (restrict: none is the part's state, so each layer's
                                                              * loop may keep that in registers) */
        BN2_LAP(BN_LY_SETUP);
        ly_head(&ly_ps[lc], in, y, pf_step, inv_six, pat);   /* the head (ly_head) */
        BN2_LAP(BN_LY_HEAD);
        /* the chain, a layer at a time over the block (2026-11-24, the CPU: in one loop over the samples the
         * layers' tests and settings were reloaded each sample, ~10 % of a core a part with one layer on): the
         * same sums in the same order a sample; what one layer leaves another the same sample goes in ses */
        if (osub > 0.0f || oup > 0.0f) {             /* the octaver */
            ly_c_oct(y, xs, osub, oup);
            BN2_LAP(BN_L0 + SYN_LY_SUBOCT);
        }
        lsh_t *const qi = &lsh[k];                   /* IMPURITY's side (DIAMOND, CALCITE) and band (AMETHYST), §1.5:
                                                      * the dirt the chain (the grit .. CRACKLE) adds, as it left .. */
        const int i_sb = qi->sbv != 0.0f, i_bm = qi->bm > 0.0f;
        float idr[CTL];
        if (i_sb || i_bm)
            for (j = 0; j < CTL; j++)
                idr[j] = xs[j];
        if (agc) {                                   /* the grit's level in (power) */
            agc_pin = 0.0f;
            for (j = 0; j < CTL; j++)
                agc_pin += xs[j] * xs[j];
            BN2_LAP(BN_LY_AGC);
        }
        if (sat > 0.0f) {                            /* tape: the head bump, compression, the highs rounded */
            ly_c_sat(y, xs, sat, sat_a, sat_g, sat_n);
            BN2_LAP(BN_L0 + SYN_LY_SAT);
        }
        if (drv > 0.0f) {                            /* drive: tanh into a little bias for the even harmonics */
            if (drv_split)
                YH_FAR(ly_c_drvs)(y, xs, 3.0f * ly_exp2c(2.0f * drv) * ly_exp2c(2.0f * drv) * ly_exp2c(2.0f * drv), 0.4f);
            else
                ly_c_drv(y, xs, drv_b, drv_g, drv_n, drv_off, dv_ta, dv_hb);
            BN2_LAP(BN_L0 + SYN_LY_DRIVE);
        }
        if (amp > 0.0f) {                            /* AMP: a valve's uneven drive, the speaker's band */
            ly_c_amp(y, xs, amp_a, amp_b, amp_g, amp_mix, amp_n, amp_off);
            BN2_LAP(BN_L0 + SYN_LY_AMP);
        }
        if (fld > 0.0f) {                            /* wavefolder: a triangle fold of the boosted wave */
            for (j = 0; j < CTL; j++) {
                float x = xs[j];
                float u = x * fld_g * 0.25f + 0.25f + fld_o, f;
                u -= (float)(int32_t)u - (u < 0.0f && u != (float)(int32_t)u ? 1.0f : 0.0f);
                f = 4.0f * (u < 0.5f ? 0.5f - u : u - 0.5f) - 1.0f;
                x += fld * (0.55f * f - x);
                xs[j] = x;
            }
            BN2_LAP(BN_L0 + SYN_LY_FOLD);
        }
        if (rng_ > 0.0f) {                           /* ring mod: times the carrier, a new chord note on a step now
                                                      * and then (high, or a fifth over) */
            ly_c_ring(y, xs, nss, rm_inc, rng_, rm_oct * rm_det, rm_pk, rm_dp);
            BN2_LAP(BN_L0 + SYN_LY_RING);
        }
        if (spt > 0.0f) {                            /* SPUTTER FUZZ: hard, a little biased (the gate below) */
            ly_c_fuzz(y, xs, ses, spt, spt_g, spt_mix, spt_n, spt_b);
            BN2_LAP(BN_L0 + SYN_LY_SPUTTER);
        }
        if (crush > 0.0f) {                          /* bits; AGE's sample held, IMPURITY's smoothing (§1.3c) */
            lsh_t *qs = &lsh[k];
            const int32_t hn = chB[8] > 0.0f ? 1 + (int32_t)(15.0f * chB[8] * crush) : 1;
            const float tcf = chB[1] < 0.5f ? 0.06f + 1.88f * chB[1] : 1.0f;
            const float cr_r = 1.0f / cr_L;          /* (2026-11-27, the CPU: a multiply, not a divide a sample) */
            for (j = 0; j < CTL; j++) {
                float x = xs[j];
                float q = x * cr_L;
                q = q < 0.0f ? -(float)(int32_t)(-q + 0.5f) : (float)(int32_t)(q + 0.5f);
                x = q * cr_r;
                if (hn > 1) {
                    if (qs->crn <= 0) {
                        qs->crh = x;
                        qs->crn = hn;
                    }
                    qs->crn--;
                    x = qs->crh;
                }
                if (tcf < 1.0f) {
                    qs->crlp += tcf * (x - qs->crlp);
                    x = qs->crlp;
                }
                xs[j] = x;
            }
            BN2_LAP(BN_L0 + SYN_LY_CRUSH);
        }
        if (dsm > 0.0f) {                            /* DOWNSAMPLE: the sample held */
            for (j = 0; j < CTL; j++) {
                float x = xs[j];
                y->ds_n += 1.0f;
                if (y->ds_n >= ds_hold) {
                    y->ds_n -= ds_hold;
                    y->ds_held = x;
                }
                x = y->ds_held;
                xs[j] = x;
            }
            BN2_LAP(BN_L0 + SYN_LY_DOWNS);
        }
        if (bnd > 0.0f) {                            /* AM RADIO, OLD PHONE: the band, the clip */
            ly_c_band(y, xs, b_g, b_hp, b_lp, b_mix, b_n, bnd, bp_);
            BN2_LAP(BN_L0 + SYN_LY_RADIO);
        }
        if (frm > 0.0f) {                            /* FORMANT: two resonances (Q 8), the dry kept under */
            ly_c_frm(y, xs, fq1, fq2, fmix);
            BN2_LAP(BN_L0 + SYN_LY_FORMANT);  /* (its own lap: billed to the level match before) */
        }
        if (agc) {                                   /* the grit's level out, matched to what came in (at the block) */
            ly_c_agc(y, xs, agc_pin);
            BN2_LAP(BN_LY_AGCO);
        } else {
            y->agc_g = 1.0f;
        }
        if (bnd > 0.0f) {                            /* .. its hum and static */
            ly_c_hum(y, xs, bnd, bp_);
            BN2_LAP(BN_L0 + SYN_LY_RADIO);
        }
        if (spt > 0.0f) {                            /* .. SPUTTER's starving: a note cut as it fades, and dropouts */
            ly_c_starve(y, xs, ses, spt);
            BN2_LAP(BN_L0 + SYN_LY_SPUTTER);
        }
        if (wow > 0.0f) {                            /* wow and flutter: a delay line read where it wanders */
            ly_c_wow(y, xs, wd, wd_a, wd_v);
            BN2_LAP(BN_L0 + SYN_LY_WOBBLE);
        }
        if (wear > 0.0f) {                           /* the top fading, hiss, a dropout now and then */
            for (j = 0; j < CTL; j++) {
                float x = xs[j];
                float n = ly_rand(y);
                y->wear_lp += wear_a * (x - y->wear_lp);
                x = y->wear_lp + 0.02f * wear * (n - y->wear_n);
                y->wear_n = n;
                x *= y->wear_g;
                xs[j] = x;
            }
            BN2_LAP(BN_L0 + SYN_LY_WEAR);
        }
        if (muf > 0.0f) {
            for (j = 0; j < CTL; j++) {
                float x = xs[j];
                float w;
                y->mf1 += mf_a * (x - y->mf1);
                y->mf2 += mf_a * (y->mf1 - y->mf2);
                w = y->mf2;
                x += mf_mix * (w - x);
                xs[j] = x;
            }
            BN2_LAP(BN_L0 + SYN_LY_LOWPASS);
        }
        if (dust > 0.0f) {                           /* crackle and hiss, as loud as the playing is */
            ly_c_dust(y, xs, dust, dust_p, dust_s, dust_c < -0.9f ? -0.9f : dust_c);
            BN2_LAP(BN_L0 + SYN_LY_CRACKLE);
        }
        if (i_bm) {                                  /* .. AMETHYST's: the dirt through a narrow resonance at the chord's
                                                      * root (its octave nearest the part's notes), the rest clean */
            const uint32_t r = G->chn ? G->ch[0] % 12u : G->key % 12u;
            const float n0 = qi->n_on ? 0.5f * (qi->nlo + qi->nhi) : 60.0f;
            int32_t n = (int32_t)r + 12 * (int32_t)((n0 - (float)r) * (1.0f / 12.0f) + 0.5f);
            n = n < 36 ? 36 + (int32_t)r : n > 96 ? 84 + (int32_t)r : n;
            {
                const float hz = 44100.0f / LY_PC[r] * (float)(1u << ((uint32_t)n / 12u - 1u));
                const float f = ly_svf_f(hz > 6000.0f ? 6000.0f : hz), qd = 0.12f, m = qi->bm, bg = 3.0f * qd,
                            lk = 0.7f;           /* (2026-12-08: the band's gain 3, was 1.5; 30 % of the dirt left whole) */
                float lp = qi->bz1, bp = qi->bz2;
                for (j = 0; j < CTL; j++) {
                    const float dl = xs[j] - idr[j];
                    lp += f * bp;
                    bp += f * (dl - lp - qd * bp);
                    xs[j] = idr[j] + (1.0f - lk * m) * dl + m * bg * bp;
                }
                qi->bz1 = lp;
                qi->bz2 = bp;
            }
        }
        if (i_sb)                                    /* .. DIAMOND's, CALCITE's: kept for the end */
            for (j = 0; j < CTL; j++)
                idr[j] = xs[j] - idr[j];
        /* the ring's pass: the heavy layer (its ring and, for GRAINS, the cloud that reads it), a function each */
        if (hm == HV_RES)
            ly_res(y, xs, rg, rin, rnz, rfb, rda, rdd, rwet, gls, grs);
        else if (hm == HV_SHIM)
            ly_shim(y, xs, rg, sts, nss, col, sh_step * (1.0f + 0.02f * LWV(sh_L)), shm, shm_fb, sh_cg);
        else if (hm == HV_GRAINS)
            ly_grains(y, xs, rg, gra, gls, grs, LCH(SYN_LY_GRAINS, LC_RATE) *
                      (1.0f + 1.5f * (LWV(SYN_LY_GRAINS) > 0.0f ? LWV(SYN_LY_GRAINS) : 0.0f)),
                      LTN(SYN_LY_GRAINS, 2.0f), LCH(SYN_LY_GRAINS, LC_WIDTH));
        else if (hm == HV_FREEZE)
            ly_freeze(y, xs, rg, frz, ly_mn(1.4f, LCH(SYN_LY_FREEZE, LC_DEPTH)));
#if CHRYS_BENCH >= 2
        if (hm != HV_NONE)                           /* (the bench: the heavy layer's pass; SHIMMER's ring also
                                                      * COLOUR's) */
            BN2_LAP(BN_L0 + (hm == HV_RES ? SYN_LY_RES : hm == HV_SHIM ? SYN_LY_SHIMMER : hm == HV_GRAINS
                                                                        ? SYN_LY_GRAINS : SYN_LY_FREEZE));
#endif
        /* then the pattern buffer and what reads it (K1's pattern, GLITCH, TAPE STOP); none of them on: nothing here.
         * Each the same sums a sample as before */
        if (pbuf || (pat > 0.0f && pm) || glt > 0.0f || tsp > 0.0f) {
            YH_FAR(ly_patp)(y, xs, pjs, sts, nss, pq, pbuf, pat, pv, tap, rL, rvL, rv_seg, six, pf_rs, glt, tsp, pm);
            BN2_LAP(BN_L0 + (pat > 0.0f && pm ? SYN_LY_PATTERN : glt > 0.0f ? SYN_LY_GLITCH : SYN_LY_TAPESTOP));
        }
        if (!(phs > 0.0f) && !(cho > 0.0f) && !(swy > 0.0f) && !(pat > 0.0f && pm == 3u) && hm != HV_GRAINS &&
            !(ech > 0.0f)) {                         /* no stereo layer: the sound out, both sides (2026-11-24) */
            for (j = 0; j < CTL; j++)
                ol[j] = orr[j] = (int32_t)(xs[j] * LY_REF);
            BN2_LAP(BN_LY_THRU);
        } else {
            /* the stereo end, a layer at a time over the block (2026-11-24, the CPU): left and right between them in
             * ls / rs; each the same sums a sample as before */
            if (phs > 0.0f) {
                const float pht = LCH(SYN_LY_PHASER, LC_TIME);   /* (§1.3c: AGE a sweep each 2 grid steps) */
                ly_phaser(y, xs, phs,
                          LY_INC(pht > 0.0f ? 44100.0f / (six * pht * 2.0f) : pht < 0.0f ? 500.0f / -pht
                                                                                          : 0.4f),
                          ly_mn(0.95f, 0.72f + 0.8f * LCH(SYN_LY_PHASER, LC_FEED)),
                          1000.0f * LTN(SYN_LY_PHASER, 3.0f) * ly_exp2c(LWV(SYN_LY_PHASER)),
                          1.0f + 2.5f * LCH(SYN_LY_PHASER, LC_FEED));
                BN2_LAP(BN_L0 + SYN_LY_PHASER);
            }
            if (cho > 0.0f) {
                ly_chorus(y, xs, ls, rs, cda, cda_v, cda_a, cdb, cdb_v, cdb_a, crs, crs_v, crs_a, c_dry, c_wet, cm[5] > 0.0f);
                BN2_LAP(BN_L0 + SYN_LY_CHORUS);
                if (chC[2] < 0.999f) {               /* (IMPURITY's width: wide .. narrow) */
                    const float wa = 0.5f + 0.5f * chC[2], wb = 0.5f - 0.5f * chC[2];
                    for (j = 0; j < CTL; j++) {
                        const float l = ls[j], r = rs[j];
                        ls[j] = wa * l + wb * r;
                        rs[j] = wa * r + wb * l;
                    }
                }
            } else {
                for (j = 0; j < CTL; j++)
                    ls[j] = rs[j] = xs[j];
            }
            BN2_LAP(BN_LY_WIDTH);
            if (swy > 0.0f) {
                const float pt = LCH(SYN_LY_PAN, LC_TIME);   /* (§1.3c: AGE on the gem's grid, IMPURITY how far,
                                                      * HEAT the speed wobbling) */
                const float phz = (pt > 0.0f ? 44100.0f / (six * pt) : pt < 0.0f ? 1000.0f / -pt : 3.2f) *
                                  (1.0f + 0.5f * LWV(SYN_LY_PAN));
                const float pd = 0.65f * swy * ly_mn(1.0f / (0.65f * swy + 0.0001f), 0.3f + 0.9f * LCH(SYN_LY_PAN, LC_WIDTH));
                const uint32_t pinc = LY_INC(phz);
                for (j = 0; j < CTL; j++) {
                    float l = ls[j], r = rs[j];
                    if (swy > 0.0f) {                        /* tremolo, the sides opposite */
                        float s;
                        y->ps += pinc;
                        s = 0.5f * ly_sin(y->ps);
                        l *= (1.0f - pd * (0.5f + s)) * (1.0f + 0.2f * swy);
                        r *= (1.0f - pd * (0.5f - s)) * (1.0f + 0.2f * swy);
                    }
                    ls[j] = l;
                    rs[j] = r;
                }
                BN2_LAP(BN_L0 + SYN_LY_PAN);
            }
            if (pat > 0.0f && pm == 3u) {
                for (j = 0; j < CTL; j++) {
                    float l = ls[j], r = rs[j];
                    const float pj = pjs[j];
                    const float sp = sps[j];
                    if (pat > 0.0f && pm == 3u) {            /* PULSE: a pump on each beat, the sides by 1/8 */
                        float u, g, gl, gr, h8 = sp - 8.0f * (float)(int32_t)(sp * 0.125f);
                        int32_t side;
                        if (LY_PUP[pv] > 0.0f) {             /* each period (LY_PUP), the sides by LY_PUS */
                            const float P = LY_PUP[pv], iP = LY_PUI[pv];
                            u = (sp - P * (float)(int32_t)(sp * iP)) * (1.6667f * iP);
                            side = (int32_t)(sp * LY_PUS[pv]);
                        } else {                             /* 3-3-2, the sides each pump */
                            side = h8 < 3.0f ? 0 : h8 < 6.0f ? 1 : 2;
                            u = (h8 - 3.0f * (float)side) * (1.0f / 1.8f);
                        }
                        u = u > 1.0f ? 1.0f : u;
                        g = 0.15f + 0.85f * u * u * (3.0f - 2.0f * u);
                        y->pmp += (g - y->pmp) * (g < y->pmp ? 0.008f : 1.0f);  /* (the duck over ~3 ms, not a sample's step) */
                        g = y->pmp;
                        y->pan_c += 0.002f * ((side & 1 ? 0.55f : -0.55f) - y->pan_c);
                        gl = 1.25f * g * (1.0f - (y->pan_c > 0.0f ? y->pan_c : 0.0f));
                        gr = 1.25f * g * (1.0f + (y->pan_c < 0.0f ? y->pan_c : 0.0f));
                        l *= 1.0f + pj * (gl - 1.0f);
                        r *= 1.0f + pj * (gr - 1.0f);
                    }
                    ls[j] = l;
                    rs[j] = r;
                }
                BN2_LAP(BN_L_PULSE);
            }
            if (hm == HV_GRAINS) {
                for (j = 0; j < CTL; j++) {
                    float l = ls[j], r = rs[j];
                    if (hm == HV_GRAINS) {                   /* the cloud (the ring's pass) */
                        l += gls[j];
                        r += grs[j];
                    }
                    ls[j] = l;
                    rs[j] = r;
                }
                BN2_LAP(BN_L_GRAINS_MIX);
            }
            if (ech > 0.0f) {
                ly_echo_p(y, ls, rs, eL, eR, ed_f, e_send, e_fb, e_wet, e_tc, e_w, e_ta, e_hb);
                BN2_LAP(BN_L0 + SYN_LY_DELAY);
            }
            for (j = 0; j < CTL; j++) {
                ol[j] = (int32_t)(ls[j] * LY_REF);
                orr[j] = (int32_t)(rs[j] * LY_REF);
            }
        }
        if (i_sb) {                                  /* IMPURITY's side: the dirt more on one side, less on the other */
            const float b = qi->sbv * LY_REF;
            for (j = 0; j < CTL; j++) {
                const int32_t d = (int32_t)(idr[j] * b);
                ol[j] += d;
                orr[j] -= d;
            }
        }
        if (spt > 0.0f) {                            /* SPUTTER's dropouts, a block at a time */
            if (y->sput_left > 0)
                y->sput_left--;
            else if (ly_r01(y) < 0.004f * spt * spt_dp)
                y->sput_left = 4 + (int32_t)(ly_r01(y) * 50.0f);
        }
        if (wear > 0.0f) {                           /* the dropouts, a block at a time */
            if (y->wear_left > 0) {
                y->wear_left--;
                y->wear_g += (0.4f - 0.3f * wear - y->wear_g) * 0.3f;
            } else {
                y->wear_g += (1.0f - y->wear_g) * 0.05f;
                if ((ly_rand(y) + 1.0f) * 0.5f < 2.0e-3f * wear * wear * wear_dp)
                    y->wear_left = 30 + (int32_t)((ly_rand(y) + 1.0f) * 40.0f);
            }
        }
    }
    y->pat_a = y->c[SYN_LY_PATTERN];
    if (y->qt >= LY_QUIET) {                         /* long silent coming in: asleep once this block is near silent */
        int32_t pk = 0;
        for (j = 0; j < CTL; j++) {
            int32_t a = ol[j] < 0 ? -ol[j] : ol[j], b = orr[j] < 0 ? -orr[j] : orr[j];
            pk = a > pk ? a : pk;
            pk = b > pk ? b : pk;
        }
        if (pk < LY_SLEEP_PK)
            y->zz = 1;
    }
    BN2_LAP(BN_LY_END);
    return 1;
}
