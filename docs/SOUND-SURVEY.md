# Sound-quality survey (2026-12-08)

Report only: nothing in any engine has changed. Listening is the user's; every claim about a competitor is from public
pages (links below), nothing decompiled or copied. Numbers marked **ours** are from `tools/measure/measure.py`.

## 1. What the three firmwares say about themselves

| | Shrub (Xfer, closed) | InfeKt-FM1 (j0kerpack) | h1 (Jake Handy, MIT) |
| --- | --- | --- | --- |
| Basis | Serum 1 plus Serum 2 parts; 2 wavetable oscs, sub, noise; 72 tables; 76 filter types; 7-slot FX rack | Virus B/C-like VA: 3 oscs (sine-saw-pulse morph, sync, FM), sub, ring mod; 2 multimode filters, 4 routings | A cue/instrument firmware, not a general synth: 8 voices, recordings (mu-law/ADPCM), echo, reverb, limiter |
| Voices | 8 notes, up to 8 unison each, pool of 16; CPU governor steals a voice smoothly | 16 voices (14 on LOW latency), two parts; "unison auto" gives chords fewer unison voices | 8 voices; second core renders half |
| Filter | one paraphonic filter shared by all notes | per voice, "analog modes", saturation curves; filter 1 matched to a Virus within ~0.5 dB (author's chart) | per voice velocity 12 dB LP only |
| Stated trade | author: "choosing polyphony vs quality"; distortion uses lighter oversampling; DRAFT mode reads oscillators more coarsely | author: cannot match the original's quality; improved unison chords; reverb size depends on Bluetooth state | 44.1 kHz float; Freeverb-style reverb, ping-pong echo, look-ahead limiter at 0.7 then soft clip |
| Documented | not: sample rate, interpolation, anti-aliasing | not: sample rate, anti-aliasing, algorithms | not read: oscillator/filter code, block size |
| Licence | closed | GPL-3.0 (+ platform exception); source in repo `firmware/` | MIT |

What the public pages let us conclude, and no more:
- **Nobody documents the thing that matters most, anti-aliasing.** Their good reputation can't be traced to a published technique.
  Shrub's wavetable/filter *quality* is a CPU budget decision (they trade it for polyphony and say so).
- **Both big ones spend CPU on fewer, richer voices**, and manage load actively (Shrub's governor, InfeKt's latency/voice setting, h1's cap).
  Ours has a load guard too (`synth_load`).
- **InfeKt's real claim is calibration**: measure the reference, fit the model to the measurement. That is a method we can copy
  without any of their code (and it suits our measurement harness).
- **h1 is not a sound-quality benchmark for synthesis.** What it offers is a small, readable, MIT effects chain (limiter before soft clip,
  tone knob, ping-pong echo). We already use its drawing code.
- Reviewers' "sounds very good" for Shrub is opinion; the one stated reason is wavetable content and the Serum filter set.

Next step if you want it: InfeKt's source is GPL-3.0 and in a public repo, so its filter/oscillator code *can* be read and, with the
GPL-3.0-only vs "GPL-3.0 with an additional permission" wording checked in LICENSING.md, even reused. I have not read it. Shrub I
can't read at all.

## 2. What ours does (read from source)

- 44.1 kHz, 256-frame blocks (`app.h`), two cores, 8 voices (12 with the second core when load allows), integer math in most engines.
- Mix: dry + plate reverb tail, `softclip` (tanh, `dsp.c`) once at the master with the master gain after it, 24-bit out,
  TAPE and DRIVE colours. **No dither, no limiter, no DC blocker found** (grep of app/yh, app/synth).
- Oscillators: PolyBLEP on ANALOG/PROPHET (`an_blep`, 32-bit phase), blep on FORMANT; DIGITAL limits its FM index to avoid Carson
  sidebands; FM6 has a documented aliasing fix. Wavetable engines (TERRAIN, VECTOR, WSEQ, VPS) - interpolation and mip-mapping not yet checked.
- Chorus, delay and the character effects read their delay lines **linearly interpolated and often at half rate** (layers.c: "linear between pairs") to save CPU.
- Reverb: Mutable Instruments (Rings) Griesinger plate, a good choice, picked by ear in a shootout.
- Smoothing: master gain ramped per chunk; ~6 ms parameter smoothing; engine switch cross-fades 11.6 ms.

## 3. Measurements so far (ours)

`python3 tools/measure/measure.py OUTDIR [ENG..]`: each engine's INIT preset, made clean (DETUNE, VINTG, SPICE, DRIFT off, plus the engine's own
spread, chorus, filter and resonance slots: `OVR` in the script), held notes C4, C6, C7, 32768-point Blackman-Harris FFT; the power that is not on
a harmonic of the played note (dB re the total) and the worst such peak re the fundamental. `f0peaks` 1 = the pitch is not spread. The
host WAV is 16-bit, so floors near -96 dBFS are the limit. (An earlier run with a Hann window showed a false -49 dB floor everywhere: window leakage, not the synth.)
- Silence: -240 dBFS, DC 0.
- Clean at C7 (worst peak below -55 dB): ANALOG, DRIFT, FM6, HYBRID, JUNO, PROPHET, TERRAIN, WSEQ, WHEEL (and C4/C6 for most).
- **Rising with pitch, likely real aliasing** (off-harmonic dB re total at C4 / C6 / C7): DIGITAL (-69 / -46 / -22; worst peak -7 dB at C7),
  PHASE (-69 / -48 / -30), VECTOR (-67 / -46 / -45), VPS (-69 / -60 / -44), FMINI (-49 / -32 / -24), FORMANT (-70 / -63 / -18), and
  PLAITS, ACID and STRINGS (about -39 to -38 at C7). These are the candidates for the band-limiting work (proposal 3).
- The five that were unresolved were INIT settings, not the harness: FMINI's INIT has the filter envelope modulate the pitch (PM>FREQ 2), FORMANT has BREATH noise on, WSEQ's RATE 40 sweeps the
  wave (sidebands +-9 Hz), WHEEL's REG 4 puts the 16' and 5 1/3' drawbars on (fundamental an octave down). The script turns each off (`OVR`).
- Inharmonic or aliasing by design (not scored): DRUM, NOISE, KALIMBA, MODAL, ANIMAL, OMNI, GUITAR, LOFI (a chip: its aliasing is the sound).
- **Filter** (`tools/measure/response.py`; ANALOG's own filter, a C2 saw against the filter open): the roll-off is -10 to -13 dB/octave (a 12 dB two-pole), the
  -3 dB point follows CUT (CUT 30 about 196 Hz, 70 about 520 Hz at RES 0, 90 about 1.3 kHz), RES 110 raises the peak 5 to 8 dB. After the note off, RES 127 does **not** self-oscillate
  (the ring is gone in 10 ms): a filter that never sings is one of the things the "good" synths are praised for, so that is a gap to listen to. The shared track filter (par 112 to 114) could not be
  measured on other engines: no steady source there (the script says so).
- **Envelope** (ANALOG, ATK / DEC / REL at 0, 32, 64, 96, 127): ATK 0 to 32 are both 20 ms (a floor); 10-90 % times 90 ms, 850 ms, 3.96 s at 64, 96, 127; the level half way through the attack
  is 0.45 to 0.53 (**linear, not the analog exponential**); the release is exponential-looking (about -28 dB half way to -60) but REL 127 has not reached -60 dB in 8 s; DEC 96 to 127 settle in 0.46 s and 3 s.
- **Effects** (ANALOG, one note, send at 100): the reverb tail reaches -60 dB in 3.9 s with a slightly decorrelated L/R (-0.24); the delay's repeats are irregular in this short test (a
  longer note and the delay's own TIME setting are needed to read the repeat time); the chorus at its top spreads the pitch about 80 cents.
- Not measured yet: the master stage (clip curve, headroom), per-engine filters other than ANALOG's, oscillators' wavetable interpolation.

## 4. Gaps and ranked proposals (nothing done; each changes sound, so your call)

Ranked by expected audible gain per cost; costs are estimates, none benched.

1. **Controlled measurement stage**: the clean patch is built (section 3); still to add: filter sweep / self-oscillation, envelope-curve and effect-tail tests, and the five unresolved engines.
2. **Master output: add a limiter / headroom plan and TPDF dither at the 24-bit stage** (small CPU, no RAM). Today a chord hits
   `softclip` directly. Expected gain: smoother loud passages; dither is inaudible at 24 bits, so low value there.
3. **Aliasing at high notes** in DIGITAL, PHASE and (to be measured) the wavetable engines: band-limit or index-limit by note. Medium CPU on
   the engine; the highest audible gain *if* the controlled test confirms it (bright leads above C6).
4. **Effects interpolation**: chorus / flanger / delays at half rate with linear reads give a duller, noisier modulation than
   cubic/allpass reads. Cost: small to medium CPU. Needs A/B listening before deciding.
5. **Filter character** (Shrub/InfeKt's draw): our per-engine filters are the yh/Clipper/FMini ones; the shared track filter and resonance
   self-oscillation have not been measured. A calibrated target (InfeKt's method) is possible for a few engines.
6. **Guitar and drums** (you want these kept): measure first. Guitar ideas from ENGINE-GAPS (hammer-on, extra models) plus string-body
   resonance and pick noise; drums: velocity layers and round robins in the SMPL set (flash is the limit, not CPU).
7. **Voice count versus quality governor** like Shrub's, a *user* "quality vs polyphony" switch; we already have the guard, a switch is cheap.

## 5. What I need from you

- Which of 1 to 7 to take, in order. I'd do 1, then 3 and 4 as measured A/Bs.
- Do you want me to read InfeKt's GPL source for its filter and unison design (I'd say what the licence allows first), or recordings of Shrub for measurement?
- RAM: any RAM-resident change needs a budget plan (4 B margin).

## Sources

[Shrub guide](https://shrub.audio/guide/), [Synth Anatomy](https://synthanatomy.com/2026/11/xfer-records-shrub-serum-for-m-vave-fm-1-before-gta-6.html),
[Synthtopia](https://www.synthtopia.com/content/2026/11/15/steve-dudas-shrub-brings-serum-wavetable-synthesizer-to-the-m-vave-fm-1/),
[InfeKt-FM1](https://j0kerpack.github.io/InfeKt-FM1), [its repo](https://github.com/j0kerpack/InfeKt-FM1),
[h1](https://github.com/jakehandy/h1), [h1 architecture](https://github.com/jakehandy/h1/blob/main/docs/ARCHITECTURE.md).
