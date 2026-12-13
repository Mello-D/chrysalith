# Proposal: our own supersaw engine (working name "SUPER"; the name is yours)

Status: PROPOSAL, nothing built. Written 2026-12-08 after the survey (`SOUND-SURVEY.md`) and the supersaw comparison. Every choice below is a
default for you to change; each stage ends with renders and waits for you.

## What it is, and why it is ours
A polyphonic seven-saw voice for French house, electro and synthwave leads, pads and basses, **written from scratch in its own file** (not a
change to HYBRID, ANALOG or any engine we took from another firmware). The code is mine to write from published maths (PolyBLEP, the
zero-delay-feedback filter form, Szabo's supersaw analysis, which gives numbers, not code); the *sound* is yours: every curve, range and name
is chosen by you by ear. It sits inside the gem system and the ducking, so the engine and the gems are one instrument.

Why not just add it to HYBRID: HYBRID's SUPER oscillator is as bright as a reference up to 13 kHz (measured), so the oscillator is not the gap. What
the sketch you preferred had and our presets don't: a **per-note high-pass on the saw stack**, a **wide stereo spread of the saws**, and no sub
sine dragging the low end. Those, and a measured-clean top end, are what the new engine is built around.

## First-version spec (defaults)
- **Oscillator:** 7 saws, 32-bit phases, PolyBLEP written fresh, free-running random start phases per note. Detune law: starts from Szabo's published
  offsets (about -0.11 to +0.107, centre 0), the depth and the curve of the knob are for you to tune by ear (stage 1).
- **Mix:** centre and side saws with a level curve (start from Szabo's, adjusted by ear).
- **Per-note high-pass** on the stack, tracking the note (the JP-8000 trait I added to the sketch), amount adjustable.
- **Filter:** our own, fresh: a 24 dB low-pass built from two TPT stages with tanh, resonance that self-oscillates (ANALOG's does not), cutoff
  smoothed per sample (no zipper); the form is chosen by A/B in stage 3.
- **Envelopes:** amplitude and filter with exponential curves (the measured gap in ANALOG: its attack is linear); retrigger rules decided with you.
- **Eight EDIT controls (proposal, you rename and reorder):** SPREAD (detune), BODY (centre vs sides + the high-pass), CUT, RES, FENV (filter envelope
  amount), DRIVE, WIDTH (stereo spread, see the open question), DRIFT (slow per-saw wander).
- **Voices:** at full SPREAD seven saws a voice is expensive. Plan: 4 voices at full spread, more as SPREAD closes (the load guard already steals
  voices smoothly). The real cap comes from the bench in stage 2.
- **Output level** matched by RMS to the other engines (the level-by-rms rule).

## Open question: stereo (needs your decision)
Every engine renders **mono per voice** (`render(..., int32_t *out, ...)` in `engine_t`); width comes from the part's stereo layers (chorus) after it.
The sketch's width came from panning each saw. Two ways:
- **A (small, contained):** the engine stays mono; width comes from a part-level stereo layer (a micro-detune / Haas spread I'd write for it). Cheaper, but
  not the same as spreading the saws.
- **B (a change to shared code):** a stereo render path in `voice.c` / `synth.c` for engines that ask for it (this one), so the saws really spread. More CPU and
  a change that touches code every engine uses, so it needs a test per engine.
My suggestion: A in stage 1 (to hear it), B only if A isn't close enough.

## Where the code goes (what "building an engine" touches)
New file `app/yh/eng_super.c` (as PROPHET and GUITAR, our own engines, sit there; its own engine, own header comment, own licence line in LICENSING.md: this project's, GPL-3.0-only), then the registration
every engine needs: one `#include` and one table entry in `app/yh/engines.c`, an `ENGI_` id in `core.h`, an instrument entry, its EDIT/SOUND rows, a
preset name table, a level trim, and a case in `voice.c` where engines are singled out. Plus `tools/measure` entries, a test script in `app/tests/`, and
README, MANUAL and the site updated in the same commit. Cost and RAM are unbenched until stage 2; the SRAM spare is 4 B, so the voice state goes in the
shared pool the way HYBRID's does.

## Stages (each ends with files for you, then I wait)
0. **This proposal.** You change anything above; I record your decisions in the decision log below.
1. **The oscillator alone.** Seven saws, the high-pass and the width option A, plain, no filter. Renders of the same chord and riff as the sketches, next to
   the sketch, so you choose the detune law and the spread by ear.
2. **Measurements.** Aliasing at C4, C6, C7 with the harness; CPU per voice benched in the host and, if you can, on the unit; the voice cap decided from it.
3. **Filter and envelopes.** Two or three filter forms and envelope curves as A/Bs (effect at 100 before and after, nothing else), levels matched by RMS.
4. **Controls and names.** The eight controls, their ranges, labels and defaults, the SOUND page rows, the HOME knobs: your call, one page at a time.
5. **Presets.** A first set built with you (you name the targets: lead, pad, bass, pluck, etc.); the sound assistant words checked against it.
6. **Gems and ducking.** How the gems act on this engine; the transport-clock ducker (a separate small change).
7. **Device check** on a real FM-1 before it is called finished, since the build hasn't been run on the unit since the ASSIST and GLO redesigns.

## What I will not do without you
Change any existing engine; claim a sound is good; move STABLE; push; or add a control, curve or name you haven't chosen. Anything that changes what the
engine does after stage 4 comes back to you first.

## Risks (honest)
- CPU: seven saws a voice is the cost driver; the voice cap may land at 3 or 4 at full spread.
- Stereo option B touches shared code.
- The sketch you liked was a Python render without a real filter or effects: the engine's *whole* sound will come from stages 1 to 4, not stage 1 alone.
- SRAM margin is 4 B; the engine's state must fit the shared pool or the RAM-code budget has to be replanned.

## Decision log
- 2026-12-08 stage 1 built (not yet judged by you): the engine in `app/yh/eng_super.c`, registered as ENGI_SUPER 31 / IN_SUPER 26, 6 presets (INIT, SUPER PAD,
  SUPER PAD WIDE, SUPER LEAD, SUPER LEAD WIDE, SUPER BASS), three controls (SPREAD, SIDES, HPF), mono, width from the part's chorus (option A).
  Detune law and mix curve are the sketch's, unchanged, until you choose by ear.
- Measured (stage 2's first number, early): one saw at C4 / C6 / C7 / C8: -45 / -40 / -36 / -35 dB off-harmonic with the two-sample PolyBLEP (a first-order one
  gave -37 at C4). ANALOG's -62 at C4 is not comparable: its filter takes the top off. Oversampling or a wider correction is a stage-2 decision.

- 2026-12-08, stage 2 (top end): the oscillator runs at 2x (88.2 kHz) and a 31-tap half-band (Kaiser beta 7) decimates it, replaying 30 samples of history from the phase each 64-sample chunk (no per-voice RAM; free SRAM unchanged at 8196 B). Measured off-harmonic power, one saw, C3/C4/C5/C6/C7: 1x -48.3/-45.4/-42.6/-40.0/-36.0 dB; 2x -45.4/-42.6/-40.1/-38.1/-33.8 dB (2 to 3 dB more aliasing, the top end restored: the prototype showed -0.6 dB at 6-13 kHz against -2.4, and -2 dB above 13 kHz against -7.4). Host CPU for six notes: about 2.7x the 1x oscillator. vcost (6) is still an unbenched estimate and likely too low; it needs the unit.

- 2026-12-08, stage 3 (prototype, for A/B): measured first. SUPER goes through the part's shared FILTER (12 dB SVF, no peak above +7 dB at RES 110, no singing); the part envelope's attack is linear (half-time level 0.51) and the release exponential (-27 to -32 dB half way); A-CURVE (par 148) already bends the attack (0.44 at -40, 0.60 at +40).
  Built in the engine, per voice, for the ear: FILTER (par 143: 0 none, 1 a 12 dB TPT state-variable low-pass, 2 the same after a soft clip, DRIVE par 144), CUT 141, RES 142; the cutoff follows the filter envelope (ENV > FILTER, par 5) and the key at half. The damping rises with the band-pass level (k + 2 s^2 / 24000^2), so RES past about 110 sings and settles. Measured at C2: -3 dB 196-916 Hz, 11.5 dB/oct, a +40 dB peak at RES 110 CUT 90 (the singing). A 24 dB form needs two more states per voice and the voice has none free (s[0..7] all used); the part's own SLOPE 24 dB is there after the voices.

- 2026-12-08, stage 3 judged by the user (riff and pad): preferred segment 1, no filter of its own, on both; the three attack curves (0, +40, +63) sounded alike. So far the per-voice filter is not wanted: it stays in the code, off by default (FILTER 0, no cost), and stage 4 decides whether it keeps its three slots or is removed. The attack curve needs no engine work (the part's A-CURVE exists and its effect is small, 0.44 to 0.60 at half time).

- 2026-12-09, stage 4: EDIT 1 SPREAD SIDES HPF DRIFT, EDIT 2 CUT RES FILTER DRIVE (kept: the engine's own filter, off by default). DRIFT: each saw's pitch wanders slowly (value noise, a point every 1.5 s; voice.c's drift clock also ticks for SUPER). Judged by the user: at +-7 cents too subtle in a chord; at +-21 cents on one note at SPREAD 0 it goes chorus, then seasick. Deliberate detuning is SPREAD's job, so DRIFT stays in tune: top of the control about +-10 cents (the setting the user heard at 64 of the +-21 range). The packed extra settings (docs/PLAN-SUPER-SETTINGS.md) are approved and not built: no control needs one yet.
- 2026-12-09: the half-band is 15 taps now (Kaiser beta 7, offsets 1, 3, 5, 7: 0.2978, -0.0569, 0.0094, -0.00027), in SUPER and in ALLOY's saws: about 22 % less host time for a voice; a bare saw gains 2 to 3 dB of aliasing (-41 .. -32 dB at C4 .. C7) and the top is 0.8 dB down at 15 kHz, 2.2 dB at 18 kHz (the user listened to the renders, tools/renders/taps). The unit's reading before: 7 saws, the first chord of the default set: ALLOY 62 % CPU, SUPER 59 %.
- 2026-12-09: the six side saws run at the note rate (a cubic-B-spline BLEP at 44.1 kHz, no decimation), the centre saw keeps the doubled rate and the half-band: host 405 to 264 ticks a sample (-35 %), level within 0.4 dB, spectrum 0.9 to 1.4 dB different, the top above 8 kHz about 2 dB softer (the user listened to the renders, tools/renders/super_lo1x). The unit before: 62 % CPU, 90 % peak, voices cut rising as more was played (the first chord of the default set, the same 15-tap build).

- 2026-12-13: **SUPER retired** (the user, after listening to the A/B renders: 3.9 dB median, 20 presets). Engine 31 is reserved (core.h eng_gone: plays as ANALOG's first); ALLOY's SAWS (7 saws) and HIPASS are the same oscillator and filter, and the 20 presets (all but INIT) are ALLOY presets now, named as before, level-matched to the old engine (tools/alloy_presets.py). eng_super.c and super_data.h are gone.
