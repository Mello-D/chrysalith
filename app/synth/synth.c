/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's synth (synth.h): Yehnah's engines with Yehnah's own voice layer, as Yehnah plays them. One unit, built at
 * -O2 (fm1.toml o2), apart from the app: Yehnah's names (clamp, trk, P_*) stay in here.
 *
 * Copied from Yehnah (../yh/, the user's working copy ~/JIANT): core.h's types and parameters, engines.c's table and
 * every engine with its presets, voice.c (the voices, ADSR, the part's filter, LFO, glide, unison, VINTAGE, DRIFT, the
 * shared voice budget), mod.c's matrix. A preset loads as Yehnah's ui.c preset_values loads it. What Yehnah's other
 * units do is CHRYSALITH's own: a preset's part effects and arp are not Yehnah's code but feed CHRYSALITH's (the user,
 * 2026-11-23: no doubling up): DIST CHORUS DELAY PHASER AUTO PAN set the layers' floors (layers.c), REVERB the plate
 * send, the arp NOTE REPEATS (app.c, synth_part_arp).
 *
 * The space: each part sends its sound (the preset's REVERB send) to the plate, Mutable Instruments' reverb
 * (../plate/), whose stereo tail is mixed back over the dry sum. */
#include <stdint.h>
#include "bench.h"                                       /* (the CPU bench's timers: nothing unless tools/bench) */
struct track;
static uint32_t syn_part_cap(const struct track *t, uint32_t n);
#define YH_PART_CAP(t, n) syn_part_cap((t), (n))         /* (voice.c trk_nvoice: synth_voice_cap) */
#include "yh_compat.h"                                   /* (core.h) */
#include "engines.c"                                     /* dsp.c, every eng_*.c */
#include "params.c"                                      /* TP (the parameters' defaults), harp.c */
#include "chrys_res_check.h"                             /* the tables moved to the resource region: their sizes (mkres.py; after params.c: harp.c's are in it) */
#include "mod.c"
#include "voice.c"
#include "mi_reverb.h"
#include "synth.h"
#include "layers.c"

_Static_assert(SYN_PARTS == NTRK, "synth.h's parts are yh_compat.h's tracks");

/* CHRYSALITH's engines (synth.h, A to Z as Yehnah's ENGINE_ORDER shows them): Yehnah's engine numbers */
static const uint8_t SYN_ENGI[SYN_NENGINES] = {
    ENGI_ACID, ENGI_ANALOG, ENGI_DIGITAL, ENGI_DRIFT, ENGI_DRUM, ENGI_FM6, ENGI_GUITAR,
    ENGI_JUNO, ENGI_KALIMBA, ENGI_LOFI, ENGI_MINI, ENGI_MODAL, ENGI_NOISE, ENGI_OMNI, ENGI_PHASE, ENGI_PLAITS,
    ENGI_PROPHET, ENGI_STRINGS, ENGI_VOICE, ENGI_VPS, ENGI_WHEEL, ENGI_WSEQ, ENGI_ALLOY};
#define SYN_E(engine) (ENGINES[SYN_ENGI[(engine) % SYN_NENGINES]])

static volatile uint8_t syn_send[NTRK];                     /* each part's reverb send, 0..127 (its preset's + the track's) */
static int16_t syn_send_pre[NTRK];                          /* .. its preset's */
static int8_t syn_send_add[NTRK];                           /* .. and what the track adds to it */
static uint8_t syn_arp_new;                                         /* a bit a part: a roll set its arp, not taken yet */
static int16_t syn_arp[NTRK][8];                            /* each part's preset's arp: P_AMODE .. P_AORDER (synth_part_arp) */
static volatile int32_t syn_tune_goal[NTRK];                /* cents */
static int32_t syn_tune_cur[NTRK];                          /* .. where the render's pitch is, cents x 16 */
static volatile uint16_t syn_pgain[NTRK] = {4096, 4096, 4096, 4096};   /* Q12 */
#define SYN_TRIM_MAX 1048576u                            /* +48 dB: a quiet preset's trim (level_adjust.h; 16384, +12 dB, until 2026-12-07 held 52 of them short) */
static volatile uint32_t syn_trim[NTRK] = {4096, 4096, 4096, 4096};    /* Q12: the preset's level trim (P_TRIM) */
static volatile uint16_t syn_pan[NTRK][2] = {{1024, 1024}, {1024, 1024}, {1024, 1024}, {1024, 1024}};   /* Q10: each
                                                              * part's left and right gains (MIXER's PAN, a balance) */
static volatile uint8_t syn_cap[NTRK];                      /* voices at most, 0: the engine's own */
static volatile uint8_t syn_busy[NTRK];                     /* voices sounding at the last block */
static volatile uint32_t syn_click_req;                     /* 1 a tick, 2 the bar's first (the render takes it) */
static volatile uint8_t syn_colour;

static uint32_t syn_part_cap(const struct track *t, uint32_t n)
{
    uint32_t uc = syn_cap[(uint32_t)(t - trk) % NTRK];
    return uc && uc < n ? uc : n;
}
static int syn_is_drum(const track_t *t) { return ENGINES[eng_idx(t->eng_req)] == &ENG_DRUM; }

/* --------------------------------------------------------------------------------------------- events --- */
enum { EV_ON, EV_OFF, EV_ALLOFF, EV_LOAD, EV_GLIDE, EV_ONP };   /* EV_ONP: a plate note on (one voice beyond the part's cap may sound it) */
typedef struct { uint8_t type, part, note, vel; } syn_ev_t;
#define SYN_NEV 64u                                          /* a power of two */
static syn_ev_t syn_ev[SYN_NEV];
static volatile uint32_t syn_ev_w, syn_ev_r;

static void ev_put(uint32_t type, uint32_t part, uint32_t note, uint32_t vel)
{
    uint32_t w = syn_ev_w;
    if (w - syn_ev_r >= SYN_NEV)                             /* full: dropped (a note-off too: synth_all_off clears) */
        return;
    syn_ev[w % SYN_NEV] = (syn_ev_t){(uint8_t)type, (uint8_t)(part % NTRK), (uint8_t)(note & 255u), (uint8_t)vel};   /* (a DRUM hit's 8 bits: SYN_KEYHIT) */
    RING_PUBLISH();
    syn_ev_w = w + 1u;
}

/* --------------------------------------------------------------------------------------------- a part --- */
/* ENGINE CHAOS (MALACHITE's HEAT): four of the preset's own parameters wander, each part on its own Lorenz path
 * (bounded, never repeating), the amount how far: up to +-70 % of a parameter's range around the preset's value.
 * Which four: JIANT's SWARM table (swarm.c SW_TAB, GPL-3.0, its dots' first four: each engine's most telling
 * parameters; the part effects left out, ours are the layers). Run in the part's own block (either core); the
 * values are put back when it stops, and taken again after a new preset (synth_sound clears syn_ch_on). */
#define E_(n) (P_E0 + (n))
static const uint8_t SYN_CHP[NENGINES][4] = {   /* (DRUM: DECAY for MORPH, the kit flat) */
    {E_(1), E_(3), E_(6), E_(2)}, {E_(4), E_(6), E_(5), P_DETUNE}, {E_(2), E_(7), E_(3), E_(4)},
    {E_(3), E_(7), E_(2), E_(4)}, {P_DETUNE, P_VINT, P_DRIFT, P_DETUNE}, {E_(0), E_(1), E_(2), E_(4)},
    {P_DETUNE, P_VINT, P_DRIFT, P_DETUNE}, {E_(1), E_(2), E_(3), E_(5)}, {P_DETUNE, P_VINT, P_DRIFT, P_DETUNE},
    {P_DETUNE, P_VINT, P_DRIFT, P_DETUNE}, {E_(3), E_(2), E_(4), E_(5)}, {E_(1), E_(5), E_(6), E_(7)},
    {E_(1), E_(2), E_(4), E_(5)}, {E_(4), E_(5), E_(6), E_(7)}, {E_(1), E_(2), E_(3), E_(4)},
    {E_(1), E_(2), E_(3), P_DETUNE}, {E_(1), E_(2), E_(4), E_(6)}, {E_(1), E_(3), E_(5), E_(4)},
    {E_(2), E_(6), E_(3), E_(4)}, {E_(1), E_(2), E_(4), E_(5)}, {E_(3), E_(4), E_(5), E_(6)},
    {E_(1), E_(2), E_(3), E_(4)}, {E_(1), E_(2), E_(3), E_(4)}, {E_(0), E_(1), E_(2), E_(3)},
    {E_(0), E_(1), E_(2), E_(3)}, {E_(1), E_(3), E_(4), E_(5)}, {E_(1), E_(2), E_(4), P_DETUNE},
    {E_(2), E_(3), E_(1), E_(4)}, {E_(4), E_(5), P_DETUNE, P_VINT}, {E_(2), P_DETUNE, P_VINT, P_DRIFT},
    {E_(1), E_(3), E_(4), E_(2)},   /* PROPHET */
    {E_(0), E_(1), E_(2), P_DETUNE},   /* SUPER */
};
#undef E_
#define SYN_E_EDIT(t, i) (ENGINES[eng_idx((t)->eng_req)]->edit[(i) & 7u])
static uint8_t syn_ch_on[NTRK];                              /* the values taken (syn_ch_base) */
static int16_t syn_ch_base[NTRK][4];
static float syn_ch_l[NTRK][3];                              /* the Lorenz state */
static void syn_chaos(track_t *t, uint32_t k)
{
    const uint8_t *id = SYN_CHP[t->eng_req % NENGINES];
    float a = ly[k].c[SYN_LY_CHAOS], *L = syn_ch_l[k], o[4];
    uint32_t i;
    if (a <= 0.0f) {
        if (syn_ch_on[k])
            for (i = 0; i < 4u; i++)
                t->p[id[i]] = syn_ch_base[k][i];
        syn_ch_on[k] = 0;
        return;
    }
    if (!syn_ch_on[k]) {
        for (i = 0; i < 4u; i++)
            syn_ch_base[k][i] = t->p[id[i]];
        if (L[0] == 0.0f && L[1] == 0.0f)
            L[0] = 1.0f + (float)k, L[1] = 1.0f, L[2] = 20.0f;
        syn_ch_on[k] = 1;
    }
    {                                                        /* (sigma 10, rho 28, beta 8/3; slow: ~0.2 .. 1 Hz) */
        const float dt = (0.002f + 0.004f * a) * (lsh[k].cx_rate > 0.0f ? lsh[k].cx_rate : 1.0f);   /* (the gem's
                                                              * character: layers.c, DESIGN §1.3c) */
        float x = L[0], y = L[1], z = L[2];
        L[0] = x + dt * 10.0f * (y - x);
        L[1] = y + dt * (x * (28.0f - z) - y);
        L[2] = z + dt * (x * y - 2.6667f * z);
        o[0] = L[0] * (1.0f / 20.0f);
        o[1] = L[1] * (1.0f / 27.0f);
        o[2] = (L[2] - 24.0f) * (1.0f / 20.0f);
        o[3] = (L[0] - L[1]) * (1.0f / 25.0f);
        if (lsh[k].cx_hold > 0.6f) {                         /* (a heavy gem: held, a new value each 1/8) */
            const int32_t st = (int32_t)(lsh[k].pos * 0.5f);
            if (st != lsh[k].cx_step) {
                lsh[k].cx_step = st;
                for (i = 0; i < 4u; i++)
                    lsh[k].cx_held[i] = o[i];
            }
            for (i = 0; i < 4u; i++)
                o[i] = lsh[k].cx_held[i];
        }
        a *= lsh[k].cx_depth > 0.0f ? (lsh[k].cx_depth > 1.6f ? 1.6f : lsh[k].cx_depth) : 1.0f;
    }
    for (i = 0; i < 4u; i++) {
        uint32_t pid = id[i];
        int32_t lo, hi, v;
        if (i && pid == id[0])
            continue;
        if (pid >= P_E0) {
            lo = SYN_E_EDIT(t, pid - P_E0).min;
            hi = SYN_E_EDIT(t, pid - P_E0).max;
        } else {
            lo = TP[pid].min;
            hi = TP[pid].max;
        }
        v = syn_ch_base[k][i] + (int32_t)(0.7f * a * (o[i] > 1.0f ? 1.0f : o[i] < -1.0f ? -1.0f : o[i]) * (float)(hi - lo));
        t->p[pid] = (int16_t)clamp(v, lo, hi);
    }
}

static uint8_t syn_mono[NTRK];                               /* the preset's P_VOICE when it is not poly, else 0xFF */
int synth_preset_mono(uint32_t engine, uint32_t preset)
{
    return engine < SYN_NENGINES && preset < synth_npresets(engine) && eng_preset(SYN_E(engine), preset)->mono;
}
int synth_part_mono(uint32_t part) { return syn_mono[part % NTRK] != 0xFFu; }

/* one control block of part t into out (mono, CTL samples): Yehnah's block (seq.c engine_block, fx.c mix_part's
 * mod_begin, voice.c track_render, mod_end) with the part's tune as its bend */
YH_RAM __attribute__((noinline)) static void part_block(track_t *t, int32_t *out)
{
    const uint32_t k = (uint32_t)(t - trk);
    uint32_t i, busy = 0;
    int32_t c16, goal = syn_tune_goal[k] * 16, step = SYN_TUNE_RATE * 16 * CTL / 44;
    BN2_MARK();
    c16 = syn_tune_cur[k];                                   /* the tune glides to its goal */
    c16 = c16 < goal ? (goal - c16 < step ? goal : c16 + step) : (c16 - goal < step ? goal : c16 - step);
    syn_tune_cur[k] = c16;
    midi_bend_q8[k] = midi_bend_target[k] = c16 * 16 / 100;  /* (cents x 16 into 1/256 semitones: voice.c's bend) */
    syn_chaos(t, k);
    engine_block(t);
    mod_begin(t);
    BN2_LAP(BN_PB_PRE);
    track_render(t, out, CTL);
    if (MOD.on)
        mod_end(t);
    for (i = 0; i < NVOICE; i++)
        busy += t->v[i].active;
    syn_busy[k] = (uint8_t)busy;
    BN2_LAP(BN_PB_POST);
}

/* ------------------------------------------------------------------------------------------------ API --- */
/* the plate as the shootout heard it (tools/shootout): a long, bright-ish room; Rings' diffusion and input gain.
 * (The generator will move these: AGE the time, HEAT the damping.) */
static const mi_reverb_params_t SYN_PLATE = {.time = 0.9f, .diffusion = 0.625f, .lp = 0.6f, .input_gain = 0.2f};
#define SYN_WET 0.6f                                         /* the tail's level over the dry sum (the default) */
static volatile float syn_wet = SYN_WET;
void synth_reverb_mix(float wet) { syn_wet = wet < 0.0f ? 0.0f : wet > 1.0f ? 1.0f : wet; }
/* the plate's loop gain from length (0.5: some 1.5 s .. 0.97: a near-endless wash; 0.9 the shootout's, length 0.85) and
 * its damping from brightness (0.25 dark .. 0.9 bright; 0.6 the shootout's, brightness 0.54) */
void synth_reverb_room(float length, float brightness)
{
    mi_reverb_params_t p = SYN_PLATE;
    length = length < 0.0f ? 0.0f : length > 1.0f ? 1.0f : length;
    brightness = brightness < 0.0f ? 0.0f : brightness > 1.0f ? 1.0f : brightness;
    p.time = 0.5f + 0.47f * length;
    p.lp = 0.25f + 0.65f * brightness;
    mi_reverb_set(&p);
}

void synth_init(void)
{
    uint32_t k, i;
    memset(trk, 0, sizeof trk);
    for (i = 0; i < G_COUNT; i++)                            /* Yehnah's globals at their defaults (TUNE 0 ..) */
        song.g[i] = GP[i].def;
    for (k = 0; k < NTRK; k++)
        for (i = 0; i < P_COUNT; i++)
            if (i < P_E0 || i > P_E7)
                trk[k].p[i] = TP[i].def;
    mi_reverb_init();
    mi_reverb_set(&SYN_PLATE);
    fm6_init();
    for (k = 0; k < NTRK; k++)
        synth_sound(k, SYN_FM6, 0);
}

uint32_t synth_npresets(uint32_t engine)
{
    return engine < SYN_NENGINES ? ENG_NP(SYN_E(engine)) : 0u;
}

const char *synth_preset_name(uint32_t engine, uint32_t preset)
{
    return preset < synth_npresets(engine) ? eng_pname(SYN_E(engine), preset) : "";
}

const char *synth_engine_name(uint32_t engine) { return engine < SYN_NENGINES ? SYN_E(engine)->name : ""; }

/* the preset's sound type: its letter in Yehnah's engine_t.ptype (ui.c PTYPE), as synth.h's SYN_T_* */
uint32_t synth_preset_type(uint32_t engine, uint32_t preset)
{
    static const char PT[] = "BLPKIOUGHEMSRWVADXNC";        /* (ui.c PTYPE: SYN_T_BASS .. SYN_T_ACOUSTIC) */
    const char *p;
    uint32_t i;
    if (preset >= synth_npresets(engine) || !(p = SYN_E(engine)->ptype))
        return 0;
    for (i = 0; i <= preset && p[i]; i++)
        ;
    if (i <= preset)                                         /* (a shorter string: no type) */
        return 0;
    for (i = 0; PT[i] && PT[i] != p[preset]; i++)
        ;
    return PT[i] ? i + 1u : 0u;
}

void synth_send(uint32_t part, int32_t send)
{
    part %= NTRK;
    syn_send_add[part] = (int8_t)clamp(send, -127, 127);
    syn_send[part] = (uint8_t)clamp(syn_send_pre[part] + syn_send_add[part], 0, 127);
}

/* (2026-12-21, BEND) the bend keys' bend of a chord's notes: what is bent (target: NB_W's rows) and by how much (cents, now: the keys' pressure, range
 * and the rest are the UI's). The notes' roles come from the chord (synth_bend_chord). */
void synth_bend_live(uint32_t part, uint32_t target, int32_t cents)
{
    const uint32_t k = part % NTRK;
    syn_bt[k] = (uint8_t)(target < 9u ? target : 4u);
    syn_lb[k] = (int16_t)clamp(cents >= 0 ? (cents * 16 + 50) / 100 : -((-cents * 16 + 50) / 100), -400, 400);
}
uint32_t synth_bend_role(uint32_t part, uint32_t j) { return j < 5u ? nb_note[part % NTRK][j] : 0u; }   /* (a probe: the note + 1 of a role, 0 none) */
#ifdef PLAT_HOST
uint32_t synth_part_mask(uint32_t part)                  /* (host probe pmask) the notes a part's held voices play, one bit a note from 40 */
{
    const track_t *t = &trk[part % NTRK];
    uint32_t i, m = 0;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate && t->v[i].stage != 4u && t->v[i].note >= 40 && t->v[i].note < 72)
            m |= 1u << (t->v[i].note - 40);
    return m;
}
#endif
void synth_latched(uint32_t part, const uint8_t *notes, uint32_t n)   /* the part's latched chord (n 0: none): its voices are the last a new note takes */
{
    track_t *t = &trk[part % NTRK];
    uint32_t i;
    n = n > sizeof t->held ? (uint32_t)sizeof t->held : n;
    for (i = 0; i < n; i++)
        t->held[i] = notes[i];
    t->nheld = (uint8_t)n;
}
uint32_t synth_part_voices(uint32_t part) { return trk_nvoice(&trk[part % NTRK]); }
void synth_glide_time(uint32_t ms) { gl_len = (int32_t)(ms < 15u ? 15u : ms > 6000u ? 6000u : ms) * 1377 / 1000; }
static uint8_t nb_rpc = 255;                        /* the chord's own root (a pitch class) for the next synth_bend_chord, 255 none */
void synth_bend_root(uint32_t pc) { nb_rpc = (uint8_t)(pc % 12u); }
void synth_bend_chord(uint32_t part, const uint8_t *nt, uint32_t n)
{
    const uint32_t k = part % NTRK;
    uint32_t i, lo = 0, hi = 0, j;
    for (i = 1; i < n; i++) {
        lo = nt[i] < nt[lo] ? i : lo;
        hi = nt[i] > nt[hi] ? i : hi;
    }
    memset(nb_note[k], 0, 5);
    if (n >= 2u && nt[lo] != nt[hi]) {
        static const uint8_t R3[4] = {4, 3, 5, 2}, R5[3] = {7, 6, 8};
        const uint32_t root = nb_rpc < 12u ? nb_rpc : ly_gl.root % 12u;   /* (the third, fifth and colour of the chord itself, not of the scale) */
        nb_note[k][0] = (uint8_t)(nt[lo] + 1u);
        nb_note[k][1] = (uint8_t)(nt[hi] + 1u);
        for (j = 0; j < 4u && !nb_note[k][2]; j++)             /* the third (a 2nd or 4th in a sus chord) */
            for (i = 0; i < n; i++)
                if ((nt[i] % 12u + 12u - root) % 12u == R3[j] && !nb_note[k][2])
                    nb_note[k][2] = (uint8_t)(nt[i] + 1u);
        for (j = 0; j < 3u && !nb_note[k][3]; j++)             /* the fifth (or its flat or sharp) */
            for (i = 0; i < n; i++)
                if ((nt[i] % 12u + 12u - root) % 12u == R5[j] && !nb_note[k][3])
                    nb_note[k][3] = (uint8_t)(nt[i] + 1u);
        for (i = 0; i < n; i++) {                               /* the colour: the highest 6th or 7th, else a 9th over a third */
            const uint32_t iv = (nt[i] % 12u + 12u - root) % 12u;
            if ((iv >= 9u || (iv == 2u && nb_note[k][2] && nt[i] + 1u != nb_note[k][2] && (nb_note[k][2] - 1u) % 12u != nt[i] % 12u)) &&
                nt[i] + 1u > nb_note[k][4])
                nb_note[k][4] = (uint8_t)(nt[i] + 1u);
        }
    }
}
void synth_tune(uint32_t part, int32_t cents) { syn_tune_goal[part % NTRK] = clamp(cents, -4800, 4800); }
void synth_colour(uint32_t c) { syn_colour = (uint8_t)(c < SYN_NCOLOURS ? c : 0u); }
void synth_part_pan(uint32_t part, int32_t pan)   /* -64 (left) .. 0 .. +63: the far side down, the near one kept */
{
    pan = clamp(pan, -64, 64);
    syn_pan[part % NTRK][0] = (uint16_t)(pan > 0 ? (64 - pan) * 16 : 1024);
    syn_pan[part % NTRK][1] = (uint16_t)(pan < 0 ? (64 + pan) * 16 : 1024);
}
/* the part gain x trim: 32x32->64 in a function of its own (the CPU erratum: no 64-bit multiply inlined beside a load, CPU.md) */
YH_RAM __attribute__((noinline)) static int32_t pg_mul_ram(uint32_t g, uint32_t t) { return (int32_t)((uint64_t)g * t >> 14); }
uint32_t synth_trim_get(uint32_t part) { return syn_trim[part % NTRK]; }
/* TEMPER DYN+TOP (7): the note to add over a chord as the part plays it (nt, n: voiced), its pitch class from layers.c synth_chord_xpc, placed
 * as the first above the top; -1: none (not 7, or no note to add) */
int32_t synth_chord_extra(uint32_t part, uint32_t chord_id, uint32_t root, const uint8_t *nt, uint32_t n)
{
    uint32_t i, hi = 0, y;
    int32_t xo, pc;
    if (n == 0 || trk[part % NTRK].p[P_TEMPER] != 7 || (pc = synth_chord_xpc(chord_id, root, &xo)) < 0)
        return -1;
    for (i = 0; i < n; i++)
        hi = nt[i] > hi ? nt[i] : hi;
    y = hi + 1u + ((uint32_t)pc + 131u - hi) % 12u;
    return y < 128u ? (int32_t)y : -1;
}
void synth_trim_set(uint32_t part, uint32_t q12) { syn_trim[part % NTRK] = q12 > SYN_TRIM_MAX ? SYN_TRIM_MAX : q12; }
void synth_part_gain(uint32_t part, uint32_t q12) { syn_pgain[part % NTRK] = (uint16_t)(q12 > 16384u ? 16384u : q12); }
void synth_voice_cap(uint32_t part, uint32_t n) { syn_cap[part % NTRK] = (uint8_t)(n > NVOICE ? NVOICE : n); }
uint32_t synth_voices_busy(uint32_t part) { return syn_busy[part % NTRK]; }
void synth_click(uint32_t accent) { syn_click_req = accent ? 2u : 1u; }

void synth_part_arp_set(uint32_t part, const int16_t *arp)
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        syn_arp[part % NTRK][i] = arp[i];
    syn_arp_new |= (uint8_t)(1u << (part % NTRK));
}
int synth_arp_take(uint32_t part, int16_t *arp)
{
    const uint32_t b = 1u << (part % NTRK);
    if (!(syn_arp_new & b))
        return 0;
    syn_arp_new &= (uint8_t)~b;
    synth_part_arp(part, arp);
    return 1;
}
int synth_part_arp(uint32_t part, int16_t *arp)
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        arp[i] = syn_arp[part % NTRK][i];
    return arp[0] != 0;
}

/* a preset's part effects onto CHRYSALITH's layers (layers.c ly_floor) [guess: the curves, until A/B'd with Yehnah's]:
 * DIST (its TYPE and TONE: none of ours) the OVERDRIVE, CHORUS the CHORUS, DELAY the DELAY, the PHASER the PHASER, AUTO
 * PAN's depth the AUTO-PAN; each 0..127 as 0..1 */
static void syn_fx_floor(uint32_t part, const int16_t *p)
{
    float f[SYN_NLAYERS];
    uint32_t i;
    for (i = 0; i < SYN_NLAYERS; i++)
        f[i] = 0.0f;
    f[SYN_LY_DRIVE] = (float)clamp(p[P_DIST], 0, 127) * (1.0f / 127.0f);
    f[SYN_LY_CHORUS] = (float)clamp(p[P_CHOR], 0, 127) * (1.0f / 127.0f);
    f[SYN_LY_DELAY] = (float)clamp(p[P_DLY], 0, 127) * (1.0f / 127.0f);
    f[SYN_LY_PHASER] = (float)clamp(p[P_PHAMT], 0, 127) * (1.0f / 127.0f);
    f[SYN_LY_PAN] = (float)clamp(p[P_APDEP], 0, 127) * (1.0f / 127.0f);
    lay_floor(part, f);
}

static void syn_kit_flat(int32_t morph);
#include "edit.c"                                        /* the EDIT ENV LFO pages' edits (synth_edit_*) */

/* (2026-12-05) the presets' own values for the parameters past P_E7 (unison, filter, effects, modulation, TEMPER ...): preset_pack.h's
 * four int8 (id + 1, value) pairs reach only ids below P_E0, so a sparse flash table (preset_xt.h, tools/gen_preset_xt.py) holds them:
 * rows {engine, preset, parameter, value} sorted by engine and preset; read on a sound load only, never in the audio path. A preset
 * with no row is unchanged. The edits (ed_touch) are set only by the user, so these values cost a song no edit. */
#include "preset_xt.h"
static int lvl_same(const char *a, const char *b)       /* (no strcmp on the device) */
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
#include "level_adjust.h"                               /* (LVL_TAB: each preset's level change, 1/2 dB; tools/renders/level_trim.py) */
#define XT_KEY(i) ((uint32_t)PRESET_XT[i].e << 8 | PRESET_XT[i].pi)
static void preset_xt(uint32_t k, uint32_t ei, uint32_t preset)
{
    uint32_t lo = 0, hi = NELEM(PRESET_XT) - 1u, key = ei << 8 | preset;   /* (the last row is the end marker) */
    while (lo < hi) {                                        /* the first row of this preset */
        uint32_t m = (lo + hi) >> 1;
        if (XT_KEY(m) < key)
            lo = m + 1u;
        else
            hi = m;
    }
    for (; lo + 1u < NELEM(PRESET_XT) && XT_KEY(lo) == key; lo++)
        if (PRESET_XT[lo].id < P_COUNT) {
            trk[k].p[PRESET_XT[lo].id] = (int16_t)param_fit(track_desc_ix(&trk[k], PRESET_XT[lo].id), PRESET_XT[lo].v);
            if (PRESET_XT[lo].id == P_VOICE)                 /* (edit.c's keys' mono rule: a poly mode is not mono) */
                syn_mono[k] = voice_poly(trk[k].p[P_VOICE]) ? 0xFFu : (uint8_t)trk[k].p[P_VOICE];
        }
}

/* a preset into the part, as Yehnah's ui.c apply_preset_to and preset_values load it (main loop, under plat_lock: the
 * render sees the old sound or the new one; what sounds fades out on the old values, voice.c xf_snap). The part effects
 * and the arp are taken out of the part's values (none of Yehnah's runs: synth.c's header) into CHRYSALITH's */
void synth_sound(uint32_t part, uint32_t engine, uint32_t preset)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};       /* (ui.c preset_values: a send the preset leaves 0) */
    const uint32_t k = part % NTRK;
    track_t *t = &trk[k];
    const engine_t *e;
    const preset_t *pr;
    const uint8_t *arp;
    int16_t *p = t->p;
    uint32_t i, ei, kn;
    uint16_t kid[SYN_EDIT_MAX];
    int16_t kv[SYN_EDIT_MAX];
    if (engine >= SYN_NENGINES || preset >= synth_npresets(engine))
        return;
    ei = SYN_ENGI[engine];
    e = ENGINES[ei];
    synth_assist_forget(k);                                  /* (ASSIST: the positions start again; the edits it made stay, as edits do) */
    kn = ed_keep(k, kid, kv, t->eng_req != ei);              /* (the edits: put back over the preset, below) */
    if (xf_snap_t == 0xFFu || !trk[xf_snap_t % NTRK].xf_on) {   /* (ui.c load_begin) the sound as it is, for its fade */
        memcpy(xf_snap, p, sizeof xf_snap);
        xf_snap_t = (uint8_t)k;
    }
    if (t->eng_req != ei) {                                  /* (ui.c set_engine_of) the engine's own defaults first */
        t->eng_req = (uint8_t)ei;
        for (i = 0; i < 8u; i++)
            p[P_E0 + i] = e->edit[i].def;
    }
    t->preset = (uint8_t)preset;
    pr = eng_preset(e, preset);                              /* (ui.c preset_values) */
    for (i = 0; i < P_E0; i++)
        p[i] = TP[i].def;
    for (i = P_E7 + 1u; i < P_COUNT; i++)                    /* (the modulation-depth settings: P_NEW0..) */
        p[i] = TP[i].def;
    for (i = 0; i < 8u; i++)
        p[P_E0 + i] = (int16_t)pr->e[i];
    p[P_ATK] = pr->env[0];
    p[P_DEC] = pr->env[1];
    p[P_SUS] = pr->env[2];
    p[P_REL] = pr->env[3];
    p[P_ED_FLT] = pr->fenv;
    p[P_VOICE] = pr->mono ? V_LEGATO : V_POLY;
    syn_mono[k] = pr->mono ? (uint8_t)V_LEGATO : 0xFFu;
    syn_ch_on[k] = 0;                                        /* (ENGINE CHAOS: this preset's values taken again) */
    for (i = 0; i < 4u; i++)
        p[P_DIST + i] = (int16_t)(pr->fx[i] ? pr->fx[i] - 1 : FX_DEF[i]);
    arp = preset_arp(e, preset);
    if (arp)
        for (i = 0; i < 4u; i++)
            p[P_AMODE + i] = arp[i];
    p[P_TRIM] = e->trim ? e->trim[preset] : 0;
    preset_extras(p, pr);
    preset_xt(k, ei, preset);
    if (e->pset)
        e->pset(p, preset);
    for (i = 0; i < sizeof LVL_TAB / sizeof LVL_TAB[0]; i++)  /* the preset's level change (the survey's: the loud and quiet ones to the median) */
        if (lvl_same(LVL_TAB[i].eng, e->name) && preset < LVL_TAB[i].n)
            p[P_TRIM] = (int16_t)clamp(p[P_TRIM] + LVL_TAB[i].d[preset], -64, 100);
    ed_restore(k, kid, kv, kn, 0);
    for (i = 0; i < 8u; i++) {                               /* the arp: NOTE REPEATS' (app.c), none of Yehnah's */
        syn_arp[k][i] = p[P_AMODE + i];
        p[P_AMODE + i] = 0;
    }
    syn_fx_floor(k, p);                                      /* the part effects: the layers' floors */
    synth_juno_chorus(k, eng_idx(trk[k].eng_req) == ENGI_JUNO ? (uint32_t)clamp(p[P_E7], 0, 3) : 0u);   /* (JUNO's CHOR, the 106's chorus) */
    syn_send_pre[k] = (int16_t)clamp(p[P_REV], 0, 127);
    syn_send[k] = (uint8_t)clamp(syn_send_pre[k] + syn_send_add[k], 0, 127);
    p[P_DIST] = p[P_CHOR] = p[P_DLY] = p[P_REV] = 0;
    p[P_PHAMT] = 0;
    p[P_APDEP] = 0;
    syn_trim[k] = (uint32_t)clamp((int32_t)(4096.0f * fm_exp2f((float)p[P_TRIM] * (0.5f / 6.0206f)) + 0.5f), 0, (int32_t)SYN_TRIM_MAX);
    p[P_TRIM] = 0;
    lm_base(k);                                              /* (the assist's layer moves are measured from here) */
    ev_put(EV_LOAD, k, 0, 0);                                /* (seq.c's panic: what sounds lets go, fading) */
    fm6_track_loaded(t);
    if (ei == ENGI_DRUM) {
        dx_kit_load(preset);                                 /* (ui.c: the kit, its MACHINE at the next block) */
        syn_kit_flat(p[P_E0]);
    }
    ed_restore(k, kid, kv, kn, 1);                           /* (FM6's operators, the kit's sounds: over the preset's) */
}

/* a DRUM-X kit made flat (the user, 2026-11-25: none of DRUM-X's own, MORPH and the patch B, only its sounds): each
 * sound's patch A and B both what the preset's MORPH played (drumx_voice.c dx_run's blend), so MORPH, its LFO and the
 * hits' own MORPH do nothing and the kit sounds as the preset did. A MACHINE's kit: dx_kit untouched, unused */
static void syn_kit_flat(int32_t morph)
{
    uint32_t l, f;
    if (dx_mach_req)
        return;
    morph = clamp(morph, 0, 127);
    for (l = 0; l < DV_NLANE; l++)
        for (f = 0; f < DXP_N; f++)
            dx_kit[l].a[f] = dx_kit[l].b[f] =
                (uint8_t)(dx_kit[l].a[f] + ((dx_kit[l].b[f] - dx_kit[l].a[f]) * morph) / 127);
    dx_slots_fill();
}

/* a DRUM part's hit (the render, from its note: synth.h SYN_HIT): the lane's GM note struck with its TOUCH; its B side
 * the lane retuned [guess] (every kit: DRUM-X's patch B is gone, the kit flat) */
static const int8_t SYN_B_ST[DV_NLANE] = {-4, 3, 4, -3, -3, 5, 5, -5};
/* the DRUMS play keys' sounds, low to high (F3 .. G5): GM notes through the kit's key map. The pairs are two keys on ONE sound at ONE pitch, for rolls (the user, 2026-12-02: the GM map's offsets had made them differ);
 * the second kick / snare / closed hat pairs are virtual notes (eng_drum.c DRUM_VN): sounds of their own on the SMPL machines, the first pair's elsewhere */
static const uint8_t DRUM_KEYNOTE[SYN_NKEYS] = {
    36, 36, DRUM_VN(0), DRUM_VN(0),  38, 38, DRUM_VN(2), DRUM_VN(2),  37,  39,  42, 42, DRUM_VN(4), DRUM_VN(4),  46,  51, 59,  49, 57, 55,
    41, 41, 45, 45, 48, 48,  56};
uint32_t synth_drum_key_note(uint32_t key) { return DRUM_KEYNOTE[key % SYN_NKEYS]; }
static const uint8_t DRUM_KEYROW[SYN_NKEYS] = {0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 6, 6, 7, 7, 8, 9, 10, 11, 12, 13, 14, 14, 15, 15, 16, 16, 17};
uint32_t synth_drum_key_row(uint32_t key) { return DRUM_KEYROW[key % SYN_NKEYS]; }
uint32_t synth_drum_hit_row(uint32_t val)
{
    static const uint8_t LANE_ROW[8] = {0, 2, 5, 6, 8, 15, 4, 17};   /* KICK SNARE CLAP HATCL HATOP TOM RIM BELL */
    return val & SYN_KEY_FLAG ? DRUM_KEYROW[(val & 31u) % SYN_NKEYS] : LANE_ROW[val & 7u];
}
const char *synth_drum_row_name(uint32_t row)
{
    static const char *const N[SYN_NDROWS] = {"KICK", "KICK2", "SNARE", "SNR2", "RIM", "CLAP", "HAT", "HAT2", "OPEN", "RIDE", "RIDE2",
                                              "CRASH", "CRSH2", "CRSH3", "TOM L", "TOM M", "TOM H", "COWBL"};
    return N[row % SYN_NDROWS];
}
const char *synth_drum_key_name(uint32_t key)
{
    static const char *const N[SYN_NKEYS] = {
        "KICK", "KICK", "KICK2", "KICK2", "SNARE", "SNARE", "SNARE2", "SNARE2", "RIM", "CLAP", "HAT", "HAT", "HAT2", "HAT2", "OPEN",
        "RIDE", "RIDE2", "CRASH", "CRASH2", "CRASH3", "TOM L", "TOM L", "TOM M", "TOM M", "TOM H", "TOM H", "COWBL"};
    return N[key % SYN_NKEYS];
}
uint32_t synth_drum_key_val(uint32_t key, uint32_t touch)
{
    uint32_t l, n = DRUM_KEYNOTE[key % SYN_NKEYS];
    for (l = 0; l < DV_NLANE; l++)
        if (DRUM_LANE_NOTE[l] == n)
            return SYN_HIT(l, 0, touch);
    return SYN_KEY_FLAG | (key % SYN_NKEYS) | touch << 10;
}
static void drum_hit(track_t *t, uint32_t hit, uint32_t vel)
{
    uint32_t lane = hit & 7u;
    if (hit & 128u) {                                        /* a key's note, through the key map */
        dx_in_tch = (uint8_t)(hit >> 5 & 3u);
        trk_note_on(t, DRUM_KEYNOTE[(hit & 31u) % SYN_NKEYS], vel);
        dx_in_tch = 0;
        return;
    }
    dx_in_tch = (uint8_t)(hit >> 4 & 3u);
    trk_note_on(t, DRUM_LANE_NOTE[lane], vel);
    dx_in_tch = 0;
    if (hit & 8u)
        drum_lane_retune(t, lane, SYN_B_ST[lane]);
}

void synth_note_on(uint32_t part, uint32_t note, uint32_t vel) { ev_put(EV_ON, part, note, vel); }
void synth_plate_on(uint32_t part, uint32_t note, uint32_t vel) { ev_put(EV_ONP, part, note, vel); }
void synth_note_off(uint32_t part, uint32_t note) { ev_put(EV_OFF, part, note, 0); }
void synth_chord_glide(uint32_t part, uint32_t from, uint32_t to, uint32_t first) { ev_put(EV_GLIDE, part, from, (to & 127u) | (first ? 128u : 0u)); }
void synth_all_off(void)
{
    uint32_t k;
    for (k = 0; k < NTRK; k++)
        ev_put(EV_ALLOFF, k, 0, 0);
}

/* ---------------------------------------------------------------------------------------------- chords --- */
uint32_t synth_nchord_sets(void) { return HARP_S0 + HARP_NSTD; }

uint32_t synth_chord_notes(uint32_t chord_id, uint32_t root, uint8_t *out)
{
    uint32_t set = chord_id / SYN_CHORDS_A_SET;
    if (set >= synth_nchord_sets())
        return 0;
    return harp_chord(set, chord_id % SYN_CHORDS_A_SET, (int32_t)(root % 12u), out);
}

void synth_chord_on(uint32_t part, uint32_t chord_id, uint32_t root, uint32_t vel)
{
    uint8_t nt[HARP_NMAX];
    uint32_t i, n = synth_chord_notes(chord_id, root, nt);
    for (i = 0; i < n; i++)
        synth_note_on(part, nt[i], vel);
}

void synth_chord_off(uint32_t part, uint32_t chord_id, uint32_t root)
{
    uint8_t nt[HARP_NMAX];
    uint32_t i, n = synth_chord_notes(chord_id, root, nt);
    for (i = 0; i < n; i++)
        synth_note_off(part, nt[i]);
}

void synth_chord_name(uint32_t chord_id, uint32_t root, char *buf)
{
    buf[0] = 0;
    if (chord_id / SYN_CHORDS_A_SET < synth_nchord_sets())
        harp_name(chord_id / SYN_CHORDS_A_SET, chord_id % SYN_CHORDS_A_SET, (int32_t)(root % 12u), buf);
}

void synth_chord_plate(uint32_t chord_id, uint32_t root, uint8_t *out)
{
    uint32_t set = chord_id / SYN_CHORDS_A_SET;
    memset(out, 0, SYN_NPLATE);
    if (set < synth_nchord_sets())
        harp_plate(set, chord_id % SYN_CHORDS_A_SET, (int32_t)(root % 12u), out);
}

uint32_t synth_chord_root(uint32_t chord_id, uint32_t root)
{
    uint32_t set = chord_id / SYN_CHORDS_A_SET;
    if (set >= synth_nchord_sets())
        return 0;
    if (HARP_ISGT(set)) {                                    /* (a guitar chord: its lowest string's note is the root
                                                              * as the style writes it; GT_CH holds root * 21 + q) */
        return (GT_CH[(set - HARP_GT0) % GT_NSET][chord_id % SYN_CHORDS_A_SET % 11u] / 21u + root) % 12u;
    }
    return (harp_root_of(set, chord_id % SYN_CHORDS_A_SET) + root) % 12u;
}

uint32_t synth_chord_family(const char *name, uint32_t *first) { return harp_family(name, first); }
int synth_chord_set_user(uint32_t set) { return set >= HARP_U0 && set < HARP_GT0; }

void synth_chord_set_name(uint32_t set, char *buf)
{
    const char *g;
    uint32_t n = 0, i;
    char num[4];
    buf[0] = 0;
    if (set >= synth_nchord_sets())
        return;
    if (set < HARP_NSET) {
        g = "HARP ";
        while (*g)
            buf[n++] = *g++;
        for (g = HARP_SET_NAME[set]; *g; g++)
            buf[n++] = *g;
        buf[n] = 0;
        return;
    }
    if (set >= HARP_S0) {                                    /* STD: its own names */
        g = "STD ";
        while (*g)
            buf[n++] = *g++;
        for (g = HARP_STD_NAME[(set - HARP_S0) % HARP_NSTD]; *g; g++)
            buf[n++] = *g;
        buf[n] = 0;
        return;
    }
    if (set >= HARP_GT0) {
        uint32_t s = set - HARP_GT0;
        g = GT_GNAME[GT_GEN[s]];
        i = s - gt_genre_set(GT_GEN[s]) + 1u;
    } else {
        uint32_t ge = harp_genre(set);
        g = harp_gname(ge);
        i = set - harp_genre_set(ge) + 1u;
    }
    while (*g && n < 18u)
        buf[n++] = *g++;
    buf[n++] = ' ';
    num[0] = (char)('0' + i / 100u % 10u);
    num[1] = (char)('0' + i / 10u % 10u);
    num[2] = (char)('0' + i % 10u);
    num[3] = 0;
    for (g = num; *g == '0' && g[1]; g++)
        ;
    while (*g)
        buf[n++] = *g++;
    buf[n] = 0;
}

/* ---------------------------------------------------------------------------------------------- render --- */
static int32_t syn_gain;                                     /* MASTER, Q12, glided a block at a time */

/* n frames (n <= SYN_MAXN, a multiple of CTL) of the parts, the plate over them, into lr. app_render's slices are 64
 * (2026-11-26: 256 before, the buffers four times what was used) */
#define SYN_MAXN 64u

/* The two cores (base/docs/SECOND-CORE.md; fm1.toml cpu2): the render hands the second core some parts (syn_plan's
 * choice, by their measured time), renders the others here, waits, and sums the two. Each core its own sums (syn_sum) and scratch; a part's
 * state is its own (track_t, ly[k]); the engines' per-core scratch by MC_CPU (fm6_bus_c, dx_core). DRUM stays on this
 * core: its MACHINE and clock (drum_mach_block, each CTL) are one for all parts. */
/* One part split over the cores (2026-11-26, the CPU, the user's: one FM6 chord track at K2..K4 100 % read ~80 %, a
 * part being one piece on one core while this one waited): its voices on the second core a chunk ahead (syn_pv), its
 * layers here on the chunk before (split_fx). So the whole mix comes out a chunk late (SYN_LAT, 64 frames, 1.5 ms:
 * syn_hr), every part alike: the same samples as before, 64 later (checked on the host: every render, split or not,
 * byte for byte against the unsplit build's, shifted 64). The notes the gem's shaping reads (ly_note), the playhead
 * (lay_block's lbar) and the part's settings from the main loop (layers.c ly_view_t, its send and gain) reach the
 * split part's layers a chunk late with its voices. syn_plan splits the heaviest part when the busier core's time
 * drops by an eighth; never DRUM, nor a part whose ENGINE CHAOS is on or may start (syn_splittable: its voices read
 * the layers' glide). What the main loop sets for the whole mix (SPACE: MASTER, the plate, the colour) lands a chunk
 * earlier against the sound than before: a knob's timing, 1.5 ms */
#define SYN_LAT 64u
int plat_cpu2_on(void);                                     /* (plat.h's: it clashes with dsp.c's clamp) */
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg);
int plat_cpu2_wait(void);
static int32_t syn_sum[2][3][SYN_MAXN];                      /* a core's dry L, dry R, send */

uint32_t plat_ticks24(void);
/* the plan's clock: plat_ticks24 (the device's 24 MHz: ~22,000 a chunk of S1). The bench's host times it by the TSC:
 * plat_ticks24 there is clock_gettime at 24 a us, ~170 a chunk on a fast host, too coarse for the plan's weights (the
 * idle parts' 1-2 ticks, the timer's own cost), and the host split S1's FM6 part about half the time, the device's
 * choice unknown (2026-11-27). The TSC gives the host ~ the device's numbers a chunk */
#if CHRYS_BENCH
#define syn_t() ((uint32_t)bn_tsc())
#else
#define syn_t() YH_FAR(plat_ticks24)()                 /* (far: the RAM code reads it; 2026-11-28) */
#endif

/* each part's time, plat_ticks24's ticks a chunk: its voices and layers (part_block, lay_block), summed by whichever
 * core ran them, then smoothed once a chunk (syn_smooth), as the plate's: syn_plan's weights (2026-11-24,
 * the CPU: the cores balanced by measured time, as JIANT's mc_split, not by voices. A heavy part's layers run on
 * this core while the other renders its voices was tried and taken out: the same load on the device, 56 % against
 * 55 %, a part's layers being one piece; HANDOFF-ARCHIVE.md) */
static volatile uint32_t syn_tp, syn_tk[NTRK], syn_tl[NTRK];   /* (tk a part's voices, tl its layers) */
static uint32_t syn_wp, syn_wk[NTRK], syn_wl[NTRK];
/* each core's time a chunk outside the parts' and the plate's own (the parts' sums, the kit's clock, the split's mix:
 * the plan left it out, so it thought this core lighter than it was): the core's whole time in parallel (syn_tw: this
 * core's from the second's start to the plate's end, the second's its job) less what the weights count (syn_tc) */
static volatile uint32_t syn_tw[2], syn_tc[2];
static uint32_t syn_wo[2];
static int32_t syn_pv[2][SYN_LAT];                           /* the split part's voices: the second core's, this one's */
static uint32_t syn_pvi, syn_pvk = NTRK;                     /* which is the second core's next; the part they are (NTRK
                                                              * none) */
static float syn_pvbar;                                      /* the playhead as they were rendered .. */
static ly_view_t syn_pvw;                                    /* .. the part's settings then (layers.c) .. */
static int32_t syn_pvs, syn_pvg;                             /* .. its send and gain then */
static int32_t syn_hr[3][2u * SYN_LAT];                      /* the mix a chunk late: dry L, dry R, send */
static uint32_t syn_hrd;                                     /* (its read position: SYN_LAT behind the chunk's start) */

/* core c's sums of the parts in mask, n frames */
YH_RAM __attribute__((noinline)) static void parts_into(uint32_t c, uint32_t mask, uint32_t n)
{
    static int32_t part_c[2][CTL], pl_c[2][CTL], pr_c[2][CTL];
    int32_t *dry = syn_sum[c][0], *dryr = syn_sum[c][1], *snd = syn_sum[c][2];
    int32_t *part = part_c[c], *pl = pl_c[c], *pr = pr_c[c];
    uint32_t i, j, k, ta;
    int on;
    memset(dry, 0, n * sizeof dry[0]);
    memset(dryr, 0, n * sizeof dryr[0]);
    memset(snd, 0, n * sizeof snd[0]);
    BN1_BEGIN(bn_p);
    for (i = 0; i < n; i += CTL) {
        if (c == 0u)
            YH_FAR(drum_mach_block)(CTL);                            /* (DRUM: a MACHINE asked for, LCD-4's clock) */
        for (k = 0; k < NTRK; k++) {
            int32_t s = syn_send[k], pg = YH_FAR(pg_mul_ram)(syn_pgain[k], syn_trim[k]);
            const int32_t gl = (pg * syn_pan[k][0]) >> 10, gr = (pg * syn_pan[k][1]) >> 10;   /* (PAN) */
            if (!(mask >> k & 1u))
                continue;
            uint32_t tb, tc;
            ta = syn_t();
            BN1_BEGIN(bn_v);
            memset(part, 0, CTL * sizeof part[0]);
            part_block(&trk[k], part);
            BN1_END(BN_VOX0 + 2u * k, bn_v);
            tb = syn_t();
            syn_tk[k] += tb - ta;
            BN1_BEGIN(bn_f);
            on = lay_block(k, part, pl, pr, i, ly_bar);      /* the layers on top (layers.c): stereo */
            BN1_END(BN_FX0 + 2u * k, bn_f);
            tc = syn_t();
            syn_tl[k] += tc - tb;
            syn_tc[c] += tc - ta;
            if (on && gl == pg && gr == pg)
                for (j = 0; j < CTL; j++) {
                    int32_t xl = pg == 1024 ? pl[j] : (pl[j] * pg) >> 10, xr = pg == 1024 ? pr[j] : (pr[j] * pg) >> 10;
                    dry[i + j] += xl;
                    dryr[i + j] += xr;
                    snd[i + j] += ((xl + xr) * s) >> 8;
                }
            else if (on)                                     /* (panned: the send as it was before the pan) */
                for (j = 0; j < CTL; j++) {
                    dry[i + j] += (pl[j] * gl) >> 10;
                    dryr[i + j] += (pr[j] * gr) >> 10;
                    snd[i + j] += ((((pl[j] + pr[j]) * pg) >> 10) * s) >> 8;
                }
            else
                for (j = 0; j < CTL; j++) {
                    int32_t x = pg == 1024 ? part[j] : (part[j] * pg) >> 10;
                    dry[i + j] += gl == pg ? x : (part[j] * gl) >> 10;
                    dryr[i + j] += gr == pg ? x : (part[j] * gr) >> 10;
                    snd[i + j] += (x * s) >> 7;
                }
        }
    }
    BN1_END(BN_PARTS, bn_p);
}

/* the split part's voices, SYN_LAT frames, into syn_pv[syn_pvi] (on the second core) */
YH_RAM __attribute__((noinline)) static void split_voices(uint32_t k)
{
    int32_t *o = syn_pv[syn_pvi];
    uint32_t i, ta = syn_t();
    BN1_BEGIN(bn_s);
    memset(o, 0, SYN_LAT * sizeof o[0]);
    for (i = 0; i < SYN_LAT; i += CTL) {
        BN1_BEGIN(bn_v);
        part_block(&trk[k], o + i);
        BN1_END(BN_VOX0 + 2u * k, bn_v);
        BN1_END(BN_SPLITV_PB, bn_v);
    }
    BN1_END(BN_SPLITV, bn_s);
    ta = syn_t() - ta;
    syn_tk[k] += ta;
    syn_tc[1] += ta;
}

#if CHRYS_BENCH
static uint64_t syn_bn_job;                                  /* (the bench: the job's time this chunk, for split.wait) */
#endif

/* (on the second core) arg: the split part << 24 (NTRK none), its parts << 16, the frames */
YH_RAM static void parts_job(uint32_t arg)
{
    const uint32_t t0 = syn_t();
    BN1_BEGIN(bn_j);
    parts_into(1u, arg >> 16 & 0xFFu, arg & 0xFFFFu);
    if ((arg >> 24) < NTRK)
        split_voices(arg >> 24);
    BN1_END(BN_JOB, bn_j);
    syn_tw[1] += syn_t() - t0;
#if CHRYS_BENCH
    syn_bn_job = bn_tsc() - bn_j;
#endif
}

/* the split part's layers on the voices the second core rendered the chunk before, into syn_hr at its read
 * position (their time: SYN_LAT before this chunk's start); as parts_into's */
static void split_fx(uint32_t k)
{
    static int32_t pl[CTL], pr[CTL];
    const int32_t *v = syn_pv[syn_pvi ^ 1u];
    const int32_t s = syn_pvs, pg = syn_pvg, gl = (pg * syn_pan[k][0]) >> 10, gr = (pg * syn_pan[k][1]) >> 10;
    uint32_t i, j;
    BN1_BEGIN(bn_s);
    ly_view_swap(k, &syn_pvw);                               /* (the settings its voices had) */
    for (i = 0; i < SYN_LAT; i += CTL) {
        uint32_t ta = syn_t();
        BN1_BEGIN(bn_f);
        int on = lay_block(k, v + i, pl, pr, i, syn_pvbar);
        BN1_END(BN_FX0 + 2u * k, bn_f);
        BN1_END(BN_SPLITFX_LY, bn_f);
        ta = syn_t() - ta;
        syn_tl[k] += ta;
        syn_tc[0] += ta;
        for (j = 0; j < CTL; j++) {
            uint32_t q = (syn_hrd + i + j) & (2u * SYN_LAT - 1u);
            if (on) {
                int32_t xl = pg == 1024 ? pl[j] : (pl[j] * pg) >> 10, xr = pg == 1024 ? pr[j] : (pr[j] * pg) >> 10;
                syn_hr[0][q] += gl == pg ? xl : (pl[j] * gl) >> 10;   /* (PAN; the send as before it) */
                syn_hr[1][q] += gr == pg ? xr : (pr[j] * gr) >> 10;
                syn_hr[2][q] += ((xl + xr) * s) >> 8;
            } else {
                int32_t x = pg == 1024 ? v[i + j] : (v[i + j] * pg) >> 10;
                syn_hr[0][q] += gl == pg ? x : (v[i + j] * gl) >> 10;
                syn_hr[1][q] += gr == pg ? x : (v[i + j] * gr) >> 10;
                syn_hr[2][q] += (x * s) >> 7;
            }
        }
    }
    ly_view_swap(k, &syn_pvw);                               /* (back: the live ones) */
    BN1_END(BN_SPLITFX, bn_s);
}

/* the parts the second core takes, by their measured time: the lighter core each in turn, heaviest first, this one
 * starting with l0 (the plate's, DRUM's); *mx the busier core's */
YH_RAM __attribute__((noinline)) static uint32_t syn_greedy(uint32_t done, uint32_t l0, uint32_t l1, uint32_t *mx)
{
    uint32_t k, mask = 0;
    for (;;) {
        uint32_t b = NTRK, w;
        for (k = 0; k < NTRK; k++)
            if (!(done >> k & 1u) && (b == NTRK || syn_wk[k] + syn_wl[k] > syn_wk[b] + syn_wl[b]))
                b = k;
        if (b == NTRK)
            break;
        done |= 1u << b;
        w = syn_wk[b] + syn_wl[b] + 1u;
        if (l1 <= l0) {
            mask |= 1u << b;
            l1 += w;
        } else
            l0 += w;
    }
    *mx = l0 > l1 ? l0 : l1;
    return mask;
}

/* whether part k may be split: no ENGINE CHAOS, nor any way for its next layers to start it (a target, a floor, a
 * knob's route; the live settings and, for the part split now, those its next layers run on), as syn_chaos (its
 * voices, on the other core) reads what the layers' glide writes */
static int syn_splittable(uint32_t k)
{
    if (syn_ch_on[k] || ly[k].c[SYN_LY_CHAOS] > 0.0f || ly_tgt[k][SYN_LY_CHAOS] > 0.0f ||
        ly_floor[k][SYN_LY_CHAOS] > 0.0f || ly_rk[k][SYN_LY_CHAOS])
        return 0;
    return k != syn_pvk || (syn_pvw.tgt[SYN_LY_CHAOS] <= 0.0f && syn_pvw.flo[SYN_LY_CHAOS] <= 0.0f &&
                            !syn_pvw.rk[SYN_LY_CHAOS]);
}

/* the second core's parts, and *sp the part split (NTRK none): split when the busier core's time drops by an eighth
 * (kept while it drops at all); only on whole chunks (n SYN_LAT) */
static uint32_t syn_plan(uint32_t n, uint32_t *sp)
{
    uint32_t k, done = 0, l0 = syn_wp + syn_wo[0], m0, m1, mx0, mx1, b = NTRK;
    for (k = 0; k < NTRK; k++)
        if (syn_is_drum(&trk[k]) || ENGINES[trk[k].engine] == &ENG_DRUM) {
            done |= 1u << k;
            l0 += syn_wk[k] + syn_wl[k];
        }
    m0 = syn_greedy(done, l0, syn_wo[1], &mx0);
    *sp = NTRK;
    if (n != SYN_LAT)
        return m0;
    for (k = 0; k < NTRK; k++)
        if (!(done >> k & 1u) && syn_splittable(k) && (b == NTRK || syn_wk[k] + syn_wl[k] > syn_wk[b] + syn_wl[b]))
            b = k;
    if (b == NTRK)
        return m0;
    m1 = syn_greedy(done | 1u << b, l0 + syn_wl[b], syn_wo[1] + syn_wk[b], &mx1);
    if (mx1 + (b == syn_pvk ? 0u : mx0 >> 3) < mx0) {
        *sp = b;
        return m1;
    }
    return m0;
}

/* the times of the chunk just rendered into the weights: the mean of the last two chunks' (2026-11-27: up at once and
 * down 1/16 a chunk before, which held a part heavy for ~20 chunks after its notes thinned; the mean balanced better,
 * WALL on the host S1 -4 %, S2 -7 %, S2D -6 %, S3 -10 %, interleaved A/B; CPU-LEDGER) */
static uint32_t syn_smooth(uint32_t w, volatile uint32_t *t)
{
    uint32_t v = *t;
    *t = 0;
    return (w + v) >> 1;
}

/* The plate's input is the send a chunk late (SYN_RVD: 5.8 ms more before the tail, unheard), so this core runs the
 * plate while the second renders its parts, not after (2026-11-24: the CPU, one part playing on the second core) */
#define SYN_RVD 256u                                         /* (SYN_MAXN's 256 before: kept, the plate as it was) */
#define SYN_RVN 512u                                         /* (the send's ring: a power of 2, >= SYN_RVD + a chunk) */
#define SYN_PL_SLEEP 44100u                                  /* the plate sleeps after 1 s of no send and its tail .. */
#define SYN_PL_FLOOR 1.0e-4f                                 /* .. under this (x wet x 32768: 2 of the mix's Q15, -84 dB;
                                                              * the plate's own lines are 16 bits) */
static float syn_rv[SYN_RVN];
static uint32_t syn_rvw;

/* the notes for the gem's shaping (ly_note), queued: this chunk's (syn_lnq), the split part's held a chunk (syn_lnd),
 * a part leaving the split's (syn_lnl: after its last split chunk's layers) */
typedef struct {
    uint8_t n, part[24], note[24], vel[24], on[24];
} syn_lnq_t;
static syn_lnq_t syn_lnq, syn_lnd[2], syn_lnl;
static uint32_t syn_lndi;                                    /* (syn_lnd[syn_lndi]: this chunk's split notes) */
static void syn_ln_put(syn_lnq_t *q, uint32_t part, uint32_t note, uint32_t vel, int on)
{
    if (q->n >= sizeof q->part) {                            /* (full: now, a little early) */
        ly_note(part, note, vel, on);
        return;
    }
    q->part[q->n] = (uint8_t)part;
    q->note[q->n] = (uint8_t)note;
    q->vel[q->n] = (uint8_t)vel;
    q->on[q->n++] = (uint8_t)on;
}
static void syn_ln_run(syn_lnq_t *q)
{
    uint32_t i;
    for (i = 0; i < q->n; i++)
        ly_note(q->part[i], q->note[i], q->vel[i], q->on[i]);
    q->n = 0;
}

static void render_chunk(int32_t *lr, uint32_t n, int32_t g1)
{
    static float fin[SYN_MAXN], wl[SYN_MAXN], wr[SYN_MAXN];
    int32_t *dry = syn_sum[0][0], *dryr = syn_sum[0][1], *snd = syn_sum[0][2];
    int32_t g0 = syn_gain;
    float wet = syn_wet * 32768.0f;
    const uint32_t pe = syn_pvk;                             /* the part whose voices wait for their layers (NTRK none) */
    BN1_BEGIN(bn_c);
    BN1_BEGIN(bn_pl);
    uint32_t j, sp = NTRK, m1 = YH_FAR(plat_cpu2_on)() ? syn_plan(n, &sp) : 0u;
    int on2;
    if (pe < NTRK && pe != sp)                               /* (leaving the split: here, after its last layers) */
        m1 &= ~(1u << pe);
    {                                                        /* this chunk's notes: the split part's held, a part
                                                              * leaving it's after its layers, the rest now (before the
                                                              * second core starts) */
        syn_lnq_t *d = &syn_lnd[syn_lndi];
        for (j = 0; j < syn_lnq.n; j++) {
            const uint32_t p = syn_lnq.part[j];
            if (p == sp || (p == pe && pe != sp))
                syn_ln_put(p == sp ? d : &syn_lnl, p, syn_lnq.note[j], syn_lnq.vel[j], syn_lnq.on[j]);
            else
                ly_note(p, syn_lnq.note[j], syn_lnq.vel[j], syn_lnq.on[j]);
        }
        syn_lnq.n = 0;
    }
    YH_FAR(ly_pat_plan)(pe, pe < NTRK ? &syn_pvw : 0);               /* (the pattern buffers: before either core's layers) */
    BN1_END(BN_PLAN, bn_pl);
#if CHRYS_BENCH
    syn_bn_job = 0;
#endif
    on2 = (m1 || sp < NTRK) && YH_FAR(plat_cpu2_run)(parts_job, sp << 24 | m1 << 16 | n);
#if CHRYS_BENCH
    const uint64_t bn_p0 = bn_tsc();                         /* (the host ran the job inline, above) */
#endif
    const uint32_t tw0 = syn_t();                            /* (this core's time in parallel from here) */
    if (pe < NTRK) {                                         /* the split part's layers, the chunk before's */
        syn_ln_run(&syn_lnd[syn_lndi ^ 1u]);
        split_fx(pe);
        syn_ln_run(&syn_lnl);
    }
    parts_into(0u, ~m1 & ~(sp < NTRK ? 1u << sp : 0u) & ((1u << NTRK) - 1u), n);
    {
        static uint32_t quiet;                               /* the plate asleep: samples of no send and no tail */
        uint32_t t0, t0p = syn_t();
        BN1_BEGIN(bn_r);
        float any = 0.0f, pk = 0.0f;
        for (j = 0; j < n; j++) {                            /* (the mono send into both of the plate's inputs, which it
                                                             * sums: as the shootout fed it, tools/shootout) */
            fin[j] = syn_rv[(syn_rvw - SYN_RVD + j) & (SYN_RVN - 1u)];
            any += fin[j] < 0.0f ? -fin[j] : fin[j];
        }
        static uint8_t first = 1;                            /* (power-on's first chunk: its time is before the
                                                             * mix's first, a chunk late (syn_hr); the plate starts on
                                                             * the next, as it did before the delay) */
        if (any > 0.0f)
            quiet = 0;
        if (first) {
            first = 0;
            memset(wl, 0, n * sizeof wl[0]);
            memset(wr, 0, n * sizeof wr[0]);
        } else if (quiet < SYN_PL_SLEEP) {
            YH_FAR(mi_reverb_process)(fin, fin, wl, wr, n);
            for (j = 0; j < n; j++) {
                float a = wl[j] < 0.0f ? -wl[j] : wl[j], b = wr[j] < 0.0f ? -wr[j] : wr[j];
                pk = a > pk ? a : pk;
                pk = b > pk ? b : pk;
            }
            quiet = any > 0.0f || pk > SYN_PL_FLOOR ? 0u : quiet + n;
        } else {                                             /* (asleep: what is left in it, under -84 dB, kept) */
            memset(wl, 0, n * sizeof wl[0]);
            memset(wr, 0, n * sizeof wr[0]);
        }
        t0 = syn_t();
        syn_tp += t0 - t0p;
        syn_tc[0] += t0 - t0p;
        syn_tw[0] += t0 - tw0;
        BN1_END(BN_PLATE, bn_r);
    }
#if CHRYS_BENCH
    {
        const uint64_t p0 = bn_tsc() - bn_p0;
        if (on2 && syn_bn_job > p0)
            bn_cyc[0][BN_WAIT] += syn_bn_job - p0;           /* (no count: no timer's cost to take off) */
    }
#endif
    if ((m1 || sp < NTRK) && (!on2 || YH_FAR(plat_cpu2_wait)() != 0)) {
        parts_into(1u, m1, n);                               /* (it did not take them, or dropped them: here) */
        if (sp < NTRK)
            split_voices(sp);
    }
    BN1_BEGIN(bn_m);
    if (sp < NTRK) {                                         /* (the settings they were rendered on, for their layers) */
        ly_view_take(sp, &syn_pvw);
        syn_pvs = syn_send[sp];
        syn_pvg = YH_FAR(pg_mul_ram)(syn_pgain[sp], syn_trim[sp]);
    }
    syn_pvk = sp;                                            /* (the voices just rendered: their layers next chunk) */
    syn_pvi ^= sp < NTRK ? 1u : 0u;
    syn_pvbar = ly_bar;
    syn_lndi ^= 1u;
    syn_lnd[syn_lndi].n = 0;
    if (m1) {
        for (j = 0; j < n; j++) {
            dry[j] += syn_sum[1][0][j];
            dryr[j] += syn_sum[1][1][j];
            snd[j] += syn_sum[1][2][j];
        }
    }
    for (j = 0; j < NTRK; j++) {                             /* this chunk's times into the weights */
        syn_wk[j] = syn_smooth(syn_wk[j], &syn_tk[j]);
        syn_wl[j] = syn_smooth(syn_wl[j], &syn_tl[j]);
    }
    syn_wp = syn_smooth(syn_wp, &syn_tp);
    for (j = 0; j < 2u; j++) {                               /* (the cores' own: their time less the counted) */
        const uint32_t w = syn_tw[j], c = syn_tc[j];
        syn_tw[j] = w > c ? w - c : 0u;
        syn_tc[j] = 0;
        syn_wo[j] = syn_smooth(syn_wo[j], &syn_tw[j]);
    }
    {                                                        /* the metronome's tick: a ringing sine, ~8 ms, dry */
        static float c1, c2, y1, y2;
        uint32_t rq = syn_click_req;
        if (rq) {
            syn_click_req = 0;
            c1 = rq == 2u ? 1.91390f : 1.94898f;             /* 2 r cos(w): 2 kHz on the bar's first, 1.5 kHz */
            c2 = -0.99434f;                                  /* -r^2: r = e^(-1 / (8 ms x 44.1 kHz)) */
            y1 = rq == 2u ? 2800.0f : 1700.0f;               /* (A sin w: some -21 / -26 dB of full scale) */
            y2 = 0.0f;
        }
        if (y1 > 0.5f || y1 < -0.5f || y2 > 0.5f || y2 < -0.5f)
            for (j = 0; j < n; j++) {
                float y = c1 * y1 + c2 * y2;
                y2 = y1;
                y1 = y;
                dry[j] += (int32_t)y;
                dryr[j] += (int32_t)y;
            }
    }
    for (j = 0; j < n; j++) {                                /* the mix a chunk late (syn_hr): this chunk's sums in, the
                                                              * chunk SYN_LAT before out (the split part's layers in it) */
        const uint32_t w = (syn_hrd + SYN_LAT + j) & (2u * SYN_LAT - 1u), r = (syn_hrd + j) & (2u * SYN_LAT - 1u);
        syn_hr[0][w] += dry[j];
        syn_hr[1][w] += dryr[j];
        syn_hr[2][w] += snd[j];
        dry[j] = syn_hr[0][r];
        dryr[j] = syn_hr[1][r];
        snd[j] = syn_hr[2][r];
        syn_hr[0][r] = syn_hr[1][r] = syn_hr[2][r] = 0;
    }
    syn_hrd = (syn_hrd + n) & (2u * SYN_LAT - 1u);
    for (j = 0; j < n; j++)                                  /* (this chunk's send, for the plate a chunk on) */
        syn_rv[(syn_rvw + j) & (SYN_RVN - 1u)] = (float)snd[j] * (1.0f / 32768.0f);
    syn_rvw = (syn_rvw + n) & (SYN_RVN - 1u);
    for (j = 0; j < n; j++) {                                /* dry + tail, halved into the soft clip (tanh: one voice
                                                             * near its linear part, a chord rounded off), MASTER
                                                             * ramped over the chunk, to 24 bits */
        int32_t g = g0 + (g1 - g0) * (int32_t)(j + 1u) / (int32_t)n;
        int32_t l = dry[j] + (int32_t)(wl[j] * wet);
        int32_t r = dryr[j] + (int32_t)(wr[j] * wet);
        if (syn_colour == SYN_TAPE) {                        /* tape: tanh at its linear level, the highs rounded */
            static int32_t tl, tr;
            tl += ((softclip(clamp(l, -65536, 65536)) * 7 / 8) - tl) * 5 >> 3;
            tr += ((softclip(clamp(r, -65536, 65536)) * 7 / 8) - tr) * 5 >> 3;
            l = tl;
            r = tr;
        } else if (syn_colour == SYN_DRIVE) {                /* drive: into tanh twice as hard */
            l = softclip(clamp(l * 2, -65536, 65536)) * 5 / 8;
            r = softclip(clamp(r * 2, -65536, 65536)) * 5 / 8;
        } else {
            l = softclip(l >> 1);
            r = softclip(r >> 1);
        }
        lr[2u * j] = l * g >> 4;                             /* Q15 x Q12 >> 4 = 2^23 at full (2^27: in 32 bits) */
        lr[2u * j + 1u] = r * g >> 4;
    }
    syn_gain = g1;
    BN1_END(BN_MIX, bn_m);
    BN1_END(BN_CHUNK, bn_c);
}

/* ---------------------------------------------------------------------------------------- the load guard --- */
/* (2026-11-24, the user's: four parts may play heavy; a voice let go before the audio breaks) Yehnah's audio.c guard;
 * CHRYSALITH renders through base, not audio.c: app_render times each half (synth_load). voice.c's budget from the
 * render's share of its time: over 65 %, load_tight (a new note takes a tail under -50 dB, if any, instead of adding
 * to them), off after 16 halves under 60 %. The second core's 12 voices (voice_headroom) only after 16 halves under
 * 50 %, back to 8 over 65 % (nothing cut for it: a new note takes a voice). Two halves in a row over 80 %, or one over
 * base's 90 % (app_overload): a voice fades (~6 ms, voice_kill) as the next half starts: the quietest released tail,
 * else the oldest held voice that is not a part's bass or lead (a latched chord's last) */
#define SYN_TIGHT_ON 65u
#define SYN_TIGHT_OFF 60u
#define SYN_ROOM 50u
#define SYN_SHED 80u
static volatile uint8_t syn_shed_req;
static uint8_t syn_shed_over, syn_tight_calm, syn_room_calm;
static uint32_t syn_shed_count;                              /* voices the guard faded since power-on */
static uint32_t syn_shed0;                                   /* (its count at GLO MENU's CPU STATS reset) */
void synth_load_stats(uint32_t *peak, uint32_t *cut)         /* (GLO: the readout, 2026-11-26, the user's) */
{
    *peak = load_diag.peak;
    *cut = syn_shed_count - syn_shed0;
}
void synth_load_reset(void)
{
    load_diag.peak = 0;
    syn_shed0 = syn_shed_count;
}

#if CHRYS_DEVBENCH
static volatile uint32_t syn_dbg_pc;                           /* (the bench shows the last half's load) */
#endif
void synth_load(uint32_t ticks, uint32_t frames)
{
    const uint32_t T = frames * (24u * 10000000u / 44100u) / 10u;   /* the half's time: plat_ticks24's (24 a us) */
    uint32_t pc;
    if (!T)
        return;
    ticks = ticks > 4000000u ? 4000000u : ticks;             /* (x 100: no wrap) */
    pc = ticks * 100u / T;                                   /* % of the half */
    if (!YH_FAR(plat_cpu2_on)() || pc > SYN_TIGHT_ON) {
        voice_headroom = 0;
        syn_room_calm = 0;
    } else if (!voice_headroom) {
        syn_room_calm = pc < SYN_ROOM ? (uint8_t)(syn_room_calm + 1u) : 0u;
        if (syn_room_calm >= 16u)
            voice_headroom = 1;
    }
    if (pc > SYN_TIGHT_ON) {
        load_tight = 1;
        syn_tight_calm = 0;
    } else if (load_tight && pc < SYN_TIGHT_OFF && ++syn_tight_calm >= 16u) {
        load_tight = 0;
    }
    {                                                        /* (2026-12-10) the cost budget is what the load leaves: this half's voices plus the room under 70 % (a unit is ~1.6 %, 0.55 a % to be safe), at least 16 */
        uint32_t c = voices_cost() + (pc < 70u ? (70u - pc) * 11u / 20u : 0u);
        cap_dyn = c < 16u ? 16u : c;
    }
    syn_shed_over = (uint8_t)(syn_shed_over << 1 | (pc > SYN_SHED));
    if ((syn_shed_over & 3u) == 3u)
        syn_shed_req = 1;
    if (pc > load_diag.peak)
        load_diag.peak = pc;
#if CHRYS_DEVBENCH
    syn_dbg_pc = pc;
#endif
}

void synth_overload(void)
{
    syn_shed_req = 1;
}

__attribute__((noinline)) static void syn_shed(void)        /* (Yehnah's audio.c shed_voice; XIP: rare) */
{
    uint32_t p, i;
    voice_t *best = 0;
    const track_t *bt = 0;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++) {
            voice_t *v = &trk[p].v[i];
            if (v->active && !v->gate && v->stage != 4u && (!best || v->env < best->env))
                best = v;
        }
    if (!best)
        for (p = 0; p < NPART; p++) {
            const track_t *t = &trk[p];
            uint32_t mode = trk_vmode(t), low = voice_poly((int)mode) ? lowest_held(t) : 0u;
            for (i = 0; i < NVOICE; i++) {
                voice_t *v = &trk[p].v[i];
                if (v->active && v->gate && v->stage != 4u &&
                    ((voice_poly((int)mode) && i != low) || (!voice_poly((int)mode) && i > 0u)) &&
                    (!best || v->age + (voice_latched(t, v) ? 0x40000000u : 0u) <
                                  best->age + (voice_latched(bt, best) ? 0x40000000u : 0u))) {
                    best = v;
                    bt = t;
                }
            }
        }
    if (best) {
        voice_kill(best);
        syn_shed_count++;
        load_diag.shed = syn_shed_count;
    }
}

#if CHRYS_DEVBENCH
#include "bench_dev.c"                                    /* (the device's cost table: tools/bench/devbench.sh) */
#endif

YH_RAM void synth_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    int32_t g1 = (int32_t)(master_q12 > 4096u ? 4096u : master_q12);
    uint32_t i;
#if CHRYS_DEVBENCH
    if (syn_bench_hold) {                                    /* (the cost table running: silence) */
        memset(lr, 0, 2u * n * sizeof lr[0]);
        return;
    }
#endif
    BN1_BEGIN(bn_e);
    BN1_SAMPLES(n);
    if (syn_shed_req) {                                      /* (the load guard) */
        syn_shed_req = 0;
        YH_FAR(syn_shed)();
    }
    while (syn_ev_r != syn_ev_w) {                           /* the events since the last block */
        const syn_ev_t *ev = &syn_ev[syn_ev_r % SYN_NEV];
        track_t *t = &trk[ev->part];
        const int ev_on = ev->type == EV_ON || ev->type == EV_ONP;
        if (ev_on || ev->type == EV_OFF)                    /* (the gem's shaping reads the notes: layers.c; render_chunk
                                                              * hands them on, the split part's a chunk late) */
            syn_ln_put(&syn_lnq, ev->part, ev->note, ev->vel, ev_on);
        if (ev_on && syn_is_drum(t))
            drum_hit(t, ev->note, ev->vel);
        else if (ev_on) {
            voice_plate = ev->type == EV_ONP;
            trk_note_on(t, ev->note, ev->vel);
            voice_plate = 0;
        }
        else if (ev->type == EV_OFF) {
            if (!syn_is_drum(t))                             /* (a hit is let go by itself) */
                trk_note_off(t, ev->note);
        } else if (ev->type == EV_GLIDE) {                   /* (CHORD GLIDE: a held note slides to the next chord's) */
            if (!syn_is_drum(t)) {
                syn_ln_put(&syn_lnq, ev->part, ev->note, 0, 0);
                syn_ln_put(&syn_lnq, ev->part, ev->vel & 127u, 100, 1);
                YH_FAR(trk_glide1)(t, ev->note, ev->vel & 127u, ev->vel >> 7);
            }
        } else if (ev->type == EV_LOAD) {                    /* (seq.c's panic on a load: the held notes onto a new
                                                              * engine, the rest let go, fading on the old values) */
            uint8_t hn[4], hv[4];
            uint32_t hc = t->eng_req != t->engine ? xf_held(t, hn, hv) : 0u, h;
            trk_all_off(t);
            for (h = 0; h < hc; h++) {
                t->xp_note[h] = hn[h];
                t->xp_vel[h] = hv[h];
            }
            t->xp_n = (uint8_t)hc;
            trk_fade_out(t);
        } else
            trk_all_off(t);
        syn_ev_r++;
    }
    BN1_END(BN_EVENTS, bn_e);
    for (i = 0; i < n; i += SYN_MAXN) {                      /* (the platform's blocks: APP_BLOCK, 256) */
        uint32_t m = n - i < SYN_MAXN ? n - i : SYN_MAXN;
        m -= m % CTL;
        if (!m)
            break;
        render_chunk(lr + 2u * i, m, g1);
    }
}

#if CHRYS_BENCH
#include "bench_syn.c"                                   /* (the CPU bench: tools/bench) */
#endif
