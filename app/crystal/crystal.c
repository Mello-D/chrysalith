/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The nine crystals (docs/DESIGN.md §1.5), their routes onto the layers (§1.4) and the playing aids, the hidden values
 * (§3.1) and the dice (§7). The routes and amounts are first guesses (§11), to be refined by ear. Part of app.c's unity
 * build. */
#include "crystal.h"

#define C565(r, g, b) (uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3)

const char *const CR_VERB_NAME[CR_NVERBS] = {
    "PITCH WOBBLE", "SATURATION", "TAPE WEAR", "CRACKLE", "BITCRUSH", "LOW-PASS", "CHORUS", "AUTO-PAN", "OVERDRIVE",
    "DELAY", "RESONATOR", "SHIMMER", "GRANULAR", "FREEZE", "RING MOD", "PHASER", "WAVEFOLDER", "PATTERN", "RING LENGTH",
    "DOWNSAMPLE", "AMP", "AM RADIO", "OLD PHONE", "FORMANT", "SPUTTER FUZZ", "GLITCH", "TAPE STOP", "ECHO WARP",
    "PLAY OF COLOUR", "SUB OCTAVE", "OCTAVE UP", "ENGINE CHAOS",
    "NOTE REPEATS", "HARMONY", "VOICING", "STRUM", "LOOSE TIMING", "NOTE LENGTH", "PITCH DRIFT", "NOTE SCATTER",
    "GHOST NOTES", "RATCHET", "SWING", "FLAM",
    "DELAY RHYTHM", "PATTERN", "RESONATOR", "SHIMMER PITCH", "CHORUS MODE", "HARMONY", "CHORD VOICING",
    "REPEAT PATTERN"};
const char *const CR_PATTERN_NAME[CR_NPAT] = {"CHOP", "ECHO TAPS", "PULSE", "RETRIGGER", "RESONATOR STEPS",
                                               "FILTER STEPS", "REVERSE", "PITCH STEPS", "HALF-SPEED",
                                               "SCRATCH"};
const char *const CR_ZONE_NAME[CR_NZONES] = {"CUBIC", "HEXAGONAL", "TRIGONAL", "TETRAGONAL", "ORTHORHOMBIC",
                                             "MONOCLINIC", "TRICLINIC", "AMORPHOUS", "QUASICRYSTAL", "DENDRITIC",
                                             "TWINNED"};

/* The effects (§1.5, the user, 2026-11-29: two lists, each knob its own; WAVEFOLDER, ECHO WARP, FREEZE, FORMANT, ENGINE
 * CHAOS, GLITCH, NOTE LENGTH, PITCH DRIFT dropped; OCTAVE new). AGE's first (how it moves: space, motion, the notes;
 * every heavy effect), then IMPURITY's (the dirt: tape, lo-fi, drive). The amounts are first guesses (§11). */
enum { FX_DELAY, FX_SHIMMER, FX_COLOUR, FX_GRAINS, FX_RES, FX_CHORUS, FX_PHASER, FX_PAN, FX_HARMONY, FX_VOICING,
       FX_OCTAVE, FX_REPEATS, FX_SCATTER, FX_STRUM,
       FX_TAPESAT, FX_CASSETTE, FX_VINYL, FX_TAPESTOP, FX_CRUSH, FX_DOWNS, FX_RADIO, FX_PHONE, FX_LOWPASS, FX_DRIVE,
       FX_AMP, FX_SPUTTER, FX_RING, FX_WOBBLE, FX_LOOSE, FX_N };
_Static_assert(FX_TAPESAT == CR_FX_NAGE, "AGE's list");
const cr_fx_t CR_FX[FX_N] = {
    {"DELAY", CR_HV_NONE, {{L_DELAY, 100}}},
    {"SHIMMER", CR_HV_SHIM, {{L_SHIMMER, 100}}},
    {"PLAY OF COLOUR", CR_HV_SHIM, {{L_COLOUR, 100}}},
    {"GRANULAR", CR_HV_GRAINS, {{L_GRAINS, 100}}},
    {"RESONATOR", CR_HV_RES, {{L_RES, 100}, {L_RESLEN, 100}}},
    {"CHORUS", CR_HV_NONE, {{L_CHORUS, 100}}},
    {"PHASER", CR_HV_NONE, {{L_PHASER, 100}}},
    {"AUTO-PAN", CR_HV_NONE, {{L_PAN, 100}}},
    {"HARMONY", CR_HV_NONE, {{A_HARMONY, 100}}},
    {"VOICING", CR_HV_NONE, {{A_VOICING, 100}}},
    {"OCTAVE", CR_HV_NONE, {{L_SUBOCT, 100}}},   /* (always an octave down: the octaver's sub on every role) */
    {"NOTE REPEATS", CR_HV_NONE, {{A_REPEATS, 100}}},
    {"NOTE SCATTER", CR_HV_NONE, {{A_SCATTER, 100}}},
    {"STRUM", CR_HV_NONE, {{A_STRUM, 100}}},
    {"TAPE SATURATION", CR_HV_NONE, {{L_SAT, 100}, {L_WEAR, 55}}},
    {"CASSETTE", CR_HV_NONE, {{L_WOBBLE, 75}, {L_WEAR, 70}}},
    {"VINYL", CR_HV_NONE, {{L_CRACKLE, 100}, {L_WOBBLE, 22}}},
    {"TAPE STOP", CR_HV_NONE, {{L_TAPESTOP, 100}}},
    {"BITCRUSH", CR_HV_NONE, {{L_CRUSH, 100}, {L_CRACKLE, 80}}},
    {"DOWNSAMPLE", CR_HV_NONE, {{L_DOWNS, 100}}},
    {"AM RADIO", CR_HV_NONE, {{L_RADIO, 100}}},
    {"OLD PHONE", CR_HV_NONE, {{L_PHONE, 100}}},
    {"LOW-PASS", CR_HV_NONE, {{L_LOWPASS, 100}}},
    {"OVERDRIVE", CR_HV_NONE, {{L_DRIVE, 100}}},
    {"AMP", CR_HV_NONE, {{L_AMP, 100}}},
    {"SPUTTER FUZZ", CR_HV_NONE, {{L_SPUTTER, 100}}},
    {"RING MOD", CR_HV_NONE, {{L_RING, 100}}},
    {"PITCH WOBBLE", CR_HV_NONE, {{L_WOBBLE, 100}}},
    {"LOOSE TIMING", CR_HV_NONE, {{A_LOOSE, 100}}},
};
const uint32_t CR_NFX = FX_N;
uint32_t cr_fx_first(uint32_t knob) { return knob ? CR_FX_NAGE : 0u; }
uint32_t cr_fx_count(uint32_t knob) { return knob ? FX_N - CR_FX_NAGE : CR_FX_NAGE; }

/* The nine gems (the user's, 2026-11-23; DIAMOND, AMETHYST GEODE, CALCITE in, MALACHITE, SELENITE out, 2026-11-29).
 * K2's pattern is the same on every gem; the gem's two effects are where AGE and IMPURITY start (any of each list
 * can be chosen, §1.5), its timing is their time and the grid AGE moves on, and it shapes whatever they hold
 * (synth/layers.c ly_shape). A gem's own system is only the picture now, its mineral's: diamond and pyrite cubic,
 * bismuth, tourmaline, amethyst (quartz) and calcite trigonal, stibnite orthorhombic, black opal's silica spheres
 * packed hexagonally, obsidian a glass (none). The new three's colours and properties are first guesses. */
const cr_crystal_t CR_CRYSTALS[CR_NCRYSTALS] = {
    {"DIAMOND", CR_CUBIC, C565(175, 205, 240), C565(255, 175, 235),
     {{30, 40, 72}, {175, 205, 240}, {255, 175, 235}, {230, 245, 255}, {255, 255, 255}},
     {FX_DELAY, FX_DRIVE}, 1.0f, 0.0f, 100, 55, 5, 40, 10, CR_WK_STEPPED},
    {"BISMUTH", CR_TRIGONAL, C565(40, 200, 205), C565(245, 120, 215),
     {{40, 25, 110}, {40, 200, 205}, {245, 120, 215}, {255, 215, 110}, {255, 250, 230}},
     {FX_GRAINS, FX_DOWNS}, 3.0f, 0.0f, 90, 35, 80, 90, 30, CR_WK_STEPPED},
    {"OBSIDIAN", CR_AMORPHOUS, C565(150, 130, 210), C565(255, 95, 40),
     {{40, 22, 60}, {150, 130, 210}, {255, 70, 30}, {255, 175, 70}, {255, 245, 215}},
     {FX_PHASER, FX_CRUSH}, -333.0f, 0.0f, 30, 20, 70, 60, 80, CR_WK_SMOOTH},
    {"STIBNITE", CR_ORTHORHOMBIC, C565(100, 135, 210), C565(160, 245, 255),
     {{20, 26, 70}, {100, 135, 210}, {160, 245, 255}, {215, 250, 255}, {255, 255, 255}},
     {FX_RES, FX_RING}, 0.5f, 0.0f, 85, 15, 30, 50, 75, CR_WK_SMOOTH},
    {"TOURMALINE", CR_TRIGONAL, C565(80, 215, 115), C565(255, 85, 155),
     {{15, 60, 30}, {80, 215, 115}, {255, 85, 155}, {255, 165, 205}, {255, 235, 245}},
     {FX_VOICING, FX_AMP}, 4.0f, 0.0f, 65, 100, 20, 30, 10, CR_WK_STEPPED},
    {"BLACK OPAL", CR_HEXAGONAL, C565(30, 190, 140), C565(255, 115, 60),
     {{18, 20, 80}, {30, 190, 140}, {255, 115, 60}, {255, 200, 120}, {255, 245, 220}},
     {FX_SHIMMER, FX_CASSETTE}, 4.0f / 3.0f, 0.0f, 70, 70, 40, 40, 85, CR_WK_SMOOTH},
    {"PYRITE", CR_CUBIC, C565(200, 160, 65), C565(255, 240, 170),
     {{60, 40, 18}, {200, 160, 65}, {255, 225, 120}, {255, 245, 195}, {255, 255, 255}},
     {FX_HARMONY, FX_TAPESAT}, 2.0f, 0.0f, 80, 60, 80, 80, 20, CR_WK_STEPPED},
    {"AMETHYST GEODE", CR_TRIGONAL, C565(150, 95, 215), C565(235, 205, 255),
     {{40, 20, 72}, {150, 95, 215}, {235, 205, 255}, {245, 235, 255}, {255, 255, 255}},
     {FX_OCTAVE, FX_PHONE}, 8.0f, 0.0f, 45, 40, 35, 35, 25, CR_WK_SMOOTH},
    {"CALCITE", CR_TRIGONAL, C565(235, 145, 70), C565(120, 230, 235),
     {{70, 35, 15}, {235, 145, 70}, {120, 230, 235}, {255, 215, 150}, {255, 250, 235}},
     {FX_CHORUS, FX_VINYL}, 2.0f, 1.0f, 55, 100, 25, 30, 60, CR_WK_STEPPED},
};

uint32_t cr_system(uint32_t crystal, uint32_t step)
{
    uint32_t p = step ? (step - 1u) / CR_NRHY % CR_NPAT : 0u;   /* (the patterns past the seven systems: glass's place
                                                                  * skipped) */
    return step ? (p < CR_AMORPHOUS ? p : p + 1u) : CR_CRYSTALS[crystal % CR_NCRYSTALS].sys;
}

static float cr_clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static float cr_sm(float x)                       /* smoothstep, clamped */
{
    x = cr_clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

void cr_dev(const uint8_t *ctl, cr_dev_t *d)
{
    d->l = (float)(ctl[0] > CR_STEPS ? CR_STEPS : ctl[0]) * (1.0f / (float)CR_STEPS);
    d->a = (float)ctl[1] * (1.0f / 127.0f);
    d->p = (float)ctl[2] * (1.0f / 127.0f);
}

/* the aids a role has, and where one it lacks goes (§1.3: "the role's own aid takes it") [guess] */
#define AID_BIT(v) (1u << ((v) - A_REPEATS))
static const uint32_t ROLE_AIDS[CR_NROLES] = {
    AID_BIT(A_REPEATS) | AID_BIT(A_HARMONY) | AID_BIT(A_VOICING) | AID_BIT(A_STRUM) | AID_BIT(A_LOOSE) |
        AID_BIT(A_GATE) | AID_BIT(A_DRIFT) | AID_BIT(A_SCATTER),
    AID_BIT(A_REPEATS) | AID_BIT(A_HARMONY) | AID_BIT(A_VOICING) | AID_BIT(A_LOOSE) | AID_BIT(A_GATE) |
        AID_BIT(A_DRIFT) | AID_BIT(A_SCATTER),
    AID_BIT(A_REPEATS) | AID_BIT(A_HARMONY) | AID_BIT(A_VOICING) | AID_BIT(A_LOOSE) | AID_BIT(A_GATE) |
        AID_BIT(A_DRIFT) | AID_BIT(A_SCATTER),
    AID_BIT(A_LOOSE) | AID_BIT(A_GATE) | AID_BIT(A_GHOST) | AID_BIT(A_RATCHET) | AID_BIT(A_SWING) | AID_BIT(A_FLAM),
    AID_BIT(A_REPEATS) | AID_BIT(A_HARMONY) | AID_BIT(A_VOICING) | AID_BIT(A_STRUM) | AID_BIT(A_LOOSE) |
        AID_BIT(A_GATE) | AID_BIT(A_DRIFT) | AID_BIT(A_SCATTER),                      /* GUITAR: as CHORDS */
};
static uint32_t role_aids(uint32_t role) { return ROLE_AIDS[role % CR_NROLES]; }
static void aid_pass(float *v, uint32_t has, uint32_t from, uint32_t to, float k)
{
    if (!(has & AID_BIT(from)) && v[from] != 0.0f) {
        if (has & AID_BIT(to))
            v[to] = cr_clamp(v[to] + k * v[from], 0.0f, 1.0f);
        v[from] = 0.0f;
    }
}

/* §1.3c's rules, §1.5's way (2026-11-29): one knob an effect, so the gem's whole character reaches it: its timing
 * (the effect's own time; CHORUS's speed from it), heavy (the stairs), bright, wide and grit; and past half the knob
 * (x) HEAT's reactions, by the gem's unstable and its kind (HEAT itself is gone) */
void cr_character(uint32_t gem, float x, float *ch)
{
    const cr_crystal_t *c = &CR_CRYSTALS[gem % CR_NCRYSTALS];
    const float top = cr_clamp((x - 0.5f) * 2.0f, 0.0f, 1.0f);
    uint32_t i;
    for (i = 0; i < CR_NCHR; i++)
        ch[i] = CR_CH_UNSET;
    ch[CH_TIME] = c->t;
    ch[CH_RATE] = c->t > 0.0f ? cr_clamp(2.0f / c->t, 0.25f, 3.0f) : 0.3f;   /* (a step of 1/8: as it was) */
    ch[CH_HOLD] = (float)c->heavy * 0.01f;
    ch[CH_TONE] = (float)c->bright * 0.01f;
    ch[CH_WIDTH] = 0.1f + 0.9f * (float)c->wide * 0.01f;
    ch[CH_DEPTH] = 0.4f + 1.6f * (float)c->grit * 0.01f;
    if (top > 0.0f) {
        const float u = (float)c->unstable * 0.01f;
        ch[CH_FEED] = (0.03f + 0.25f * u) * top;
        ch[CH_WOB] = (0.25f + 0.75f * u) * top;
        ch[CH_WKIND] = (float)c->wkind;
    }
}

void cr_verbs(uint32_t gem, const uint8_t *fx, const uint8_t *ctl, float bleed, uint32_t role, cr_vec_t v, cr_shape_t *sh)
{
    uint32_t i, j, k1 = ctl[0] > CR_STEPS ? CR_STEPS : ctl[0], aids = role_aids(role);
    for (i = 0; i < CR_NVERBS; i++)
        v[i] = 0.0f;
    for (i = 0; i < CR_NK; i++) {
        sh->x[i] = 0.0f;
        for (j = 0; j < CR_NLAYERS; j++)
            sh->w[i][j] = 0;
        for (j = 0; j < CR_NCHR; j++)
            sh->ch[i][j] = CR_CH_UNSET;
    }
    if (k1) {                                                     /* the pattern, the same on every gem */
        v[M_PATTERN] = (float)k1;
        v[L_PATTERN] = 1.0f;
    }
    for (i = 0; i < CR_NK; i++) {                                 /* AGE, IMPURITY: their effects' amounts
                                                                   * (IMPURITY's with the bleed, §5), each from its own
                                                                   * list */
        const cr_fx_t *f = &CR_FX[fx[i] % FX_N];
        float x = (float)ctl[i + 1u] * (1.0f / 127.0f);
        if (i == 1u)
            x = cr_clamp(x + bleed, 0.0f, 1.0f);
        sh->x[i] = x;
        cr_character(gem, x, sh->ch[i]);
        for (j = 0; j < CR_NROUTE; j++)
            if (f->route[j].amount) {
                uint32_t a = f->route[j].amount;
                if (j && f->route[j].verb == L_CRACKLE) {          /* (the gem's grit: the crackle beside) */
                    a = a * (30u + 140u * CR_CRYSTALS[gem % CR_NCRYSTALS].grit / 100u) / 100u;
                    a = a > 100u ? 100u : a;
                }
                v[f->route[j].verb] += (float)a * 0.01f * x;
                if (f->route[j].verb < CR_NLAYERS)
                    sh->w[i][f->route[j].verb] = (uint8_t)a;
            }
    }
    for (i = 0; i < M_DELAY; i++)
        v[i] = cr_clamp(v[i], 0.0f, 1.0f);
    if (role == CR_DRUMS) {                                       /* DRUMS: the aids a gem names become the kit's
                                                                   * [guess]: HARMONY -> RATCHET, VOICING -> FLAM,
                                                                   * REPEATS -> GHOST, STRUM -> FLAM, SCATTER -> GHOST */
        static const uint8_t DRUM_FROM[][2] = {{A_HARMONY, A_RATCHET}, {A_VOICING, A_FLAM}, {A_REPEATS, A_GHOST},
                                               {A_STRUM, A_FLAM}, {A_SCATTER, A_GHOST}};
        for (i = 0; i < sizeof DRUM_FROM / sizeof DRUM_FROM[0]; i++)
            aid_pass(v, aids, DRUM_FROM[i][0], DRUM_FROM[i][1], 1.0f);
    }
    aid_pass(v, aids, A_STRUM, A_LOOSE, 1.0f);                    /* BASS, LEAD: a strum is looser timing */
    for (i = A_REPEATS; i < M_DELAY; i++)                         /* (an aid the role lacks: none) */
        if (!(aids & AID_BIT(i)))
            v[i] = 0.0f;
}

static uint32_t cr_pop(uint32_t x)
{
    uint32_t n = 0;
    for (; x; x &= x - 1u)
        n++;
    return n;
}

float cr_tension(uint16_t pcs, uint16_t home)
{
    uint32_t n = cr_pop(pcs);
    return n ? 1.0f - (float)cr_pop((uint32_t)(pcs & home)) / (float)n : 0.0f;
}

/* §3.1 as written: order and strain, for the crystal view and generation (steps 7 and 8) */
void cr_hidden(const cr_dev_t *d, float tension, float bleed, cr_hidden_t *h)
{
    h->order = cr_sm(0.10f + 0.65f * (1.0f - d->p) + 0.30f * d->a);
    h->strain = cr_clamp(0.4f * d->p + 0.6f * tension + bleed, 0.0f, 1.0f);
}

uint32_t cr_die(uint16_t seed, uint32_t track, uint32_t stream, uint32_t a, uint32_t b)
{
    uint32_t x = (uint32_t)seed * 0x9E3779B1u ^ track * 0x85EBCA77u ^ stream * 0xC2B2AE3Du ^ a * 0x27D4EB2Fu ^
                 b * 0x165667B1u;
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    x *= 0x297A2D39u;
    x ^= x >> 15;
    return x >> 24;
}
