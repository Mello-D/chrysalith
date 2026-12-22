/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH, build steps 1 to 4 (docs/DESIGN.md §12): the playable core, the track model, DRUM. Four tracks, each with a
 * ROLE (CHORDS with Yehnah's HARP layout; BASS and LEAD, whose keys offer the notes that work over the current chord:
 * crystal/tiers.c; DRUMS, at most one, DRUM's kits on keys of its own: ui/play.c drums_down), an
 * INSTRUMENT with a preset (inst/: FM6 first) and a CRYSTAL (crystal/crystal.c), which decides what the four controls
 * LATTICE AGE PURITY HEAT move: the crystal's routes make a verb vector, the instrument turns its verbs into the
 * synth's calls, the role's playing aids (echoes, twin, voicing, strum, timing, gate, drift, grains) are played here.
 * REC and PLAY as Yehnah's (seq/seq.c). The panel as Yehnah's (ui/play.c).
 *
 * This file: the state, the tracks' sounding (live keys, MIDI in, the sequencer's hooks), the settings and the
 * platform's contract; ui/play.c the panel and the screen. One unity build with the platform (device/unity.c,
 * host/plat_host.c): the .c files below are included. */
#include "fastmath.h"
#include "synth/synth.h"
#include "crystal/tiers.h"
#include "seq/seq.h"
#include "crystal/crystal.h"
#include "inst/inst.h"
#include "crystal/tiers.c"
#include "crystal/crystal.c"
#include "crystal/guitar.c"
_Static_assert((int)CR_NLAYERS == (int)SYN_NLAYERS, "crystal.h's layers are synth.h's");
_Static_assert((int)L_CHAOS == (int)SYN_LY_CHAOS && (int)L_PATTERN == (int)SYN_LY_PATTERN &&
                   (int)L_RESLEN == (int)SYN_LY_RESLEN,
               "the layers in synth.h's order");
#include "inst/inst.c"
#include "seq/seq.c"
#include "res/res.c"

#define NT 4u
static const char *const ROLE_NAME[CR_NROLES] = {"CHORDS", "BASS", "LEAD", "DRUMS", "GUITAR"};
static const char *const KM_NAME[CR_NKMODES] = {"WHITE", "LIGHT", "GUIDE", "RUN"};
static const char *const COLOUR_NAME[SYN_NCOLOURS] = {"CLEAN", "TAPE", "DRIVE"};
static const uint8_t ROLE_VOICES[CR_NROLES] = {6, 2, 3, 8, 6};   /* each role's voices at most (DESIGN.md §8; DRUMS
                                                                * the kit's lanes) */
/* power-on (§2; the user, 2026-11-29: an electric piano, a plucked kalimba, a smooth bass): CHORDS DIGITAL's RHODES
 * CALCITE, BASS OMNI's SOFT BASS AMETHYST GEODE, LEAD KALIMBA's KALIMBA BLACK OPAL; DRUMS DRUM's SMPL STUDIO KIT
 * OBSIDIAN (until 2026-11-29 FM6's TINE EP, ROUND BASS, FM KALIMBA) */
static const uint8_t INST0[NT] = {IN_ALLOY, IN_OMNI, IN_KALIMBA, IN_DRUM};
static const char *const PRESET0[NT] = {"SUPER KEYS", "SOFT BASS", "KALIMBA", "STUDIO KIT"};
static const char *const DRUM_KIT0 = "STUDIO KIT";
static const uint8_t CRYSTAL0[NT] = {CRY_CALCITE, CRY_AMETHYST, CRY_OPAL, CRY_OBSIDIAN};
#define TEMPO0 90u

#define SET_MAGIC 0x4B595245u            /* "CRYK" (2026-11-29: PAN, SOLO): the settings record; another
                                          * magic loads defaults */
typedef struct {
    uint32_t magic;
    uint8_t sel;                         /* the selected track (the keys play it) */
    uint8_t chord_set, root;             /* CHORDS: the set (synth_nchord_sets) and ROOT (0 = C) */
    uint8_t ble_off;                     /* Bluetooth switched off (REC layer) */
    uint8_t role[NT];                    /* CR_CHORDS .. CR_DRUMS (at most one DRUMS) */
    uint8_t inst[NT], preset[NT];        /* the instrument (INSTS) and its preset */
    uint8_t crystal[NT];                 /* CR_CRYSTALS */
    uint8_t picked;                      /* a bit a track: its crystal picked (else the preset's suggestion) */
    uint8_t fx[NT][CR_NK];               /* AGE's and IMPURITY's effects (crystal.h CR_FX, each from its own list: §1.5),
                                          * the gem's two when it is picked */
    int8_t oct[NT];                      /* each track's octave, -2 .. +2 (DRUMS: -3 .. +3, the style) */
    uint8_t kmode[NT];                   /* BASS / LEAD: CR_WHITE, CR_LIGHT, CR_GUIDE, CR_RUN */
    int8_t base[NT];                     /* BASS / LEAD: the base note moved, semitones -12 .. +12 */
    int8_t send[NT];                     /* TRACK's SPACE: the reverb send moved, -64 .. +63 */
    uint8_t ctl[NT][CR_NCTL];            /* PATTERN 0..CR_STEPS (a choice, 0 off), AGE IMPURITY 0..127 (0: the preset) */
    uint8_t arp[NT][8];                  /* ARP: each track's arp (synth_part_arp's order: MODE RATE OCT GATE SWING PROB
                                          * HOLD ORDER), the preset's when it is chosen, then the ARP page's */
    uint16_t arp_of[NT];                 /* .. the preset it was taken from ((instrument << 8 | preset) + 1)  */
    uint8_t tempo, swing, shuffle, click, countin, recmode;
    uint8_t rec_follow;                  /* 1: an armed REC moves with the track selected; 0 (default): it switches off */
    uint8_t mute, solo;                  /* MIXER, TRACKS: the muted tracks, the soloed ones, a bit each (a solo: the
                                          * tracks not soloed silent) */
    int8_t pan[NT];                      /* MIXER's PAN: -64 left .. 0 .. +63 right */
    int8_t level[NT];                    /* MIXER: each track's level in dB, 0 = as designed; LVL_OFF silent */
    uint8_t size, tone, colour;          /* SPACE: the plate's size and tone (0..127), the master colour */
    int8_t master;                       /* SPACE: MASTER in dB, MASTER_MIN .. 0 */
    uint16_t seed[NT];                   /* each track's dice (NEW SEED throws another, step 9) */
    uint8_t leds_dn;                     /* GLO's LEDS (Yehnah's 0 .. 5): 5 less it (0: 5, the default) */
    uint8_t vel_fixed, vel_level;        /* GLO's KEYS: the keys' velocity as played (0) or fixed at vel_level 1..127 */
    int8_t vel_curve;                    /* .. as played: the curve, -5 .. +5 (0 as measured; + harder to reach 127) */
    uint8_t gtr[NT][3];                  /* GUITAR: the strum mode, the repeat division, the humanity % (guitar.c GS_) */
    uint8_t playmode;                    /* GLO's PLAY MODE (the user, 2026-11-29): PM_CHORD (CHORDS the harp, BASS and
                                          * LEAD the chord's notes) or PM_KEYS (every pitched track a plain keyboard) */
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */
#define ROLE(tr) (set.role[(tr) % NT])
enum { PM_CHORD, PM_KEYS, PM_N };
#define INST(tr) (INSTS[set.inst[(tr) % NT] % IN_N])
#define CRYSTAL(tr) (&CR_CRYSTALS[set.crystal[(tr) % NT] % CR_NCRYSTALS])
#define LVL_MIN (-30)
#define LVL_MAX 6
#define LVL_OFF (LVL_MIN - 1)            /* turned below LVL_MIN: silent */
#define MASTER_MIN (-30)
static void int_text(int32_t v, char *b);
static void text_cat(char *d, const char *s);

static int32_t drums_track(int32_t except)   /* the DRUMS track (another than except), -1 none */
{
    uint32_t tr;
    for (tr = 0; tr < NT; tr++)
        if ((int32_t)tr != except && set.role[tr] == CR_DRUMS)
            return (int32_t)tr;
    return -1;
}

/* DRUM on the DRUMS track, and only there */
static int inst_fits(uint32_t role, uint32_t inst) { return (role == CR_DRUMS) == (inst == IN_DRUM); }
/* CHORDS and GUITAR play chords: a preset that sounds one note at a time doesn't fit them */
static int pst_fits(uint32_t role, uint32_t inst, uint32_t preset)
{
    return !CR_CHORDY(role) || !synth_preset_mono(INSTS[inst % IN_N]->engine, preset);
}
static uint32_t inst_next(uint32_t tr, uint32_t inst, int32_t e)   /* the next instrument that fits, e +-1 */
{
    uint32_t i;
    for (i = 0; i < IN_N; i++) {
        inst = (uint32_t)((((int32_t)inst + e) % (int32_t)IN_N + (int32_t)IN_N) % (int32_t)IN_N);
        if (inst_fits(set.role[tr % NT], inst))
            break;
    }
    return inst;
}

/* ------------------------------------------------------------------------------- the harmony (main loop) --- */
static uint16_t h_scale;                 /* the set's scale (cr_scale) */
static uint32_t cur_chord;               /* the current chord's ID: the last one struck, live or played back */
static uint32_t map_chord;               /* .. the one the bass and lead keys follow (a step early in playback) */
static uint8_t h_tier[2][12];            /* BASS's and LEAD's tiers over it */
static uint8_t h_tierb[2][12];           /* .. and the ones the black keys choose their notes by (LEAD's tensions as passing notes) */
static cr_keymap_t h_map[NT];            /* each BASS and LEAD track's keys */
static uint8_t h_dirty = 1;              /* the maps to rebuild */

static uint32_t chord_id(uint32_t k) { return (uint32_t)set.chord_set * SYN_CHORDS_A_SET + k % SYN_CHORDS_A_SET; }
static uint32_t tier_role(uint32_t tr) { return ROLE(tr) == CR_BASSR ? CR_BASS : CR_LEAD; }
static int follows(uint32_t tr) { return ROLE(tr) == CR_BASSR || ROLE(tr) == CR_LEADR; }
static int plain_keys(uint32_t tr) { return set.playmode == PM_KEYS && ROLE(tr) != CR_DRUMS; }   /* KEYS: a keyboard */

static void chord_info_on(uint32_t id, uint32_t root, cr_chord_t *c)   /* (id: a chord ID, its voicing left out) */
{
    uint8_t nt[6];
    uint32_t i, n = synth_chord_notes(SQ_ID(id), root, nt);
    c->pcs = 0;
    for (i = 0; i < n; i++)
        c->pcs |= (uint16_t)(1u << nt[i] % 12u);
    c->root = (uint8_t)synth_chord_root(SQ_ID(id), root);
    c->bass = (uint8_t)(n ? nt[0] % 12u : c->root);
}
static void chord_info(uint32_t id, cr_chord_t *c) { chord_info_on(id, set.root, c); }

static void harmony_scale(void)          /* the set's scale in ROOT; the maps to follow */
{
    cr_chord_t c[SYN_CHORDS_A_SET];
    uint32_t k;
    for (k = 0; k < SYN_CHORDS_A_SET; k++)
        chord_info(chord_id(k), &c[k]);
    h_scale = cr_scale(c, SYN_CHORDS_A_SET);
    h_dirty = 1;
}
static void harmony_set(void)            /* a new set or ROOT: its scale; chord 1 current */
{
    harmony_scale();
    cur_chord = map_chord = chord_id(0);
}

/* a BASS or LEAD track's base: E1 / C4 for WHITE, F1 / F3 for key 0 of LIGHT and GUIDE, moved by OCT and BASE */
static int32_t white_base(uint32_t tr) { return (ROLE(tr) == CR_BASSR ? 28 : 60) + 12 * set.oct[tr] + set.base[tr]; }
static int32_t chrom_base(uint32_t tr) { return (ROLE(tr) == CR_BASSR ? 29 : 53) + 12 * set.oct[tr] + set.base[tr]; }

static void harmony_maps(void)
{
    cr_chord_t c;
    uint32_t r, tr;
    h_dirty = 0;
    chord_info(map_chord, &c);
    for (r = 0; r < 2u; r++)
        cr_tiers(r, &c, h_scale, h_tier[r]);
    memcpy(h_tierb, h_tier, sizeof h_tierb);
    for (r = 0; r < 12u; r++)                         /* LEAD's black keys: the scale notes that are not chord tones, its tensions too (as BASS's) */
        if (h_tierb[CR_LEAD][r] == CR_T2 && !(c.pcs >> r & 1u))
            h_tierb[CR_LEAD][r] = CR_T3;
    for (tr = 0; tr < NT; tr++)
        if (follows(tr) && set.kmode[tr] == CR_RUN)
            cr_keymap_run(h_tier[tier_role(tr)], h_tierb[tier_role(tr)], ROLE(tr) == CR_BASSR ? c.bass : c.root, white_base(tr), &h_map[tr]);
        else if (follows(tr))
            cr_keymap(set.kmode[tr], white_base(tr), chrom_base(tr), h_tier[tier_role(tr)], h_tierb[tier_role(tr)], &h_map[tr]);
}

/* a pattern's hash (the songs' "unchanged since saved") */
static uint32_t pat_sig(const sq_pat_t *p)
{
    uint32_t h = 2166136261u ^ p->n ^ (uint32_t)p->steps << 16, i;
    for (i = 0; i < p->n; i++) {
        const sq_ev_t *e = &p->ev[i];
        h = (h ^ e->at) * 16777619u;
        h = (h ^ e->len) * 16777619u;
        h = (h ^ e->val) * 16777619u;
        h = (h ^ (uint32_t)(e->kind & 0x7Fu) << 8 ^ e->vel) * 16777619u;
    }
    for (i = 0; i < SQ_NSP; i++) {                       /* (the spiced events: a slot let go is all zero) */
        const sq_sp_t *s = &p->sp[i];
        h = (h ^ ((uint32_t)s->fl | (uint32_t)s->prob << 8 | (uint32_t)s->comp << 16 | (uint32_t)s->carg << 24)) * 16777619u;
        h = (h ^ ((uint32_t)s->comp2 | (uint32_t)s->carg2 << 8)) * 16777619u;
    }
    return h;
}

/* ------------------------------------------------------------------- what the controls ask (main loop) --- */
/* a track's layers and playing aids, from its crystal's vector */
typedef struct {
    float lay[SYN_NLAYERS];              /* the layers on top of the instrument, 0 .. 1 (synth/layers.c) */
    uint8_t recq;                        /* REC Q while this track records, 100 .. 50 */
    uint8_t human_ms;                    /* playback humanised: notes up to this late (QUANT below) */
    uint8_t human_vel;                   /* .. and their velocities moved up to this per cent */
    uint8_t strum_ms;                    /* CHORDS: a chord's notes spread this far .. */
    int8_t strum_dir;                    /* .. up (1) or down (-1); 2: either, by the dice, chord by chord */
    int8_t voicing;                      /* CHORDS: -1 close (the top note down), 0 as the set has it, 1 open, 2 wide */
    uint8_t voice_dice;                  /* CHORDS: each chord its own voicing, by the dice (VOICING's HEAT, §1.3c) */
    uint8_t harm_dice;                   /* CHORDS: each chord its HARMONY (root down, top up, both) by the dice (HEAT) */
    uint8_t voice_lo, voice_hi;          /* .. the lowest note an octave down too; the top one an octave up */
    uint8_t echoes;                      /* echoes of a played note, 0 none */
    uint8_t echo_chance;                 /* .. each one's chance to sound, 0..255 (its die fixed) */
    uint16_t echo_ticks;                 /* .. their grid in the sequencer's ticks (48 a 1/16) */
    int8_t echo_skew;                    /* .. TRICLINIC's: every other one late by this many ticks */
    uint8_t echo_pat;                    /* .. their pattern (REPEAT PATTERN): 0 climbing through the good notes, 1
                                          * climbing, 2 falling, 3 up then down, 4 octaves, 5 fifths, 6 the chord, 7 any */
    uint8_t arp_pat, arp_more;           /* NOTE REPEATS as an arp (a preset's, arp.c): the pattern chosen (1..7, 0 none),
                                          * the octaves the REPEATS amount adds */
    uint8_t twin, twin2;                 /* BASS / LEAD: the twins' velocities 0..127, 0 none */
    int8_t twin_iv, twin2_iv;            /* .. their intervals in semitones (a 4th or 5th moved to a good note) */
    uint16_t gate_ms;                    /* notes cut after this long, 0 not */
    float drift_cents;                   /* slow drift's depth */
    uint8_t grains, grain_chance;        /* the grains of a played note, each one's chance */
    int8_t grain_iv;                     /* .. where they start, semitones from the note (12; §1.3c's tone moves it) */
    uint8_t grain_ticks, grain_hot;      /* .. their spacing in ticks (24; AGE's grid), HEAT: louder, climbing wider */
    uint8_t ghost, ratchet, flam;        /* DRUMS on playback: a hit's chance (0..255) of a ghost after it, of a
                                          * ratchet (x4 above 192), of a flam */
    int8_t groove;                       /* DRUMS: the off 1/16s moved, per cent of a step (+ late, - early) */
    uint8_t dr_grid, dr_lane, dr_hot;    /* DRUMS' aids, the gem's (§1.3c): only on steps of this grid (0 all), only
                                          * the low (1) or high (2) lanes, hot (ratchets x4, a second ghost) */
    cr_hidden_t hid;                     /* order and strain (generation) */
    uint8_t modes[SYN_NMODES];           /* the layers' modes (synth_layer_modes) */
} tr_sound_t;
static tr_sound_t snd[NT];
static float vec[NT][CR_NVERBS];         /* each track's layers and aids (the host's checks) */
static float tune_bend[NT];              /* CHORDS' bend keys, in cents (the drift is added) */
static void mix_apply(uint32_t tr);
static float trem_g = 1.0f;                       /* the TREMOLO key's gain on the selected track (1 off) */
static uint32_t trem_tr;

static int32_t rnd(float x) { return (int32_t)(x < 0.0f ? x - 0.5f : x + 0.5f); }
static float fabs_(float x) { return x < 0.0f ? -x : x; }
static float fmax_(float a, float b) { return a > b ? a : b; }
static float fmin_(float a, float b) { return a < b ? a : b; }

/* HARMONY's intervals (K1's seven); CHORD VOICING's seven: {voicing, lowest down, top up}; on BASS and LEAD (no chords)
 * the voicing is a second voice instead: these intervals [guess] */
static const int8_t HARMONY_IV[8] = {0, -12, -7, 5, 7, 12, 19, 24};
static const int8_t VOICE_OF[8][3] = {{0, 0, 0}, {-1, 0, 0}, {1, 0, 0}, {2, 0, 0}, {-1, 1, 0}, {1, 1, 0}, {2, 0, 1}, {2, 1, 1}};
static const int8_t VOICE_TWIN[8] = {0, 0, 12, 19, -12, -12, 24, -24};

/* an aid's character (DESIGN §1.3c): the knobs holding it (any of vm's aids: a bit each from A_REPEATS; an aid the
 * role turns into another, both), weighted by their amounts; neutral where none says */
static float aid_chm(uint32_t tr, const cr_shape_t *sh, uint32_t vm, uint32_t p, float neutral);
static float aid_ch(uint32_t tr, const cr_shape_t *sh, uint32_t verb, uint32_t p, float neutral)
{
    return aid_chm(tr, sh, 1u << (verb - A_REPEATS), p, neutral);
}
static float aid_chm(uint32_t tr, const cr_shape_t *sh, uint32_t vm, uint32_t p, float neutral)
{
    float sw = 0.0f, sv = 0.0f;
    uint32_t i, j;
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    static int off = -1;                                   /* (the host: CHRYS_SHAPE_OFF, the plain effect to compare
                                                            * against: tools/renders/gem_fx_charts.py) */
    if (off < 0)
        off = getenv("CHRYS_SHAPE_OFF") != 0;
    if (off)
        return neutral;
#endif
    for (i = 0; i < CR_NK; i++) {
        const cr_fx_t *f = &CR_FX[set.fx[tr][i] % CR_NFX];
        int has = 0;
        for (j = 0; j < CR_NROUTE; j++)
            has |= f->route[j].amount && f->route[j].verb >= A_REPEATS && f->route[j].verb < M_DELAY &&
                   (vm >> (f->route[j].verb - A_REPEATS) & 1u);
        if (!has || sh->x[i] <= 0.0f || sh->ch[i][p] < -999.0f)
            continue;
        sw += sh->x[i];
        sv += sh->x[i] * sh->ch[i][p];
    }
    return sw > 0.0f ? sv / sw : neutral;
}

/* the gem's shape on an aid now (B): the knobs holding any of vm's aids (a bit each from A_REPEATS), their gem gains
 * (layers.c synth_gem_gain) weighted by amount; 1 where none holds it. Read at each note, so an aid pulses, builds or
 * swells with the gem's own shape */
static float aid_gain(uint32_t tr, uint32_t vm)
{
    float sw = 0.0f, sv = 0.0f;
    uint32_t i, j;
    for (i = 0; i < CR_NK; i++) {
        const cr_fx_t *f = &CR_FX[set.fx[tr][i] % CR_NFX];
        const float x = (float)set.ctl[tr][i + 1u] * (1.0f / 127.0f);
        int has = 0;
        for (j = 0; j < CR_NROUTE; j++)
            has |= f->route[j].amount && f->route[j].verb >= A_REPEATS && f->route[j].verb < M_DELAY &&
                   (vm >> (f->route[j].verb - A_REPEATS) & 1u);
        if (!has || x <= 0.0f)
            continue;
        sw += x;
        sv += x * synth_gem_gain(tr, i);
    }
    return sw > 0.0f ? sv / sw : 1.0f;
}
#define AIDG(a) (1u << ((a) - A_REPEATS))

static float gate_tone(float t)                            /* NOTE LENGTH's IMPURITY: dark longer, bright shorter,
                                                            * between: a little shorter; 0.5 as it was */
{
    return t == 0.5f ? 1.0f : t < 0.45f ? 1.8f : t > 0.55f ? 0.5f : 0.7f;
}

static void aids(uint32_t tr, const float *v, tr_sound_t *s, const cr_shape_t *sh)
{
    uint32_t role = ROLE(tr), vm = (uint32_t)v[M_VOICING], hm = (uint32_t)v[M_HARMONY];
    float e = v[A_REPEATS], q = v[A_LOOSE];
    if (e > 0.02f) {                                       /* note repeats: the crystal growing around a played note */
        const float gt_ = aid_ch(tr, sh, A_REPEATS, CH_TIME, 0.0f);   /* (§1.5: spaced by the gem's timing; the tone
                                                              * dark fewer, bright more; past half skewed) */
        const float et = aid_ch(tr, sh, A_REPEATS, CH_TONE, 0.5f);
        s->echoes = (uint8_t)clamp(1 + rnd(4.0f * e * (0.5f + et)), 1, role == CR_BASSR ? 2 : 6);
        s->echo_chance = (uint8_t)clamp(rnd(140.0f + 115.0f * e + 300.0f * aid_ch(tr, sh, A_REPEATS, CH_FEED, 0.0f)), 0, 255);
        s->echo_ticks = (uint16_t)(gt_ > 0.0f ? clamp(rnd(48.0f * gt_), 12, 768) : 96);   /* (48 a 1/16; free: 96) */
        {
            const float ef_ = aid_ch(tr, sh, A_REPEATS, CH_FEED, 0.0f);   /* (HEAT: every other one half a 1/16 late
                                                            * and more) */
            s->echo_skew = (int8_t)clamp((gt_ < 0.0f ? 12 : 0) +
                                         (ef_ > 0.0f ? rnd(24.0f + 120.0f * ef_) : 0), 0, 60);
        }
        s->echo_pat = (uint8_t)v[M_REPEAT];
        if (!s->echo_pat && et != 0.5f)                    /* (IMPURITY: dark climbing down, bright in octaves up) */
            s->echo_pat = (uint8_t)(et < 0.45f ? 2u : et > 0.55f ? 4u : 5u);
        s->arp_more = (uint8_t)clamp(rnd(2.0f * e), 0, 2);
    }
    s->arp_pat = (uint8_t)clamp((int32_t)v[M_REPEAT], 0, 7);
    (void)hm;
    if (!CR_CHORDY(role) && role != CR_DRUMS && synth_part_mono(tr)) {   /* a mono preset: one note at a time, so the
                                                            * notes HARMONY and VOICING add are the octaver's */
        float h = v[A_HARMONY], w = v[A_VOICING];
        /* (§1.3c: the octaver's character from HARMONY's and VOICING's knobs: AGE heavy the sub, light the octave up;
         * IMPURITY dark the sub, bright up; HEAT both, louder) */
        const uint32_t om = 1u << (A_HARMONY - A_REPEATS) | 1u << (A_VOICING - A_REPEATS);
        const float oa = aid_chm(tr, sh, om, CH_HOLD, -1.0f), ot = aid_chm(tr, sh, om, CH_TONE, 0.5f);
        const float oh = 1.0f + 2.0f * aid_chm(tr, sh, om, CH_FEED, 0.0f);
        float sub = h, up = fmax_(h > 0.5f ? 1.2f * (h - 0.5f) : 0.0f, w), a = h > w ? h : w;
        if (oa >= 0.0f) {                                  /* (AGE: heavy the sub, light the octave up and half the
                                                            * sub) */
            sub = oa >= 0.5f ? a : 0.5f * a;
            up = oa >= 0.5f ? 0.25f * a : a;
        }
        if (ot != 0.5f) {                                  /* (IMPURITY: dark the sub alone, bright the octave up and
                                                            * half the sub) */
            sub = ot < 0.5f ? a : 0.5f * a;
            up = ot < 0.5f ? 0.0f : a;
        }
        if (oh > 1.0f)                                     /* (HEAT: both, full) */
            sub = up = a;
        s->lay[L_SUBOCT] = fmin_(1.0f, sub);
        s->lay[L_OCTUP] = fmin_(1.0f, up);
    } else if (v[A_HARMONY] > 0.02f) {                     /* HARMONY + SUB (PYRITE's AGE) */
        float h = v[A_HARMONY];
        if (CR_CHORDY(role)) {                           /* the root an octave down; from half way the top up */
            const float ht = aid_ch(tr, sh, A_HARMONY, CH_TONE, 0.5f);   /* (§1.3c: dark the root down only, bright
                                                            * the top up only, at once) */
            const float ha = aid_ch(tr, sh, A_HARMONY, CH_HOLD, -1.0f), hh = aid_ch(tr, sh, A_HARMONY, CH_FEED, 0.0f);
            s->voice_lo = (uint8_t)(ht <= 0.6f);
            s->voice_hi = (uint8_t)(ht > 0.6f || (ht >= 0.4f && h > 0.5f));
            if (ha >= 0.0f) {                              /* (AGE: a heavy gem the root down, a light one the top
                                                            * up) */
                s->voice_lo = (uint8_t)(ha >= 0.5f);
                s->voice_hi = (uint8_t)(ha < 0.5f);
            }
            s->harm_dice = (uint8_t)(hh > 0.0f);          /* (HEAT: each chord the root down, the top up or both, by
                                                            * the dice) */
        } else {                                           /* an octave below, growing; from half way a fifth above */
            s->twin = (uint8_t)rnd(30.0f + 85.0f * h);
            const float ht = aid_ch(tr, sh, A_HARMONY, CH_TONE, 0.5f);   /* (§1.3c: dark down, bright up) */
            s->twin_iv = (int8_t)(ht > 0.6f && role == CR_LEADR ? 12 : -12);
            if (aid_ch(tr, sh, A_HARMONY, CH_TIME, 0.0f) != 0.0f) {   /* (AGE: the interval the gem's system's:
                                                            * CUBIC an octave up, HEXAGONAL a fourth down, TRIGONAL a
                                                            * fifth down, TETRAGONAL an octave up, ORTHORHOMBIC a fifth
                                                            * up, MONOCLINIC a sixth down, TRICLINIC a tritone, glass a
                                                            * minor third down: never the plain octave down; BASS within
                                                            * an octave) */
                static const int8_t SYS_IV[CR_NZONES] = {12, -5, -7, 12, 7, -9, 6, -3, 7, 7, 7};
                int32_t iv = SYS_IV[CRYSTAL(tr)->sys % CR_NZONES];
                if (role == CR_BASSR)
                    iv = iv > 12 ? iv - 12 : iv < -12 ? iv + 12 : iv;
                s->twin_iv = (int8_t)iv;
            }
            if (h > 0.5f && role == CR_LEADR) {            /* (BASS: two voices, the note and one twin) */
                s->twin2 = (uint8_t)rnd(20.0f + 140.0f * (h - 0.5f));
                s->twin2_iv = (int8_t)(ht > 0.6f ? 19 : ht < 0.4f ? -5 : 7);
            }
            {                                              /* (HEAT: louder twins; LEAD a fifth above too) */
                const float hh = aid_ch(tr, sh, A_HARMONY, CH_FEED, 0.0f);
                if (hh > 0.0f) {
                    s->twin = (uint8_t)clamp(rnd((float)s->twin * (1.0f + 2.0f * hh)), 0, 127);
                    if (role == CR_LEADR && !s->twin2) {
                        s->twin2 = (uint8_t)clamp(rnd(400.0f * hh), 0, 127);
                        s->twin2_iv = 7;
                    }
                }
            }
        }
    }
    if (v[A_VOICING] > 0.02f && (CR_CHORDY(role) || !synth_part_mono(tr))) {   /* VOICING (TOURMALINE's AGE): CHORDS open, wide, then the
                                                            * low and high notes out; BASS, LEAD an octave up, a fifth */
        float w = v[A_VOICING];
        if (CR_CHORDY(role)) {
            static const uint8_t VS[5] = {2, 3, 5, 6, 7};  /* OPEN WIDE OPEN+LOW WIDE+HIGH SPREAD (VOICE_OF's) */
            const float vt = aid_ch(tr, sh, A_VOICING, CH_TONE, 0.5f);   /* (§1.3c: dark closer, bright wider) */
            vm = vt < 0.4f ? (w < 0.5f ? 2u : 5u)          /* (§1.3c: dark OPEN then OPEN + LOW, bright WIDE, then OPEN
                                                            * with the top up (WIDE + HIGH sounded as SPREAD); else as it
                                                            * was, to SPREAD) */
                 : vt > 0.6f ? (w < 0.5f ? 3u : 2u) : VS[(uint32_t)clamp((int32_t)(w * 5.0f), 0, 4)];
            if (vt > 0.6f && w >= 0.5f)
                s->voice_hi = 1;
            if (aid_ch(tr, sh, A_VOICING, CH_TIME, 0.0f) != 0.0f && w >= 0.25f) {   /* (AGE: the gem system's voicing:
                                                            * CUBIC open, HEXAGONAL wide, TRIGONAL open + low,
                                                            * TETRAGONAL close, ORTHORHOMBIC wide + high, MONOCLINIC
                                                            * close + low, TRICLINIC spread, glass close) */
                static const uint8_t SYS_VM[CR_NZONES] = {2, 3, 5, 1, 3, 4, 7, 1, 7, 7, 7};   /* (WIDE + HIGH sounds
                                                            * as SPREAD, the plain top: ORTHORHOMBIC WIDE) */
                vm = SYS_VM[CRYSTAL(tr)->sys % CR_NZONES];
            }
            s->voice_dice = (uint8_t)(aid_ch(tr, sh, A_VOICING, CH_FEED, 0.0f) > 0.0f);   /* (HEAT: each chord its own
                                                            * voicing, by the dice) */
        } else if (!s->twin) {
            s->twin = (uint8_t)rnd(35.0f + 75.0f * w);
            const float vt = aid_ch(tr, sh, A_VOICING, CH_TONE, 0.5f);
            s->twin_iv = (int8_t)(vt < 0.4f ? -12 : 12);
            if (aid_ch(tr, sh, A_VOICING, CH_TIME, 0.0f) != 0.0f) {   /* (AGE: the system's interval, upward: CUBIC
                                                            * two octaves, HEXAGONAL a fourth, TRIGONAL a fifth,
                                                            * TETRAGONAL and ORTHORHOMBIC a twelfth, MONOCLINIC a sixth,
                                                            * TRICLINIC a tritone, glass a minor third: never the plain
                                                            * octave) */
                static const int8_t SYS_UP[CR_NZONES] = {24, 5, 7, 19, 19, 9, 6, 3, 7, 7, 7};
                s->twin_iv = SYS_UP[CRYSTAL(tr)->sys % CR_NZONES];
            }
            if (w > 0.5f && !s->twin2 && role == CR_LEADR) {
                s->twin2 = (uint8_t)rnd(20.0f + 120.0f * (w - 0.5f));
                s->twin2_iv = (int8_t)(vt < 0.4f ? -5 : vt > 0.6f ? 24 : 19);   /* (bright: two octaves up) */
            }
            if (aid_ch(tr, sh, A_VOICING, CH_FEED, 0.0f) > 0.0f && role == CR_LEADR) {   /* (HEAT: an octave down
                                                            * as well as up, louder) */
                s->twin2 = (uint8_t)clamp(rnd(30.0f + 400.0f * aid_ch(tr, sh, A_VOICING, CH_FEED, 0.0f)), 0, 127);
                s->twin2_iv = -12;
            }
        }
    }
    if (vm && CR_CHORDY(role)) {                         /* the voicing */
        s->voicing = VOICE_OF[vm % 8u][0];
        s->voice_lo = (uint8_t)(s->voice_lo | VOICE_OF[vm % 8u][1]);
        s->voice_hi = (uint8_t)(s->voice_hi | VOICE_OF[vm % 8u][2]);
    }
    s->strum_ms = (uint8_t)rnd(45.0f * v[A_STRUM]);
    {                                                      /* (§1.3c: AGE the spread an eighth of the gem's grid
                                                            * step: ~30 .. 125 ms; glass free) */
        const float st_ = aid_ch(tr, sh, A_STRUM, CH_TIME, 0.0f);
        if (s->strum_ms && st_ != 0.0f)
            s->strum_ms = (uint8_t)clamp(rnd((float)s->strum_ms / 45.0f *
                                             (st_ > 0.0f ? st_ * 0.125f * 15000.0f / (float)(set.tempo ? set.tempo : 90u)
                                                         : -st_ * 0.125f)), 1, 255);
    }
    {                                                      /* (§1.3c: dark down; bright up, twice as quick; between:
                                                            * either by the dice) */
        const float st_t = aid_ch(tr, sh, A_STRUM, CH_TONE, 0.5f);
        s->strum_dir = (int8_t)(st_t < 0.45f ? -1 : st_t > 0.55f || st_t == 0.5f ? 1 : 2);
        if (st_t > 0.55f)
            s->strum_ms = (uint8_t)(s->strum_ms / 2u ? s->strum_ms / 2u : s->strum_ms);
    }
    if (aid_ch(tr, sh, A_STRUM, CH_FEED, 0.0f) > 0.0f) {   /* (HEAT: up or down by the dice, chord by chord, wider) */
        s->strum_dir = 2;
        s->strum_ms = (uint8_t)clamp(rnd((float)s->strum_ms * (1.0f + 3.0f * aid_ch(tr, sh, A_STRUM, CH_FEED, 0.0f))), 0, 255);
    }
    s->recq = (uint8_t)rnd(100.0f - 50.0f * q);
    {                                                      /* (LOOSE TIMING's; a STRUM BASS or LEAD turns into it:
                                                            * its knobs too) */
        const uint32_t lm = 1u << (A_LOOSE - A_REPEATS) | (!CR_CHORDY(role) ? 1u << (A_STRUM - A_REPEATS) : 0u);
        s->human_ms = (uint8_t)clamp(rnd(90.0f * q * (1.0f + 2.0f * aid_chm(tr, sh, lm, CH_FEED, 0.0f))), 0, 255);
        s->human_ms = (uint8_t)clamp(rnd((float)s->human_ms * (0.5f + 1.5f * aid_chm(tr, sh, lm, CH_HOLD, 0.33f))), 0, 255);
        {                                                  /* (IMPURITY: grit the velocity looser, squared; bright
                                                            * the timing tighter, dark looser) */
            const float ld = aid_chm(tr, sh, lm, CH_DEPTH, 1.0f), lt = aid_chm(tr, sh, lm, CH_TONE, 0.5f);
            s->human_vel = (uint8_t)clamp(rnd(35.0f * q * ld * ld), 0, 127);
            s->human_ms = (uint8_t)clamp(rnd((float)s->human_ms * (1.5f - lt)), 0, 255);
        }
    }   /* (§1.3c: AGE
                                                            * lazier on the heavy gems, IMPURITY the velocity) */
    s->gate_ms = (uint16_t)(v[A_GATE] > 0.02f ? rnd((600.0f - 540.0f * v[A_GATE]) * (1.0f - 1.5f * aid_ch(tr, sh, A_GATE, CH_FEED, 0.0f)) *
                                                    gate_tone(aid_ch(tr, sh, A_GATE, CH_TONE, 0.5f))) : 0);   /* (§1.3c:
                                                            * HEAT shorter, IMPURITY dark longer, bright shorter) */
    {                                                      /* .. AGE: the length a step of the gem's grid */
        const float gt = aid_ch(tr, sh, A_GATE, CH_TIME, 0.0f);
        if (s->gate_ms && gt != 0.0f)
            s->gate_ms = (uint16_t)clamp(rnd(gt > 0.0f ? 0.5f * gt * 15000.0f / (float)(set.tempo ? set.tempo : 90u)
                                                       : -0.5f * gt), 20, 2000);
    }
    s->drift_cents = 14.0f * v[A_DRIFT] * (1.0f + 3.0f * aid_ch(tr, sh, A_DRIFT, CH_FEED, 0.0f)) *
                     aid_ch(tr, sh, A_DRIFT, CH_DEPTH, 1.0f) * (0.6f + 1.2f * aid_ch(tr, sh, A_DRIFT, CH_HOLD, 0.33f));
    if (role == CR_DRUMS) {                                /* DRUMS' aids, by chance on playback [guess] */
        /* (§1.3c: each from the effects that become it: AGE the heavy gems busier, IMPURITY bright and gritty busier,
         * HEAT busier still; SWING: dark late, bright early) */
#define DRM(a) (1u << ((a) - A_REPEATS))
        static const uint32_t DSRC[4] = {DRM(A_GHOST) | DRM(A_REPEATS) | DRM(A_SCATTER), DRM(A_RATCHET) | DRM(A_HARMONY),
                                         DRM(A_FLAM) | DRM(A_VOICING) | DRM(A_STRUM), DRM(A_SWING) | DRM(A_DRIFT)};
        float dk[4];
        uint32_t di;
        for (di = 0; di < 4u; di++)
            dk[di] = (0.6f + 1.2f * aid_chm(tr, sh, DSRC[di], CH_HOLD, 0.33f)) *
                     (0.5f + aid_chm(tr, sh, DSRC[di], CH_TONE, 0.5f)) * aid_chm(tr, sh, DSRC[di], CH_DEPTH, 1.0f) *
                     (1.0f + 3.0f * aid_chm(tr, sh, DSRC[di], CH_FEED, 0.0f));
        s->ghost = (uint8_t)clamp(rnd(200.0f * v[A_GHOST] * dk[0]), 0, 255);
        s->ratchet = (uint8_t)clamp(rnd(255.0f * v[A_RATCHET] * dk[1]), 0, 255);
        s->flam = (uint8_t)clamp(rnd(180.0f * v[A_FLAM] * dk[2]), 0, 255);
        s->groove = (int8_t)clamp(rnd(33.0f * v[A_SWING] * dk[3] * (aid_chm(tr, sh, DSRC[3], CH_TONE, 0.5f) > 0.6f ? -1.0f : 1.0f)),
                                  -60, 60);
        {                                                  /* (where, not how often: at full they are at their most) */
            const uint32_t all = DSRC[0] | DSRC[1] | DSRC[2] | DSRC[3];
            const float dt = aid_chm(tr, sh, all, CH_TIME, 0.0f), dn = aid_chm(tr, sh, all, CH_TONE, 0.5f);
            s->dr_grid = (uint8_t)(dt > 0.0f ? clamp(rnd(dt), 2, 8) : dt < 0.0f ? 3u : 0u);
            s->dr_lane = (uint8_t)(dn == 0.5f ? 0u : dn < 0.45f ? 1u : dn > 0.55f ? 2u : 3u);   /* (3: the middle) */
            s->dr_hot = (uint8_t)(aid_chm(tr, sh, all, CH_FEED, 0.0f) > 0.0f);
        }
#undef DRM
    }
    if (v[A_SCATTER] > 0.02f) {
        s->grains = (uint8_t)clamp(2 + rnd(6.0f * v[A_SCATTER] * aid_ch(tr, sh, A_SCATTER, CH_RATE, 1.0f)), 2, 8);
        s->grain_chance = (uint8_t)clamp(rnd((110.0f + 145.0f * v[A_SCATTER]) * aid_ch(tr, sh, A_SCATTER, CH_DEPTH, 1.0f) +
                                             300.0f * aid_ch(tr, sh, A_SCATTER, CH_FEED, 0.0f)), 0, 255);
        {                                                  /* (§1.3c: IMPURITY dark the spray below, bright higher) */
            const float gt = aid_ch(tr, sh, A_SCATTER, CH_TONE, 0.5f);
            const float ga = aid_ch(tr, sh, A_SCATTER, CH_TIME, 0.0f);   /* (AGE: spaced an eighth of the gem's
                                                            * grid step x 4: CUBIC a 1/16, MONOCLINIC a 1/48 ..; glass
                                                            * 40) */
            s->grain_iv = (int8_t)(gt < 0.4f ? -12 : gt > 0.6f ? 24 : 12);
            s->grain_ticks = (uint8_t)(ga > 0.0f ? clamp(rnd(12.0f * ga), 12, 96) : ga < 0.0f ? 40u : 0u);
            s->grain_hot = (uint8_t)(aid_ch(tr, sh, A_SCATTER, CH_FEED, 0.0f) > 0.0f);
        }
    }
}

static int16_t pre_arp[NT][8];               /* each track's preset's arp (synth_part_arp) */
static void arp_set(uint32_t tr, const uint8_t *p, uint32_t pat, uint32_t more);   /* (arp.c) */

static void ctl_apply_all(void)          /* the controls (and the chord's tension) into every track's sound */
{
    cr_chord_t c, home;
    cr_shape_t sh;
    float tau, u[NT], base[SYN_NLAYERS];
    uint32_t tr, f, i;
    chord_info(cur_chord, &c);
    chord_info(chord_id(0), &home);
    tau = cr_tension(c.pcs, home.pcs);
    for (tr = 0; tr < NT; tr++)
        u[tr] = (float)set.ctl[tr][2] * (1.0f / 127.0f);   /* each one's impurity, before bleed */
    for (tr = 0; tr < NT; tr++) {
        tr_sound_t *s = &snd[tr];
        float nb = (tr > 0 ? u[tr - 1] : 0.0f) + (tr + 1 < NT ? u[tr + 1] : 0.0f), bleed;
        cr_dev_t dd;
        cr_dev(set.ctl[tr], &dd);
        bleed = 0.125f * nb;                               /* bleed (§5): a cloudy track clouds its neighbours */
        dd.p = dd.p + bleed > 1.0f ? 1.0f : dd.p + bleed;
        memset(s, 0, sizeof *s);
        cr_hidden(&dd, tau, 0.15f * nb, &s->hid);
        cr_verbs(set.crystal[tr], set.fx[tr], set.ctl[tr], bleed, ROLE(tr), vec[tr], &sh);
        memcpy(s->lay, vec[tr], sizeof s->lay);
        for (i = 0; i < SYN_NMODES; i++)                   /* (M_DELAY .. M_CHORUS: the layers' modes, in order) */
            s->modes[i] = (uint8_t)vec[tr][M_DELAY + i];
        s->lay[L_SUBOCT] = s->lay[L_OCTUP] = 0.0f;         /* (OCTAVE's sub is a knob's, shaped; the octaver's own
                                                            * from HARMONY and VOICING, aids) */
        aids(tr, vec[tr], s, &sh);
        for (i = 0; i < SYN_NLAYERS; i++)                  /* the layers no knob shapes: the pattern, the octaver */
            base[i] = i == L_PATTERN || i == L_SUBOCT || i == L_OCTUP ? s->lay[i] : 0.0f;
        f = plat_lock();
        synth_layers(tr, base);
        synth_layer_shape(tr, set.crystal[tr], sh.w, sh.x, sh.ch);
        synth_layer_modes(tr, s->modes);
        synth_voice_cap(tr, ROLE_VOICES[ROLE(tr)] + (s->twin != 0) + (s->twin2 != 0));   /* (the twins: voices of their own) */
        synth_send(tr, set.send[tr]);
        plat_unlock(f);
        arp_set(tr, set.arp[tr], s->arp_pat, s->arp_more);
        mix_apply(tr);
    }
}

/* ------------------------------------------------------------------------------------------ sounding --- */
/* the synth's events come from the main loop (the keys) and the audio interrupt (MIDI in, the sequencer): the lock
 * keeps them from interleaving (synth.h); inside the interrupt it costs nothing */
static volatile int32_t last_note = -1;      /* the last note a key sounded (shown, the host's checks), -1 released */

/* the pending notes: an echo's on and off, a strummed or humanised note, a gate's cut. Added under plat_lock, played
 * by the audio interrupt (app_render) when due */
enum { PD_STRUM = 1, PD_ECHO, PD_OFF };
#define NPEND 96u
typedef struct { uint32_t due; uint8_t tr, note, vel, kind; } pend_t;
static pend_t pend[NPEND];
static volatile uint32_t pend_n, app_clock;  /* (app_clock: samples rendered) */

static void pend_add(uint32_t tr, uint32_t note, uint32_t vel, uint32_t kind, uint32_t delay)
{
    uint32_t f = plat_lock();
    if (pend_n < NPEND) {
        pend_t *p = &pend[pend_n++];
        p->due = app_clock + delay;
        p->tr = (uint8_t)tr;
        p->note = (uint8_t)note;
        p->vel = (uint8_t)vel;
        p->kind = (uint8_t)kind;
    }
    plat_unlock(f);
}

static void pend_cancel(uint32_t tr, uint32_t note)   /* (under plat_lock) a note let go: its later start never */
{
    uint32_t i = 0;
    while (i < pend_n)
        if (pend[i].kind == PD_STRUM && pend[i].tr == tr && pend[i].note == note)
            pend[i] = pend[--pend_n];
        else
            i++;
}

static void pend_cancel_off(uint32_t tr, uint32_t note)   /* (under plat_lock) a note struck again: a late release of it never */
{
    uint32_t i = 0;
    while (i < pend_n)
        if (pend[i].kind == PD_OFF && pend[i].tr == tr && pend[i].note == note)
            pend[i] = pend[--pend_n];
        else
            i++;
}

static uint32_t ms_samples(uint32_t ms) { return ms * 441u / 10u; }
static uint32_t ticks_samples(uint32_t t) { return t * sq_tick_len >> 8; }   /* (32 bits: t < 1000 here) */

/* the notes for the lattice page (ui/view.c: its ripples): written as a note starts (the audio interrupt too), read by
 * the main loop */
static volatile uint32_t vw_ev_n[NT];
static volatile uint8_t vw_ev_note[NT][8], vw_ev_vel[NT][8];   /* (the last eight: a chord's notes each a ripple) */
static void vw_ev(uint32_t tr, uint32_t note, uint32_t vel)
{
    uint32_t n = vw_ev_n[tr % NT];
    vw_ev_note[tr % NT][n & 7u] = (uint8_t)note;
    vw_ev_vel[tr % NT][n & 7u] = (uint8_t)vel;
    vw_ev_n[tr % NT] = n + 1u;
}

#include "arp.c"                          /* NOTE REPEATS as an arp, when the preset sets one */

static uint8_t note_plate;                /* (the plate's notes: the part's reserve voice may sound them) */
static void note_start(uint32_t tr, uint32_t note, uint32_t vel)   /* (under plat_lock): one note, its gate */
{
    if (arp_on(tr)) {                         /* (the arp holds it: arp.c plays it) */
        arp_add(tr, note, vel);
        return;
    }
    if (ROLE(tr) == CR_GUITAR)
        pend_cancel_off(tr, note);                /* (a string struck again: its slow release is dropped) */
    if (note_plate)
        synth_plate_on(tr, note, vel ? vel : 1u);
    else
        synth_note_on(tr, note, vel ? vel : 1u);
    vw_ev(tr, note, vel);
    if (snd[tr].gate_ms && pend_n < NPEND) {
        pend_t *p = &pend[pend_n++];
        p->due = app_clock + ms_samples(snd[tr].gate_ms);
        p->tr = (uint8_t)tr;
        p->note = (uint8_t)note;
        p->vel = 0;
        p->kind = PD_OFF;
    }
}

static void notes_on(uint32_t tr, const uint8_t *nt, uint32_t n, uint32_t vel)
{
    uint32_t f = plat_lock(), i;
    for (i = 0; i < n; i++)
        note_start(tr, nt[i], vel);
    plat_unlock(f);
}

static void notes_off(uint32_t tr, const uint8_t *nt, uint32_t n)
{
    uint32_t f = plat_lock(), i;
    for (i = 0; i < n; i++) {
        pend_cancel(tr, nt[i]);                  /* (a strummed note not yet sounded: never) */
        if (arp_on(tr))
            arp_remove(tr, nt[i]);
        else if (ROLE(tr) == CR_GUITAR) {          /* GUITAR: a strummed string rings, its release late */
            pend_cancel_off(tr, nt[i]);
            if (pend_n < NPEND) {
                pend_t *p = &pend[pend_n++];
                p->due = app_clock + ms_samples(GT_RING_MS);
                p->tr = (uint8_t)tr;
                p->note = nt[i];
                p->vel = 0;
                p->kind = PD_OFF;
            } else
                synth_note_off(tr, nt[i]);
        } else
            synth_note_off(tr, nt[i]);
    }
    plat_unlock(f);
}

static void pend_render(void)               /* audio interrupt: what is due */
{
    uint32_t i = 0;
    while (i < pend_n) {
        pend_t p = pend[i];
        if ((int32_t)(p.due - app_clock) > 0) {
            i++;
            continue;
        }
        pend[i] = pend[--pend_n];
        if (p.kind == PD_OFF)
            synth_note_off(p.tr, p.note);
        else if (p.kind == PD_STRUM)
            note_start(p.tr, p.note, p.vel);
        else {                                   /* (an echo; DRUMS' hits all come this way) */
            synth_note_on(p.tr, p.note, p.vel);
            vw_ev(p.tr, ROLE(p.tr) == CR_DRUMS ? (p.note & 128u ? (p.note & 31u) : (p.note & 7u) * 3u) : p.note, p.vel);   /* (a hit: its lane, spread) */
        }
    }
}

/* the good notes over the current chord for a track: CHORDS the chord's tones, BASS and LEAD tiers 1 and 2 */
static int good_pc(uint32_t tr, uint32_t pc, const cr_chord_t *c)
{
    if (CR_CHORDY(ROLE(tr)) || ROLE(tr) == CR_DRUMS)
        return (int)(c->pcs >> pc & 1u);
    return h_tier[tier_role(tr)][pc] == CR_T1 || h_tier[tier_role(tr)][pc] == CR_T2;
}

static int32_t good_above(uint32_t tr, int32_t from, const cr_chord_t *c)   /* the next good note above */
{
    int32_t n;
    for (n = from + 1; n < from + 13; n++)
        if (good_pc(tr, (uint32_t)n % 12u, c))
            return n;
    return from + 12;
}

static int32_t good_below(uint32_t tr, int32_t from, const cr_chord_t *c)   /* the next good note below */
{
    int32_t n;
    for (n = from - 1; n > from - 13 && n > 0; n--)
        if (good_pc(tr, (uint32_t)n % 12u, c))
            return n;
    return from - 12;
}

/* a played note's repeats (§3.3): on the lattice's grid, through the chord's best notes in the REPEAT PATTERN, each one's die
 * fixed (the same playing grows the same echoes); none at the centre. Then its grains: short quiet repeats of the
 * chord's notes an octave up on a 1/32 grid */
static void echoes(uint32_t tr, uint32_t note, uint32_t vel)
{
    const tr_sound_t *s = &snd[tr];
    cr_chord_t c;
    uint32_t k, t = 0;
    int32_t n = (int32_t)note;
    float v = (float)vel;
    const uint32_t gr = (uint32_t)(255.0f * aid_gain(tr, AIDG(A_REPEATS)) + 0.5f);   /* (the gem's shape at this note) */
    const uint32_t gs = (uint32_t)(255.0f * aid_gain(tr, AIDG(A_SCATTER)) + 0.5f);
    if (arp_on(tr))                               /* (NOTE REPEATS is the preset's arp: arp.c) */
        return;
    chord_info(cur_chord, &c);
    for (k = 1; k <= s->echoes; k++) {
        t += s->echo_ticks + (uint32_t)((k & 1u) ? s->echo_skew : 0);
        switch (s->echo_pat) {                             /* REPEAT PATTERN */
        case 2: n = good_below(tr, n, &c); break;
        case 3: n = k <= (s->echoes + 1u) / 2u ? good_above(tr, n, &c) : good_below(tr, n, &c); break;
        case 4: n = (int32_t)note + ((k & 1u) ? 12 : 24); break;
        case 5: n = good_above(tr, n + 6, &c); break;
        case 6:                                            /* the chord's own notes, climbing */
            do
                n++;
            while (!(c.pcs >> (n % 12) & 1u) && n < (int32_t)note + 25);
            break;
        case 7: n = good_above(tr, (int32_t)note - 13 + (int32_t)(cr_die(set.seed[tr], tr, CRS_MELODY, note, k) % 24u), &c); break;
        default: n = good_above(tr, n, &c); break;
        }
        if (n > (int32_t)note + 24)
            n -= 12;
        if (n < (int32_t)note - 24)
            n += 12;
        v *= ROLE(tr) == CR_BASSR ? 0.5f : 0.62f;
        if (n > 127 || n < 0 || v < 6.0f)
            break;
        if (cr_die(set.seed[tr], tr, CRS_RHYTHM, note, k) >= s->echo_chance * gr / 255u)
            continue;
        pend_add(tr, (uint32_t)n, (uint32_t)v, PD_ECHO, ticks_samples(t));
        pend_add(tr, (uint32_t)n, 0, PD_OFF, ticks_samples(t + s->echo_ticks / 2u));
    }
    for (k = 1, n = (int32_t)note + (s->grain_iv ? s->grain_iv : 12); k <= s->grains; k++) {
        uint32_t d = cr_die(set.seed[tr], tr, CRS_RHYTHM, note, 40u + k), up = d % (s->grain_hot ? 5u : 3u);
        const uint32_t gt_ = s->grain_ticks ? s->grain_ticks : 24u;
        while (up--)
            n = good_above(tr, n, &c);
        if (n > (int32_t)note + 30)
            n -= 12;
        if (n > 127 || cr_die(set.seed[tr], tr, CRS_RHYTHM, note, 60u + k) >= s->grain_chance * gs / 255u)
            continue;
        pend_add(tr, (uint32_t)n, vel * (s->grain_hot ? 90u : 40u + d % 40u) / 255u + 4u, PD_ECHO, ticks_samples(gt_ * k));
        pend_add(tr, (uint32_t)n, 0, PD_OFF, ticks_samples(gt_ * k + gt_ * 3u / 4u));
    }
}

/* GUITAR's strum (guitchordi's), the track's mode: DOWN / UP (the strings low to high / high to low), ALT (down, up in
 * turn: step counts the strums), BLOCK (together), BASS+CH (the bass, then the rest together after 3 gaps), UP-DN-UP (the
 * three strokes in 30 .. 120 ms). The span: 50 ms, the STRUM knob widening it (to ~230 ms); string i at i x span / (n - 1),
 * jittered by the humanity; the first string at once, the rest pending */
static uint8_t gt_step[NT], gt_prev[NT][6], gt_prevn[NT];   /* (the chord ringing: a new chord damps its strings) */
static void gt_damp(uint32_t tr, const uint8_t *nt, uint32_t n)
{
    uint32_t i, j, f = plat_lock();
    for (i = 0; i < gt_prevn[tr]; i++) {
        for (j = 0; j < n && nt[j] != gt_prev[tr][i]; j++)
            ;
        if (j < n)
            continue;                                 /* (struck again: it stays) */
        pend_cancel(tr, gt_prev[tr][i]);
        pend_cancel_off(tr, gt_prev[tr][i]);
        if (pend_n < NPEND) {
            pend_t *p = &pend[pend_n++];
            p->due = app_clock + ms_samples(GT_DAMP_MS);
            p->tr = (uint8_t)tr;
            p->note = gt_prev[tr][i];
            p->vel = 0;
            p->kind = PD_OFF;
        }
    }
    for (i = 0; i < n && i < 6u; i++)
        gt_prev[tr][i] = nt[i];
    gt_prevn[tr] = (uint8_t)(n < 6u ? n : 6u);
    plat_unlock(f);
}
static void guitar_strum(uint32_t tr, const uint8_t *nt, uint32_t n, uint32_t vel, uint32_t step)
{
    const tr_sound_t *s = &snd[tr];
    const uint32_t mode = set.gtr[tr][GS_MODE], hum = set.gtr[tr][GS_HUM];
    uint32_t span = (50u + 4u * (uint32_t)((float)s->strum_ms * aid_gain(tr, AIDG(A_STRUM)) + 0.5f)) * 441u / 10u;
    const uint32_t up = mode == GM_UP || (mode == GM_ALT && (step & 1u));
    const uint32_t total = mode == GM_UDU ? 3u * n : n;
    uint32_t i, last = 0;
    gt_damp(tr, nt, n);
    if (mode == GM_UDU)
        span = clamp((int32_t)span, 30 * 441 / 10, 120 * 441 / 10);
    for (i = 0; i < total; i++) {
        uint32_t j, v;
        int32_t at;
        if (mode == GM_UDU)
            j = i / n == 1u ? i % n : n - 1u - i % n;
        else
            j = up ? n - 1u - i : i;
        if (mode == GM_BLOCK)
            at = 0;
        else if (mode == GM_BASSCH)
            at = i && n > 1u ? (int32_t)(3u * span / (n - 1u)) : 0;
        else if (mode == GM_UDU)
            at = (int32_t)(i * span / (total - 1u));
        else
            at = n > 1u ? (int32_t)(i * span / (n - 1u)) : 0;
        v = (uint32_t)clamp(gt_jit_vel(vel, hum), 1, 127);
        if (i && at)
            at += gt_jit_frames(hum);
        if (at < (int32_t)last)                            /* (never earlier than the string before) */
            at = (int32_t)last;
        last = (uint32_t)at;
        if (!at)
            notes_on(tr, nt + j, 1, v);
        else
            pend_add(tr, nt[j], v, PD_STRUM, (uint32_t)at);
    }
    if (s->echoes || s->grains)
        echoes(tr, nt[n - 1u], vel);
}

/* a chord's notes sounded: strummed when the crystal says so (up, or down from the top), else together */
static void chord_sound(uint32_t tr, const uint8_t *nt, uint32_t n, uint32_t vel)
{
    const tr_sound_t *s = &snd[tr];
    uint32_t i, top = 0;
    const uint32_t sm = (uint32_t)((float)s->strum_ms * aid_gain(tr, AIDG(A_STRUM)) + 0.5f);   /* (the gem's shape) */
    if (!n)
        return;
    if (ROLE(tr) == CR_GUITAR) {
        guitar_strum(tr, nt, n, vel, gt_step[tr]++);
        return;
    }
    synth_bend_chord(tr, nt, n);                           /* (BEND: the new chord's lowest and highest note) */
    if (!sm) {
        notes_on(tr, nt, n, vel);
    } else {
        for (i = 0; i < n; i++) {
            const int dn = s->strum_dir == 2 ? (int)(cr_die(set.seed[tr], tr, CRS_RHYTHM, nt[0] + n * 7u, 77) & 1u)
                                             : s->strum_dir < 0;   /* (2: by the dice: HEAT, §1.3c) */
            uint32_t j = dn ? n - 1u - i : i;
            if (!i)
                notes_on(tr, nt + j, 1, vel);
            else
                pend_add(tr, nt[j], vel, PD_STRUM, ms_samples(i * sm) *
                                                       (153u + cr_die(set.seed[tr], tr, CRS_RHYTHM, nt[j], 99)) / 408u);
        }
    }
    for (i = 1; i < n; i++)
        top = nt[i] > nt[top] ? i : top;
    if (s->echoes || s->grains)
        echoes(tr, nt[top], vel);
}

/* a twin: a second note at the crystal's interval, a fifth moved to the nearest good note */
static int32_t twin_note(uint32_t tr, uint32_t note, int32_t iv)
{
    const uint8_t *tier = h_tier[tier_role(tr)];
    int32_t n = (int32_t)note + iv, d;
    if (iv == 7 || iv == -7 || iv == 5 || iv == 19)
        for (d = 0; d < 3; d++) {
            if (n + d < 128 && (tier[(n + d) % 12] == CR_T1 || tier[(n + d) % 12] == CR_T2))
                return n + d;
            if (n - d >= 0 && (tier[(n - d) % 12] == CR_T1 || tier[(n - d) % 12] == CR_T2))
                return n - d;
        }
    return n >= 0 && n < 128 ? n : -1;
}

/* a played note on BASS, LEAD or DRUMS: the note, the twins and the echoes; nt gets what sounded (3 at most) */
static uint32_t note_sound(uint32_t tr, uint32_t note, uint32_t vel, uint8_t *nt)
{
    uint32_t n = 1, w;
    nt[0] = (uint8_t)note;
    notes_on(tr, nt, 1, vel);
    for (w = 0; w < 2u && follows(tr); w++) {
        uint32_t tv = (uint32_t)((float)(w ? snd[tr].twin2 : snd[tr].twin) * aid_gain(tr, AIDG(A_HARMONY) | AIDG(A_VOICING)) + 0.5f);
        int32_t t = tv ? twin_note(tr, note, w ? snd[tr].twin2_iv : snd[tr].twin_iv) : -1;
        if (t >= 0 && t != (int32_t)note && (n < 2u || t != (int32_t)nt[1])) {
            nt[n] = (uint8_t)t;
            notes_on(tr, nt + n, 1, vel * tv / 127u + 1u);
            n++;
        }
    }
    if (snd[tr].echoes || snd[tr].grains)
        echoes(tr, note, vel);
    return n;
}

/* a chord's notes as a CHORDS track sounds it: on ROOT, moved by its octave, voiced by its crystal (close: the top
 * note down an octave; open: the second note up an octave; wide: the root down one too, and the fourth up) */
static uint32_t chord_notes(uint32_t tr, uint32_t id, uint8_t *nt)
{
    synth_bend_root(synth_chord_root(SQ_ID(id), set.root));   /* (BEND: the next chord's notes' roles are of its own root) */
    uint32_t i, n = synth_chord_notes(SQ_ID(id), set.root, nt);
    if (ROLE(tr) == CR_GUITAR && n) {                      /* GUITAR: the chord's shape on six strings (guitar.c), OCT
                                                            * the pitch an octave a step */
        uint8_t g[GT_STR];
        const uint32_t gn = gt_voice(nt, n, g);
        if (gn) {
            for (i = 0; i < gn; i++)
                nt[i] = (uint8_t)clamp((int32_t)g[i] + 12 * set.oct[tr], 0, 127);
            return gn;
        }
    }
    int32_t v = snd[tr].voicing;
    uint32_t lo = snd[tr].voice_lo, hi = snd[tr].voice_hi;
    if (snd[tr].voice_dice) {                              /* (VOICING's HEAT: this chord's voicing by the dice) */
        const uint32_t vm = 1u + cr_die(set.seed[tr], tr, CRS_HARMONY, SQ_ID(id), 55) % 7u;
        v = VOICE_OF[vm][0];
        lo = (uint32_t)VOICE_OF[vm][1];
        hi = (uint32_t)VOICE_OF[vm][2];
    }
    if (snd[tr].harm_dice) {                               /* (HARMONY's HEAT: the root down, the top up or both) */
        const uint32_t m = 1u + cr_die(set.seed[tr], tr, CRS_HARMONY, SQ_ID(id), 56) % 3u;
        lo = m & 1u;
        hi = m >> 1;
    }
    for (i = 0; i < n; i++) {
        int32_t x = (int32_t)nt[i] + 12 * set.oct[tr];
        if (v < 0 && i + 1u == n && n >= 3u)
            x -= 12;
        if (v >= 1 && i == 1u && n >= 3u)
            x += 12;
        if (v >= 2 && ((i == 0u && n >= 3u) || i == 3u))
            x += i == 0u ? -12 : 12;
        if (lo && i == 0u && v < 2)
            x -= 12;
        if (hi && i + 1u == n && n >= 3u)
            x += 12;
        nt[i] = (uint8_t)clamp(x, 0, 127);
    }
    const int32_t ex = synth_chord_extra(tr, SQ_ID(id), set.root, nt, n);          /* (TEMPER DYN+TOP: one note over the top; the arrays are six) */
    if (ex >= 0)
        nt[n++] = (uint8_t)ex;
    return n;
}

/* DRUMS (§2.3): a hit as it is recorded: SYN_HIT's note (lane, B side, TOUCH) + 64 x its ratchet (0 none, x2 x4
 * x8) + DR_FILL (a roll into the next beat). Played through the pending notes (at the next block: no more late than a
 * live note's own wait for the render) */
#define DR_FILL 256u
#define DR_KEY SYN_KEY_FLAG                                    /* a key hit (synth.h SYN_KEYHIT): key in bits 0..4, TOUCH in bits 10..11 */
static uint32_t step_samples(void) { return ticks_samples(SQ_TPS); }
static void drum_play(uint32_t tr, uint32_t val, uint32_t vel, uint32_t delay)
{
    uint32_t hit = val & 63u, n = 1u << (val >> 6 & 3u), st = step_samples(), i;
    if (val & DR_KEY)
        hit = SYN_KEYHIT(val & 31u, val >> 10 & 3u);
    if (val & DR_FILL) {                                   /* a roll: 8 over two steps, rising */
        for (i = 0; i < 8u; i++)
            pend_add(tr, hit, (uint32_t)clamp((int32_t)(vel * (45u + 8u * i) / 100u), 1, 127), PD_ECHO,
                     delay + i * st / 4u);
        return;
    }
    for (i = 0; i < n; i++)                                /* a ratchet: n over the step, the later ones softer */
        pend_add(tr, hit, i ? vel * 85u / 100u + 1u : vel, PD_ECHO, delay + i * st / n);
}
/* .. a recorded hit played back, with the crystal's aids: the groove, then each die (fixed to the hit and its step)
 * for a ratchet, a flam, a ghost after it */
static void drum_playback(uint32_t tr, uint32_t val, uint32_t vel, uint32_t delay)
{
    const tr_sound_t *s = &snd[tr];
    int32_t step = seq_step(tr);
    uint32_t a = (uint32_t)(step < 0 ? 0 : step), st = step_samples();
    if (val & DR_KEY) {                                   /* (a key's hit: no aids of the lanes') */
        drum_play(tr, val, vel, delay);
        return;
    }
    if (s->groove && (a & 1u)) {                          /* the off 1/16s */
        int32_t d = (int32_t)st * s->groove / 100;
        delay = d >= 0 ? delay + (uint32_t)d : delay > (uint32_t)-d ? delay - (uint32_t)-d : 0u;
    }
    const int here = (!s->dr_grid || !(a % s->dr_grid)) &&   /* (the gem's: its grid's steps, its lanes) */
                     (!s->dr_lane || (s->dr_lane == 3u ? (val & 7u) - 2u < 4u : (s->dr_lane == 1u) == ((val & 7u) < 4u)));
    if (here && !(val & (DR_FILL | 192u)) && cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 64u + a) < s->ratchet)
        val |= (s->dr_hot || (s->ratchet > 192u && (cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 128u + a) & 1u)) ? 2u : 1u) << 6;
    if (here && !(val & 48u) && cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 192u + a) < s->flam) {
        val |= (uint32_t)SYN_FLAM << 4;
        if (s->dr_hot && !(val & (DR_FILL | 192u)))       /* (hot: a flam rolled) */
            val |= 1u << 6;
    }
    drum_play(tr, val, vel, delay);
    if (here && cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 256u + a) < s->ghost) {   /* a ghost of it a step on (hot:
                                                            * louder, and another two on) */
        pend_add(tr, SYN_HIT(val & 7u, val >> 3 & 1u, SYN_GHOST), vel * (s->dr_hot ? 4u : 3u) / 4u + 1u, PD_ECHO, delay + st);
        if (s->dr_hot)
            pend_add(tr, SYN_HIT(val & 7u, val >> 3 & 1u, SYN_GHOST), vel / 2u + 1u, PD_ECHO, delay + 3u * st);
    }
}

/* the sequencer's hooks (audio interrupt). Playback humanised when the crystal loosens QUANT: each event's notes a
 * little late and their velocity moved, by dice fixed to the event's place */
static volatile uint32_t hk_now_id, hk_map_id, hk_now_n, hk_map_n;   /* chords from playback, and how many */
static volatile uint16_t hk_trk_id[NT];                  /* each CHORDS track's chord sounding from playback (+1; 0 none) */
static volatile uint8_t hk_trk_nt[NT][6], hk_trk_n[NT];  /* .. its notes (the keys' lights: Yehnah's harp_playing) */
static uint32_t song_cut(void);                          /* (song/song.c) the tracks the song's row sits out */
uint32_t seq_hook_on(uint32_t tr, uint32_t kind, uint32_t val, uint32_t vel, int32_t shift, uint8_t *notes)
{
    const tr_sound_t *s = &snd[tr];
    uint32_t n, i;
    const uint32_t hms = (uint32_t)((float)s->human_ms * aid_gain(tr, AIDG(A_LOOSE)) + 0.5f);   /* (LOOSE: the gem's shape) */
    if (song_cut() >> tr & 1u)                              /* (the song's row sits it out) */
        return 0;
    if (s->human_vel) {
        int32_t d = (int32_t)cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 7) - 128;
        vel = (uint32_t)clamp((int32_t)vel + (int32_t)vel * d * s->human_vel / 12800, 1, 127);
    }
    if (ROLE(tr) == CR_DRUMS) {                            /* (the hits let themselves go: no notes to release) */
        if (kind == SQ_NOTE)
            drum_playback(tr, val, vel, hms ? ms_samples(hms * cr_die(set.seed[tr], tr, CRS_RHYTHM,
                                                                                     val, 8) / 255u) : 0u);
        return 0;
    }
    if (kind == SQ_CHORD) {
        n = chord_notes(tr, val, notes);
        for (i = 0; i < n && shift; i++)                   /* (OCT, CLIMB: SEQ > SPICE) */
            notes[i] = (uint8_t)clamp((int32_t)notes[i] + shift, 0, 127);
        if (!CR_CHORDY(ROLE(tr))) {                       /* (a chord left from another role: its root) */
            n = n ? 1u : 0u;
            notes_on(tr, notes, n, vel);
            return n;
        }
        hk_trk_id[tr] = (uint16_t)(SQ_ID(val) + 1u);
        hk_trk_n[tr] = (uint8_t)(n > 6u ? 6u : n);
        for (i = 0; i < hk_trk_n[tr]; i++)
            hk_trk_nt[tr][i] = notes[i];
        if (hms) {
            for (i = 0; i < n; i++)                        /* (each note its own lateness) */
                pend_add(tr, notes[i], vel, PD_STRUM, ms_samples(hms * cr_die(set.seed[tr], tr, CRS_RHYTHM,
                                                                                    val * 16u + i, 8) / 255u +
                                                                 i * s->strum_ms));
            return n;
        }
        chord_sound(tr, notes, n, vel);
        return n;
    }
    val = (uint32_t)clamp((int32_t)(val & 127u) + shift, 0, 127);
    if (hms) {
        notes[0] = (uint8_t)(val & 127u);
        pend_add(tr, notes[0], vel, PD_STRUM, ms_samples(hms * cr_die(set.seed[tr], tr, CRS_RHYTHM, val, 8) / 255u));
        return 1;
    }
    return note_sound(tr, val & 127u, vel, notes);
}
/* SEQ > SPICE's (DESIGN.md §4.2; audio interrupt) */
uint32_t seq_hook_notes(uint32_t tr, uint32_t kind, uint32_t val, uint8_t *notes)
{
    if (ROLE(tr) == CR_DRUMS)
        return 0;
    if (kind == SQ_CHORD)
        return CR_CHORDY(ROLE(tr)) ? chord_notes(tr, val, notes) : (chord_notes(tr, val, notes) ? 1u : 0u);
    notes[0] = (uint8_t)(val & 127u);
    return 1;
}
int32_t seq_hook_deg(int32_t note, int32_t d)          /* d degrees of the set's scale (off the scale: snapped first) */
{
    uint32_t m = h_scale ? h_scale : 0xFFFu;
    int32_t n = note;
    while (!(m >> (uint32_t)(n % 12) & 1u) && n > 0)
        n--;
    for (; d > 0; d--)
        do
            n++;
        while (!(m >> (uint32_t)(n % 12) & 1u) && n < 127);
    for (; d < 0; d++)
        do
            n--;
        while (n > 0 && !(m >> (uint32_t)(n % 12) & 1u));
    return clamp(n, 0, 127);
}
int seq_hook_fill(void) { return (int)(plat_buttons() >> B_FX & 1u); }
int seq_hook_kit(uint32_t tr) { return ROLE(tr) == CR_DRUMS; }
uint32_t seq_hook_chord_on(uint32_t note, uint32_t c, uint8_t *notes)   /* the set's chord c, its lowest on the note */
{
    uint32_t n = synth_chord_notes(chord_id(c), set.root, notes), i, lo = 127;
    for (i = 0; i < n; i++)
        lo = notes[i] < lo ? notes[i] : lo;
    for (i = 0; i < n; i++)
        notes[i] = (uint8_t)clamp((int32_t)notes[i] - (int32_t)lo + (int32_t)note, 0, 127);
    return n;
}
void seq_hook_off(uint32_t tr, const uint8_t *notes, uint32_t n)
{
    if (n && hk_trk_n[tr % NT] == n && hk_trk_nt[tr % NT][0] == notes[0])
        hk_trk_id[tr % NT] = 0;                            /* (its chord let go) */
    notes_off(tr, notes, n);
}
/* a recorded chord on a GUITAR track strums again at the track's division while it lasts, as a held key does live */
uint32_t seq_hook_repeat(uint32_t tr)
{
    const uint32_t u = GT_DIV_U[set.gtr[tr % NT][GS_DIV] % GT_DIVS];
    return ROLE(tr % NT) == CR_GUITAR ? SQ_BEAT * u / 12u : 0u;
}
void seq_hook_restrike(uint32_t tr, const uint8_t *notes, uint32_t n, uint32_t vel)
{
    if (n && !(song_cut() >> tr & 1u))
        guitar_strum(tr, notes, n, vel, gt_step[tr % NT]++);
}
void seq_hook_chord(uint32_t id, int now)
{
    id = SQ_ID(id);
    if (now) {
        hk_now_id = id;
        hk_now_n++;
    }
    hk_map_id = id;                          /* (now too: from the top, the early one never came) */
    hk_map_n++;
}

/* MIDI in plays the selected track as it comes (its notes, no map) and records on it */
static volatile uint32_t midi_last, midi_count;
static uint32_t midi_h[128];                 /* each note's recording handle */
/* a General MIDI drum note as a DRUMS hit (MIDI in): its lane, the GM map's other notes on the nearest lane [guess] */
static uint32_t gm_hit(uint32_t note)
{
    static const uint8_t GM[47] = {                        /* 35 .. 81 */
        SYN_BD, SYN_BD, SYN_RS, SYN_SD, SYN_CP, SYN_SD, SYN_TM, SYN_CH, SYN_TM, SYN_CH, SYN_TM, SYN_OH, SYN_TM, SYN_TM,
        SYN_OH + 8, SYN_TM, SYN_CB + 8, SYN_OH + 8, SYN_CB + 8, SYN_CH + 8, SYN_CB, SYN_OH + 8, SYN_CB, SYN_RS + 8,
        SYN_CB + 8, SYN_TM + 8, SYN_TM + 8, SYN_TM + 8, SYN_TM + 8, SYN_TM + 8, SYN_TM + 8, SYN_TM + 8, SYN_CB + 8,
        SYN_CB + 8, SYN_CH + 8, SYN_CH + 8, SYN_RS + 8, SYN_RS + 8, SYN_CH + 8, SYN_CH + 8, SYN_RS, SYN_RS + 8,
        SYN_RS + 8, SYN_TM, SYN_TM, SYN_CB + 8, SYN_CB + 8};
    return note >= 35u && note <= 81u ? GM[note - 35u] : note < 35u ? SYN_BD : SYN_CB + 8u;
}

static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, tr = set.sel % NT;
        uint8_t nt = (uint8_t)d1;
        if (st != 0xF8u && st != 0xFEu) {
            midi_last = pkt;
            midi_count++;
        }
        if ((st & 0xF0u) == 0x90u && d2 && ROLE(tr) == CR_DRUMS) {   /* DRUMS: a GM drum note is a hit */
            drum_play(tr, gm_hit(d1), d2, 0);
            seq_rec_off(seq_rec_on(tr, SQ_NOTE, gm_hit(d1), d2));
            continue;
        }
        if ((st & 0xF0u) == 0x90u && d2) {
            notes_on(tr, &nt, 1, d2);
            midi_h[d1] = seq_rec_on(tr, SQ_NOTE, d1, d2);
            last_note = (int32_t)d1;
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            notes_off(tr, &nt, 1);
            seq_rec_off(midi_h[d1]);
            midi_h[d1] = 0;
            if (last_note == (int32_t)d1)
                last_note = -1;
        }
    }
}

static volatile uint32_t master_q12 = 4096;   /* SPACE's MASTER */

#define BOOT_FADE_HOLD 4410u                 /* frames (0.1 s at 44.1 kHz) of silence */
#define BOOT_FADE_LEN 13230u                 /* then a 0.3 s fade up */
#define BOOT_FADE_END (BOOT_FADE_HOLD + BOOT_FADE_LEN)
static uint32_t boot_fade;
void app_render(int32_t *lr, uint32_t n, uint32_t master)
{
    uint32_t i;
#ifndef PLAT_HOST
    const uint32_t t0 = plat_ticks24();      /* (the load guard: the half timed; the host's clock is not the render's) */
#endif
    BN1_BEGIN(bn_a);
    BN1_BEGIN(bn_q0);
    master = master * master_q12 >> 12;
    if (boot_fade < BOOT_FADE_END) {         /* the boot: silence, then a fade up (the synth's filters, tape and reverb start from zero: no pop) */
        uint32_t f = boot_fade > BOOT_FADE_HOLD ? boot_fade - BOOT_FADE_HOLD : 0u;
        master = master * (f > BOOT_FADE_LEN ? BOOT_FADE_LEN : f) / BOOT_FADE_LEN;
        boot_fade += n;
    }
    midi_in();
    BN1_END(BN_APP_SEQ, bn_q0);
    for (i = 0; i < n; i += 64u) {           /* the sequencer's events a 64-frame slice at a time (1.5 ms) */
        uint32_t m = n - i < 64u ? n - i : 64u;
        BN1_BEGIN(bn_q);
        float ph = seq_playhead(12u * 16u * SQ_TPS);  /* (12 bars: every chop pattern's cycle divides it) */
        synth_bar_pos(ph < 0.0f ? -1.0f : ph * (1.0f / (float)SQ_TPS));
        seq_render(m);
        pend_render();
        arp_render(m);
        app_clock += m;
        BN1_END(BN_APP_SEQ, bn_q);
        PLAT_FAR(synth_render)(lr + 2u * i, m, master);   /* (in RAM: synth.c) */
    }
    BN1_END(BN_APP, bn_a);
#ifndef PLAT_HOST
    synth_load(plat_ticks24() - t0, n);
#endif
}


void app_overload(void)                       /* (base: the half took over 90 % of its time) */
{
    synth_overload();
}

void app_panic(void)
{
    uint32_t f = plat_lock(), i;
    pend_n = 0;
    for (i = 0; i < NT; i++) {
        arp[i].nheld = arp[i].phys = 0;
        arp[i].note = arp[i].ch[0] = arp[i].ch[1] = arp[i].ch[2] = 0;
    }
    synth_all_off();
    plat_unlock(f);
    last_note = -1;
}

/* ------------------------------------------------------------------------------------------ settings --- */
static int name_eq(const char *a, const char *b)   /* (no strcmp on the device) */
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static uint32_t preset_by_name(uint32_t inst, const char *nm)
{
    uint32_t i, e = INSTS[inst % IN_N]->engine;
    for (i = 0; i < synth_npresets(e); i++)
        if (name_eq(synth_preset_name(e, i), nm))
            return i;
    return 0;
}

/* a track's gem, and AGE and IMPURITY on its two effects (§1.5); the amounts stay */
static void gem_set(uint32_t tr, uint32_t gem)
{
    uint32_t i;
    tr %= NT;
    set.crystal[tr] = (uint8_t)(gem % CR_NCRYSTALS);
    for (i = 0; i < CR_NK; i++)
        set.fx[tr][i] = CR_CRYSTALS[set.crystal[tr]].fx[i];
}

static void settings_defaults(void)
{
    uint32_t k, j;
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC;
    set.sel = 0;
    for (k = 0; k < NT; k++) {
        set.role[k] = (uint8_t)k;                    /* CHORDS, BASS, LEAD, DRUMS */
        set.inst[k] = INST0[k];
        set.preset[k] = (uint8_t)preset_by_name(set.inst[k], PRESET0[k]);
        gem_set(k, CRYSTAL0[k]);
        set.kmode[k] = CR_RUN;
        for (j = 0; j < CR_NCTL; j++)
            set.ctl[k][j] = 0;
        set.seed[k] = (uint16_t)(0x5EEDu + 7919u * k);
        for (j = 0; j < GS_N; j++)
            set.gtr[k][j] = GT_SET0[j];
    }
    set.picked = (1u << NT) - 1u;
    set.tempo = TEMPO0;
    set.swing = 50;
    set.shuffle = 50;
    set.countin = 1;
    set.recmode = SQ_LOOP;
    set.size = 58;
    set.tone = 95;
    set.vel_level = 100;
    set.vel_fixed = 1;
}

static int settings_ok(void)
{
    uint32_t k, drums = 0;
    if (set.magic != SET_MAGIC || set.sel >= NT || set.chord_set >= synth_nchord_sets() ||
        synth_chord_set_user(set.chord_set) ||
        set.root > 11u || set.ble_off > 1u || set.tempo < 40u ||
        set.tempo > 240u || set.swing < 50u || set.swing > 75u || set.shuffle < 50u || set.shuffle > 75u || set.recmode > SQ_ONCE || set.rec_follow > 1u ||
        set.mute >> NT || set.solo >> NT || set.size > 127u || set.tone > 127u || set.colour >= SYN_NCOLOURS || set.master > 0 ||
        set.master < MASTER_MIN || set.leds_dn > 5u || set.vel_fixed > 1u || set.vel_level < 1u ||
        set.vel_level > 127u || set.vel_curve < -5 || set.vel_curve > 5 || set.playmode >= PM_N)
        return 0;
    for (k = 0; k < NT; k++) {
        if (set.role[k] >= CR_NROLES || set.inst[k] >= IN_N || set.crystal[k] >= CR_NCRYSTALS ||
            set.preset[k] >= synth_npresets(INSTS[set.inst[k]]->engine) || set.oct[k] < -3 || set.oct[k] > 3 ||
            set.kmode[k] >= CR_NKMODES || set.pan[k] < -64 || set.pan[k] > 63 || set.base[k] < -12 || set.base[k] > 12 || set.level[k] < LVL_OFF ||
            set.level[k] > LVL_MAX || !inst_fits(set.role[k], set.inst[k]) || set.ctl[k][0] > CR_STEPS ||
            set.ctl[k][1] > 127u || set.ctl[k][2] > 127u || !arp_ok(set.arp[k]) ||
            set.gtr[k][GS_MODE] >= GM_N || set.gtr[k][GS_DIV] >= GT_DIVS || set.gtr[k][GS_HUM] > GT_HUM_MAX ||
            set.fx[k][0] >= CR_FX_NAGE || set.fx[k][1] < CR_FX_NAGE || set.fx[k][1] >= CR_NFX)
            return 0;
        drums += set.role[k] == CR_DRUMS;
    }
    return drums <= 1u;
}

/* the MIXER's level, pan and mute (a solo: the others silent) into the track's part */
static int track_silent(uint32_t tr)
{
    return (set.mute >> tr & 1u) || (set.solo && !(set.solo >> tr & 1u)) || set.level[tr] <= LVL_OFF;
}
static void mix_apply(uint32_t tr)
{
    int32_t db = set.level[tr];
    float g = 4096.0f * fm_db2lin((float)db) * (tr == trem_tr ? trem_g : 1.0f) + 0.5f;
    synth_part_gain(tr, track_silent(tr) ? 0u : g > 16384.0f ? 16384u : (uint32_t)g);
    synth_part_pan(tr, set.pan[tr]);
}

/* the space (SPACE page): the plate's size (its length and how much of it is heard) and tone, the colour, MASTER */
static void space_apply(void)
{
    float sz = (float)set.size / 127.0f;
    synth_reverb_mix(0.25f + 0.4f * sz);
    synth_reverb_room(sz, (float)set.tone / 127.0f);
    synth_colour(set.colour);
    master_q12 = (uint32_t)(4096.0f * fm_db2lin((float)set.master) + 0.5f);
}

/* a track's sound: its instrument's preset, its voices (by role); a crystal not picked follows the preset */
static void track_sound(uint32_t tr)
{
    uint32_t f;
    if (!(set.picked >> tr & 1u) && set.crystal[tr] != (uint8_t)in_suits(set.inst[tr], set.preset[tr]))
        gem_set(tr, in_suits(set.inst[tr], set.preset[tr]));
    f = plat_lock();
    synth_sound(tr, INST(tr)->engine, set.preset[tr]);
    synth_voice_cap(tr, ROLE_VOICES[ROLE(tr)]);
    synth_part_arp(tr, pre_arp[tr % NT]);
    plat_unlock(f);
    arp_take(tr, pre_arp[tr % NT], (uint16_t)((set.inst[tr] << 8 | set.preset[tr]) + 1u));   /* (a new preset: its arp) */
    arp_set(tr, set.arp[tr], snd[tr].arp_pat, snd[tr].arp_more);
}

static void transport_apply(void)
{
    seq_tempo(set.tempo);
    synth_echo_time(ticks_samples(48));       /* (the echo layer's step: a 1/16, 48 ticks) */
    seq_swing(set.swing);
    seq_shuffle(set.shuffle);
    seq_click(set.click);
    seq_countin(set.countin);
    seq_rec_mode(set.recmode);
}

static void settings_apply(void);
static void song_boot(void);
static void song_tick(void);
static void song_autosave(void);
/* The instrument's own settings (Yehnah's way): the only ones kept over a power-off (OBJ_SETTINGS) and kept when a
 * section comes in. The music (the tracks, their sounds, crystals, controls, arps, the set, tempo, the space ..) starts
 * from settings_defaults at power-on: a section (song/song.c) brings it back */
#define GLO_MAGIC 0x33474C47u                    /* "GLG3": the record OBJ_SETTINGS holds (2: the velocity; 3: the user presets after the globals) */
#define GLO_MAGIC2 0x32474C47u                   /* "GLG2": the record before them (the globals alone: an empty bank) */
typedef struct {
    uint32_t magic;
    uint8_t ble_off, click, countin, recmode, rec_follow, leds_dn;
    int8_t master;
    uint8_t vel_fixed, vel_level;
    int8_t vel_curve;
    uint8_t load, light;                         /* GLO > PLAY's LOAD (0 FULL, 1 LITE, 2 ECO); LOOK's THEME (0 dark); a record before them held 0 there */
} globals_t;
static void globals_get(globals_t *g)
{
    memset(g, 0, sizeof *g);
    g->magic = GLO_MAGIC;
    g->ble_off = set.ble_off;
    g->click = set.click;
    g->countin = set.countin;
    g->recmode = set.recmode;
    g->rec_follow = set.rec_follow;
    g->leds_dn = set.leds_dn;
    g->master = set.master;
    g->vel_fixed = set.vel_fixed;
    g->vel_level = set.vel_level;
    g->vel_curve = set.vel_curve;
    g->load = (uint8_t)synth_get_load();
    g->light = th_light;
}
static void globals_put(const globals_t *g)
{
    set.ble_off = g->ble_off;
    set.click = g->click;
    set.countin = g->countin;
    set.recmode = g->recmode;
    set.rec_follow = g->rec_follow;
    set.leds_dn = g->leds_dn;
    set.master = g->master;
    set.vel_fixed = g->vel_fixed;
    set.vel_level = g->vel_level;
    set.vel_curve = g->vel_curve;
    synth_set_load(g->load);
    th_light = g->light == 1u;
}
static void globals_from(const settings_t *s)    /* (a section coming in) the instrument's own kept from s, and the
                                                 * track selected */
{
    set.magic = s->magic;
    set.sel = s->sel;
    set.ble_off = s->ble_off;
    set.click = s->click;
    set.countin = s->countin;
    set.recmode = s->recmode;
    set.rec_follow = s->rec_follow;
    set.leds_dn = s->leds_dn;
    set.master = s->master;
    set.vel_fixed = s->vel_fixed;
    set.vel_level = s->vel_level;
    set.vel_curve = s->vel_curve;
}
#include "song/userpre.c"                   /* the user presets (DESIGN.md §9.4.1): the bank after the globals */
static void settings_load(void)                          /* power-on: the music's defaults, the instrument's own
                                                          * settings as saved, applied */
{
    globals_t g;
    uint32_t k;
    int n;
    settings_defaults();
    up_clear();
    n = plat_store_load(OBJ_SETTINGS, UPR, sizeof *UPR);   /* (into UNDO's buffer: nothing there yet) */
    g = UPR->g;
    if (n >= (int)sizeof g && (g.magic == GLO_MAGIC || (g.magic == GLO_MAGIC2 && n == (int)sizeof g)) && g.ble_off <= 1u &&
        g.recmode <= SQ_ONCE && g.rec_follow <= 1u && g.leds_dn <= 5u && g.master <= 0 && g.master >= MASTER_MIN &&
        g.load <= 2u && g.vel_fixed <= 1u && g.vel_level >= 1u && g.vel_level <= 127u && g.vel_curve >= -5 && g.vel_curve <= 5) {
        globals_put(&g);
        up_boot(n);                                       /* (a record before the bank, or a bank not whole: none) */
    } else
        up_clear();
    for (k = 0; k < NT; k++)                              /* (no edits over the presets) */
        synth_edit_forget(k, SYN_EDIT_NONE);
    settings_apply();
}
static void settings_apply(void)                         /* the settings into the synth, the sequencer and the maps */
{
    uint32_t k;
    for (k = 0; k < NT; k++)
        track_sound(k);
    transport_apply();
    space_apply();
    harmony_set();
    ctl_apply_all();
    harmony_maps();
    touch_curve(set.vel_curve);                           /* the keys' velocity curve (GLO's KEYS) */
}

void app_init(void)
{
    plat_cpu2_set(1);                                     /* the second core for some of the parts (synth.c; one core
                                                           * if it does not start: the render does them all) */
    synth_init();
    seq_init();
    song_boot();
    settings_load();
}

/* backup and restore over USB (app.h; the resource region's transfer needs it): the settings and the projects as SAVE
 * kept them */
static uint8_t backup_held;                              /* a backup streaming: SAVE waits */
int app_backup_playing(void) { return seq_playing(); }
void app_backup_flush(void)                              /* (stopped) what changed, saved first */
{
    if (!seq_playing())
        song_autosave();
}
void app_backup_hold(int on) { backup_held = (uint8_t)(on != 0); }
void app_backup_restored(void)                           /* (as at power-on: the projects, then the settings) */
{
    song_boot();
    settings_load();
}

/* the main loop, each frame: the slow drift on each track's pitch, with CHORDS' bends; REC Q from the armed track's
 * crystal */
static void crystal_tick(void)
{
    static int32_t tuned[NT];
    static uint8_t q_set = 100;
    static uint32_t tuned_chord = 0xFFFFFFFFu, tuned_root = 0xFFFFFFFFu;
    uint32_t tr, now = plat_ms();
    int32_t a = seq_armed();
    song_tick();
    if (cur_chord != tuned_chord || set.root != tuned_root) {      /* the resonators follow the current chord */
        uint32_t f = plat_lock();
        synth_chord_tune(cur_chord, set.root);
        plat_unlock(f);
        tuned_chord = cur_chord;
        tuned_root = set.root;
    }
    for (tr = 0; tr < NT; tr++) {
        float ph = (float)((now / 8u + cr_die(set.seed[tr], tr, CRS_SOUND, 7, 0) * 64u) % 6000u) / 6000.0f;   /* ~50 s */
        float tri = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
        int32_t c = (int32_t)(tune_bend[tr] + snd[tr].drift_cents * tri + (tri < 0.0f ? -0.5f : 0.5f)) + seq_bend(tr);
        if (c != tuned[tr]) {
            uint32_t f = plat_lock();
            synth_tune(tr, c);
            plat_unlock(f);
            tuned[tr] = c;
        }
    }
    if (a >= 0 && snd[a].recq != q_set) {
        q_set = snd[a].recq;
        seq_recq(q_set);
    }
}

int template_ble_off(void) { return set.ble_off; }

#include "song/song.c"                   /* projects, sections, the arrangement (DESIGN.md §4.1) */
#include "ui/shell.c"                     /* the template's helpers: text, messages, Bluetooth (MPL-2.0) */
#include "ui/play.c"

#ifdef APP_HOST_CMD
/* the host's script commands: the CPU bench's (synth/bench_syn.c), and the tests' "sound T INST NAME": track T on
 * instrument INST's preset NAME (the rest of the line), so a test written for one sound keeps it when the power-on
 * sounds change */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)d;
#if CHRYS_BENCH
    if (!strcmp(cmd, "bench"))
        return synth_bench_cmd(plat_host_line);
#endif
    if (!strcmp(cmd, "edit")) {                 /* edit T K V: part T's engine EDIT value K (0..7) = V (after a "sound") */
        extern void synth_host_edit(uint32_t part, uint32_t k, int32_t v);
        uint32_t f = plat_lock();
        synth_host_edit((uint32_t)atoi(a) % NT, (uint32_t)atoi(b), atoi(c));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "kit")) {                  /* kit LANE FIELD V: the DRUM kit's lane LANE (0..7), field FIELD (0..10, edit.c KF_*) = V */
        extern void synth_host_kit(uint32_t lane, uint32_t field, int32_t v);
        uint32_t f = plat_lock();
        synth_host_kit((uint32_t)atoi(a), (uint32_t)atoi(b), atoi(c));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "pdump")) {                /* pdump T: part T's settable parameters, one a line: ix label min max cur fmt (the sensitivity scan) */
        extern uint32_t synth_host_pinfo(uint32_t part, uint32_t ix, const char **label, int32_t *mn, int32_t *mx, int32_t *cur, uint32_t *fmt);
        uint32_t ix, fmt, f = plat_lock();
        int32_t mn, mx, cur;
        const char *lab;
        for (ix = 0; ix < 1000u; ix++)
            if (synth_host_pinfo((uint32_t)atoi(a) % NT, ix, &lab, &mn, &mx, &cur, &fmt))
                printf("PDUMP %u|%s|%d|%d|%d|%u\n", ix, lab, mn, mx, cur, fmt);
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "par")) {                  /* par T ID V: part T's parameter ID (an FX id is 0xA0 + n) = V */
        extern void synth_host_par(uint32_t part, uint32_t id, int32_t v);
        uint32_t f = plat_lock();
        synth_host_par((uint32_t)atoi(a) % NT, (uint32_t)atoi(b), atoi(c));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "send")) {                 /* send T V: part T's reverb send (0..127), as the MIXER's SPACE sets it (tools/measure/response.py) */
        uint32_t f = plat_lock();
        synth_send((uint32_t)atoi(a) % NT, atoi(b));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "floor")) {                /* floor T NAME D: a part effect moved by D (synth.c synth_host_floor) */
        extern void synth_host_floor(uint32_t part, const char *name, int32_t d);
        uint32_t f = plat_lock();
        synth_host_floor((uint32_t)atoi(a) % NT, b, atoi(c));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "assist")) {               /* assist T WORD AMT [apply|undo]: the ASSIST page's words (edit.c): previews, then applies or undoes (host test) */
        uint32_t t = (uint32_t)atoi(a) % NT, w = 0, i, n;
        char ln[8][16];
        uint32_t f = plat_lock();
        for (i = 0; i < 4096u && w == 0u; i++) {
            uint32_t ax = i / 64u, j = i % 64u;
            if (ax < synth_assist_naxes() && j < synth_assist_nwords(ax) && !strcmp(synth_assist_wname(synth_assist_word(ax, j)), b))
                w = synth_assist_word(ax, j) + 1u;
        }
        if (!strcmp(b, "UNDO")) {
            synth_assist_revert();
            printf("assist: reverted\n");
        } else if (w) {
            int32_t rest = synth_assist_q(t, w - 1u);          /* where the word rests on this sound (the knob is absolute: 0 is not the sound as it is) */
            n = synth_assist_set(t, w - 1u, atoi(c));          /* live: the word at position C (-10..10) */
            printf("assist %s %s: %u changes (rest %d)\n", b, c, n, (int)rest);
            n = synth_assist_changes(ln, 8u);
            for (i = 0; i < n && i < 8u; i++)
                printf("   %s\n", ln[i]);
            if (strstr(d, "apply"))
                synth_assist_commit(t);
        } else {
            printf("assist: no word %s\n", b);
        }
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "pages")) {                /* pages [T]: the EDIT ENV LFO pages of a track, listed */
        uint32_t f = plat_lock(), part = (uint32_t)atoi(a) % NT, sec, pg, col;
        for (sec = 0; sec < SYN_NEP; sec++) {
            printf("pages %s\n", sec == 0u ? "EDIT" : sec == 1u ? "ENV" : "LFO");
            for (pg = 0; pg < synth_edit_pages(part, sec); pg++) {
                printf("  %-14s %2u:", synth_edit_page_name(part, sec, pg), (unsigned)synth_edit_page_cols(part, sec, pg));
                for (col = 0; col < synth_edit_page_cols(part, sec, pg); col++) {
                    const char *l, *l2;
                    uint32_t c2;
                    (void)synth_edit_col(part, sec, pg, col, &l);
                    printf(" %s", l ? l : "?");
                    for (c2 = 0; c2 < col; c2++) {           /* (a label twice on one page: marked) */
                        (void)synth_edit_col(part, sec, pg, c2, &l2);
                        if (l && l2 && !strcmp(l, l2)) {
                            printf("<DUP>");
                            break;
                        }
                    }
                }
                printf("\n");
            }
        }
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "epage")) {                /* epage SEC PAGE [COL]: EDIT (0) ENV (1) LFO (2): that row's page, the strip scrolled to its column COL (the tests) */
        uint32_t f = plat_lock(), sec = (uint32_t)atoi(a) % SYN_NEP;
        {
            const uint32_t tr = set.sel, n = ge_pages(tr, sec), was = ui.sec;
            uint32_t p = (uint32_t)atoi(b), r0, r1, q, at = 0;          /* (COL is read by nothing: a row is four at most) */
            p = p < n ? p : n - 1u;
            ui.sec = (uint8_t)(S_EDIT + sec);
            ui.sl_on = 0;
            ui.epg[sec] = (uint8_t)p;
            gd_range(tr, sec, &r0, &r1);
            for (q = r0; q < p; q++) {                 /* (the settings the rows before it have: a hidden one is not in the strip) */
                const char *l;
                uint32_t k;
                for (k = 0; k < ge_cols(tr, sec, q); k++)
                    at += ge_col(tr, sec, q, k, &l) != SYN_EDIT_NONE;
            }
            ui.epg[sec] = (uint8_t)r0;
            st_build(tr);
            {                                           /* (the lit four inside the page where it has four) */
                const uint32_t cn = st_it.cnt[st_pcur(tr)], top = cn > 4u ? cn - 4u : 0u;
                ui.eoff[sec] = (int8_t)(at < top ? at : top);
            }
            ui.sec = (uint8_t)was;
        }
        view_mark_head();
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "epg")) {                  /* epg SEC PAGE COL: what expect epgn / epgcols / epgix answer for */
        app_epg[0] = (uint32_t)atoi(a), app_epg[1] = (uint32_t)atoi(b), app_epg[2] = (uint32_t)atoi(c);
        return 1;
    }
    if (!strcmp(cmd, "kmode")) {                /* kmode T V: part T's keyboard mode (0 WHITE .. 3 RUN), the maps again (the tests: the default is RUN) */
        uint32_t f = plat_lock(), tr = (uint32_t)atoi(a) % NT;
        set.kmode[tr] = (uint8_t)((uint32_t)atoi(b) % CR_NKMODES);
        h_dirty = 1;
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "epar")) {                 /* epar T ID V: as par, kept as an edit (a saved section holds it) */
        extern void synth_host_epar(uint32_t part, uint32_t id, int32_t v);
        uint32_t f = plat_lock();
        synth_host_epar((uint32_t)atoi(a) % NT, (uint32_t)atoi(b), atoi(c));
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "up")) {                   /* up save T [SLOT] | load T SLOT | del SLOT | clear | gem T G P A I: the user presets (song/userpre.c) */
        uint32_t f = plat_lock(), need;
        pr_built = 0xFFu;                       /* (the PRESETS list takes the bank's slots again) */
        if (!strcmp(a, "save")) {
            up_rc = (int)up_put((uint32_t)atoi(b) % NT, (uint32_t)atoi(c), &need);
            printf("up save: slot %d, %u B\n", up_rc, need);
        } else if (!strcmp(a, "load")) {
            up_rc = up_load((uint32_t)atoi(b) % NT, (uint32_t)atoi(c));
        } else if (!strcmp(a, "del")) {
            up_del((uint32_t)atoi(b));
        } else if (!strcmp(a, "fill")) {        /* fill T N: the track's sound into N more slots (or as many as there is room for) */
            uint32_t i;
            for (i = 0; i < (uint32_t)atoi(c); i++)
                if (!up_put((uint32_t)atoi(b) % NT, 0u, &need))
                    break;
        } else if (!strcmp(a, "clear")) {
            if (up_open()) {
                up_len = 0;
                up_commit();
            }
        } else if (!strcmp(a, "gem")) {         /* gem T GEM PATTERN AGE_FX IMP_FX AGE_AMT IMP_AMT (IMP_FX: its place in its own list) */
            unsigned t = 0, g = 0, pt = 0, fa = 0, fi = 0, aa = 0, ia = 0;
            if (sscanf(plat_host_line, "up gem %u %u %u %u %u %u %u", &t, &g, &pt, &fa, &fi, &aa, &ia) == 7) {
                gem_set(t % NT, g);
                set.ctl[t % NT][CR_PATTERN] = (uint8_t)pt;
                set.fx[t % NT][0] = (uint8_t)fa;
                set.fx[t % NT][1] = (uint8_t)(CR_FX_NAGE + fi);
                set.ctl[t % NT][CR_AGE] = (uint8_t)aa;
                set.ctl[t % NT][CR_IMPURITY] = (uint8_t)ia;
                ctl_apply_all();
            }
        }
        plat_unlock(f);
        return 1;
    }
    if (!strcmp(cmd, "sound")) {
        const char *nm = strstr(plat_host_line, b);
        uint32_t tr = (uint32_t)atoi(a) % NT, in;
        char t[32];
        size_t n;
        for (in = 0; in < IN_N && strcmp(INSTS[in]->name, b); in++)
            ;
        if (in == IN_N || !nm)
            return 0;
        nm += strlen(b);
        while (*nm == ' ')
            nm++;
        n = strcspn(nm, "\r\n");
        if (n >= sizeof t)
            n = sizeof t - 1u;
        memcpy(t, nm, n);
        t[n] = 0;
        set.inst[tr] = (uint8_t)in;
        set.preset[tr] = (uint8_t)preset_by_name(in, t);
        track_sound(tr);
        ctl_apply_all();
        return 1;
    }
    return 0;
}
#endif
