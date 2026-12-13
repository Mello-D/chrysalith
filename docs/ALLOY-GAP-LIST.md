# ALLOY gap list: what the old engines do that ALLOY cannot yet

Status: written 2026-12-12. Proposal only. Nothing here is built, and nothing is to be built or retired without the user's decision.

Rule (user, 2026-12): ALLOY is the end-state "mega synth". An old engine is retired only if it is **heavier on CPU than ALLOY and ALLOY can make the same sound**. Anything cheaper than ALLOY stays.

## How the numbers were obtained

- **Per-voice CPU** is host ticks (rdtsc) for one held note, median over the engine's presets. Indicative, not device cycles. Chord cost is not used: ALLOY caps its voices, which flatters it.
- **Sound match** is `tools/compare/fit_alloy.py` (level-matched 1/6-octave spectra, RMS dB). Under about 1.5 dB is hard to hear apart; over about 4 dB is a different sound.
- **Flash** is the symbol size in `app/build/chrysalith.elf`, grouped by name prefix. It is approximate (prefixes can collide, data tables are counted separately). The device image is 581,492 B in a 581,564 B slot: **72 B free**. Any new ALLOY feature must be paid for by trimming something else.
- **RAM and the cost of each gap below are estimates**, not measurements, unless marked "measured". They are from the size of the equivalent code in the old engine.

## Measured: where the engines stand

| Engine | Per-voice ticks | ALLOY translation | Match (median dB) | Retire? |
| --- | --- | --- | --- | --- |
| ANALOG | 60 | not done | n/a | no, cheaper |
| STRINGS | 67 | about 165 to 220 | 4.1 | no, ALLOY 2.3x dearer |
| VPS | 68 | none possible | n/a | no, cheaper and no equivalent |
| SUPER | 77 | about 105 | 6.0 at 5 saws, 3.9 at 7 | no, ALLOY 1.35x dearer |
| JUNO | not re-measured here | about 1.3x old | 5.9 | no, ALLOY dearer |
| PROPHET | not re-measured here | about 0.97x old | 10.8 | no, sound does not match |

ALLOY's own floor is about 32 (voice base) plus about 55 for the cheapest source, so a realistic translation costs 100 or more. **No engine measured so far is a retirement candidate.** The old engines are small too: STRINGS about 1.5 KB of code, VPS 1.3 KB, JUNO 1.3 KB, PROPHET about 4.5 KB, against about 21 KB for ALLOY. Retiring the subtractive family would free only a few KB of flash, so the case for retiring them is weak on both CPU and flash.

## Update 2026-12-12 (after the user's replies)

Decided by the user: **7 saws as an option, 5 stays the default** (done, commit `4487eab`, no flash cost: image 581,492 B). Build the **ensemble** and the **VPS phase-shaped sine**. Measure the rest.

**Per-voice cost of the remaining engines** (host ticks, one held note, median over each engine's presets; the same bench as above):

| Engine | Ticks | | Engine | Ticks |
| --- | --- | --- | --- | --- |
| PROPHET | 165 | | WSEQ | 42 |
| ACID | 161 | | WHEEL | 41 |
| JUNO | 136 | | MODAL | 43 |
| DRIFT | 68 | | KALIMBA | 36 |
| FM6 | 58 | | OMNI | 35 |
| DIGITAL | 57 | | PHASE | 34 |
| TERRAIN | 54 | | GUITAR | 33 |
| PLAITS | 50 | | LOFI | 23 |
| NOISE | 48 | | ANIMAL | 21 |
| VECTOR | 46 | | DRUM | 10 |

(FMINI and FORMANT did not run in the bench scene: their engine names are not accepted by `sound`; not measured.) ALLOY's own floor is about 100, so **PROPHET, ACID and JUNO are the only engines heavier than a simple ALLOY voice**. PROPHET and JUNO were already found not matchable (PROPHET 10.8 dB, JUNO 5.9 dB). **ACID (161) has not been tried: it is the next real retirement candidate** under the rule, and FM6 and PLAITS are not (58 and 50 are well under ALLOY).

**VPS module built, on branch `alloy-vps` (not on main).** ALLOY module 21: S1 D, S2 V, S3 V ENV (the note's envelope on V), S4 OCT. Translating the 11 VPS presets (`tools/compare/vps_to_alloy.py` on the branch): median 2.9 dB, six within 4 dB; VPS LEAD 0.4, INIT 0.1, SYNC SWEEP 1.0, so the oscillator itself is the same. The poorer ones (BASS 11.5, WOBBLE 12.1, CHOIR 9.0, FORMANT PAD 7.5, HOLLOW KEYS 7.5) all use OSC2 or SUB; the second oscillator's start phase (old VPS starts it a quarter on) and level are not matched yet. Cost (CORRECTED later 2026-12-12: the first figure, 1.2 times, was measured on a stale bench build that did not know the module): ALLOY about 2.5 to 3 times the old VPS per voice (a VPS slot costs about 115 host ticks a voice), so **VPS stays**; the module is an added sound source, not a retirement.

**Flash (updated later 2026-12-12): solved for now.** The factory ALLOY presets cannot be converted usefully: the pack's rows hold only eight settings, so ALLOY_X (the compact form) is the right encoding already. The room came from moving **PROPHET's preset extras** (21 of their 27 bytes a preset) into the resource region: image 581,492 to 577,196 B. The region has only 110 B left (167,804 of 167,936 B; it ends where the store's pool begins), so the other 6 bytes a preset stay in the image. **VPS (module 21) and ENS (module 22) are now in main**: image 579,292 B, 2,272 B free.

**ENS** (the ensemble, after STRINGS' own: three saws, a slow and a fast LFO moving their pitch 120 degrees apart): STRINGS translation 4.1 to 4.0 dB median (the spectrum score cannot see slow modulation, so this says little; listening decides). The LFOs ran per voice from the note until 2026-12-13; they are now the part's, as in STRINGS (al_block counts the part's blocks, every voice reads the same phases; STRINGS translation median 4.0 to 3.8 dB; image +128 B). Cost (CORRECTED: the first figure, 1.1 times, came from a stale bench build): about 2.7 times STRINGS per voice on translated presets (an ENS slot is about 60 host ticks a voice, three of them for the three registers).

**Other flash that exists** (none taken): PRESET_XT 6.3 KB (the values past P_E7), AS_MOVES 3.5 KB, TP 5.8 KB (the parameter descriptors, pointers), IA_GENRES 1.9 KB are all in the image. The resource region is full, so they would need the region grown (it sits under the store's pool) or a compact form. The SINE table (2 KB) is read by FM6's hot loops: not touched.

## The gaps

Cost columns: CPU is per voice where it applies. "Flash" is code added to ALLOY. All are estimates.

| # | Gap | Engines that need it | Flash | RAM | CPU | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | SAWS cap 5 raised to 7 (or an option) | SUPER | about 0 | a few bytes per voice | about 2/5 more SAWS cost per voice (not measured) | Measured gain: SUPER match 6.0 to 3.9 dB. The cap was a user decision (cost on the unit). |
| 2 | Moving ensemble taps (slow and fast LFOs on three delayed copies) | STRINGS | about 0.6 to 1 KB | a delay line, a few KB shared | small, shared across voices | Spread and drift only approximate it (4.1 dB). Also helps JUNO chorus outside the JUNO engine. |
| 3 | Phase-shaped sine (inflection point D, height V) | VPS | about 0.4 to 0.6 KB | none beyond slot state | about two sine reads per sample, cheap | No current source equals it. TABLE, FM and SYNC do not. |
| 4 | Softer ANALOG-style drive as an extra DRIVE option | ANALOG, PROPHET, JUNO | about 0.2 KB | none | small | The user said an added option is fine. |
| 5 | One-pole 6 dB high-pass and bass boost | JUNO | about 0.2 KB | a float per voice | small | |
| 6 | Hard sync with the slave below the master, sync sweeps | PROPHET, ANALOG | about 0.3 KB | none | small | |
| 7 | Per-source pitch and PWM modulation | PROPHET, JUNO | about 0.5 KB | slot state | small to moderate | The biggest cause of the PROPHET mismatch. |
| 8 | DRIFT's random per-partial wander | DRIFT | about 0.4 KB | a few floats per voice | small | |
| 9 | BLOOM and BREATH | their engines | not sized | not sized | not sized | |
| 10 | Tuning above +24 semitones | several | about 0 | none | none | A range limit only. |
| 11 | ANALOG ring modulation, oscillator B FIXED and LOW | ANALOG | about 0.3 KB | none | small | |
| 12 | STRINGS SHP (square blend) and RATE | STRINGS | about 0.2 KB | none | small | |

Rows 2, 3 and 7 are the ones that decide whether ALLOY can ever stand in for STRINGS, VPS, PROPHET and JUNO sounds. The rest are small.

## What this means for the end state

1. **Adding everything is affordable in code**, perhaps 3 to 4 KB in all, but the image has 72 B free today. It has to be paid for by moving the 5-saw cap decision, trimming data, or retiring something. Nothing on the list is retirable yet under the rule.
2. **CPU is the real limit, not flash.** ALLOY holds only 1 to 3 voices on translated presets where the old engines play 8. Absorbing an engine in sound does not make it a replacement in play. Only an engine that is heavier than ALLOY and matchable can go, and no measured engine is.
3. **Engines not yet measured per voice:** the FM engines (FM6, FMINI), PLAITS, DRUM, ANIMAL, KALIMBA, GUITAR, WHEEL, OMNI. FM6 and PLAITS are the most likely to be heavier than ALLOY (FM6 has 6 operators; PLAITS is a multi-model engine). They should be measured per voice next, since those are the only ones the rule could retire.

## Decisions for the user

1. Raise the SAWS cap from 5 to 7, or offer 7 as an option? (Row 1.)
2. Build an ensemble source (row 2) and a phase-shaped sine source (row 3)? Both are cheap, but each is a new module and costs flash that is not free.
3. Measure per-voice cost of the remaining engines (FM6, PLAITS and the others) to find the first real retirement candidate?

## RANDOM and its budget (2026-12-12)

Sampled 320 seeds (40 a type) on the host. **Settings and routes widened:** SAWS 1 to 7 with SIDES, DRIFT and a stack WAVE now and then, OCT up to +1, more tuning intervals, wider FM feedback and warp, filter KEY, up to four sources, the ring / other-bus / both / FM routes on any source after the first, a second processor on the other bus, the second envelope (ENV 2) on filter cutoffs, five LFO shapes, a varied amp envelope. VPS and ENS are drawn. Seeds make different sounds than before.

**The budget.** It is the CPU: ALLOY holds 24 units, a rolled patch averages about 15, so one voice. With two or more voices requested, the old rule thinned the sound (TABLE 11.6 % of patches fell to 0.3 %, FM 9 % to 0, five-saw stacks to two saws). Now the budget is for the type's fewest voices (two for a poly type, one for a mono one), and the voices that do not fit are dropped instead: the sound keeps its modules (at two voices requested TABLE 0.9 %, FM 1.2 % as before; at four requested TABLE 8.8 %, FM 3.4 %, LADDER 27 %, VPS 5.6 %), and the patch then holds one or two voices. That is the same CPU, spent on richer sounds and fewer notes. **The allowance itself (24) is unchanged: raising it needs a device measurement, which has not been done.**

**The cost table was re-measured** (each module's increment on the host bench, one note, x 4, / 1.2 so the mean rolled patch keeps its cost): the old figures were off by up to 2x for the plain waves (SAW 68 to 94, TRI 54 to 95, NOISE 91 to 133) and missing for VPS (379) and ENS (203). The modules' real order: FM 678, TABLE 376 and VPS 379 the dearest sources; FILTER 131, LADDER 163 the dearest processors.

**WEIGHT and MODE (2026-12-12).** RANDOM page: WEIGHT (MID, LITE, HEAVY) sets how many voices the budget is cut for (LITE three, MID today's, HEAVY one, so a HEAVY roll spends up to the whole allowance on one voice); MODE (AUTO, MONO, POLY) overrides the type's mono or poly. Stored in slot 5's first word (bits 9 to 12), so no saved word moves. AUTO and MID change no seed. Sampled: LITE at three voices holds 3 voices in 28% of rolls and 2 in 46%; HEAVY holds TABLE in 16.6%, FM 7.2%, LADDER 33.8% of patches.

**Measuring the unit.** `tools/bench/devbench.sh --alloy` builds a test firmware that shows ALLOY's modules (a chord of four notes, VOICES 4) in % of one core; `--alloy-roll` shows ten rolled patches per WEIGHT: the largest (X) and mean (A) % and the mean cost the model thought they had (C, in units; the allowance is 24.0). Two builds because both together are over the app slot. The bench keeps 4 KiB of SRAM spare, not 8 (the level 1 build is under 8 too). Photograph the screen; the host's figures are the same rows.

**The cost table from the device (2026-12-13).** tools/bench/devbench.sh --alloy on the unit (a chord of four notes, each row a voice's share of a core, the voices that sounded counted): the host had FM (678 to 300), VPS (379 to 195), LADDER (163 to 65), FILTER (131 to 43), FORMANT (130 to 54) and PHASER (107 to 29) too dear and PULSE (173 to 238), SYNC (207 to 271), MULTI (185 to 260), ENS (203 to 249) and the saw stack (118 + 17 each to 133 + 20) too cheap; TABLE, FOLD, TUBE were right. alloy_vcost (voice.c) now uses the device's figures: a unit is about 1.4 % of a core a voice, the allowance 24 unchanged (about a third of a core). One photograph's reading each (good to about 10 %); SQUARE, TRI, SINE, NOISE, DRIVE, HIPASS and CRUSH not measured on the unit (the host's figures stay). Rolled patches on the unit before the change: mean 1.23 % of a core a unit, the worst of ten 1.4 to 1.6 times the mean (the cause: PULSE, SYNC, MULTI patches underpriced). Seeds now sound different again (the budget cuts different modules); FM BELL now holds two voices, not one, and seven saws on INIT hold three of six notes, not four (the 40-unit cost cap). The shedding on the unit (TAB 3, VPS 3, LAD 3 voices) is explained (2026-12-13, the bench's cap rows: load 13 %, cap 31): the load-driven cost cap (synth.c synth_load: the sounding voices' cost + (70 - load %) x 0.55, 31 at idle) admits 31 units of a chord that arrives in one block, so a patch over 7 units a voice holds three, over 10 two. A patch inside the allowance (voices x cost <= 24) is never cut by it at idle. The 0.55 a % is ~20 % conservative against the unit's 1.4 % a unit; left as it is.

**VPS OSC2 / SUB (2026-12-13): not the cause.** The poor VPS BASS (11.5 dB), WOBBLE (12.1) and CHOIR (9.0) are not OSC2's start phase or the SUB's level: scaling the sub from 0.25 to 2 times moves BASS 13.3 to 11.4 to 12.2 (flat), and with the sub OFF in both the error is still 9.3 (BASS) and 12.3 (WOBBLE). It is the filter: the best cutoff for BASS is AMT 98 against the preset's 80 (8.2 dB), WOBBLE 126 against 90 (8.0), the others near the preset's; the shift does not follow RES or KEY, so it is the ladder/SVF cutoff law at low CUT and mid RES (the old engine's tsvf) against ALLOY's FILTER. VPS stays an engine anyway (ALLOY costs 2.5 to 3 times it per voice), so this only matters for translating its presets. Per-source pitch (n VIB / n PIT, 2026-12-13) is done.

**SUPER retired (2026-12-13).** The user listened to the 21 A/B renders and approved. Engine 31 is reserved (plays as ANALOG's first); its 20 presets (all but INIT) are ALLOY presets, seven saws, level-matched to the old engine (rendered score 3.1 dB median against SUPER, worst SWEEP PAD 6.1, OUTRUN ARP 5.4, OCT BASS 5.2). `eng_super.c` and `super_data.h` are gone; the device image went from 580,004 to 576,864 B (3,140 B free). ALLOY now has 42 presets, 26 engines in all.

**ACID (2026-12-13): not matchable, ACID stays.** Fitting each preset's four knobs (cutoff offset, RES factor, decay offset, envelope depth) reaches a median 4.4 dB (best 3.4, worst 7.9; the starting translation was 5.6), and the defaults in `tools/compare/acid_to_alloy.py` are now the mean of the fits (RES x 0.8, decay -8, depth 0.5): about 5.5. The residual is systematic, ALLOY 7 to 15 dB weaker above 400 Hz on the low saw notes. Tried and dropped: a SAT setting on the LADDER (the input limiter starting lower, 12000 to 3500 against 60000) and moving the ladder's bass-compensation gain in front of the loop, as ACID has it (so the resonant boost saturates): both moved single presets by up to 2 dB and the median by 0.5 at best (5.0 to 5.5 against 5.5 to 5.6), so nothing was kept in the engine. ENV 2's decay is the same exponential as ACID's, so it is not the envelope curve either. What is left is ACID's own oscillator and ladder (hy_saw into a tanh at about 1x a saw's peak), which ALLOY would have to copy wholesale; ACID costs about 1.2 times an ALLOY voice, so it is kept. Accent (velocity 120 and up) was never scored.

**Three small gaps closed (2026-12-13; the user: make ALLOY a bigger synth).** Each is a setting on an existing module, so no saved patch changes (the new settings default to the old behaviour) and no module id was spent. HIPASS: S1 SLOPE (12 dB, 6 dB), S2 BOOST (a one-pole low shelf at the corner in front of the high-pass, up to +9.5 dB: the pair is a bump at the corner). Measured: the fundamental an octave below the corner is -12.3 dB at 12 dB and -7.0 dB at 6 dB (theory -12.3 and -7.0). DRIVE: S3 SOFT (less drive into a later, rounder knee): at amount 127 on a sine the 3rd, 5th and 7th harmonics fall 4, 7 and 9.5 dB, level +1.9 dB. SYNC: S2 SLAVE (ABOVE, BELOW): BELOW runs the ratio from 1 down to 1/4, the slave's saw cut off by every restart (its mean taken out and its height made up: level within 0.1 dB across the range); the pitch stays the note's. Image 577,504 B (+640). Not done: ANALOG's own drive curve was not copied (SOFT is a new curve of ours), and the three are not in RANDOM's draw yet.

**HIPASS RANGE (2026-12-13, after the user could hear little of SLOPE and BOOST on a saw).** HIPASS S3 RANGE (2 x, 4 x, 8 x, 16 x; default 2 x, the old behaviour): the top of AMOUNT is that multiple of the note, so the corner can sit among a saw's harmonics.

**RANDOM draws the new options (2026-12-13):** HIPASS SLOPE, BOOST (0..59) and RANGE, DRIVE SOFT (0..99), SYNC SLAVE. Seeds that draw a HIPASS, DRIVE or SYNC sound different from before; the others are as they were.

### ADD (2026-12-13): DRIFT's additive voice, as an ALLOY source
Module 23: six sine partials, settings PARTS (HARM, ODD, OCT, 5TH, BELL, GLASS, STRETCH), TILT, WANDER, SPEED. Beyond DRIFT: ODD and STRETCH sets, and TILT is a modulation target (the matrix's SHP moves it), so an envelope on TILT is a BLOOM of any length and an LFO a shimmer. BREATH is not in it: a NOISE source into a key-tracked band-pass FILTER does that with the existing modules. Cost 250 is an estimate (not a device reading): measure with the devbench before relying on it. DRIFT stays (cheaper per voice).
