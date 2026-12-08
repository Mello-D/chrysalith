/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* DRUM: Yehnah's drum engine (yh/eng_drum.c), its presets the kits: DRUM-X's, LCD-4's (808 909 ARCADE BOX) and the
 * SMPL kits (the Karoryfer samples). On the DRUMS track only (§2.3). The kit plays as designed; the controls add
 * layers on its bus (§1.4) and its aids (GHOST RATCHET GROOVE FLAM, app.c). Part of app.c's unity build. */
#include "inst.h"

static const char *const DRUM_SUIT[][2] = {{0, 0}};   /* (every kit: CALCITE) */

static const inst_t INST_DRUM = {"DRUM", SYN_DRUM, DRUM_SUIT};
