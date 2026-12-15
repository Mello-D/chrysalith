# Flash inventory (2026-12-15, build at commit 67f8ed3)

Report only: nothing was changed to make it. Sizes come from the linked image (`nm -S` on `app/build/chrysalith.elf`),
each symbol attributed to the file that defines it. Where a function is shared (the guitar/harp helpers, `voice.c`) the file
is listed as it is, not split by user.

## 1. The three flash regions

| Region | Size | Used | Spare |
| --- | --- | --- | --- |
| App slot (code, small tables, fonts, the radio program, the packed RAM code) | 581,564 B | 578,784 B | 2,780 B |
| Resource region 0x97000 .. 0xBFFFF (41 sectors; presets, wave tables, drum samples) | 167,936 B | 167,672 B | 264 B |
| Settings and song pool 0xC0000 .. 0xDBFFF (28 sectors) and the store's pairs | 112 KB + | in use | none to give |

What is in the app slot: `.text` 522,260 B (read in place) plus `.ram_text` and `.data` 94,736 B stored LZMA-packed as
56,540 B (unpacked into RAM at boot). So a byte of RAM code or RAM data costs about 0.6 B of flash; a byte of `.text` costs 1.
About 19 KB of `.text` is not in any symbol (string literals and small constants).

## 2. The app slot by part (flash bytes, estimated)

| Part | Flash B | Notes |
| --- | --- | --- |
| Engines and their code (section 3) | ~164,000 | 26 engines, drums count as one |
| Synth core: voice, mod, dsp, params, edit, assistant tables, `synth.h/.c` | ~91,500 | `voice.c` 16 K, `params.c` 13 K, `synth.h` 25 K (render, sound, edit text), `edit.c` 7.7 K, `assist_tab.h` 4.1 K, `preset_xt.h` 6.3 K, `yehnah_tables.h` 8.5 K (`SINE` 2 K) |
| UI drawing and screens | ~65,300 | `view.c` 34.7 K (`vw_over` 10.5 K, `vw_lattice` 4.1 K), `gem_icons.h` 10.5 K, `gfx` 7.7 K, `idea.c` 5.3 K (IDEA genres 1.9 K), `seqpg.c` 3.5 K, `presets.c` 3.5 K |
| Platform (`base/`): Bluetooth, USB, OTA, touch, boot, main | ~62,500 | Bluetooth LE alone about 25 K; not ours to cut without losing Bluetooth MIDI |
| Fonts, the radio program, boot code (no source file) | ~56,800 | six fonts 25.3 K (`L` 8.9 K, `M` 5.0 K, `B` 3.7 K, `S` 3.6 K, `XS` 2.6 K, `T` 1.5 K); `ble_rf_prog` and radio 11 K; flash routines, boot LZMA, fault handler |
| Effects layers (`layers.c`) | ~45,700 | `lay_block` 20.8 K RAM code, `ly_patp` 19.5 K, `ly_echo_p` 4.6 K, `ly_chs` 3.1 K |
| UI input and controls (`play.c`, `app.c`, `app.h`) | ~36,200 | `knob` 8.8 K, `ctl_apply_all` 4.5 K, `app_frame` 4.0 K |
| Plate reverb | ~16,500 | `mi_reverb` 15.3 K |
| Sequencer and song | ~11,500 | |
| Other small files | ~10,300 | |

## 3. Engines

Estimated flash bytes in the app slot (RAM code counted at 0.6). Presets and wave tables of each engine are in the resource
region (section 4), not here. "Raw" is the symbol bytes before packing.

| Engine | Flash B | Raw B | Notes |
| --- | --- | --- | --- |
| ALLOY | 26,861 | 26,863 | `al_render` 14.9 K, `al_gen` 1.4 K, sources 1 K each; its tables are in the resource region (14.3 K) |
| DRUMS (kit, LCD4, DRUM-X, SMPL) | 19,086 | 26,589 | `eng_drum` 10.5 K, `drum_lcd4` 7.9 K, `drumx_voice` 6.1 K, `drum_smpl` 2.1 K; SMPL's samples are 89.7 K of the resource region |
| GUITAR with the harp helpers | 18,419 | 18,419 | `eng_guitar` 6.1 K, `harp.c` 9.5 K (shared: `J6_CH` 2.4 K, chord helpers `gt_chord`, `gt_tune`), `harp_gtr.h` 2.2 K |
| PLAITS | 8,858 | 8,858 | `plaits_render` 7.2 K |
| OMNI | 7,973 | 7,973 | |
| KALIMBA | 7,878 | 7,878 | `km_coefs` 3.2 K |
| FM6 | 7,493 | 9,586 | plus the hand-scheduled operator loop |
| FMINI | 7,448 | 7,448 | with its filter 2 K |
| ANIMAL | 7,406 | 7,406 | |
| WSEQ | 7,089 | 7,089 | 4.0 K code, `WSEQ_WAVE` 3.1 K |
| PROPHET | 6,801 | 6,801 | |
| DIGITAL | 5,783 | 5,783 | |
| ANALOG | 5,038 | 5,038 | |
| NOISE | 4,207 | 4,207 | |
| FORMANT / VOICE | 3,346 | 3,348 | |
| DRIFT | 3,140 | 3,140 | |
| WHEEL | 2,979 | 2,979 | |
| LOFI | 2,187 | 2,187 | |
| VECTOR | 2,085 | 2,085 | |
| JUNO | 1,923 | 1,923 | |
| STRINGS | 1,871 | 1,871 | |
| PHASE | 1,637 | 1,637 | |
| VPS | 1,591 | 1,591 | |
| TERRAIN | 1,307 | 1,307 | |
| ACID | 1,199 | 1,199 | |
| MODAL | 437 | 437 | |

Removing an engine frees roughly its row, a little more if shared helpers go with it, and its presets and tables free
the same amount again in the resource region (which is full and cannot grow into the pool without moving it). Removing an
engine also needs the engine list, presets, the assistant's move table for it, tests and the manual to change; the per-row
figure is only the code.

## 4. Resource region (167,672 of 167,936 B)

| Blob | B |
| --- | --- |
| SMPL drum samples (9: kick x2, snare x2, hat x2, tom, crash 24.0 K, ride 16.5 K) | 89,687 |
| VECTOR waves | 10,752 |
| TERRAIN terrains | 8,192 |
| Preset name pool and filter names (PKN) | 9,550 |
| PROPHET presets 4.9 K and tables 4.4 K | 9,301 |
| FMINI presets 4.1 K and factory patches 4.8 K | 8,857 |
| ALLOY wave tables (two banks, three band-limited copies each) | 14,336 |
| FM6 voices | 1,959 |
| PLAITS shapers | 2,570 |
| JUNO presets | 2,644 |
| All other engines' presets (19 blobs of 200 to 800 B) | about 7,800 |

## 5. Ways to free app-slot flash, with their price

Sizes are estimates from the numbers above; none has been tried.

| Idea | Frees (about) | Price |
| --- | --- | --- |
| Drop or merge a font (`L`, 8.9 K, is the title and biggest numbers) | up to 8.9 K | the look of titles and big values |
| Remove an engine (see section 3) | its row | the engine, its presets, its place in the assistant |
| Remove IDEA's genre and drum tables | ~3 K | part of the IDEA page |
| Shrink `gem_icons.h` again (10.5 K, already two alphas a byte) | 2 to 4 K | icon detail |
| Prune the effects layers (`ly_patp` 19.5 K is the pattern planner; `lay_block` 20.8 K) | unknown: needs a look at what each mode costs | an effect or a mode |
| Move fonts, `SINE`, `WSEQ_WAVE`, `J6_CH` and other read-only tables into the resource region | up to ~40 K of `.text` | needs the resource region to grow first |
| Grow the resource region (it is 41 sectors; the pool starts right after it at 0xC0000) | n/a | moving the pool and the store's offsets; settings are not kept across builds anyway |
| Build the synth unit at -Os instead of -O2 | not measured: a first try failed to link (a RAM-code jump out of range) | CPU; needs a base-tool change |
| Free the unlabelled 0xE0000..0xFBFFF (112 KB) if it is unused | unknown: I have not found what lives there | needs the loader's map checked |

Not counted: the radio program, boot and flash-writer code, which the platform needs.

## 6. After the first moves (2026-12-15, commits befc10b and aadda36)

- The song pool gave four sectors to the resource region: songs are 4 projects of 4 sections (A to D), the region is 45 sectors
  (0x97000 .. 0xC3FFF, 184,320 B), the pool 24 sectors from 0xC4000.
- PROPHET_XT, J6_TY, J6_CH and GT_NOTES (6.8 KB) are read from the region. Not moved: WSEQ_WAVE (read a sample), the fonts
  (the screen would go blank if the region were missing), PRESET_XT and AS_MOVES (arrays of structs with symbolic values: the
  generators would have to write binary), the gem icons (9.9 KB: a little more than the region's spare).
- App slot: 572,208 of 581,564 B (9,356 B spare). Resource region: 174,472 of 184,288 B (about 9.8 KB spare, which is
  also what ALLOY's tables would grow into).
- ANIMAL retired (2026-12-15, the user): engine 14 reserved (plays as ANALOG's first), 25 engines, 1,036 presets. App slot
  564,636 of 581,564 B (16,928 B spare, 7.6 KB freed). Its 361-byte preset pack stays in the resource region unused.
- TERRAIN and VECTOR retired (2026-12-15, the user: to give ALLOY's wavetable the room): engines 27 and 28 reserved (play as
  ANALOG's first), 23 engines, 1,006 presets, the idea tables lose their picks. App slot 561,032 of 581,564 B (20.5 KB spare);
  resource region 163,712 of 184,288 B (20.5 KB spare).
