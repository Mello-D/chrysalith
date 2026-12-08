/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* FM6 (Yehnah's, six operators): played as the preset designs it; the controls reach it through the layers only
 * (docs/DESIGN.md §1.4). Part of app.c's unity build. */
#include "inst.h"

/* the crystal each preset suits (§1.3) [guess] */
static const char *const FM6_SUIT[][2] = {
    {"TINE EP", "PYRITE"}, {"GLASS BELL", "DIAMOND"}, {"ROUND BASS", "AMETHYST GEODE"}, {"BRASS SECT", "OBSIDIAN"},
    {"SOFT PAD", "BLACK OPAL"}, {"WOOD BARS", "AMETHYST GEODE"}, {"DRAWBARS", "TOURMALINE"}, {"NYLON PICK", "TOURMALINE"},
    {"TINE EP 2", "PYRITE"}, {"BRASS SECT 2", "OBSIDIAN"}, {"SOLID BASS", "AMETHYST GEODE"}, {"BELLS", "STIBNITE"},
    {"CLAVINET", "BISMUTH"}, {"STRINGS", "STIBNITE"}, {"GLASS PAD", "BLACK OPAL"}, {"SYNC LEAD", "BISMUTH"},
    {"FM HARP", "BLACK OPAL"}, {"FM KALIMBA", "BLACK OPAL"}, {"FLUTE", "PYRITE"}, {"STEEL DRUM", "TOURMALINE"},
    {"SAW BASS", "OBSIDIAN"}, {"TUBULAR", "DIAMOND"}, {0, 0}};

static const inst_t INST_FM6 = {"FM6", SYN_FM6, FM6_SUIT};
