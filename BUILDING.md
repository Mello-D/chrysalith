# Building CHRYSALITH

The device build makes these files in `app/build/`:

| File | What |
| --- | --- |
| `chrysalith.fwsc` | the installable package (app + update loader) |
| `chrysalith.bin` | the firmware app |

(`./build.sh` prints the exact names and sizes at the end, and checks that the image fits, that SRAM is not over budget and
that no 64-bit multiply is inlined beside a load: see the CPU erratum in `base/bsp/docs/CPU.md`.)

## What is in the tree

`base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) with [felucca-bsp](https://github.com/hugelton/felucca-bsp),
**vendored**: plain files, not a submodule, with this project's edits in them (the LCD panel start-up, Yehnah's LED levels).
Edit them in place and commit as usual. `app/` is CHRYSALITH: `app/app.c` is the contract with the platform, `app/crystal/`
the gems and effects, `app/synth/` the sound, `app/yh/` the engines copied from Yehnah, `app/ui/` the screens,
`app/seq/` and `app/song/` the sequencer and songs, `app/tests/` the simulator's scripts.

## Prerequisites (Linux x86-64, or WSL2)

The JieLi toolchain is Linux x86-64 only. On Windows use WSL2; on macOS the build is not set up.

1. Python 3 and Pillow with raqm (the fonts are rasterised at build time): `sudo apt install libfribidi0 libraqm0` on
   Ubuntu, and Pillow in the build's own virtual environment (the next step).
2. The pinned toolchain, the AC79 SDK (Apache-2.0; the package uses three of its files) and the Python environment, all
   fetched into `base/.toolchain` and `base/.venv` (neither is committed):

   ```
   sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python
   ```

   `base/tools/setup_toolchain.sh` with no arguments fetches more (Node for the web tests, the screen reader).
   `JIELI_TOOLCHAIN` and `AC79_SDK` point the build at toolchains you already have.
3. Emscripten (`emcc`) only for the browser emulator: an [emsdk](https://github.com/emscripten-core/emsdk) in `~/emsdk`
   (or `EMSDK=DIR`); `tools/emsdk_env.sh` puts it on the path for you.

## Build

```
./build.sh                # the device build: app/build/chrysalith.fwsc
./build.sh --host         # the host simulator: app/build/host/chrysalith_host
./build.sh --web          # the browser emulator: app/build/emu
./build.sh --release 0.1  # a release build: app/build/chrysalith-0.1.fwsc
```

`app/fm1.toml` holds the build's settings (the name, the units built at -O2, the second core, Bluetooth with fm1-base's
own stack, the resource region) and every key is documented at the top of `base/tools/build.py`. Keep
`ble_stack = "own"`: JieLi's Bluetooth libraries are closed and cannot be linked to a GPL firmware.

The generated sources (the assistant's table `app/synth/assist_tab.h` from `tools/gen_assist.py`, the gem icons from
`tools/gen_crystals.py`, the preset tables from `tools/gen_presets.py`) are committed; run those scripts only when you
change their inputs.

## The host simulator

`./build.sh --host` builds the same app against a simulated FM-1. A script drives it: key presses, knob turns, waits,
`shot NAME.png` (a screenshot of the 240 × 240 screen) and `expect WHAT OP N` (a check against the app's state):

```
app/build/host/chrysalith_host app/tests/basic.txt app/build/host
```

The scripts are in `app/tests/`. Each runs in seconds, prints `ok` or `FAIL` for every `expect`, and ends with
`EXPECTATIONS FAILED` if one failed. The screenshots land in the output folder and are what `docs/img/` is made from. Other
commands list what a track offers (`pages T` lists the EDIT, ENV and LFO pages of a track).

## Tests

Before each commit:

```
./build.sh                                                   # the device build and its checks
./build.sh --host
app/build/host/chrysalith_host app/tests/basic.txt app/build/host
```

`basic.txt` covers the keys, tracks, roles, the sequencer, songs, effects, the pages and EDIT. The other scripts in
`app/tests/` cover one topic each (`assist.txt`, `idea.txt`, `edpages.txt`, `seq128.txt`, `guitar*.txt`, `userpre.txt`,
`lmoves.txt` ...); run the one for the area you changed.

`tools/shootout/` renders phrases through the synth as WAV files, for judging a sound by ear. Nothing here replaces
listening.

## Browser emulator and installer

```
./test.sh            # builds the emulator and serves it at http://localhost:8000/ (Chrome or Edge; click once for sound)
./install.sh         # a release package, the local site with the installer, served at http://localhost:8001/install/
```

`./test.sh PORT` and `./install.sh VERSION PORT` change the port or the version. The installer wants a release build, which
is why it is not `app/build/chrysalith.fwsc`. The manual is on that site at `/manual/` (it is `docs/MANUAL.md`), the
emulator at `/emu/`.

To rebuild both after every commit, run `tools/setup_hooks.sh` once per clone. A post-commit hook then runs
`tools/refresh.sh`, which rebuilds and restarts both servers in the background (the log is `build/refresh.log`).

## Install

From the browser: the local installer above (Chrome or Edge; the FM-1 connected by USB).

From the command line (`pip install mido python-rtmidi`):

```
python3 base/tools/fm1_install.py app/build/chrysalith.fwsc
```

USB MIDI is not reachable from WSL: run the installer with Windows' Python, pointing at the file through
`\\wsl.localhost\<distribution>\...`.

If the FM-1 will not start, hold **REC** while switching it on for update mode. Installing firmware is at your own risk.

## Updating the Yehnah files

`app/yh/` holds files copied from [Yehnah](https://github.com/Mello-D/yehnah). `tools/yh_files.txt` lists them and the pinned
commit; `tools/sync_yh.sh YEHNAH_DIR` copies them from a Yehnah checkout at that commit. **It overwrites our edits to some
of them**: `app/yh/UPSTREAM.md` lists every edit, so commit first, sync, then read the diff and apply the edits again.
Do not rewrite a copied file; adapt it in `app/yh/yh_compat.h` where you can.

## Publishing on GitHub Pages

`.github/workflows/emulator.yml` publishes the site to Pages. The emulator is `main` as it is, rebuilt on every push.
The **installer** goes up only when a file named `STABLE` exists at the root: one line, `COMMIT VERSION` (for example
`6c3a4dd 0.1`). That commit is built as a release with JieLi's toolchain, and the site gets its installer page, package
and manual (`base/tools/make_site.py`, as `./install.sh` does locally); the emulator stays `main`'s. To publish a new
installer, change `STABLE` and push (or run the workflow by hand); delete `STABLE` to take it down. If the installer's build
fails the emulator is still published. The front page is `site/index.html` (hand-written, with the pictures of `docs/img/`; its installer and manual links show only when the site has them). Set Settings > Pages > Source to "GitHub Actions" once. Do not publish the
installer before the build has been tried on a real FM-1.
