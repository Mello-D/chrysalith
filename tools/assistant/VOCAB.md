# ASSIST vocabulary (2026-12-07)

Every word is a measured target, built from controls every engine has (EQ low/mid/high, the filter cutoff and resonance through the engine map, drive, chorus, phaser,
pan, reverb, crush, attack / decay / sustain / release, detune) and checked by `satcheck.py` on every engine. An engine gets its own list only where the check shows the
generic one fails (JUNO and PROPHET have them).

The check (`satcheck.py ENG OUT [NP] [WORDS]`, metric `aud.ld`): a word passes on a preset when 0 -> +-5 differs by ld >= 3, 0 -> +-10 by ld >= 5, +-5 -> +-10 by ld >= 2.5
and the level stays within 6 dB. `ld` is the loudness-weighted third-octave difference in dB after level matching. The thresholds were set from the JUNO clips the user approved
(2026-12-07); the PROPHET bass clips are the case that did not calibrate (a sub bass has nothing above 200 Hz to change).

## Sources
- Zacharakis, Pastiadis, Reiss, "An interlanguage study of musical timbre semantic dimensions and their acoustic correlates", Music Perception 2014 / 2015: luminance (brightness,
  spectral centroid), texture (rough / smooth: noise, inharmonicity, spectral detail), mass (thickness, fullness: low energy, F0).
- Stables et al., SAFE (ISMIR 2014): descriptors (warm, bright, crisp, thin, punch) tied to EQ / compressor / reverb settings; high disagreement between people on several terms.
- Synth practice (Sound on Sound, MusicRadar, Anderton's): saw = bright / buzzy, square = hollow, triangle = warm / mellow; lower the cutoff for dark; detune and unison for fat
  (more oscillators alone are not enough); modulation is the main way to make a sound move; a telephone sound is a band-pass (low cut about 300-400 Hz, high cut about 3-4 kHz, low resonance).

## Words (22)
| tier | words | target |
| --- | --- | --- |
| solid | BRIGHT, SMOOTH, GRITTY, PUNCHY, TIGHT, WIDE, DETUNE, SPACEY, ECHOEY | centroid up / down; highs down and low-mid up; roughness (noise, drive) down / up; attack only; note and tail shorter; side energy up; inharmonic share up; reverb and delay tails |
| movement | ALIVE, SHINY, WOBBLY | ALIVE: slow, small filter / pitch drift and chorus (kept as the user heard it on the device); WOBBLY: faster, deeper pitch and filter modulation; SHINY: movement plus a little brightness |
| age | WORN, DUSTY, LOFI | tape-like pitch drift, noise and crackle, highs down, bit crush |
| fuzzy, redefined | FAT, THICK, FULL | low band up, detune / unison / chorus up (not distortion, not a pitch change); thin side: low band down and the sound leaner |
| fuzzy, redefined | TINNY, BOXY, CRISP, BITING | TINNY: band-limited, mid-forward (low cut, high cut, mid boost, a little resonance); BOXY: low-mid boost and highs down; CRISP: highs and attack up; BITING: resonance and 2-5 kHz presence |

Dropped (no separate target, duplicates of others): CLEAR, HUGE, OPEN, AIRY, SQUASH, DULL (BRIGHT turned down), WARM (SMOOTH), FUZZY (GRITTY), NASAL (dropped by the user).

## State at the first commit of the 22-word vocabulary (2026-12-07, satcheck over 25 engines x 3 presets)
Tuned by listening on KALIMBA, FM6 and DIGITAL (and JUNO, PROPHET earlier). The check is strict (a preset is clean only with no flag at all), so read it as a list of where to listen next:
- fair: WIDE, THICK, TIGHT, FAT's thin side
- weak negative side: GRITTY, SMOOTH, BOXY, FULL, PUNCHY, BITING, TINNY
- weak positive side: CRISP, FULL, PUNCHY, BITING, BRIGHT +10, FAT +5 / +10 (the last two sound right on KA / FM / DG)
- the engines with their own per-engine lists: JUNO, PROPHET, KALIMBA / FM6 / DIGITAL (brightness), DIGITAL (bite, tightness, grit), tightness and pitch lists restored on some engines
- `words_per_engine_old.json` keeps every per-engine list from before the generic vocabulary (to mine for the engines still weak)
- the filter move (`kind: filt`): the part filter to HP / BP when it is unused, cutoff `cut`, rising with the amount, `ramp` per step; skipped on ANALOG, PROPHET, ACID, GUITAR (own filters)
- OSC+ on an engine with its own envelope follows the engine's level (voice.c, voice_t.oxlv)

## ALLOY (2026-12-09)
ALLOY has its own lists on TONE, GRIT, WEIGHT, WIDTH, MOTION, PITCH, BODY, BITE and AGE (words.json engines.ALLOY, `AL_*` moves, resolved on the device by `alloy_target` in eng_alloy.c to the FIRST slot of the patch that has the module, the part's own control when there is none):
TONE the first FILTER / LADDER cutoff (not below 50; the part filter if there is none) and, up, the first FM's INDEX; GRIT the first DRIVE / FOLD / TUBE; WEIGHT, PITCH the first SAWS' SPREAD; WIDTH its SIDES (and some SPREAD); MOTION its DRIFT; BODY the first HIPASS (down for more body, up to 48 at most); BITE the first filter's RES; AGE the first CRUSH.
satcheck over four ALLOY patches: BRIGHT / SMOOTH / CRISP / DUSTY / LOFI / BOXY / DETUNE improved (the dark side moved nothing before); TINNY on a sub bass still falls 10-26 dB at +5 / +10 (thin plus dark plus the part's high-pass leaves little), THICK / FAT's thin side 10-30 dB down (the part's high-pass: unchanged from before).

## SUPER (2026-12-09)
SUPER's own lists (fixed slots) on TONE (CUT E4), GRIT (DRIVE E7), WEIGHT / PITCH (SPREAD E0), WIDTH (SIDES E1, some SPREAD), MOTION (DRIFT E3), BODY (HPF E2, to 76 at most), BITE (RES E5), added to the generic moves. satcheck over four presets: flagged 84 -> 81 of 88; DETUNE, WIDE, SMOOTH, FAT, CRISP better. CUT moves even when the engine's filter is off (FILTER 0): the part filter's move still carries the sound, the CUT edit waits for the filter.

### ALLOY on rolled sounds (2026-12-15)
`assist_rolled.py` rolls ALLOY sounds and measures each word relative to the sound's own rest position (the knob is absolute: a word rests where the sound is; the host command `assist` prints the rest). 40 rolls (8 TYPEs x 5 seeds): by each word's own metric almost every word moves the sound the right way on most sounds. Fixed: GRITTY's part-filter move was a full step per drive step on ALLOY and darkened the sound (flatness fell on 19 of 40 at +5); now scale 0.25 (4 of 40). Not faults: a word with nothing to remove (WIDE, WORN, WOBBLY, DETUNE, ECHOEY, SPACEY) does nothing on its less side. Left as they are: TIGHT cuts the sustain away by design (level and held body fall), the level changes of BRIGHT, TINNY and FAT, LOFI's less side (20 of 40 wrong on flatness), SHINY's less side, BITING (15 of 40 wrong at +5).
