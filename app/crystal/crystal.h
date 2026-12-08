/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's crystals (docs/DESIGN.md §1.5, §1.4, §3): per track a gem (K1) decides what its three controls ADD.
 * Every control starts at 0, the preset as designed, nothing added (a track's ctl[3]):
 *   ctl[0], K2 PATTERN   in steps: 0 off, then ten in three rhythms each, one a crystal form, the same on every gem:
 *                CHOP, ECHO TAPS, PULSE, RETRIGGER, RESONATOR STEPS, FILTER STEPS, REVERSE, ...
 *   ctl[1], K3 AGE (how it moves), ctl[2], K4 IMPURITY (where the dirt lands)   AMOUNTS 0..127 of an effect each,
 *                AGE's from its list, IMPURITY's from its own (CR_FX, 2026-11-29), the gem shaping it (§1.5:
 *                synth/layers.c's ly_shape). HEAT is gone (2026-11-29).
 * The result is a vector of LAYERS (effects after the untouched instrument: synth/layers.c), the role's playing aids
 * (§3.3) and the MODES the choice sets. Pure functions: no hardware, no UI. 32-bit and float only (the CPU erratum; no
 * double). */
#pragma once
#include <stdint.h>

enum { CR_CHORDS, CR_BASSR, CR_LEADR, CR_DRUMS, CR_GUITAR, CR_NROLES };   /* a track's ROLE (§2); GUITAR: CHORDS' keys, strummed like a guitar */
#define CR_CHORDY(r) ((r) == CR_CHORDS || (r) == CR_GUITAR)   /* the roles that play chords */
enum { CR_PATTERN, CR_AGE, CR_IMPURITY, CR_NCTL };    /* a track's ctl[] */
#define CR_NK 2u                                 /* the effect knobs: AGE, IMPURITY */
#define CR_NPAT 10u                              /* K2's patterns .. */
#define CR_NRHY 3u                               /* .. each in three rhythms (synth.h SYN_PAT_RHY) */
#define CR_STEPS (CR_NPAT * CR_NRHY)             /* K2's choices after OFF: CHOP 1, CHOP 2, CHOP 3, ECHO TAPS 1 .. */

/* the layers (§1.4; the order is synth.h's SYN_LY_*), 0 .. 1 (0: not there), then the playing aids (§3.3), 0 .. 1,
 * then the modes a K1 choice sets (0: the preset's, else the choice, 1..7) */
enum {
    L_WOBBLE, L_SAT, L_WEAR, L_CRACKLE, L_CRUSH, L_LOWPASS, L_CHORUS, L_PAN, L_DRIVE, L_DELAY,
    L_RES, L_SHIMMER, L_GRAINS, L_FREEZE,        /* the heavy layers: one at a time a track (synth/layers.c) */
    L_RING, L_PHASER, L_FOLD, L_PATTERN,         /* (L_PATTERN: K1's pattern on, its kind M_PATTERN) */
    L_RESLEN,                                    /* the RESONATOR's ring length (not a layer of its own) */
    L_DOWNS, L_AMP, L_RADIO, L_PHONE, L_FORMANT, L_SPUTTER, L_GLITCH, L_TAPESTOP, L_WARP, L_COLOUR,
    L_SUBOCT, L_OCTUP,                           /* the octaver: HARMONY's and VOICING's notes on a mono preset */
    L_CHAOS,                                     /* ENGINE CHAOS: the preset's own parameters (synth.c, not a layer) */
    A_REPEATS,                                   /* NOTE REPEATS: a played note repeated on the grid */
    A_HARMONY,                                   /* HARMONY + SUB: BASS, LEAD an octave below, a fifth above from half
                                                  * way; CHORDS the root an octave down, the top up; DRUMS ratchets */
    A_VOICING,                                   /* VOICING: CHORDS open .. spread; BASS, LEAD an octave up, a fifth
                                                  * from half way; DRUMS flams */
    A_STRUM,                                     /* CHORDS: a chord's notes spread in time */
    A_LOOSE,                                     /* LOOSE TIMING: REC Q looser, playback humanised */
    A_GATE,                                      /* NOTE LENGTH: notes cut short */
    A_DRIFT,                                     /* PITCH DRIFT: slow */
    A_SCATTER,                                   /* NOTE SCATTER: a spray of short quiet repeats of the chord's notes */
    A_GHOST, A_RATCHET, A_SWING, A_FLAM,         /* DRUMS, by chance on playback */
    M_DELAY, M_PATTERN, M_RES, M_SHIMMER, M_CHORUS, M_HARMONY, M_VOICING, M_REPEAT,
    CR_NVERBS
};
#define CR_NLAYERS A_REPEATS                     /* the layers: L_WOBBLE .. L_RESLEN */
#define CR_NMODES (CR_NVERBS - M_DELAY)
extern const char *const CR_VERB_NAME[CR_NVERBS];
typedef float cr_vec_t[CR_NVERBS];

/* the seven crystal systems (§3.4), glass (no order), and three forms beyond them (K1's last patterns) */
enum { CR_CUBIC, CR_HEXAGONAL, CR_TRIGONAL, CR_TETRAGONAL, CR_ORTHORHOMBIC, CR_MONOCLINIC, CR_TRICLINIC, CR_AMORPHOUS,
       CR_QUASI, CR_DENDRITIC, CR_TWINNED,          /* (beyond the systems: K1's last three patterns, 2026-11-24) */
       CR_NZONES };
extern const char *const CR_ZONE_NAME[CR_NZONES];

/* K1's ten patterns (a crystal form each: CUBIC .. TRICLINIC, then QUASICRYSTAL, DENDRITIC, TWINNED) */
extern const char *const CR_PATTERN_NAME[CR_NPAT];
#define CR_K1_NAME "PATTERN"

/* the effects AGE and IMPURITY choose from (§1.5, 2026-11-29: two lists, AGE's first, CR_FX_NAGE of them, then
 * IMPURITY's), each one or two routes {verb, amount x 1/100}; heavy: which of the heavy layers it takes (every heavy
 * effect is AGE's, so a track has one at most) */
typedef struct { uint8_t verb; uint8_t amount; } cr_route_t;
#define CR_NROUTE 2u
enum { CR_HV_NONE, CR_HV_RES, CR_HV_SHIM, CR_HV_GRAINS, CR_HV_FREEZE };
typedef struct {
    const char *name;
    uint8_t heavy;                               /* CR_HV_* */
    cr_route_t route[CR_NROUTE];
} cr_fx_t;
extern const cr_fx_t CR_FX[];
extern const uint32_t CR_NFX;
#define CR_FX_NAGE 14u                           /* AGE's list: CR_FX[0 .. 13]; IMPURITY's: the rest */
uint32_t cr_fx_first(uint32_t knob);             /* a knob's list (0 AGE, 1 IMPURITY): its first .. */
uint32_t cr_fx_count(uint32_t knob);             /* .. and how many */

/* a gem: its own system (the lattice at K2 OFF), its colours, its timing and the two effects it starts with (CR_FX) */
typedef struct {
    const char *name;
    uint8_t sys;                                 /* its own crystal system: the lattice at K2 OFF (the picture only) */
    uint16_t main, hi;                           /* its two colours (RGB565): the lines, the highlights */
    uint8_t pal[5][3];                           /* the lattice's ink: shadow, line, highlight, bright, white-hot */
    uint8_t fx[CR_NK];                           /* AGE's and IMPURITY's effects when the gem is picked */
    float t;                                     /* its timing (§1.5): 1/16s (> 0), or -ms (free, not on the tempo) */
    float t2;                                    /* .. a second, this many 1/16s after (CALCITE's), 0 none */
    uint8_t bright, wide, grit, heavy, unstable; /* its properties, 0..100 (§1.3c): lustre, pleochroism / twins, grit,
                                                  * density, cleavage / softness */
    uint8_t wkind;                               /* its instability: CR_WK_* */
} cr_crystal_t;
enum { CR_WK_SMOOTH, CR_WK_STEPPED, CR_WK_RANDOM };

/* the character the gem gives its knob's effect (§1.3c, §1.5: the gem's whole character on either knob; HEAT's
 * reactions past half the knob); CR_CH_UNSET where nothing is said (the effect as it was there) */
enum { CH_TIME,                                  /* DELAY's echo time: 1/16s (> 0), -ms (< 0: free) */
       CH_TONE,                                  /* 0 dark .. 1 bright (0.5: as it was) */
       CH_WIDTH,                                 /* 0 mono .. 1 wide (as it was) */
       CH_FEED,                                  /* DELAY's feedback added */
       CH_WOB,                                   /* the instability, 0..1 */
       CH_WKIND,                                 /* .. its kind (CR_WK_*) */
       CH_RATE,                                  /* CHORUS's speed, x (1: as it was) */
       CH_DEPTH,                                 /* CHORUS's depth, x */
       CH_HOLD,                                  /* BITCRUSH's sample held, 0..1 */
       CR_NCHR };
#define CR_CH_UNSET (-1000.0f)
void cr_character(uint32_t gem, float x, float *ch);   /* x: the knob's amount, 0..1 */
enum { CRY_DIAMOND, CRY_BISMUTH, CRY_OBSIDIAN, CRY_STIBNITE, CRY_TOURMALINE, CRY_OPAL, CRY_PYRITE, CRY_AMETHYST,
       CRY_CALCITE, CR_NCRYSTALS };
extern const cr_crystal_t CR_CRYSTALS[CR_NCRYSTALS];

/* the system a gem's lattice shows at a K2 step (0: its own; 1..CR_STEPS: the pattern's, CUBIC .. TWINNED, glass
 * skipped) */
uint32_t cr_system(uint32_t crystal, uint32_t step);

/* a track's controls as 0..1 (the pattern: its step / CR_STEPS) */
typedef struct { float l, a, p; } cr_dev_t;
void cr_dev(const uint8_t *ctl, cr_dev_t *d);    /* ctl[CR_NCTL]: the pattern 0..CR_STEPS, AGE, IMPURITY 0..127 */

/* §3.2 (§1.5): the pattern and the two knobs' effects (fx[CR_NK], CR_FX) into the vector, then the aids the role lacks
 * passed on to ones it has. The layers a knob moves also go to sh (the gem shapes them in synth/layers.c): each knob's
 * routes (w, 0..100 a layer) and amount (x, 0..1, IMPURITY's with the bleed) */
typedef struct { uint8_t w[CR_NK][CR_NLAYERS]; float x[CR_NK]; float ch[CR_NK][CR_NCHR]; } cr_shape_t;
void cr_verbs(uint32_t gem, const uint8_t *fx, const uint8_t *ctl, float impurity_bleed, uint32_t role, cr_vec_t v,
              cr_shape_t *sh);

/* the hidden values (§3.1), kept for generation (they don't shape the sound) */
typedef struct { float order, strain; } cr_hidden_t;
float cr_tension(uint16_t chord_pcs, uint16_t home_pcs);   /* the chord's distance from home, 0 .. 1 */
void cr_hidden(const cr_dev_t *d, float tension, float bleed, cr_hidden_t *h);

/* a die: the same (seed, track, stream, a, b) always gives the same 0..255 (32-bit arithmetic only, the CPU erratum) */
enum { CRS_HARMONY, CRS_RHYTHM, CRS_MELODY, CRS_SOUND, CRS_FORM, CRS_DISPLAY };
uint32_t cr_die(uint16_t seed, uint32_t track, uint32_t stream, uint32_t a, uint32_t b);
