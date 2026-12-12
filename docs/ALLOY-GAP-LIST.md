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
