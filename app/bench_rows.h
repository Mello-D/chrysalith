/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The bench's rows (bench.h): BN_ROW(id, name, level). A name's dots are its place in the table (tools/bench/bench.py
 * nests and sums by them); level 1 rows are timed in every bench build, level 2 only with CHRYS_BENCH 2. A row is
 * what its stage costs alone unless it says "(all)": then the rows under it are inside it. */
/* the audio half (app.c app_render), the synth's events and chunk (synth.c) */
BN_ROW(BN_APP, "app (all)", 1)                     /* app_render: everything the audio half runs */
BN_ROW(BN_APP_SEQ, "app.seq", 1)                   /* midi_in, the playhead, seq_render, pend_render, arp_render */
BN_ROW(BN_EVENTS, "synth.events", 1)               /* synth_render: the load guard's shed and the notes in */
BN_ROW(BN_CHUNK, "synth.chunk (all)", 1)           /* render_chunk: on the host the second core's job inside it */
BN_ROW(BN_PLAN, "synth.plan", 1)                   /* syn_plan and the notes for the gem's shaping */
BN_ROW(BN_JOB, "split.job (all)", 1)               /* parts_job: the second core's whole job */
BN_ROW(BN_WAIT, "split.wait", 1)                  /* (no timer: the time this core would wait for the job, each
                                                    * chunk: the job less this core's work meanwhile; the device's
                                                    * readout is this core's, its wait in it) */
BN_ROW(BN_SPLITV, "split.voices (all)", 1)         /* split_voices: the split part's voices (on the second core) */
BN_ROW(BN_SPLITFX, "split.fx (all)", 1)            /* split_fx: the split part's layers a chunk late, its mix in */
BN_ROW(BN_SPLITV_PB, "split.voices.blocks", 1)     /* .. split_voices' part_blocks (also in their part's voices) */
BN_ROW(BN_SPLITFX_LY, "split.fx.layers", 1)        /* .. split_fx's lay_blocks (also in their part's fx) */
BN_ROW(BN_PARTS, "parts (all)", 1)                 /* parts_into: a core's parts, their sums */
BN_ROW(BN_PLATE, "plate", 1)                       /* the plate (mi_reverb), its send in and sleep test */
BN_ROW(BN_MIX, "mix", 1)                           /* after the wait: the sums, the weights, the click, the mix out */

/* each part's voices (part_block) and effects (lay_block), whichever core ran them */
BN_ROW(BN_VOX0, "part0.voices (all)", 1)
BN_ROW(BN_FX0, "part0.fx (all)", 1)
BN_ROW(BN_VOX1, "part1.voices (all)", 1)
BN_ROW(BN_FX1, "part1.fx (all)", 1)
BN_ROW(BN_VOX2, "part2.voices (all)", 1)
BN_ROW(BN_FX2, "part2.fx (all)", 1)
BN_ROW(BN_VOX3, "part3.voices (all)", 1)
BN_ROW(BN_FX3, "part3.fx (all)", 1)
BN_ROW(BN_VOX4, "part4.voices (all)", 1)
BN_ROW(BN_FX4, "part4.fx (all)", 1)
BN_ROW(BN_VOX5, "part5.voices (all)", 1)
BN_ROW(BN_FX5, "part5.fx (all)", 1)
/* inside part_block (level 2): summed over the parts */
BN_ROW(BN_PB_PRE, "voices.part_pre", 2)            /* the tune's glide, ENGINE CHAOS, engine_block, mod_begin */
BN_ROW(BN_PB_POST, "voices.mod_end", 2)            /* mod_end, the busy count */
BN_ROW(BN_TR_PRE, "voices.track_pre", 2)           /* track_render up to the voices: bends, LFO, the engine's block */
BN_ROW(BN_TR_VMOD, "voices.voice_mod", 2)          /* each voice's modulation before its render */
BN_ROW(BN_TR_POST, "voices.track_post", 2)         /* the part's filter and phaser (track_post, track_phaser) */
BN_ROW(BN_FM6_OPS, "voices.eng.FM6.ops", 2)        /* inside FM6's render: the six operators (fm6_core_render) */
/* each engine's render, a voice at a time (Yehnah's engine numbers: synth.c names them) */
BN_ROW(BN_ENG0, "voices.eng.0", 2)
BN_ROW(BN_ENG1, "voices.eng.1", 2)
BN_ROW(BN_ENG2, "voices.eng.2", 2)
BN_ROW(BN_ENG3, "voices.eng.3", 2)
BN_ROW(BN_ENG4, "voices.eng.4", 2)
BN_ROW(BN_ENG5, "voices.eng.5", 2)
BN_ROW(BN_ENG6, "voices.eng.6", 2)
BN_ROW(BN_ENG7, "voices.eng.7", 2)
BN_ROW(BN_ENG8, "voices.eng.8", 2)
BN_ROW(BN_ENG9, "voices.eng.9", 2)
BN_ROW(BN_ENG10, "voices.eng.10", 2)
BN_ROW(BN_ENG11, "voices.eng.11", 2)
BN_ROW(BN_ENG12, "voices.eng.12", 2)
BN_ROW(BN_ENG13, "voices.eng.13", 2)
BN_ROW(BN_ENG14, "voices.eng.14", 2)
BN_ROW(BN_ENG15, "voices.eng.15", 2)
BN_ROW(BN_ENG16, "voices.eng.16", 2)
BN_ROW(BN_ENG17, "voices.eng.17", 2)
BN_ROW(BN_ENG18, "voices.eng.18", 2)
BN_ROW(BN_ENG19, "voices.eng.19", 2)
BN_ROW(BN_ENG20, "voices.eng.20", 2)
BN_ROW(BN_ENG21, "voices.eng.21", 2)
BN_ROW(BN_ENG22, "voices.eng.22", 2)
BN_ROW(BN_ENG23, "voices.eng.23", 2)
BN_ROW(BN_ENG24, "voices.eng.24", 2)
BN_ROW(BN_ENG25, "voices.eng.25", 2)
BN_ROW(BN_ENG26, "voices.eng.26", 2)
BN_ROW(BN_ENG27, "voices.eng.27", 2)
BN_ROW(BN_ENG28, "voices.eng.28", 2)
BN_ROW(BN_ENG29, "voices.eng.29", 2)
/* inside lay_block (level 2): summed over the parts */
BN_ROW(BN_LY_SHAPE, "fx.shape", 2)                 /* the gem's shaping, ENGINE CHAOS's character */
BN_ROW(BN_LY_GLIDE, "fx.glide", 2)                 /* the layers' targets and glide */
BN_ROW(BN_LY_OFF, "fx.off", 2)                     /* a block with no layer on, or asleep: out early */
BN_ROW(BN_LY_SETUP, "fx.setup", 2)                 /* switching on, the sleep test, the ring's owner, the character
                                                    * values (lay_c1), the coefficients */
BN_ROW(BN_LY_HEAD, "fx.head", 2)                   /* ly_head: the sound in, the clock, K1's amount */
BN_ROW(BN_LY_AGC, "fx.chain.level_in", 2)          /* the grit's level in (the level out: fx.chain.AGC) */
BN_ROW(BN_LY_AGCO, "fx.chain.AGC", 2)              /* the grit's level matched out (ly_c_agc) */
BN_ROW(BN_LY_THRU, "fx.out_mono", 2)               /* no stereo layer: the sound out */
BN_ROW(BN_LY_WIDTH, "fx.end.width", 2)             /* CHORUS's width (IMPURITY), or the sound into both sides */
BN_ROW(BN_LY_END, "fx.end.out", 2)                 /* the stereo out, the dropouts' block steps, the sleep test */
/* each layer's own pass (layers.c's chain, the ring's pass, the stereo end) */
BN_ROW(BN_L0, "fx.chain.WOBBLE", 2)
BN_ROW(BN_L1, "fx.chain.SAT", 2)
BN_ROW(BN_L2, "fx.chain.WEAR", 2)
BN_ROW(BN_L3, "fx.chain.CRACKLE", 2)
BN_ROW(BN_L4, "fx.chain.CRUSH", 2)
BN_ROW(BN_L5, "fx.chain.LOWPASS", 2)
BN_ROW(BN_L6, "fx.end.CHORUS", 2)
BN_ROW(BN_L7, "fx.end.PAN", 2)
BN_ROW(BN_L8, "fx.chain.DRIVE", 2)
BN_ROW(BN_L9, "fx.end.DELAY", 2)
BN_ROW(BN_L10, "fx.ring.RES", 2)
BN_ROW(BN_L11, "fx.ring.SHIMMER", 2)
BN_ROW(BN_L12, "fx.ring.GRAINS", 2)
BN_ROW(BN_L13, "fx.ring.FREEZE", 2)
BN_ROW(BN_L14, "fx.chain.RING", 2)
BN_ROW(BN_L15, "fx.end.PHASER", 2)
BN_ROW(BN_L16, "fx.chain.FOLD", 2)
BN_ROW(BN_L17, "fx.pattern.PATTERN", 2)
BN_ROW(BN_L18, "fx.chain.RESLEN", 2)
BN_ROW(BN_L19, "fx.chain.DOWNS", 2)
BN_ROW(BN_L20, "fx.chain.AMP", 2)
BN_ROW(BN_L21, "fx.chain.RADIO", 2)
BN_ROW(BN_L22, "fx.chain.PHONE", 2)
BN_ROW(BN_L23, "fx.chain.FORMANT", 2)
BN_ROW(BN_L24, "fx.chain.SPUTTER", 2)
BN_ROW(BN_L25, "fx.pattern.GLITCH", 2)
BN_ROW(BN_L26, "fx.pattern.TAPESTOP", 2)
BN_ROW(BN_L27, "fx.chain.WARP", 2)
BN_ROW(BN_L28, "fx.ring.COLOUR", 2)
BN_ROW(BN_L29, "fx.chain.SUBOCT", 2)
BN_ROW(BN_L30, "fx.chain.OCTUP", 2)
BN_ROW(BN_L31, "fx.chain.CHAOS", 2)
BN_ROW(BN_L_GRAINS_MIX, "fx.end.GRAINS", 2)       /* GRAINS' cloud into the sides */
BN_ROW(BN_L_PULSE, "fx.end.PATTERN", 2)            /* K1's PULSE: the pump on the sides */
/* the bench's own: one lap timed against itself (its cost, taken off every row by its count) */
BN_ROW(BN_CAL, "cal", 1)
