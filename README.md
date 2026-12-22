<p align="center"><img src="docs/img/hero.png" alt="CHRYSALITH on the FM-1's screen (host simulator): the CRYSTAL page, TRACKS and ASSIST" width="720"></p>

<h1 align="center">CHRYSALITH</h1>

<p align="center"><b>A four-track, crystal-themed synth, drum machine and song sequencer for the M-VAVE FM-1</b><br>
23 synthesis engines, chords on one finger, bass and lead keys that only offer notes that fit, a sound assistant, and a screen that draws each track as a crystal</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--only-blue.svg" alt="License: GPL-3.0-only"></a>
  <img src="https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555" alt="Hardware: M-VAVE FM-1">
  <img src="https://img.shields.io/badge/status-in%20development-orange" alt="Status: in development">
</p>

<p align="center">
  <a href="https://mello-d.github.io/chrysalith/install/"><b>Install in the browser</b></a> ·
  <a href="https://mello-d.github.io/chrysalith/emu/"><b>Try the emulator</b></a> ·
  <a href="docs/MANUAL.md">Manual</a> ·
  <a href="BUILDING.md">Building</a> ·
  <a href="CONTRIBUTING.md">Contributing</a> ·
  <a href="LICENSING.md">Licensing</a> ·
  <a href="https://github.com/Mello-D/chrysalith/issues">Report a bug</a>
</p>

*Chrysalith: chrysalis + lith, a stone that grows.*

CHRYSALITH turns the FM-1 into a four-track instrument you play. Each track has a **role** (CHORDS, BASS, LEAD, DRUMS or
GUITAR), an **instrument** with its presets, and a **gem**. The gem is a crystal: it decides how the track's four
knobs (GEM, PATTERN, AGE, IMPURITY) move and colour its sound, and it is drawn as a lattice on the screen. You pick a
chord set and play its chords; the bass and lead keys offer the notes that work over the chord now playing. You record
each part, build songs from sections, and shape any sound with the **sound assistant**.

> **Status:** a working firmware, not a finished one. It plays and sequences on the device, but the device build has not
> been run on hardware since the menus were redesigned, and little of the sound work has been listened
> to. This is custom firmware: install it at your own risk. Expect rough edges, and please report them.

CHRYSALITH is free software, built on [Yehnah](https://github.com/Mello-D/yehnah)'s engines and presets and on
[fm1-base](https://github.com/charlesvestal/fm1-base). See [Credits](#credits).

## Contents

1. [Try it first](#try-it-first)
2. [Install](#install)
3. [A tour](#a-tour)
4. [Engines](#engines)
5. [The layers](#the-layers)
6. [MIDI, USB and Bluetooth](#midi-usb-and-bluetooth)
7. [Specifications](#specifications)
8. [Building and testing](#building-and-testing)
9. [Documents](#documents)
10. [Credits](#credits)
11. [Licence](#licence)

## Try it first

The **[emulator](https://mello-d.github.io/chrysalith/emu/)** is the firmware itself, compiled to WebAssembly and
drawn as an FM-1 you play with the mouse, a touch screen or the computer keyboard. Nothing is installed and nothing leaves
your computer. Press "Switch on" (the browser needs one click before it plays sound). It is rebuilt on every push to
`main`. The [installer](https://mello-d.github.io/chrysalith/install/) is on the same site.

To run it from a checkout instead (it needs Emscripten; see [BUILDING.md](BUILDING.md)):

```
./test.sh        # builds the emulator and serves it at http://localhost:8000/
```

The host simulator is the other way to see the
screens: `./build.sh --host` makes a program that runs a script of key presses and writes PNGs of the screen (the
pictures in this repository come from it).

## Install

This is custom firmware, at your own risk, and the build has not yet been tried on a real FM-1 since the menus were
redesigned. Installing can lose what CHRYSALITH has saved: back it up first (the installer's page links to it).

1. **In the browser** (Chrome or Edge): open the **[installer](https://mello-d.github.io/chrysalith/install/)**, connect the
   FM-1 by USB and follow the page. It installs release 0.2, the build named in the `STABLE` file.
2. **Or build it yourself.** Build the package (see [BUILDING.md](BUILDING.md)): `./build.sh` makes `app/build/chrysalith.fwsc`.
   - **In the browser:** `./install.sh` makes a release package and the local installer site and serves it
     at <http://localhost:8001/install/>. Connect the FM-1 by USB and follow the page.
   - **Command line:** `python3 base/tools/fm1_install.py app/build/chrysalith.fwsc` (needs `pip install mido python-rtmidi`;
     from WSL, run it from Windows, because USB MIDI is not reachable from WSL: see [BUILDING.md](BUILDING.md)).
3. If the FM-1 will not start, hold **REC** while switching it on for update mode.

## A tour

The whole of it is in the [manual](docs/MANUAL.md). In short:

### HOME: CRYSTAL, PRESETS, TRACKS, MIXER, ASSIST

HOME is a row of five pages, walked with SELECT (which scrolls through ASSIST's words on the way round).

<table>
<tr>
<td align="center"><img src="docs/img/home-crystal.png" width="300" alt="CRYSTAL: the track's lattice behind its name, with GEM, PATTERN, AGE and IMPURITY cards"><br><sub>CRYSTAL: the selected track's lattice, and its four knobs</sub></td>
<td align="center"><img src="docs/img/home-presets.png" width="300" alt="PRESETS: one list over every engine"><br><sub>PRESETS: one list, filtered by type, engine and letter</sub></td>
</tr>
<tr>
<td align="center"><img src="docs/img/home-tracks.png" width="300" alt="TRACKS: a row for each of the four tracks"><br><sub>TRACKS: role, mute, length and tempo</sub></td>
<td align="center"><img src="docs/img/home-mixer.png" width="300" alt="MIXER: a strip for each track"><br><sub>MIXER: level, pan, mute / solo and the SPACE send</sub></td>
</tr>
<tr>
<td align="center"><img src="docs/img/home-assist.png" width="300" alt="ASSIST: a row of words with three amounts"><br><sub>ASSIST: words like GRITTY and SPACEY that move the sound's parameters</sub></td>
<td align="center"><img src="docs/img/lattice-twinned.png" width="300" alt="The CRYSTAL page with a twinned lattice"><br><sub>PATTERN picks the lattice's system: quasicrystal, dendritic, twinned and more</sub></td>
</tr>
</table>

- **AGE and IMPURITY, shown.** The same track and sound with both knobs at 0, with AGE turned up and with IMPURITY
  turned up: AGE puts points and shapes on the lattice, IMPURITY splits and wobbles its lines.

<table>
<tr>
<td align="center"><img src="docs/img/crystal-plain.png" width="300" alt="CRYSTAL with AGE and IMPURITY at 0"><br><sub>both at 0: the preset as designed</sub></td>
<td align="center"><img src="docs/img/crystal-age.png" width="300" alt="CRYSTAL with AGE turned up"><br><sub>AGE turned up</sub></td>
<td align="center"><img src="docs/img/crystal-impurity.png" width="300" alt="CRYSTAL with IMPURITY turned up"><br><sub>IMPURITY turned up</sub></td>
</tr>
</table>

- **Four controls a track.** K1 **GEM** picks one of nine gems (DIAMOND, BISMUTH, OBSIDIAN, STIBNITE, TOURMALINE, BLACK
  OPAL, PYRITE, AMETHYST GEODE, CALCITE), each with its own timing. K2 **PATTERN** picks a lattice pattern (or OFF, the
  gem's own). K3 **AGE** picks an effect that makes the sound move, and sets how much. K4 **IMPURITY** picks an effect
  that dirties it, and sets how much. At 0 the preset plays exactly as designed.
- **Seeds.** Each track has a seed that fixes the dice of its generated patterns, its humanise, its echoes and the
  crystal's picture, so an idea comes out the same each time and is saved with the section.
- **Sounds.** 1,022 presets over 23 engines, in one list. Hold SAVE on any page to keep the sound as a user preset.

### The sound assistant (ASSIST)

ASSIST is a simpler way to get the sound you want: instead of hunting through an engine's parameters, you scroll a row
of words and turn up how much of each you want. It is HOME's fifth page: one scrolling row of 22 words (for example BRIGHT, SMOOTH, CRISP, GRITTY, SPACEY, THICK).
**SELECT** scrolls the row, **K1..K4** set the amounts (-10 to +10) of the four lit words, and you hear each change as it
is made. **OCT+**, or leaving the page, keeps the sound; **OCT-** puts the kept sound back. The words are tables of parameter moves per
engine, made by `tools/gen_assist.py` from `tools/assistant/words.json`.

### Sequencer

The sequencer holds **up to 128 steps on every track**, each track with its own length (32 to start with). REC and PLAY
work as in Yehnah: REC arms the selected track, PLAY starts the transport, and what you play is recorded as events. SEQ opens four pages: **STEP**, **NOTE**, **SPICE** and **IDEA**.
Holding SEQ opens the clear tools. The **IDEA** page writes a pattern for the selected track from a genre (37 of them),
a rhythm cell and one of the genre's progressions: **OCT+** throws a new idea, **OCT-** puts back what was there.

<table>
<tr>
<td align="center"><img src="docs/img/seq-step.png" width="300" alt="SEQ STEP"><br><sub>STEP</sub></td>
<td align="center"><img src="docs/img/seq-note.png" width="300" alt="SEQ NOTE"><br><sub>NOTE</sub></td>
<td align="center"><img src="docs/img/seq-idea.png" width="300" alt="SEQ IDEA"><br><sub>IDEA: genre, rhythm, progression, throw</sub></td>
</tr>
</table>

### Tracks, roles and notes that fit

There are four tracks, and each takes a **role**: CHORDS, BASS, LEAD, DRUMS or GUITAR (one DRUMS at most). The role
sets what the keys do, and the roles work together, which is what makes writing a song easy to get into.

- **CHORDS** is Yehnah's HARP layout: the lowest 12 keys are the set's 12 chords, the white keys above are the "plate"
  (the last chord's notes, one a key, to strum), with octave and whole-tone bends and a latch. The SCALE page picks the
  set and the root.
- **BASS and LEAD** sort the 12 notes into tiers at every chord change and put the chord's own notes on the keys: in
  WHITE mode the white keys play chord tones and the black keys the passing notes. LIGHT and GUIDE modes keep a plain
  keyboard, with the lights teaching or the keys guiding.
- **GUITAR** plays a chord as a six-string guitar voices it, with a strum. **KEYS** (GLO > PLAY) makes every pitched track
  a plain keyboard.

### Drums

One track can be DRUMS. Its instrument is the DRUM engine: kits of samples (SMPL), DRUM-X, LCD-4 and HORT
voices, 48 kit presets, and eight sounds on the keys with a hit grid on SEQ > STEP. EDIT opens the kit's own sounds.

### Songs

SAVE opens **PROJECT**, **ARRANGE** and **TRIM**: 4 projects of 4 sections each (A to D). A section is a snapshot of the
whole music, saved to flash. ARRANGE chains sections into a song, TRIM cuts bars out of a track in a row. In the REC
layer, the keys F4 G4 A4 B4 play sections A to D, a quick chain of sections, LOOP / SONG and **SONG REC**.

### Effects

Every effect is on the **AGE** or **IMPURITY** knob and is picked with **FX held + K3 / K4** on the CRYSTAL page (elsewhere K3 / K4 keep their own jobs). AGE has 14
(DELAY, SHIMMER, PLAY OF COLOUR, GRANULAR, RESONATOR, CHORUS, PHASER, AUTO-PAN, HARMONY, VOICING, OCTAVE, NOTE REPEATS,
NOTE SCATTER, STRUM); IMPURITY has 15 (TAPE SATURATION, CASSETTE, VINYL, TAPE STOP, BITCRUSH, DOWNSAMPLE, AM RADIO,
OLD PHONE, LOW-PASS, OVERDRIVE, AMP, SPUTTER FUZZ, RING MOD, PITCH WOBBLE, LOOSE TIMING). The gem shapes how each
one moves. The reverb is a port of Mutable Instruments' plate, set by GLO > SPACE.

### The scrolling menus: EDIT, ENV, LFO, GLO and ARP

All five work the same way. **SELECT** scrolls through every setting in the section, across its pages; **K1..K4** change
the four lit ones; pressing the section's button again jumps a page. **GLO** holds TIME (tempo, swing, click,
count-in), SPACE (reverb size, tone, colour, master), KEYS (velocity, curve, fixed level, LEDs), PLAY (mode, shuffle,
**LOAD**, press bend) and CPU. **EDIT, ENV** and **LFO** are the engine's own settings, kept over the preset, and EDIT's
**RANDOM** page rolls a new sound on any engine.

<table>
<tr>
<td align="center"><img src="docs/img/glo-time.png" width="300" alt="GLO TIME"><br><sub>GLO: TIME</sub></td>
<td align="center"><img src="docs/img/edit-sound.png" width="300" alt="EDIT: the engine's settings"><br><sub>EDIT: the sound's own settings</sub></td>
<td align="center"><img src="docs/img/song-arrange.png" width="300" alt="SAVE ARRANGE"><br><sub>ARRANGE: sections into a song</sub></td>
</tr>
</table>

## Engines

Any engine can go on any pitched track; DRUM goes on the DRUMS track. **23 engines**, with **1,022 presets** in all
(from the build; `docs/PRESET-DUMP.md` lists the sounds of an earlier build):

| Engine | Presets | What it is |
| --- | ---: | --- |
| **ACID** | 11 | a TB-303-style mono bass line |
| **ANALOG** | 47 | two oscillators into a per-voice filter |
| **DIGITAL** | 34 | a four-operator FM voice |
| **DRIFT** | 15 | an ambient voice: six sine partials, each wandering on its own |
| **DRUM** | 48 | kits: SMPL samples, DRUM-X, LCD-4 and HORT machines |
| **FM6** | 23 | six-operator FM from Dexed's core |
| **GUITAR** | 40 | a plucked string (Karplus-Strong) with guitar and bass models |
| **JUNO** | 123 | a Juno-106-style voice with its factory bank |
| **KALIMBA** | 17 | a kalimba by modal synthesis |
| **LOFI** | 12 | chip and bytebeat sounds |
| **MINI** | 210 | a Minimoog (FMINI): a 24 dB ladder filter and 200 factory patches, then INIT and nine more |
| **MODAL** | 22 | struck tines and bars, electric-piano tines and mallets |
| **NOISE** | 15 | noise from white to coloured, through a resonant filter |
| **OMNI** | 18 | the Omnichord's voices |
| **PHASE** | 27 | phase distortion, after the CZ synths |
| **PLAITS** | 19 | some of Mutable Instruments Plaits' models in fixed point |
| **PROPHET** | 210 | a Prophet-5-style voice on ANALOG's oscillators and ladder filter |
| **STRINGS** | 15 | a 1970s string machine with divide-down registers |
| **ALLOY** | 58 | a build-your-own voice, this project's own: eight slots in any order on two buses, 19 modules (saws, basic waves, wavetable, FM, pulse, sync, noise; filter, ladder, formant, phaser, drive, fold, tube, crush, high-pass), ring and FM joins, X1 to X4 modulation of any slot's settings (per note too), and a RANDOM that builds a chain from a seed; see the [manual](docs/MANUAL.md) |
| **VOICE** | 15 | sung vowels: formant synthesis after Klatt |
| **VPS** | 11 | variable phase shaping |
| **WHEEL** | 15 | a tonewheel organ with drawbars and a rotary speaker |
| **WSEQ** | 17 | a sequence of up to 16 steps, each with its own wave, pitch and level |

The engines come from Yehnah, with the exception of PROPHET and ALLOY, which are this project's own (SUPER, a seven-saw voice, was retired into ALLOY on 2026-12-13: its 20 presets are ALLOY's). The [manual](docs/MANUAL.md)
lists the engines' pages. Nothing here says a preset sounds good: it has not all been listened to.

## The layers

Hold a button and the keys change job. Tap it and its pages open.

| Hold | The keys do |
| --- | --- |
| **REC** | MODE (one pass / loop), TAP tempo, UNDO, RESTART, FOLLOW, Bluetooth, DEVICE, sections A to D, LOOP / SONG, SONG REC |
| **SEQ** | the clear tools: CLR STEP, CLR LANE, CLR TRACK, CLR ALL |
| **HOME** | reset K1..K4, the page, or ALL (the track's edits and its four knobs) |
| **FX** | with K3 / K4: AGE's and IMPURITY's effect on the CRYSTAL page; with K1: the gem |

<table>
<tr>
<td align="center"><img src="docs/img/layer-rec.png" width="300" alt="The REC layer"><br><sub>REC held</sub></td>
<td align="center"><img src="docs/img/layer-seq.png" width="300" alt="The SEQ layer"><br><sub>SEQ held</sub></td>
<td align="center"><img src="docs/img/layer-home.png" width="300" alt="The HOME layer"><br><sub>HOME held</sub></td>
</tr>
</table>

## MIDI, USB and Bluetooth

- **MIDI in** over USB, over the TRS jack, and over **Bluetooth MIDI** (fm1-base's own stack, with pairing; the FM-1 can
  also connect to a Bluetooth MIDI controller). Notes play the selected track as they come and are recorded on it; on a
  DRUMS track a General MIDI drum note is a hit.
- **Bluetooth** can be switched off in the REC layer.
- **Not in the app yet:** MIDI out of the notes, and MIDI clock (the clock bytes are ignored).
- The browser installer talks to the FM-1 over USB MIDI, so it needs Chrome or Edge (Web MIDI).

## Specifications

| | |
| --- | --- |
| Tracks | 4, one of them at most DRUMS |
| Sounds | 23 engines, 1,022 presets, user presets |
| Keyboard | 27 keys; roles CHORDS, BASS, LEAD, DRUMS, GUITAR |
| Gems | 9, each with its timing and two default effects |
| Effects | AGE: 14, IMPURITY: 15, plate reverb |
| Sequencer | up to 128 steps a track (32 to start), events free in time, ratchets, IDEA with 37 genres |
| Songs | 4 projects × 4 sections (A to D), an arrangement, TRIM, SONG REC |
| Load | FULL, LITE, ECO (GLO > PLAY > LOAD); a second core renders some parts |
| MIDI | USB, TRS and Bluetooth in; no out yet |
| Update | from the browser or a command line; Bluetooth is fm1-base's own stack |

## Building and testing

See [BUILDING.md](BUILDING.md). In short (Linux or WSL2):

```
sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python    # once: pinned toolchain
./build.sh                                                       # device build: app/build/chrysalith.fwsc
./build.sh --host                                                # the host simulator
app/build/host/chrysalith_host app/tests/basic.txt app/build/host
```

## Documents

| Document | What's in it |
| --- | --- |
| [docs/MANUAL.md](docs/MANUAL.md) | The manual |
| [BUILDING.md](BUILDING.md) | Toolchain, build, simulator, emulator, tests |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to help |
| [LICENSING.md](LICENSING.md) | The licence of each part |
| [docs/DESIGN.md](docs/DESIGN.md) | The design record: what each control is for, and why |
| [app/yh/UPSTREAM.md](app/yh/UPSTREAM.md) | Files copied from Yehnah, and every edit to them |
| [docs/PRESET-DUMP.md](docs/PRESET-DUMP.md) | The presets by engine and type (an earlier build) |

## Credits

CHRYSALITH is made by Mello-D, and stands on a lot of other people's work. Thank you to all of them. The full table
of what comes from where, with each licence, is [LICENSING.md](LICENSING.md).

- **[Yehnah](https://github.com/Mello-D/yehnah)** (Mello-D): the engines and their presets, the voice layer, the chord
  sets and the HARP layout, the genre tables; copied into `app/yh/`.
- **[fm1-base](https://github.com/charlesvestal/fm1-base)** by Charles Vestal and **[felucca-bsp](https://github.com/hugelton/felucca-bsp)**
  by hugelton (Hügelton Instruments): the platform in `base/`, the Bluetooth stack included.
- **[JIANT FM](https://github.com/juanjiant-bit/JIANT)** by Juan Jiant and **[Felucca](https://github.com/hugelton/Felucca)**:
  what Yehnah is built on.
- **[Clipper](https://github.com/isod89/clipper-fm1)** by isod89: the ANALOG, DIGITAL, PHASE, LOFI, NOISE, JUNO, ACID, VPS,
  WSEQ, STRINGS and WHEEL engines (and TERRAIN and VECTOR, retired 2026-12-15) (and HYBRID, retired 2026-12-09). **[SLOOP](https://github.com/isod89/sloop-fm1)** by isod89: the
  sections and song design that the songs follow.
- **[FoMni](https://github.com/charlesvestal/fm1-fomni)** by Charles Vestal (OMNI), **[FiMba-1](https://github.com/jadamsowers/fm1-fimba)**
  by jadamsowers (KALIMBA, MODAL), **[FMini-1](https://github.com/ruppert/fmini-1)** by Guilherme Ruppert (MINI),
  **[Optimist](https://github.com/w0ts/optimist)** by w0ts (PLAITS, and the Bluetooth stack).
- **[Guru-600](https://github.com/MarcGoudy/guru-600)** by Marc Massé and the **[p600fw](https://github.com/image-et-son/p600fw)**
  project's Prophet-600 patch collection: PROPHET's pulse-width and key-tracking laws, and 125 of its presets.
- **[LCD-4](https://github.com/devrvega/LCD-4)**: the drum voices of `drum_lcd4.c`. **Karoryfer Samples** (Big Rusty
  Drums, Swirly Drums) and Virtuosity Drums: the drum samples (CC0).
- **Mutable Instruments** (Emilie Gillet, MIT): the plate reverb, and PLAITS through Optimist. **Dexed** (msfa, Apache-2.0):
  FM6's core. **[h1](https://github.com/jakehandy/h1)** by Jake Handy (MIT): the anti-aliased drawing of the lattice.
- **Fonts:** Barlow and Barlow Semi Condensed (SIL OFL 1.1), with fm1-base.
- **Package format:** [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) (Apache-2.0; three of its files go into
  every package, none in this tree).
- The **gem icons and the first backdrop** were made with Google Gemini from the author's own prompts. Its terms are
  not yet confirmed; see [LICENSING.md](LICENSING.md).

### AI-assisted development

CHRYSALITH is developed with the help of AI agents for the code, the tests and the documentation. The instrument's design
and the decisions are made by its author.

## Licence

Free software: [GPL-3.0-only](LICENSE). The platform in `base/` is MPL-2.0, and some engines, samples and ports keep their
own licences (MIT, Apache-2.0, CC0, SIL OFL); [LICENSING.md](LICENSING.md) lists the origin of every part. The
Bluetooth stack is fm1-base's own: nothing of JieLi's closed libraries is linked.

M-VAVE and FM-1 are trademarks of their owners; CHRYSALITH is not affiliated with or endorsed by them. Prophet-5 and
Prophet-600 are trademarks of their owner; this project is not affiliated with Sequential.
