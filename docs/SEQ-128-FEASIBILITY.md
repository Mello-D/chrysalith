# Feasibility: 64 to 128 sequencer steps

Study only (2026-12-02). No feature code was written. One scratch experiment (`SQ_NSTEP` 64 to 128) was built, run and
reverted; the working tree is clean.

## Verdict

**Feasible, and smaller than it looks.** The `NSTEP` in `app/yh/core.h:17` is a red herring: `yh_compat.h:76` sets
`NSTEP 1`, so Yehnah's `step_t step[NSTEP]` (core.h:764) is one unused entry. The real sequencer is `app/seq/seq.c`
(CHRYSALITH's own): **event-based** (a pattern is a list of events at tick positions, 48 ticks a step), four tracks, and
a **per-track length of 1..`SQ_NSTEP` steps already exists** (`seq.h:14`, LEN knob in 4-step jumps, play.c:553).
So memory does **not** scale with the step count; only the length limit, one packing format and a few caps do.

**Recommended: option (d), widen the existing per-track length to 128 (64 stays the default).** It is "NSTEP = 128 with
nothing paid by patterns that stay short". Medium-small: about 6 files, one real format change (the 12-bit tick
fields), and one decision for the user (the event cap, below).

## 1. Where the step count lives

| What | Where | 64 assumed? |
|---|---|---|
| `SQ_NSTEP 64u`, the pattern length limit | `app/seq/seq.h:14` | the limit itself |
| `sq_pat_t.steps` (uint8) | `seq.h:46` | no (fits 255) |
| default length 64 | `seq.c:539` | default, keep |
| clamps | `seq.c:823, 965`, `song.c:255, 379` | by `SQ_NSTEP` |
| LEN knob `clamp(.., 4, SQ_NSTEP)` | `ui/play.c:556` | by `SQ_NSTEP` |
| playing step `k->cur` (uint8) | `seq.c:63, 408, 425` | fits to 255 |
| UI step cursor `sq_ui.cur` (uint8) | `ui/seqpg.c:24` | fits to 255 |
| section head `steps[NT]`, `n[NT]` (uint8) | `song/song.c:44-47` | fits |
| `P_SLEN` "LEN" param, max `NSTEP` | `yh/params.c:130` | Yehnah's, unused (NSTEP is 1) |
| Yehnah's `step_t` / `track_t` | `yh/core.h:569, 764` | not used by this sequencer |

Also scaled by the length with nothing hard-coded: swing (`seq.c:53`, parity of the step), `sq_len`, REC ONCE pass
(`seq.c:503`), PULSE (`sq_step_used`, 235), `sq_pat` modular arithmetic everywhere is `% steps`.

## 2. Memory cost

Measured with `./build.sh` (baseline and with `SQ_NSTEP = 128`: **identical image and SRAM**, because nothing is sized
by the step count).

| Item | Today | At 128 steps, same 128-event cap | If events 128 to 192 |
|---|---|---|---|
| `sq_ev_t` | 8 B | 8 B | 8 B |
| `sq_pat_t` (4 + 128 x 8 + 32 x 6) | 1220 B | **1220 B** | 1732 B |
| `sq_pat[4]` (.pool) | 4880 B | 4880 B | 6928 B |
| `seq_scratch` (UNDO and the song stage, same size) | 4880 B | 4880 B | 6928 B |
| Saved: 6 B an event, 7 B a spiced one | up to 768 + 224 B a track | same | up to 1152 B + 224 |
| Section record, `SEC_MAX` 3584 B (`song.c:65`) | 4 x 128 x 6 = 3072 + head | same | 4608 + head: **over**; needs a new layout |
| Free SRAM (build line) | 14,196 B (8192 kept spare) | same | about -4 KB: eats into the spare |
| Resource region | 156,954 B used | unchanged | unchanged |

So 128 steps cost **0 B of RAM and 0 B of flash** while the event cap stays 128. The real constraint is the event
cap: a 128-step drum or melodic pattern holds twice the events a 64-step one does. The generator already thins a bar
set at the cap (`idea.c:333`). 128 events over 128 steps is one event a step on average (fine for bass, lead, chords;
tight for a busy drum track, DRUM keys spend one event a hit).

Raising `SQ_NEV` costs +8 B x 4 tracks x 2 (pattern + UNDO) = +64 B per extra event across the board, and breaks the
`SEC_MAX` static assert (`song.c:67`) past 128: a section would need two store objects per track or a compact event.

## 3. Bit and byte assumptions found

1. **12-bit `at` and `len` in the packed event** (`seq.c:933` pack, `971-972` unpack): max 4095 ticks = **85.3
   steps**. 128 steps = 6144 ticks. Pack is exactly 48 bits today (at 12, len 12, val 16, kind 1, vel 7), but `val`
   needs only **12 bits** (chord id < 4096, `SQ_ID`; drum key hit uses bits 0..4 and 10..11 plus `SYN_KEY_FLAG` 512,
   synth.h:28), so `at` 13 + `len` 13 + `val` 12 + kind 1 + vel 7 = 46 bits fits **in the same 6 bytes** (and up to
   8191 ticks = 170 steps). **This is the one real format change.** `seq_pack`'s `len > 0xFFF` clamp (`seq.c:933`)
   becomes a 13-bit clamp. Section magic bump (`SEC7` to `SEC8`, song.c:28) for cleanliness (rule 7: no compatibility
   needed).
2. `sq_ev_t.at, len` are uint16: fine (6144 < 65535).
3. **`SQ_NEV` 128** (`seq.h:15`): event count cap; spiced-event record stores the event index in 1 byte
   (`seq.c:941`), `n[NT]` is uint8 (song.c:44): both fit up to 255.
4. `SQ_NSP` 32 and `SQ_SPI` 6 bits (`seq.h:30`, 63 slots max): not step-related; one spiced slot per event with spice,
   unchanged.
5. **JUMP component 0..63** (`seqpg.c:537` `SPC_MAX` entry 63; `seq.c:278` `a % p->steps`): a JUMP in a 128-step
   pattern could only reach steps 0..63. The arg is a uint8 (`carg`), so 0..127 fits; raise the max to
   `steps - 1`, and the help text in `seq.h:50` ("JUMP to step 0..63").
6. **HOLD component max 64** (`seqpg.c:537` last entry, 0 = to the pattern's end): raise to 128.
7. `sq_ui.cur` uint8, `k->cur` uint8: fit 128 (no change; the cast chain `(uint8_t)` is fine to 255).
8. ECHO, PULSE, WALK, CLIMB, ARP rates: step-relative, not index-limited.
9. **Song rows' bars 1..64** (`song.c:13, 37`, uint8): a bar is 16 steps; a 128-step pattern is 8 bars. Fine.
   `rec_bars` (`song.c:292`) rounds the longest pattern up to 16-step bars: automatically 8.
10. `app.c:1225`: `seq_playhead(12 * 16 * SQ_TPS)` is the chop-pattern cycle (12 bars); a 128-step track is not a
    divisor, so any chop visual tied to it is not step-exact. Cosmetic, check when building.
11. Host script `steps N` reads `seq_steps` (play.c:2144); `tests/basic.txt` expects 16 after a LEN sweep.
12. **No MIDI export / SMF writer exists** (grepped for export, smf, .mid: nothing sequencer-related).
13. No swing / groove table indexed by step (swing is "odd step late", `seq.c:53`): scales.
14. Yehnah-side step masks (`>> 6`, `& 63`, `step_t.hit`) are not in the active sequencer. The drum key-hit value is
    **per event**, not per step (HANDOFF's 8-lane one-byte `hit`/`acc` masks belong to Yehnah's `step_t`), so 128
    steps do not touch the drum lane code.

## 4. Experiment

`SQ_NSTEP` changed to 128u in `app/seq/seq.h`, then `./build.sh` and `./build.sh --host` + `tests/basic.txt`,
then `git checkout`-ed (tree clean afterwards; the host binary rebuilt at baseline).

- Device build: **compiles, all checks pass, image and SRAM byte-identical** (534,876 B, 460,940 of 475,136 B).
  No static assert fires, nothing is sized by it.
- Host run: with 128, five expectations fail that do not fail at baseline: `steps0 == 16, got 80` (the test's LEN
  knob sweep now goes further), `chord == 1, got 6`, `schain == 1, got 0`, `scur == 2, got 0`, `srow0 > 199, got 2`.
  The song ones are what the 12-bit packing predicts (events past tick 4095 truncated, the section fails to round-trip
  and the chain breaks). Baseline already had 5 unrelated failures (`kl1`, `busy3` x3, `edrows`): not ours.
- Meaning: raising only the constant "works" silently and then **loses events in saved sections** past step 85. The
  packing fix (item 1 above) is mandatory.

## 5. UI

Mostly there already:

- SEQ pages show **16 steps a page** from the cursor's block (`view.c:1460`: `b0 = c / 16 * 16`), the cursor step
  scrolls and pages itself (`seqpg.c:745, 898` wrap on `sp_steps`). 128 steps = 8 pages of 16, no new page type.
- The step readout is "5/64" text (`seqpg.c:137`): becomes "5/128" (3 digits; check the width of that field).
- The per-track overview (`view.c:1404`): 220 px wide, bars drawn every 16 steps. 128 steps = 1.7 px a step: still
  readable as bars and a playhead; maybe tick every 32 steps instead of 16 past 64.
- LEN knob steps by 4 from 4 to `SQ_NSTEP` (`play.c:556`): 32 detents to 128. Hold-to-accelerate or a
  step of 8 past 64 is a small nicety, not required.
- The drum piano roll and hit entry (`view.c` `vw_pg_roll`, `seqpg.c`) work by event position and the same 16-step
  window, so they follow with no change.
- **Controls**: no new controls needed. The step cursor already is an encoder (`seqpg.c:745`), steps ride the 16 per
  page; a "page" jump (encoder + button, or fast turn) would be a convenience.
- Playhead: `seq_step(tr)` is an int32 step; the roll draws it only when its page is in view. A follow-the-playhead
  mode would be the one real UI addition, optional.

## 6. CPU and timing

Nothing per-step scales with the length at block rate. The work is per **tick**: `seq_render` handles each tick
boundary (`seq.c:455-500`), `sq_steps_on` once a step; the per-step event scan is linear in events
(`sq_step_used` `seq.c:235`, PULSE only), bounded by `SQ_NEV` (128), not by steps. Only `idea.c` generators are
O(length x something) and run on the main loop at a press, not in the audio interrupt (`idea.c:473 len`). Host run:
"render 0.2% of real time" with 128. No CPU-LEDGER / CPU-AUDIT file exists in this tree (docs/ has none); the
conclusion is by reading, a device bench is not needed for the length change alone.

## 7. Options

| | What changes | Memory | UI cost | Risk | Size |
|---|---|---|---|---|---|
| **(a) 128 everywhere** (default 128, all tracks) | `SQ_NSTEP`, packing, JUMP / HOLD maxes, default `seq.c:539` | 0 B | none; but every new pattern starts as 8 pages | event cap hits earlier; section record at its limit | small-medium: seq.h, seq.c, song.c, seqpg.c, play.c |
| **(b) 128 for some tracks only** | per-track limit table | 0 B | LEN knob limits differ per track: confusing | more states to test | medium; same files plus a role map |
| **(c) two chained 64-step patterns** | a pattern link and a joined playhead, or two pattern slots per track played end to end | +4880 B pool (+4880 UNDO) per extra bank, over the free SRAM | one more concept (A / B) | doubles the editing and song logic; no format break | **large**: seq.c, seqpg, view.c, song.c, UNDO |
| **(d) per-track length up to 128, default 64** (recommended) | same as (a) except default stays 64 | 0 B | the LEN knob just goes further | the packing fix only | **small-medium**: below |

(d) is (a) with the default left alone. The user can lengthen a track by turning LEN; nothing existing changes.

Files for (d): `app/seq/seq.h` (limit 128, comments), `app/seq/seq.c` (pack / unpack 13-bit fields, `len` clamp),
`app/song/song.c` (magic to `SEC8`, nothing else: `steps` clamps follow `SQ_NSTEP`), `app/ui/seqpg.c` (JUMP max,
HOLD max, "5/128" field), `app/ui/play.c` (LEN knob, maybe step 8 past 64), `app/ui/view.c` (overview ticks),
`app/tests/basic.txt` (the LEN expectation).

## 8. Build order

1. Packing: 13/13/12/1/7 bits in `seq_pack` / `sq_unpack`, `SEC8` magic, a host round-trip test (events at tick 6000).
2. Raise `SQ_NSTEP` to 128; JUMP and HOLD maxes to the length; update `basic.txt`.
3. UI: "5/128" readout, overview bar ticks, LEN knob acceleration past 64.
4. `idea.c`: generators for a 128 length (a progression repeats, drum bars repeat; check the cap thinning at
   `idea.c:333`).
5. Song: a section of 8 bars (`rec_bars`), chain test, undo test with two 128-step tracks.
6. Optional: event cap above 128 (new section layout), follow-the-playhead.
7. Device: boot with a saved 128-step section; the SRAM line must be unchanged.

## 9. Risks

- Silent truncation if the constant is raised without the packing fix (shown in section 4).
- The event cap: 128 steps of busy drums can fill 128 events; the generator thins, a live player gets a full pattern
  silently (what happens today at the cap: `seq_ev_add` returns -1).
- `SEC_MAX` (3584 B) and the 0xF00 loader rule (`song.c:63-65`) block any bigger event cap without a new layout.
- Live recording over 128 steps takes twice as long a loop; ONCE and LOOP follow the length, nothing new.
- `tests/basic.txt` is already failing 5 expectations at baseline; compare before / after, not against zero.

## 10. Open questions for the user

1. Is a **longer pattern per track** (option d) what you want, or do you want **two linked 64-step parts** (option c)
   to switch between, like A / B variations?
2. Does the **128-event cap** matter (a busy 128-step drum track)? If so, a bigger cap costs +64 B per event of SRAM
   and a new section layout (medium work), which should be its own step.
3. Default length: keep **64** (recommended), or **128** for new patterns?
4. Should the roll **follow the playhead** across pages while playing?

## Decision (the user, 2026-12-03)

Question 1: **a longer pattern per track (option d)**, not two linked 64-step parts. Questions 2 to 4 are still open
(event cap, default length, follow-the-playhead); build order in section 8 stands, step 6 stays optional.
