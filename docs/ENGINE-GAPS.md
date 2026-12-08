# Remaining engine gaps (review of 2026-12-02; JUNO, ANALOG and PROPHET were reviewed before)

Report only, nothing built. Costs are ESTIMATES from the source and the cost model (voice.c vcost: quarter ANALOG voices, host ns a voice:
ANALOG 4, JUNO/DRIFT 8, FM6/PLAITS 7, HYBRID/VOICE/PROPHET 6, the rest 4; budget 40, 56 with headroom). None benched on the device.
Reading the costs: **CPU** = extra per voice on top of the engine's (small < 5 %, medium 5-20 %, large > 20 %); **RAM** = SRAM (free ~17 KB);
**flash** = image; **ID** = needs an FX id (NFMX full at 48, so no: it must fit the 8 EDIT slots, the patch blob, or replace something).
Every engine also gets voice.c's generic ADSR, LFO, glide, unison, pitch envelope, matrix and the track filter, so gaps below are what the instrument has beyond those.

## DIGITAL (4-op FM; a DX21 / TX81Z / Reface DX)
Has: 8 algorithms, op 4 feedback, ratios R2..R4, one INDEX with a modulator envelope.
Missing: per-operator envelopes and levels (the real ones have 4 ADSRs), operator waveforms (TX81Z/OPL have 8), fixed-frequency operators, detune, velocity per operator.
- Per-op level + envelope (a small "patch" like FM6's): CPU small (+3 envelopes a block), RAM ~16 B a voice x 8, flash 1 KB; ID: no (blob). **Recommend: no.** FM6 already is the full DX; DIGITAL's job is the simple one.
- 4-8 operator waveforms: CPU small (tables), flash 2-4 KB, one EDIT slot (R4's or FB's). **Recommend: yes if you want OPL/TX81Z sounds**; cheap.

## FM6 (6-op, Dexed core)
Has everything a DX7 voice has (155-byte patch, 32 algorithms, rate/level scaling, LFO, pitch EG), 8 factory + 32 bank voices.
Missing: DX7 "reface"/TX802 features (performance memory, per-note micro tuning), 8-voice polyphony (it is 6), SysEx bank import on device.
- Everything real is there. **Recommend: none.** (Bank import is a UI task, not an engine gap.)

## PHASE (Casio CZ phase distortion)
Has: waves + WAVE2 alternation, DCW with an envelope, DTN second line mixed or ring-modulated, SUB.
Missing: the CZ's 8 waveforms made of two (saw, square, pulse, double sine, saw-pulse, resonance I/II/III), real 8-stage DCW/DCA/DCO envelopes, line mod (ring/noise), the resonant waves (CZ's signature "res" sweep).
- Resonance waves (windowed saw/tri/trap x sweep): CPU small, flash ~1 KB, replaces 3 entries of WAVE; ID: no. **Recommend: yes**, they are the CZ's best-known sounds.
- Multi-stage envelopes: CPU small, RAM 24 B/voice, but UI cost large (needs a page). **Recommend: no.**

## LOFI (chip voice: 4-bit, wave RAM, step envelope, sweep)
Has: pulse/tri/saw/noise, WRAM (16 waves), step envelope, SWEEP, VIB, ARP, crush.
Missing: NES-style duty-cycle pulse sweep; Game Boy's noise short mode (7-bit LFSR); SID's ring/sync between voices and its filter; the PCE/C64 wave shapes.
- Short-mode LFSR for the noise (metallic NES hats): CPU none, flash 0.1 KB, one bit in an existing slot. **Recommend: yes, trivial.**
- SID-style sync/ring between two oscillators: CPU medium (second osc), RAM 8 B/voice, ID: no (VIB or TONE slot). **Recommend: later**, only if you want C64.

## DRAWBAR (WHEEL, tonewheel organ)
Has: 9 drawbars, 16 registrations, percussion, click, drive, rotary (cheap), single-trigger perc.
Missing: vibrato/chorus scanner (V1..C3, the Hammond's own), key-click variants, leakage (crosstalk between wheels), Leslie horn/rotor reflections.
- Scanner vibrato/chorus: CPU medium (a delay-ish modulation per partial; cheap approx as a pitch LFO shared by the 9 partials: small), RAM 0.2 KB, ID: no (reuse the part's LFO). **Recommend: yes, the pitch-LFO form** (it is the thing everyone expects from an organ).
- Leakage: CPU small, a few bytes. **Recommend: no.**

## STRINGS (string machine)
Has: 16'/8'/4', 3-tap BBD ensemble, SHP, 12 dB LP.
Missing: solina's two registers (cello/viola/violin/brass/horn) as separate filters, a chorus-only mode, the sustain release's slow envelope on the machine itself (ARP's ADSR), real BBD pitch noise.
- Per-register filtering ("brass" and "cello" voices with their own formant-ish filter): CPU medium (2 biquads), RAM 32 B/voice; ID: no. **Recommend: no**; presets cover it.
- Nothing structural missing. **Recommend: leave.**

## OMNI (Omnichord OM-84)
Has: harp strings, chord voice, bass, AUTO, shimmer, damping.
Missing: the rhythm machine (not an engine thing), sustain pedal, the OM-84's chord section sustain "bell" voice.
- **Recommend: none.**

## KALIMBA / MODAL (struck tines and bars)
Has: modal resonators, materials (6 for MODAL), hardness, damper, bark, tremolo, glide, worn.
Missing: MODAL: tuned drums/steel pan/tubular bell models (more materials; it has RHODES VIBES MARIMBA XYLO GLOCK CELESTA PIANO), pickup nonlinearity (BARK does it); KALIMBA: nothing.
- More MODAL materials (tubular bells, steel pan, tuned pipes, a harp-like): CPU none while mode count stays (8 per voice), flash ~0.3 KB a material; ID: no (MODEL enum). **Recommend: yes, the cheapest sounds-per-byte on the list.**

## GUITAR (Karplus-Strong, 4 models)
Has: NYLON/STEEL/ELEC/BASS, pick, stiffness, body, mute, damp, pickup comb, strum on HARP.
Missing: slides/bends/hammer-ons (legato notes retrigger a new pluck instead), harmonics, palm-mute variants (MUTE), amp/cab (the track's AMP FX does it), a harp/koto/banjo model, sitar buzz bridge.
- Legato hammer-on/pull-off (a legato note re-excites a string without a new pluck): CPU small, RAM 0, ID: no. **Recommend: yes**, the thing guitar-like instruments need most.
- Extra models (BANJO, HARP, SITAR with a bridge nonlinearity): CPU small (+a tanh), flash 0.2 KB each, RAM 0 (same pool). **Recommend: BANJO and SITAR, yes.**

## ACID (TB-303)
Has: saw/square, ladder, accent sweep, slide, env decay, drive.
Missing: the 303's slide time, accent at the pattern level, "tied notes" handled by the sequencer. Nothing engine-side.
- **Recommend: none.**

## DRIFT (additive, wandering partials)
Has: 5 partial sets, wander, detune, bloom, breath, flicker.
Missing: custom partial tables (user-set harmonics), spectral tilt per time. These are the design; it is a unique engine.
- **Recommend: none.**

## PLAITS (Mutable's Plaits: only 4 of its models)
Has: WAVSH, ADDTV, GRFMT, PRTCL.
Missing: the other 8+ models: VA (virtual analog pair), FM, harmonic oscillator pair, chord, speech, string (Karplus), modal, bass drum, snare, hi-hat (the drum models are ported elsewhere by Hortator).
- Plaits FM (2-op, feedback): CPU small, flash 1-2 KB, RAM 0. **Recommend: yes** (FM is cheap and DIGITAL/FM6 already cover the style but Plaits' version is the one everyone knows).
- Plaits VA (detuned pair + sync): CPU small; flash 1 KB. **Recommend: no**, ANALOG covers it.
- Plaits modal / string models: CPU medium-large (the resonator/string loops), RAM 1-4 KB each, flash 2 KB. **Recommend: no**; GUITAR and MODAL already do these.
- Speech (LPC): large; RAM 2-4 KB, flash 8-20 KB (tables). **Recommend: no**; VOICE does vowels.

## VPS (vector phase shaping)
Has: D and V, VENV, OSC2, SUB, SVF.
- **Recommend: none**; research-style engine, complete as a two-parameter space.

## WSEQ (wave sequencing, Wavestation)
Has: 16 sequences, rate, xfade, loop modes, start, pitch.
Missing: user sequences (the 16 are fixed), per-step filter, the Wavestation's own waves (the ROM samples: out of reach), multiple "patch" layers.
- User-editable sequences: CPU none, RAM 16 x 16 x 3 B = 768 B, UI cost large, saved in project. **Recommend: maybe**: the idea of the engine is the pattern; the user's editing is the point of the real one.
- **Recommend: none otherwise.**

## TERRAIN (wave terrain), VECTOR (vector synthesis)
TERRAIN has 8 fixed surfaces; VECTOR 16 waves and 5 paths.
Missing: VECTOR: the Prophet VS's mix-envelope editing (its 4-point envelope), its own wave ROM (not ours to copy); a user-set corner wave.
- VECTOR: a 4-point mix envelope (X/Y vs time) instead of the preset paths: CPU small, RAM 16 B/voice, ID: no (replaces MOVE's SWEEP). **Recommend: no**; the five paths do enough.
- **Recommend: none for TERRAIN.**

## VOICE (formant/glottal vocal)
Has: vowels, VOWEL2, TALK (morph), SHIFT, BUZZ, BREATH, Q, RAND.
Missing: consonants (plosives/fricatives), a choir (several detuned glottal sources per voice), a nasal formant.
- Choir (3 glottal sources at 6-12 cents spread): CPU large (3x glottis and resonators; 14.6 now -> ~30 vcost), RAM 0.1 KB. **Recommend: no as an engine; the unison and the chorus effect already make a choir.**
- Fricative (S/SH/F noise burst for the start of a note): CPU small, flash 0. **Recommend: yes, optional**: a note's first 30 ms as noise through a high-pass makes speech much more natural.

## NOISE
Has: ANLG, DUST, LFSR, META sources, colour, SVF, track, drift, crush.
- **Recommend: none**; complete.

## DRUM and DRUM-X
Has: General MIDI kit, X-MOD, ratchets, morph, tune, tone.
Has too: the closed hat chokes the open one (eng_drum.c drum_hit_choke).
Missing: other choke pairs (e.g. cymbal/ride), per-pad sample start. **Recommend: none.**

## HYBRID (Clipper voice, 3 osc, 2 filters, matrix) and MINI/FMINI (Minimoog)
HYBRID has its 16-slot matrix and patches; MINI has the Minimoog's 3 osc + ladder + contour; both are complete as ports.
Missing (MINI): the Minimoog's glide per patch (host does it), noise routing to the filter's CV (FMini has MOD), the output overload coloration (done: soft clip).
- **Recommend: none.**

## Shortlist (best value first)
1. MODAL: more materials (bells, steel pan, pipes) - flash 0.3 KB each, CPU nil.
2. LOFI: short-mode LFSR for noise - free.
3. GUITAR: legato hammer-on/pull-off, then BANJO/SITAR - small CPU, no RAM.
4. PHASE: the CZ's resonance waves - ~1 KB flash, small CPU.
5. WHEEL: scanner vibrato as one shared pitch LFO - small CPU.
6. PLAITS: FM model - 1-2 KB flash, small CPU.
7. DIGITAL: operator waveforms - 2-4 KB flash, small CPU.
8. VOICE: a short noise burst on the attack (consonants) - small CPU.

None needs an FX id if it lives in an existing EDIT slot or the engine's own enum; CPU additions are small against the ~60 % peak baseline (the first four add well under 1 % each at 4 voices).
Not checked: FM6's 6 voices vs the real 16 (the cost cap decides), all CPU/RAM/flash figures (estimates, none benched).

## Built (2026-12-02, the user: "just do all of them"), and what the code check corrected
Built: LOFI noise SHORT register (DUTY >= 96 with WAVE NOIS, shown REG LONG/SHORT); MODAL TUBULAR, STEELPAN, PIPES; GUITAR BANJO and SITAR
(SITAR's bridge: the loop's upward swing bent, `buzz`); DIGITAL operator WAVE (SINE HALF ABS QRT, EDIT 8, own SOUND row); PLAITS FM model
(HARM ratio, TIMB index, MORPH feedback, AUX sub); DRAWBAR ROTR V1..V3 (scanner vibrato as a shared pitch LFO, rotor off).
No presets were added (the MODEL/WAVE knobs reach them; presets belong to the preset review). Not heard: listening is the user's.
Wrong in the report above, found on reading the code: GUITAR legato already works (voice.c retunes the ringing string on a legato note);
PHASE already has the CZ resonance waves (RSAW RTRI RTRP); DIGITAL already has per-operator level and detune (FX_D_L2.. / T2..).
Not built: VOICE attack noise (all 8 EDIT slots used, no FX id free: would have to ride on BREATH and change existing sounds) and WSEQ user
sequences (a project-saved store and an editor page: a UI job, not an engine one).
