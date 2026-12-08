# CPU audit: the whole firmware

Written 2026-11-26. **Goal:** bring the CPU readout down in real use, not just in one case. Every part of the firmware
that runs while sound plays gets looked at. Savings that change the sound are allowed. Each of those goes through a
render listen (OFF, then on), and the user accepts or declines it.

The readout shows the **busier core**. So a saving on one core only lowers the number if that core is the busier one.
Every measurement below records both cores.

---

## Phase 0: the measuring kit (first session) — DONE 2026-11-26

Built: tools/bench/ (bench.py, renders.py, devbench.sh), the probes (app/bench.h, app/bench_rows.h), CPU-LEDGER.md
with the host baseline. The device's table is built but not yet flashed (the first checkpoint). HANDOFF has the
details and the defaults picked (what S2 and S7 are).

So far the timings came from a scratch copy that was thrown away each time. Before the audit, make a kit that stays in
the project.

1. **Host bench (kept in `tools/bench/`).** It builds the host firmware with cycle timers around every stage: the base
   audio path, the split between the cores, each part's voices, each engine's stages, the effects' setup, each effect,
   the plate and the mix. It plays a fixed scene, takes the best of several runs pinned to one CPU core, and prints a
   table in cycles a sample for each core. One command runs the whole suite.
2. **The standard scenes.** These are the cases every saving is measured against:
   - **S1:** your case. FM6 TINE EP chords on SELENITE, K2..K4 at 100 %.
   - **S2:** the worst case. Four heavy parts playing at once, with effects up.
   - **S3:** the drum kit plus a chord part.
   - **S4:** each engine alone, a chord of four, no effects. This ranks the ~22 engines.
   - **S5:** each of the 32 effects alone, at full. This brings back the per-effect table.
   - **S6:** idle: a project loaded, nothing playing.
   - **S7:** sequencer, arpeggiator and song all busy (lots of notes, ratchets, note repeats).
3. **Device bench table, brought back.** The device pays a different share than the host does. For example, the
   effects' fixed charge is about twice the host's share there. So a test build again shows the cost table at power-on
   (S4 and S5 on the device, in % of a core). You flash it and photograph the screen. This happens at the start and
   at checkpoints, not every session.
4. **Render set for the A/B listens.** One script renders S1..S3 plus the existing sets (all_gems, gem_fx, demo,
   drums) to WAV. A second mode checks a change byte for byte against the last commit, for the same-sound savings.

**Output:** `CPU-LEDGER.md`, a ranked map of where every cycle goes in every scene, on host and device. Every later
change adds a line to it: what it saved, same sound or not, and your verdict.

---

## Phase 1: the areas, in the order of likely payoff

Each area gets the same steps: measure → rank → same-sound savings first → then sound-changing options, each rendered
for you to judge.

### 1. FM6 voices (the current limit in S1)
- **What's there:** `app/yh/fm6_core.c` (the six operators, ~2/3 of FM6's time), `eng_fm6.c` (envelopes, pitch,
  output).
- **Same sound:** operator loops arranged so the samples don't wait on each other (the FPU runs independent work
  ~1.4x faster); skip operators whose level is zero; envelope work once a block instead of once a sample where it's
  exact.
- **Sound-changing, for listening:** operators below audibility skipped; envelopes at a control rate; fewer chord
  voices or a shorter release on FM6 only; feedback computed more cheaply.

### 2. The effects' fixed charge (~10 % of a core per part on the device, once any effect is on)
- **What's there:** `app/synth/layers.c` `lay_block`: setup, the head, the chain, the ring pass, the stereo end.
- **Why it matters:** the per-effect table shows the charge is mostly overhead, not the effects' own work. With four
  parts, that's ~40 % of a core. On the device this is the largest share nobody has explained yet.
- **Same sound:** find out why the device pays twice the host's share (the code's layout in flash, tests per sample,
  calls that aren't inlined); skip stages that have nothing to do.
- **Sound-changing:** knob character values (`lay_c1`) updated every few blocks instead of every block; cheaper
  tanh / exp.

### 3. Each effect's own work (32 effects)
- The S5 table ranked. Starting with the heaviest: RESONATOR, AM RADIO, OLD PHONE, PLAY OF COLOUR, CHORUS, ECHO.
- **Sound-changing options:** lower internal rates (as ECHO and the plate already did), fewer taps, simpler filters,
  an effect asleep once its tail is under -84 dB.

### 4. Idle parts and the split between the cores
- **2026-11-26:** the kit's effects on core 1 tried: no gain (syn_plan already balances by the other parts; the device
  reads WALL, core 0's work and its wait: CPU-LEDGER.md). Left: core 0's serial work, the idle parts.
- **What's there:** `app/synth/synth.c` (the parts, `syn_plan`, the mix) and `voice.c`.
- **Same sound:** idle parts cost ~95 cycles a sample in total in S1. Track why a silent part still costs anything:
  its effects gliding, its modulation, the parts' preset effects. The split's overhead (~26 a sample) can probably be
  made cheaper without changing the sound.
- **Sound-changing:** parts with no notes and no tails put fully to sleep, with their state frozen.

### 5. The other engines (~22) and the drum kit
- Ranked by S4 cost × how many presets use them. The heaviest few each get the FM6 treatment.
- **Drums:** `drumx_voice.c`, `drum_smpl.c`, `drum_lcd4.c`, `drum_hort.c`.
- Engines no one uses much get only cheap checks: values computed per sample that don't change, slow 64-bit maths
  calls, divisions.

### 6. Voices, modulation and the load guard
- **What's there:** `voice.c` (allocation, envelopes, `track_render`) and `mod.c` (the modulation matrix).
- **Options:** modulation at a control rate where it's exact; the voice budget by engine weight, as Melodee does,
  instead of a fixed count of 8 or 12; the load guard's thresholds (80 / 90 %).

### 7. The base audio path and the code's layout
- **What's there:** the audio interrupt, the buffer conversion and the codec handoff (fm1-base), the sync between the
  cores (`cpu2.c`), and how the load is measured.
- **The code's layout:** JIANT went from fine to crackling when 6 KB of UI code shifted the engines in flash. Check
  whether the hottest code sits in RAM or in a fixed flash order. It was measured as "no cache problem" with one part;
  re-measure in S2.

### 8. Control-rate work on the sound's path
- **What's there:** `seq.c`, `arp.c`, `song.c` and the crystals' routes (`crystal.c`), plus anything that runs once a
  block inside the audio interrupt. Measured in S7. Most likely small, but not yet measured.

### 9. The screen and input (smoothness, not the readout)
- The lattice, LCD transfers and input scans run in the time the audio leaves, so they don't move the readout. Still,
  check that none of them steal from the audio: locks, interrupts left off, bus contention while the LCD transfers.
  Frame-rate numbers come from VW_STATS 1 on the device.

---

## How each change is handled

- **Same sound:** checked byte for byte across the full render set. If identical, it's committed without a listen,
  and the saving is reported.
- **Sound-changing:** OFF and on WAVs rendered from the scenes it affects and sent to you, with what to listen for and
  how far under the mix the difference is (dB). You decide; your verdict goes in the ledger. Declined changes are
  reverted but stay recorded, so they aren't proposed again.
- **Several small sound changes to one area** are offered together and as separate A/Bs, so each can be declined on
  its own.
- **Device checkpoints:** after every two or three areas, a flash. The bench table plus the GLO readout (CPU, PEAK,
  DROPOUTS, VOICES CUT) in S1 and S2, photographed. Host numbers alone don't count as done.
- **One area per session,** as the working rules say. Each session starts from the ledger and ends with the ledger
  and HANDOFF updated.

## Rough size

Phase 0 is one session. Areas 1–4 are probably one or two sessions each; areas 5–9 one each, some shorter. That's
about 12–15 sessions in all, with three or four device flashes along the way.

## The user's answers (2026-11-26)

- **Target:** as low as possible, but the bar that matters is **four parts playing with heavy effects and no sound
  dropping out** (DROPOUTS 0 on the device). S2 is the scene that decides when the audit is done. S1 and S3 still
  count for everyday use.
- **Limits:** common sense. Cutting an engine to 1 voice is out. A moderate cut, such as 6 voices to 4, can be
  proposed and listened to. The same spirit applies everywhere: trims to try by ear, nothing that guts an engine or
  effect.
