# Licensing

CHRYSALITH is free software under the **GNU General Public License, version 3 only** (`LICENSE`). Its parts:

| Part | Where it comes from | Licence |
| --- | --- | --- |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal and contributors), vendored as plain files (no submodule) at f908d83, with [felucca-bsp](https://github.com/hugelton/felucca-bsp) (7b77bfb) inside it; this project's edits to it (the LCD panel start-up, Yehnah's LED levels, the installer page's licence links) are MPL-2.0 too | MPL-2.0 (their third-party parts: their own `LICENSING.md` and `base/LICENSES/`) |
| `app/app.h`, `app/ui/shell.c`, `app/words.tsv`, `app/tests/` | started from fm1-base's `examples/ble_own` (the template); `ui/shell.c` holds the template app's helpers (text, messages, Bluetooth) | MPL-2.0 as copied; CHRYSALITH's changes to them GPL-3.0-only from here on |
| `app/yh/` | [Yehnah](https://github.com/Mello-D/yehnah) as its author's working copy had it (`app/yh/UPSTREAM.md` has the pin and every edit): its core types, voice layer, matrix and every engine with its presets; it brings in code from Felucca, JIANT FM and other FM-1 firmwares (credited in each file and in Yehnah's `LICENSING.md`, the engines below) | GPL-3.0-only; the FM6 core (`fm6_core.c`) Apache-2.0; PLAITS (`eng_plaits.c`, `plaits_tables.h`) MIT |
| `app/ui/idea.c`'s genre tables (progressions, drum bars, rhythm cells) | Yehnah's `song_dice.c` and `ideas.c`, copied and merged; the code around them is this project's | GPL-3.0-only |
| `app/yh/eng_analog.c` `eng_digital.c` `eng_phase.c` `eng_lofi.c` `eng_noise.c` `eng_juno.c` `eng_acid.c` `eng_vps.c` `eng_wseq.c` `eng_terrain.c` `eng_vector.c` `eng_strings.c` `eng_wheel.c` `eng_hybrid.c` and their tables, `hybrid_patches.h` | [Clipper](https://github.com/isod89/clipper-fm1) by isod89, through Yehnah | GPL-3.0 |
| `app/yh/eng_omni.c` | [FoMni](https://github.com/charlesvestal/fm1-fomni) by charlesvestal, through Yehnah; its waves and shimmer after Chordian by Jan125 (CC0 1.0) | GPL-3.0 (CC0 for Chordian's) |
| `app/yh/eng_kalimba.c` (and MODAL's base) | [FiMba-1](https://github.com/jadamsowers/fm1-fimba) by jadamsowers, through Yehnah | GPL-3.0 |
| `app/yh/eng_plaits.c`, `plaits_tables.h` | [Optimist](https://github.com/w0ts/optimist) by w0ts: its port of Mutable Instruments Plaits (Emilie Gillet), through Yehnah | MIT |
| `app/yh/eng_fmini.c`, `eng_fmini_*.h` | [FMini-1](https://github.com/ruppert/fmini-1) by Guilherme Ruppert, through Yehnah: the engine and its 200 patches | GPL-3.0 |
| `app/yh/eng_prophet.c`, `prophet_data.h`, PROPHET's rows in `preset_pack.h`, `tools/prophet_presets.py` | this project's own PROPHET engine (a Prophet-5 on ANALOG's oscillators and ladder; its poly mod, key tracking and pulse-width laws follow the Prophet-600's as [Guru-600](https://github.com/MarcGoudy/guru-600) by Marc Massé, GPL-3.0, models them). Presets 1 to 67 and INIT: this project's own, by ear | GPL-3.0-only |
| PROPHET's presets that are Prophet-600 patches (`tools/prophet_p600.json`: parameter values only, converted by `tools/prophet_presets.py`): 100 from the **Prophet-600 v2022 Patch Collection 1** by Andy, el-folie, imogen, Jpro600k and Matrix12x, published by the [p600fw](https://github.com/image-et-son/p600fw/releases/tag/v2022) (GliGli) project, which states GPL-3.0 for everything without a licence of its own in its header; and Guru-600's 25 own sounds (Glass Bells .. Ring Bass) by Marc Massé, [Guru-600](https://github.com/MarcGoudy/guru-600), GPL-3.0. Not taken: the Prophet-600's 100 factory programs (Sequential Circuits' data, no licence stated) and Guru-600's 30 sounds converted from Surge XT patches (licence not confirmed). Prophet-600 and Prophet-5 are trademarks of their owner; this project is not affiliated with Sequential | GPL-3.0 |
| `tools/measure/`, and ALLOY's SAWS module (`app/yh/eng_alloy.c`; from the SUPER engine, retired 2026-12-13) | this project's own seven-saw supersaw oscillator (2026-12-08): written from published maths only (a two-sample PolyBLEP from the cubic B-spline step, the relative detune offsets and level curves from Adam Szabo's analysis of the JP-8000 supersaw (numbers, not code), a TPT high-pass after Zavalishin); no code taken from any other firmware or library | GPL-3.0-only |
| `app/yh/eng_drum.c`, `drumx_voice.c`, `drum_lcd4.c`, `drum_hort.c`, `drum_smpl.c`, `drum_smpl_data.h` | Yehnah's DRUM; `drum_lcd4.c` from [LCD-4](https://github.com/devrvega/LCD-4) (GPL-3.0) | GPL-3.0-only |
| the SMPL samples in `app/yh/drum_smpl_data.h` | [Karoryfer Samples](https://www.karoryfer.com/) (Big Rusty Drums, Swirly Drums), as 4-bit ADPCM | CC0 |
| the cymbals `SM_CRASH`, `SM_RIDE` in `app/yh/drum_smpl_data.h` (`tools/cymbal_data.py`, `tools/cymbals/`) | the crash: Virtuosity Drums' overhead crash (velocity layer 3, round robin 1); the ride: Karoryfer's Big Rusty Drums ride (overhead mic, velocity layer 6); both cut, faded and encoded as 4-bit ADPCM | CC0 |
| the screen's fonts (`base/assets/fonts/`) | Barlow and Barlow Semi Condensed by The Barlow Project Authors, rasterised into the firmware at build time | SIL OFL 1.1 (`base/assets/fonts/Barlow-OFL.txt`) |
| `base/web/m-bootloader/` (`fm1-uboot-2.4.fwsc`, `fm1-uboot-2.4.boot`, `LICENSE`) | [m-bootloader](https://github.com/jvitkauskas/m-bootloader) 2.4 by Julius Vitkauskas: its FM-1 installer package and bootloader, which fm1-base's web installer offers to install after the firmware. It is not part of CHRYSALITH's own package; a site build (`base/tools/make_site.py`) copies it and its licence into `firmware/` | MIT |
| `app/plate/` | the reverb: Mutable Instruments' (Emilie Gillet, `rings/dsp/fx/reverb.h` and `fx_engine.h`, eurorack), ported to C | MIT (its text in `mi_reverb.c`) |
| `app/h1/` (`gfx.c`, `gfx.h`, `mathx.h`) | [h1](https://github.com/jakehandy/h1) (Jake Handy), its anti-aliased vector drawing (`core/`), for the lattice page; changes listed in `app/h1/UPSTREAM.md` | MIT (`app/h1/LICENSE`) |
| `README.md`, `BUILDING.md`, `CONTRIBUTING.md`, `docs/` (the manual, the design record and the pictures in `docs/img/`, which are screens of the host simulator), `app/site/`, `app/app.c` (rewritten 2026-11-22), `app/crystal/`, `app/seq/` (after Yehnah's sequencer, rewritten), `app/song/` (after Yehnah's songs, `song_chain.c` `song_main.c` `song_play.c`, themselves after SLOOP 2.4.1's arranger by isod89, GPL-3.0: rewritten), `app/synth/`, `app/ui/play.c`, `tools/`, `build.sh` | CHRYSALITH's own | GPL-3.0-only |

MPL-2.0 files may be part of a GPL work: they stay MPL-2.0, file by file, and the whole is distributed under the GPL.

## Bluetooth

CHRYSALITH uses fm1-base's own Bluetooth stack (`ble_stack = "own"` in `app/fm1.toml`: Optimist's stack, MPL-2.0), which
links nothing of JieLi's. **Never switch it to JieLi's Bluetooth or WiFi libraries**: they are closed binaries, and a
GPL-3.0 firmware cannot be distributed linked to them.

## Packages

Every `.fwsc` also carries three files of JieLi's AC79 SDK (Apache-2.0), fetched by the build, never committed.

The installer on the Pages site also offers [m-bootloader](https://github.com/jvitkauskas/m-bootloader) 2.4 (Julius Vitkauskas, MIT) after the firmware: its package and licence are fm1-base's (`base/web/m-bootloader/`), copied into the site's `firmware/` folder by the site build, and they are not CHRYSALITH's own.

## Art
- assets/scene/grotto.jpg (the play page's first backdrop, tools/gen_scene.py; not in the firmware since 2026-11-23): made by the project's
  author with Google Gemini from their own prompt (2026-11-22). Gemini's terms on the use of its output have not been checked yet:
  confirm them (and that the output may ship under this firmware's GPL-3.0 as part of its art) before a release.
- The gem icons (app/ui/gem_icons.h, from assets/crystals/src/*.jpg by tools/gen_crystals.py): sprite sheets made by the
  project's author with Google Gemini from their own prompts (2026-11-23; DIAMOND, AMETHYST GEODE, CALCITE 2026-11-29). The same open question about Gemini's terms
  as the grotto's applies.
- The lattice (app/ui/view.c) is drawn in code with h1's primitives (app/h1/): no stored art.
