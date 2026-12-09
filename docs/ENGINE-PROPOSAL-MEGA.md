# Proposal: a mega synth engine (working name MEGA; plan only, nothing built)
2026-12-09. For the user's decisions. Every number marked (est.) is an estimate, not measured on the unit.

## What it is for
The user's aim: one versatile engine that gives the player a synth to design sounds with, built from chained modules, with the part's modulation and the
gem effects on top, so the result is more unique than a bank of fixed sounds. **Not** a re-creation of the existing engines' presets: it starts from scratch.
Recreation is a later question (see "Recreation, later"). The drum engines and GUITAR stay as they are.
It is ours: our own code (written from published maths, as SUPER was), GPL-3.0-only.

## What a listening test already showed (2026-12-09)
- Putting a resonant low-pass before or after a wavefolder sounded different (Python sketch); the same swap of the low-pass and the sympathetic-string bank
  sounded the same. The reason is the maths: two linear stages (a filter, a resonator bank, a chorus) give nearly the same result in either order; a
  nonlinear stage (folder, drive, ring mod, phase shaper, compressor) does not. So **order is a control that matters around nonlinear modules only**, and the
  design puts the adjustable order there.
- Chain of a supersaw into a chord-tuned string bank: heard as "the lead with resonant harmonics underneath it" (the user: "which is okay").
- A wavetable sweep (own table, numpy) sounded clearly different to PHASE and TERRAIN (the user).

## What is already in the firmware to lean on (so MEGA does not copy it)
- **The part's modulation** (docs/MOD-PLAN.md): envelopes, LFOs and a matrix a part, shared by every engine; the amplitude ADSR with curves; the part FILTER
  (12 / 24 dB, models). MEGA reads these; it does not carry a matrix of its own (HYBRID does, 16 slots: a reason not to be HYBRID again).
- **The gems and layers** (chorus, delay, reverb, shimmer, grains, RESONATOR: four combs tuned to the chord's notes, ring 0.6 to 6 s): part-level, after the voices.
- **SUPER's oscillator** (our seven-saw, 2x oversampled, measured) and **its per-voice filter** (12 dB, sings, off by default): reusable as MEGA's first source and filter.
- **The voice budget** (voice.c: a cost a voice, UCAP 40 / 56, the load guard) and **the shared state pool** (HYBRID's hy_pool: 12 voices, all parts).
- **The engine interface** (engine_t: render, note_on, edit[8], rows, knob, pk presets, ptype, trim) and the packed settings (docs/PLAN-SUPER-SETTINGS.md).

## The design
**A voice is a short chain over a block of samples** (all float, per voice, mono; width comes from the part's chorus, or per-saw panning if that proposal is approved):

    SOURCES (1 to 3)  ->  MIX  ->  STAGE 1  ->  STAGE 2  ->  STAGE 3  ->  STAGE 4  ->  AMP (the part's ADSR)   ...voices summed...   PART STAGE  ->  gems / layers

- **Sources** (first set): SAW STACK (SUPER's), WAVETABLE (own table, position morph, read modes later), BASIC (sine, triangle, pulse, saw), FM PAIR (two
  operators), NOISE. Two or three slots, each its module and two settings.
- **Stages** (first set): FILTER (state-variable low-pass, band-pass, high-pass, notch, 12 dB, self-oscillating; a 24 dB ladder), FOLDER, DRIVE, RING MOD,
  PHASE SHAPER (bend, mirror, wrap, sync as in the sketch), COMB (a per-voice tuned comb: cheap). Four slots, each its module and two settings. **The order
  of the four slots is the player's choice.** The player is told which modules are nonlinear (the order changes the sound) and which are linear (it hardly does).
- **Part stage** (once a part, after the voices, so it costs a fixed amount, not a voice): SYMPATHETIC, the chord-tuned string bank (an upgrade of the
  RESONATOR layer: the sketch has nine strings of eight partials where the layer has four combs, and the low octave strings the user liked); not per voice (about 70
  resonators a voice is too costly). This stage cannot be reordered with the voice stages.
- **Pay for what you use.** An empty slot is not run. A patch's voice cost is the sum of its modules' costs (unbenched), so a simple patch keeps many voices.

## Controls and storage (the hard part; shared-code changes are marked)
- The engine has 8 EDIT values and about 21 more through the packed settings (VF ids; only reuse of existing ids, one free id: docs/PLAN-SUPER-SETTINGS.md).
  A patch needs: 3 source slots (module + 2 settings), 4 stage slots (module + 2 settings), a mix: about 14 module choices (4 bits) and 14 settings (7 bits): about
  150 bits. Module choices go in the packed bits (the seven slots hold 112 bits), settings in the EDIT values and spare packed ones. **Layout is stage 2's job.**
- **A knob's label depends on the module chosen.** Today an engine's labels are fixed. **Shared-code change (UI):** a label supplied by the engine at run time.
  Needs the user's approval before it is built.
- **A patch-based voice cost.** Today a cost is fixed per engine. **Shared-code change (voice.c vcost):** ask the engine for the patch's cost. Needs approval.
- **The engine table is full** (indices 0 to 31, SUPER is 31; retired TRIO, GRAIN, PHYS, SLICE may be reusable: to check). MEGA needs a slot: a retired index, or
  it replaces an engine the user chooses to retire. **Decision for the user.**
- **State and RAM.** SRAM spare is 4 B over the kept 8192 B, so MEGA's voice state comes from the shared pool (as HYBRID's); the pool's size and who gives up room is
  planned from the memory map in stage 2. The wavetable data lives in flash; a compact table (for example 32 frames of 256 samples at 16 bits is 16 KB) and the
  flash left are checked first.

## What it is not
Not HYBRID (a fixed three-oscillator layout with its own matrix), not a Massive X copy (its tables, filters and code are NI's; ours are our own), not a modular
with free cables (four stage slots and a fixed source, mix and amp). Not the on-device engine builder (choosing how many oscillators exist, which filter types are
available): that is what the slots are a first step to; whether the player can also save a **named setup** as their own engine is a later question.

## Recreation, later
Not now. As a check that the engine is general, three existing presets could be re-made in MEGA (for example a JUNO pad, a MINI bass, a SUPER lead) and compared by
the user's ear: this shows whether retiring an engine is ever possible. No engine is removed without the user's approval of the replacements.

## Stages (each ends with renders next to the references, and waits for the user)
0. **Decisions below; the engine slot; the flash and pool numbers** (read from the build, a short report).
1. **The chain skeleton in the host**: SAW STACK and BASIC, FILTER and DRIVE, two stage slots, the order swappable; renders of the order at the same patch.
2. **Controls, labels and storage**: the layout, the dynamic labels, the packed bits, the patch cost (the two shared-code proposals, approved first).
3. **More modules, one at a time, each measured** (aliasing, host CPU, the sound next to the Python sketch): WAVETABLE (with its table), FOLDER, PHASE SHAPER, RING MOD, COMB, FM PAIR.
4. **The part stage**: SYMPATHETIC, measured against the current RESONATOR (the host render of the layer must first be made to ring: the first attempt did not).
5. **Presets from scratch** (named targets from the user; the sound assistant's words checked).
6. **Cost and the device check**: the real per-module cost on the unit; the voice caps set from it.
7. **The recreation check**: three presets re-made, compared.

## Risks
Voices (2 to 4 for a heavy patch, est.); a bigger voice than the fixed engines; the UI work in shared code; the pool; "jack of all trades": it will only be special if the
chain and the order are, so every stage is judged by the user's ear against the existing engines. Nothing in this plan is claimed to sound good.

## Decisions for the user
1. The name (MEGA is a working name).
2. Which engine slot it takes (a retired index, or an engine to retire).
3. Approval, in principle, of the two shared-code changes (run-time labels, a patch's voice cost), to be proposed in detail in stage 2.
4. The first module set above: add, remove or reorder.
5. Whether SYMPATHETIC is part of MEGA or an upgrade of RESONATOR first.

## Decision log
- **2026-12-09, the user signed off:** (1) the name **ALLOY**; (2) the engine slot: a retired index, **13 (SLICE)**, after checking the eng_gone mapping (engines.c); (3) the two shared-code changes
  (run-time labels, a patch's voice cost) **in principle**: each is still proposed in detail in stage 2 and approved before it is built; (4) the module set, **revised below**; (5) the chord-tuned string bank is
  built **first as an upgrade of RESONATOR** (after the layer is made to ring in the host for a fair comparison), and ALLOY inherits it.
- **The module policy, as the user put it:** "my ideal is if we can ditch an existing engine because its functionality will exist in ALLOY." So the test for a module is not "does it differ from an engine"
  (my earlier wording), but **"which engine can it let us retire, and what does it add"**. The set is chosen by retirement payoff. An engine is retired only after the user has approved, by ear, what
  replaces it (presets re-made from ALLOY's own settings; no engine is removed on the maths alone).

### Retirement map (my reading of the code; nothing measured yet; "can" means the modules could make a similar sound, not that the presets carry over)
| engine (presets) | what ALLOY would need | verdict |
| --- | --- | --- |
| ANALOG (47), SUPER (21) | basic and saw-stack sources, FILTER (12 dB) | direct |
| JUNO (123), STRINGS (15) | saw / pulse / sub, FILTER, the part's chorus | direct |
| PROPHET (210), MINI (210) | two or three oscillators with sync, a 24 dB LADDER filter, the part's envelopes | needs a ladder stage and sync |
| HYBRID (85) | three sources, two filters, the part's matrix | direct once there are two filter slots |
| PHASE (27), VPS (11) | PHASE SHAPER | direct |
| TERRAIN (11), VECTOR (19), WSEQ (17) | WAVETABLE, a source MIX (vector), a stepped position from the part's mod sequence | likely |
| NOISE (15), LOFI (12) | NOISE source, a bit-crusher stage | likely, with those two modules |
| DRIFT (15) | an ADDITIVE source (a few wandering partials) | possible |
| DIGITAL (34) | FM PAIR extended to four operators | needs the FM modules |
| FM6 (23) | six-operator FM with DX7 patches | hard: a DX7 patch format; keep unless FM is built fully |
| PLAITS (19), MODAL (22), KALIMBA (17), ANIMAL (25), VOICE (15), WHEEL (15), OMNI (18), ACID (11) | physical and special models | not covered; keep for now |
| DRUM, GUITAR | | kept, as the user said |
The big payoff is the first four rows: ANALOG, SUPER, JUNO, STRINGS, PROPHET, MINI and HYBRID together are about 710 of the 1,125 presets and seven engines. So the first module set
is the subtractive family's: SAW STACK, BASIC (with sync), WAVETABLE, FILTER (12 dB) and a 24 dB LADDER, DRIVE, FOLDER, PHASE SHAPER, and a MIX. FM PAIR, NOISE, a bit-crusher and an
ADDITIVE source come after, in the order of what each lets us retire.

## Stage 0 report (2026-12-09; read from the code and the build, nothing changed)
**Slot 13 (SLICE).** Reusable, with three small edits, none made yet: (1) core.h `eng_gone()` stops listing ENGI_SLICE; (2) engines.c ENGINES[13] points at ENG_ALLOY instead of ENG_GONE
(and ENGINE_ORDER gets ALLOY); (3) `ENGI_ALLOY 13u` replaces `ENGI_SLICE`. Risk: a sound stored as SLICE today (an old project, a user preset) is mapped to ANALOG by eng_gone; once 13 is
ALLOY such a sound would load as an ALLOY patch with SLICE's old values. The project rule says no compatibility is owed yet; the stores' own version marker could be used if that changes.
Not checked: whether a stored-engine number is range-checked anywhere else (editor, assistant); that is stage 1's first grep.
**Flash.** The image is 573,664 B (text 517,476 B + RAM-code 89,680 B). The build prints no flash limit, and base/bsp/docs/FLASH.md says only that the driver defaults to 1 MiB and allows up to 16 MiB. **I
did not find the real limit for this image: unknown, to read from the loader or the device.** So a 16 KB wavetable cannot yet be called safe. Code sizes of existing engines (symbols, rough): FM6 20 KB,
DRUM 18 KB, PROPHET 11 KB, HYBRID about 15 KB with its hy_ helpers, FMINI 8 KB, PLAITS 11 KB, SUPER 4 KB; the seven engines ALLOY could retire first are about 30 KB, so retiring them gives back little
flash: **flash is not the reason to do this**, the free engine slots and the fewer-to-maintain engines are.
**RAM.** SRAM 466,940 of 475,136 B used, free 8,196 B with 8,192 kept spare. The pool is 234,044 B; the big users are ly_echo 64 KB, ly_ring/ly_pat/buf 32 KB each, then hy_pool 2.6 KB, gt_line 13 KB.
HYBRID's hy_pool is only 2.6 KB (12 voices), so a pooled ALLOY voice array of similar size is plausible, but **ALLOY's voice size is not yet designed**: 12 voices x (3 sources + 4 stage states) could be
3 to 5 KB. Retiring an engine frees its statics (for example hy_pool 2.6 KB, FMINI's tables, ANALOG's), which would pay for it; the exact amount needs the map file for each.
**Conclusion.** Stage 1 can start in the host (no RAM or flash limit applies there). Two numbers still need the unit or the loader: the flash ceiling and the real voice cost. Neither blocks stage 1.

## Stage 1 result (2026-12-09; the chain in the host; the user has not heard it yet)
Built: app/yh/eng_alloy.c, engine 13 (ENGI_ALLOY; core.h eng_gone no longer lists 13, NENG_SHOWN 28, engines.c, params.c, synth.c, inst.c registered like SUPER), 5 presets (tools/alloy_presets.py:
INIT, FLT-FOLD, FOLD-FLT, SOFT BASS, SINE SUB), app/tests/alloy.txt. Both builds pass; basic, super and alloy scripts pass; free RAM is unchanged (8,196 B).
Sources: SAWS 1 to 5 (Szabo's inner offsets), BASIC one octave down (saw, square, triangle, sine). Stages: two slots, each OFF / FILTER / DRIVE / FOLD, each one amount. The order is which slot holds which module.
Limits knowingly left for stage 2: no run-time labels (the amount knobs say AMT 1 / AMT 2), five saws not seven (the voice's 11 state words; seven saws plus two filters needs the pool), the filter's resonance is fixed,
no oversampling around DRIVE or FOLD (their aliasing is **not measured yet**), no unit cost (vcost 8 is an estimate), the voice not benched.
Measured on the order pair (same eight notes, same settings, host renders): FILTER then FOLD has a spectral centroid of 2266 Hz and 3.6 % of its energy above 8 kHz (0.14 % above 15 kHz); FOLD then FILTER
880 Hz and none above 8 kHz. So the order changes the sound a lot where a nonlinear stage is involved; whether it is a *good* difference is for the user's ear.

### Stage 1 follow-up: the fold's aliasing (2026-12-09, after the user heard the order pair: "the first part sounds quite harsh / distorted")
Measured (a plain saw, 220 Hz, straight into FOLD; energy off the harmonics): amount 70 was -25.6 dB. First-order antiderivative antialiasing on the fold (eng_alloy.c al_fold_F) brings it to -29.7 dB at 70 and
-29.1 dB at 36: **only about 4 dB better, not clean.** The fold's amount in the two order presets went 70 -> 36. Left for the user's ear and a decision: a 2x oversampled fold (a real cost: a second half-band and
state the voice does not have), or accept a fold that is a little gritty. The drive stage (a soft clip) is not antialiased and not measured.

### Stage 1 follow-up 2: the aliasing of the saws and DRIVE (2026-12-09, host renders; energy off the harmonic grid, SPREAD 0 so five saws share a grid; no filter)
| note | 1 saw | 5 saws | DRIVE 0 / 64 / 127 on 1 saw |
| --- | --- | --- | --- |
| A4 440 Hz | -40.7 dB | -40.5 dB | -32.6 / -27.4 / -26.4 |
| A5 880 Hz | -75.1 | -70.9 | -49.2 / -36.3 / -33.2 |
| A6 1760 Hz | -76.0 | -71.0 | -57.0 / -40.6 / -36.2 |
**Corrects the earlier "-78 dB, clean" figure:** that run had a dark filter in front, which hid the saw's aliasing. The saw stack itself is about -40 dB off-grid at A4 (the same order as SUPER's measured oscillator) and
much cleaner an octave or more up. **DRIVE is not transparent at 0:** the signal is at 12000 of a 14000 soft-clip knee, so it bends even at amount 0 (-32.6 against -40.7 undriven at A4) and gets worse with amount.
The BASIC triangle was not isolated (the test controls could not mute the saws): not measured.

## Stage 2 plan, part 1: the voice-state pool and seven saws (2026-12-09; plan only, nothing built; read from the build)
**Why.** voice_t gives an engine ph[3] and s[8] (11 words). ALLOY needs: up to 7 saw phases, 1 for BASIC, and for four stage slots 2 words each (a filter's two integrators; a fold's last sample; a comb's
index later) = 16 words (64 B), with room to grow to 20 (80 B). So the state goes in a pool, as PLAITS (pl_pool, 8 voices of about 160 B, v->s[0] = slot + 1) and HYBRID (hy_pool, 12 voices of 220 B) do:
an owner array (part + 1) and a slot array, a free entry taken at note-on, the oldest of the part's voices stolen when it is full.
**Where the RAM comes from (the open question; free is 4 B over the kept 8,192).** The three real options:
1. **Share HYBRID's pool.** hy_pool is 12 entries of 220 B (2,640 B); an ALLOY entry (80 B) fits inside one. Both engines draw entries from the one array. ALLOY costs 0 B of new RAM; while HYBRID is in use
   the two compete for the 12 entries (a heavy HYBRID part would cost ALLOY voices). Needs a change inside eng_hybrid.c's allocator (shared code of another engine, to be proposed). When HYBRID is retired the pool is
   simply ALLOY's. **Recommended.**
2. **Take RAM from a part buffer.** The biggest pool users are ly_echo 64 KB, ly_ring, ly_pat and buf 32 KB each, gt_line 13 KB. A few hundred bytes from one of them is easy but it changes a shared
   effect's length (a shorter echo or ring): the user's call. Not recommended unless 1 fails.
3. **A new pool of its own** (12 x 80 B = 960 B): needs option 2 anyway.
**Voice count and cost.** The pool has 12 entries for all parts; ALLOY's poly (6 now) is the cap per part. Cost per voice stays the estimate (8) until it is benched on the unit; a patch-based cost
(stage 2's second shared-code change) sets it from the modules in use: 7 saws roughly SUPER's 6, plus 1 for each stage in use (est.).
**Seven saws.** SAWS 1 to 7 as a user control (SUPER's seven offsets, centre first); the oscillator already takes a count. In the pool nothing limits it; the cost does (each saw adds about a seventh of the
oscillator's cost).
**Order of work in stage 2.** (a) the pool and seven saws, with the pool shared as in option 1 (needs the user's approval for the change inside HYBRID's allocator); (b) the run-time labels; (c) the packed
settings and the patch cost; (d) four stage slots, the part's resonance and key follow, two filter types.
**Verify.** The pool must be tested with the voice caps: play 12 notes across parts, check none is dropped or hung; free RAM printed by the build must be unchanged (8,196 B).

### DRIVE rescaled (2026-12-09): amount 0 is now an exact bypass; the clip is faded in over the dry signal (host, off-harmonic energy, 1 saw)
A4: no drive -40.7 dB; drive 0 / 32 / 64 / 127: -40.7 / -36.1 / -31.2 / -26.4. A5: -75.1; -75.1 / -50.9 / -41.0 / -33.2. A6: -76.0; -76.0 / -56.7 / -45.5 / -36.2. Level (RMS) rises 0.058 to 0.086 over the range
(about 3.4 dB). The drive still adds aliasing as the amount rises (it is a colouring stage; no antialiasing): the user's ear decides whether that is wanted. The SOFT BASS preset's drive amount (20) now means less than it did.

## Stage 2, part 1 built (2026-12-09; the user approved sharing HYBRID's pool)
ALLOY's voice state (al_vs_t: a tag, eight phases, four stage slots of two words, 68 B) lives in an entry of hy_pool; hy_busy (eng_hybrid.c, the one change there) counts an ALLOY voice as busy; eng_alloy.c is
included after eng_hybrid.c. **SAWS now 1 to 7** (SUPER's seven offsets, spread factor 0.5 as SUPER's: a narrower stack than the five-saw presets had; their SPREAD went 50 to 90). Free RAM unchanged (8,196 B), both
builds and the basic, super and alloy scripts pass (alloy.txt: seven saws, a six-note chord keeps six voices). vcost 8 -> 6 (the host renders three voices of ALLOY with 7 saws at the same cost as SUPER and HYBRID: 0.5 %;
coarse, unbenched on the unit). Off-harmonic energy (SPREAD 0, no stages): A4 -40.7 dB (1 saw), -40.5 (5), -42.8 (7); A5 -75.1, -70.9, -73.6: seven saws alias no worse than one.
**Not tested:** ALLOY and HYBRID sounding on two parts at once (the host's scripted MIDI reaches part 0 only), so the sharing of the 12 entries between the two engines is read from the code, not exercised. A voice whose
part changes engine under it plays silent until its next note (the tag mismatch).
**Centre / side curves (2026-12-09, the user agreed):** the saw stack now weights its centre and side saws with SUPER's curves (cen = -0.55366x + 0.99785, side = -0.73764x^2 + 1.2841x + 0.044372, x = SPREAD / 127; no SIDES control yet), the level normalised
for the saws in use. The user's note: HYBRID is expected to be retired, so the two-part pool test is dropped.

## Stage 2, part 2: run-time labels need NO shared-code change (2026-12-09)
The two shared-code changes listed above are now **one**. engine_t already has `desc(track, k)` (core.h; params.c track_desc_ix asks it for a mode-dependent label), as LOFI, ANIMAL, NOISE and DRUM use. ALLOY's
al_desc names the two amount knobs for the module in their slot (OFF "-", FILTER "CUT", DRIVE "DRIVE", FOLD "FOLD"). Built; both builds and the basic, super, alloy and edpages scripts pass. **Not checked on a screen:** the
host script can read a setting's index but not its label, so that the knob really shows the new name is from the code, not seen. Still shared-code: the per-patch voice cost (voice.c vcost).
The user (2026-12-09) accepted that ALLOY's stack still sounds different from SUPER (no per-note high-pass, no DRIFT, no SIDES control, no per-saw width) and wants to move on; those four are open items for the source module
(stage 3), not promised to match SUPER.

## Stage 2, part 3: the voice cost follows the patch (2026-12-09; the user approved the change)
voice.c vcost, ENGI_ALLOY only (no new hook): cost = 2 + (SAWS + 1 if BASIC is up + 1) / 2, +1 for each of the two slots holding FILTER or FOLD, never under ANALOG's 4. Grounded in the host's render time for six
voices (coarse, 0.1 % steps): ANALOG 0.2 %, SUPER 1.0 %, ALLOY 1 saw 0.4 %, 7 saws 1.0 %, + filter 1.1 %, + filter and fold 1.3 %. So 7 saws is 6 (as SUPER), 7 saws + BASIC + filter + fold 8, 1 saw 4.
**These are the host's ratios, not the unit's: the unit's FPU, memory and the ASM paths differ, so the costs stay estimates until benched on the unit.** alloy.txt checks that a heavy patch holds five voices of a six-note chord under the
40 budget and a light one all six. Both builds and the basic, super and alloy scripts pass; free RAM unchanged.

## Stage 2, part 4: four stage slots, and the engine describes its packed settings (2026-12-09; the user approved)
**Shared-code change (the one):** engine_t gets an optional `fdesc(track, k)` (core.h); params.c `vf_desc` asks it before FMX_DESC's fixed table (track_desc, track_desc_ix, page_desc). No other engine sets it, so
nothing else changes; the stored values are the same raw packed bits. (Widening the row id was set aside: it would not have added storage, only touched every engine's pages.)
**ALLOY's layout now:** EDIT 1 MODULES = STAGE 1..4 (names OFF, FILTER, DRIVE, FOLD), EDIT 2 AMOUNTS = AMT 1..4 (named for the module in the slot: CUT, DRIVE, FOLD). Packed: SAWS 1..7 (FX_R1, id 326), WAVE with names (FX_R2, 327),
SPREAD (FX_L1, 332), BASIC (FX_L2, 333): their ranges and names come from al_fdesc, the preset's values from ALLOY_X (alloy_presets.py -> alloy_data.h) through al_pset. Four slots run in order; the pool state already had four.
The cost counts FILTER and FOLD in any of the four. Checked: pdump shows SAWS 1..7 (default 5), WAVE 0..3, the stage names and amounts named for their module; both builds and the basic, super, alloy and edpages scripts pass; free RAM
unchanged. **Not exercised:** a user-preset save and reload and a project round trip (the values are raw bits in the same slots PROPHET's extras use, which are kept), and the SOUND page on a screen.
Order pair, re-rendered after the move: filter then fold centroid 1,341 Hz, fold then filter 743 Hz (different from the first pair's numbers because of the SUPER curves and the narrower spread).
Open for stage 2: the part's resonance, key follow and a second filter type; SIDES, HPF, DRIFT as packed settings (slots: FX_L3, FX_LN, FX_MM, free).

## Stage 2, part 5: SIDES, HPF and DRIFT (2026-12-09)
Three more packed settings, closing the gap to SUPER the user heard: SIDES (FX_L3, id 334, default 64, scales the side saws' level curve), HPF (FX_LN, 335: SUPER's 12 dB per-note high-pass at HPF/64 x the note, default 0 = off),
DRIFT (FX_MM, 339: each saw's pitch wanders up to about +-10 cents; the clock is the voice's own block count in its pool entry, not voice.c's part clock: a first version added a test to voice.c that cost 92 B of RAM code and took free
RAM under the kept 8,192 B, so it was dropped). Free RAM back at 8,196 B. Host checks (7 saws): HPF 0 / 32 / 64 / 127 puts the f0 band at +6.2 / +5.9 / +3.3 / -3.2 dB against the 2f0 band; SIDES 0 / 64 / 127 moves the energy
within 1 % of f0 from 63 % to 26 % to 22 %; DRIFT 100 widens the f0 region from 12.8 Hz to 14.0 Hz (a weak check). A render of SUPER LEAD against ALLOY at the same numbers: spectral centroids 974 and 986 Hz; ALLOY is about 5 dB
louder at equal settings (SUPER LEAD also has its effect sends and trim), so the levels are not matched by anything but the render's RMS.

## Stage 2, part 6: the 24 dB LADDER, RES and KEY (2026-12-09)
Module 4, LADDER: four TPT one-poles with the feedback solved without a delay (after Zavalishin), cutoff from the same fmod_g map as FILTER, the input held by a cubic limiter (a 1 / (1 + |u|) clip bent the
full-level signal and put a floor of harmonics under the cutoff: replaced). Two new packed settings: **RES** (FX_P_PMB, id 366, default 64 = the old fixed damping) now sets the FILTER's damping and the LADDER's feedback
(0 to 3.9; 4 sings), **KEY** (FX_P_AF, id 371, default 64 = the old follow of 9, 127 = 18) the filters' key follow. Pool state grew to four words a slot. Cost: LADDER counts 2 (voice.c, a nibble table; no RAM-code growth).
Measured (host, one saw at 110 Hz, cutoff 50): partials against the 550 Hz one: FILTER (12 dB) -18 dB at 1.1 kHz, -37 at 2.2, -57 at 4.4, -73 at 8.8; LADDER (RES 20) -26, -40.5, -57.6, -57.2: a steeper first octave
(+8 dB) and then **a floor near -57 dB that the FILTER does not show past 4.4 kHz: its cause is not found** (the cubic limiter is not it; open). RES 20 / 100 / 127: stable, peaks 0.05 / 0.06 / 0.09, the ladder rings with the
resonance up. Free RAM unchanged (8,196 B); both builds and the basic, super, alloy and edpages scripts pass. Not heard.
**LADDER gain compensation (2026-12-09, after the user heard RES 110 as "a little muffled in the first few notes"):** the feedback takes the low end down by 1 / (1 + k) (13 dB at RES 110); the output is now scaled by 1 + k/2, half of it put back (a full 1 + k would
remove the classic thinning). Host level of the same note and cutoff steps, before any RMS matching: RES 0 / 64 / 110 = 0.035 / 0.035 / 0.038 (before: 0.032 / 0.020 / 0.017 at RES 0 / 64 / 110). For the user's ear.

## Stage 3, the wavetable source (2026-12-09; the user approved the design)
BASIC's WAVE gains **TABLE** (4); new packed settings **OCT** (FX_A_PW, id 347, -2..+1, default -1 as before) and **POS** (FX_A_RING, id 357, 0..127 across the frames); **SAWS may be 0** (BASIC alone). The table (tools/alloy_tables.py ->
app/yh/alloy_table.h; the build moves it to the resource region, app/res/mkres.py, read with YH_TAB): 8 frames, one a key spectrum of the numpy sketch, linear between them (= linear between the spectra), int16, three band-limited copies
(24 harmonics of 256 samples up to 875 Hz, 12 of 128 up to 1.75 kHz, 6 of 64 above), read with a Catmull-Rom step. **Budgets found on the way:** (1) the app slot is 581,564 B and the image is 580,516 B: **1,048 B left**;
the first design (16 KB of tables as code) broke it, so the tables live in the resource region; (2) the region is 41 sectors (167,904 B of payload) and holds 162,744 B: **about 5 KB left**; a third table of this size will not fit
(APP_RES_SECTORS is the storage layout's: not changed). **What the numbers say (host, TABLE alone, off-harmonic energy, POS 0 / 40 / 80 / 127):** typical -70 dB or better at POS 0 and -65..-70 mid-table; the worst cases are the bright,
pulse-like frames at E5 and E6 (-42 dB at POS 127, -52 dB at E6 POS 40). **Causes found and fixed:** a linear read (images at -26 dB: now Catmull-Rom) and 1.9 x the table's peak clipping the soft knee (now 1.0, the table is 5 dB under a saw
at equal level; the BASIC level makes it up). **Cost of the cubic read:** not measured. Not heard yet. Read modes (BEND, MIRROR, SYNC, WRAP) are the next step, not built.
**Stuttering in the first sweep (2026-12-09, the user heard it in part 2):** my test moved POS in 40 steps a second; each step switched the frame mix at once, a click ten times a second ("the volume cutting quickly"). Measured as the
high-frequency (>3 kHz) burst at the step instants against the average: 2.6 x (max 12 x) with 40 steps, 0.7 x with 127. Not a fault in the oscillator, but a stepped POS would click for any control (an LFO, a knob, the matrix), so POS now follows
its setting through a slew of about 30 ms (a one-pole step every 64 samples; the first block takes the value at once): 40 steps drop to 1.75 x (max 6 x) at 20 ms; the final 30 ms was not re-measured. A fast LFO on POS is now slowed (corner near 5 Hz).
**Why the table sounds duller than the sketch (2026-12-09, the user's note on the smooth sweep):** the sketch has 160 harmonics, ALLOY's lowest copy 24 (about 2.6 kHz on A2). That is the storage: a cubic read is clean to about L / 10 harmonics, so more
harmonics need longer frames (96 harmonics = about 1,024 samples a frame = 16 KB for the low copy alone) and the resource region has about 5 KB left, the app slot 1 KB. Accepted for now (the saws, the filters and the fold bring the top end). Revisit when an engine
is retired and its resource blobs (for example HYBRID's patch table, 4.7 KB) are freed.

## Stage 3, WARP read modes (2026-12-09)
Two new packed settings on the TABLE row: **WARP** (mode, FX_P_PDF 367: BEND, MIRROR, SYNC, WRAP) and **AMT** (FX_P_PMF 365, 0..127), slewed like POS. All four bend the phase before the table is read: BEND squeezes it (u -> u^3 blended in), MIRROR blends toward forwards-then-backwards, SYNC reads faster (ratio 1..8) restarting each cycle, WRAP the same with a window that fades the seam. The mip choice allows for the faster read (steepest slope).
Off-harmonic energy at POS 50, amount 0 / 40 / 80 / 127: BEND A2 -73..-72, A3 -53..-62, A4 -46..-50 dB; MIRROR A2 -54..-68, A3 -46..-50, A4 -38..-42; SYNC A2 -54..-72, A3 -45..-50, A4 -40..-45; WRAP A2 -70, A3 -49..-56, A4 -43..-46. Worse than the plain table (-70) from A3 up (hard edges of SYNC/MIRROR are not band-limited: a known cost of this method, to be improved by more mips/an oversampled read if the ear says so). Not heard yet.
**Roughness in the first WARP renders (2026-12-09, the user heard it in MIRROR, WRAP, all through SYNC):** a hard step once a cycle (the read ends the cycle at a different table place than it starts: SYNC at a non-integer ratio, MIRROR always, WRAP at low amounts), which a table read cannot band-limit. Fixed with a BLEP at the cycle wrap, sized from the table values at both ends, and WRAP's window now flat-ended and mixed in by the amount. Off-harmonic energy at A2 (POS 50, amount 20..127): MIRROR -54..-67 -> -67..-70, SYNC -54..-72 -> -66..-72, WRAP -56..-70 -> -68..-72 dB. At A3/A4 it stays at -45..-55 (BEND too, which has no step): the warped table is bright by nature (harmonics at -30..-50 dB to 20 kHz at A4); the rest is the cost of a 24-harmonic cubic-read table at 2x. Slope kinks (MIRROR at its turn, SYNC at the wrap) would need a BLAMP: not built. **The app slot has 72 B left** (image 581,492 of 581,564 B).
**WARP grit, settled (2026-12-09):** the user hears a smooth bend on the pure-sine frame (POS 0) in all four modes, so the reading is clean. The grit on the bright mid-table frames (POS 50) is the content: bending a frame full of harmonics makes denser, brighter harmonics (they sit at -30..-50 dB to 20 kHz on A4). That is how warping a bright table sounds; the cures are a gentler frame, a lower POS, or a FILTER stage after it (the chain does that). Not a defect; not changed. Sweep-vs-steady differences measured with a windowed spectrum are mostly leakage of a moving spectrum.

## HYBRID retired (2026-12-09; the user decided: "Retire HYBRID")
Reason: the app slot had 72 B left, ALLOY needed room (presets, WARP's stored fields, further modules). HYBRID (Clipper's engine, 85 presets in the app's flash, its patch tables, 3 oscillators / 2 filters / 2 LFOs / matrix) went the way of SLICE: engine 29 stays reserved (core.h eng_gone: a sound of its that arrives plays as ANALOG's first), no longer offered; its code, tables (hybrid_pack.h, hybrid_patches.h), presets (HY in preset_pack.h, 126 rows of preset_xt.h, preset_xt.json), level trims, instrument layer entries (IN_/SYN_HYBRID, so inst numbers after GUITAR drop by one) and the idea lists' 31 references (idea.c) are removed. ALLOY took over the voice pool (its own 12 x al_vs_t, in .pool: smaller than HYBRID's 12 x 220 B).
**What the user gives up until ALLOY gains FM/ring/additive sources, formant and an LFO/matrix:** the keys and bells (FM BELL, FM KEYS, METAL, BELL, KEYS, HARPSICHORD, ORGAN, FLUTE, CLAV, WURLI, SOFT EP, TAPE KEYS, CHOIR ...); partly covered by FM6, DIGITAL, KALIMBA, OMNI, MODAL, WHEEL. The basses, pads, strings, brass and most leads are within ALLOY's reach (saws, table, FILTER/LADDER/FOLD/DRIVE, SYNC via WARP); HYBRID's PWM, wobble (LFO) and vocal sounds are not.
**Result:** image 581,484 -> 567,628 B (13.9 KB under the slot, from 80 B); free RAM 8,196 -> 11,284 B (unused pool and HYBRID's RAM code). Tests: PRESETS list indices and counts moved (basic.txt turn PRESET 297 -> 212; userpre_page prn 1182 -> 1109); HYBRID's edpages / presetxt cases replaced or dropped. demo.txt fails the same way as before (nev0).

## First table presets (2026-12-09)
ALLOY's presets store WARP and its amount now (alloy_x_t: warp, wamt); seven new presets from scratch: TABLE PAD, SYNC SWEEP (mono), BEND BASS (mono, DRIVE then FILTER), MIRROR PLUCK, WRAP BRASS, GLASS MORPH, FOLD TABLE (mono; FOLD then FILTER). Levels trimmed to INIT's RMS over each note's first 500 ms (capped by the peak). 12 ALLOY presets, 1,052 in all; the image 567,780 B (slot 581,564). Not heard yet; the names and the settings are a first draft for the user's ear to change.

## Motion for the table (2026-12-09; the user: the first presets were "plain and boring", BEND BASS the exception; approved: SHP moves POS)
Cause: nothing in them moved but the filter envelope. ALLOY now reads the modulation matrix's **SHP** destination as an offset to POS (units of POS: amount 40 at a full source = +-40, clamped 0..127; the part's SHAPE of 64 is the centre, as the other engines read it). Presets use slots M5/M6 through preset_xt.h (rows by hand: tools/gen_preset_xt.py already failed before on FM6 DX ORCHESTRA; preset_xt.json records them): LFO 2 or ENV 2 -> SHP, and -> E5 (stage 1's amount) for the filter or fold. TABLE PAD, GLASS MORPH, FOLD TABLE have LFO 2 sweeps (slow, slow, faster); SYNC SWEEP, MIRROR PLUCK, WRAP BRASS an ENV 2 morph per note. WARP's amount is not yet modulated (only POS). Measured: the first note's spectral centroid now moves (TABLE PAD 1.4 -> 3.4 kHz, MIRROR PLUCK 1.6 -> 3.6, FOLD TABLE 1.4 -> 0.7 kHz, WRAP BRASS 1.9 -> 1.2); BEND BASS unchanged. Not heard yet.

## FM source (2026-12-09; the user approved it, "add feedback too")
BASIC's WAVE gains **FM** (5): a sine carrier phase-modulated by a modulator (sine or triangle), a feedback on the modulator. With WAVE = FM the TABLE row's three settings change their names (fdesc is wave-aware): POS -> **INDEX** (0..127 = 0..10 rad; the SHP matrix destination moves it, so one envelope gives the bell / EP decay), WARP -> **MOD** (SINE, TRI), AMT -> **RATIO** (0.5 0.75 1 1.41 1.5 2 2.76 3 3.5 4 5 5.4 6 7 8 11; 2.76 and 5.4 are a bell's), plus a new **FEEDBACK** row (FX_A_PWM, 0..63 = 0..0.12 turn, id 358). **Deviation from the proposal:** no FINE ratio (the packed slots had no free 7 bits): the inharmonic ratios are in the list instead; MOD replaces it. Modulator saw / square were left out (they are not band-limited).
Band-limiting: the index is held so the note's sidebands stay under 14 kHz (the sine approximation's third harmonic of them then stays under the 44.1 kHz fold); the modulator has its own phase and, for the replay of 31 history samples, its last output is carried between blocks. Off-harmonic energy (ratio 2, INDEX 30 / 80 / 127): no feedback A2 -75..-74, A3 -73..-70, A4 -72, -69, -54, A5 -71, -53, -52 dB; feedback 30: similar up to A4, A5 -43; feedback 63 (textbook: high feedback goes chaotic / noisy): A4 -26 at INDEX 127, A5 -30. 4 presets: FM BELL, FM EP, FM BASS, FM BRASS (ENV 2 -> SHP). 16 ALLOY presets, 1,056 in all; image 569,332 B. Not heard yet.
**FM presets, second pass (the user: the bell "sounded like a bell being held while it was hit", the rest "okay, but very basic/plain"):** the bell's amplitude fell 25 dB in the first half second (envelope DEC 90) = a damped hit; now DEC 117 (about -17 dB at 2 s, rings several seconds), its index envelope shorter (55) and brighter (+70). The EP gets a DRIVE after its filter, a longer decay with a sustain (95 / 35) and more chorus; the bass a saw layer under it; the brass two saws under it, a filter swell (FENV 70) and drift. Trims re-set to INIT's level. Not heard yet.

## Free routing (2026-12-09; the user: "ultimate flexibility ... many different/random combos")
**Today:** a fixed layout: the sources (7 saws + one BASIC voice) are summed, then four stage slots in any order (FILTER, DRIVE, FOLD, LADDER), then the part's effects. **Wanted:** any module in any place, parallel paths, and random combinations to find sounds.
**Proposed design (the smallest that gives it): a slot list of 8, two buses.** Each slot holds one module and a few settings: MODULE (sources: SAWS, BASIC-saw/square/tri/sine, TABLE, FM, NOISE; processors: FILTER, DRIVE, FOLD, LADDER and later RING, PHASE SHAPER, ...), its own parameters (the ones above, per slot: a second FM or a second filter is just another slot), an AMOUNT and a ROUTE: which bus it works on (A or B) and how a source joins it (ADD, MULTIPLY = ring, or FM-INTO-NEXT-SOURCE). Slots run in list order; a processor changes its bus; the two buses are summed at the end (with a MIX). So: parallel paths (A and B), any order, the same module twice, a source after a filter (a source's ADD joins the filtered signal). A **RANDOMIZE** command fills the list with a sensible random chain (at most the voice-cost budget; a filter somewhere; levels trimmed) so the user can hunt; a LOCK per slot is optional.
**What it costs:** (1) **settings storage**: today's packed settings (7 words, 112 bits) cannot hold 8 slots of parameters. It needs a patch block per part, as MINI has ("P" "X" block in projects and user presets), and a shared-code change in params/edit for a row list that is slot-based: the largest part of the work. (2) **CPU**: each slot costs (vcost by module); the voice count falls with a bigger chain (already so: min 4, ALLOY's formula). A hard cap (say 8 slots, a cost ceiling) and RANDOMIZE honours it. (3) **RAM**: a voice's state grows (8 slots x about 24 B, plus phases): the 12-voice pool about 4 KB; free RAM is 11 KB. (4) **UI**: a slot page (8 rows: MODULE, AMOUNT, ROUTE, a SETTINGS sub-page per module); not a drawn graph (a later idea). (5) **The existing 16 presets** are rebuilt as slot lists (or dropped; the user said presets are not wanted) and the 'WARP'/'FM' rows become per-module pages.
**Staging:** A) the slot list with the modules we have, two buses, ADD only, the patch block, tests, the slot page; B) MULTIPLY and FM-INTO-NEXT; C) RANDOMIZE; D) new modules (RING, PHASE SHAPER, NOISE, a second table ...) one at a time, each measured. Everything is proposed here and not started; a decision is the user's.

## Free routing, stage A: the data model and the plan (2026-12-09; the user approved the design above)
**Findings that shape it (read from the code today):**
- A part's sound is a preset plus an **edit list** (synth.h SYN_EDIT_MAX = 36 entries a part, 4 bytes each, saved in songs, sections and user presets); an edited parameter is one entry, and a packed setting (a VF id, FMX_BITS: a field of one of the words P_LN0..P_LN6) counts as one entry **per field** (edit.c ed_ix maps VF k to the index P_COUNT + k). Eight slots of seven fields each would be 56 entries: the patch would be "full" (-1) at 36. So the edit index of a slot field must be its **word's** (ed_ix: a bank field maps to the bank word), and one slot costs at most three entries: 8 slots = 24, with the globals under 36.
- The track's parameter array has no spare words (P_E0..P_E7 and P_LN0..P_LN6 = 15 are in use by today's layout; the rest belong to generic features). The bank is **new parameters**: 24 words (P_AL0..P_AL23, appended before P_COUNT; P_COUNT grows by 24, so every VF / motion id (P_COUNT + k) moves: no saved-data compatibility is needed yet, HANDOFF rule 7; a PE descriptor row each (about 400 B of flash)). RAM: 24 x 2 B x 4 parts = 192 B.
- The render today is one oversampled sum (7 saws + BASIC) -> one half-band -> four stages at the base rate. In the slot model every source slot is its own oversampled signal, decimated by the half-band (cost per source slot ~ 16 multiplies a sample), then added to its bus at its place in the list; sources that sit before any processor on a bus may share one sum and one decimation (an optimisation to do after it works).
**Data model:** 8 slots x 3 words. Word 0: MODULE (4 bits) | ROUTE (3 bits: bus A/B, join ADD / MULT / FM-NEXT; stage A reads bus and ADD only) | AMOUNT (7 bits). Words 1 and 2: three 7-bit fields each (S1..S3, S4..S6; only seven bits' worth of use each). Modules: 0 OFF, 1 SAWS (count, spread, sides), 2 SAW, 3 SQUARE, 4 TRI, 5 SINE (OCT each), 6 TABLE (POS, WARP, WARP AMT, OCT), 7 FM (INDEX, RATIO, MOD, FEEDBACK, OCT), 8 FILTER (cutoff = AMOUNT; RES, KEY), 9 DRIVE, 10 FOLD, 11 LADDER (RES, KEY); 12..15 reserved (RING, PHASE SHAPER, NOISE ...). Globals kept: HPF and DRIFT of the SAWS module (SAWS settings S4..S5), the output MIX of the two buses. The page: per slot three rows (SLOT: MODULE ROUTE AMOUNT; S1 S2 S3; S4 S5 S6) with names from fdesc by the module (as INDEX / RATIO are today); 24 rows are long, so the rows of an OFF slot should be skipped by the page (a row-visibility hook) or the slots grouped 4 + 4 on two pages.
**Steps (each one commit with tests; the host's test script app/tests/alloy.txt grows):** A1 the bank (params, FMX_BITS-like fields, ed_ix word mapping, the VF fdesc by module, rows, pset, the project / user-preset round trip test); A2 the new render reading the slots (the old fixed layout expressed as slot lists: tools/alloy_presets.py converts the 16 presets, the output must match today's renders to the sample for the INIT, a table and an FM preset); A3 the second bus and the MIX; A4 voice cost from the slots; A5 docs, MANUAL, the sound assistant's words. Then B (MULTIPLY, FM-NEXT), C (RANDOMIZE with a cost budget), D (new modules).
