# Preset review (2026-12-02): which existing presets would gain from the new engine functions

**Proposals only: no preset was changed, none added.** Each row is a before/after render: ONE WAV holds the preset as it is (OFF), a gap, then the same
figure with the function(s) ON; one gain for the whole file, so a level change between the halves is real. Files: `app/build/review/<name>.wav`
(`python3 tools/renders/review.py ABSOLUTE_OUTDIR`, table `J` in the script holds every ON setting; the host's new script command `par T ID V` sets any parameter).
**Not listened** (listening is the user's); the ON values are first guesses, to be tuned once a row is picked. A row is a pick, then I set the values and repack.
Checked by measurement only that each ON half differs from its OFF half where the function changes the spectrum (not drift / vintage / PWM, which move in time).

Bass presets with TRANS -24 / -12 were rendered that many semitones higher, so they sound where the song's bass would (a SUB under a note already at 16 Hz would be inaudible).

## ANALOG (34 presets; the new functions: poly mod, ring mod, OSC 2 > PW, own filter envelope, SUB, drift)
| Preset | Function | Why | WAV |
|---|---|---|---|
| REESE | SUB 60 + DRIFT 100 | the detuned-saw bass wants weight under the beating and a little wander | analog-reese |
| WOBBLE | SUB 50 | the wobble filter leaves the low end thin | analog-wobble |
| MONO BASS | SUB 45 + DRIFT 105 | a Minimoog-style bass: sub weight, a drifting oscillator | analog-mono-bass |
| TAURUS | SUB 45 | the Taurus pedal is sub-heavy | analog-taurus |
| ACID 303 | own filter envelope (D 40, S 0) | the squelch can decay faster than the amp, as on the 303 | analog-acid-303 |
| TRAP PLUCK | own filter envelope (D 45) + filter-env > pitch 30 | a pluck whose filter snaps shut before the note ends, with a small pitch "tick" | analog-trap-pluck |
| SQR PLUCK | own filter envelope (D 55) + env > pitch 20 | same | analog-sqr-pluck |
| UNI STAB | own filter envelope (D 55, S 0) + DRIFT | a stab with a filter snap; unison saws drift apart | analog-uni-stab |
| SYN BRASS | own filter envelope swell (A 40, D 70, S 60) + DRIFT | brass opens after the note starts, independent of the amp | analog-syn-brass |
| OBX BRASS | own filter envelope swell (A 35) + DRIFT | same, OB-X style | analog-obx-brass |
| PWM LEAD | OSC 2 > PW 40 (+ DTN 6) | a second oscillator sweeping the pulse width, as on a real PWM lead (the LFO PWM stays) | analog-pwm-lead |
| PROPH LEAD | poly mod OSC 2 > OSC 1 FM 20, OSC 2 +12 | the Prophet-style bite the preset's name suggests | analog-proph-lead |
| G-FUNK LD | DRIFT 100 | the pure sine lead gets a living pitch | analog-g-funk-ld |
| WARM PAD | filter-envelope bloom (A 70, D 90, S 80) + DRIFT | the pad opens as it is held | analog-warm-pad |
| JUNO PAD | OSC 2 > PW 40 + DRIFT | PWM from the second oscillator, wander | analog-juno-pad |
| DARK STR | DRIFT 105 | string-machine wobble | analog-dark-str |
| SINE PAD | ring mod 30 + DRIFT | a glassy shimmer in the sine (an experiment: the least certain row) | analog-sine-pad |

No gain: the 808s (BOOM, DIRTY, SLIDE, SUB BASS: a sine already is the sub), PLUGG BASS, FUNK BASS, FAT LEAD, SUPERSAW, NEON SAW, GAZE FUZZ, MINI BASS / MINI LEAD, DYN BASS, WAH LEAD, PAN FLUTE, ATMOS PAD.
Ring mod and poly-mod FM are bell / metal tools and ANALOG has no bell preset besides the two that already use them (POLY BELL, RING BELL): bells are DIGITAL's, MODAL's and PLAITS's.

## JUNO (118)
JUNO's engine got **no new function** in this period (the git history shows only the iconic presets); what it has is PWM from the LFO (P_LD_SHP), the sub, the HPF, the chorus and the generic VINTAGE (P_VINT). The gain here is in presets that do not use them yet.
| Preset | Function | Why | WAV |
|---|---|---|---|
| JUNO BRASS | VINT 40 | a real 106's DCOs are steady, but brass gains from small per-voice pitch differences | juno-brass |
| SYNTH BRASS 2 | VINT 40 + PWM (rate 30, depth 20) | S+P brass: a slowly moving pulse | juno-synth-brass-2 |
| POLY KEYS | PWM (30 / 30) | S+P keys with a pulse that moves | juno-poly-keys |
| JUNO PIANO | PWM (40 / 25) | the pulse piano of the 106 sounds static without it | juno-piano |
| JUNO ORGAN | PWM (50 / 20) | the pulse organ, a touch of life | juno-organ |
| SAW LEAD 106 | VINT 40 + SUB 40 | a fatter lead | juno-saw-lead-106 |
| OUTRUN PAD | VINT 50 + PWM (25 / 30) | S+P pad, the dreamier synthwave pad | juno-outrun-pad |
| JUNO STRINGS | VINT 50 | it already has PWM; the voices drift apart | juno-strings |
The 106-bank presets (A11 .. B88) are faithful converted patches: not touched by this review.

## PROPHET (193: 68 of ours, 125 converted Prophet-600 patches)
The engine's poly mod, key tracking and wave combinations are the engine itself, so every preset already uses what applies; the converted patches are field-for-field and should stay as they are.
29 of our 68 already carry VINTAGE. Of the other 39 these four would gain (the rest are bells, drums, FX and noise: no):
| Preset | Function | Why | WAV |
|---|---|---|---|
| PWM LEAD | VINT 40 | | prophet-pwm-lead-vint |
| GLASS PAD | VINT 50 | | prophet-glass-pad-vint |
| POLY BASS | VINT 35 | | prophet-poly-bass-vint |
| SYNC GROWL | VINT 40 | | prophet-sync-growl-vint |

## The six engine-gap functions
**DIGITAL's WAVE changed after this was written (the user, 2026-12-02: with the wave on every operator AFRO KEYS changed character):** it now applies to the carriers only (the modulators stay sine), has seven steps (SINE, HALF-, HALF, ABS-, ABS, QRT-, QRT; "-" is half the wave, half the sine) and a fixed level make-up per step. The WAVs `digital-*` / `wide-digital-*` here are the all-operator ones; the new ones (full and `-soft`) are in `app/build/review-wave7/`.
| Engine | Preset | Function | Why | WAV |
|---|---|---|---|---|
| LOFI | CHIP NOISE | short noise register (DUTY 110) | the Game Boy's metallic buzz instead of white hiss | lofi-chip-noise |
| LOFI | ZAP | WAVE NOIS + short register | a zap with a noisy, metallic body (a change of character: a maybe) | lofi-zap |
| DIGITAL | DX RHODES | operator WAVE HALF | the TX81Z electric piano: edgier, grittier | digital-dx-rhodes-half |
| DIGITAL | RHODES | WAVE ABS | the octave-up, hollow tine (a maybe: quieter) | digital-rhodes-abs |
| DIGITAL | WURLI | WAVE ABS | a reedier Wurlitzer | digital-wurli-abs |
| DIGITAL | CLAV | WAVE QRT | a thinner, nasal clav | digital-clav-qrt |
| DIGITAL | DX BASS | WAVE HALF | the TX81Z slap bass | digital-dx-bass-half |
| DIGITAL | FM BASS | WAVE ABS | a hollower, buzzier bass | digital-fm-bass-abs |
| DIGITAL | PERC ORGAN | WAVE ABS | a reedy organ that fits the name (a maybe: much quieter) | digital-perc-organ-abs |
| DIGITAL | FM BRASS | WAVE HALF | a brassier edge | digital-fm-brass-half |
| WHEEL | HOUSE ORGN | rotor off > V1 | house organ with the Hammond's own scanner vibrato | wheel-house-orgn-v1 |
| WHEEL | REGGAE ORG | V2 | the reggae organ "bubble" | wheel-reggae-org-v2 |
| WHEEL | REED ORGAN | V3 | deep vibrato on a reed organ | wheel-reed-organ-v3 |
| WHEEL | SOFT FLUTE | SLOW rotor > V1 | a flute stop does not use a Leslie | wheel-soft-flute-v1 |
| WHEEL | STRING ORG | SLOW rotor > V2 | the string stops with vibrato instead of a rotor | wheel-string-org-v2 |
| GUITAR | TWANG | MODEL STEEL > BANJO | the preset is already described as "a banjo-ish twang" | guitar-twang-banjo |
| GUITAR | SHAMISEN | MODEL STEEL > SITAR | the bridge buzz (sawari) is what a shamisen has | guitar-shamisen-sitar |
| GUITAR | KOTO | MODEL STEEL > BANJO | a weak maybe: a sharper, shorter pluck | guitar-koto-banjo |
| PLAITS | HARM BELL | MODEL > FM (HARM 90, TIMB 80) | a comparison, not an upgrade: an FM bell in place of the additive one | plaits-harm-bell-fm |
| PLAITS | FOLD BASS | MODEL > FM (ratio 2, index 60) | likewise: an FM bass in place of the folder | plaits-fold-bass-fm |

**MODAL**: no existing preset gains (its presets are bells, mallets and pianos; TUBULAR, STEELPAN and PIPES are new instruments): **new presets only**, for you to approve (tubular bells, steel pan, a pipes / flute mallet). The gaps renders of last session (`tools/renders/gaps.py`) still stand for these.
**GUITAR** new presets likewise: a sitar, a banjo (a roll), once you've heard the two pairs above.
**Engines this review leaves out**: HYBRID, MINI, FM6, PHASE, ACID, DRIFT, KALIMBA, STRINGS, OMNI, VPS, VOICE, DRUM and the others got none of the functions above (their own functions are unchanged).
