# CHRYSALITH: the design

Status: **agreed direction, details as best guesses** (2026-11-22, fourth version: real instruments, a crystal and a
role per track). Built up to step 4 (DRUM and the DRUMS role). The user's word (2026-11-22): build with best guesses on
the open points (marked **[guess]**) and refine them by playing.

**Changed by the user, 2026-11-22: the controls ADD LAYERS, they no longer reshape the sound** (§1.4). The preset
plays exactly as designed; turning a control adds its layer (tape, dust, chorus, shimmer ...) on top, and the crystal
decides which layer each control adds and how. §1.2's sound verbs and §1.3's sound routes are superseded by §1.4 (the
playing aids stay); the text below keeps them until §1.4 is built (step 5).

## 0. What it is, and the test

CHRYSALITH is an instrument you **play**. Four tracks; each picks a **ROLE** (CHORDS, BASS, LEAD or DRUMS: any mix, at
most one DRUMS), an **INSTRUMENT** with a preset (a real instrument: piano, Rhodes, bass, guitar, kalimba, mallets,
Minimoog, Juno, string machine, organ, drums ...) and a **CRYSTAL**, which decides what its four controls do. You pick
a chord set and play its chords; the bass and lead keys then offer only the notes that work over the chord now
playing, so whatever you play sounds right. You record each part as Yehnah does (REC, PLAY) and build the piece by
layering.

The test for every choice: **it is really easy to make music that sounds good.** "Good" means the harmony works: the
chords come from curated sets, and bass and lead can't land on a wrong note unless the player asks for that freedom.
*How* it sounds is each track's instrument, and how it grows from there is its crystal.

Per track, four controls give the sound its character: **GEM, PATTERN, AGE, IMPURITY** (2026-11-29, §1.5; HEAT
gone). AGE is how it moves, IMPURITY where the dirt lands; the track's gem decides how (§1.5). At 0 the sound is the
preset exactly as designed; turning them up adds to it (2026-11-23: no centre, §1.3). (The GEN page, §6, a whole
piece from a genre and a seed, was built on 2026-11-24 and removed on 2026-11-25: the user didn't like it in that
form.) The crystal view grows
from the notes the player plays, each track in its crystal's look.

Principles:

1. **The player plays.** Nothing changes the notes the player recorded unless they ask (CLEAR, UNDO).
2. **Harmony by construction.** Chords from Yehnah's sets; bass and lead notes computed from the current chord.
3. **Centre = as designed.** Every control at its centre leaves the preset untouched; no knob position is broken.
4. **Fixed dice, moving thresholds.** Every random choice (humanise, echo, flaws, generated notes) is rolled once for
   its place; the controls only move thresholds, so turning a knob is continuous and reversible.
5. **Level compensation.** Brightness, layers and drive don't change loudness much: no control is a volume knob.
6. **No dead knob.** Every control does something audible on every instrument under every crystal (§3.3).

---

## 1. INSTRUMENTS AND CRYSTALS

### 1.1 The instruments

Real instruments with quality presets, any on any track (the kit only on the DRUMS track, §2). **Every Yehnah engine
and its presets, ported as they are** (the user, 2026-11-23: the change of plan; from the user's working copy, ~/JIANT,
as DRUM was). A preset sounds as on Yehnah: Yehnah's voice layer (ADSR, filter, LFO, glide, unison) comes with them, and
presets that set Yehnah's arp play it (the user, 2026-11-23). **Nothing doubled** (the user, 2026-11-23): Yehnah's FX
and arp code are not ported; a preset's DIST, CHORUS, PHASER, AUTO PAN and DELAY values set the floor of CHRYSALITH's
own layers (OVERDRIVE, CHORUS, PHASER, AUTO-PAN, DELAY, §1.4; the gems' controls on top), its REVERB send feeds the
plate (as now), its arp drives NOTE REPEATS, extended into a full arp (rate,
octave range, gate, swing, hold: what it lacks); where a preset leans on FX it sounds close to Yehnah's,
not identical. The new three modelled from recordings (PIANO, E.PIANO, BASS, build 24) were
dropped, 2026-11-23 (in git: 15558b8).

| instrument | what it is | from |
| --- | --- | --- |
| **GUITAR** | Yehnah's KS guitar: NYLON, STEEL and the ELEC presets (clean, jazz box, funk, chorus, twang, crunch, drive ...) | port |
| **KALIMBA**, **MALLETS** | FiMba-1's modal kalimba; MODAL (marimba, vibes, xylo, glock, celesta, its Rhodes) | port |
| **FMINI** | FMini-1's Minimoog: synth bass, lead, brass, winds, strings, harp (its 210 patches) | port |
| **JUNO**, **HYBRID** | the Juno-106 bank; Clipper's OB-style voice | port |
| **STRINGS** | the Solina-style string machine | port |
| **ORGAN** | WHEEL, the drawbar organ with its rotary | port |
| **FM6** | 6-operator FM (Dexed's core): bells, glass, the crystal sounds | in now |
| **the other Yehnah engines** | ACID, ANALOG, DIGITAL, VOICE (formant), OMNI (Omnichord), PLAITS, VECTOR, WSEQ, VPS, TERRAIN, PHASE, DRIFT, LOFI, NOISE, ANIMAL | port, with their presets |
| **DRUMS** | Yehnah's DRUM: SMPL (the user's Karoryfer kits), DRUM-X, LCD-4; HORTATOR if the room stays | port; SMPL 49 KB |

PRESET walks the selected track's instrument's presets, then on into the next instrument's.

**As built (step 7, 2026-11-23):** all 25 engines, 862 presets, an instrument each, A to Z as Yehnah's PRESETS page
lists them (ACID .. WSEQ; FMINI is Yehnah's MINI, the formant engine its VOICE). synth.c plays them through Yehnah's
own voice.c (track_render: ADSR, the part's filter, LFO, glide, unison, VINTAGE, DRIFT, its voice budget: 8 voices
between the parts, 12 with the second core) and mod.c's matrix, and loads a preset as Yehnah's ui.c does. The floors
[guess, to A/B]: each of DIST, CHORUS, DELAY, the PHASER's amount and AUTO PAN's depth, 0..127, is the layer's 0..1
(DIST's TYPE and TONE have no counterpart); a send a preset leaves at its default plays Yehnah's default (CHORUS 24,
DELAY 28, REVERB 36). The level trim (P_TRIM) is the part's gain. A preset's suited gem: FM6's table, else by its sound
type [guess].

### 1.2 The verbs: what an instrument offers the controls (RETIRED, 2026-11-22: §1.4's layers replace them; kept as the record. Not in the code: instruments play as designed)

Every instrument implements a fixed list of physical **verbs**, each in its own physics, each with a reach (how far it
goes from the preset) and a level compensation:

| verb | what it is |
| --- | --- |
| **STRIKE** | the energy put in: hammer, pluck, bow pressure, filter contour, hit force |
| **BRIGHT** | the tone: felt, pick position, cutoff, drawbars |
| **DECAY** | how long it rings; below the centre, damped (palm mute, dampers) |
| **BODY** | the resonator: soundboard, tone bar, cabinet, the low register |
| **STRETCH** | the partials' structure: inharmonicity, mode ratios, oscillator interval, pulse width, FM ratios |
| **BEAT** | two things a hair apart: unison strings, twin modes, chorus, detune |
| **DRIVE** | the amp, the overloaded mixer, the tube |
| **NOISE** | the mechanism's sounds: hammer thump, key click, finger noise, noise oscillator |
| **WOBBLE** | periodic motion: vibrato, tremolo, Leslie, wow |
| **SWELL** | the attack |
| **FLAW** | fixed per-key quirks rolled once from the seed: tuning, level, decay, upper modes (as KALIMBA's WORN) |
| **SPACE** | the track's reverb send and size |

and the role's **playing aids**: ECHO, TWIN, VOICING, STRUM, QUANT, GRAINS (DRUMS: GHOST, RATCHET, GROOVE, FLAM).

**Fallbacks** (principle 6): an instrument without a verb passes it on: STRIKE → BRIGHT, DRIVE → STRIKE,
NOISE → STRIKE, BODY → SPACE (a small room), STRETCH → BEAT, WOBBLE → BEAT, BEAT → FLAW. Every instrument has BRIGHT,
DECAY, SWELL, FLAW and SPACE, so every chain ends.

What the verbs are, per instrument **[guess: the parameters and their reaches, by ear]**:

| verb | PIANO | E.PIANO | BASS | GUITAR | KALIMBA | MALLETS |
| --- | --- | --- | --- | --- | --- | --- |
| STRIKE | hammer: upper partials' level, contact time | hammer contact → bell partial, pickup swing | pluck force, finger → pick | PLUCK, velocity | HARD (+ CLIK above) | HARD |
| BRIGHT | felt: the partials' level and decay tilt | pickup offset, tone | pluck position, loop filter | TONE, PICK | TONE | TONE |
| DECAY | slow components' T60, damper at key up | tine T60 | loop gain (palm mute below) | DECY (MUTE below) | DECY (DAMP below) | DECY (DAMP below) |
| BODY | aftersound component, body resonance | tone bar coupling; Wurli reed vs cabinet | pickup position, body | BODY (ELEC: pickup) | → SPACE | resonator tube |
| STRETCH | inharmonicity B ×0.3 .. ×4 | tine / tone bar mode ratios | dispersion (stiffness) | → BEAT | upper modes' ratios | bar tuning off true |
| BEAT | the unison strings' detune | the tone bar's twin | the two polarisations | a second string, the part's chorus | the twin mode | the twin mode |
| DRIVE | → STRIKE | suitcase preamp | amp | the part's DIST | → STRIKE | BARK |
| NOISE | hammer thump, damper, key | key thump | finger, fret | pick noise | CLIK | CLIK |
| WOBBLE | → BEAT | suitcase tremolo / pan | → BEAT | vibrato | GLID | TREM |

| verb | FMINI | JUNO | HYBRID | STRINGS | ORGAN | FM6 | DRUMS |
| --- | --- | --- | --- | --- | --- | --- | --- |
| STRIKE | CNTR, velocity | ENV → FLT | FENV | → BRIGHT | PERC | modulator levels × velocity | velocity curve, FM ENV |
| BRIGHT | CUT (+ EMPH a little above) | CUT (+ RES a little) | CUT | CUT, 4' level | TOP bars | MLVL | TONE |
| DECAY | F.DEC, F.SUS, release | decay, release | release | release | release, PERC decay | carriers' D / R | DECY |
| BODY | low oscillator's level | SUB, HPF 0 | patch macro, else → SPACE | 16' level | SUB, BODY bars | active operators | room, kick / tom weight |
| STRETCH | OSC 2 / 3 interval (cents, then 5ths, octaves) | PW | patch macro | SHP | → BEAT | ratio species (§3.4) | the sounds' tuning (every kit: DRUM-X's MORPH gone, 2026-11-25) |
| BEAT | OSC 2 / 3 detune | CHOR | patch macro, else unison | ENS | → FLAW | DTUN | → FLAW |
| DRIVE | mixer overload, ladder | the part's DIST | drive stage | → STRIKE | the part's DIST | FB | DRV, FOLD above |
| NOISE | noise level | NOIS | patch macro | → STRIKE | key click | FB's noise end | NOIS |
| WOBBLE | MOD | LFO → pitch / PWM | its LFOs, if tagged | RATE | ROTR speed | LFO → pitch | → GROOVE |

The other Yehnah engines use the machinery every engine shares (voice.c): BRIGHT = the part's FILTER, DECAY = the ADSR
release, SWELL = its attack, DRIVE = the part's DIST, WOBBLE = the part's LFO to pitch, BEAT = unison detune; each adds
its own STRIKE / STRETCH / NOISE where it has one (ACID: ENV, ACC, DIST; DIGITAL: its operators as FM6; VECTOR: MOVE;
TERRAIN: RAD, ORB; VPS: D, V; DRIFT: TILT, DRIFT, BLOOM; OMNI: BRIT, SHIM ...) **[guess]**. HYBRID's four macros differ
per patch: each patch gets them tagged with verbs once, by ear; untagged verbs fall back.

### 1.5 The four knobs: GEM, PATTERN, AGE, IMPURITY (the user, 2026-11-29; replaces the knob parts of §1.3, §1.3b, §1.3c)

**HEAT goes.** The CRYSTAL page's knobs are now **K1 GEM, K2 PATTERN, K3 AGE, K4 IMPURITY**. Every amount starts
at 0 (the preset, nothing added); no knob is silent on its own; no knob is a volume knob (as §1.3).

- **K1 GEM**: one of nine (below), a step a detent. Picking a gem loads its two default effects (AGE's and
  IMPURITY's); the amounts stay where they are. (TRACK's K3 CRYSTAL is the same value.)
- **K2 PATTERN**: today's K1, unchanged: OFF, then the ten patterns with three rhythms each (§1.3's list, 30 steps).
  **At OFF the lattice is the gem's own system, and the card says just OFF.**
- **K3 AGE**: one effect from AGE's list, its amount 0..127. AGE is **how it moves** (time).
- **K4 IMPURITY** (0 pure): one effect from IMPURITY's list, its amount 0..127. IMPURITY is **where the dirt lands**.

**Choosing the effects:** FX held + K3 / K4 (§1.5.4; the FX page that did it is gone). Each knob chooses only
from its own list, so the same effect can't sit on two knobs (no stacking).

#### 1.5.1 The two effect lists

Eight effects are **dropped** (the user, from build/renders/fx_full, each effect at 127, plain): WAVEFOLDER, ECHO
WARP, FREEZE, FORMANT, ENGINE CHAOS, GLITCH, NOTE LENGTH, PITCH DRIFT. One is **new: OCTAVE**.

- **AGE (14):** DELAY, SHIMMER, PLAY OF COLOUR, GRANULAR, RESONATOR, CHORUS, PHASER, AUTO-PAN, HARMONY, VOICING,
  OCTAVE, NOTE REPEATS, NOTE SCATTER, STRUM.
- **IMPURITY (15):** TAPE SATURATION, CASSETTE, VINYL, TAPE STOP, BITCRUSH, DOWNSAMPLE, AM RADIO, OLD PHONE, LOW-PASS,
  OVERDRIVE, AMP, SPUTTER FUZZ, RING MOD, PITCH WOBBLE, LOOSE TIMING.

**Every heavy effect is on AGE** (RESONATOR, SHIMMER, PLAY OF COLOUR, GRANULAR; FREEZE is gone), so a track has at most
one by construction. **The greying and "HEAVY FX ON ... PICK ANOTHER" go.**

**OCTAVE: always an octave down** (not HARMONY's interval, not the system's). The gem shapes how the sub comes in (its
AGE idea, below). **As built (2026-11-29):** the octaver's sub (§1.4: SUB OCTAVE, a flip-flop an octave under the
sound) on every role, a layer the gem's movement shapes (a note added as a voice would not take the movement: the
aids act before the layers). On CHORDS it follows the chord's strongest period (it may sound rough: to hear), on
DRUMS the whole kit (not only the kick and toms, as first written: a lane split isn't in the layers).

#### 1.5.2 The nine gems

**DIAMOND, BISMUTH, OBSIDIAN, STIBNITE, TOURMALINE, BLACK OPAL, PYRITE, AMETHYST GEODE, CALCITE.** MALACHITE and SELENITE
are out. The three new icons are cut from the user's Gemini sheets in assets/crystals/src (tools/gen_crystals.py). No
signature sound per gem (tried as mock-ups, gem_sig and gem_sig2, dropped).

**The system is only the picture now** (the lattice at K2 OFF). Time comes from **each gem's own timing**, which
replaces the system's grid (§3.4's ZONE_GRID and §1.3c's AGE times): it is both the effect's own time (DELAY's echo,
CHORUS's speed, NOTE REPEATS' spacing ...) and the grid AGE's movement runs on.

| gem | system (the picture) | timing | AGE: how it moves | IMPURITY: where the dirt lands | default AGE / IMPURITY |
| --- | --- | --- | --- | --- | --- |
| DIAMOND | cubic | 1/16, exact | **glint**: a short flare on each 1/16, strongest at the note's start, the rest of the note fainter | **highs strong and spread**: the higher the note (in the part's range) the more, and spread wide, L and R each their own amount on each 1/16 | DELAY / OVERDRIVE |
| BISMUTH | trigonal | dotted 1/8 | **four stairs a note**: climbs through each note, a stair each dotted 1/8 (3 against 4) | **higher notes more, the dirt stepped**: follows the pitch, held to four levels, changing only on the dotted 1/8s | GRANULAR / DOWNSAMPLE |
| OBSIDIAN | none (glass) | free (not on the tempo) | **free drift**: a smooth chaotic drift on no grid (two slow waves, 0.29 and 0.71 Hz) | **clean to 60 %, then it shatters**: the plain effect up to 60 % of the knob; past it a new level at random every 40..90 ms, wilder to the top | PHASER / BITCRUSH |
| STIBNITE | orthorhombic | 1/32 | **the note's start only**: up at each note's start, falling back in ~80 ms | **1/64 jab trains**: trains of three 1/64 jabs, starting on a 1/32 now and then (about one a beat) | RESONATOR / RING MOD |
| TOURMALINE | trigonal | 1/4 | **builds while held**: up over two beats while a note is held, falling back on release | **the velocity**: the hit's velocity sets it (in the part's range) | VOICING / AMP |
| BLACK OPAL | hexagonal | 1/8 triplet | **1/8T pulses**: a pulse on each 1/8 triplet | **six patches a bar**: the bar cut in six, each its own level (the seed's) | SHIMMER / CASSETTE |
| PYRITE | cubic | 1/8 | **hard on / off on the 1/8s** | **odd and even notes**: strong and faint, by turns | HARMONY / TAPE SATURATION |
| AMETHYST GEODE | trigonal | 1/2 | **swells after release**: low while held, glowing up over the tail, full a 1/2 after the release | **a ringing band round the root**: the dirt lands in a narrow resonant band at the chord's root (its octave nearest the part), the rest left clean | OCTAVE / OLD PHONE |
| CALCITE | trigonal | 1/8, and a second a 1/16 later | **every movement twice**: each move on the 1/8s again a 1/16 later at half (the double image) | **L and R differently**: one side the knob's dirt, the other the second image's (a 1/16 later, half) | CHORUS / VINYL |

**AMETHYST GEODE, re-tuned 2026-12-08** (measured with tools/renders/gem_matrix.py: it moved the sound a third as far as the other gems, and eight of AGE's 14 effects not at all): AGE's floor while a note is held 0.45 of the knob (was 0.1) and the swell after release reaches 1.3 (was 1); IMPURITY's band gain 3 (was 1.5) with 30 % of the dirt left whole (was none). The user listened to the A/B renders and approved. No level trim yet (OLD PHONE and LOW-PASS are a little louder).

**The movement stays as built** (§1.3b; the user heard full / half / none, build/renders/move): the knob is the peak,
the gem dips below it, never under ~30 % of the knob's amount; the shaping grows with the knob (low: mostly the plain
effect; high: the gem's idea); pitch, velocity and level are read against the part's own recent range. The ideas
above are §1.3b's AGE and IMPURITY columns, except: DIAMOND, AMETHYST GEODE and CALCITE are new; BISMUTH's dirt now
steps (was HEAT's); OBSIDIAN's IMPURITY is the shatter (was HEAT's conchoidal; the flecks gone); TOURMALINE's IMPURITY
is the velocity (was HEAT's piezoelectric; the zoning gone). **New in the code:** stereo (DIAMOND's spread, CALCITE's
two sides) and the band (AMETHYST's ring), which §1.3b's first version left for later.

**The timing in each effect** (§1.3c's AGE column, with the gem's timing for the system's grid): DELAY's echo is the
timing itself, no longer doubled (DIAMOND a 1/16 slap, STIBNITE a 1/32 comb-like slap, AMETHYST a 1/2 echo, CALCITE two
taps, 1/8 and 1/8 + 1/16 [built: the 1/8 only; the second tap, crystal.c's t2, not in DELAY yet]; OBSIDIAN free,
333 ms, not on the tempo); CHORUS's speed x 2 / the timing (in 1/16s, 0.25 .. 3: a 1/8 as it was; OBSIDIAN 0.3);
PHASER and AUTO-PAN on the timing; NOTE REPEATS spaced by it (48 ticks a 1/16; free 96, skewed); NOTE SCATTER on its
steps; STRUM's spread an eighth of a step. An AGE effect without a time of its own breathes on the timing (§1.3c's
"pulse"); IMPURITY's take the timing only where they have a time of their own (TAPE STOP, PITCH WOBBLE ...), no
pulse. HARMONY's and VOICING's intervals stay the gem's system's (§1.3c's table: the system names a character there,
not a time).

**The gems' properties** (§1.3c's table, nine gems; MALACHITE and SELENITE out, three added [first guesses]):

| gem | bright (lustre) | wide | grit | heavy | unstable | its instability |
| --- | --- | --- | --- | --- | --- | --- |
| DIAMOND | 100 adamantine, fire | 55 dispersion | 5 | 40 | 10 hardest | stepped (clean cleavage) |
| BISMUTH | 90 | 35 | 80 | 90 | 30 | stepped |
| OBSIDIAN | 30 | 20 | 70 | 60 | 80 | smooth |
| STIBNITE | 85 | 15 | 30 | 50 | 75 | smooth |
| TOURMALINE | 65 | 100 | 20 | 30 | 10 | stepped |
| BLACK OPAL | 70 (55 in the tone) | 70 | 40 | 40 | 85 | smooth |
| PYRITE | 80 | 60 | 80 | 80 | 20 | stepped |
| AMETHYST GEODE | 45 vitreous, purple | 40 | 35 the geode's rind | 35 | 25 | smooth |
| CALCITE | 55 vitreous | 100 double refraction | 25 | 30 | 60 soft, perfect cleavage | stepped |

With one knob per effect, **the gem's whole character reaches the effect on its knob**: the timing (AGE's column of
§1.3c), bright, wide and grit (IMPURITY's), heavy (the stairs, the lazier timing). **HEAT's column ("how it reacts",
the unstable property) is folded into the knob's top half** (confirmed 2026-11-29): past 50 % the effect moves nearer
the edge as HEAT's column said (DELAY's feedback up, the drive pushed, the carrier detuning, the dice on chords ...),
growing to the top, by the gem's unstable and its kind (crystal.c cr_character). §1.3c's effect table holds for the 29 kept effects; its rows for the
dropped eight, and DRUMS' SWING (from PITCH DRIFT), go.

**Colours [first guesses, from the sheets]:** DIAMOND ice blue-white with a fire pink highlight (C565(175, 205, 240),
C565(255, 175, 235)); AMETHYST GEODE violet and pale lilac (C565(150, 95, 215), C565(235, 215, 255)); CALCITE honey
orange and an iridescent cyan edge (C565(235, 145, 70), C565(120, 230, 235)). Palettes from them as the others'.

#### 1.5.3 The screen

The CRYSTAL page's cards: **K1 the gem's name and its nine places; K2 the pattern (or OFF), its system above, its
places; K3, K4 the effect's name (dim at OFF) and a bar.** (One row since 2026-11-29: the corner's n/9, n/10 and per
cent gone.) The lattice (ui/view.c): **K2 sets its system** (at OFF the gem's own), **K3 AGE its
complexity** (centre points, shapes, diagonals, a finer net), **K4 IMPURITY the colour split** (vw_split, 0.6 .. 4.6
px). HEAT's bloom and fuzz go; the ten sparks stay, always on. K3 and K4 move 4 a detent (8 fast); K1 and K2 a step.

**Built 2026-11-29** (the user confirmed the write-up): crystal.c (the two lists, the nine gems, cr_character),
synth/layers.c (ly_shape: nine gems x two knobs; IMPURITY's side and band in the chain: the dirt the grit .. CRACKLE
adds, as it left, kept apart: AMETHYST's through a resonant band-pass at the chord's root, Q ~8; DIAMOND's and
CALCITE's added to one side and taken from the other at the end, mid kept), ui/play.c and ui/view.c (the cards, the
FX page), the icons (tools/gen_crystals.py). Renders: tools/renders/gem_defaults.py (each gem on its two defaults).
**IMPURITY's side is added at the very end:** the delay's echoes and the chorus carry the dirt in the middle; the
side's difference itself is not echoed. Tuning by ear is to come (§11).

#### 1.5.4 FX held: the effects, on the CRYSTAL page only (the user, 2026-11-29; limited to CRYSTAL 2026-12-08)

**The FX page goes** (the user, 2026-11-29: it isn't needed). It only ever chose the effects: K1 GEM is CRYSTAL's K1
already, and nothing adjusts an effect itself (its time, feedback, drive come from the gem and the knob's amount,
crystal.c cr_character). **An FX page comes back only if effects get settings of their own** (not planned).

**FX held + K3 / K4: AGE's / IMPURITY's effect**, a detent an effect, round its own list, on the selected track (play.c
fx_knob's K3 / K4, unchanged). **K1 changes the gem while FX is held** (2026-12-08): the gem only, K2..K4 (pattern, effects, amounts) stay, to hear what each gem makes of them; K1 alone loads the gem's own two effects and sets K3 K4 to 0; K2 does nothing. It acts at once, no 400 ms wait.

- **The screen: no page change.** On CRYSTAL it stays as it is; only the K3 / K4 cards' effect names change as you
  turn (the bar keeps the amount). On another page (SEQ, EDIT, MIXER ...) the page stays too, and its K3 / K4 cards
  show AGE's and IMPURITY's effect while FX is down (as CRYSTAL's cards: "K3 AGE", the effect's name), back to the
  page's own on release. The toast ("AGE  SHIMMER") on each detent as now.
- **A tap of FX does nothing** (no page to open). The FX section and its place in the page row go; §9.1's FX row too.
- **The keys play as usual while FX is down.**
- **SEQ's FILL: unchanged**, it plays while FX is down (app.c seq_hook_fill reads the button). The known gap is gone,
  since FX opens nothing. Turning K3 / K4 during a fill swaps the effects too: one gesture, by design.
- **With another layer up** (REC, HOME or SEQ held) or a question asked, FX held leaves the knobs alone.
- **As built:** play.c fx_held / fx_knob (FX lit while held), view.c vw_fx_card (pg_card's pages and the rows pages'
  lit row: EDIT ENV LFO, GLO). MIXER (strips) and PRESETS (its list) have no K3 / K4 cards: the toast only there.

### 1.3 The gems: what the controls move (the user, 2026-11-23; K1 and K2..K4 reworked the same day) (its knobs SUPERSEDED 2026-11-29 by §1.5; the patterns hold, now on K2)

Eight gems: **BISMUTH, OBSIDIAN, STIBNITE, TOURMALINE, SELENITE, BLACK OPAL, MALACHITE, PYRITE**. **Every control
starts at 0, the preset, nothing added**, and **no knob is silent on its own** (each K1 pattern and each K2..K4 amount
is heard with the others at 0), and **no knob is a volume knob** (the grit is level-matched as a whole).

- **K1 LATTICE is a PATTERN, the same on every gem** (the user: "each track should be able to use any of those crystal
  patterns"; default OFF): OFF, then ten; the first seven each a crystal system in the picture and a pattern effect on
  the tempo:
  CUBIC **CHOP** (a gate, x.xx.xx.x.xxx.x.), HEXAGONAL **ECHO TAPS** (1/32, 1/16, dotted 1/16), TRIGONAL **PULSE** (a
  pump on each beat, the sides by 1/8), TETRAGONAL **RETRIGGER** (a step's first 1/32 again, some up an octave or a
  fifth, one down), ORTHORHOMBIC **RESONATOR STEPS** (a narrow resonance stepping through the chord by 1/8),
  MONOCLINIC **FILTER STEPS** (a resonant low-pass's cutoff by 1/16), TRICLINIC **REVERSE** (every other 1/8 the last
  one backwards); then, beyond the seven systems (2026-11-24, the user: more kinds of pattern, not more rhythms), three
  crystal forms, each its own picture: QUASICRYSTAL **PITCH STEPS** (the sound shifted to a step's interval, two heads
  crossfaded; 0 steps live), DENDRITIC **HALF-SPEED** (a part played from its start at half speed, an octave down,
  live again before it ends), TWINNED **SCRATCH** (strokes back and forth over the sound as each began, silent where
  the record turns). **Three rhythms each** (K1 steps OFF, CHOP 1 .. SCRATCH 3, 30 in all; the card says the pattern of
  ten and the rhythm in its name): CHOP x.xx.xx.x.xxx.x. / a straight 1/16 gate / 3-3-2; ECHO TAPS 1/32 1/16 dotted
  1/16 / 1/16 1/8 dotted 1/8 / triplets; PULSE each beat / each 1/8 / 3-3-2; RETRIGGER pitched / plain stutter /
  climbing; RESONATOR STEPS up by 1/8 / up by 1/16 / down by 1/8; FILTER STEPS scattered / rising each beat / a 1/8 wah;
  REVERSE every other 1/8 / every other 1/16 / uneven; PITCH STEPS octaves by 1/8 / an arpeggio by 1/16 / down;
  HALF-SPEED beats 2 and 4 / every other 1/8 / the 3rd 1/8 and the last beat; SCRATCH beats 2 and 4 in 1/16 strokes /
  every other 1/8 / the last beat in 1/32s [guesses, to the user's ears]. A backwards or slowed part plays at most the
  pattern buffer's span (186 ms back), then live. At OFF the lattice is the gem's own mineral.
- **K2 AGE is complexity, K3 IMPURITY grit (each gem its own medium), K4 HEAT the volatile**, amounts 0..127. The
  gems' defaults (a user-settings page for them is to come, once these are locked):

| gem | its system (K1 OFF) | K2 AGE: complexity | K3 IMPURITY: grit | K4 HEAT: volatile |
| --- | --- | --- | --- | --- |
| BISMUTH | trigonal | GRANULAR | DOWNSAMPLE | GLITCH: on steps now and then, the last 1/64 stuttered, the last 1/16 backwards, or a gap |
| OBSIDIAN | none (glass) | FREEZE (taken again at each chord) | BITCRUSH + CRACKLE | WAVEFOLDER, its drive on a Lorenz path |
| STIBNITE | orthorhombic | RESONATOR (its level and ring length) | AM RADIO | RING MOD, its carrier a chord note picked again on steps |
| TOURMALINE | trigonal | VOICING: CHORDS open .. spread; BASS, LEAD an octave up, a fifth past half way | AMP (a valve and speaker) | TAPE STOP on a beat now and then |
| SELENITE | monoclinic | DELAY FEEDBACK | VINYL (crackle, a little wobble) | ECHO WARP: the delay's time wandering, its feedback towards running away |
| BLACK OPAL | hexagonal | SHIMMER | CASSETTE (wobble, wear) | PLAY OF COLOUR: the shimmer on, its interval picked again at random |
| MALACHITE | monoclinic | FORMANT (oo .. ah) | OLD PHONE | ENGINE CHAOS: four of the preset's own parameters wander (JIANT's SWARM table) |
| PYRITE | cubic | HARMONY + SUB: an octave below, a fifth above past half way; CHORDS the root down, the top up | TAPE SATURATION | SPUTTER FUZZ |

On a **mono preset** (one note at a time) HARMONY and VOICING's added notes are an octaver (a flip-flop an octave
down, the wave rectified an octave up), not voices: a mono part played poly changed its sound (ACID 6..8 dB quieter).
On DRUMS HARMONY ratchets, VOICING flams. The **arp** has its own control (2026-11-23): the ARP button, one page of two rows (2026-11-29; were two pages), ARP (K1 MODE, K2 RATE, K3 OCTAVES, K4 GATE) and FEEL (K1 SWING, K2 CHANCE, K3 HOLD, K4 ORDER), each track's own, the preset's when the preset is chosen; MODE OFF: NOTE REPEATS is the echoes again (arp.c, ui/play.c). The code: crystal/crystal.c (CR_CRYSTALS, CR_PATTERN_NAME), synth/layers.c, synth.c
(ENGINE CHAOS), app.c aids(). Renders: tools/renders/gem_knobs.py.

### 1.3b The gems as lenses (the user, 2026-11-25; replaces the fixed K2..K4 of the table above; SUPERSEDED 2026-11-29 by §1.5, its movement kept)

"K2-K4 should work the way K1 does, a list of effects where any effect can go on any crystal, and the crystal should
decide HOW those effects change the sound." The knobs keep their names and meaning; what changes:

- **One effect list for K2 AGE, K3 IMPURITY and K4 HEAT** (CR_FX): every effect the gems had (the table above's 24),
  the layers no gem used (PITCH WOBBLE, CHORUS, AUTO-PAN, LOW-PASS, OVERDRIVE, PHASER) and the playing aids (NOTE
  REPEATS, NOTE SCATTER, STRUM, NOTE LENGTH, PITCH DRIFT, LOOSE TIMING). The knob is still the amount, 0 the preset.
  **Choosing:** the FX button's page (free till now): K1 GEM (as TRACK's K3), K2 AGE's effect, K3 IMPURITY's, K4
  HEAT's [default, the user's to change]. **A gem picked loads its own three** (the table above), so every gem starts
  as it was; then any knob can take any effect. **The same effect may sit on two or three knobs: they stack** (the
  user: "let's try it and see what happens").
- **The heavy effects** (RESONATOR, SHIMMER with PLAY OF COLOUR, GRANULAR, FREEZE) share one 8 KB buffer a track, so
  only one can sound: **one heavy effect a track**, on as many knobs as you like. A knob turned onto a different heavy
  effect while another knob holds the buffer shows it **greyed**, the screen says **"HEAVY FX ON K2 AGE: PICK
  ANOTHER"**, and that knob adds nothing until the other lets go (its effect no longer heavy) or it is turned on.
- **The knob decides which side of the gem shapes its effect; the shaping grows with the knob** (low: mostly the
  plain effect; high: the gem's character). AGE is **time** (the crystal system: the grid it moves on; the habit:
  its shape across each note), IMPURITY is **where and the flaws** (lustre, colour, twinning, zoning, inclusions),
  HEAT is **how it reacts** (cleavage and fracture, hardness, velocity, inertia). AGE's motion locks to K1's grid
  (the bar, the tempo's 1/16s; free-running when stopped). **The knob is the peak; the gem dips below it**, never
  under ~30 % of the knob's amount (no knob silent on its own). (2026-11-25, after the first charts: boosts past the
  knob were clamped away at full, so BISMUTH's IMPURITY and TOURMALINE's HEAT did nothing there.) Pitch, velocity
  and level are read against the part's own recent range (its lowest to highest), not fixed numbers.

| gem | AGE (time) | IMPURITY (where, flaws) | HEAT (how it reacts) |
| --- | --- | --- | --- |
| BISMUTH | hopper: climbs in four stairs through each note, a stair each dotted 1/8 (3 against 4) | iridescent: follows the pitch, the higher the note (in the part's range) the more | dense, cleaving: follows the knob slowly (~1.5 s), in eight steps |
| OBSIDIAN | amorphous: a smooth chaotic drift, on no grid (two slow waves, 0.29 and 0.71 Hz) | snowflake flecks: a 1/32 flares on about one 1/16 in four | conchoidal: clean to 60 %, then it shatters (a new level each 1/32, wilder to the top) |
| STIBNITE | needles: the note's start only, falling back in ~80 ms | needle bursts: trains of three 1/64 jabs on the 1/16s now and then | bends and stays bent: turned down, it holds till the next chord; held still, it sags and springs back (~4 s) |
| TOURMALINE | pyroelectric: builds while a note is held (two beats), falls back on release | zoned: the chord's root and fifth take it fully, the other notes less | piezoelectric: the hit's velocity sets it (in the part's range) |
| SELENITE | fluorescent: low while held, glowing up after release (the tails) | swallowtail: a mirrored swell across each bar (up, then back down) | soft, in sheets: the sound's own level (against its recent peak) pushes it; the knob in four sheets |
| BLACK OPAL | hexagonal: a pulse on each 1/8 triplet | play of colour: six patches across the bar, each its own level (the seed's) | liquid: a knob move overshoots and wobbles back; a slosh dipping to 40 % |
| MALACHITE | botryoidal: a round swell on each note (up a 1/8, down a 1/4) | banded: alternate bars strong and faint, a slow sweep through them | fibrous: a grainy jitter each 1/32 |
| PYRITE | cubic: hard on and off on the 1/8s | iron-cross twins: odd and even notes, strong and faint | strikes sparks: hard hits flare (the upper half of the part's velocities), softer notes faint |

**First version (2026-11-25), the limits:** the shaping moves each effect's amount (all 24 above); the band (lustre:
an effect on the highs only), stereo (pleochroism, swallowtail as L/R) and tone (an effect's own setting following
the pitch) are left for later, each table entry above already written as its amount-only form. The playing aids on
the list (and HARMONY, VOICING) take the knob's amount but not the gem's shaping (they act on notes, before the
layers). The shaping runs in synth/layers.c a block at a time (32 samples) from the track's own notes, the playhead
and the dice; crystal.c says which layers each knob moves and how much.

### 1.3c The character: what the gem and the knob make of an effect (the user, 2026-11-25; its knob split SUPERSEDED 2026-11-29 by §1.5, the effect table kept for the 29 effects)

The renders of §1.3b (DELAY on every gem) "all just kind of sound like slightly different variations of a delay": the
shaping moved only how much of the effect, never what it is. Agreed: **any effect on any knob, each gem its own three
to start, and a rule-based character per gem and knob**, so an impure bismuth delay differs from an impure selenite
delay AND from an aged bismuth delay, with no 8 x 3 x 36 table tuned by hand (hand-tuning stays possible where a rule
falls flat). The shaping of §1.3b stays, on top.

**Each gem's properties** (crystal.c CR_CRYSTALS, 0..100; first guesses from the minerals, played up):

| gem | system (AGE's grid) | bright (lustre) | wide (pleochroism, twins) | grit | heavy (density) | unstable (cleavage, softness) | its instability |
| --- | --- | --- | --- | --- | --- | --- | --- |
| BISMUTH | trigonal | 90 metallic | 35 | 80 hopper steps | 90 | 30 | stepped |
| OBSIDIAN | glass | 30 vitreous, black | 20 | 70 | 60 | 80 | smooth |
| STIBNITE | orthorhombic | 85 metallic | 15 needles | 30 | 50 | 75 bends | smooth |
| TOURMALINE | trigonal | 65 vitreous | 100 pleochroic | 20 | 30 | 10 hard | stepped |
| SELENITE | monoclinic | 20 pearly | 90 swallowtail | 10 | 20 | 40 soft | smooth |
| BLACK OPAL | hexagonal | 70 play of colour (55 sat in the tone's neutral band: 2026-11-25) | 70 | 40 | 40 | 85 (water: it crazes) | smooth |
| MALACHITE | monoclinic | 35 silky | 40 | 60 | 50 | 50 fibrous | random |
| PYRITE | cubic | 80 metallic | 60 iron cross | 80 sparks | 80 | 20 brittle | stepped |

**The knob decides which properties reach the effect** (an effect on two knobs blends their characters by their
amounts; the echo time: the stronger knob's):

- **AGE (time):** the gem's system sets the effect's own time: DELAY's echo time on §3.4's grid, doubled (CUBIC 1/4,
  HEXAGONAL 1/4T, TRIGONAL 1/2T, TETRAGONAL 1/8, ORTHORHOMBIC dotted 1/4, MONOCLINIC 1/8T, TRICLINIC 1/8 skewed, glass
  free, not on the tempo); CHORUS's speed (CUBIC slow and steady .. TRICLINIC fast); BITCRUSH's sample rate (heavy
  gems hold each sample longer: stairs).
- **IMPURITY (where, colour):** bright sets the tone (DELAY's repeats bright to dark, BITCRUSH's steps hard-edged to
  smoothed), wide the stereo (DELAY ping-pong to mono, CHORUS wide to narrow), grit the dirt (CHORUS's depth,
  BITCRUSH's crackle).
- **HEAT (how it reacts):** unstable sets how near the edge (DELAY's feedback up, BITCRUSH's depth jumping, CHORUS's
  speed wandering) and the instability's kind: smooth (a drift), stepped (jumps on the 1/8s), random (each 1/32).

**First (2026-11-25): DELAY, BITCRUSH, CHORUS**, rendered before the other 33 follow. Neutral character is the effect
as it was.

**Every effect (the user, 2026-11-25: "the right approach, work it for all FX").** Where an effect has no time of its
own, AGE makes one of its settings (not its level) breathe on the gem's grid ("pulse": smooth, or stepped on the heavy
gems). "wobble": HEAT's instability of the gem's kind.

| effect | AGE (time) | IMPURITY (tone, width, grit) | HEAT (how it reacts) |
| --- | --- | --- | --- |
| PITCH WOBBLE | wow and flutter speed | dark: slow deep wow; bright: fast flutter; grit: flutter depth | deeper, wobbling |
| TAPE SATURATION | the drive pulses | the highs rounded (dark) or kept; grit: drive | drive pushed, wobbling; more dropouts |
| CASSETTE, VINYL | (their parts: wobble, wear, crackle) | | |
| TAPE WEAR (in CASSETTE, TAPE SAT.) | dropouts more often (speed) | the top faded more (dark) or less | dropouts more often |
| CRACKLE (VINYL, BITCRUSH) | denser, pulsing | clicks dark (thuds) or bright (ticks); grit: bigger | bursts |
| TAPE STOP | stops on the gem's grid | the brake short (bright) or long (dark) | more often, held still longer |
| DOWNSAMPLE | held longer (heavy) | grit: held longer | the rate jumping |
| AM RADIO, OLD PHONE | the band pulses | the band moved down (dark) or up; grit: drive | the tuning drifting |
| LOW-PASS | the cutoff pulses (an auto-filter) | the cutoff lower (dark) or higher | the cutoff wobbling |
| AUTO-PAN | on the gem's grid | width: how far | the speed wobbling |
| PHASER | speed | the notches lower or higher | more feedback, the centre wobbling |
| OVERDRIVE, AMP, SPUTTER FUZZ | the drive pulses | the bias / the tone (dark .. bright); grit: drive | drive pushed, wobbling (FUZZ: more dropouts) |
| WAVEFOLDER | the chaos's speed; the drive pulses | the bias; grit: drive | drive pushed, wobbling |
| RING MOD | the carrier picked again more or less often | the carrier an octave down (dark) or up; grit: depth | the carrier detuning |
| ECHO WARP | (DELAY's character) | | the walk faster |
| SHIMMER, PLAY OF COLOUR | the feedback blooms on the grid (COLOUR: picked again on it) | the interval: dark an octave down or a fifth, bright an octave or two up | more feedback, the interval detuning |
| GRANULAR | grains denser or sparser | the grains' pitch down (dark) or up; width: the spread | bursts of grains |
| FREEZE | taken again on the grid | grit: the heads wander further | taken again at random |
|  (FREEZE takes a sound, not a silence, 2026-11-25: it waits for the sound near its recent peak, up to a second) | | | |
| RESONATOR | the bow pulses (rhythmic ringing) | the ring bright or dark | rings longer, detuning |
| FORMANT | the vowel's drift speed | the vowel darker (oo) or brighter (ah); grit: drift | the vowel jumping |
| GLITCH | on the gem's grid | dark: gaps and backwards; bright: stutters | more often |
| ENGINE CHAOS | the wander's speed; stepped on the heavy gems | grit: depth | deeper |
| NOTE REPEATS | the gem's grid doubled (as DELAY's) | dark: fewer, climbing down; bright: more, in octaves up | every other one half a 1/16 late and more |
| HARMONY | BASS, LEAD the interval the system's (CUBIC an octave up, HEXAGONAL a fourth down, TRIGONAL a fifth down, TETRAGONAL an octave up, ORTHORHOMBIC a fifth up, MONOCLINIC a sixth down, TRICLINIC a tritone, glass a minor third down; never the plain octave down); CHORDS heavy the root down, light the top up | dark: the root down only; bright: the top up only (CHORDS); BASS, LEAD the added notes down or up | CHORDS each chord the root down, the top up or both, by the dice; the twins louder, LEAD a fifth above too |
| VOICING | CHORDS the system's voicing (CUBIC open, HEXAGONAL wide, TRIGONAL open + low, TETRAGONAL close, ORTHORHOMBIC wide, MONOCLINIC close + low, glass close); BASS, LEAD the system's interval up (never the plain octave) | CHORDS dark: OPEN then OPEN + LOW; bright: WIDE then OPEN with the top up (as it was: to SPREAD); LEAD bright two octaves up | CHORDS each chord its own voicing, by the dice; LEAD an octave down too, louder |
| STRUM | the spread an eighth of the gem's grid step (~30 .. 125 ms) | dark: down, bright: up twice as quick, between: either by the dice | up or down by the dice, chord by chord; wider |
| NOTE LENGTH | a step of the gem's grid (glass: free) | dark longer, bright shorter, between a little shorter | shorter |
| PITCH DRIFT | deeper on the heavy gems | grit: deeper | deeper |
| LOOSE TIMING (and STRUM on BASS, LEAD) | lazier on the heavy gems | grit: the velocity looser; dark the timing looser, bright tighter | looser |
| NOTE SCATTER | spaced on the gem's grid | the spray: dark below, bright higher; grit: likelier | louder, climbing wider |
| on DRUMS: GHOST (from NOTE REPEATS, NOTE SCATTER), RATCHET (HARMONY), FLAM (VOICING, STRUM), SWING (PITCH DRIFT) | only on the steps of the gem's grid; busier on the heavy gems; SWING more | dark: the low lanes only, bright: the high lanes only, between: the middle ones (SWING: bright early) | ratchets x4, flams rolled, ghosts louder and a second one; SWING more |
| on a mono BASS, LEAD: HARMONY's and VOICING's octaver | heavy the sub, light the octave up and half the sub | dark the sub alone, bright the octave up and half the sub | both, full |

**Nothing without the gem** (the user, 2026-11-25: "there shouldn't be anything that doesn't have an effect"): every
effect takes the gem's character on every knob, on every role.

### 1.3a The crystals (RETIRED 2026-11-23: §1.3 replaces them; kept as the record)

A crystal is a mineral; four facts about it decide what the four controls move, one each: its **habit** (the shape it
grows in) → LATTICE, its **inner structure** (layers, fibres, glass, needles) → AGE, its **chemistry** (what its
impurities do) → PURITY, its **response to energy** → HEAT. Each names one to three verbs; the instrument says what
each verb means (§1.2), so the same crystal acts in each instrument's own physics. Each track picks its crystal; all
four may be the same.

Two families: **sound crystals** reshape the instrument; **growth crystals** let the playing aids grow around the notes
(echoes, twins, grains) with one sound verb each. The first eight **[guess: the routes and amounts, by ear]**:

| crystal | habit → LATTICE | inner structure → AGE | chemistry → PURITY | response → HEAT | flavour words |
| --- | --- | --- | --- | --- | --- |
| **QUARTZ** (sound; the default) | clean hexagonal prisms → BODY, VOICING | grows slowly, stable → DECAY, SPACE | pure SiO₂, impurities colour it → below: BEAT, NOISE, FLAW; above: cleaner, tighter QUANT | piezoelectric → STRIKE, BRIGHT | form · time · clarity · ring |
| **OBSIDIAN** (sound) | glass, no lattice → STRETCH | cooled fast from melt → DECAY (below choked, above frozen) | conchoidal edges → QUANT, short gate, NOISE | volcanic → DRIVE, STRIKE | edge · weight · glass · fire |
| **AMBER** (sound) | flows, no facets → WOBBLE (wow) | resin hardening over ages → BRIGHT down, NOISE (dust) up | holds inclusions → FLAW, drift | soft, warm; rubbed it charges (ēlektron) → soft DRIVE, BRIGHT a little down | resin · years · haze · warmth |
| **JADE** (sound) | interlocking fibres, carved → BODY | tough, rings when struck (stone chimes) → DECAY | carved by hand → STRETCH, FLAW | hardness → STRIKE | carve · patience · polish · pulse |
| **MOONSTONE** (growth) | thin layers → ECHO grid | light floating between layers → SWELL, SPACE | layers slightly apart → BEAT | sheen across it → ECHO density, BRIGHT soft | phase · tide · calm · glow |
| **SUNSTONE** (growth) | platelets in rows → VOICING, TWIN interval | platelets grown through it → STRUM, DECAY | glints at random → QUANT, humanise | glitter → STRIKE, NOISE glints | shape · day · warmth · blaze |
| **STAR SAPPHIRE** (growth) | rutile needles at 60°, the star → TWIN (octaves, fifths), VOICING wide | very old, deep → SPACE long | the needles → BEAT shimmer | asterism → GRAINS, BRIGHT | orbit · distance · stillness · light |
| **BISMUTH** (growth) | stepped hopper crystals → ECHO grid, RATCHET | each step on the last → repeats | oxide film, colour by thickness → QUANT, BRIGHT tint | iridescence → GRAINS density, BRIGHT | step · stack · spectrum · charge |

A route is `{verb, amount, side}` (side: both ways, above the centre only, below only). Where a crystal names an aid
the role lacks, the role's own aid takes it (on DRUMS: TWIN → RATCHET, ECHO → GHOST, VOICING → GROOVE, STRUM → FLAM).
An override table (crystal × instrument → a replaced route) starts empty, filled only where the ear asks. More crystals
(OPAL, ICE, PYRITE, MALACHITE ...) are one table row and a look each.

So HEAT up under QUARTZ: the hammer harder on the PIANO, the pickup barking on the E.PIANO, the filter contour on
FMINI. Under OBSIDIAN: driven (the piano, without DRIVE, a harder hammer still). Under AMBER: warm and a little
darker. Under MOONSTONE: echoes of each note on the grid.

Each preset names the crystal it suits, used when a track has none yet; once the player picks a crystal the track
keeps it across preset and instrument changes.

### 1.4 The layers (the user, 2026-11-22; replaces the sound verbs; renamed 2026-11-23)

**Renamed 2026-11-23** (the user: no names taken from h1; each the plain name of what it does): DUST → CRACKLE, WOW →
PITCH WOBBLE, MUFFLE → LOW-PASS, SWAY → AUTO-PAN, DRIVE → OVERDRIVE, SAT → SATURATION, WEAR → TAPE WEAR, CRUSH →
BITCRUSH, ECHO → DELAY, GRAINS → GRANULAR; the aids NOTE ECHO → NOTE REPEATS, NOTE GRAINS → NOTE SCATTER, TWIN →
HARMONY, QUANT → LOOSE TIMING, GATE → NOTE LENGTH. Added: RING MOD, PHASER, WAVEFOLDER, CHOP, and the layers' modes
(the delay's rhythm, the chop's pattern, the resonator's notes, the shimmer's interval, the chorus's kind). The chop
starts on the bar while the transport plays (free-running when stopped). The text below is as it was written.

"I want the preset sound as it is, and then as the knob is turned, just the specific sound addition is added on top."
Each control, under a track's crystal, adds one or two **layers** after the instrument (that track only), from none
at the centre; below and above the centre may add different layers. The same layers on every instrument (DRUM too), so
a ported instrument needs no verb mapping. After jakehandy/h1 (COZY's DUST WOW MUFFLE SWAY, TURBO's CHORUS TAPE GLARE
DRIVE, its ECHO and SPACE). **[to agree with the user: the list trimmed, then each crystal's four]**

| group | layer | what it adds |
| --- | --- | --- |
| tape | WOW / FLUTTER | slow pitch drift and a fast waver |
| | SATURATION | tape compression, the highs rounded, a low head bump |
| | WEAR | hiss, the top fading, an occasional dropout |
| | VARISPEED | the whole sound sagging in pitch |
| lo-fi | DUST | crackle and hiss that grow with the playing |
| | CRUSH | fewer bits, a lower sample rate |
| | RADIO | a narrow band, a little clip, mains hum |
| | MUFFLE | a low-pass closing, as through a wall |
| motion | CHORUS / ENSEMBLE | detuned copies spread wide |
| | SWAY | left / right tremolo |
| | PHASER / ROTARY | sweeping notches, a Leslie's spin |
| drive | DRIVE | soft-clip warmth to grit |
| | FOLD | a wavefolder's metallic edge |
| space | ECHO | tempo-synced ping-pong, dub feedback above |
| | REVERB | the plate, a room to a wash |
| | SHIMMER | a reverb with an octave up blooming in it |
| | FREEZE | the tail held as a drone |
| | GRAINS | a granular cloud from the sound |
| resonance | RESONATOR | combs tuned to the current chord's notes, at one level, each ringing as long (RING LENGTH: T60 0.6 .. 6 s), bowed by noise at the sound's level |
| | RING MOD | bell-like sidebands |
| | FORMANT | vowels, "ooh" to "aah" |
| rhythm | STUTTER / GATE | tempo-synced chops and retriggers |
| | DUCK | pumping under the DRUMS track's kick |
| pitch | OCTAVE | a quiet octave below or above |
| beds | ROOM / RAIN / HUM | a faint noise bed following the playing |

A first sketch of the crystals (the controls' meanings kept: AGE time and wear, PURITY clean or dirty, HEAT energy,
LATTICE structure and rhythm): AMBER AGE warm tape, HEAT drive; OBSIDIAN AGE dust and muffle, PURITY crush, HEAT fold;
MOONSTONE AGE shimmer and freeze, LATTICE grains; QUARTZ LATTICE a precise echo, PURITY a clean resonator; STAR
SAPPHIRE LATTICE the chord-tuned resonator, HEAT ring mod; BISMUTH LATTICE stutter, PURITY crush in stairs; JADE AGE
chorus and sway, PURITY muffle; SUNSTONE HEAT glare and drive, AGE shimmer. The playing aids (echoes, twin, voicing,
strum; DRUMS' ghost, ratchet, groove, flam) stay on the controls beside the layers. The heavy ones (shimmer, grains,
freeze) are measured on the device before they are offered on every track.

---

## 2. The tracks, their roles and the keyboard

The keys (27, F3..G5) play the **selected track**, laid out by its role. OCT- / OCT+ move them by octaves, as in
Yehnah.

**Roles.** Each track picks one: any mix of CHORDS, BASS and LEAD (four leads, two basses and chords ...), and **at
most one DRUMS**: choosing DRUMS on a second track is refused (`DRUMS IS TRACK 4`). The kit goes with the DRUMS role:
picking the DRUM instrument makes the track DRUMS (if no other is), and the DRUMS role plays the kit; every pitched
instrument goes on any pitched role. **[later, if wanted: pitched pads on DRUMS.]**

- The role sets the keys and LEDs whenever its track is selected (§2.1-2.3).
- A **role change on a recorded track asks (OCT+ yes), then clears that track**: chord IDs, notes and hits don't
  translate.
- A CHORDS track voices its chord to its instrument's polyphony (§2.1; a mono preset plays the root).
- Power-on (the user, 2026-11-29: an electric piano, a plucked kalimba, a smooth bass; until then FM6's TINE EP,
  ROUND BASS, FM KALIMBA): 1 CHORDS · DIGITAL RHODES · CALCITE, 2 BASS · OMNI SOFT BASS · AMETHYST GEODE, 3 LEAD ·
  KALIMBA KALIMBA · BLACK OPAL, 4 DRUMS · SMPL STUDIO KIT · OBSIDIAN. **To listen to on the device** (the user picks).

### 2.1 CHORDS: Yehnah's HARP layout, moved across as it is

| keys | job |
| --- | --- |
| F3 .. E4 (the lowest 12, black included) | the set's 12 chords |
| F4 G4 A4 B4 C5 D5 E5 F5 G5 (white) | the **plate**: the last chord's notes, one a key, to strum |
| G#4 / A#4 | octave bend down / up while held |
| C#5 / D#5 | whole-tone bend down / up while held |
| F#5 | latch |

The chord set comes from Yehnah's HARP, J-6, DARK, USER and GUITAR sets, shared by all CHORDS tracks (the SCALE page).
ROOT moves the set to any key. A chord is recorded as a chord ID (set × 12 + chord), as the project rules say. The keys
light as in Yehnah.

**The current chord** is the last chord any CHORDS track struck, live or played back from its pattern. Before any
chord, or with no CHORDS track, it is the set's chord 1, so BASS and LEAD still get right notes. They follow it.

### 2.2 BASS and LEAD: the right notes, made easy

At every chord change each BASS and LEAD track sorts the 12 pitch classes into tiers. The scale is the set's own: the 7
pitch classes its 12 chords use most (computed once when the set is chosen).

| tier | BASS | LEAD |
| --- | --- | --- |
| 1 | the chord's bass note (a slash chord's too), root, fifth | the chord's tones |
| 2 | the chord's other tones | tensions that fit it: the 9th, the 11th over a minor third, the 6th / 13th; never a semitone above a chord tone |
| 3 | scale notes (passing) | the other scale notes (passing) |
| — | the rest (avoided) | the rest (avoided) |

**Key modes**, per track (SCALE's KEYS sets the selected track's):

- **WHITE** (the default; the user, 2026-11-24, replacing tiers 1 and 2 up all 16 white keys). Each part rising from
  the track's base note (bass from E1, lead from C4, moved by OCT and BASE): the **left 8 white keys** (F3 .. F4) tier 1
  alone, the **right 8** (G4 .. G5) tiers 1 and 2 together (a bass's tier 2 is one or two pitch classes, too few for
  eight keys alone), the **11 black keys** tier 3 (the passing notes, no more than three octaves over the base: a
  lone passing note would spread wide; past it silent). LEDs: tier 1 lit, tier 2 mid, tier 3 the glow, a key held
  turned round (lit: the glow, else lit).
- **LIGHT.** A normal chromatic keyboard; every key sounds. Tier 1 bright, tier 2 mid, tier 3 dim, avoided keys dark:
  the lights teach and the player is free.
- **GUIDE.** As LIGHT, but a dark key plays the nearest lit note: chromatic layout, no wrong notes.

**PLAY MODE** (the user, 2026-11-29; GLO's PLAY row, K1 MODE, for every track): **CHORD** (the default) is all of the
above, CHORDS the harp and BASS / LEAD the chord's notes; **KEYS** makes every pitched track a plain chromatic
keyboard, no chords struck and nothing following them: the 27 keys from F (BASS F1, CHORDS and LEAD F3), moved by OCT
(and BASE on BASS / LEAD), a CHORDS track playing notes, a note as recorded; DRUMS as ever. The lights a keyboard's: the
white keys mid, the black ones the glow, a held key lit. Changing it lets go of the held keys.

Timing around a chord change: a held note keeps sounding (it is never retuned); a new press uses the new map. When the
chords are playing back, the map changes a 1/16 **early**, so a bass note played on the downbeat with the chord gets
the new chord's notes, not the old one's. The lights change with the map, so the player sees the next chord coming.

### 2.1a The keys' lights (the user, 2026-11-24: Yehnah's, ui_input.c ui_leds and harp_leds)

A key is lit, at the mid level (with a brighter one above it), in the glow, breathing, or dark; the unlit buttons glow.

- **CHORDS**: Yehnah's HARP map exactly: the 12 chord keys lit (each in the glow while held); the plate dark, a wave
  running up its keys from the lowest to the top in 0.75 s and back (a lit head, a mid key and a glowing one behind
  it), stopped while a plate key is down and starting up again from the last one hit; LATCH lit while on, in the glow
  while off; the bend keys in the glow, lit while held; the silent black key (F#4) dark. Playing back, the chord the
  track's pattern sounds shows as held and its notes on the plate lit.
- **BASS / LEAD**: as §2.2 (WHITE; LIGHT and GUIDE the same levels by tier).
- **DRUMS**: the keys that play or hold something lit (each in the glow while held), the rest dark (F#3 G#3 A#3).
- **REC's layer**: its keys breathe, the ones switched on lit; REC breathes.

**GLO** (one page, the user, 2026-11-29; was GLO, SPACE, MENU): rows of four cards as EDIT's (§9.1), three shown,
SELECT the row lit (the rows scroll), K1..K4 its four. **TIME** TEMPO SWING CLICK COUNT-IN; **SPACE** SIZE TONE COLOUR
MASTER; **KEYS** VELOCITY (PLAYED, or FIXED: every key at FIXED AT's level whatever the press), CURVE (as played: -5 ..
+5, 0 as measured, + makes 127 harder to reach; base's touch_curve), FIXED AT (1 .. 127, 100 the default), LEDS;
**CPU** the audio's CPU now, PEAK (the worst half), DROPOUTS, VOICES CUT (any of its knobs resets them; was GLO's
readout). The velocity's three are the instrument's own (kept over a power-off). LEDS: Yehnah's MENU > LEDS, 0 .. 5,
the idle glow's brightness (0 none, the keys' own maps still showing; 1 the faint pulse; 2 .. 5 the idle glow at the
mid level, brighter each, the mid keys a level above it; 5 the default). The driver's levels are Yehnah's, ported
into fm1-base (bsp fm1_led_dim_level 0 .. 5, fm1_led_hi, the mid level's columns taking turns; plat_glow_level, plat_lights_hi,
plat_lights_breath).

### 2.3 DRUMS

Yehnah's DRUM engine with its machines (SMPL, the user's kits; DRUM-X; LCD-4's 808, 909, ARCADE, BOX), the kit being
the DRUMS track's preset: 48 kits (9 DRUM-X, 4 LCD-4, 7 SMPL, 12 more DRUM-X, 16 more SMPL, Yehnah's order); the
DRUMS track plays DRUM only, and DRUM plays on no other (built, step 4). Keys **[guess]**, as built:

| keys | job |
| --- | --- |
| C4 D4 E4 F4 G4 A4 B4 C5 (white) | BD SD CP CH OH TM RS CB |
| F3 G3 A3 B3 | GHOST, SHORT, FLAM, and accent, held with a hit |
| D5 E5 F5 G5 | RATCHET ×2, ×4, ×8, and fill, held with a hit |
| black keys | the same eight sounds retuned (every kit; DRUM-X's patch B gone with MORPH, 2026-11-25): C#4 BD, D#4 SD, F#4 CH, G#4 OH, A#4 TM, then C#5 CP, D#5 RS, F#5 CB |

F3 G3 A3 are GHOST, SHORT, FLAM and B3 the accent (velocity 127); D5 E5 F5 ratchet the hit x2 x4 x8 over its step,
G5 a fill (a roll of eight over two steps, rising). A hit is recorded as one event (the lane, its side, touch, ratchet
or fill), so it plays back as played. MIDI in on DRUMS takes the General MIDI drum map. On playback the crystal's
aids add, by fixed dice: a ratchet, a flam, a ghost a step after, and GROOVE moves the off 1/16s (+ late, - early).

A hit is quantised by the crystal's QUANT route (QUARTZ: PURITY); its velocity is played. Yehnah's hit modes and
ratchets come across with the engine.

---

## 3. The four controls

Each track's four controls move its sound and playing aids around its preset; all four at their centre (64) leave it
exactly as designed. Below, `L A P H` are the controls as -1..+1 around the centre.

### 3.1 Hidden values (each from more than one control)

    sm(x) = x²(3 - 2x), clamp to 0..1;  l a p h = the controls as 0..1
    order   Ω = sm(0.10 + 0.65 p + 0.30 a - 0.35 h)      how exact: pure, older, cooler = more order
    strain  σ = clamp(0.8 (1-p) h + 0.6 τ + β)           τ: the current chord's tension (§3.4), β: bleed (§5)

These no longer shape the sound (the crystal does, §3.2); they drive what isn't sound: order Ω for the generator's walks
(§6.1), strain for the crystal view and generated tension. **Stress** S stores strain (`S += σ/4` a bar) and is
released when the chords return home (a chord sharing ≥ 2 pitch classes with chord 1: `S *= 0.2`).

### 3.2 From the crystal to the sound

Per track, once a block:

1. **Routes**: each control's routes in the track's crystal (§1.3) add `amount × (control − centre)` to their verbs
   (a route with a side acts on its half only). The result is a verb vector, -1..+1 each.
2. **Fallbacks**: a verb the instrument lacks is passed on (§1.2) until one it has takes it.
3. **The instrument's mapping**: each verb moves its parameters by their reach around the preset's own values
   (curves per parameter), the same synth calls the presets use.
4. **Level compensation** (principle 5), from the moved verbs.

32-bit and float only (the CPU erratum). A track's crystal, controls and seed fix the result: the same playing with the
same settings sounds the same.

### 3.3 The playing aids

The **echoes and grains** are the crystal growing around a played note: repeats on the ECHO grid, only on the current
chord's tier-1 and tier-2 notes, density from the crystal's routes (MOONSTONE's HEAT, BISMUTH's ...), each repeat's die
fixed, so the same playing grows the same echoes. At the centre there are none. **TWIN** adds a second voice at an
interval (unison, octave, fifth: the LATTICE-routed crystals step it), **VOICING** spreads a chord (close → open →
wide over 2-3 octaves), **STRUM** spreads a chord's notes in time, **QUANT** moves REC Q (100 % → 50 %) and
humanise. On DRUMS: GHOST and RATCHET chance on playback, GROOVE the swing template, FLAM.

**NOTE REPEATS as the preset's arp** (step 7, app/arp.c): a preset that sets Yehnah's arp (58 do: MINI's arp patches,
JUNO's ARP PLUCK and TURING JUNO, LOFI's 8BIT ARP) turns the track's NOTE REPEATS into that arp: the played notes are
held and stepped through on the tempo, with the preset's MODE (Yehnah's: UP DN UPDN RND ORD REPEAT DNUP UP+8 CONV DIVG
PINKY THUMB WALK CHORD SKIP HOLD TURNG; its strum modes play as UP, no preset sets one), RATE (1/4 .. 4 BARS, dotted),
OCT, GATE, SWING, PROB, HOLD and ORDER, at the played velocity. The gem on top [guess]: a REPEAT PATTERN chosen replaces
the MODE (CLIMB UP, FALL DN, CLIMB + FALL UPDN, OCTAVES UP+8, FIFTHS UP over the notes and their fifths, CHORD ARP
CHORD, RANDOM RND), the REPEATS amount adds up to two octaves. A preset without an arp: the echoes above, as before.

### 3.4 Tension (τ) and the grids

τ is the current chord's distance from home: `1 - shared_pcs(chord, chord 1) / notes(chord)`. A dim or altered chord
of the set is high, the tonic 0. With σ it cracks the crystal; returning home heals it.

The ECHO grid steps through the seven crystal systems (the screen names them): CUBIC 1/8, HEXAGONAL 1/8 triplet,
TRIGONAL 1/4 triplet, TETRAGONAL 1/16 (the centre), ORTHORHOMBIC dotted 1/8, MONOCLINIC 1/16 triplet, TRICLINIC 1/16
with a skew. FM6's STRETCH steps its modulators' ratio species with the same names: CUBIC (1 2 4), HEXAGONAL (1 3 6),
TRIGONAL (1 3 9), TETRAGONAL (1 2 4 8), ORTHORHOMBIC (1 5 10: glass bells), MONOCLINIC (1 7 14: metallic), TRICLINIC
(1 3.5 7: inharmonic); the centre is the preset's own ratios.

---

## 4. REC and PLAY: as in Yehnah

The sequencer behaves as Yehnah's (copied from its seq.c where it fits, under app/yh's rules, or rewritten to match):

- **PLAY**: start / stop.
- **REC**: arms recording on the selected track; while lit, a tap turns it off. Play while the transport runs.
  **REC Q** keeps up to half a step of the played timing (the crystal's QUANT route moves it, §3.3). COUNT-IN and
  CLICK on GLO.
- **REC held**: the REC layer, as Yehnah's: MODE (one pass / loop), TAP tempo, UNDO, RESTART, CLEAR, CLEAR ALL.
- **Patterns**: up to 64 steps a track, each its own length and division; chords stored as chord IDs; notes as notes;
  drums as hits with level and ratchet. What a track records follows its role.

Not carried over at first **[guess]**: Yehnah's step-editing pages (STEP, NOTE, SPICE, AUTO, STRETCH). Sections and the
arrangement came over on 2026-11-24 (§4.1).

### 4.1 Songs: projects, sections and the arrangement (the user, 2026-11-24; after Yehnah's, MANUAL §9)

The user's choice: Yehnah's way (stored sections, not regenerated ones). **4 projects, 5 sections each (A–E)**. A section is a stored snapshot of the music: every track's role, sound, crystal, controls, arp, key
mode and base, level and mute, seed; the set, ROOT, tempo, swing and the space; the four patterns. Not the
instrument's own settings (selected track, click, count-in, REC mode and FOLLOW, MASTER, LEDS, Bluetooth). A section can be an idea on its own, in no song.

- **SAVE** opens three pages (SELECT walks them; SAVE again: HOME's page):
  - **PROJECT**: K1 PROJECT (1–4), K2 SECT (A–E: EMPTY, USED, NOW), K3 LOAD / CLEAR / ERASE (the project), K4 SAVE.
    Turn K3 or K4 to the action, OCT+ does it (CLEAR and ERASE ask first). PLAY here
    plays the picked section alone, round and round, and the music before comes back when stopped (Yehnah's preview).
  - **ARRANGE**: K1 PROJECT, K2 SECT, K3 TIMES (bars, 1–64), K4 ROW; OCT+ inserts SECT × TIMES after the row (on END:
    at the end); TIMES turned below ×1 on a row asks to delete it; past the last row, END: K2 STOP, ×2 … ×8, LOOP.
    PLAY plays the song from the top; when it ends (or is stopped) the music before comes back. Rows stay while a song
    plays (STOP TO EDIT).
  - **TRIM**: K1 TRACK, K2 PART (a row), K3 CUT START, K4 CUT END: the bars of that row the track sits out, while it
    plays too (from the next bar); both together may take the whole row (MUTED).
- **REC layer**: F4 G4 A4 B4 C5 are sections A–E (stopped: in at once; playing: on the next bar); two or more in
  one hold, a **quick chain** (each its longest pattern's bars, round and round); D5 **LOOP / SONG** (what PLAY plays
  elsewhere); E5 **SONG REC** (from the next bar, the sections played and their bars written into the project's rows
  when stopped). Their keys: the section playing lit, saved ones breathing, empty ones dark. No scenes (Yehnah's): a
  row's mutes are its cuts, and a section keeps its own MIXER mutes.
- **Saving**: the flash is written only while stopped (a write stops the sound for a moment); SAVE (a section) says
  STOP FIRST while playing.
- **Power-on** (the user, 2026-11-25: as Yehnah's with RESTORE LAST OFF; the RESTORE LAST option is gone): only the
  instrument's own settings (above: GLO's LEDS and velocity, click, count-in, REC mode and FOLLOW, MASTER, Bluetooth) are kept
  over a power-off (OBJ_SETTINGS, a small record of its own); they save themselves once stopped and left alone 1.5 s
  (SAVE is lit until then). The music (tracks, sounds, crystals, controls, arps, the set, tempo, the space, the
  patterns) starts from its defaults every time: load a section (PROJECT's LOAD, or its key in the REC layer) to get
  back to it. The projects stay.
- **How a section goes in** (song/song.c): from the store into a stage as soon as it is next; its settings (sounds,
  tempo, key) in the last 60 ms before the bar, so the downbeat has them; its patterns swapped in on the bar by the
  audio interrupt, every track from its step 1 (seq_hook_bar's SQ_BAR_TOP). Not ready in time: the row plays one more
  bar (Yehnah's). Loading a section, a song or a chain forgets UNDO (the stage is UNDO's buffer).
- **Room** (measured 2026-11-24): SRAM 1.3 KB (the stage shares UNDO's 4 KB buffer; the music kept goes to the store
  through a 768 B scratch of its own, a track at a time); code +15.7 KB (image 572.2 KB of the 581.5 KB slot: 9.3 KB
  left). Flash: a section ≤ 3.3 KB, one 4 KB sector a copy, in fm1-base's store pool (28 sectors, 0xC0000–0xDBFFF since
  2026-11-25, was 0xAF000–0xCAFFF: the index, the music kept as five objects, the 20 sections, two spare); the resource
  region 0x97000–0xBFFFF (41 sectors, 2026-11-25: 105 KB used, the SMPL samples and Yehnah's presets and wave tables). A record stays under 3,584 B so a sector's bytes 0xF00.. stay erased
  (the update loader takes "AT" at 0xF06 for an update record).
- Not carried over: Yehnah's project and section names (P1–P4, A–E), scenes, RECALL, song switching from the REC
  layer, the backup of projects over USB (the backup still holds the settings only).

### 4.2 The SEQ pages: STEP, NOTE, SPICE and the clear tools (the user, 2026-11-29: these three of Yehnah's seven, and only the clears; the details confirmed the same day)

Kept from Yehnah's SEQ (MANUAL §7): **STEP, NOTE, SPICE**. Not kept: AUTO, PATTERN, STRETCH, TRACK (LENGTH stays on
HOME > TRACKS), and of the SEQ held tools only the clears (no REVERSE, SHIFT, BEAT, REV LANE, FILL LANE), no parameter
locks (no step held + a knob). No SEQ + REC.

**The button.** SEQ opens STEP; SELECT walks STEP, NOTE, SPICE, round; SEQ again: HOME's page (as every section).
SEQ held: the clear layer (below). The pages edit the selected track (ALGO picks it, as everywhere).

**A step.** The sequencer keeps what was played as events, free in time (48 ticks a 1/16). On these pages a step is a
1/16 of the pattern, and an event belongs to the step it starts in; its place off the grid (REC Q) is kept as it is
(no MICRO knob) **[guess]**. The roll: the pattern's steps across the open band (16 at a time, the page of 16 the cursor
is in), each event a bar from its step for its length, the cursor's step lit, the playhead over it; the four cards
below as on every page.

**STEP** (Yehnah's KNOB 1..4):

| | CHORDS | BASS, LEAD | DRUMS (the grid) |
| --- | --- | --- | --- |
| K1 | STEP: the cursor | STEP | STEP |
| K2 | CHORD: the step's chord one on in the set (F3..E4's twelve); on an empty step the chord last played; below the first, NONE (the step emptied) | NOTE: a semitone a detent (every note at the step); empty: the note last played; below 1: NONE | LANE: the drum (the hit keys' order) |
| K3 | LENGTH: a step a detent; down from one step: the event goes | LENGTH | HIT: OFF, HIT, X2, X4, X8, SHORT, GHOST, FLAM (the lane at the step) |
| K4 | MOVE: the event one step left / right, past what's in the way (never merged) | MOVE | ACCENT (on / off: 127) |

**NOTE**: the cursor's step, a note (an event) at a time. K1 NOTE (on through every note of the pattern, step by step, the cursor going with it and round the ends; a chord is one), K2 FLAG 1,
K3 FLAG 2, K4 VELOCITY (1..127). The flags (Yehnah's list): OFF, ACC (plays at 127), SLD (glides from the note before:
BASS and LEAD; on CHORDS each note glides from its place in the chord before), RATCH 2..8 (the step
struck n times over its step, even), ECHO (repeats fading, x2..x8 over the steps after), CHANCE (plays 50 % of the
passes; SPICE's TRIG is the exact one). Two at once, never the same twice. On DRUMS: K1 the lane's hit, K4 its velocity,
K2 K3 nothing (STEP's HIT does it).

**SPICE**: a step's two components (OP-Z style). K1 NOTE (as NOTE's), K2 TYPE, K3 its value, K4 which of the two (1 / 2).
The types, with what they do on a CHORDS track (a chord ID: "a degree" is a chord one on in the set):

| TYPE | Value (K3) | What it does |
| --- | --- | --- |
| OFF | | |
| NOTES / SEQ / SCALE (ARP) | RATE x ORDER (1/4 .. x8; UP DOWN UP-DN RND); TYPE's entries carry the RANGE (1..4 octaves) | the step arpeggiated over its length: its own notes / every note of the pattern / the scale up from its lowest |
| TRIG | 1:2 2:2 1:3 .. 4:4 1:8 FIRST !FIRST | plays on those passes of the pattern only |
| RAND | 1..7 degrees | the notes up / down the scale at random |
| OCT | +1 -1, +1 / -1 every other pass, by turns, random | an octave |
| TONAL | -7 .. +7 degrees | the rest of the pass moved |
| BEND | -12 .. +12 semitones | the notes glide over the step |
| PULSE | every 1..4 | its notes again on the empty steps after it |
| JUMP | to step 1..64 | then on from that step |
| REV | | back from here to step 1 (ping-pong) |
| FILL | | plays only while FX is held (FX held also turns K3 / K4 to the effects, §1.5.4) **[guess]**; not the DRUMS FILL key, which is a roll |
| KILL | | what the track sounds cut first |
| WALK / CLIMB | MODE x RANGE (UP DOWN UP-DN RND; 3 5 7 12 degrees / 1..4 octaves) | the notes a degree / an octave on every pass, then round |

Also kept (the user, 2026-11-29: all of Yehnah's, to try on the device first): CHANCE (the step's chance, 0..100 %),
RATCH (x2..x4 over the step), ECHO (x2..x8 fading; EVEN: at one level), TOUCH (DRUMS: SHORT, GHOST, FLAM), CHORD (the
step plays a chord of the sets whole from its note: on CHORDS another chord in its place), HOLD (rings n steps
over the steps after it). Where a flag and a component are the same thing, the step has it once.
**[guess]** the crystal (K2 PATTERN, AGE, IMPURITY) works on what the components make, as on what was played.

**SEQ held: the clears** (the keys as Yehnah's where it had them; the key's name on the screen while held; acts on
press; UNDO, REC held + A3, takes any of them back):

| Key | Clear | |
| --- | --- | --- |
| **F3** | CLR STEP | the cursor's step emptied (its flags and components too), the cursor on to the next |
| **G3** | CLR LANE | DRUMS: every hit of STEP's LANE |
| **A3** | CLR TRACK | the selected track's pattern (REC layer's CLEAR) |
| **B3** | CLR ALL | every track's, asked first (OCT+ yes) |

REC held's CLEAR and CLEAR ALL move here: REC held no longer has them (the user, 2026-11-29).

**Stored** (no compatibility, rule 7): the flags and components ride beside the events, only for the events that have
them (a section's record has no room for them on every event: 3,584 B, the four patterns already 3,072 at the full
128 events; a track's spiced events at most 32 **[guess]**); they go with the event when it moves, and with UNDO.

**Built (2026-11-29; ui/seqpg.c, seq/seq.c, song/song.c):** as above. How it plays (seq.c sq_play, in the audio
interrupt): each track keeps its own step (a JUMP sends it to the step, a REV back to step 1 then on; the armed track
keeps the plain map so what is recorded lands where heard), its passes since the top (TRIG, OCT's every other, WALK,
CLIMB) and a TONAL for the rest of the pass. RATCH and ECHO strike over the event's step (an ECHO fading, EVEN level;
RATCH 5..8 is an ECHO EVEN); PULSE again on the empty steps after it (80 %); an ARP its notes over the event's length
(at least a step; 32 notes at most); CHORD on a note the set's chord with its lowest on the note; HOLD a length (0: to the
pattern's end) a chord after it doesn't end; BEND glides the track's pitch over the step and holds it to the event's end;
SLD from the note before over half a step (notes only: on a chord SLD does nothing yet, though §4.2 above says it
glides);
FILL plays while FX is held (FX opens no page: §1.5.4); KILL cuts the track first; ACC 127; degrees are the
set's scale. SPICE's TYPE passes over CHANCE and RATCH when the step has them already (NOTE's, or the other slot's).
Sections that don't fit (full patterns and many spiced events) are refused: "SAVE TOO FULL".
**Not done:** the device's CPU with ARP SEQ on a CHORDS track (it lists the pattern's chords in the interrupt) not
measured; no JUMP / REV TIMES (always); WALK / CLIMB a move every pass (their RATE has no knob, as Yehnah's).

### 4.3 The IDEA page (the user, 2026-11-30: Yehnah's IDEAS, TRACK's throw, as SEQ's fourth page)

SEQ's pages are now **STEP, NOTE, SPICE, IDEA** (SELECT walks them round). **IDEA** writes a new pattern for the selected
track, heard at once: **K1 GENRE** (RANDOM, then the genres), **K2 RHYTHM** (RANDOM, GENRE, GEM, then the cells), **K3 PROG**
(RANDOM, 1 .. 3: the genre's three progressions), **K4 THROW**. **OCT+** keeps the idea; **OCT-** puts back what was there
before the page's first throw (a second throw replaces the first; a throw on another track keeps the one before: UNDO,
REC held + A3). Refused while a song plays. The pattern's length is the track's own (HOME > TRACKS).

**What a throw writes, by the track's ROLE** (no ROLE knob: the track has one): CHORDS chord events, the genre's progression
(scale degrees) mapped onto the plate's chord set by the chords' roots (the chord whose root is the degree's note, else the
nearest), so it never leaves the set; a chord on every chord's first step, held to the next hit or the chord's end. BASS the
chord's root (60 %), fifth, octave or a scale step, low. LEAD a motif of the set's scale degrees (a walk) over the cell's
hits, repeated on each chord's degree. DRUMS the genre's drum bar (Yehnah's DRUM_BAR strings; IDM his euclids; ghosts, accents,
a fill now and then); RHYTHM does not apply. The scale is the chord set's own (h_scale in ROOT): the genre's scales are not used.

**RHYTHM**: GENRE (the genre's own figure for the role), GEM (a cell of the track's gem's timing: DIAMOND eighths and runs,
BISMUTH dotted, OBSIDIAN any cell with every hit moved off the grid, STIBNITE runs, TOURMALINE quarters, BLACK OPAL shuffle and
eighth triplets, PYRITE eighths, AMETHYST halves, CALCITE eighths) or one of 19 cells: Yehnah's twelve (TRESILLO .. PICKUP), ours
(EIGHTHS, RUN, HALVES, DOTTED, DOTTED 2) and two on a 12-step triplet grid (SHUFFLE, TRIPLETS: events are free in time).
**The gem never changes a note.** It leans GENRE's RANDOM (the genres that suit it three to one) and RHYTHM GEM; a genre card
names the gem that suits it in the toast.

**The genres: 24** (2026-11-30). 13 of Yehnah's 21, merged: IDM (+ DARK IDM), DUB TECHNO (+ HYPNOTIC), MINIMAL (+ DARK
MINIMAL, ACID NIGHT), ELECTRO (+ DARK ELECTRO, EBM), POST PUNK (+ GOTHIC, DARKWAVE), BREAKBEAT (+ DEEP BREAKS), SYNTH POP
(+ MINIMAL SYNTH), MAN MACHINE, HARD TECHNO, BROKEN, SOUNDTRACK, IMPRESSION, NEO CLASSICAL; and 11 of ours: AMBIENT, SHOEGAZE,
HOUSE, TRANCE, DRUM & BASS, LO-FI HIP HOP, DUB, FUNK, INDIE ROCK, FOLK, JAZZ. Each carries its progressions (degrees of the
chord set's scale, in major numbering), chords' length in bars, a drum family, a figure each for chords, bass and lead, the
gem that suits it, and its usual tempo (shown in the toast; the throw does not set the tempo). tests/idea_all.txt throws every
genre on every role.

**What the new ones rest on** (web searches, 2026-11-30: production blogs, Wikipedia, some music-theory sites; they agree on the
basics and are thin on detail). HOUSE 115-130 BPM, kick on every beat, offbeat open hat, clap on 2 and 4, I-IV-V or minor
(III-vi-ii-V), bass between the kicks. TRANCE 126-150, offbeat rolling bass, arpeggios, I-V-vi-IV, 16 / 32-beat phrases.
DRUM & BASS 160-180, the two-step (the second kick pushed late, snare on 2 and 4, ghost snares), bass at half time; liquid:
Am9 Cmaj7 Em7, i-iv-bVI-V, a chord per 4-8 bars. LO-FI 70-85, maj7 / min7 / 9ths, ii-V-I and I-vi-ii-V held a bar or more,
swing 50-60 %, dusty drums. DUB: the one drop (beat 1 open, kick and rim on 3), the chords short on the offbeats, a spacious
melodic bass, 60-90 (rockers) to 105-140. FUNK: mostly one chord, sixteenth syncopation, the bass locked to the kick, "the
one", ghost notes. INDIE ROCK: short progressions, a ii right after the IV, straight 8th hats, snare on 2 and 4, 120-150.
FOLK: I-IV-V with the vi, verse and chorus on different progressions, a ballad 70-90, the strum down, down-up, up-down-up.
JAZZ: ii-V-I, I-vi-ii-V, rhythm changes (A: I-vi-ii-V; bridge III7-VI7-II7-V7), walking bass in quarters, the swung ride
(quarters and the skip), hat on 2 and 4. SHOEGAZE: often two or three chords looped, one drum pattern throughout, tempo varies.
AMBIENT: a few drawn-out chords or a drone, 9ths and 11ths, no chord that wants to resolve, little or no pulse. The
existing ones were checked: POST PUNK (one chord, mechanical drums, bass up front), DUB TECHNO (118-130, minor-7th stabs),
MINIMAL (125-130, a 2-3 note bass, eighth closed hat), SYNTH POP (minor-for-major, arpeggios, 100-131), BROKEN (110-130,
syncopated, ghost notes, jazz chords), ELECTRO (120-135, clap on 2 and 4, the kick moves), BREAKBEAT (a snare backbeat with
ghosts and swing), HARD TECHNO (140-160, a layered rumble kick; **the offbeat bass is unconfirmed**), NEO CLASSICAL and
IMPRESSION (tonal, parallel chords, added 9ths, pentatonic and whole-tone colour). **Not found, filled from general
knowledge:** EBM's bass figures, folk's strumming tempo, the jazz comping, IDM's harmony, SOUNDTRACK's progressions, DnB's
chords beyond liquid. The figures (the cells) are ours; the sources do not give them. Still to build: **IDEA ALL** (one
genre and progression for every track, a held key, refused while playing).

---

## 5. Cross-track rules

- **Inheritance**: the CHORDS tracks' set, root and current chord drive every BASS and LEAD track (§2.2). That is the
  harmony's one source.
- **Each track's own controls** (the role lean on HEAT went with HEAT, 2026-11-29).
- **Bleed**: impurity spreads to the neighbouring tracks by number (1–2–3–4), whatever their roles:
  `p(i) -= 0.25 h Σ (1 - p_n)`, `β(i) = 0.15 Σ σ_n`. A cloudy track clouds the ones beside it.
- **Strain from freedom**: in LIGHT mode a played avoided note adds `0.2` to its track's stress (the crystal cracks;
  returning to a chord tone heals it). The player can be dissonant; the instrument shows it.

---

## 6. Generation: the GEN page (RETIRED 2026-11-25: the user didn't like it in its current form; the code, the GEN page,
COMMIT and the resource region's tables are removed. Kept as the record; built 2026-11-24, last in c3b4119)

Modelled on JIANT's generator (github.com/juanjiant-bit/JIANT, GPL-3.0-only: firmware/src/gen.c, gen_tables.c; read
at 7c2ab68): a genre's knowledge kept as tables, a piece made from a seed and a few knobs, the same every time. The
methods are ported into app/crystal/ (JIANT's code is tied to its own tracks and pages); its tables are copied with
credit (LICENSING.md). NEW SEED (the first plan's one-track fill) is dropped: RETRY on a track does its job.
GROW's arc (MELT, NUCLEATE, GROW, ANNEAL) lives on as the ARC form (§6.5).

### 6.1 The page

SEQ opens GEN **[guess: the button]**, in the lattice page's look (§9.2). Three pages of four knobs, as JIANT's:

| page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| 1 | GENRE (EXPLORE first, then the 43) | SEED | ENERGY | FORM (LOOP, PARTS, CLUB, ARC) |
| 2 | DRUMS | BASS | CHORDS | LEAD (each OFF .. 100, AUTO the genre's) |
| 3 | COMPLEX | SWING (AUTO the genre's) | HUMAN | HARMONY (AUTO, SETS, MODE) |

OCT+ makes the piece (the same settings again: a new seed); HOME is done. On the selected track: **RETRY** redraws only
that track's part from its own stream (a new draw; the others stay), **CLEAR** empties it; UNDO brings back what was
there. The parts follow the tracks' roles (§2): a DRUMS track gets the drums, CHORDS tracks the chords, BASS the bass,
LEAD the lead; a second LEAD the arp (JIANT's ARP part), a second BASS or CHORDS a variation of the first.

**Built (step 7, 2026-11-24; ui/play.c, ui/view.c):** SEQ opens GEN (again: HOME's page), SELECT walks GEN PARTS
STYLE, each page CRYSTAL's four cards over the lattice. The knobs are the page's own (set.genk, kept in the settings):
turning them changes nothing heard; **OCT+** takes them into the piece (set.gen: its form and RETRY go on with them) and
makes it; the same knobs again: a new seed first (JIANT's gen_press). **OCT-** (on its release) RETRIES the selected
track; CLEAR is the REC layer's (D5), UNDO too (A3): it now brings back the sounds, the set, ROOT, the GEN set, the
tempo and swing with the patterns, and again redoes (while the sequencer's last snapshot is the piece's or RETRY's).
GENRE the 43, round (EXPLORE not yet); SEED 1 .. 9999 (10 a detent turned fast); ENERGY, COMPLEX, HUMAN 5 a detent;
FORM AUTO, LOOP, PARTS, CLUB, ARC; DRUMS .. LEAD OFF, 10 .. 100, AUTO above 100 (JIANT's); LEAD sets the arp's amount
too (a second LEAD's); SWING 50 .. 75, AUTO above. Over the cards: the piece's rows as a strip (each as long as its
bars, the row playing lit, the playhead on it; stopped, the first), and the piece (genre, seed, form) with what OCT+
does now (MAKE, or NEW SEED when the knobs are the piece's). All [guess] where §6.1 left it open.

### 6.2 The genres

All 43 of JIANT's, refined by playing: HOUSE DEEPHOUSE MICROHOUSE TECHHOUSE ACIDHOUSE TECHNO DETROIT DUBTECHNO
HARDTECHNO HYPNOTIC TRANCE ELECTRO EBM ITALO SYNTHPOP DARKWAVE POSTPUNK TRIBALPUNK MINIMALSYNTH MANMACHINE MOTORIK
INDIE SHOEGAZE POSTROCK FUNK DISCO BOOMBAP TRAP UKGARAGE DUBSTEP BREAKS DRUM&BASS DUB STEPPERS JAZZ BOSSA AFROBEAT
AMBIENT NEOCLASSIC IMPRESSION SOUNDTRACK IDM BROKEN, and EXPLORE (no genre, its rules broken as COMPLEX says). A genre is
a row: its tempo range, swing and modes; its drum map (a level a step a lane after Grids: a step plays when its level
clears ENERGY's density, ghosts first, anchors last) and kit; three bass archetypes written against the kick; three
progressions, bars a chord, the chords' play and voicing; its arp and lead; a sound recipe a role; its space; its form;
how human it is; its harmony's colours and which source it prefers (§6.3).

(2026-11-24, the genres pass: JIANT's method kept, the data ours, as the sounds pass's (§6.4). app/res/gen_genres.txt
holds each genre's tempo range, swing, four modes, three progressions, bars a chord, harmony (family and colours) and
FORM AUTO's form, a GENRE line a genre with a comment where it differs from JIANT's and why; our progressions (PR_
lines: ROYAL, SOULDESC, JUSTUS, WATCH, CREEP, CANON, numbered after JIANT's 33) as degrees and qualities; and the
forms' orders (§6.5). mkres.py packs them over JIANT's rows (GEN_PROG, GEN_GENRE, GEN_FORM). Changed: TRANCE SYNTH POP
DARKWAVE INDIE SHOEGAZE DISCO BOOM BAP NEO CLASSIC BROKEN's progressions (three of JIANT's own, unused, among them:
TRANCE AXIS MARIO); HARD TECHNO 140-155 and DETROIT 120-130 BPM, DISCO wider; more swing in HOUSE FUNK BOOM BAP UK
GARAGE JAZZ; BREAKS's form CLUB. Guesses, to the user's ears.)

**Flash** (2026-11-24): the image was 562 KB of a 581.5 KB slot. fm1-base's resource region (app/res, §10) now holds
the SMPL samples (the image 518 KB) and will hold the tables, read when a piece is made; only the code goes in the image.
**Flash** (2026-11-25): 572.4 KB after the EDIT pages; now 461.9 KB of the 581.6 KB slot (119.6 KB free): fm1-base's
font_trim, boot_pack, ble_diag off and FONT_M for the splash (55.1 KB), and Yehnah's presets, patches and wave tables
moved into the region (55.3 KB; app/res/mkres.py TABLES, app/yh/UPSTREAM.md). The region: 41 sectors, 105 KB used.

### 6.3 The harmony: two sources, one rule

- **SETS**: the piece's chords are walked over one of Yehnah's sets (the genre picks the set, ROOT and a progression
  written as chord functions, matched to the set's 12 chords).
- **MODE**: JIANT's way: a mode of seven and a progression as its degrees, with the genre's colours (a raised leading
  chord at the cadence, secondary dominants, mixture). The piece's chords are written into the **GEN set** (a USER set
  slot) so a chord is still stored as a chord ID (set × 12 + chord), as the project rules say, and the CHORDS keys play
  the piece's chords.
- AUTO: the genre's preference.

**The rule (the user's):** whichever source the chords come from, everything else aligns with it: the key is the set's
scale (cr_scale), BASS and LEAD notes come from the tiers over those chords (cr_tiers), the arp from the voiced chord,
so the keys the player plays over the piece follow it too.

### 6.4 The parts (JIANT's methods)

Each part draws from its own stream of the seed (cr_die: HARMONY, RHYTHM, MELODY, SOUND, FORM), so turning one part's
knob or retrying one track leaves the others as they were.

- **DRUMS**: the genre's map, a throw's own hats and percussion from the pools now and then, ghosts, fills, the snare
  laid back where the genre does; ENERGY the density.
- **BASS**: one of the genre's archetypes against the kick: the chord's root at each change, its third, fifth,
  seventh, approaches that resolve.
- **CHORDS**: the plan voiced voice by voice (common tones held, the least motion; close, spread or rootless by the
  genre, nothing muddy below G3), played as the genre plays them (held, stabs, pulses, swells).
  (2026-11-24, step 3: the voicing chosen among the set's own notes inverted and moved, kept in the chord event's top
  4 bits beside its chord ID.)
- **LEAD**: a motif developed by a phrase template: chord tones on the beats, steps, a leap turned back, a cadence on a
  stable note. The arp (a second LEAD): the voiced chord in the genre's order and rate.
  (2026-11-24, step 4: the line's degrees are the set's scale from ROOT, its chord tones the set's chord's notes; the
  arp voiced over the set's own notes; the first LEAD track the lead, a second the arp, the other way round where the
  genre has an arp and no lead.)
- **Sounds**: the genre's recipe a role picks each track's instrument and preset (JIANT's engine names mapped to
  ours). **The gems and the controls are the player's** (the user, 2026-11-24): a generated track has its preset as it
  is, the preset's own gem and every control at 0; K1..K4 are there to add to it.
  (2026-11-24, step 5: JIANT's preset words are its own presets', so each of its 28 recipes and 8 kits is listed as
  our presets, app/res/gen_sounds.txt, the likeliest first, packed into the region; a throw takes a recipe's neighbour
  now and then (JIANT's SR_ALT), a preset another track took seldom, FM6 on one track at most, the preset's own arp
  off. The gem chosen by the genre's character, the controls' home values and their arc over the part, built in step 5,
  were taken out the same day at the user's word: the gems are theirs.)
  (2026-11-24, the sounds pass: JIANT's method kept, the data ours. gen_sounds.txt now also holds our own recipes
  (17: 808, UPRIGHT, FUNKBASS, CELLO, PIANO, CLAV, SKANK, HOUSEKEYS, SUPERSAW, NYLON, HARP, GTRLEAD, HORN, REED,
  FLUTE, SOLO, ACIDLEAD) and kits (7: TRAP, 80S, ROCK, JAZZ, LOFI, DEEP, CINE), numbered after JIANT's by mkres.py;
  every recipe's two neighbours (ALT: a cousin in the same role, never a bass thrown into a pad); and a GENRE line a
  genre (its kit and four recipes, a comment saying what changed from JIANT's and why), which mkres.py packs into the
  genre's record over JIANT's snd. A preset another track plays is never taken while another is left. Guesses from
  the genres' instruments, to the user's ears.)

Every generated note carries a fixed priority (its level, as the drum maps' steps), so a section can thin or fill a part
by moving its threshold without storing another pattern (memory: 14 KB of SRAM free; a pattern is ~1 KB).

### 6.5 The form

FORM as JIANT's: **LOOP** (one pattern), **PARTS** (A B A C and its kin), **CLUB** (intro, build with a roll, drop,
break), **ARC** (GROW's arc: MELT the first chord as a cloud, NUCLEATE the tracks entering one by one, GROW the
patterns with a thinned facet, ANNEAL the last chord held under a long tail). The order of the sections from the seed, genre and form alone. B starts on the predominant
(the same chords turned); pop genres move the last section up a whole step.

Sections are not stored: at a section's start the parts are made again from the seed for that section (or thinned by
their thresholds); the controls are the player's (no section moves them). A track the player has
recorded into since the piece was made is theirs: the form only mutes or thins it, never rewrites it.

(2026-11-24, step 6, as built: FORM AUTO (the default) is the genre's (JIANT's table: 12 CLUB, 16 PARTS, 11 ARC, 4
LOOP). The rows (a section, its bars: 4 to 32, a whole number of the four-bar patterns) from JIANT's orders: PARTS 8
bars a row (A, B a break: the drums and bass out, on the predominant; C a drop: the drums denser, COMPLEX +20, a whole
step up where the genre lifts: ITALO SYNTH POP INDIE DISCO), CLUB 16 (DROP the longest; INTRO the drums and bass; BUILD
the lead out, a roll; BREAK no drums or bass, on the predominant), ARC 16 (MELT or NUCLEATE first, ANNEAL last: MELT
the first chord alone, struck softly each bar; NUCLEATE CHORDS, BASS, DRUMS, LEAD entering a quarter of the row apart;
GROW the lead out; APEX the drums denser, on the predominant; ANNEAL the last chord held over the bass). No section
moves the controls (the user, 2026-11-24). The rows play over and over from
the transport's step 1; stopped, the patterns are the first row's. No pattern stored: in the second half of a row's
last pass the next section's parts are spliced in where the playhead has passed (that pass plays out as it was), and
whole just after the row starts; the mutes and the lift switch on the bar itself (the sequencer's bar hook). A section
keeps the piece's set (its chords matched into it). Thinning by the notes' priorities not done (mutes only). All
[guesses, to the user's ears].)

(2026-11-24, the genres pass: the orders are now gen_genres.txt's FORM lines (GEN_FORM), each row's bars its own
rather than doubled or halved by a die: 8 PARTS (a song: A the verse, C the chorus, B the bridge, some opening on B),
8 CLUB (an intro and outro to mix over, the drop the longest, one starting on the drop), 6 ARC; the seed and genre
pick one.)

(2026-11-24, the song: COMMIT on SAVE > PROJECT freezes the piece: its sections stored, its rows an arrangement, §4.1.
Till then the form regenerates as above.)

---

## 7. The seed and the project

A track's seed (16 bits) fixes every die of that track: the generated patterns, humanise, echoes and grains, flaws,
drift, the crystal's picture. Dice are counter-based, `h32(seed, track, stream, counter, step, k)` with the streams
HARMONY, RHYTHM, MELODY, SOUND, FORM, DISPLAY (32-bit arithmetic only, the CPU erratum), so one change never shifts
another's randomness.

A project is: the chord set and ROOT, tempo, swing and the space; per track its ROLE, instrument, preset, crystal,
four controls, key mode and base, seed and pattern (saved as §4.1's sections: no compatibility kept between formats yet, rule 7).

---

## 8. The voice budget

Instruments cost differently; each is measured on the device as it lands (host figures so far: FM6 ~4.75 % a voice,
JUNO ~5.7 %, HYBRID ~5 %, STRINGS 4-6 %, SMPL ~1 % a lane, DRUM-X ~3 % a lane; base ~10 %). **Both cores** are used as
Yehnah's fx.c mc_split does: each track to the less loaded core by measured time, and a heavy track's voices split.

| role | voices | notes |
| --- | --- | --- |
| CHORDS | 4–6 | a 5- or 6-note chord voiced to fit the instrument's polyphony: the fifth dropped first, then a doubled root |
| BASS | 1–2 | mono with glide by default; 2 for overlapping release |
| LEAD | 2–3 | the twin and echoes take spare voices only |
| DRUMS | the kit's lanes | |

Shares are reweighted each bar by cost and AGE (older, bigger sounds get more). Release tails count; a new note takes
its track's quietest released voice. A dropout lowers the budget by one.

---

## 9. The page and the crystal view

### 9.1 Panel: as Yehnah's (the user's choice, 2026-11-22)

The encoders do the same everywhere, as in Yehnah: **SELECT** walks the pages of the section shown (round), **ALGO**
picks the track, **PRESET** the selected track's preset (its instrument's, then on into the next instrument's).
**K1..K4** are the page's four values. A section's button opens its page; again, HOME's. The page row at the screen's
foot shows where you are.

| section (button) | page | K1 · K2 · K3 · K4 |
| --- | --- | --- |
| HOME | **CRYSTAL** (power-on): the lattice page (§9.2) | GEM · PATTERN (a choice) · AGE · IMPURITY of the track (§1.5) |
| | **PRESETS** (§9.4) | TYPE · ENGINE · LETTER · SORT |
| | **MIXER** (Yehnah's, 2026-11-29): a strip a track in its gem's colours: the gem's icon, its number and role's symbol, the level a column of facets (0 dB marked), SPACE's send a thin column beside it, the pan a dot on a line, MUTE / SOLO or dB; a solo's silenced tracks dimmed, the selected framed | the selected track's LEVEL · PAN (a balance) · MUTE (OFF, SOLO, MUTE) · SPACE (its send; Yehnah's DJ FILT's place) |
| | **TRACKS** (Yehnah's, 2026-11-29): a row a track: its role's symbol and number, preset and engine, length, MUTE / SOLO or the level; its pattern under it, the playhead | the selected track's ROLE · MUTE (as MIXER's) · LENGTH · TEMPO (the project's) |
| SEL (SCL) | **SCALE** | SET · ROOT · KEYS (the track's: WHITE, LIGHT, GUIDE) · BASE (the track's base note) |
| GLO | **GLO**: rows of four (§2.2's end), SELECT the row | TIME: TEMPO · SWING · CLICK · COUNT-IN; SPACE: SIZE · TONE · COLOUR (clean, tape, drive) · MASTER; KEYS: VELOCITY · CURVE · FIXED AT · LEDS; PLAY: MODE (CHORD, KEYS: §2.2); CPU |
| ARP | **ARP**: two rows, as GLO's | ARP: MODE · RATE · OCTAVES · GATE; FEEL: SWING · CHANCE · HOLD · ORDER |

**A section of settings is one page of rows** (the user, 2026-11-29, firmware-wide: GLO, ARP, EDIT, ENV, LFO): SELECT
the row lit, K1..K4 its four; never two pages of four for one section. (HOME's, SAVE's and SEQ's pages are different
views, not more settings.) The HOME pages (the user, 2026-11-29): CRYSTAL, PRESETS, MIXER, TRACKS; TRACK gone (its
INSTRUMENT is PRESET's and PRESETS' ENGINE, its CRYSTAL CRYSTAL's K1, its ROLE TRACKS', its SPACE MIXER's). The page bar's
pages centred on the screen.

ROLE refuses a second DRUMS and asks before clearing a recorded track (§2). PLAY, REC, OCT- / OCT+: as in Yehnah. SAVE: the projects (§4.1). FX: no page; held,
K3 AGE's effect, K4 IMPURITY's from any page (§1.5.4). SEQ: its pages (§4.2).

**EDIT, ENV, LFO: the sound's own settings** (the user's, 2026-11-25; Yehnah's SOUND, ENV and LFO lists). One page
each, the same on all three: the lattice in the background only, **rows of four cards, three shown** (the user, 2026-11-29; were four rows
of plain cells): each card as the page bar's (its label "K2 RATIO", its word in the stroke font, a bar where there is
one), the row's name over its cards and its place on the right (1/8 .. 8/8); **SELECT** moves the lit row (it stops at
either end; the rows scroll to keep it second where they can), **K1..K4** are the lit row's four settings; the lit row
bright, the others dim, an edit's label in the gem's colour with a mark in its card's corner (the user, 2026-11-25: no
picture band). GLO's rows are drawn the same way (view.c vw_rows_panels / vw_rows_over).

| page (button) | rows |
| --- | --- |
| **SOUND** (EDIT) | the engine's own settings (Yehnah's rows, sound_row, in its order, packed four to a row; a row holding two of Yehnah's groups is named for both, "OSC / OSC 2"); FM6 then its operators, Yehnah's three rows (ui_fm6op.c): OPERATOR (OP RATIO FINE LEVEL), OPERATOR 2 (OP MODE DETUNE VEL), OP ENV (OP STAGE RATE LEVEL), OP the operator for all three and STAGE the envelope's stage (choices, not edits); DRUM then the kit's sounds, Yehnah's (ui_dx.c) less her SIDE: SOUND 1 (SOUND PITCH PMOD PM.TYPE), SOUND 2 (SOUND DECAY NOISE COLOR), SOUND 3 (SOUND MODE DRIVE), SOUND 4 (SOUND LAYER FEEDBK SEND), SOUND the lane (BD .. CB) for all four (a choice), on an LCD-4 / SMPL / HORTATOR kit SOUND 4's SEND only; then LEVELS, LEVELS 2 (the eight sounds' levels); then FILTER (TYPE CUT RES VEL>F; ANALOG keeps its own filter, a kit has FILTER only), VOICE (VOICE PRIO ALLOC DETUNE), GLIDE (GLIDE MODE KEY>F), DRIFT (DRIFT VINTG) |
| **ENV** | ATK DEC SUS REL · LOOP and the targets FILTER PITCH SHAPE |
| **LFO** | RATE WAVE PHASE FADE · the targets AMP PITCH FILTER SHAPE · MOD 1..4 (SRC DEST AMT) · MSEQ (LEN DIV SLEW) · its 16 steps, four rows |

Left out, CHRYSALITH's own (no doubling up): the part effects (Yehnah's FX page, SPACE), the arp (ARP page), the level trim,
the mod wheel's target; MOD's targets and sources nothing feeds here (PAN, the effects and buses; MODW AT EXPR, the
macros) are skipped as the knob turns; FM6's SLOT (a patch load: PRESET does that); a kit's KIT 3 (BP FEEDBK HANDS IMAGE: not asked for yet); X-MOD (DRUM-X's motion on MORPH: gone).

**An edit is kept over the preset** (a bit a setting, the value in the part's own parameters; synth/edit.c): turning
PRESET keeps the edits (put back over the new preset); another engine drops the engine's own (E1..E8, MINI's patch
settings, FM6's operator bytes, the kit's bytes and LEVELS), the shared ones stay. A kit's setting (DRUM-X's sound: PITCH .. SEND, the section's kit) is put back over a new kit.
**No DRUM-X features, only its sounds** (the user, 2026-11-25): a DRUM-X kit is made flat as it loads (synth.c
syn_kit_flat: each sound's patch A and B both what the preset's MORPH played), so MORPH, the black keys' patch B and
a kit's SHAPE (LFO, ENV, MOD: its MORPH) are gone and hidden; ENGINE CHAOS wanders DECAY instead of MORPH; X-MOD (its
motion on MORPH) stays out. ENGINE CHAOS wanders round the edited value. A section keeps the edits as a list (up
to 24 a track: SYN_EDIT_MAX, 73 bytes a track in its head; SEC4), as the gem and its knobs are kept, by the section and
project, not the preset. The head says how many ("2 EDITS", else "AS THE PRESET"); an edited value shows in the gem's
colour. Past 24: "EDITS FULL / HOLD HOME TO RESET".

**The HOME layer** (HOME held, as REC's; HOME now acts on release): F3 G3 A3 B3 reset K1..K4, C4 the page, D4 ALL (the
track's edits and its four CRYSTAL knobs). On EDIT ENV LFO K1..K4 are the lit row's (back to the preset's), on CRYSTAL
the knobs (to 0); elsewhere only ALL. [my defaults for the keys; the user's idea: "hold home and use keys"]

### 9.2 The screen (240 × 240): the lattice page (2026-11-23; replaces 9.2's first plan and 9.3's crystal view)

The CRYSTAL page (ui/view.c): the selected track's **lattice** fills the screen behind everything, in its gem's two
colours, drawn in code with h1's anti-aliased primitives (app/h1, MIT) in shades of one ink and coloured through the
gem's palette. K2 sets its system (at OFF the gem's own), K3 its complexity (centre points, shapes round each point,
diagonals, a finer net), K4 its lines (split in colour: the whole lattice, AGE's points and shapes too, fringed by two copies, the gem's highlight left and bright right, further apart as IMPURITY rises, 4.6 px at the top; 2026-11-29, the user: the waves and specks were too busy; if it reads badly on the device, blur then static next); HEAT's bloom and fuzz gone with HEAT (2026-11-29, §1.5). Always (the user, 2026-11-29; HEAT's
until then, running along the lines): ten sparks drifting at random behind the lattice, each fading in and out over
3..5 s. Every note the track plays sends a ripple through it. Over it: the gem's icon (the user's Gemini
sheets, tools/gen_crystals.py), the preset's name large with the role's symbol under it in the track's colour (the
user, 2026-11-29: the gem's name on K1, the engine on PRESETS and TRACKS, no role word; CHORDS three stacked bars, BASS
a low bar, LEAD a note, DRUMS four pads), the chord large with the set and root;
the transport and tempo; four cards K1..K4 (§1.5: K1 the gem and n/9, K2 the pattern or OFF; K3, K4 the effect's
name and a per cent, OFF at 0); the pages. (The track's pattern, 16 steps and the playhead, was removed 2026-11-23,
the user: more room for the lattice; the cards sit just above the page bar.) **The cards on every page: one row of
four, K1..K4 left to right as the knobs** (the user, 2026-11-29; was two by two): each 56 x 36 from row 184 (as
PRESETS' were); its label "K2 PATTERN", or the name alone when that's too wide; the big word fitted (cap 9 down to 7,
then squeezed across to 0.68, h1's g_text_sx; then two lines at a space; a word with none, smaller). SEQ's roll and the
lattice get the rows freed (the roll 98 -> 136 high); the small line above the cards at row 170. Drawn a strip a frame (about
20 a second) so the keys are read between. Not measured on the device yet: its frame time and CPU.

**AGE's shapes, each gem its own** (the user, 2026-11-29: "only a couple of shapes"; were the system's polygon):
DIAMOND an eight-point star, then its spokes; BISMUTH stepped squares, then a wider stair; OBSIDIAN a ring, then
broken arcs; STIBNITE a fan of needles, then blades; TOURMALINE a triangle and its striation, then a hexagram; BLACK
OPAL a hexagon, then six flecks; PYRITE a square in a square, then a cube on its corner; AMETHYST GEODE a ring of teeth
pointing in, then a ring; CALCITE a rhomb, then its double image (view.c vw_motif). The splash shows IMPURITY's split
again (it moved out of vw_lattice and the splash lost it).

**After the first flash (the user, 2026-11-23):** the lattice drifted and jumped back (its offset wrapped by a screen
distance, not a lattice vector), the page felt laggy ("h1 feels MUCH smoother"), the knobs took too many turns. Now:
the lattice holds still and only what happens moves it (a note's ripple, small; HEAT's sparks); the page is redrawn
as h1 does, only the 8-row bands that changed, at most 96 rows a frame (a whole redraw over three frames), the
playhead and the transport marking their own rows; the head carries the role, the preset and the instrument; the page
bar the track (T1..T4) on the left and the tempo on the right (its colour the transport's). K2..K4 move 4 a detent, 8
when turned fast (detents under 40 ms apart): 0 to full in 32 detents, or about 16. A test build shows its numbers
under the head (full screens a second, the drawing's share of the time, the audio's CPU): VW_STATS in ui/view.c.

**Smoother, as h1 (the user, 2026-11-23):** the gem icons shrunk smoothly with a soft edge (16 levels, blended); IMPURITY
bends the lines into waves (half or a whole wave an edge, the ends kept) instead of jags, and no edge breaks; the
cards' outlines, the bars, K1's places and the pattern's cells and notes are anti-aliased ink in the gem's palette (the
panels darken the lattice's ink under them), the big words on the cards in h1's stroke font; the small labels stay
the bitmap font.

**Every page over the lattice (the user, 2026-11-23):** the selected track's lattice is the background of every page,
not only CRYSTAL's (ui/view.c draws them all). The head (the gem, the role, preset and instrument, the chord, the set and
root) and the page bar are CRYSTAL's on every page. The pages of four values (TRACK, TRACKS, SCALE) show
them as CRYSTAL's four cards, and above the cards a small line: the track's keys and octave, the next chord, BLE, the
CPU. TRACKS puts its four patterns in the open band; MIXER, the REC layer and a question are a panel over the lattice.
Where the open band shows the lattice, the notes ripple through it on every page. When a section's pages do not fit
the bar, they take the small font, and the tempo its number alone.

**The lattice moves with the music (the user, 2026-11-25):** every note of a chord sends its own ripple (six at once,
the newest kept; a DRUMS hit, every ratchet, flam and roll too, by its lane: the kick on the left), from where its
pitch sits across the open band, reaching 80 px (was 32) over about 0.8 s, fading out
at the band's top and bottom. As a ripple's ring passes, the lines **move**: pushed outward from the note by up to 5 px
(the run copies the still cache through the push, vw_copy; no rebuild) and lit to the gem's bright slot (VW_LIT 0.9),
thicker, a piece of a line at a time. The accent slot was what lit them before, and on OBSIDIAN (and TOURMALINE) it
is darker than the lines. The lattice's points rest in the lines' colour (ink 0.47, was 0.62), so the gem's other
colours come with the music. **No lattice behind the four cards** (a page with them: down to the cards' top, row 184; was 146):
the lattice's share of a build down ~33 %, a build ~25 % (host bench). A ripple's run costs about 3x what it did
(host bench, chords over a pattern); the frame budget holds it (a busy frame shows the ripple a frame later).

### 9.4 PRESETS (HOME's 5th page; after Yehnah's PRESETS page, in the lattice's look)

One list over every instrument's presets: NAME, TYPE (BASS, LEAD, PAD ..), ENGINE a row, seven rows round the track's
own sound (lifted, outlined), its place in the list top right ("125 OF 814"). The DRUMS track lists DRUM's kits only,
the others never a kit. **K1 TYPE** filters it (ALL, the types the track has A to Z, INIT last; a sound not of the type
gives way to the type's first); **K2 ENGINE** jumps to the next or previous engine, **K3 LETTER** to the next or
previous first letter, each loading the first sound it lands on; **K4 SORT** orders it by ENGINE (the engines A to Z,
each its INIT first, then A to Z), TYPE (the types A to Z, each A to Z) or A-Z, the sound kept. On this page **PRESET**
walks the list as filtered and sorted. No favourites yet; user presets are §9.4.1 (designed 2026-12-08, not built). The code: ui/presets.c
(the list, a merge sort, 4 KB of RAM), ui/view.c (its drawing).

#### 9.4.1 User presets (the user, 2026-12-08: designed, approved in outline, NOT BUILT)

**What it is.** A slot keeps a track's sound exactly as it is now, so it can be recalled on any track: the base preset
and every change made to it in EDIT, ENV, LFO and the ASSIST page, **and the gem setup** (gem, K2 pattern, AGE's and
IMPURITY's effects and their amounts; always stored). **Not** the mixer (level, pan, send), the arp, the role, octave
or key mode: those stay with the track.

**On the PRESETS page.** K1 TYPE's list is ALL, the types A to Z, **USER**, INIT (USER second last; shown even when empty
so SAVE is reachable). A user row: the base preset's name large, **"U4+7"** (slot 4, seven edits) where the type goes,
the engine in the engine column; the header's subtitle "USER SOUNDS", the position and "OF n". K2 ENGINE and K3 LETTER
jump as they do; **the list is in slot order**. **K4 is ACTION** in USER (not SORT): OFF (the default: a stray OCT+ does
nothing), SAVE NEW, REPLACE Un (when the track's sound came from slot n), DELETE. OCT+ does it; REPLACE and DELETE ask first
("REPLACE U4 WITH THIS SOUND?", OCT+ yes, OCT- no); SAVE NEW into free space doesn't. A small line above the cards says the
bytes left. No text entry: slots are named by number and the base preset.
**PRESET walks the user list and loads each**: the instrument, the base preset, the edits, the assist's floors, trim and
positions, and the gem setup (so auditioning changes the gem at each step; the picked bit is set). A sound the track's role
can't take (a kit on BASS, a mono sound on CHORDS) is refused with a toast, as ROLE does. Bank full: "BANK FULL: 40 B LEFT,
NEEDS 118" and nothing written.

**What a slot holds (only non-zero values are stored; BUILT 2026-12-08, song/userpre.c).** One entry in the bank:
[slot 1..64][payload length][payload]. The payload: instrument, preset, a **32-bit presence mask** (6 crystal fields and the
assist's 22 word positions; bit 0 gem, 1 K2 pattern, 2 AGE's effect, 3 IMPURITY's effect (its place in its own list 0 .. 14),
4 AGE's amount, 5 IMPURITY's amount, 6 + w word w's position), then **the edit list as a section keeps it** (n, then n x 4
bytes: the EDIT / ENV / LFO edits **and the assist's layer moves**, which ride in that list as the entries 0xF100 + j, §
"Sections keep the layer moves"), then one byte for each set bit in mask order. A clear bit loads as 0, which is right for
every field (gem 0 DIAMOND, pattern 0 OFF, AGE effect 0 DELAY, an amount 0, a position 0). The positions are stored as they
are (the assist's "standing" ones too: a fresh preset rests off 0 on some words), put back with synth_apos_set so they are
not worked out again. Recall checks every value (a bad bank is dropped whole at power-on; a slot the role can't take is
refused). A typical slot is about 28 B (JUNO PAD with ECHOEY, a gem setup); at most 203 B.

**Room, and why the bank is not in RAM.** One store object: **OBJ_SETTINGS, its record GLG2 -> GLG3** (the globals, a 16-bit
length, the bank), 64 slots at most, the sector's 3,840 B payload less the globals (3,822 B for the bank). **RAM is short**:
the device build must keep 8,192 B free and had 9,044 B, so a 3.8 KB copy cannot live there (measured: 5,204 B free, build
refused). The bank is read and written **through UNDO's buffer** (seq_scratch, as a section going in does; the user chose
this 2026-12-08), with a 256 B index in RAM (slot, instrument, preset, edits: what the page's rows show). So: loading,
saving or deleting a user preset **forgets UNDO** (the take's undo), a user preset is refused while a song plays (the stage
is in use), and the globals' autosave does the same when there are user presets (the record is written whole). With no user
presets nothing changes. No new sector: the pool has 26 objects and 2 spare (a second object would use one). `settings_t`
and the section format (SEC9) do not change; **old saves load**: GLG2 is accepted with an empty bank. The USB backup already
holds OBJ_SETTINGS. The bank is the instrument's own (like the globals): not part of a project or section. Tested:
tests/userpre.txt (a slot saved, loaded back on a fresh sound; numbers kept on delete; the role refusal; 64 at most; kept over
a power-off).
Risk: a slot stores the gem and effect numbers as today's list indices; reordering the lists would change what an old slot
means (a section has the same risk).

**Sections keep the assist's layer moves too (the user, 2026-12-08; BUILT the same day).** The assist's non-parameter
words (the part-effect floors DRIVE, CHORUS, DELAY, PHASER, PAN, WEAR, CRUSH, CRACKLE, WOBBLE, DOWNSMPL, the REVERB send,
and the VOLUME trim) change ly_floor, syn_send_pre and synth_trim directly (edit.c), not the edit list, and no section
kept them (confirmed by tests/lmoves.txt: ECHOEY +5 gave DELAY +60 and REVERB +60, a section saved and loaded back
gave 0). Now `synth_lmoves_get / _set` (synth.h, edit.c) read and put back each as a **difference from the sound as it
loaded** (a floor in 1/127, the send in steps, the volume in 1/32 octave; the base is taken at the end of synth_sound).
A section's edit list carries them as up to 6 extra entries (index 0xF100 + j, two moves to an entry, only the non-zero
ones), so **the section magic did NOT move (SEC9 stays) and old sections load** (no such entries: the moves stay 0).
SYN_EDIT_LIST = SYN_EDIT_MAX + 6 entries a list; the store-object assert counts the edits alone (SYN_EDIT_BYTES0) and
sec_save's TOO FULL covers the rest (the worst case, four full patterns and four full edit lists, was 16 B from the
limit; the UNDO-buffer assert holds with the extra). tests/lmoves.txt; basic.txt 0 failures, assist.txt 0 failures.

**The PRESETS page (BUILT 2026-12-08; ui/presets.c, view.c, play.c).** TYPE's USER is second last, before INIT (shown empty too);
arriving at it loads nothing. User rows are in slot order: the base preset's name, "U4+7" (slot 4, seven edits; "U4" with
none) where the type goes, its engine. The subtitle reads "USER SOUNDS  3784 B LEFT" (the bytes left sit there, not above
the cards: the rows leave no room). K4 is ACTION: OFF, SAVE NEW, REPLACE, DELETE (the last two only with a user sound in the
bank, on the slot at the cursor); OCT+ does it; REPLACE and DELETE ask ("REPLACE U4 WITH THIS SOUND?", "DELETE U4?": OCT+ yes,
OCT- no); the ACTION goes back to OFF after any answer. Bank full: "NEEDS n B, m LEFT" or "64 SOUNDS". A slot the role cannot
take (a kit on BASS) is shown but refused when loaded, with a word; a song playing refuses too (the stage is in use). PRESET
walks the slots and loads each. The page's bug found on the way (2026-12-08): a TYPE filter the sound was not of (the sound
changed on another page) kept the sound among rows of another type, with the wrong count and K4 jumping; such a filter now
goes back to ALL (pr_sync; tests/presets_sync.txt). Tests: tests/userpre.txt (the bank), tests/userpre_page.txt (the page).
**Flash:** the app slot (0x8DFBC, 581,564 B) had 348 B free before this; the non-synth code is now built at -Oz (app/fm1.toml
unity_opt = "z"; the synth, plate and gfx stay -O2): the image 561 KB, 20 KB free. The audio's hot functions (part_block,
lay_block, the engines' renders ...) come out byte for byte the same; what got slower is the UI (vw_*, input), the input scan
and the timer IRQ, control changes: check LOAD and the screen's smoothness on the device.

**Build order.** (1) the host test for the gap (DONE: tests/lmoves.txt); (2) sections keep the floors and trim (DONE
2026-12-08); (3) the GLG3 bank (DONE: tests/userpre.txt); (4) the PRESETS page (DONE: tests/userpre_page.txt).

### 9.2a The screen's first plan (RETIRED 2026-11-23)

- Top: the chord set, the current chord's name (large: what the bass and lead are following).
- Middle: the crystal view.
- Bottom: the selected track's role, instrument and preset, its crystal (in its colour) and its four controls as small
  bars; turning one shows its name, the crystal's flavour word and a word for its value for a second
  (`HEAT · fire 100  blazing`).

### 9.3 The crystal view

A hex grid (~6 px cells, about 40 × 33, a byte a cell) where each track grows its own crystal **in its crystal's look**
from a point its seed chooses. **Every note played adds cells** at that crystal's edge as it sounds (velocity = the
flash), so playing visibly grows the picture.

| crystal | its look |
| --- | --- |
| QUARTZ | clear white facets, sharp light |
| OBSIDIAN | black glass, red glow in the cracks; conchoidal strain cracks |
| AMBER | honey gold, small dark inclusions drifting |
| JADE | soft green, translucent, smooth rounded growth |
| MOONSTONE | blue-white sheen moving across the cells (adularescence) |
| SUNSTONE | orange with copper glints flashing on new notes |
| STAR SAPPHIRE | deep blue; six-rayed stars on accented notes (asterism) |
| BISMUTH | rainbow oxide colours; stepped hopper growth |

- LATTICE: the growth's symmetry (CUBIC 4-fold, HEXAGONAL 6-fold, ... TRICLINIC none).
- PURITY: faceted (boundary cells with most neighbours first) or dendritic (fewest first), with specks.
- AGE: older cells deeper and calmer.
- Strain and stress: cracks at grain boundaries, healed when the chords come home.
- When full, the oldest edge cells melt back, so it never freezes.

Only changed cells are redrawn; ~1.3 KB of RAM.

---

## 10. Where it lives

- app/crystal/: `rng.c`, `tiers.c` (the scale, the tiers, the key maps), `controls.c` (hidden values),
  `crystal.c` (the eight crystals' routes, the fallbacks, the verb vector; replaces step 2's `character.c`),
  `gen.c` (the parts), `gen_tables` (the genres, in the resource region), `form.c` (the sections), `budget.c`.
- app/inst/ (new): per instrument its verb mapping (`{parameter, reach, curve}` per verb) and its presets' suggested
  crystals; HYBRID's macro tags.
- app/synth/: the engines. Ported ones copied from Yehnah under app/yh's rules (copy, don't rewrite; adapt in
  yh_compat.h); the new PIANO, E.PIANO and BASS in C from the prototypes, their tables built by tools/instruments/.
- app/seq/: the sequencer after Yehnah's. app/ui/: `play.c`, `track.c` (the TRACK page), `view.c`, the key LEDs.
- app/song/: `song.c`, projects, sections and the arrangement (§4.1), after Yehnah's song_chain.c, song_main.c and
  song_play.c.

**Flash** (measured 2026-11-22): CHRYSALITH's code is 198 KB now, in an app slot with ~375 KB free; Yehnah's whole
firmware, every engine with its presets, its UI and sequencer, is 560 KB of code. Its engines with their presets come
to roughly 150-230 KB (FMINI ~16, HYBRID ~19, GUITAR ~17, VECTOR ~13, TERRAIN ~10, KALIMBA + MODAL ~10, DRUM-X ~9,
WHEEL ~7, PLAITS ~6, ANIMAL ~6, JUNO ~5, the rest 1-3 each, plus shared DSP), the new three ~15 KB, sample data ~76 KB
(SMPL 49, PIANO 14, BASS 12). The samples (and the fonts, if needed) go in the resource region (~276 KB, fm1-base
`resources = FILE`, as Yehnah's res.c), so everything fits with room; HORTATOR (~85 KB) comes last if the room stays.

Checked by ear (tools/shootout renders) and by the host tests.

## 11. Best guesses to refine by playing

The user chose (2026-11-22) to build on best guesses for these and give feedback after playing:

1. The verbs' parameters and reaches per instrument (§1.2); HYBRID's macro tags; the other engines' verbs.
2. The eight crystals' routes and amounts (§1.3); the override table.
3. The power-on tracks (§2); the drum key layout (§2.3).
4. Yehnah's step-editing pages and sections left out at first (§4).
5. The pages' contents (§9.1; the layout itself is the user's: Yehnah's).

Agreed: the instruments (§1.1, by ear), every Yehnah engine and its presets ported, crystals per track deciding what
the controls do from the mineral's habit / structure / chemistry / response (§1.3), roles per track with at most one
DRUMS and the kit on it (§2), a role change clearing a recorded track after asking, no project-wide stone, Yehnah's
HARP layout for CHORDS (§2.1), WHITE as the default key mode (§2.2), REC and PLAY as in Yehnah (§4).

## 12. Build order

1. **The playable core** (done): the synth's new calls; the sequencer; CHORDS with the HARP layout; the tiers and
   WHITE / LIGHT / GUIDE; the key LEDs; a plain play page. FM6 sounds only.
2. **The four controls and the stones** (done, 96cfa09: a checkpoint; its project-wide stones go in step 3).
3. **The track model** (done): a role, instrument and crystal per track; the verbs, the fallbacks and the eight crystals with
   FM6 as the first instrument (it has every verb); the TRACK, SCALE and SPACE pages; the stone removed. Renders: one
   FM6 preset with each control swept under each crystal.
4. **DRUM** ported (SMPL, DRUM-X, LCD-4) and the DRUMS role (done in the host simulator; on the device: both cores
   (mc_split, fm1-base's second core not yet built in) and the budget measured).
5. **The layers** (§1.4, the user's change): the cheap set done (the host simulator and a device build; not played on the
   device): synth/layers.c (WOW SAT WEAR DUST CRUSH MUFFLE CHORUS SWAY DRIVE ECHO, per part between the voices and the
   mix, stereo from CHORUS on), crystal.c's routes onto them with each crystal's four from the sketch, the sound verbs
   and the instruments' maps retired (instruments are an engine and its presets). Then resonator, shimmer, grains,
   freeze, measured on the device.
6. **The new three** in C from the prototypes: PIANO, E.PIANO, BASS (built, build 24; DROPPED 2026-11-23, the user: not
   into the sampled sound; in git: 15558b8, its tools/instruments/ with it).
7. **The ports**, every Yehnah engine and its presets as they are (with Yehnah's voice layer and arp first), the most
   played first: FMINI, JUNO, STRINGS, GUITAR, KALIMBA + MODAL, HYBRID (its tags), WHEEL;
   then the rest of Yehnah's engines; HORTATOR if the room stays.
8. **The crystal view**, each crystal its look.
9. **The GEN page** (§6), in order: the resource region and the tables; DRUMS and BASS; CHORDS (both sources);
   LEAD and the arp; the sounds (the preset only); FORM; the page (done in the host simulator, 2026-11-24). Renders
   at each step. Removed 2026-11-25 (the user); the resource region stays, for SMPL's samples.

Each instrument lands with a render set (each crystal's four controls, tools/renders/layers.py) for the user's ear, and each step ends with a device build for the user to play.
