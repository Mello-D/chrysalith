/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* Every instrument's presets, as synth.c has them (for tools/renders/yehnah_ab.py): a line a preset,
 *   ENGINE_INDEX YEHNAH_ENGINE PRESET TYPE ARP NAME
 * (synth.h's engine, Yehnah's engine number, the preset, its type SYN_T_*, 1 if it sets the arp, its name).
 * Built on the host with app/synth/synth.c (see yehnah_ab.py). */
#include <stdio.h>
#include <stdint.h>
uint32_t plat_core(void) { return 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }
#include "synth.c"
int main(void)
{
    uint32_t e, p;
    int16_t a[8];
    synth_init();
    for (e = 0; e < SYN_NENGINES; e++)
        for (p = 0; p < synth_npresets(e); p++) {
            synth_sound(0, e, p);
            printf("%u %u %u %u %d %s\n", e, SYN_ENGI[e], p, synth_preset_type(e, p), synth_part_arp(0, a), synth_preset_name(e, p));
        }
    return 0;
}
