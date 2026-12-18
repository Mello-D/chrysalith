# Sound-design inventory: what we have against what a pro synth usually offers (2026-12-04)

Source: the parameter tables (app/yh/params.c, core.h, eng_*.c rows, synth/edit.c). HAVE = there; PARTIAL = there but
narrower than usual; MISSING = not in the firmware; **?** = I could not confirm from the code (marked, not guessed).
"Usual" is a general pro synth (Prophet / Hydrasynth / Vital class), not any one product. Gap priorities at the end are
my judgment, for the user to reorder.

## Sound sources
| usual | us |
| --- | --- |
| a choice of oscillator models | **HAVE, broad**: 27 engines (ANALOG 2 osc + ring + sync, DIGITAL 4-op FM, FM6 6-op, PHASE, VPS, MINI 3 osc, JUNO, PROPHET, ACID, PLAITS, DRIFT, VOICE, NOISE, STRINGS, WHEEL, physical models GUITAR KALIMBA MODAL, WSEQ TERRAIN VECTOR HYBRID, DRUM kits) |
| per-oscillator wave / PWM / sync / ring / sub / noise | **PARTIAL**: only where the engine has them (ANALOG 17 settings, MINI 27, PROPHET 25); most engines have ~8 settings and no shared oscillator section |
| wavetable position + import | **MISSING** as a general feature (WSEQ / TERRAIN / VECTOR scan built-in tables **?**) |
| unison with voices / detune / stereo spread / phase | **MOSTLY DONE 2026-12-04**: VOICE UNI, UNI2, UNI4, DETUNE, PHASE (RANDOM ALIGNED EVEN), BLEND; no stereo spread (mono bus) |
| FM / AM between oscillators, oscillator mix | engine by engine (DIGITAL, FM6, ANALOG poly mod) |
| analog slop | **HAVE**: DRIFT and VINTAGE (per-voice tuning and filter error) |

## Filter and amp
| usual | us |
| --- | --- |
| 1-2 filters, series / parallel | **PARTIAL**: one filter on the part's sum; engines such as ANALOG / MINI / PROPHET have their own |
| types and slopes | **HAVE**: LP HP BP COMB; models SVF MOOG MS20 DIODE SEM NOTCH BP HP FORM (FX > FILTER); SLOPE 12 / 24 dB on the part's filter (2026-12-04) |
| cutoff, resonance, drive, key tracking, envelope amount | CUT, RES, KEY>F (a row of GLIDE), VEL>F, ENV depth FILTER; filter DRIVE (2026-12-04, the part's filter); the part's FILTER depth follows ENV 1 (the amp envelope); a separate filter envelope = ENV 2 / 3 -> CUT in a matrix slot (per voice, full DADSR); no dedicated depth row (needs a 32 B parameter), no second filter |
| amp envelope + level, velocity | HAVE (ADSR, LEVEL, fixed velocity scaling; no per-setting velocity amount) |

## Modulation
| usual | us |
| --- | --- |
| 3+ envelopes with delay / hold / curves / loop | **HAVE (engine, 2026-12-04)**: ENV 1 (amp) + ENV 2, ENV 3 per voice: DELAY ATK HOLD DEC SUS REL, A / D-R curves, VEL, LOOP, drawn curve (docs/MOD-PLAN.md Phases 1..3); hardware pages not built |
| 3-4 LFOs, sync, shapes, skew, delay, retrigger, one-shot | **HAVE (engine, 2026-12-04)**: 4 LFOs a track (SKEW, POLARITY, SMOOTH, RETRIG FREE / NOTE / BAR, RANDOM, DEPTH, 1SHOT, START / END, drawn CURVE wave); shared phase a track, not per voice |
| 16+ matrix slots, any to any, scaling | **PARTIAL**: 8 slots, 19 sources (adds LFO 2..4, ENV 2, ENV 3), 30 destinations (incl. the 8 engine settings, sends, FX buses, master); ENV / LFO rates are not destinations; the hardware MOD page shows slots 1..4 |
| macros | HAVE (M1..M4, project wide) |
| step modulation | HAVE (16-step mod sequence, LEN DIV SLEW) |
| random / wander | PARTIAL: RAND (per note), NOISE (smooth wander), S&H wave |
| MPE / poly aftertouch | **MISSING?** channel AT, mod wheel, expression and bend: HAVE; poly AT only in HYBRID **?**; MPE **?** |

## Voice and performance
| usual | us |
| --- | --- |
| poly / mono / legato, priority, portamento | **HAVE**: POLY MONO LEG, PRIO (last, low, high), GLIDE with RATE or TIME; 8 voices a track |
| velocity curve | HAVE (GLO: CURVE, FIXED) |
| microtuning, per-note tuning | **PARTIAL, DONE 2026-12-04**: TEMPER (12-TET JUST PYTHAG MEANTONE WERCK 3 RAST DYNAMIC DYN+TOP) on the part, tonic = SCL ROOT, 6.25 ct steps; no user tables. DYNAMIC (2026-12-16; DYN+TOP adds a note over each chord, a major third up, a whole tone with a 6th in it, tuned as its pure interval over the top note: 5:4 or 9:8; not added to a chord with a major third when it would land a semitone from one of its tones): the JUST row measured from the sounding chord root instead of the key, so every chord is pure (follows synth_chord_tune). A 6th over a 5th and a 9th (a 6/9 chord) is the 5th a 9:8 whole tone up (27:16, +1 step), the Pythagorean 6th, as measured in a recording of the Alobend synth DYN+TOP adds its note only to a chord with a 9th or a 6th (on a triad or sus4 it was a major 7th, out of tune: HARP MAJ1 render, 2026-12-18). DYN SEPT (2026-12-18) is DYNAMIC with the seventh of a chord that has a major third and a minor seventh at 7:4 (the 4:5:6:7 chord, 31 cents flat of 12-TET), seen over the F and Eb bass of a second Alobend recording. |
| tempo sync | HAVE (LFO, delay, arp, slicer) |

## Effects
| usual | us |
| --- | --- |
| 3-4 insert slots, reorderable | **PARTIAL**: FX ORDER reorders PHASER / EQ / COMP / FLANGER (4 slots); the rest is a fixed chain a track: DIST (7 types), CHORUS, DELAY (analog / digital, mod, pitch, spray), REVERB (6 types), PHASER, SLICER, DJ FILT, master CLIP / PUNCH / DUCK; plus the crystal's ~25 AGE / IMPURITY effects |
| EQ, compressor, flanger, bitcrusher | **HAVE** (2026-12-04): EQ (LOW MID HIGH, MID F), COMP (RATIO THRESH ATTACK RELEASE MAKEUP), FLANGER (AMOUNT RATE DEPTH MANUAL FDBK) on the part's sum, editor rows; crush is in DIST |
| stereo width / spread | PARTIAL: pan per track, WIDE, STEREO globally |

## Other
Arp (28 modes), sequencer, scale / chord tools, 1000+ presets and 32 user slots: HAVE (outside sound design).

## Gaps, in the order to take them (the user confirmed this order, 2026-12-04)
1. **Envelopes, LFOs, matrix**: docs/MOD-PLAN.md (the biggest single gap, as chosen). **Engine DONE 2026-12-04** (Phases 0..3); pages (Phase 4) and device CPU unmeasured.
2. **Filter**: drive, slope **DONE**; its own envelope **DONE via ENV 2 / 3 in the matrix**; open: a dedicated depth row, a second filter or routing (RAM).
3. **A shared oscillator section** (sub, PWM, sync, unison spread) for engines that lack it. **DONE 2026-12-04 as OSC+** (an added oscillator under every voice: LEVEL WAVE OCT FINE PW SYNC; not unison spread: the part bus is mono).
4. **Effects**: EQ, a compressor, a flanger, reorderable slots. **DONE 2026-12-04** (the four voice.c inserts reorder; DIST / CHORUS / DELAY / REVERB stay in the fixed layers chain).
5. **Unison**: spread, blend, phase; MPE / poly AT if the hardware sends it **?**
6. **Wavetables / microtuning**: microtuning **DONE 2026-12-04** (TEMPER); wavetables deferred (RAM is full).
