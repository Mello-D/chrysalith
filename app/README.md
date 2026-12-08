# app/

CHRYSALITH's app on fm1-base (build steps 1 to 3, the playable core and the track model: docs/DESIGN.md §12).

| Path | What |
| --- | --- |
| `app.h`, `app.c` | the contract with the platform (`app_init`, `app_render` ...: `base/include/plat.h`), the tracks' state and sounding; one unity build that includes the `.c` files below |
| `crystal/crystal.c` | the eight crystals: their routes from the four controls into the verb vector, the fallbacks, the hidden values, the dice |
| `inst/` | the instruments: each one's verbs in its own physics (FM6 first), and the crystal each preset suits |
| `crystal/tiers.c` | the set's scale, the chords' tiers for BASS and LEAD, the WHITE / LIGHT / GUIDE key maps |
| `seq/` | the sequencer: REC and PLAY, patterns of up to 64 steps, chords as chord IDs |
| `ui/play.c`, `ui/shell.c` | the play page (panel, key lights, screen); the template's helpers |
| `fm1.toml` | the build: name, identity, USB names, Bluetooth on fm1-base's own stack |
| `crystal/` `synth/` `yh/` `ui/` | see each directory's header or README |
| `tests/` | host simulator scenarios (`./build.sh --host`, then `build/host/chrysalith_host tests/basic.txt OUT`); `demo.txt` renders the firmware into WAVs for listening |
| `docs/`, `site/`, `words.tsv` | the manual, the site page, the screen reader's words (still the template's) |
