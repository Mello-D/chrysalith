# ALLOY: a multi-wave oscillator (proposal, 2026-12-12)

Status: **built 2026-12-12** after the user's yes ("build it so long as I still get the individual options"; RANDOM uses it too). The separate SAW, TRI and PULSE modules are all still there.
What was built differs from the sketch below in these ways: the module is `MULTI` (id 20); S3 is left free; PULSE now runs through the same loop (its own branch in `al_src_basic` was removed to pay for the flash: PULSE is bit-identical at a fixed width and within -42 dB under the signal when the width sweeps);
the width slews as PULSE's does; the level is made to a saw's power by the sum's own power (so every WAVES value is as loud as a saw); RANDOM draws it (26 % of seeds at 2 voices); `alloy_vcost` has it at 180 (45 a voice).
Measured on the built module (host ticks, one note): saw + tri + pulse in three slots 115.8, in one MULTI 78.8; with a ladder 169.2 and 134.9; saw + pulse 95.2 and 76.3. Image 581,544 B: **20 B free** in the app slot (568 before).
Below is the proposal as written.

## Why

The question behind it: can ALLOY absorb the old subtractive engines (retire an engine only if it is heavier on CPU than ALLOY and ALLOY makes the same sound)?
Measured on the host bench (tools/compare, tools/bench; host ticks a sample, one note, 2026-12-12):

- PROPHET's voice costs about 165 ticks; its hand translation into ALLOY (tools/compare/prophet_to_alloy.py) costs about the same (median ALLOY / old 0.99 over a 35-preset sample). JUNO's costs 1.3 times more in ALLOY.
- An ALLOY voice is a base of 32 (19 of it the shared voice framework), plus 22 to 57 for every simple source (SAW, TRI, SINE 22; SQUARE 35; PULSE 47; SYNC 57), plus 55 for a LADDER.
- A PROPHET or JUNO oscillator is a mix of up to three waves (saw, triangle, pulse). In ALLOY each wave is its own source, so a translated patch runs three to five sources and pays the per-source frame (clear the buffer, generate at 88.2 kHz, decimate, add) each time.
- Nothing else is large: the half-band decimation is about 2.5 a source, the per-block set-up of a source about 0, the amplitude stage about 3, generating at the note rate about 5 (and it changes the sound).

## What

One new source module, **MWAVE** (a working name): one oscillator that makes a chosen mix of SAW, TRI and PULSE in one pass, with one decimation.

| Setting | Meaning |
| --- | --- |
| AMOUNT | the level, as every source |
| S1 WIDTH | the pulse width, as PULSE (0.02 .. 0.98), moved by the matrix's SHAPE as PULSE is |
| S2 WAVES | SAW, TRI, SAW+TRI, PULSE, SAW+PULSE, TRI+PULSE, ALL (the Prophet's seven; the mean of the waves, so the level does not change with the number) |
| S3 | free (a candidate: SUB, a square an octave down, which JUNO and PROPHET both have) |
| S4 OCT | -2 .. +1, as the other sources |
| TUNE | SEMI, FINE, RESET as the other sources (WAVE is not used) |

- It joins as any source does: ADD, MULT (ring) or FM into the next, on bus A or B.
- A saw, a triangle and a pulse here are the same waves ALLOY already makes (the same band-limited saw, the same pulse as a saw less a saw a width on). The mix has the same sound as the three separate sources at the same amounts; that has to be checked by rendering (below).
- It is added at the end of the module list (id 20, `ALM_N` becomes 21), so no saved patch, preset or random seed changes. Whether RANDOM may pick it is a separate choice (picking it changes what existing seeds make: leave it out, or add it behind a new seed range).

## Measured gain (scratch builds, host ticks a sample, one note)

The scratch hack used the PULSE module's WAVE setting as the wave mix. The numbers are what the proposed module would save:

| Patch | separate sources | MWAVE, the shared loop | MWAVE, its own loop |
| --- | --- | --- | --- |
| SAW + PULSE | 102.5 | 81.7 | 66.8 |
| SAW + TRI + PULSE | 127.2 | 89.5 | 71.4 |
| the same three, + LADDER | 183.4 | 143.7 | 125.5 |

So 30 to 44 % less for the oscillator, 22 to 32 % less for the whole voice once a ladder is in. The own-loop figure is the target; it used a fixed pulse width, so the real module has to add a width ramp (the width and the level correction move over the block, as PULSE does), which costs part of the gain back. Expect between the two columns.

What it does to the retirement question (estimates, not measured on a built module): a PROPHET patch with two oscillators of two or three waves would run about 20 to 30 % cheaper than the translation measured now, so about 0.75 to 0.8 of the original's cost a voice. That is cheaper, not decisively; ALLOY still holds only one to three voices on these patches because of its cost allowance (ALLOY_ALLOW 24), which is a policy, not a cost.

## Where the change goes

- `app/yh/core.h`: `ALM_MWAVE` before `ALM_N`.
- `app/yh/eng_alloy.c`: the module's own loop in `al_src_basic` (or a new `al_src_mwave`); `AL_RMS2` (its level for the normalisation: the mean's rms, from the three waves' and the width), `N_ALLOY_MOD`, `AL_AMT`, `AL_F` and the settings routing (`al_fdesc`), the new-slot defaults (`GT`), the WAVES enum names.
- `app/yh/voice.c`: `alloy_vcost`'s `TK` table (the measured cost of the module, about 40 plus the width ramp).
- `docs/MANUAL.md` (ALLOY section), `app/tests/alloy.txt` (a test that the three-wave mix equals the three sources), the assistant words if ALLOY gets them.
- Tools: `tools/compare/prophet_to_alloy.py` and `juno_to_alloy.py` would emit one MWAVE slot a PROPHET or JUNO oscillator instead of up to three.

## Cost to the unit

- **CPU:** the gain above; a patch that does not use it costs the same as now (a source is only rendered when a slot holds it).
- **Flash:** an estimate of 0.6 to 1 KB (the loop, the name and settings tables, the cost entry). The image has **568 B free** (app slot 581,564, image 580,996), so this does not fit without room made first. It has to be measured with a device build, and room found (an engine retired, or a code trim) before it can land.
- **RAM:** none beyond a slot's own state (the phase it already has).
- **Saved data:** none changes (the module is appended).

## Risks

- The sound of the mix has to match the separate sources: check by rendering both and scoring with `fit_alloy.dist` (the aim is under 1 dB, the level matched), and by listening (the user's).
- Width modulation (the matrix's SHAPE, the LFO) has to work in the new loop as it does in PULSE, or presets that sweep the width change.
- The own-loop gain is a host figure. The device's float costs differ by code (CPU-LEDGER); it has to be benched on the unit.
- It does not by itself retire anything: JUNO and PROPHET also need ALLOY's voice allowance and a chorus (JUNO) to match their polyphony and sound.

## Options

1. **Build it as above** (own loop, a width ramp). Recommended if ALLOY is to stand in for the subtractive engines; it is also a sound-source gap in itself (the standard subtractive oscillator, with a pulse-width mix).
2. **Park it.** ALLOY stays as it is; the old engines stay; the gap list records it.
3. **Cheaper variants first:** the generic-loop version (the "shared loop" column) is smaller code, about 20 to 30 % gain, so less flash.

## Decisions for the user

1. Build it, park it, or the smaller variant?
2. S3: leave free, or SUB (a square an octave down)?
3. May RANDOM pick it (changes what existing seeds make)?
4. Where the flash comes from (nothing is free: 568 B).

## Method (to repeat)

Scratch copies of the app under `build/bench/` with one change in `eng_alloy.c`, built as `tools/bench/bench.py` builds, measured with a patch of one to four slots, one note, three runs, the least. The scripts were in the session's scratchpad (`exp1.py` variants `nodec`, `hold`, `silent`, `prelude`, `noamp`, `fast`, `multi`, `multifast`; `modcost.py`, `multicost.py`).
