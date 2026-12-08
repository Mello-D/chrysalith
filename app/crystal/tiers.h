/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The right notes, made easy (docs/DESIGN.md §2.2): the chord set's scale, each chord's notes sorted into tiers for
 * BASS and LEAD, and the key maps (WHITE, LIGHT, GUIDE) that lay them on the FM-1's 27 keys. Pure functions over
 * pitch classes: no synth, no hardware (the app gives each chord as cr_chord_t; the host tests check them). */
#pragma once
#include <stdint.h>

enum { CR_BASS, CR_LEAD };                       /* the roles that follow the chords */
enum { CR_WHITE, CR_LIGHT, CR_GUIDE, CR_RUN, CR_NKMODES };   /* the key modes (WHITE the default; RUN: every good note up the white keys) */
enum { CR_AVOID, CR_T1, CR_T2, CR_T3 };          /* tiers: 1 the best .. 3 passing; CR_AVOID the rest */

typedef struct {
    uint16_t pcs;                                /* the chord's pitch classes, bit pc (0 = C) */
    uint8_t root, bass;                          /* its root and its lowest note, pitch classes */
} cr_chord_t;

/* the set's scale: the 7 pitch classes its chords use most (chord 1's always in), as bits */
uint16_t cr_scale(const cr_chord_t *set, uint32_t n);
/* a chord's tiers for a role: tier[pc] = CR_T1 .. CR_T3, or CR_AVOID */
void cr_tiers(uint32_t role, const cr_chord_t *c, uint16_t scale, uint8_t *tier);

/* the 27 keys (key 0 = F3) for a mode: the note each plays (-1 silent) and its light (0 dark, 1 dim, 2 mid,
 * 3 bright). WHITE lays tier 1 up the left 8 white keys, tiers 1 and 2 up the right 8, tier 3 up the black keys (at
 * most three octaves over white_base; past it silent), each from the first note at or above white_base; LIGHT and
 * GUIDE are chromatic from chrom_base (key 0's note), GUIDE moving an avoided key to the nearest note that is not */
#define CR_NKEYS 27u
typedef struct { int8_t note[CR_NKEYS]; uint8_t lvl[CR_NKEYS]; } cr_keymap_t;
/* tier_black: the tiers the WHITE layout's black keys choose their notes by (the same as tier, or the lead's with its
 * tensions as passing notes: the black keys then never run out of notes); the keys are lit by tier */
void cr_keymap(uint32_t mode, int32_t white_base, int32_t chrom_base, const uint8_t *tier, const uint8_t *tier_black,
               cr_keymap_t *m);

/* RUN (the user, 2026-12-04): WHITE's tiers, laid in order. The 16 white keys climb through every tier 1 and 2 note of the
 * chord, lowest to highest, from start_pc (the chord's root, a BASS's lowest note) at or above base, round again an
 * octave up when the last is reached; the lights by place in the round: its first note lvl 3, its last 1, the others 2.
 * The black keys as WHITE's: the tier 3 notes (by tier_black) rising from base, no more than three octaves over it. */
void cr_keymap_run(const uint8_t *tier, const uint8_t *tier_black, uint32_t start_pc, int32_t base, cr_keymap_t *m);
