# CHRYSALITH: User Manual

CHRYSALITH is a four-track instrument for the M-VAVE FM-1. Every track has a **role**, an **instrument** and a **gem**.
You play the selected track on the 27 keys, record it, and shape it with four knobs. This manual goes page by page. The
pictures are the host simulator's own screens (`./build.sh --host`), not mock-ups.

This is a development version. Nothing here says a sound is good: much of it has not been listened to, and the device
build has not been run on hardware since the ASSIST and GLO pages were redesigned. If something differs on your unit, please
report it.

![The CRYSTAL page: the selected track's lattice, its four knobs, the page names](img/home-crystal.png)

## Contents

1. [Quick start](#1-quick-start)
2. [The panel](#2-the-panel)
3. [Pages and navigation](#3-pages-and-navigation)
4. [HOME](#4-home)
5. [Tracks, roles and the keys](#5-tracks-roles-and-the-keys)
6. [Gems, AGE and IMPURITY](#6-gems-age-and-impurity)
7. [Engines and EDIT, ENV and LFO](#7-engines-and-edit-env-and-lfo)
8. [Drums](#8-drums)
9. [The sequencer](#9-the-sequencer)
10. [SCALE and ARP](#10-scale-and-arp)
11. [Songs: SAVE](#11-songs-save)
12. [The layers](#12-the-layers)
13. [GLO](#13-glo)
14. [MIDI and Bluetooth](#14-midi-and-bluetooth)
15. [Troubleshooting](#15-troubleshooting)

---

## 1. Quick start

### Install

This is custom firmware, at your own risk. The quickest way is the browser installer at
<https://mello-d.github.io/chrysalith/install/> (Chrome or Edge): connect the FM-1 by USB and follow the page. To install
your own build instead, make it with [BUILDING.md](../BUILDING.md), then either:

- run `./install.sh`, open <http://localhost:8001/install/> in Chrome or Edge, connect the FM-1 by USB and install; or
- run `python3 base/tools/fm1_install.py app/build/chrysalith.fwsc` (it needs `mido` and `python-rtmidi`).

If the FM-1 will not start, hold **REC** while switching it on for update mode.

### Your first sound

1. Switch on. The CRYSTAL page opens on track 1.
2. Press keys. Track 1 is a CHORDS track: the lowest twelve keys are chords, the white keys above strum the last chord.
3. Turn **ALGO** to move to track 2 (BASS) or 3 (LEAD) and play again: now the keys only offer notes that fit the chord
   you last played.
4. Turn **PRESET** to walk the track's sounds, or open PRESETS (turn **SELECT** once) to filter them.
5. Back on CRYSTAL, turn **K3** (AGE) and **K4** (IMPURITY): the sound moves and gets dirtier, and the lattice follows.

### Your first recording and save

1. Press **PLAY**, then **REC**, and play. REC is lit while it records; tap it again to stop. Press PLAY again to stop.
2. Turn **ALGO** to another track, press REC again, and play a second part over the first.
3. Press **SAVE**, turn **K4** until it says SAVE (or use the REC layer's section keys, §12) and press **OCT+**.
4. The music starts from its defaults at every power-on; load a saved section to get it back (§11).

---

## 2. The panel

### Encoders and knobs

| Control | What it does |
| --- | --- |
| **SELECT** | walks the pages of the section you are in (round); on EDIT, ENV and LFO, the page groups; GLO and ARP have one page, so it does nothing there |
| **ALGO** | picks the selected track (1 to 4) |
| **PRESET** | walks the selected track's presets, on into the next engine's |
| **K1 to K4** | the page's four values; their names are on the cards at the bottom of the screen |

### Buttons

| Button | What it does |
| --- | --- |
| **HOME** | the HOME pages (§4). Held: the HOME layer (§12) |
| **SEL** | SCALE (§10) |
| **GLO** | the global settings (§13) |
| **ARP** | the arpeggiator (§10) |
| **SAVE** | PROJECT, ARRANGE, TRIM (§11) |
| **EDIT**, **ENV**, **LFO** | the sound's own settings (§7) |
| **SEQ** | STEP, NOTE, SPICE, IDEA (§9). Held: the clear tools |
| **FX** | held: choose AGE's and IMPURITY's effect on the CRYSTAL page (§6) |
| **PLAY**, **REC** | transport and recording (§9). REC held: the REC layer |
| **OCT-**, **OCT+** | the octave, and "no" / "yes" to a question and to keeping or undoing a change on some pages |

A button's page opens when you tap it; tapping the same button again returns to HOME's page.

### The keys

The 27 keys (F3 to G5) play the selected track, laid out by its role (§5). They are velocity sensitive, and a held key
can be pressed harder; GLO > KEYS sets the velocity curve or a fixed velocity.

---

## 3. Pages and navigation

The screen is 240 × 240. At the top: the track's gem, its name, its preset, the role and the tempo. Under it, the **page
names** of the section you are in, the one shown lit. At the bottom, the **cards** for K1 to K4: each shows its name and
its value.

| Section (button) | Pages (SELECT walks them) |
| --- | --- |
| HOME | CRYSTAL, PRESETS, TRACKS, MIXER, ASSIST |
| SEL | SCALE |
| GLO | TIME, SPACE, KEYS, PLAY, CPU |
| ARP | ARP, FEEL |
| SAVE | PROJECT, ARRANGE, TRIM |
| EDIT, ENV, LFO | the engine's own rows (they differ by engine, §7) |
| SEQ | STEP, NOTE, SPICE, IDEA |

EDIT, ENV and LFO are a grid with the page tabs along the top: SELECT the page group, K1 the row, K2 the column, K3 the value. GLO and ARP are the same: K1 the row, K2 along it, K3 the value.

---

## 4. HOME

HOME opens on **CRYSTAL**. SELECT walks the five pages.

### CRYSTAL

![CRYSTAL: the lattice, and the cards GEM, PATTERN, AGE and IMPURITY](img/home-crystal.png)

The selected track's lattice fills the screen behind everything, drawn in the gem's two colours. Each note the track
plays sends a ripple across it. The four cards:

| Knob | Does |
| --- | --- |
| **K1 GEM** | one of nine gems (§6) |
| **K2 PATTERN** | the lattice's system: at OFF the gem's own, then a pattern from the list (the picture changes; the sound does not) |
| **K3 AGE** | AGE's effect and how much of it (0 to 127) |
| **K4 IMPURITY** | IMPURITY's effect and how much of it |

At 0 the preset plays exactly as designed. The same track and sound with both knobs at 0, with AGE turned up and with
IMPURITY turned up:

<table>
<tr>
<td align="center"><img src="img/crystal-plain.png" width="240" alt="CRYSTAL with AGE and IMPURITY at 0"><br><sub>both at 0</sub></td>
<td align="center"><img src="img/crystal-age.png" width="240" alt="CRYSTAL with AGE turned up"><br><sub>AGE turned up</sub></td>
<td align="center"><img src="img/crystal-impurity.png" width="240" alt="CRYSTAL with IMPURITY turned up"><br><sub>IMPURITY turned up</sub></td>
</tr>
</table>

The lattice changes with the knobs: PATTERN picks the system, AGE adds
points and shapes to the net, IMPURITY splits its colour.

<table>
<tr>
<td align="center"><img src="img/lattice-quasi.png" width="240" alt="A quasicrystal lattice"><br><sub>quasicrystal</sub></td>
<td align="center"><img src="img/lattice-dendritic.png" width="240" alt="A dendritic lattice"><br><sub>dendritic</sub></td>
<td align="center"><img src="img/lattice-twinned.png" width="240" alt="A twinned lattice"><br><sub>twinned</sub></td>
</tr>
</table>

### PRESETS

![PRESETS](img/home-presets.png)

One list over every engine, showing each preset's name, type and engine, with the total ("of 1006"). The list
moves as you turn PRESET.

| Knob | Does |
| --- | --- |
| **K1 TYPE** | filters by sound type (ALL, BASS, LEAD, PAD ...); on a LEAD or BASS track kits are left out |
| **K2 ENGINE** | jumps to an engine and loads its first preset |
| **K3 LETTER** | jumps to a letter and loads |
| **K4 SORT** | ENGINE, TYPE or A-Z; the sound stays |

At the end of the list are your **user presets**. A user preset keeps the track's engine and preset, its edits, the
ASSIST's moves and its gem set-up. On the USER view K4 chooses an action (SAVE NEW, REPLACE, DELETE) and **OCT+** does
it; deleting and replacing ask first.

### TRACKS

![TRACKS](img/home-tracks.png)

A row for each track: its role symbol and number, preset and engine, length, and mute or level. Under each row, its
pattern with the playhead.

| Knob | Does |
| --- | --- |
| **K1 ROLE** | CHORDS, BASS, LEAD, DRUMS, GUITAR. A second DRUMS is refused (`DRUMS IS TRACK 4`); a role change on a recorded track asks first (OCT+ yes) and clears the track |
| **K2 MUTE** | OFF, SOLO or MUTE |
| **K3 LENGTH** | the pattern's length in steps (64 to start, 128 at most) |
| **K4 TEMPO** | the project's tempo |

### MIXER

![MIXER](img/home-mixer.png)

A strip for each track in its gem's colours: the gem's icon, the level as a column (0 dB marked), the SPACE send beside
it, the pan as a dot on a line, and MUTE / SOLO. A solo dims the silenced tracks.

| Knob | Does |
| --- | --- |
| **K1 LEVEL** | the selected track's level, in dB |
| **K2 PAN** | a balance, L to R |
| **K3 MUTE** | OFF, SOLO, MUTE |
| **K4 SPACE** | its send to the reverb |

### ASSIST

![ASSIST](img/home-assist.png)

The sound assistant is a simpler way to get the sound you want: instead of hunting through an engine's parameters, you scroll
a row of words and turn up how much of each you want. It is one row of 22 words (BRIGHT, GRITTY, THICK, PUNCHY, TIGHT, FAT, SMOOTH, CRISP, ALIVE, SHINY, WIDE,
FULL, BITING, WORN, DUSTY, LOFI, ECHOEY, SPACEY, DETUNE, WOBBLY, TINNY, BOXY). Three are lit at a time, and each lit
word has its own card with a short description and an amount from -10 to +10.

| Control | Does |
| --- | --- |
| **K1** | scrolls the row |
| **K2, K3, K4** | the amounts of the three lit words; you hear each change as you make it |
| **OCT+** | keeps the sound |
| **OCT-** | puts the kept sound back |

Each word moves several of the engine's parameters, by tables made for each engine
(`tools/assistant/words.json`, turned into code by `tools/gen_assist.py`). A step moves a parameter a tenth of its
range, and +10 and -10 stop at the limits. A kept position stays with its word. A new sound on the track resets the
words, and a section keeps the moves.

---

## 5. Tracks, roles and the keys

The role sets what the keys do and what the lights show whenever its track is selected. Any mix of roles is allowed
except **one DRUMS at most**. The roles are made to work together: the CHORDS track sets the chord, and BASS and LEAD
follow it, so a song comes together without you choosing every note.

| Role | The keys |
| --- | --- |
| **CHORDS** | Yehnah's HARP layout (below) |
| **BASS** | only notes that fit the chord now playing |
| **LEAD** | only notes that fit the chord now playing |
| **DRUMS** | the kit's eight sounds (§8) |
| **GUITAR** | a chord played as a six-string guitar voices it, with a strum |

![SCALE: the chord set, the root and the keys mode](img/scale.png)

### CHORDS

| Keys | Job |
| --- | --- |
| F3 to E4 (the lowest 12, black keys included) | the set's 12 chords |
| F4 G4 A4 B4 C5 D5 E5 F5 G5 (white) | the **plate**: the last chord's notes, one a key, to strum |
| G#4, A#4 | octave bend down and up while held |
| C#5, D#5 | whole-tone bend down and up while held |
| F#5 | latch |

The **set** and the **root** come from the SCALE page (§10). A chord is stored as a chord ID, so changing the set
afterwards moves what was recorded.

### BASS and LEAD

The **current chord** is the last chord any CHORDS track struck, live or played back. Before any chord it is the
set's first chord. At each chord change the 12 notes are sorted into tiers (chord tones first, tensions and passing
notes next, the rest avoided). The **KEYS** setting on SCALE chooses what the keys do with them:

- **WHITE** (the default): the left eight white keys play tier 1 (chord tones), the right eight tiers 1 and 2 together,
  and the black keys the passing notes.
- **LIGHT**: a normal chromatic keyboard, every key sounds. The lights teach: bright for tier 1, mid for tier 2, dim
  for tier 3.
- **GUIDE**: as LIGHT, but an unlit key plays the nearest lit note.

**BASE** (SCALE's K4) moves the part's lowest note, and OCT-/OCT+ move the keys by octaves. When the chords are playing
back, the map changes a 1/16 early, so a bass note played on the downbeat gets the new chord's notes.

**GLO > PLAY > MODE: KEYS** turns every pitched track into a plain chromatic keyboard from F, with no chord following;
CHORD (the default) is everything above.

---

## 6. Gems, AGE and IMPURITY

A gem has a lattice, two colours and its own **timing**. The timing is both the effect's own time (a delay's echo, a
chorus's speed) and the grid that AGE's movement runs on. Picking a gem loads its two default effects; the amounts stay
where they are.

| Gem | Lattice | Timing | Default AGE / IMPURITY |
| --- | --- | --- | --- |
| DIAMOND | cubic | 1/16 | DELAY / OVERDRIVE |
| BISMUTH | trigonal | dotted 1/8 | GRANULAR / DOWNSAMPLE |
| OBSIDIAN | none (glass) | free, off the tempo | PHASER / BITCRUSH |
| STIBNITE | orthorhombic | 1/32 | RESONATOR / RING MOD |
| TOURMALINE | trigonal | 1/4 | VOICING / AMP |
| BLACK OPAL | hexagonal | 1/8 triplet | SHIMMER / CASSETTE |
| PYRITE | cubic | 1/8 | HARMONY / TAPE SATURATION |
| AMETHYST GEODE | trigonal | 1/2 | OCTAVE / OLD PHONE |
| CALCITE | trigonal | 1/8, and a second a 1/16 later | CHORUS / VINYL |

### What each gem does to the sound

The gem never changes a note and never touches the preset itself. It decides **how AGE and IMPURITY act**: when the AGE
effect moves, where the IMPURITY dirt lands, and what character the effect has (bright or dark, wide or narrow, gritty
or clean, steady or loose). The shaping grows with the knob: turned low you mostly hear the plain effect, turned high
you hear the gem's own idea. Hold FX and turn K1 to swap gems while keeping the effects and amounts, to hear what each
gem makes of the same setting.

| Gem | AGE: how the effect moves | IMPURITY: where the dirt lands | Character it gives the effects |
| --- | --- | --- | --- |
| DIAMOND | A short glint on every 1/16, strongest at the start of the note | On the highs: the higher the note, the more; left and right each get their own amount on each 1/16 | Brightest and cleanest; wide; steady, in steps |
| BISMUTH | Four stairs through each note, one every dotted 1/8 (three against four) | On higher notes, held to four levels that change on the dotted 1/8s | Bright, gritty and heavy; fairly steady, in steps |
| OBSIDIAN | Drifts freely on no grid, smooth and chaotic | Plain effect up to 60 % of the knob; above that a new random level every 40 to 90 ms, wilder to the top | Dark, gritty and loose; smooth, unpredictable |
| STIBNITE | Only at the start of each note, falling back in about 80 ms | Short trains of three 1/64 jabs, about one a beat | Bright, fairly loose; fast timing (1/32); smooth |
| TOURMALINE | Builds over two beats while a note is held, falls back on release | Set by the velocity of the hit | Wide and clean; steady, in steps |
| BLACK OPAL | A pulse on every 1/8 triplet | Six patches a bar, each its own level | Fairly bright and wide; the loosest; smooth |
| PYRITE | Switches hard on and off on the 1/8s | Odd and even notes by turns, strong then faint | Bright, gritty and heavy; hard steps |
| AMETHYST GEODE | Low while a note is held, then swells over the tail and is full a 1/2 after release | A narrow ringing band at the chord's root, the rest left cleaner | Mellow and narrow; slow timing (1/2); steady, smooth |
| CALCITE | Every move on the 1/8s repeated a 1/16 later at half strength | Left and right differently: one side the knob's dirt, the other the later, quieter image | Wide, fairly loose; double-imaged; steps |

The gem's timing is also the time of the effects that have one: DELAY's echo (DIAMOND a 1/16 slap, AMETHYST GEODE a 1/2
echo, OBSIDIAN free), CHORUS and PHASER speed, the spacing of NOTE REPEATS, and the spread of STRUM. Past half the
knob the effect also moves nearer its edge, more so on the loose gems (BLACK OPAL, OBSIDIAN, STIBNITE, CALCITE) than on the
steady ones (DIAMOND, TOURMALINE, PYRITE).

### The effects

**AGE** is how the sound moves; **IMPURITY** is where the dirt lands. Each chooses from its own list:

| AGE (14) | IMPURITY (15) |
| --- | --- |
| DELAY, SHIMMER, PLAY OF COLOUR, GRANULAR, RESONATOR, CHORUS, PHASER, AUTO-PAN, HARMONY, VOICING, OCTAVE, NOTE REPEATS, NOTE SCATTER, STRUM | TAPE SATURATION, CASSETTE, VINYL, TAPE STOP, BITCRUSH, DOWNSAMPLE, AM RADIO, OLD PHONE, LOW-PASS, OVERDRIVE, AMP, SPUTTER FUZZ, RING MOD, PITCH WOBBLE, LOOSE TIMING |

Each knob chooses only from its own list, so one effect cannot sit on both. The heavy effects (SHIMMER, PLAY OF COLOUR,
GRANULAR, RESONATOR) are all on AGE, so a track has at most one.

![FX held: the cards show AGE's and IMPURITY's effect](img/fx-held.png)

### Choosing the effects: FX held

Hold **FX** and turn **K3** to change AGE's effect, **K4** for IMPURITY's, on the CRYSTAL page (on other pages K3 and K4 keep their own jobs), a detent an effect. While FX is
held, **K1** changes only the gem (the pattern and amounts stay), so you can hear what each gem makes of the same
setting. Tapping FX alone does nothing. The keys play as usual while FX is down.

### Seeds

Each track has a **seed**, which fixes every die of that track: the generated patterns, its humanise, echoes, grains
and the crystal's picture. Dice are fixed when the seed is, and the knobs only move thresholds, so turning a knob is
continuous and reversible. A section keeps the seeds.

---

## 7. Engines and EDIT, ENV and LFO

Any engine can go on any pitched track. **23 engines**, 1,018 presets in all (the README lists each engine's count).
PRESET walks the selected track's engine, then on into the next.

**EDIT**, **ENV** and **LFO** open the engine's own settings, as a grid of cards, four rows shown at a time. Along the top are the **page tabs**: four names, each over a column of cards, the lit page filled; a small arrow in the first or last tab and a bar under them show there are more pages. **SELECT** moves from group to group (round);
**K1** moves down the rows, **K2** along the row and **K3** changes the lit card (K4 does nothing). An edited value shows in the gem's colour, and the head says how many edits ("2 EDITS",
or "AS THE PRESET").

![EDIT: the sound's settings](img/edit-sound.png)

![ENV](img/edit-env.png) ![LFO](img/edit-lfo.png)

An edit is **kept over the preset**: turning PRESET keeps them, putting them back over the new preset. Another engine
drops the engine's own edits and keeps the shared ones. A section keeps up to 24 edits a track; past that the screen says
"EDITS FULL / HOLD HOME TO RESET". Hold HOME for the reset keys (§12).

### What the pages hold

The pages depend on the engine, and the host simulator lists them (`pages T` in a test script). The DIGITAL engine on a
CHORDS track gives:

| Section | Pages (name: the settings in its rows) |
| --- | --- |
| EDIT | RATIOS (ALG R2 R3 R4); LEVELS; MOD (IDX MDEC FB WAV); FILTER (TYPE CUT RES VEL>F SLOPE DRIVE); VOICE (VOICE PRIO ALLOC DETUNE GLIDE MODE KEY>F DRIFT VINTG); OSC +; EQ (LOW MID HIGH MID F); COMP (RATIO THRESH ATTACK RELEASE MAKEUP); FLANGER; UNISON; FX ORDER |
| ENV | ENV 1 (ATK DEC SUS REL DELAY HOLD VEL A-CURVE D-CURVE LOOP, and the targets FILTER PITCH SHAPE); ENV 2; ENV 3; CURVE 1 to 3 |
| LFO | LFO 1 to 4 (RATE WAVE PHASE FADE SKEW POLAR SMOOTH RETRIG MODE START END RANDOM DEPTH); TARGETS (AMP PITCH FILTER SHAPE); CURVE 1 to 4; MOD 1-2 to 7-8 (SRC DEST AMT); MSEQ (LEN DIV SLEW); STEPS 1-8, 9-16 |

FM6 adds its operator rows (OPERATOR, OPERATOR 2, OP ENV, with OP and STAGE as choices). On FM6 the ENV page shows only ENV 1's ATK, DEC and REL (its operators have their own envelopes), and no CURVE 1. A kit has its own pages (§8).

The part effects, the arpeggiator, the level trim and the mod wheel's target are left out of EDIT: CHRYSALITH's own
layers and the ARP page do those jobs.

### ALLOY, the build-your-own engine

ALLOY is a list of **eight slots**, run in order, with two buses (A and B) added together at the end. Each slot is one
module. Nothing is a preset: you build the sound, or let RANDOM build one.

**A slot holds** a MODULE, a ROUTE, an AMOUNT (a level for a source, the main control for a processor) and up to four
settings for that module. ROUTE puts the slot on bus A or B, and for a source says how it joins what is already there:
**ADD** (mix), **MULT** (ring: it multiplies the bus) or **> FM** (it bends the phase of the next basic source).

| Kind | Modules |
| --- | --- |
| Sources | SAWS (up to seven, five by default; SPREAD, SIDES, DRIFT), SAW, SQUARE, TRI, SINE, TABLE (POS, WARP mode and amount: BEND, MIRROR, SYNC, WRAP, ASYM, PWM, FM, RIPPLE; BANK, UNISON (1, 2, 3 or 5 voices) and DETUNE, CURVE: the position's response, LIN EXP LOG S), FM (INDEX, RATIO, FEEDBACK), PULSE (WIDTH), SYNC (hard sync, RATIO 1 to 8 times the note, or with SLAVE BELOW 1 down to a quarter), NOISE (COLOR), VPS (a sine read through a bent phase, as the VPS engine: D the bend's place, V its height in cycles (a high V is a formant at V times the note, as a hard sync or a vowel sweep), V ENV the note's envelope on V), ENS (three saws whose pitch two slow LFOs move, 120 degrees apart: a string machine's ensemble; DEPTH, RATE, COLOR toward a square), MULTI (a mix of saw, triangle and pulse in one slot: WIDTH of the pulse, WAVES = SAW, TRI, SAW+T, PULSE, SAW+P, TRI+P or ALL, BALANCE = the first wave (the saw, else the triangle) softer below the middle and the second (the pulse, else the triangle) softer above it, the level kept; one level, one tuning and one route for the mix, and about a third cheaper than the same waves in separate slots; for a wave of its own level, tuning or bus, use separate SAW, TRI and PULSE slots) |
| Processors | FILTER (RES, KEY, MODE LP/BP/HP/NOTCH), LADDER (24 dB, RES, KEY), HIPASS (SLOPE 12 or 6 dB, BOOST: a bass lift at the corner, RANGE: AMOUNT tops out at 2, 4, 8 or 16 times the note), DRIVE (SOFT: a rounder knee, fewer harmonics), FOLD, TUBE (BIAS, SOFT/HARD), CRUSH (bits, RATE), FORMANT (VOWEL A E I O U, RES, SHIFT), PHASER (MIX, RATE, DEPTH, CENTER, FDBK: four all-passes swept by an LFO) |

Every source also has a **TUNE** row: SEMI (-12 to +12 semitones off the note), FINE (-50 to +50 cents) and RESET (FREE: the phase starts at random; KEY: every note starts the source at the same phase, for a punchy start). Two sources a few cents apart, or a fifth apart, make a unison or a chord from any wave. A stack of SAWS also has a **WAVE** setting: SAW, SQUARE, TRI or SINE, so the same spread, sides and drift work on other waves (at the same RMS as the saw).

**EDIT, ENV and LFO pages are a grid** (every engine): rows of up to four cards, four rows on the screen at once, and a small label over each card, with the page tabs along the top. **SELECT** walks the pages (round; the tabs scroll to keep the lit one in view), **K1** moves the lit row (it wraps; the window moves only when the lit row reaches its edge), **K2** moves along the row and stops at its ends, **K3** changes the lit card, K4 does nothing. A card the row does not have is crossed out. HOLD HOME: K3 resets the lit card, the page key resets the row. **Press EDIT, ENV or LFO again** to go to the next group of pages, as SELECT does; the HOME button is the way out. A group of more than four settings is cut into rows of four or fewer, shared out evenly. **ALLOY's EDIT opens on the SLOTS grid.** Four of the eight slots are on the screen at a time, each a row of four settings under a small label: MODULE, ROUTE, AMOUNT, S1 to S4, then the TUNE settings (SEMI, FINE, SYNC, WAVE or BANK), eleven in all; **K2 moves along them** (the row slides), **K3 changes the lit one**, **K1 moves from slot to slot** and wraps round (the slot number and the lit setting's label are pink). The page tabs run along the top as on every engine, and **SELECT** walks them. A setting a slot has no use for is a card with an **X** through it, and K2 skips it. On the left a green dot is a source and a yellow square a processor, drawn on the lane of the bus it is on (A blue, B orange). **A processor with nothing before it on its bus does nothing, so its four cards are red.** The groups are SLOTS, MOD TO, **PART** (the settings for the whole part: FILTER, VOICE, OSC +, EQ, COMP, FLANGER, UNISON, FX ORDER), then RANDOM, which is always last, then back to SLOTS. With HOME held, K3 resets the lit setting and the page key resets the whole slot.

On ALLOY, SELECT walks the groups SLOTS, MOD TO, PART and RANDOM, as it does on every engine.

**The RANDOM page** (ALLOY's last page group, after SLOTS, MOD TO and PART) is three rows of four: **TYPE, MOVE, MODE, AMOUNT** (what is turned most), then ROLL, WEIGHT, SIZE, VOICES, then SEED, SEED 2, COST, LEFT. **MOVE** (ANY, DRIFT, WAH, SWELL, PITCH, TREM, WIDE, MORPH, GRIT, STEPS) asks a roll for a kind of motion: its LFO and envelope routes, rates and shapes (WAH and SWELL also start the low-pass closed; MORPH makes sure a source can morph), over whatever the roll builds; ANY leaves the motion to the roll as before. **AMOUNT** says how much of it: ANY draws a different amount with each roll, 0 is none (a roll as ANY), 8 the usual depth, 13 and up the deepest; with MOVE at ANY it does nothing. Both take effect at the next roll or SEED turn. **WEIGHT** (MID, LITE, HEAVY) says how much of the allowance a roll may spend on one voice: MID is the type's own (one voice's worth for a mono type, half for a poly one), LITE builds a light sound for three voices, HEAVY the richest sound it can make for one. **MODE** (AUTO, MONO, POLY) overrides the type's mono or poly; AUTO leaves it to the type. Both take effect at the next roll or SEED turn. **TYPE** (ANY, BASS, LEAD, PAD, KEYS, PLUCK, FX, ARP) says what a roll may build: its sources and processors, the amp envelope, mono or poly and the VOICES it draws (a bass one or two, a pad two to four). ANY is the whole range, as before. ANY draws an envelope of its own, so a roll is not always an instant attack. A rich roll keeps its sources and holds fewer voices, instead of being cut to a plain saw. **Turn ROLL either way** and the part builds a new random sound: a fresh seed (1 to 9999), a size (3 to 8 slots) and a VOICES (1 to 4) are drawn, and the chain is built to fit. SEED then shows the seed it used; set VOICES afterwards if you want more or fewer notes (a richer sound at fewer voices). A sound you like is kept like any other: **save it as a user preset** (the seed, size and VOICES come back with it, and the edits you made after the roll go over it). Typing a SEED yourself still works, and the same seed, size and VOICES always build the same chain.

**VOICES, COST and LEFT** (on the same page): the part holds VOICES notes at once (1 to 8, 4 when you do not set it) and its patch costs COST units a voice; the part may spend 24, so
LEFT is 24 less the voices playing x COST. **The voices follow the patch**: VOICES is the most you want, and when the patch is heavier the part plays as many as the 24 hold (a message says `VOICES NOW 3` as you add a module; the SLOTS page shows LEFT in its head, yellow when it is low and red at none); an edit is refused only when even ONE voice of the patch would pass 24. A lean
patch holds more notes, a heavy one fewer: a filter is 3 units, a ladder 5, a table 7 (9 with a warp, about 2.5 more for each extra unison voice), an FM 14, a stack of five saws about 4, a plain wave 1 to 2, and the voice itself 2.
Loading a preset or turning RANDOM sets VOICES to what the patch fits (at most four). The notes beyond VOICES take the oldest ones over, as they do on any engine.

A processor changes only its own bus, and only what the slots **before it** put there. The sources are level-matched by
RMS, so changing one for another does not change the loudness much. A heavier patch costs more voices (the unit's voice
budget is shared): a filter or fold counts one, a ladder or formant two, a stack of saws half a voice per saw.

**BANK** (a TABLE slot's last tuning cell, where a SAWS slot has WAVE) picks the wavetable: BASIC is the original eight shapes (sine to thin pulse); VOCAL+ is eight more: three vowels (OO, AH, EE), two digital frames (stepped, bright, as on early digital synths), a bell-like metal frame and two hard-sync saws. POS sweeps through the eight frames of the bank. Four more banks (2026-12-15): ORGAN, drawbar registrations pulled out one after another (the 8-foot alone, then 4, 2 2/3, 2, 1 3/5, 1 1/3 and 1-foot added); EPIANO, a tine piano from soft to barking; CLAV, a plucked string with a pickup, from the middle of the string (hollow) to the bridge (bright); SWEEP, a saw through a square into a narrowing pulse. Each is eight frames; they have few harmonics, so the top notes of ORGAN are a little rougher than the first two banks.

**MOD TO** rows (two pages) pick a target setting (any slot's setting, or a slot's pitch: n VIB moves it up to a semitone either way at full depth, n PIT up to an octave: a vibrato, a drop or a sweep on one source) for the matrix destinations X1 to X8 (X5 to X8 are the last four in the destination list). With a
per-note source (ENV, VELOCITY, KEY, RANDOM, ENV 2, 3) on X1 to X8, each note moves its own setting; track sources
(LFOs, the wheels) move them together. **FORMANT** is the vowel filter: the peaks are at fixed frequencies, so a note's
loudness depends on where it falls (SHIFT moves them).

**RANDOM** has three settings, SEED (0 is off, 1 to 32767), SEED 2 (0 to 32767: the seed is the two together, about a billion; a roll sets both, so rolls almost never repeat; with SEED 2 at 0 the seed is as it was) and SIZE (2 to 8 slots). It builds inside the part's allowance: set VOICES first (fewer voices leave more for each), then turn the seed, or leave it all to ROLL. Turning either fills the slots with a
chain that sounds: sources first (sometimes ring or FM into each other, sometimes one on the other bus), then a filter
and other processors, inside the cost budget. The same seed and size give the same chain. Edits made afterwards go over it.

---

## 8. Drums

Choosing the **DRUM** instrument on a track makes it the DRUMS track, if there is none yet. The keys play the kit's
sounds, with a hit and a velocity; the kits are SMPL (samples), DRUM-X, LCD-4 and HORT, 48 presets in all.

![EDIT on a kit: HIT page](img/edit-kit.png)

On a DRUMS track EDIT has its own pages (the host's `pages 3`): **HIT** (TUNE TONE DECAY NOISE FM ENV FOLD DRIVE),
**SOUND** (the lane and its send), **LEVELS** (KICK SNARE CLAP HATCL HATOP TOM RIM BELL CRASH RIDE KICK2 SNR2 HAT2) and
**FILTER**. In SEQ > STEP a DRUMS track edits a grid of hits (§9). On MIDI in, a General MIDI drum note plays the nearest
lane (§14).

---

## 9. The sequencer

**PLAY** starts and stops the transport. **REC** arms recording on the selected track; while it is lit a tap turns it
off. What you play is stored as events (free in time, 48 ticks a 1/16). Every track holds **up to 128 steps**, 64 to start,
each track with its own length (TRACKS > K3).

- **REC held**: the REC layer (§12): MODE (one pass or loop), TAP tempo, UNDO, RESTART, FOLLOW, Bluetooth, DEVICE and the
  section keys.
- **GLO > TIME** sets CLICK and COUNT-IN.
- **SEQ** opens STEP; SELECT walks STEP, NOTE, SPICE, IDEA. Chords are stored as chord IDs, notes as notes, drums as
  hits with a level. What a track records follows its role.

![SEQ STEP](img/seq-step.png)

### STEP

A roll of the pattern across the screen (16 steps at a time), each event a bar from its step for its length, the
cursor's step lit and the playhead over it.

| | CHORDS | BASS, LEAD | DRUMS |
| --- | --- | --- | --- |
| **K1** | STEP: the cursor | STEP | STEP |
| **K2** | CHORD: the step's chord, one on in the set (NONE empties the step) | NOTE: a semitone a detent | LANE |
| **K3** | LENGTH: a step a detent; down from one step removes the event | LENGTH | HIT: OFF, HIT, X2, X4, X8, SHORT, GHOST, FLAM, FILL |
| **K4** | MOVE: the event one step left or right | MOVE | ACCENT |

### NOTE

![SEQ NOTE](img/seq-note.png)

One note at a time at the cursor's step. K1 NOTE steps through every note of the pattern; K2 FLAG 1 and K3 FLAG 2 pick
flags (OFF, ACC, SLD, RATCH 2 to 8, ECHO, CHANCE; two at once, never the same twice); K4 VELOCITY (1 to 127).

### SPICE

![SEQ SPICE](img/seq-spice.png)

A step's two components: K1 NOTE, K2 TYPE, K3 its value, K4 which of the two. Types include TRIG (plays on certain passes,
for example 1:3), RAND, OCT, TONAL, BEND, PULSE, JUMP, REV, FILL (plays only while FX is held), KILL, WALK, CLIMB, and an
arpeggiated NOTES / SEQ / SCALE.

### IDEA

![SEQ IDEA](img/seq-idea.png)

IDEA writes a new pattern for the selected track and plays it at once.

| Knob | Does |
| --- | --- |
| **K1 GENRE** | RANDOM, then 37 genres: AMBIENT, BAROQUE, BLUES, BOSSA NOVA, BREAKBEAT, BROKEN, COUNTRY, DISCO, DRUM & BASS, DUB, DUB TECHNO, ELECTRO, FOLK, FUNK, HARD TECHNO, HIP HOP, HOUSE, IDM, IMPRESSION, INDIE ROCK, JAZZ, LO-FI HIP HOP, MAN MACHINE, METAL, MINIMAL, NEO CLASSICAL, ORCHESTRAL, POP, POST PUNK, PUNK, REGGAE, ROCK, SHOEGAZE, SOUL, SOUNDTRACK, SYNTH POP, TRANCE |
| **K2 RHYTHM** | RANDOM, GENRE (the genre's own figure), GEM (a cell of the gem's timing), or one of 19 rhythm cells. On a DRUMS track K2 is the feel instead (GENRE, TIGHT, LOOSE, WILD) |
| **K3 PROG** | RANDOM, or 1 to 3: the genre's three progressions |
| **K4 THROW** | the scope of a throw: TRACK, ALL, TRK+SOUND or ALL+SOUND |

**OCT+** throws: it writes a new idea at once. **OCT-** puts back what was there before the page's first throw. It is refused while a song
plays. What a throw writes follows the track's role: chords from the genre's progression mapped onto the chord set,
a bass from the chord's root, fifth and octave, a lead as a motif over the chord's scale, or the genre's drum bar. The
gem never changes a note: it only leans the random choices toward what suits it.

### The clear tools

![SEQ held](img/layer-seq.png)

Hold **SEQ** for the clears; the key's name is shown while it is held, and it acts on press: **F3** CLR STEP, **G3** CLR
LANE (DRUMS), **A3** CLR TRACK, **B3** CLR ALL (asked first; OCT+ yes). UNDO (REC held, A3) takes any of them back.

---

## 10. SCALE and ARP

### SCALE

The SEL button. K1 **SET** picks the chord set (from Yehnah's chord sets, shared by every
CHORDS track), K2 **ROOT** moves it to any key, K3 **KEYS** is the selected track's key mode (WHITE, LIGHT, GUIDE), K4
**BASE** its lowest note. See the picture in §5.

### ARP

![ARP](img/arp.png)

Three rows, walked with K1 (K2 along the row, K3 the value). The selected track's arpeggiator, the preset's until you turn it.

| Row | 1st | 2nd | 3rd | 4th |
| --- | --- | --- | --- | --- |
| **ARP** | MODE | RATE | OCTAVES | GATE |
| **FEEL** | SWING | CHANCE | HOLD | ORDER |
| **GROOVE** | ACCENT | EVERY | RATCHET | RATCH % |

RATE runs from 4 bars down to 1/64 (1/32T and 1/64 are the fastest). On GROOVE, ACCENT plays every EVERY-th step (2, 3, 4 or 8) as played and the other steps softer by that amount (OFF at 0). RATCHET splits a step into 2, 3 or 4 hits of the same note, each a little softer; RATCH % is how many steps get it. CHORD mode does not ratchet.

![ARP FEEL](img/arp-feel.png)

MODE is OFF, UP, DOWN, UP-DOWN, DOWN-UP, UP + OCTAVE, CONVERGE, DIVERGE, PINKY, THUMB, WALK, RANDOM, REPEAT, SKIP, HOLD,
CHORD or TURING. The arpeggiator plays the notes you hold; with HOLD on, it keeps them after you let go.

---

## 11. Songs: SAVE

A **section** is a stored snapshot of the music: every track's role, sound, gem and controls, edits, key mode, level,
mute and seed; the chord set, root, tempo, swing and the space; and the four patterns. There are **4 projects of 4 sections
(A to D)**. SAVE opens three pages; SELECT walks them.

![PROJECT](img/song-project.png)

### PROJECT

K1 PROJECT (1 to 4), K2 SECT (A to D: EMPTY, USED or NOW), K3 the action (LOAD, CLEAR, ERASE), K4 SAVE. Turn K3 or K4 to
the action and press **OCT+**; CLEAR and ERASE ask first. PLAY here plays the picked section alone, round and round, and the
music before comes back when you stop. The flash is written only while stopped.

### ARRANGE

![ARRANGE](img/song-arrange.png)

K1 PROJECT, K2 SECT, K3 TIMES (bars, 1 to 64), K4 ROW; **OCT+** inserts SECT × TIMES after the row (on END: at the end).
Turn TIMES below ×1 on a row to ask to delete it. Past the last row, END is STOP, ×2 to ×8, or LOOP. PLAY plays the song
from the top.

### TRIM

![TRIM](img/song-trim.png)

K1 TRACK, K2 PART (a row), K3 CUT START, K4 CUT END: the bars of that row the track sits out.

The REC layer's section keys (§12) play sections, chain them and record a song (**SONG REC**).

### What is kept at power-on

Only the instrument's own settings (GLO's LEDS and velocity, click, count-in, REC mode and FOLLOW, MASTER, Bluetooth)
survive a power-off. The music starts from its defaults; load a section to get it back. A section that does not fit is
refused ("SAVE TOO FULL").

---

## 12. The layers

Hold a button and the keys change job. The screen names each key while it is held.

### REC held

In every layer (REC, SEQ and HOME held) the keys are the white keys from the lowest, F3, up in the order of the screen's grid, and a key lights while it is pressed; a setting that is on or off shows lit while it is on.

![REC layer](img/layer-rec.png)

| Key | Job |
| --- | --- |
| F3 | MODE: one pass or loop |
| G3 | TAP tempo |
| A3 | UNDO |
| B3 | RESTART |
| C4 | FOLLOW |
| D4 | Bluetooth on / off |
| E4 | DEVICE (connect to a Bluetooth MIDI controller) |
| F4 G4 A4 B4 | play sections A to D (stopped: at once; playing: on the next bar); two or more in one hold: a quick chain |
| D5 | LOOP / SONG: what PLAY plays |
| E5 | SONG REC: record the sections you play as the song's rows |

### HOME held

![HOME layer](img/layer-home.png)

F3 G3 A3 B3 reset K1 to K4 (on EDIT, ENV and LFO the lit card is K3, so A3 resets it; to the preset's, or to 0 on CRYSTAL); C4 resets the page; D4 resets ALL (the track's edits
and its four CRYSTAL knobs).
**RANDOM on every engine** (2026-12-16): a roll also sets the shared settings (the part filter, OSC +, EQ, COMP, FLANGER, UNISON and FX ORDER; TUNING is left alone); every engine's rolls are brought to about the same loudness by an offset for the engine (PERC hits by their peak); FM6 also draws its six operators (ratios, levels, envelopes) over the factory patch its SLOT drew, the patch then being its own; DRUM moves each of the kit's eight sounds (PITCH PMOD DECAY NOISE COLOR, sometimes PM.TYPE and DRIVE) from where the kit has it. All the instruments roll (ALLOY, ANALOG, DIGITAL, PHASE, LOFI, VOICE, WHEEL, NOISE, JUNO, OMNI, KALIMBA, GUITAR, ACID, DRIFT, PLAITS, STRINGS, VPS, MODAL, PROPHET, DRUM, WSEQ, FM6, MINI). Every track's SOUND (EDIT) section ends with a RANDOM page: ENGINE, TYPE, MOVE, AMOUNT (and for ALLOY MODE, WEIGHT, SIZE, VOICES, COST, LEFT) and the two seeds. A roll draws the engine's knobs and settings over their ranges, the envelope, voice mode and sends by TYPE, and movement (the LFOs and ENV 2 sent to its knobs, pitch, level and pan) by MOVE and AMOUNT; **it also reaches the arpeggiator**: TYPE ARP sets one, TYPE ANY does one time in five and otherwise turns the arp off, any other type leaves it alone.

**TYPE PERC** (2026-12-16) makes a hit from any engine: no attack, a short decay, nothing held, no glide (ALLOY draws its sources and processors from noise, FM, tables and crushers); with ENGINE ANY on a melodic track it draws ALLOY, MODAL, KALIMBA, ACID, GUITAR, DIGITAL, OMNI, WHEEL or VPS (the ones that make a usable hit; name another engine on the card to try it) (a drums track keeps its kits: its notes are hits by lane, so it takes no melodic engine).

**On the RANDOM page OCT+ is a new roll and OCT- goes back to the roll before** (as IDEA's OCT+ throws and OCT- puts back; on every other page the octave keys are the octave). ENGINE THIS rolls the track as it is; ANY, or an instrument named on the card, takes the track to that instrument first (a drums track stays DRUM) with the preset the roll's second seed picks, so the seed brings the same sound back; OCT- takes the instrument back too. The page's last lines say what the roll made: the engine, its type and move, the sound (ALLOY's chain, or the first knobs), the movement's routes and the arp.

### SEQ held

The clear tools (§9).

### FX held

AGE's and IMPURITY's effects, and the gem (§6).

---

## 13. GLO

The GLO button opens one grid of rows: TIME, SPACE, KEYS, PLAY and CPU, four rows on the screen at once. K1 moves the lit row (it wraps), K2 moves along the row, K3 changes the lit setting, K4 and SELECT do nothing. Each row has its name on the left. Pressing GLO again does nothing (HOME leaves). (The pictures below show the older one-row-per-page screens.)

![GLO TIME](img/glo-time.png)

| Row | 1st | 2nd | 3rd | 4th |
| --- | --- | --- | --- | --- |
| **TIME** | TEMPO | SWING | CLICK | COUNT-IN |
| **SPACE** | SIZE | TONE | COLOUR (clean, tape, drive) | MASTER |
| **KEYS** | VELOCITY | CURVE | FIXED AT | LEDS |
| **PLAY** | MODE (CHORD, KEYS) | SHUFFLE | LOAD (FULL, LITE, ECO) | |
| **CPU** | CPU | PEAK | DROPOUTS | VOICES CUT |

<table>
<tr>
<td align="center"><img src="img/glo-space.png" width="240" alt="GLO SPACE"><br><sub>SPACE</sub></td>
<td align="center"><img src="img/glo-keys.png" width="240" alt="GLO KEYS"><br><sub>KEYS</sub></td>
<td align="center"><img src="img/glo-play.png" width="240" alt="GLO PLAY"><br><sub>PLAY</sub></td>
<td align="center"><img src="img/glo-cpu.png" width="240" alt="GLO CPU"><br><sub>CPU</sub></td>
</tr>
</table>

**LOAD** sets how much of the processor the heavy parts may take: FULL, LITE or ECO. **CPU** and **PEAK** show the
load, DROPOUTS counts audio gaps and VOICES CUT the voices the guard took. These are the figures to read if the unit
clicks. The voice budget is shared between the parts (8 voices, 12 with the second core).

---

## 14. MIDI and Bluetooth

- **MIDI in** over USB, the TRS jack and Bluetooth plays the selected track as the notes come, with no key map, and
  records on it. On a DRUMS track a General MIDI drum note (35 to 81) is a hit on the nearest lane.
- **Bluetooth MIDI** uses fm1-base's own stack, with pairing and an encrypted link that is kept. Switch it off in the
  REC layer (G4). With DEVICE (A4) the FM-1 connects to a Bluetooth MIDI controller as well, one link at a time. The
  header shows BLE while a computer or phone is connected.
- **Not in the app yet:** MIDI out of the notes, and MIDI clock (the clock bytes are ignored).

---

## 15. Troubleshooting

| Problem | What to do |
| --- | --- |
| The FM-1 will not start | hold **REC** while switching it on, for update mode, and install again |
| Clicks or cut-off voices | GLO > CPU: read PEAK, DROPOUTS and VOICES CUT; set GLO > PLAY > LOAD to LITE or ECO |
| `DRUMS IS TRACK n` | only one track can be DRUMS; change that track's role first |
| `EDITS FULL / HOLD HOME TO RESET` | a track keeps 24 edits; hold HOME and reset |
| `STOP FIRST` | saving writes the flash: stop the transport first |
| `SAVE TOO FULL` | the section holds too many events; shorten or clear a pattern |
| The music is gone after a power-off | by design: load a saved section (PROJECT > LOAD, or its REC-layer key) |

Report bugs at <https://github.com/Mello-D/chrysalith/issues> with the page you were on, what you pressed and what you
saw. A photo helps.
