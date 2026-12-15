# ALLOY's wavetable in view of Shrub: scope

Status: written 2026-12-15. **A scope, not a plan: nothing here is built, and what ALLOY becomes is the user's call.** Sizes and costs
are estimates from the code and the generators unless marked "measured". Nothing here says anything sounds good: listening is the
user's.

Aim (the user): get the wavetable part of ALLOY closer to what Shrub does on the FM-1.

## 1. Where ALLOY's TABLE stands (from `eng_alloy.c`, `tools/alloy_tables.py`)

- A slot module among 19, not an instrument of its own: one TABLE source per slot, up to eight slots, so two tables is already possible.
- Content: 2 banks (BASIC; VOCAL + DIGITAL + METAL + SYNC), 8 frames each, 256 samples a frame, built additively (key spectra), int16.
- Band limiting: 3 mips of 24 / 12 / 6 harmonics (256 / 128 / 64 samples), chosen by pitch (under 875 Hz, under 1750 Hz, above).
- Read: cubic step between samples, linear between the two neighbouring frames, POS slew about 30 ms, the matrix can move POS.
- Warp: 4 modes (BEND, MIRROR, SYNC, WRAP) with WARP AMT; each is a phase warp, read before the table.
- No unison on TABLE (SAWS has its own stack of up to 7).
- Flash: 14,336 B in the resource region (AL_TAB0..5), read in place.

## 2. What Shrub has (its public guide, read 2026-12; not heard here)

72 tables, two oscillators, unison up to 8, about 25 warp modes, 26 position-remap curves, a 16-slot matrix, user WAV tables (up to 64
frames of 2048 samples) and an additive table builder.

## 3. The gaps, ranked by how much they would change the sound

| # | Gap | What it is | Why it matters |
| --- | --- | --- | --- |
| 1 | Top end of low notes | 24 harmonics under 875 Hz: a note at 110 Hz stops at about 2.6 kHz | Low and mid notes sound dull next to a table read with 64+ harmonics |
| 2 | Table content | 16 frames in all, from 12 or so recipes | A wavetable synth is mostly its tables |
| 3 | Unison on TABLE | none | The wide, thick sound people mean by "wavetable" |
| 4 | Warp modes | 4 (all phase warps) | Shrub's ~25 are a large part of its character |
| 5 | Position response | linear only (the matrix can shape it) | Cheap: a curve on POS |
| 6 | User tables | none | Needs a way to get a WAV in; probably out of scope on this device |

ALLOY already has what Shrub's second oscillator and matrix give (two TABLE slots, 8 slots, a matrix with 16 sources and the
LFOs and ENVs), so those are not gaps.

## 4. Work packages

**A. Bandwidth (gap 1).** Add mips for the low notes: for example 512 samples (about 64 harmonics) under 220 Hz and 256 samples (about 32)
under 440 Hz, keeping today's 24 / 12 / 6 above. Cost: the generator (`tools/alloy_tables.py`) writes the extra mips; the read path
(`eng_alloy.c` around the mip choice) gains two cases. Flash: 8 frames x 512 x 2 B = 8 KB for the new low mip of one bank, so about
16 KB for both banks if both get it (less if the 256-sample mip takes the 175 to 440 Hz band only). CPU: none extra (the same read);
the table is bigger in cache terms only. Test: host renders, spectrum at 55 / 110 / 220 Hz before and after (measured, not listened).

**B. Content (gap 2).** A better generator: a spectral recipe per frame (harmonic amplitudes and phases) written by a Python tool, so tables
are authored as recipes, not typed. Tables to add are a design choice (the user's). Flash per table is frames x samples x mips: with
the structure of A, **one 8-frame table costs about 8 x (512 + 256 + 128 + 64) x 2 B, or about 15 KB**. That is the real limit: **at today's
spare, about two tables.** Cheaper shapes: (i) 16-frame tables at lower resolution for the mid bands; (ii) store 64 harmonics of
int8 amplitudes per frame (128 B) and build the mips into RAM when a table is picked: tiny flash, but RAM is 8,340 B free and a
built mip set is 1.5 to 3 KB a table in use. Needs a decision (section 6).

**C. Unison (gap 3).** N detuned reads of the same table, summed, with a spread and a blend. CPU: TABLE reads are the dearest source
after the ladder; N reads cost about N times (the extra copies can use linear instead of cubic). It goes through the voice-cost
budget (`alloy_vcost`, `ALLOY_ALLOW 24`): a 4-voice chord with unison 5 would not fit, so the voice count falls (the budget already does
this for SAWS). Proposal: unison 1 / 2 / 3 / 5, cheap copies, the cost model updated. **Not measured on the unit**; the host numbers
are indicative only. Flash: about 0.5 KB.

**D. Warp (gap 4).** New phase-domain warps only (amplitude shapers like FOLD and CRUSH already exist as processor modules, so they stay
there): for example ASYM (PWM-like skew), PWM, QUANT (stepped phase), FLIP, SMEAR, a self-FM, a RM by a sine at a ratio, REVERSE.
Each is a few lines in the warp switch; the enum list `N_ALLOY_WARP` grows and the tests count it. Flash: about 50 to 150 B a mode. CPU: small;
SYNC / WRAP already show the cost of a phase warp. Proposal: 6 to 8 new ones; the user picks them.

**E. Position curves (gap 5).** A CURVE field on TABLE (LIN, EXP, LOG, S, STEP, ...). About 0.3 KB, no CPU. Fits in the same edit as D.

**F. User tables (gap 6).** Not scoped: no file route onto the device is planned; revisit if one appears.

## 5. Flash we have, and what it can hold (after the ANIMAL retirement)

| Where | Spare | Notes |
| --- | --- | --- |
| App slot | 16.9 KB | The image is read in place, so a table can live here; a table in the image counts against code |
| Resource region | about 9.8 KB | Read in place too; where ALLOY's tables are now |
| Region, if TERRAIN and VECTOR went | +18.9 KB | Their tables (8,192 + 10,752 B); their code frees 3.4 KB more of the slot |
| Region, if DIGITAL went | +0 | Code only: 5.8 KB of the slot |

Total spare for tables and code today: about 26 KB. A and C and D and E together: about 17 KB (16 of it tables) before any new table.

## 6. Decisions for the user

1. **Order.** Proposed: A (bandwidth), then D + E (warps and curves, small), then C (unison, needs a CPU reading), then B (content).
2. **Flash budget for tables**, or whether more engines go (TERRAIN and VECTOR together give the most, 22 KB; DIGITAL, PLAITS, OMNI
   follow: see `docs/FLASH-INVENTORY.md`).
3. **Tables built on the device from spectra (RAM) or stored (flash).** Stored is simple and safe; built is far cheaper in flash
   but costs RAM we do not have without trimming something.
4. **Unison**: how many voices, and whether the lower voice count in chords is acceptable (ALLOY already trades voices for cost).
5. **Warp list**: which of the candidates in D.
6. **Which tables.** What the new content should be (what you have heard on Shrub you want closer to).

## 7. How each package would be checked

Host renders with spectra before and after (bandwidth, aliasing); host tick counts per voice (indicative); the device build's size
check; then a WAV of each change in the conversation for the user to hear. No CPU figure for the unit exists until it is benched
there.

## 8. Decisions (2026-12-15) and progress

- Order (the user): bandwidth, warps + curves, unison, content. Budget (the user): no fixed limit, ALLOY is the priority; engines go as
  ALLOY needs flash (each one the user's call).
- **A, step 1 done:** bank 0 has a 512-sample, 48-harmonic copy (AL_TAB6, 8 KB) for notes under 437 Hz. Measured on the host (the
  brightest frame, A2 110 Hz): centroid 744 -> 1291 Hz, 3-6 kHz energy -40.8 -> -8.4 dB of total. Unchanged above 437 Hz. Resource region now
  182,672 of 184,288 B (1.6 KB spare); app slot 564,848 B.
- **A, still to do:** bank 1 (needs its recipes widened past 24 harmonics, the SYNC frames only gain much) and a 1024-sample, 96-harmonic copy under
  220 Hz (16 KB a bank): both need flash from an engine retirement (TERRAIN and VECTOR give 19 KB of region).
- TERRAIN and VECTOR retired (commit bd7bd53): region 20.5 KB spare, app slot 20.5 KB spare.
- **A, step 2 done:** bank 0 also has a 1024-sample, 96-harmonic copy (AL_TAB7, 16 KB) under 219 Hz. Measured (brightest frame, vs the 512-only
  build): A2 110 Hz 6-10 kHz share -42.4 -> -9.4 dB, centroid 1291 -> 2293 Hz; C2 65 Hz centroid 768 -> 1365 Hz. Region 180,104 of
  184,288 B (4.2 KB spare). Bank 1 still has only its 24-harmonic recipes (its SYNC frames would gain from a wider copy: 8 KB, not yet done).
- **A, step 3 done:** bank 1 has a 512-sample copy (AL_TAB8, 8 KB, in the image: alloy_table2.h) under 437 Hz, 48 harmonics in the two SYNC frames,
  the six recipe frames as before. Measured (SYNC frame): A2 110 Hz 3-6 kHz share -44.3 -> -13.1 dB. App slot 568,964 B (12.6 KB spare); region
  unchanged (4.2 KB spare). Bandwidth (package A) is finished except a 1024 copy for bank 1, which is not worth 16 KB for two frames.
- **D done (first four):** WARP has 8 modes: ASYM (the cycle's middle moved off centre), PWM (the table in the first part of the cycle, the rest held),
  FM (the phase moved by a sine of itself), RIPPLE (by a faster one, four to the cycle) after BEND MIRROR SYNC WRAP. Each maps the cycle onto itself, so no
  step at its end; the mip choice allows for each one's steepest slope. Host renders at A3 and A4 show no blow-ups; PWM at full amount is the most aliased
  (-39 dB inharmonic share at 440 Hz, as MIRROR is). App slot 569,632 B (11.9 KB spare). **Not done: E (position curves)**: a TABLE slot has no free
  field (POS, WARP, WARP AMT, OCT; SEMI, FINE, RESET, BANK), so a curve needs a fifth field or a combined entry: the user's choice.
- **E done (2026-12-15):** each slot has a CURVE (LIN, EXP, LOG, S) on the position of a TABLE: two bits a slot in P_LN7 (the DRUM's eighth lane
  level; ALLOY's pset clears it), the SLOTS grid has a twelfth column, hidden on every module but TABLE. Host check (A3, brightest-ish frames): the
  spectral centroid differs by curve at POS 32 / 64 / 96 (469 / 222 / 963 / 238 Hz at 32). App slot 569,752 B (11.8 KB spare).
- **C done (2026-12-15):** TABLE has UNISON (1, 2, 3 or 5 voices) and DETUNE (0..15, steps of 4 cents for the widest voice, default 6) per slot: the SLOTS
  grid has 14 columns. The primary voice reads as before (cubic); the extra voices read the same two frames linearly, each with its own phase (the source state's
  words 1, 2, 5, 6), the same warp, and 1 / sqrt(n) of the level (host level at 1, 2, 3, 5 voices: RMS 971, 958, 979, 971). Storage: P_LN6 (UNISON), P_LN5 and P_LN4 (DETUNE);
  ALLOY's pset clears them. **Cost (host, 200 s of one note): SAW slot 0.48 s, TABLE 0.68, TABLE unison 2 / 3 / 5 0.77 / 0.85 / 1.03; the voice cost model adds 120 units
  (~2.4 voices' share) per extra copy, from that ratio: NOT benched on the unit (tools/bench/devbench_pkgs.sh --alloy builds the package).** A 4-note chord with unison 3 or 5
  holds fewer voices (ALLOY's allowance of 24 units). App slot 571,164 B (10.4 KB spare); SRAM free is 8,228 B against 8,192 kept spare: little room left in RAM.
- **Unison on the unit (2026-12-15, devbench --alloy at e6ee690, a voice's share of a core):** SAW 5.8, TABLE 18.0 (the model had 13), TU2 23.8, TU3 31.3, TU5 43.3: each extra
  unison voice ~6.2 % (a third of a TABLE voice, as the host's ratio said). The model is now TABLE 538 units (was 354) and 227 a unison voice. TABLE is dearer than before the
  mip copies: NOT so. Bench readings of TABLE: before the mips (bf6e566) 13.1, with them (4018020) 13.5, with warps and curves (8166fdf) 13.4, with unison (e6ee690) 18.0, and FM and SYNC 1 to 1.5 dearer
  too: the unison loop inside al_src_basic's sample loop (and its phase arrays) cost every basic source. Now al_src_basic is as at 8166fdf and unison is al_src_uni, which calls it once a voice
  (each extra voice a full cubic read, its own phase in the state's words 1, 2, 5, 6, level 1 / sqrt(n)): one voice costs what it did. The model: TABLE 372 units, 335 an extra voice. **Unit, 288edb9 (one voice playing each): TAB 13.3, TU2 23.4, TU3 32.2, TU5 49.9, FM 11.4, SYNC 11.0: the penalty is gone; an extra voice costs 9.3 %**
  (the in-loop copies cost 6.2 % but taxed every source 1 to 5 points). Unison 5 is ~50 % of a core for one voice: more than ALLOY's allowance (24 units, ~33 %): a cheaper extra voice (a lighter read) is the open option.
- **B done in part (2026-12-15):** four banks, written as spectral recipes in tools/alloy_tables.py (organ_frames, epiano_frames, clav_frames, sweep_frames; copy_t, emit_t): ORGAN (AL_TAB9, 128 samples, 2 KB), EPIANO
  (AL_TAB10 128 + AL_TAB11 64, 3 KB), CLAV (AL_TAB12 + AL_TAB13, 3 KB), SWEEP (AL_TAB15 256 samples / 24 harmonics under 875 Hz in the resource region, 4 KB; AL_TAB14 64 / 6 harmonics above, 1 KB). The BANK field is now
  three bits (P_ALT bits 13..15), range 0..5; al_xtab picks the copy for banks 2..5. 13 KB in all: resource region 184,208 of 184,288 B (80 B spare), app slot 579,844 of 581,564 B (1.7 KB spare). Host: inharmonic
  content -65 to -68 dB, rms ~1000 across notes and positions; the busiest ORGAN frame at A6 is -43 dB (bank 0: -55), the cost of one 128-sample copy. Not heard on the unit. Shrub's 72 tables would need the whole flash:
  ~10 KB a table at one 512-sample copy is 700 KB.
- **Presets (2026-12-15):** 12 ALLOY presets for the new features (tools/alloy_presets.py: DRAWBAR ORGAN, ORGAN SWELL, EP TINE, BARK EP, CLAV FUNK, CLAV STAB, SWEEP LEAD, SWEEP BASS, RIPPLE KEYS, FM WARP LEAD,
  UNI SYNC LEAD, S CURVE PAD), movement by LFO2 or ENV2 on POS (tools/preset_xt.json). 1,018 presets in all. The dead preset packs of ANIMAL, TERRAIN and VECTOR (1 KB) were dropped to make room: the resource region has 1.3 KB spare.
