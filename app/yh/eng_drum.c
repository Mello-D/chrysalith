/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* DRUM: Yehnah's drum engine, DRUM-X (drumx_voice.c, after Sonic Charge's Microtonic): a kit of 8 lanes, KICK, SNARE,
 * CLAP, HAT CL, HAT OP, TOM, RIM, BELL, each a synthesized sound with two patches A and B and a MORPH between them.
 * The kit is the section's (drumx_voice.c dx_kit), edited on EDIT > SOUND. Felucca's DRUM kits (STD and the model
 * kits 80 10 66 55 77, drum_voice.c) were retired in 0.1: a sound or project that picked one plays DRUM-X.
 * Before Felucca 1.0 this engine was PHYS's MODEL DRUM; those sounds load as it (drum_from_phys in core.h).
 *
 * Keys and notes: the keys play the General MIDI drum map with the kick on the first C (C KICK, C# RIM,
 * D SNARE, D# CLAP, F# HAT CL, A# HAT OP, F G A B C D TOMS, C# CYM, G# BELL; at every OCT: above it ratcheted, below it damped, 0.8.5), and a note
 * plays its GM drum on its lane (35..81: kicks, snares, toms, hats, cymbals and bells on BELL, congas on TOM, claves
 * on RIM, each at its pitch from the lane's; other notes as their octave of 36..47), so GM patterns and MIDI parts
 * play as drums.
 *
 * Parameters (stored as before: KIT's slot is MRPH, SNAP's NOIS, KICK's WARP): MRPH the MORPH A..B of every
 * lane; TUNE (+-12 semitones), TONE (COLOR), DECY (DECAY) and NOIS (NOISE) move every lane from its patch (64: as
 * the kit has it); FM ENV (0.6.36, once ACC, then FM) the FM struck with each hit and gone with its pitch envelope: a click, a beater, a metal edge (drumx_voice.c dx_run); FOLD (0.5, was WARP) every sound's oscillator through a wavefolder after its envelope: a bright attack folding back to the plain tail (0: as the kit has it); DRV a soft clip on every hit
 * (x1..x4, level kept). Each lane has its LEVEL (P_LN0..P_LN7, EDIT > LANES / LANES 2, #97: square law, 100 % the
 * default) on the voice amplitude after the knee. The knobs move a hit while it rings.
 *
 * Polyphony: a lane per drum and part, mono: a hit reuses its lane's voice even at another pitch, the 8 lanes ring
 * together. A sounding voice plays one lane (s[0]); the lane remembers its voice (owner), and a voice
 * whose lane was struck again by another voice, or has rung out (-84 dB), ends itself (drum_amp). The
 * voices come from the shared budget (voice.c), up to 8 per part. A closed hat chokes the open one.
 *
 * What applies (engine_t.oneshot): the hit is the envelope. VOICE (always POLY), GLIDE, the ADSR, ENV DEST,
 * LFO DEST PIT / FLT / SHP, the global TUNE and the matrix's PITCH CUT SHP do nothing; LEVEL, PAN, the
 * sends, DIST, the SLICER, LFO DEST AMP, velocity, the matrix's AMP and its E1..E8 (the knobs, per
 * block) do. A released key does not end a hit.
 *
 * State: 8 lanes per part (drum_kit: each lane's hit; .bss since 0.6.53).
 *
 * (chord-harp fork) MACHINE (dx_mach, the section's, with its kit): DRUM-X, or one of LCD-4's four kits (drum_lcd4.c:
 * 808 909 ARCADE BOX), picked by the DRUM preset (the last four). On LCD-4's, each lane plays the part of its kit the
 * note picks (ld_part_of), struck with TUNE, DECAY and TONE (MORPH, NOISE, FM ENV and FOLD are DRUM-X's: "-"); the
 * grid, the mutes, LEVELS, TOUCH, IMAGE, the SENDs, PUNCH and DRIVE as ever. The main loop asks (dx_mach_req), the
 * audio takes it at a block's start (drum_mach_block): the lanes' hits silenced, as their state changes kind */
#include "drumx_voice.c"
#include "drum_lcd4.c"           /* (chord-harp fork) LCD-4's drum kits: MACHINE */
#include "drum_hort.c"           /* (chord-harp fork) Hortator's drum models: MACHINE DXK_HORT */
static uint8_t dx_kit_no;                  /* (CHRYSALITH: the section's kit, dx_kit_load) */
#include "../crystal/drum_trim.h"   /* (CHRYSALITH: DRUM_TRIM, the kits' hit-level trims) */
#include "drum_smpl.c"           /* (chord-harp fork) the sampled acoustic kits: MACHINE DXK_HORT.. (when YEHNAH_SMPL) */
#ifndef HT_HYB
#define HT_HYB 0xFFu
#endif

typedef struct {
    union {
        dx_voice_t x;            /* the hit (DRUM-X) */
        ld_voice_t lx;           /* .. (chord-harp fork: an LCD-4 MACHINE, dx_mach) */
    };
    uint8_t owner;               /* the voice playing the lane: index + 1, 0 = none */
    int8_t st;                   /* its semitones from the lane's pitch (the GM map) */
    uint8_t mg;                  /* its group mute's fade: DXG_FADE (sounding) .. 0 (muted, silent) */
    uint8_t age;                 /* blocks since the hit (255: and more): PUNCH's shape */
    int8_t rm, rt;               /* (0.5.1) X-MOD RAND: this hit's MORPH offset, its tune (1/16 semitones) */
    int16_t bc, bd, bs;          /* (0.6.82) a step's BEND on the hit: now, where to, a block's step (1/16 semitones) */
    uint8_t dm, fl, fv;          /* (0.8.5) its TOUCH 0..3 (DXO_*: SHORT GHOST FLAM, 0 as the kit has it); FLAM: blocks
                                  * to the hit itself (0 none), its velocity */
    uint8_t lp;                  /* (chord-harp fork) an LCD-4 MACHINE: the part of its kit the note picked */
    uint8_t smp;                 /* (phase 5) this hit's SOURCE is the sample engine (drum_smpl.c ht_*), whatever the machine: the hit is lx, not x */
} drum_lane_t;
typedef union { dx_voice_t x; ld_voice_t lx; } drum_hit_t;   /* (the size of a lane's hit, either kind) */
static uint8_t dx_mach, dx_mach_req;    /* (chord-harp fork) MACHINE: the audio's, the one asked for (DXK_*) */
/* (0.5.1) X-MOD (EDIT > X-MOD on a DRUM track): the kit's own modulator, saved with the kit (project.c, in its
 * reserved bytes): RATE (OFF, 4BAR 2BAR 1BAR 1/2 1/4 1/8 1/16 1/32: a tempo-synced LFO), DPTH (how far it moves
 * MORPH, +-64), SHPE (SINE TRI SAW RAMP S&H), RAND (each hit its own MORPH, up to +-64, and tune, up to +-1
 * semitone: no two hits alike). dx_mot_v: the LFO's MORPH offset this block (fx.c dx_mot_block) */
enum { XM_RATE, XM_DPTH, XM_SHPE, XM_RAND };
static uint8_t dx_mot[4];
static int32_t dx_mot_v;
static uint32_t dx_mot_rng = 0x9E3779B9u;

static drum_lane_t drum_kit[NPART][NVOICE];   /* (0.6.53: in .bss, was .pool: the pool kept for the FX lines) (2026-12-02: a hit's state
                                                * is its VOICE's, not its lane's: the key-mapped kit, docs/DRUM-KEYMAP-PLAN.md) */

/* (chord-harp fork) a lane's hit, whichever MACHINE plays it */
static int drum_hit_live(const drum_lane_t *L) { return dx_mach || L->smp ? ld_live(&L->lx) : L->x.live || L->x.trig; }
#define DRUM_HT(L) ((L)->smp || HT_IS(dx_mach))          /* (the sample engine plays this hit) */
static void drum_hit_trigger(drum_lane_t *L)
{
    if (dx_mach || L->smp)
        L->lx.trig = 1;                                  /* (struck at its render: drum_render, ld_fire) */
    else
        dx_trigger(&L->x);
}
static void drum_hit_choke(drum_lane_t *L)
{
    if (DRUM_HT(L))
        ht_choke(&L->lx);
    else if (dx_mach)
        ld_choke(&L->lx);
    else
        dx_choke(&L->x);
}
static void drum_hit_stop(drum_lane_t *L)
{
    if (DRUM_HT(L)) {
        ht_stop(&L->lx);
    } else if (dx_mach) {
        L->lx.on = L->lx.trig = 0;
    } else {
        L->x.live = L->x.trig = 0;
        L->x.hl = 0;                                     /* (0.6.19: the next hit starts its upsampling from 0) */
    }
}
static int32_t drum_hit_env(const drum_lane_t *L)       /* its envelope now, 0..256 (the drawings) */
{
    return DRUM_HT(L) ? ht_env256(&L->lx) : dx_mach ? ld_env256(&L->lx) : L->x.live ? L->x.ea >> 22 : 0;
}
/* a block's start (fx.c dx_mot_block, before the cores render their parts): LCD-4's clock; MACHINE as asked, every
 * lane's hit silenced when it changes (drum_amp ends their voices) */
static YH_RAM __attribute__((noinline)) void drum_mach_block(uint32_t n)
{
    uint32_t k, l;
    ld_t0 = ld_clock;
    ld_clock += n;
    ht_block();
    if (dx_mach == dx_mach_req || dx_mach_req >= DXK_N)
        return;
    for (k = 0; k < NPART; k++)
        for (l = 0; l < NVOICE; l++) {
            YH_FAR(memset)(&drum_kit[k][l].x, 0, sizeof(drum_hit_t));   /* (CHRYSALITH: YH_FAR) */
            drum_kit[k][l].fl = 0;
            drum_kit[k][l].smp = 0;
        }
    dx_mach = dx_mach_req;
    ht_reset();
    ht_select(dx_mach);
}

/* The group mutes (Yehnah): KICK (the kick), SNARE (snare and clap), HAT (both hats), PERCS (tom, rim, bell), on every
 * DRUM track. A section's (project.c keeps them with its DRUM-X kit, the song stages them); set live on the
 * GLO layer (ui_layer.c). A muted group's new hits do not sound (voice.c trk_note_on); what rings when it is muted
 * fades out (drum_render: DXG_FADE blocks, ~5 ms, no click), then ends */
enum { DXG_KICK = 1, DXG_SNARE = 2, DXG_HAT = 4, DXG_PERC = 8, DXG_ALL = 15 };
static const uint8_t DXG_LANE[DV_NLANE] = {DXG_KICK, DXG_SNARE, DXG_SNARE, DXG_HAT, DXG_HAT, DXG_PERC, DXG_PERC, DXG_PERC};
#define DXG_FADE 8u
/* the lane a slot is mixed as (its level, its mute group, its send, its pan row): the slots past DRUM's 8 are percussion */
/* a slot's LEVEL parameter: its lane's (P_LN0..7), the slots 8..12 their own (P_LN8..12), the others past them the BELL lane's */
static inline uint32_t drum_slot_lane(uint32_t slot);
static inline uint32_t drum_slot_level(uint32_t slot) { return slot < DV_NLANE ? P_LN0 + slot : slot < 13u ? P_LN8 + slot - DV_NLANE : (uint32_t)(P_LN0 + DV_BELL); }
static inline uint32_t drum_slot_lane(uint32_t slot)
{
    static const uint8_t X[5] = {DV_BELL, DV_BELL, DV_KICK, DV_SNARE, DV_HATC};   /* slots 8..12: crash, ride, kick 2, snare 2, closed hat 2 */
    return slot < DV_NLANE ? slot : slot - DV_NLANE < 5u ? X[slot - DV_NLANE] : (uint32_t)DV_BELL;
}
/* .. and each slot's own mute (EDIT held + black keys on a DRUM track, ui_layer.c): bit 4 + slot; a slot past the 8 lanes is in
 * its lane's group (until a kit's key map gives it its own) */
#define DXM_LANE(l) (1u << (4u + (l)))
#define DXM_ALL (DXG_ALL | ((1u << (4u + DV_NSLOT)) - (1u << 4u)))
static volatile uint32_t dx_mute;                       /* DXG_* groups | DXM_LANE slots */
static void dx_mute_set(uint32_t m) { dx_mute = m & DXM_ALL; }
static int dx_lane_muted(uint32_t l) { l %= DV_NSLOT; return (DXG_LANE[drum_slot_lane(l)] & dx_mute) || (dx_mute & DXM_LANE(l)); }

static int16_t clip_eff, pnch_eff;   /* G_CLIP / G_PUNCH as the master plays them (mod.c macro_master) */
/* The drum bus (Yehnah, MENU-less: FX > MASTER). PUNCH (G_PUNCH 0..100, no detector: each hit's own age), made to
 * fatten (0.5; it was Drum Buss's +11 dB / -14 dB, which thinned everything out): the whole hit driven into the
 * voice's knee, its first ~3 ms up to x1.45, its body (~15 .. 115 ms) up to x1.7, back to unity by ~180 ms: the peak
 * held by the knee, the body denser and louder, the tail whole (the master's leveler does not pump on a spike). DUCK (G_DUCK, fx.c): a kick struck on any
 * DRUM track (its group not muted) ducks the other parts; duck_hit tells fx.c's mix_block */
static volatile uint8_t duck_hit;
#define DRUM_ATK_BLK 48u                                 /* (0.4) ATK+ on a DRUM track: a hit's fade-in, blocks */
static int32_t punch_gain(uint32_t age, int32_t p)     /* Q15 (32768 = 1, up to x1.7), p 0..100 */
{
    int32_t up = 32768 + p * 150, body = 32768 + p * 230;
    return age < 4u ? up : age < 20u ? up + (body - up) * (int32_t)(age - 4u) / 16
                       : age < 160u ? body : age < 250u ? body + (32768 - body) * (int32_t)(age - 160u) / 90 : 32768;
}

/* General MIDI notes 35..81 -> the lane (DV_*) and semitones from its pitch */
static const int8_t DRUM_GM[47][2] = {
    {DV_KICK, -2}, {DV_KICK, 0}, {DV_RIM, 0}, {DV_SNARE, 0}, {DV_CLAP, 0}, {DV_SNARE, 2},             /* 35 */
    {DV_TOM, -7}, {DV_HATC, 0}, {DV_TOM, -4}, {DV_HATC, -2}, {DV_TOM, 0}, {DV_HATO, 0},               /* 41 */
    {DV_TOM, 3}, {DV_TOM, 5}, {DV_BELL, 0}, {DV_TOM, 8}, {DV_BELL, -3}, {DV_BELL, 2},                 /* 47 */
    {DV_BELL, 5}, {DV_HATC, 5}, {DV_BELL, 4}, {DV_BELL, 0}, {DV_BELL, 1}, {DV_RIM, -12},              /* 53 */
    {DV_BELL, -2}, {DV_TOM, 10}, {DV_TOM, 7}, {DV_TOM, 5}, {DV_TOM, 5}, {DV_TOM, 0},                  /* 59 */
    {DV_TOM, 10}, {DV_TOM, 7}, {DV_BELL, 7}, {DV_BELL, 3}, {DV_HATC, 3}, {DV_HATC, 7},                /* 65 */
    {DV_RIM, 7}, {DV_RIM, 5}, {DV_HATC, -4}, {DV_HATC, -6}, {DV_RIM, 0}, {DV_RIM, -4},                /* 71 */
    {DV_RIM, -7}, {DV_TOM, 12}, {DV_TOM, 8}, {DV_BELL, 12}, {DV_BELL, 12},                            /* 77 */
};
static __attribute__((noinline)) uint32_t drum_gm_ix(uint32_t note) { return (note >= 35u && note <= 81u ? note : 36u + (note + 120u - 36u) % 12u) - 35u; }
/* the KEY MAP of a kit (key-mapped kit, docs/DRUM-KEYMAP-PLAN.md): a note -> {slot, semitones from the slot's pitch}. One map per
 * machine (DXK_*), all the GM map for now; the engine reads the map only through drum_km */
static const int8_t (*const DRUM_KEYMAP[DXK_N])[2] = {[0 ... DXK_N - 1] = DRUM_GM};
/* the SMPL machines' cymbals (key-mapped kit phase 2): the crash (slot 8) and the ride (slot 9), the other cymbal notes pitched from them, where the GM
 * map has them on the BELL lane; an entry's slot < 8 is none (the GM map's) */
#if YEHNAH_SMPL
static const int8_t SMPL_CYM[47][2] = {
    [49 - 35] = {8, 0}, [57 - 35] = {8, 3}, [55 - 35] = {8, 6}, [52 - 35] = {8, 9},     /* crash 1, crash 2, splash, china */
    [51 - 35] = {9, 0}, [59 - 35] = {9, 3}, [53 - 35] = {9, 5},                         /* ride 1, ride 2, ride bell */
};
#endif
/* VIRTUAL NOTES (past the GM map's 35..81 and below the touch bands' use here): the DRUMS keys' second kick, snare and closed hat (a pair of keys each),
 * which GM has no notes for. SMPL gives them slots of their own (10 11 12: the kit's other kick / snare / hat sample), the other machines the first pair's sound */
#define DRUM_VN(i) (96u + (i))
#define DRUM_NVN 6u
static const int8_t VN_GM[DRUM_NVN][2] = {{DV_KICK, 0}, {DV_KICK, -2}, {DV_SNARE, 0}, {DV_SNARE, 2}, {DV_HATC, 0}, {DV_HATC, -2}};
static const int8_t VN_SMPL[DRUM_NVN][2] = {{10, 0}, {10, -2}, {11, 0}, {11, 2}, {12, 0}, {12, -2}};
/* the SOURCE of a slot (phase 5): 1 = the sample engine plays it, on a DRUM-X or an LCD-4 kit too. Step 1: the crash and the ride (slots 8, 9) */
/* .. step 2: the kit's HATS (EDIT > SOUND, SOURCE) = the closed hat, the open hat and closed hat 2 from the SMPL hat samples (dx_smp bits) */
/* .. step 3: each group of sounds has its SOURCE, SYNTH or SAMPLE: KICKS (kick, kick 2), SNARES (snare, snare 2), TOMS, HATS, PERC (clap, rim, cowbell) */
#define DXS_KICKS ((1u << DV_KICK) | (1u << 10))
#define DXS_SNARES ((1u << DV_SNARE) | (1u << 11))
#define DXS_TOMS (1u << DV_TOM)
#define DXS_HATS ((1u << DV_HATC) | (1u << DV_HATO) | (1u << 12))
#define DXS_PERC ((1u << DV_CLAP) | (1u << DV_RIM) | (1u << DV_BELL))
#define DXS_NG 5u
static const uint32_t DXS_GROUP[DXS_NG] = {DXS_KICKS, DXS_SNARES, DXS_TOMS, DXS_HATS, DXS_PERC};
static uint32_t dx_smp;                                  /* bit s: slot s's sound is a sample on this DRUM-X / LCD-4 kit (reset by a kit load; the edit puts it back) */
static inline uint32_t drum_slot_smp(uint32_t slot)
{
    return YEHNAH_SMPL && (slot == DV_NLANE || slot == DV_NLANE + 1u || (slot < 32u && (dx_smp >> slot & 1u))) ? 1u : 0u;
}
static inline const int8_t *drum_km(uint32_t note)
{
    uint32_t ix = drum_gm_ix(note), m = dx_mach < DXK_N ? dx_mach : 0u;
    if (note - DRUM_VN(0) < DRUM_NVN)
        return m >= DXK_HORT || drum_slot_smp((uint32_t)VN_SMPL[note - DRUM_VN(0)][0]) ? VN_SMPL[note - DRUM_VN(0)] : VN_GM[note - DRUM_VN(0)];   /* (kick 2, snare 2, closed hat 2: their own slots when their group is samples) */
#if YEHNAH_SMPL
    if (SMPL_CYM[ix][0] >= 8)
        return SMPL_CYM[ix];
#endif
    return DRUM_KEYMAP[m][ix];
}

/* (0.8.5) the octaves of the kit. OCT 0, where the keys play the GM map (key 7 the kick, 36), is the kit as it
 * always was. The other octaves play the same sounds on the same keys (drum_keys: OCT no longer moves the notes).
 * Above, ratcheted in time while held (seq.c dxo_tick): x2 at OCT +1, x4 at +2, x8 at +3; recorded as the hit and the
 * step's RATCH x2 / x4, at +3 its ECHO x8 EVEN (core.h CP_ECHO_EVEN: the eight at one level). Below, each hit with a
 * TOUCH (drum_lane_t.dm; the step's TOUCH component, core.h CP_TOUCH, when recorded): OCT -1 SHORT (half the decay),
 * -2 GHOST (short, darker, at ~45 % of its level: a ghost note), -3 FLAM (a soft grace hit, then the hit itself
 * DXO_FLAM later, ~20 ms whatever the tempo). MIDI keeps the GM map on 35..81, as ever; the notes around it, which
 * played their octave of 36..47 plain, are those octaves' bands: 23..34 -1, 11..22 -2, 0..10 -3, 82..93 +1, 94..105
 * +2, 106..127 +3, each by its pitch class (84 the kick x2, 24 the kick SHORT). dx_in_tch: a live hit's TOUCH,
 * track_t.dtch: a step's */
static const uint8_t DXO_RAT[4] = {1, 2, 4, 8};          /* OCT 0 +1 +2 +3: hits a step */
static const int8_t DXO_DEC[4] = {0, -14, -14, 0};       /* TOUCH 0..3: on DECAY (14: half the decay time, dx_tau) */
static const int8_t DXO_TON[4] = {0, 0, -24, 0};         /* .. on TONE (COLOR: the lane's filter, its drive) */
static const uint8_t DXO_VEL[4] = {128, 128, 58, 58};    /* .. on the velocity, /128 (FLAM: its grace hit's) */
#define DXO_FLAM ((FS * 20u / 1000u + CTL / 2u) / CTL)   /* FLAM: blocks from the grace hit to the hit (~20 ms) */
static uint8_t dx_in_tch, dx_in_rat;                     /* the live note's TOUCH / RATCH (seq.c dxo_on; 0 none) */
static int32_t drum_oct_of(uint32_t note)                /* a MIDI note's octave of the kit */
{
    if (note >= 35u && note <= 81u)
        return 0;
    if (note < 35u)
        return -(int32_t)((35u - note + 11u) / 12u);
    return note >= 106u ? 3 : note >= 94u ? 2 : 1;
}
static uint32_t drum_oct_base(uint32_t note) { return 36u + (note + 120u - 36u) % 12u; }   /* .. its sound (36..47) */
/* the MIDI note of key note at octave o (MIDI OUT): its band's note of the same pitch class (DRUM_GM's 48..55 are
 * their pitch class there) */
static uint32_t drum_oct_note(uint32_t note, int32_t o)
{
    int32_t lo, hi, n;
    if (!o)
        return note;
    lo = o > 0 ? 82 + 12 * (o > 3 ? 2 : o - 1) : o == -1 ? 23 : o == -2 ? 11 : 0;
    hi = o > 2 ? 127 : o == -3 ? 10 : lo + 11;
    n = lo + (((int32_t)drum_oct_base(note) - lo) % 12 + 12) % 12;
    return (uint32_t)(n > hi ? n - 12 >= 0 ? n - 12 : 11 : n);
}
static const char *drum_oct_name(int32_t o)              /* what OCT does on a DRUM track (ui_input.c) */
{
    static const char *const N[7] = {"FLAM", "GHOST", "SHORT", "DRUM-X KIT", "RATCHET x2", "RATCHET x4", "RATCHET x8"};
    return N[clamp(o, -3, 3) + 3];
}

/* ----------------------------------------------------- the grid's lanes --- */
/* A step's lane hits (step_t.hit / acc, the DRUM grid: SEQ > STEP on a DRUM track) play these GM notes, on any
 * engine: DRUM strikes its lanes, a synth plays the pitches. Each is the designed pitch of
 * its lane (st 0 in DRUM_GM) */
static const uint8_t DRUM_LANE_NOTE[NLANE] = {36, 38, 39, 42, 46, 45, 37, 56};

/* the lane a note strikes */
static uint32_t drum_lane(uint32_t note) { return (uint32_t)drum_km(note)[0]; }

/* a note of a muted group (dx_mute): voice.c trk_note_on drops it */
static int drum_muted(uint32_t note) { return dx_lane_muted(drum_lane(note)); }

/* the lane's name (5 characters at most) */
static const char *drum_lane_name(const track_t *t, uint32_t l)
{
    static const char *const N[NLANE] = {"KICK", "SNARE", "CLAP", "HATCL", "HATOP", "TOM", "RIM", "BELL"};
    (void)t;
    return N[l & (NLANE - 1u)];
}
/* .. in two letters, the drum machine way (the grid's lane column) */
static const char *drum_lane_abbr(const track_t *t, uint32_t l)
{
    static const char *const N[NLANE] = {"BD", "SD", "CP", "CH", "OH", "TM", "RS", "CB"};
    (void)t;
    return N[l & (NLANE - 1u)];
}

/* the lanes step s strikes: its hits, and its notes on their lanes (a NOTE step only) */
static uint32_t step_lanes(const step_t *s)
{
    uint32_t m = 0, i;
    if (s->time != ST_NOTE)
        return 0;
    for (i = 0; i < s->n && i < 4u; i++)
        m |= 1u << drum_slot_lane(drum_lane(s->note[i]));   /* (a crash or ride shows on the BELL lane) */
    return m | s->hit;
}

/* .. and which of them are accented */
static uint32_t step_accents(const step_t *s) { return s->flags & SF_ACCENT ? step_lanes(s) : s->acc & step_lanes(s); }

/* a step's notes that are a lane's note become that lane's hits (the same note, the same velocity: nothing
 * sounds different). Other notes (a low tom 41, a crash 49) stay notes, shown on their lane. A step accent
 * of a step left with hits only becomes the hits' accents. Pattern loads into a DRUM track, projects of
 * before the grid, the grid's edits */
static void step_to_grid(step_t *s)
{
    uint32_t i, k = 0;
    if (s->time != ST_NOTE)
        return;
    for (i = 0; i < s->n && i < 4u; i++) {
        uint32_t l = drum_slot_lane(drum_lane(s->note[i]));
        if (s->note[i] == DRUM_LANE_NOTE[l])
            s->hit |= (uint8_t)(1u << l);
        else
            s->note[k++] = s->note[i];
    }
    for (i = k; i < 4u; i++)
        s->note[i] = 0;
    s->n = (uint8_t)k;
    if (!k && (s->flags & SF_ACCENT)) {
        s->acc |= s->hit;
        s->flags &= (uint8_t)~SF_ACCENT;
    }
}

static drum_lane_t *drum_kit_of(const track_t *t)
{
    return t >= &trk[0] && t < &trk[NPART] ? drum_kit[t - trk] : 0;
}

/* each lane's noise sequence goes on from hit to hit whichever voice plays it (a hit's state is its voice's now: the DRUM-X hit's
 * rng, saved by drum_render, restored by drum_note_on), so a lane's noise is what it was with the state kept by lane */
static uint32_t drum_rng[NPART][DV_NSLOT];
static int32_t drum_tail[NPART][DV_NSLOT][3];   /* .. and the DRUM-X hit's output filter, its upsampler and its sine PM phase */

/* the hit voice v plays (its own state: drum_kit[part][voice]), 0 when it plays none (any more) */
static drum_lane_t *drum_lane_of(track_t *t, const voice_t *v)
{
    drum_lane_t *K = drum_kit_of(t);
    uint32_t i = (uint32_t)(v - t->v);
    if (!K || i >= NVOICE)
        return 0;
    return K[i].owner == i + 1u ? &K[i] : 0;
}

/* the voice sounding lane `lane`, 0 when none */
static inline __attribute__((always_inline)) voice_t *drum_voice_of_lane(track_t *t, uint32_t lane)
{
    drum_lane_t *K = drum_kit_of(t);
    uint32_t i;
    if (!K)
        return 0;
    for (i = 0; i < NVOICE; i++)
        if (K[i].owner == i + 1u && t->v[i].active && (uint32_t)t->v[i].s[0] == lane)
            return &t->v[i];
    return 0;
}

/* Different GM pitches on a lane still share its one sounding voice. */
static voice_t *drum_reuse(track_t *t, uint32_t note)
{
    return drum_voice_of_lane(t, drum_lane(note));
}

/* CHOKE GROUPS: the lanes a slot's hit ends, as a mask of lanes (a closed hat chokes the open one). A slot past the 8 lanes
 * follows its lane's row (until a kit's key map gives it its own); a hit never ends its own slot's voice */
static const uint8_t DRUM_CHOKE[DV_NLANE] = {[DV_HATC] = 1u << DV_HATO};
static inline __attribute__((always_inline)) void drum_choke_slot(track_t *t, uint32_t slot)
{
    drum_lane_t *K = drum_kit_of(t);
    uint32_t i, m = DRUM_CHOKE[drum_slot_lane(slot)];
    if (!K || !m)
        return;
    for (i = 0; i < NVOICE; i++)
        if (K[i].owner == i + 1u && (uint32_t)t->v[i].s[0] != slot && (m >> drum_slot_lane((uint32_t)t->v[i].s[0]) & 1u))
            drum_hit_choke(&K[i]);
}

/* the lane's hit retuned by d semitones (synth.c drum_hit: a B side) */
static inline __attribute__((always_inline)) void drum_lane_retune(track_t *t, uint32_t lane, int32_t d)
{
    voice_t *v = drum_voice_of_lane(t, lane);
    drum_lane_t *L = v ? drum_lane_of(t, v) : 0;
    if (L)
        L->st = (int8_t)clamp(L->st + d, -60, 60);
}

static void drum_note_on(track_t *t, voice_t *v)
{
    drum_lane_t *K = drum_kit_of(t), *L;
    uint32_t i = (uint32_t)(v - t->v), lane;
    if (!K || i >= NVOICE)
        return;
    lane = drum_lane(v->note);
    L = &K[i];
    if (L->smp != (HT_IS(dx_mach) ? 0u : drum_slot_smp(lane))) {   /* (the voice changes SOURCE: the sample's instance let go, the hit's state cleared: x and lx share it) */
        if (L->smp)
            ht_stop(&L->lx);
        YH_FAR(memset)(&L->x, 0, sizeof(drum_hit_t));
        L->smp = (uint8_t)(L->smp ^ 1u);
    }
    L->st = (int8_t)clamp(drum_km(v->note)[1] + t->pfx_rpit / 16 + t->dpit, -60, 60);   /* (pfx.c RANDOM;
                                                          * 0.6.82: the step's components, seq.c) */
    if (DRUM_HT(L)) {                                    /* (chord-harp fork) HORT's: the variant of the lane's models the note picks */
        int32_t gm = drum_km(v->note)[1], rest;
        L->lp = (uint8_t)ht_pick(lane, v->note, gm, &rest);
        L->st = (int8_t)clamp(L->st - gm + rest, -60, 60);
        if (!HT_IS(dx_mach))
            L->lp = HT_HYB;                              /* (a sample on a DRUM-X / LCD-4 kit: drum_smpl.c ht_run's hybrid sounds) */
    } else if (dx_mach) {                                /* (chord-harp fork) LCD-4's: the part the note picks, the
                                                          * pitch from it */
        int32_t gm = drum_km(v->note)[1], rest;
        L->lp = (uint8_t)ld_part_of(dx_mach - 1u, lane, v->note, gm, &rest);
        L->st = (int8_t)clamp(L->st - gm + rest, -60, 60);
    }
    if (L->smp)
        L->lx.rng = 0;
    else if (!dx_mach)
        L->x.rng = (int32_t)drum_rng[(uint32_t)(t - trk) % NPART][lane],
        L->x.lp = drum_tail[(uint32_t)(t - trk) % NPART][lane][0], L->x.hl = drum_tail[(uint32_t)(t - trk) % NPART][lane][1],
        L->x.ph3 = (uint32_t)drum_tail[(uint32_t)(t - trk) % NPART][lane][2];
    else if (!HT_IS(dx_mach))
        L->lx.rng = drum_rng[(uint32_t)(t - trk) % NPART][lane];   /* (LCD-4's: ld_fire seeds its noise from it) */
    L->bc = 0;                                           /* (0.6.82) its BEND, from the step */
    L->bd = t->dbend;
    L->bs = (int16_t)(t->dbend ? ((t->dbend < 0 ? -t->dbend : t->dbend) + t->dbt) / (t->dbt ? t->dbt : 1u) : 0);
    L->owner = (uint8_t)(i + 1u);                        /* (its last voice, if another, ends: drum_amp) */
    L->dm = (uint8_t)((dx_in_tch ? dx_in_tch : t->dtch) & 3u);   /* (0.8.5) TOUCH: a key below the kit's octave, a step */
    L->fl = 0;
    if (L->dm) {
        L->fv = v->vel;
        v->vel = (uint8_t)((v->vel * DXO_VEL[L->dm] + 64u) >> 7 ? (v->vel * DXO_VEL[L->dm] + 64u) >> 7 : 1u);
        if (L->dm == 3u)
            L->fl = (uint8_t)(DXO_FLAM + 1u);            /* (FLAM: the grace hit now, the hit DXO_FLAM blocks on, drum_render) */
    }
    v->s[0] = (int32_t)lane;
    v->env_out = v->vel * 258;                           /* the hit starts at its level (no ramp from 0) */
    v->env = 1 << 24;                                    /* the ADSR held at full from here, not from drum_amp:
                                                          * a key-off before the first block (zero-length MIDI
                                                          * notes) would end a fresh voice at env 0 in env_tick */
    L->mg = DXG_FADE;
    L->age = 0;
    if (dx_mot[XM_RAND]) {                               /* (0.5.1) X-MOD RAND: this hit's own MORPH and tune */
        int32_t r = dx_mot[XM_RAND];
        dx_mot_rng = dx_mot_rng * 1664525u + 1013904223u;
        L->rm = (int8_t)(((int32_t)(dx_mot_rng >> 24) - 128) * r >> 8);
        L->rt = (int8_t)(((int32_t)((dx_mot_rng >> 16) & 255u) - 128) * r >> 10);
    } else {
        L->rm = L->rt = 0;
    }
    if (lane == DV_KICK)
        duck_hit = 1;
    drum_hit_trigger(L);
    drum_choke_slot(t, lane);                            /* (a closed hat chokes the open one) */
}

/* the voice's amplitude: the hit, not the ADSR (which still runs, held at full so a release never ends
 * it). A voice that plays no lane any more, or whose drum has rung out, ends here */
static int32_t drum_amp(track_t *t, voice_t *v, int32_t adsr)
{
    const drum_lane_t *L = drum_lane_of(t, v);
    if (!v->active)                                      /* (taken for another part: env_tick ended it) */
        return 0;
    if (v->stage == 4u)                                  /* (0.6.74) given up: env_tick's fade, not held at full */
        return adsr;
    if (!L || (!drum_hit_live(L) && !L->fl)) {           /* (0.8.5: a FLAM's hit to come keeps it) */
        v->active = v->gate = 0;
        v->stage = 0;
        v->env = 0;
        return 0;
    }
    v->env = 1 << 24;
    return 32767;
}

/* (0.6.48) IMAGE (P_DXIMG, a track's) and each sound's SEND (dx_snd, the kit's: saved with it, project.c). The
 * part stays one mono sum through its chain (DRV, FILTER, DIST); each sound's pan comes out as what it takes from one
 * side (dx_sl / dx_sr: L = sum - dx_sl, R = sum - dx_sr, fx.c drum_mix), and its SEND as its own feed of a bus (dx_sb),
 * both from the hit as it leaves the voice: no stage run twice. DRV, DIST and the FILTER shape the sum only, so with
 * them the image narrows (dx_img_k), or the side taken would not match the side shaped. IMAGE 0 and no SEND: nothing
 * of this runs */
#define DXS_BUS(s) ((uint32_t)(s) >> 6)                  /* 0 none, 1 CHORUS, 2 DELAY, 3 REVERB */
#define DXS_AMT(s) ((int32_t)(s) & 63)                   /* 0..63 */
static uint8_t dx_snd[DV_NSLOT];                       /* (the kit saves 8 lanes; the slots past them copy their lane's: dx_slots_fill) */
static inline uint32_t dx_snd_of(uint32_t l) { return dx_snd[l % DV_NSLOT]; }
/* (0.7.8) a core's own (mod.c's mod_c the same way): the two cores render two parts at once (fx.c mix_block), and
 * with one set the other core's part cleared dx_xon and the sides mid-render: the image on and off block by block (a
 * grit at the block rate, like a downsampling) and clicks on the side a sound leaned to. A core renders its parts one
 * after another, so one set a core is enough */
typedef struct {
    int32_t sl[CTL], sr[CTL], sb[3][CTL];                /* what each side gives up; each bus's feed */
    int8_t lpan[DV_NSLOT];                               /* this block's pans, -64 (left) .. 64, at its end */
    int8_t lpan0[DV_NSLOT];                              /* (0.6.81) .. and at its start: each ramped across the block */
    uint8_t xon;                                         /* this part's render: bit 0 the image, bits 1..3 a bus fed */
} dx_core_t;
static dx_core_t dx_core[2];
#define DXC (dx_core[MC_CPU() & 1u])
#define dx_sl (DXC.sl)
#define dx_sr (DXC.sr)
#define dx_sb (DXC.sb)
#define dx_lpan (DXC.lpan)
#define dx_lpan0 (DXC.lpan0)
#define dx_xon (DXC.xon)
static int8_t dx_pcur[NTRK][DV_NSLOT];                   /* (0.6.81) each part's pans as they are, slewed toward the
                                                          * knob's: a turn of IMAGE jumped a sound across (a click) */
#define DX_PSLEW 2                                       /* (a pan's step a block at most: across in ~45 ms) */
/* IMAGE img 1..127 -> lane l's pan, -64..64: each sound on a sine of its own rate over the knob (1 to 9 turns), so a
 * sweep goes through the kit's placings one after another, every one coming back at the same value; the first 16 open
 * it from the middle; the kick a quarter as far (the low end stays centred) */
static int32_t dx_img_pan(uint32_t l, int32_t img)
{
    static const uint8_t F[8] = {1, 3, 5, 2, 7, 4, 6, 9};
    int32_t w = img >= 16 ? 64 : img * 4, s;
    if (img <= 0)
        return 0;
    s = (osc_sine((uint32_t)img * F[drum_slot_lane(l)] * 33554432u + drum_slot_lane(l) * 0x2E000000u) * w) >> 15;
    return l == DV_KICK ? s / 4 : s;
}
/* how wide the image plays, Q8: all of it, less with DRV, DIST and the COMB (they shape the mono sum only) */
static int32_t dx_img_k(const track_t *t)
{
    int32_t k = 256 - clamp(t->p[P_E7], 0, 127) * 160 / 127, d = clamp(t->p[P_DIST], 0, 64);
    if (d)
        k = k * (256 - d * 3) >> 8;
    if (t->p[P_FTYPE] == FT_COMB)                        /* (0.6.81: the other filters shape the sides too, voice.c
                                                          * tf_sides: the image stays whole through them) */
        k >>= 2;
    return k;
}
/* a DRUM part's render starts (voice.c track_render): the pans of the block, the buffers that will be fed cleared */
YH_RAM static __attribute__((noinline)) void drum_side_begin(const track_t *t, uint32_t n)
{
    int32_t img = clamp(t->p[P_DXIMG], 0, 127), k = img ? dx_img_k(t) : 0;
    uint32_t l, i, on = 0;
    dx_core_t *dc = &DXC;                                /* (0.7.9: this core's, read once) */
    int8_t *pc = dx_pcur[(uint32_t)(t - trk) % NTRK];
    for (l = 0; l < DV_NSLOT; l++) {
        int32_t p = img ? dx_img_pan(l, img) * k >> 8 : 0, p0 = pc[l];
        p = p0 + clamp(p - p0, -DX_PSLEW, DX_PSLEW);
        pc[l] = (int8_t)p;
        dc->lpan0[l] = (int8_t)p0;
        dc->lpan[l] = (int8_t)p;
        if (p || p0)
            on |= 1u;
        if (DXS_BUS(dx_snd_of(l)) && DXS_AMT(dx_snd_of(l)))
            on |= 1u << DXS_BUS(dx_snd_of(l));
    }
    dc->xon = (uint8_t)on;
    if (n > CTL)
        n = CTL;
    if (on & 1u)
        for (i = 0; i < n; i++)
            dc->sl[i] = dc->sr[i] = 0;
    for (l = 0; l < 3u; l++)
        if ((on >> (l + 1u)) & 1u)
            for (i = 0; i < n; i++)
                dc->sb[l][i] = 0;
}
/* lane l's sides and bus this block (drum_render's loop feeds them as it adds the hit to the part): 0 when none. (0.6.81)
 * g[0..3]: what it gives up of the left at the block's start and end, of the right at its start and end (a pan crossing
 * the middle within a block fades out of one side into the other) */
static int32_t dx_dump[CTL];                             /* (the bus not fed: a sink, so the loop has no branch) */
static YH_RAM __attribute__((noinline)) int drum_side_of(dx_core_t *dc, uint32_t l, int32_t *g, int32_t **d2, int32_t *a)
{
    int32_t p0 = dc->lpan0[l % DV_NSLOT], p1 = dc->lpan[l % DV_NSLOT];
    uint32_t b = DXS_BUS(dx_snd_of(l));
    *a = b ? DXS_AMT(dx_snd_of(l)) : 0;
    if (!(dc->xon & 1u))
        p0 = p1 = 0;
    g[0] = p0 > 0 ? p0 : 0; g[1] = p1 > 0 ? p1 : 0;
    g[2] = p0 < 0 ? -p0 : 0; g[3] = p1 < 0 ? -p1 : 0;
    *d2 = *a ? dc->sb[b - 1u] : dx_dump;
    return p0 || p1 || *a;
}
/* the voice's output loop with them: the hit into the part, its side and its bus at once (the pan steady this block:
 * one side fed) */
static YH_RAM __attribute__((noinline)) void drum_side_add(int32_t *y, int32_t *out, uint32_t n, const vmod_t *m, int32_t *d1,
                                                    int32_t g, int32_t *d2, int32_t a)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t s = y[i], o = voice_amp(s + (s >> 2), m, i) << 1;
        out[i] += o;
        d1[i] += (o * g) >> 6;
        d2[i] += (o * a) >> 6;
    }
}
/* (0.6.81) .. its pan moving (IMAGE turned): both sides fed, each ramped across the block (only while it slews) */
static YH_RAM __attribute__((noinline)) void drum_side_ramp(dx_core_t *dc, int32_t *y, int32_t *out, uint32_t n,
                                                     const vmod_t *m, const int32_t *g, int32_t *d2, int32_t a)
{
    uint32_t i;
    int32_t gl = g[0] << CTL_LOG2, dgl = g[1] - g[0], gr = g[2] << CTL_LOG2, dgr = g[3] - g[2];   /* (Q6 + CTL_LOG2) */
    int32_t *sl = dc->sl, *sr = dc->sr;                  /* (this core's) */
    for (i = 0; i < n; i++, gl += dgl, gr += dgr) {
        int32_t s = y[i], o = voice_amp(s + (s >> 2), m, i) << 1;
        out[i] += o;
        sl[i] += (o * gl) >> (6 + CTL_LOG2);
        sr[i] += (o * gr) >> (6 + CTL_LOG2);
        d2[i] += (o * a) >> 6;
    }
}

static YH_RAM void drum_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    drum_lane_t *L = drum_lane_of(t, v);
    int32_t y[CTL], pb0 = 4096, pb1 = 4096;
    int32_t lv = clamp(p[drum_slot_level((uint32_t)v->s[0] % DV_NSLOT)], 0, 127);
    if (((uint32_t)v->s[0] % DV_NSLOT) == DV_BELL)   /* (0.6.49) the cowbell 4 dB under the others: it */
        lv = lv * 100 / 127;                                  /* stood out of every kit (its LEVEL at 100 % is this) */
    uint32_t i;
    int32_t lfo_pit, lfo_shp;
    vmod_t ml;                                           /* (only its amplitude ramp is read: voice_amp) */
    if (!L)
        return;
    if (dx_lane_muted((uint32_t)v->s[0]) || L->mg < DXG_FADE) {   /* its group muted:
                                                          * fading (to the end, if unmuted meanwhile), then ended */
        uint32_t g0 = L->mg;
        if (!g0) {
            drum_hit_stop(L);                            /* (drum_amp ends the voice) */
            L->fl = 0;
            return;
        }
        L->mg = (uint8_t)(g0 - 1u);
        ml.amp0 = m->amp0 * (int32_t)g0 / (int32_t)DXG_FADE;
        ml.amp1 = m->amp1 * (int32_t)(g0 - 1u) / (int32_t)DXG_FADE;
        m = &ml;
    }
    if (L->fl == 2u)                                     /* (0.8.5) FLAM: its velocity back a block before the hit
                                                          * (voice.c takes the level before the render) */
        v->vel = L->fv;
    if (L->fl && !--L->fl) {                             /* .. the hit itself */
        drum_hit_trigger(L);
        L->age = 0;
        drum_choke_slot(t, (uint32_t)v->s[0]);
    }
    if (lv < 127) {                                      /* the lane's LEVEL (square law) on the block's amplitude
                                                          * ramp, not per sample; 100 %: the ramp as it was */
        int32_t gl = lv * lv * 2 + (lv * lv >> 6);       /* Q15, 127: 32508 (not used), 64: 8256 */
        ml.amp0 = (m->amp0 >> 4) * gl >> 11;
        ml.amp1 = (m->amp1 >> 4) * gl >> 11;
        m = &ml;
    }
    if (n > CTL)
        n = CTL;
    {   /* (0.6.81) the part's LFO on the kit (its hits never had a vmod's pitch or shape): PITCH tunes it, SHAPE moves
         * MORPH (both did nothing on DRUM) */
        int32_t lfo = mulq15(t->lfo_val, t->lfo_fade);
        lfo_pit = (lfo * p[P_LD_PIT] * 3) >> 15;
        lfo_shp = (lfo * p[P_LD_SHP]) >> 15;
    }
    if (L->bc != L->bd) {                                /* (0.6.82) BEND: towards its pitch over the step */
        int32_t d = L->bd - L->bc;
        L->bc = (int16_t)(L->bc + (d > 0 ? (d < L->bs ? d : L->bs) : (-d < L->bs ? d : -L->bs)));
    }
    if (DRUM_HT(L)) {                               /* (chord-harp fork) Hortator's model of the lane */
        ht_run(&L->lx, (uint32_t)v->s[0] % DV_NSLOT, L->lp,
               L->st * 16 + L->rt + L->bc + (p[P_E1] - 64) * 3 + t->pfx_pit + lfo_pit,
               p[P_E3] - 64 + DXO_DEC[L->dm & 3u], p[P_E2] - 64 + DXO_TON[L->dm & 3u], y, n);
    } else if (dx_mach) {                                /* (chord-harp fork) LCD-4's: its part struck at TUNE, DECAY,
                                                          * TONE as they are, then run */
        if (L->lx.trig)
            ld_fire(&L->lx, dx_mach - 1u, L->lp, L->st * 16 + L->rt + L->bc + (p[P_E1] - 64) * 3 + t->pfx_pit + lfo_pit,
                    p[P_E3] - 64 + DXO_DEC[L->dm & 3u], p[P_E2] - 64 + DXO_TON[L->dm & 3u]);
        ld_run(&L->lx, y, n);
        drum_rng[(uint32_t)(t - trk) % NPART][(uint32_t)v->s[0] % DV_NSLOT] = L->lx.rng;
    } else {
        dx_run(&dx_kit[(uint32_t)v->s[0] % DV_NSLOT], &L->x, p[P_E0] + dx_mot_v + L->rm + lfo_shp,
               L->st * 16 + L->rt + L->bc + (p[P_E1] - 64) * 3 + t->pfx_pit + lfo_pit,
               p[P_E3] - 64 + DXO_DEC[L->dm & 3u], p[P_E2] - 64 + DXO_TON[L->dm & 3u], p[P_E4] - 64, p[P_E6], p[P_E5], y, n);
        drum_rng[(uint32_t)(t - trk) % NPART][(uint32_t)v->s[0] % DV_NSLOT] = (uint32_t)L->x.rng;
        {
            int32_t *tl = drum_tail[(uint32_t)(t - trk) % NPART][(uint32_t)v->s[0] % DV_NSLOT];
            tl[0] = L->x.lp, tl[1] = L->x.hl, tl[2] = (int32_t)L->x.ph3;
        }
    }
    {                                                    /* PUNCH: the boost before the knee (driven into it, as
                                                          * Drum Buss), the tail's cut on the amplitude ramp */
        int32_t pu = pnch_eff;
        if (pu > 0) {
            int32_t g0 = punch_gain(L->age, pu), g1 = punch_gain(L->age + 1u, pu);
            if (g0 < 32768 || g1 < 32768) {              /* (gains < 1: amp stays <= 32767) */
                int32_t a0 = (m->amp0 * (g0 < 32768 ? g0 : 32768)) >> 15;
                ml.amp1 = (m->amp1 * (g1 < 32768 ? g1 : 32768)) >> 15;
                ml.amp0 = a0;
                m = &ml;
            }
            pb0 = g0 > 32768 ? g0 >> 3 : 4096;           /* Q12 */
            pb1 = g1 > 32768 ? g1 >> 3 : 4096;
        }
        if ((t->pfx & PFX_ATK) && L->age < DRUM_ATK_BLK) {   /* (0.4) ATK+: the hit faded in (~35 ms), softer */
            int32_t a0 = m->amp0 * (int32_t)L->age / (int32_t)DRUM_ATK_BLK;
            ml.amp1 = m->amp1 * (int32_t)(L->age + 1u) / (int32_t)DRUM_ATK_BLK;
            ml.amp0 = a0;
            m = &ml;
        }
        if (L->age < 255u)
            L->age++;
    }
    if (dx_kit_no < 48u && (uint32_t)v->s[0] % DV_NSLOT < 13u && DRUM_TRIM[dx_kit_no][(uint32_t)v->s[0] % DV_NSLOT] != 256u) {   /* (CHRYSALITH: the kit's trim of this sound, Q8, on the hit's samples:
                                                          * the amplitude ramp stops at 1) */
        const int32_t tr = DRUM_TRIM[dx_kit_no][(uint32_t)v->s[0] % DV_NSLOT];
        for (i = 0; i < n; i++)
            y[i] = y[i] * tr >> 8;
    }
    if (pb0 != 4096 || pb1 != 4096)                      /* (0.6.16: DRV and the knee on the kit's sum, drum_bus) */
        for (i = 0; i < n; i++)
            y[i] = (y[i] * (pb0 + (((pb1 - pb0) * (int32_t)i) >> CTL_LOG2))) >> 12;
    {
        int32_t *d2, g[4], a;
        dx_core_t *dc = &DXC;                            /* (0.7.8: this core's, read once) */
        if (dc->xon && drum_side_of(dc, (uint32_t)v->s[0], g, &d2, &a)) {   /* (0.6.48) IMAGE, SEND: the same loop */
            if (g[0] != g[1] || g[2] != g[3])
                drum_side_ramp(dc, y, out, n, m, g, d2, a);
            else
                drum_side_add(y, out, n, m, g[0] ? dc->sl : g[2] ? dc->sr : dx_dump, g[0] | g[2], d2, a);
            return;
        }
    }
    for (i = 0; i < n; i++) {                            /* x1.25 */
        int32_t s = y[i];
        out[i] += voice_amp(s + (s >> 2), m, i) << 1;
    }
}

/* (0.6.16) the kit's sum, once a block (voice.c track_render): DRV x1..x4 into the soft clip, its level kept,
 * and the knee (were each hit's: eight lanes, two curves a sample each; now the bus's, a glue) */
static YH_RAM __attribute__((noinline)) void drum_bus(const track_t *t, int32_t *out, uint32_t n)
{
    int32_t drv = t->p[P_E7], g = 0, mk = 0, k = 4096, *sl = dx_sl, *sr = dx_sr;
    uint32_t i, side = (dx_xon & 1u) != 0u;
    if (drv > 0) {
        g = 4096 + drv * 3 * 4096 / 127;
        mk = (int32_t)((19661u << 15) / (uint32_t)softclip((19661 * g) >> 12));
        k = (g * mk) >> 15;                              /* (the curve's slope at 0: a quiet sum's gain) */
    }
    for (i = 0; i < n; i++) {
        int32_t s = out[i] >> 1, y = s;
        if (g)                                           /* (0.6.19: s held to +-131071: s * g fits; several loud hits
                                                         * at once with DRV high wrapped it: a full-scale click) */
            y = (softclip((clamp(s, -131071, 131071) * g) >> 12) * mk) >> 15;
        y = soft_knee(y, 24000);
        out[i] = y << 1;
        if (side && (g || y != s)) {                     /* (0.7.9: the curve flat here, nothing to scale) */                                      /* (0.7.8) IMAGE: what each side gives up through the same
                                                         * gain the curve gave the sum here (it was taken raw from the
                                                         * squashed sum: a loud hit's side over-taken, clicks and grit
                                                         * on the side it leaned to), so L and R are the curve's exactly */
            if ((s > 256 || s < -256) && !(i & 3u))      /* (0.7.9: the gain every 4th sample: a divide's cost) */
                k = clamp((y << 12) / s, 0, 16384);   /* (y within +-41000: y << 12 fits 32 bits) */
            sl[i] = ((sl[i] >> 2) * k) >> 10;
            sr[i] = ((sr[i] >> 2) * k) >> 10;
        }
    }
}

/* the GM drum map, the first C (key 7) is the kick (C2, 36), at every OCT (0.8.5: the octaves, above) */
static int32_t drum_keys(const track_t *t, uint32_t k)
{
    (void)t;
    return clamp(29 + (int32_t)k, 0, 127);                /* (0.8.5: every octave; OCT ratchets / damps, seq.c dxo_on) */
}

/* {MRPH, TUNE, TONE, DECY, NOIS, FM, FOLD, DRV}; the kit suggests the BEAT pattern (GM notes) */
#if YEHNAH_PACK_SRC   /* the plain table: the source of the packed one (preset_pack.h: tools/gen_presets.py via tests/pack_test.c; edit this, then repack) */
static const preset_src_t DRUM_PRESETS[] = {
    {"DRUM-X", DRUM_KIT_E, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},   /* (core.h: SAMPLE PERC's too) */
    {"808 BOOM", {58, 60, 56, 76, 60, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 24), PAT(12)},
    {"LOFI DUST", {70, 64, 50, 54, 76, 0, 0, 20}, {0, 100, 127, 100}, 0, 0, FX(8, 0, 0, 18), PAT(12)},
    {"INDUSTRIAL", {72, 66, 88, 70, 74, 20, 0, 40}, {0, 100, 127, 100}, 0, 0, FX(16, 0, 10, 30), PAT(12)},
    {"ACOUSTIC", {56, 64, 58, 62, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 34), PAT(12)},
    {"DUB ROOTS", {60, 60, 52, 70, 60, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 18, 36), PAT(12)},
    {"TECHNO RAW", {66, 64, 80, 62, 66, 10, 0, 30}, {0, 100, 127, 100}, 0, 0, FX(10, 0, 0, 14), PAT(12)},
    {"ROCK KIT", {56, 62, 56, 62, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 30), PAT(12)},
    {"JAZZ KIT", {60, 64, 60, 62, 66, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 30), PAT(12)},
    /* (chord-harp fork) LCD-4's kits (MACHINE, drum_lcd4.c): TUNE DECAY TONE as built, the rest DRUM-X's (unused) */
    {"808 CIRCUIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},
    {"909 SWEEP", {64, 64, 64, 64, 64, 0, 0, 10}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},
    {"ARCADE CHIP", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 10, 12), PAT(12)},
    {"RHYTHM BOX", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 24), PAT(12)},
#if YEHNAH_SMPL
    {"STUDIO KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 24), PAT(12)},   /* (drum_smpl.c: acoustic samples, pitched and shaped) */
    {"TIGHT KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"DEEP KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 28), PAT(12)},
    {"MARCH KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},
    {"THUMP KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 18), PAT(12)},
    {"DARK KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 22), PAT(12)},
    {"SUB KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 26), PAT(12)},
#endif
#if YEHNAH_HORT
    {"808 MODEL", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},   /* (Hortator's models, drum_hort.c) */
    {"909 MODEL", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},
    {"DIGITAL KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 18), PAT(12)},
    {"FM KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 22), PAT(12)},
    {"PUNCH KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"BIG BOOM", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 24), PAT(12)},
    {"BASIC KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},   /* (kicks, snares, hats, toms: no clap / rim / cowbell) */
#endif
    /* (2026-11-18) DRUM-X kits 10..21, dark to bright (drumx_voice.c DX_KITS, after the first nine) */
    {"SUB DEEP", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 10), PAT(12)},
    {"DARK ROOM", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 24), PAT(12)},
    {"THUD", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 28), PAT(12)},
    {"FAT BEAT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 22), PAT(12)},
    {"BODY", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 26), PAT(12)},
    {"TIGHT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"PUNCHY", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},
    {"SNAPPY", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"CRISP", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 12), PAT(12)},
    {"SPARK GAP", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},
    {"RAGGA CUT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 12), PAT(12)},
    {"SUB TAIL", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 10), PAT(12)},
#if YEHNAH_SMPL
    /* (2026-11-20) SMPL's 16 more kits (MACHINEs DXK_HORT7.., drum_smpl.c), the LAST presets: the older numbers did not move */
    {"BOX KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 12), PAT(12)},
    {"TOY KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 10), PAT(12)},
    {"PAD KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 12), PAT(12)},
    {"TAPE KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 18), PAT(12)},
    {"FACTORY", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},
    {"BIG ROOM", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 40), PAT(12)},
    {"UNDERWATER", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 36), PAT(12)},
    {"ZAP KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"SMALL JAZZ", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 22), PAT(12)},
    {"BIG BAND", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 30), PAT(12)},
    {"HEAVY KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},
    {"BLUES KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 28), PAT(12)},
    {"ROOTS KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 20), PAT(12)},
    {"RNB KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 16), PAT(12)},
    {"FUNK KIT", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 14), PAT(12)},
    {"BIG ROCK", {64, 64, 64, 64, 64, 0, 0, 0}, {0, 100, 127, 100}, 0, 0, FX(0, 0, 0, 30), PAT(12)},
#endif
};
#endif
static const char DRUM_PT[] = "DDDDDDDDDDDDD"
#if YEHNAH_SMPL
                              "CCCCCCC"                  /* (ACOUSTIC: the sampled acoustic kits, ui.c PTYPE) */
#elif YEHNAH_HORT
                              "DDDDDDD"
#endif
                              "DDDDDDDDDDDD"
#if YEHNAH_SMPL
                              "CCCCCCCCCCCCCCCC"         /* (the 16 added SMPL kits) */
#endif
    ;
_Static_assert(sizeof DRUM_PT == DRUM_NP + 1u, "a type a preset");
_Static_assert(DRUM_NP == NELEM(DX_KITS) + DXK_N - 1u, "a DRUM preset a kit: the first DX_NKIT0 DRUM-X kits, then the MACHINEs, then the newer DRUM-X kits");
/* (0.7.2) a factory kit into the section's: the sounds, their LAYERs, their SENDs (the project saves them); (chord-harp
 * fork) the last four LCD-4's MACHINEs (the DRUM-X kit kept for DRUM-X) */
/* (2026-11-20) preset k's MACHINE (0: a DRUM-X kit). The order: the first DX_NKIT0 DRUM-X kits, the MACHINEs before the SMPL additions
 * (DXK_N0 - 1 of them), the newer DRUM-X kits, then the added SMPL MACHINEs (DXK_N - DXK_N0, the LAST presets: no older number moved) */
static uint32_t dx_preset_mach(uint32_t k)
{
    if (k >= DX_NKIT0 && k < DX_NKIT0 + DXK_N0 - 1u)
        return k - DX_NKIT0 + 1u;
    if (k >= DX_NKIT + DXK_N0 - 1u)
        return k - (DX_NKIT + DXK_N0 - 1u) + DXK_N0;
    return 0;
}
/* the slots past the 8 lanes sound as their lane (slot & 7) until a kit gives them their own */
static uint32_t dx_own;                                  /* bit s: slot s has a SEND of its own (EDIT > SOUND 4 on an SMPL kit), not its lane's */
static void dx_slots_fill(void)
{
    uint32_t i;
    for (i = DV_NLANE; i < DV_NSLOT; i++) {
        dx_kit[i] = dx_kit[drum_slot_lane(i)], dx_lay[i] = dx_lay[drum_slot_lane(i)];
        if (!(dx_own >> i & 1u))
            dx_snd[i] = dx_snd[drum_slot_lane(i)];
    }
}
static void dx_kit_load(uint32_t k)
{
    dx_kit_no = (uint8_t)(k % DRUM_NP);                  /* (CHRYSALITH: the kit's number, for DRUM_TRIM) */
    if (!RES_OK())                                   /* (chord-harp fork) the kits in the resource region (res.c): kept */
        return;
    k %= DRUM_NP;                        /* (2026-11-18) the first DX_NKIT0 kits, then the MACHINEs, then the newer kits: the numbers
                                                      * of the older presets stay (projects, favourites, PROGRAM CHANGE) */
    const dx_kit_t *K = &DX_KITS[k < DX_NKIT0 ? k : k >= DX_NKIT0 + DXK_N0 - 1u && k < DX_NKIT + DXK_N0 - 1u ? k - (DXK_N0 - 1u) : 0u];
    if (dx_preset_mach(k)) {
        dx_mach_req = (uint8_t)dx_preset_mach(k);
        memset(dx_snd, 0, sizeof dx_snd);
        dx_own = 0;
        dx_smp = 0;
        ht_sends(dx_mach_req, dx_snd);
                                                          /* (the lanes' SENDs are the section's, whatever MACHINE plays: the last DRUM-X
                                                          * kit's reverb sends stayed on LCD-4's, HORT's lanes: none of theirs) */
        dx_slots_fill();
        return;
    }
    dx_mach_req = DXK_DRUMX;
    dx_own = 0;
    dx_smp = 0;
    memcpy(dx_kit, K->lane, sizeof K->lane);
    memcpy(dx_lay, K->lay, sizeof K->lay);
    memcpy(dx_snd, K->snd, sizeof K->snd);
    dx_slots_fill();
}
/* (chord-harp fork) EDIT 1..8 as MACHINE has them: LCD-4's take TUNE TONE DECAY and DRIVE (the bus) */
static const param_desc_t DRUM_NONE = {"-", F_INT, 0, 0, 0, 0, 0};
static const param_desc_t *drum_desc(const track_t *t, uint32_t k)
{
    (void)t;
    return dx_mach_req && (k == 0u || k == 4u || k == 5u || k == 6u) ? &DRUM_NONE : 0;
}

/* (2026-11-11) the SOUND page: the whole kit's eight settings */
static const sound_row_t DRUM_ROWS[] = {
    {"KIT", {P_E0, P_E1, P_E2}, {"MORPH", "TUNE", "TONE"}},
    {"HIT", {P_E3, P_E4, P_E5}, {"DECAY", "NOISE", "FM ENV"}},
    {"OUT", {P_E6, P_E7, 0xFF}, {"FOLD", "DRIVE", ""}},
};

static const engine_t ENG_DRUM = {
    .rows = DRUM_ROWS,
    .nrows = 3,
    .name = "DRUM",
    .page_title = {"KIT", "KIT 2"},                     /* (0.6.54: both the whole kit's, was HIT) */
    .edit = {
        {"MORPH", F_PCT, 0, 0, 127, 64, 0},
        {"TUNE", F_PCT, 0, 0, 127, 64, 0},
        {"TONE", F_PCT, 0, 0, 127, 64, 0},
        {"DECAY", F_PCT, 0, 0, 127, 64, 0},
        {"NOISE", F_PCT, 0, 0, 127, 64, 0},
        {"FM ENV", F_PCT, 0, 0, 127, 0, 0},             /* (Yehnah: was ACC; 0.6.36: was FM, a fixed FM: the FM struck
                                                         * with the hit, gone with the pitch envelope) */
        {"FOLD", F_PCT, 0, 0, 127, 0, 0},              /* (0.5: a wavefolder, was WARP) */
        {"DRIVE", F_PCT, 0, 0, 127, 0, 0},
    },
    .pk = DRUM_PK,
    .pool = PKP_RES,
    .npresets = DRUM_NP,
    .ptype = DRUM_PT,
    .note_on = drum_note_on,
    .render = drum_render,
    .amp = drum_amp,
    .knob = {P_E0, P_E1, P_E2, P_E3},
    .poly = DV_NLANE,
    .oneshot = 1,
    .keys = drum_keys,
    .desc = drum_desc,
};
