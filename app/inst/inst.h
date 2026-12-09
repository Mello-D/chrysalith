/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's instruments (docs/DESIGN.md §1.1): each is an engine and its presets, played AS DESIGNED: nothing the
 * controls do reaches into it (the user, 2026-11-22: the controls add layers on top, synth/layers.c). Per preset the
 * crystal it suits (§1.3: used while a track has none picked). Part of app.c's unity build. */
#pragma once
#include <stdint.h>
#include "../synth/synth.h"
#include "../crystal/crystal.h"

typedef struct {
    const char *name;
    uint32_t engine;                             /* SYN_FM6 .. */
    const char *const (*suit)[2];                /* {preset name, crystal name} pairs, 0-terminated */
} inst_t;

/* every engine of Yehnah's an instrument, in synth.h's order (A to Z): IN_x is SYN_x (DRUM on the DRUMS track only, and
 * only it there) */
enum { IN_ACID, IN_ANALOG, IN_ANIMAL, IN_DIGITAL, IN_DRIFT, IN_DRUM, IN_FM6, IN_GUITAR, IN_HYBRID, IN_JUNO, IN_KALIMBA, IN_LOFI,
       IN_MINI, IN_MODAL, IN_NOISE, IN_OMNI, IN_PHASE, IN_PLAITS, IN_PROPHET, IN_STRINGS, IN_TERRAIN, IN_VECTOR, IN_VOICE, IN_VPS, IN_WHEEL, IN_WSEQ, IN_SUPER, IN_ALLOY, IN_N };
_Static_assert(IN_N == SYN_NENGINES && IN_DRUM == SYN_DRUM && IN_FM6 == SYN_FM6, "an instrument an engine");
extern const inst_t *const INSTS[IN_N];
uint32_t in_suits(uint32_t inst, uint32_t preset);   /* the gem a preset suits (its instrument's table, else by its
                                                      * sound type, else CALCITE) */
