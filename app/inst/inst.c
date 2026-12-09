/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The instruments' list (inst.h): every engine of Yehnah's, played as its presets design it (docs/DESIGN.md §1.1). Part
 * of app.c's unity build. */
#include "inst.h"
#include "fm6.c"
#include "drum.c"

#define IN_(n, suit) static const inst_t INST_##n = {#n, SYN_##n, suit};
IN_(ACID, 0)
IN_(ANALOG, 0)
IN_(ANIMAL, 0)
IN_(DIGITAL, 0)
IN_(DRIFT, 0)
IN_(GUITAR, 0)
IN_(HYBRID, 0)
IN_(JUNO, 0)
IN_(KALIMBA, 0)
IN_(LOFI, 0)
IN_(MINI, 0)
IN_(MODAL, 0)
IN_(NOISE, 0)
IN_(OMNI, 0)
IN_(PHASE, 0)
IN_(PLAITS, 0)
IN_(PROPHET, 0)
IN_(STRINGS, 0)
IN_(TERRAIN, 0)
IN_(VECTOR, 0)
IN_(VOICE, 0)
IN_(VPS, 0)
IN_(WHEEL, 0)
IN_(WSEQ, 0)
IN_(SUPER, 0)
IN_(ALLOY, 0)
#undef IN_

const inst_t *const INSTS[IN_N] = {
    &INST_ACID, &INST_ANALOG, &INST_ANIMAL, &INST_DIGITAL, &INST_DRIFT, &INST_DRUM, &INST_FM6, &INST_GUITAR,
    &INST_HYBRID, &INST_JUNO, &INST_KALIMBA, &INST_LOFI, &INST_MINI, &INST_MODAL, &INST_NOISE, &INST_OMNI,
    &INST_PHASE, &INST_PLAITS, &INST_PROPHET, &INST_STRINGS, &INST_TERRAIN, &INST_VECTOR, &INST_VOICE, &INST_VPS, &INST_WHEEL, &INST_WSEQ, &INST_SUPER, &INST_ALLOY};

static int in_name_eq(const char *a, const char *b)   /* (no strcmp on the device) */
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/* the gem a sound type suits, where the instrument names none for the preset [guess]: basses AMETHYST GEODE, leads and
 * arps BISMUTH, pads harps plucks and voices BLACK OPAL, keys pianos and winds PYRITE, organs and guitars TOURMALINE,
 * bells DIAMOND, strings STIBNITE, brass and FX OBSIDIAN, mallets AMETHYST GEODE; drums and the rest CALCITE */
static const uint8_t IN_TYPE_GEM[SYN_NTYPES] = {
    [SYN_T_NONE] = CRY_CALCITE, [SYN_T_BASS] = CRY_AMETHYST, [SYN_T_LEAD] = CRY_BISMUTH, [SYN_T_PAD] = CRY_OPAL,
    [SYN_T_KEYS] = CRY_PYRITE, [SYN_T_PIANO] = CRY_PYRITE, [SYN_T_ORGAN] = CRY_TOURMALINE, [SYN_T_PLUCK] = CRY_OPAL,
    [SYN_T_GUITAR] = CRY_TOURMALINE, [SYN_T_HARP] = CRY_OPAL, [SYN_T_BELL] = CRY_DIAMOND, [SYN_T_MALLET] = CRY_AMETHYST,
    [SYN_T_STRINGS] = CRY_STIBNITE, [SYN_T_BRASS] = CRY_OBSIDIAN, [SYN_T_WIND] = CRY_PYRITE, [SYN_T_VOICE] = CRY_OPAL,
    [SYN_T_ARP] = CRY_BISMUTH, [SYN_T_DRUM] = CRY_CALCITE, [SYN_T_FX] = CRY_OBSIDIAN, [SYN_T_INIT] = CRY_CALCITE,
    [SYN_T_ACOUSTIC] = CRY_CALCITE};

uint32_t in_suits(uint32_t inst, uint32_t preset)
{
    const inst_t *in = INSTS[inst % IN_N];
    const char *pn = synth_preset_name(in->engine, preset);
    uint32_t i, c;
    for (i = 0; in->suit && in->suit[i][0]; i++)
        if (in_name_eq(in->suit[i][0], pn))
            for (c = 0; c < CR_NCRYSTALS; c++)
                if (in_name_eq(CR_CRYSTALS[c].name, in->suit[i][1]))
                    return c;
    return IN_TYPE_GEM[synth_preset_type(in->engine, preset) % SYN_NTYPES];
}
