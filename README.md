# CHRYSALITH

*Chrysalith: chrysalis + lith, a stone that grows.*

A firmware for the M-VAVE FM-1 that grows songs like crystals. A song starts as a melt (noise, no key), nucleates
from a seed, grows into structure and anneals into an ending.

Each track has four controls (LATTICE, AGE, IMPURITY, HEAT) and a seed: the whole of an idea, tiny, deterministic and
shareable. GROW turns an idea into a song by advancing its age. The screen shows the crystals growing as the notes play.

**Status:** a working firmware, not yet a finished one. It plays and sequences on the device (four parts, 31 synth
engines with their presets, drums, effects, chords, songs, Bluetooth MIDI), it has a sound assistant, and the idea
generator grows songs from a seed. Most of the sound design has been checked by measurement and by ear on the host
simulator; much of it has had little time on a real FM-1. Expect rough edges, and please report them.

**Licence:** GPL-3.0-only (see `LICENSE`). The platform in `base/` is MPL-2.0 and some engines and samples carry their own
licences (MIT, Apache-2.0, CC0); `LICENSING.md` lists the origin of every part. The Bluetooth stack is fm1-base's own:
nothing of JieLi's closed libraries is linked.

**Built on** [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) (hugelton), vendored in `base/` with this project's changes, and
on [Yehnah](https://github.com/Mello-D/yehnah)'s engines and presets. Thanks to everyone credited in `LICENSING.md`.

## Layout

| Path | What |
| --- | --- |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) and felucca-bsp, vendored with our changes (MPL-2.0; no submodule): the platform (screen, keys, audio, MIDI over USB, TRS and Bluetooth, storage, updates, the host simulator and browser emulator, the build) |
| `app/app.c`, `app/app.h`, `app/fm1.toml` | the app's contract with the platform, and its build settings |
| `app/crystal/` | the generator: ideas, hidden values, harmony, rhythm, GROW |
| `app/synth/` | the sound: one -O2 unit around the engines from `yh/`, its own voices, mixer and effects |
| `app/yh/` | engines, presets and chord sets copied from [Yehnah](https://github.com/Mello-D/yehnah) (`UPSTREAM.md`) |
| `app/ui/` | the play page and the crystal view |
| `app/res/` | the resource region (fm1-base's): its payload (`mkres.py`: the SMPL samples), written by the installer after an update, and its reader |
| `app/plate/` | the reverb: Mutable Instruments' plate (MIT), ported to C |
| `tools/shootout/` | renders phrases through the synth as WAV files, for judging the sound by ear |
| `tools/sync_yh.sh` | brings the listed Yehnah files across from a checkout at the pinned commit |

## Build (Linux or WSL2)

    git clone https://github.com/Mello-D/chrysalith
    cd chrysalith
    sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python    # pinned, into base/.toolchain and base/.venv
    ./build.sh                                                       # app/build/chrysalith.fwsc
    ./build.sh --host                                                # the host simulator

The fonts need Pillow with raqm (`sudo apt install libfribidi0 libraqm0` on Ubuntu).

## Install

From Windows (USB MIDI is not reachable from WSL), with `py -m pip install mido python-rtmidi`:

    py \\wsl.localhost\Ubuntu\home\USER\fm1\chrysalith\base\tools\fm1_install.py \\wsl.localhost\Ubuntu\home\USER\fm1\chrysalith\app\build\chrysalith.fwsc

If the FM-1 ever won't start, hold REC while switching it on for update mode.

## Test, then install

Needs Emscripten (`emcc`) once: an emsdk in `~/emsdk` (or `EMSDK=DIR`); the scripts put it on PATH themselves.
Run them in WSL; the pages open in Chrome or Edge on Windows (`localhost` is forwarded).

1. **Test in the emulator**: `./test.sh` builds the browser emulator (screen, panel, sound) and serves it with caching
   off. Open <http://localhost:8000/>, press "Switch on" (the browser needs one click before it plays sound).
   Edit, run `./test.sh` again, reload. (`./test.sh PORT` for another port.)
2. **Install the same build**: `./install.sh` makes a release package (`app/build/chrysalith-0.1.fwsc`, the same code),
   the local site with the installer (`build/site`) and serves it. Open <http://localhost:8001/install/>, connect
   the FM-1, install (Web MIDI: Chrome or Edge). `./install.sh VERSION PORT` changes the version or port. The
   installer wants a release build, which is why it isn't `app/build/chrysalith.fwsc`.

**Automatically after every commit**: run `tools/setup_hooks.sh` once per clone. A post-commit hook then runs
`tools/refresh.sh`, which rebuilds and restarts both servers (8000 and 8001) in the background; see `build/refresh.log`.

The emulator is also at `/emu/` and the manual at `/manual/` on that site. Not in the emulator: the screen
reader's voice (needs fm1-reader: `base/tools/setup_toolchain.sh --only fm1-reader`).

## Licence

GPL-3.0-only: see `LICENSING.md`.
