# RANDOM on every engine: scope (2026-12-16)

A scope, not a spec. Nothing here is built. It says what a roll on any engine would be, what it can reuse, what it costs and in which order it
could be built, so the order and the open questions can be decided first.

## 1. What a roll is today (ALLOY only)

- ROLL / SEED / SIZE build a **chain** (sources, then processors) from a seed (`al_gen`), set the module settings in ranges that sound, then add
  **movement** (`al_g_move`: matrix routes, LFO and ENV 2 settings), then the amp envelope. TYPE, WEIGHT and MODE shape the chain; MOVE and AMOUNT
  (2026-12-16) shape the movement.
- Everything in the chain step is ALLOY's own (its slots, modules and cost budget). The **movement step is mostly not**: it writes the
  modulation matrix, the two LFOs, ENV 2 and the amp envelope, which every engine has.

## 2. What every engine shares (already there)

| Shared by all 25 engines | Where |
| --- | --- |
| Amp envelope, ENV 2/3, LFO 1..4, the 8-slot modulation matrix, the sends (chorus, delay, reverb), filter cutoff (CUT / SHP), pitch, amp, pan, voice mode | common `p[]` ids (about 340 of them) |
| The engine's own 8 knobs, `E1..E8` (`P_E0..P_E7`), each a **matrix destination** | `engine_t.edit[8]` |
| Preset lists, with a sound-type letter for each preset | `pk`, `ptype` |
| The editor's shared page group (PART) | `ED_SHPG` in `edit.c` |

So the movement half of a roll (MOVE and AMOUNT) can work on every engine with no new engine code: LFO or envelope routes to CUT, SHP, PITCH,
AMP, PAN and any of the engine's eight knobs.

What the engines do **not** share: what their knobs mean (ANALOG: WAVE DTN MIX NOIS CUT RES DRV KTR; DIGITAL: ALG R2 R3 R4 IDX MDEC FB WAV;
PLAITS: MODEL HARM TIMB MORPH AUX TONE LPG VEL; DRUM: MORPH TUNE TONE DECAY ...), their further settings (the editor rows run from 10 for MINI
and PROPHET to 54 for ANALOG and 125 for JUNO), which of those are safe to randomise, and what a voice costs.

## 3. Three ways to roll, from cheap to hard

**A. Re-move (movement only).** ROLL keeps the engine's sound and redraws the movement: routes, LFO and ENV 2 shapes, plus sends. MOVE and AMOUNT
work as now. Needs, per engine, a small tag table (which knob is the main "morph" knob, which is brightness/resonance, if any): about 4 bytes
an engine. Safe: the base sound is a preset's, so it cannot come out silent or harsh.

**B. Anchored roll.** A seeded pick of a preset of the chosen TYPE (the presets already carry a type letter), then each knob nudged by an amount
that AMOUNT sets, then A on top. Generic: works on every engine with presets and needs no per-engine ranges. The risk is sameness: it stays
near the presets.

**C. From-scratch roll.** Each engine gets a table of the knobs and rows worth randomising, each with a range and a weight (as `GT` is for
ALLOY's modules), plus rules for the combinations that fail (FM6 algorithm and operator levels, PLAITS models, FMINI's packed patch, DRUM
kits). This is the only way to get ALLOY's variety, and the only one that needs listening, engine by engine.

A then B then C is the build order: each is useful alone and each reuses the one before.

## 4. Constraints found

1. **SRAM.** Headroom is 8212 B against the 8192 B the build keeps, so about 20 B. A new plain parameter costs 2 B a track and more in the
   motion tables. **No new plain parameters.** TYPE, MOVE, AMOUNT and the seed already live in `P_AL*` words and `P_ALSD/ALSZ/ALSH`, which exist
   in every track's `p[]` and are unused by every other engine, so they can be reused as they are.
2. **Flash.** About 9.9 KB spare on main (after the gem pictures went). A: roughly 1 to 1.5 KB with the tag table. B: another 1 KB or so.
   C: 100 to 300 B an engine for its table, so a few engines at a time, and the budget has to be re-checked after each.
3. **Where the page lives.** RANDOM is ALLOY's own rows today. For other engines it would be a shared group like PART (`ED_SHPG`), so it
   appears on every engine without 25 copies. Engines that already use all their pages' room need checking.
4. **ROLL anywhere** (HOME held + E4) already calls one function, `synth_edit_roll`; it would call the engine's roll instead of refusing.
5. **Cost guard.** ALLOY holds 24 units of CPU a part. Other engines have a `poly` cap and no cost model, so a roll must not push a heavy
   setting (PLAITS models, FM6 operators, DRUM's FM) past what the engine can hold; this needs one measurement pass per engine on the host
   bench, and the device bench after.
6. **Special cases.** DRUM and WSEQ (sampled or sequenced voices), KALIMBA and MODAL (struck), FM6 (own envelopes), FMINI (a packed patch with its
   own 'P' 'X' block). Each needs its own rule or a refusal ("NO ROLL FOR DRUM").
7. **Determinism.** The seed has to give the same sound on every engine, as it does on ALLOY, so a saved patch can come back. Each engine's
   table must therefore be drawn in a fixed order (as `al_g_*` is).

## 4b. Built (2026-12-16): phase 0 and 1 for ANALOG

`GEN_T` in `eng_alloy.c` holds a row of five knob numbers per engine (cutoff, resonance, the morphing one, another, grit; ANALOG: CUT RES MIX DTN DRV); an engine with a row rolls (`alloy_roll_ok`). `alloy_gen_other` gives it movement from the seed with ALLOY's MOVE recipes (`AL_MG`) aimed at those knobs. The RANDOM page for such engines is two shared rows in `edit.c` (`ED_SHARED`). The roll's arp (`ed_roll_arp`) is on ALLOY and the others, and reaches the track through `arp_from_roll` (`arp.c`). Next engines: a row in `GEN_T`.

## 4c. Built (2026-12-16, later): a roll for 18 engines

The roll now draws the sound as well as the movement. ANALOG has a written table (`gen_analog`: knobs, OSC 2, poly mod, ring, sub, filter envelope, filter model). Every other rolling engine (DIGITAL PHASE LOFI VOICE WHEEL NOISE JUNO OMNI KALIMBA GUITAR ACID DRIFT PLAITS STRINGS VPS MODAL PROPHET) goes through `gen_auto`: each of its eight knobs drawn over its range (a level knob left alone, one in four kept near the preset's), the cutoff, resonance, drive and the first two other knobs found by their labels for the movement to aim at. `gen_common` gives all of them the amplitude ADSR, voice mode, glide, drift, unison detune and the sends by TYPE. Left out: DRUM, WSEQ, FM6, FMINI (each needs its own rule). Host calibration (10 rolls each, TYPE ANY): none silent, none clipping; level spread about 10 dB either side of the preset (ANALOG's quietest -66 dB against -37). The engines' own further settings (the rows past the eight knobs) are not rolled yet.

## 4d. Built (2026-12-16, latest): the ENGINE card and OCT+

OCT+ on the RANDOM page rolls and OCT- goes back (no ROLL card, no HOME key). ENGINE (THIS, ANY, or an instrument by name; `FX_ALEG`, slot 7's first word) is read by `roll_new` in `play.c`: a change of instrument loads a preset the second seed picks, then the roll's settings and seeds are put back (`synth_roll_save` / `synth_roll_load`). The page's summary lines (`synth_edit_roll_text`) name the engine, TYPE and MOVE, the sound, the routes and the arp.

## 5. Phases

| Phase | What | Result |
| --- | --- | --- |
| 0 | Shared RANDOM group (ROLL, TYPE, MOVE, AMOUNT, SEED) on every engine; ROLL on engines with no roll yet says so | the page exists everywhere |
| 1 | A on all engines: tag table, MOVE and AMOUNT working | any engine: ROLL gives it new movement |
| 2 | B on all engines | ROLL changes the sound too, near the presets |
| 3 | C, an engine at a time, in an order you choose: 3 to 5 candidate renders each, you pick the ones that work, the table is tuned on those | the engines you care about roll as widely as ALLOY |
| 4 | ENGINE = ANY: a roll picks the engine too | a "surprise me" roll across the instrument |

Phase 1 is a few hours of work and testable on the host; phase 3 is open-ended and is paced by your listening.

## 6. Decisions

1. Which engines come first for phase 3 (a short list is better than all 25).
2. Should ROLL on another engine **keep** the engine's sound and change the movement (A), or change the sound (B, C)? A first is the safe default.
3. Is TYPE (BASS, LEAD, PAD, KEYS, PLUCK, FX, ARP) meaningful on every engine? Drums and noise have no such types.
4. **Decided (2026-12-16): a roll reaches every sound-changing parameter, the arpeggiator included** (it might come out an arp sound: on or off, pattern, rate, range, with a chance and a depth set by MOVE and AMOUNT; an ARP word on MOVE asks for it). Today a roll does not touch the arp (`P_AMODE..P_APROB`, which a preset's `pset` can already set: `pset` returns 1 when the patch set the arp). The roll must put the arp back to its own when it does not choose one.
5. Engines to leave out for good (DRUM and WSEQ are the likely ones).
