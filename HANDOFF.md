# HANDOFF: CHRYSALITH, a generative firmware for the M-VAVE FM-1

This file is the live brief and stays short: the working rules and ONE "Start here" section. When a session ends,
replace "Start here" (move the old one into HANDOFF-ARCHIVE.md, creating it the first time).

## Working rules (the user's, as in Yehnah's HANDOFF.md, 2026-10-26; adapted 2026-11-22)

1. **One topic per session.** When a topic's work is committed (or the user's batch of notes is done), stop and give the
   user a ready-to-paste prompt for a new session ("Read the Start here section of HANDOFF.md, then <the next topic>").
   Update "Start here" first so the new session has what it needs.
2. **Ask nothing unless truly blocked**: pick sensible defaults and note them here. Design decisions that change what
   the instrument IS (the controls, the sound's character) are the user's: propose, then wait.
3. **Image checks are fine** when the work is visual (the host simulator's screenshots, app/build/host/*.png), kept
   targeted. **Listening is the user's**: render WAVs (tools/shootout) and send them; never claim something sounds good.
   **Every render WAV is posted in the conversation as a playable file** (the app's send-file, one card per file or
   small batch, with a caption saying what it is), not only written to a folder (the user, 2026-11-22). If the files
   don't reach the user (in a side session they didn't), open the renders folder in File Explorer for them (the app's
   reveal-path) and say which files to compare.
   **A render's shape** (the user, 2026-11-23): OFF, then 100, back to back, then 100 sweeping steadily down to 0;
   100 must be obvious. (A choice, like K1's: a default, OFF then each choice, short.)
4. **Tests**: `./build.sh` (the device build and its checks) and `./build.sh --host` then
   `app/build/host/chrysalith_host app/tests/basic.txt app/build/host` (seconds) before each commit.
5. **Short messages, short reads.** Read only the lines needed (grep / sed -n ranges), not whole files or logs.
6. **Commit locally only; push only when asked** (remote to be: github.com/Mello-D/chrysalith, not added yet).
7. **No saved-data compatibility needed** until the user says they keep songs: settings and ideas may change format.
8. Scratch files in the session's scratchpad, not the repo.
9. **Every commit refreshes the emulator and the installer** (the user, 2026-11-23): the post-commit hook
   (tools/githooks, switched on by tools/setup_hooks.sh, once per clone) runs tools/refresh.sh, which rebuilds and
   restarts the emulator (http://localhost:8000/) and the installer (http://localhost:8001/install/); log
   build/refresh.log. After committing, check that log and tell the user both URLs are current. If the hook isn't on
   (fresh clone), run tools/setup_hooks.sh, or tools/refresh.sh by hand.

## The project's own rules

- **Licence GPL-3.0-only; Bluetooth on fm1-base's OWN stack** (`ble_stack = "own"`). Never JieLi's closed Bluetooth or
  WiFi libraries (a GPL firmware can't ship linked to them). LICENSING.md lists every part's origin.
- **app/yh/** holds files copied from Yehnah (~/JIANT, Yehnah's working copy, pinned 838505b): copy, don't rewrite; adapt in
  yh_compat.h; any edit to a copied file is listed in app/yh/UPSTREAM.md (tools/sync_yh.sh re-copies them).
- **The FM-1's CPU erratum**: no 64-bit multiply inlined beside a load (base/bsp/docs/CPU.md). The build checks it
  ("no 64-bit multiply inlined beside a load" must stay); use yh_mulsh-style noinline helpers. No `double` (single FPU).
- **New generator code in its own modules** (app/crystal/), apart from the synth (app/synth/) and the UI (app/ui/).
- **Chords are stored as a chord ID** (set * 12 + chord over Yehnah's sets: synth_chord_on), never by widening steps.
- Not to be confused with FRASIL (styvesgoupil/frasil, an ice-themed drone firmware): a different concept.

## Start here (2026-12-08, latest: DOCS AND PAGES LIVE, pushed (main 68c3880); NEXT: the user's pick)

**State.** Everything is pushed. Public docs: README.md, docs/MANUAL.md (the one manual; `app/docs` is a symlink to `../docs` so fm1-base's site build finds it), BUILDING.md, CONTRIBUTING.md, LICENSING.md (m-bootloader and Barlow added), 37 simulator screens in docs/img/ (palette PNGs at 2x; hero, the AGE and IMPURITY crystal-*.png). `./build.sh`, `./build.sh --host` and tests/basic.txt pass. The brief's old names were stale and the docs follow the code: the knobs are GEM, PATTERN, AGE, IMPURITY (no HEAT or GROW), the generator is SEQ > IDEA (37 genres), 26 engines and 1,104 presets, 4 tracks with 5 roles, MIDI in only (USB, TRS, Bluetooth; no out or clock). `app/words.tsv` is still the template's three words.

**GitHub Pages (https://mello-d.github.io/chrysalith/, Settings > Pages > Source "GitHub Actions").** `.github/workflows/emulator.yml` runs on every push to main: it builds the emulator from main, copies `site/index.html` (the hand-written front page) and docs/img, and deploys. **The installer, package and manual go up only when the file `STABLE` (one line, `COMMIT VERSION`) exists**: that commit is built as a release with JieLi's toolchain (retries and a cache for the Gitee downloads) and made into a site by base/tools/make_site.py, with the emulator still main's. `STABLE` now reads `4f409f8 0.1`. **To publish newer docs, pages or a new installer, commit, push, then set STABLE to that pushed commit and push again** (the site's manual and installer page are the STABLE commit's). Delete STABLE to take the installer down. The installer step is `continue-on-error`: a green run can hide a failed installer, so check the step's outcome (`gh run view RUN --json jobs`) and the URLs, not the run's colour. Checked live: install/, firmware/chrysalith-0.1.fwsc, manual/, emu/ and the licence links all return 200; none has been opened in a browser or tried on a unit.

**Before anyone is pointed at the installer:** the build has not been run on a real FM-1 since the ASSIST and GLO redesigns; the package identity `FM-1_74` (app/fm1.toml) is provisional until checked against the FM-1 Firmware Hub; the gem icons and the grotto backdrop were made with Gemini and its terms are unconfirmed (LICENSING.md, Art).

**Pushing:** plain `git push` of main only, and only when the user says "push" each time (check `git log -1 --format=%ae` is the noreply address). Never `--all`.

**Docs to keep true:** README's engine table and counts, the manual's pages (screens come from app/tests/*.txt run in the host simulator, ASSIST's from a short script of K1..K3 turns after SELECT 4; the AGE and IMPURITY pictures from K3 / K4 turned 40 on CRYSTAL); docs/PRESET-DUMP.md and DESIGN.md are older builds (DESIGN §9.1's tables predate ASSIST).

**Not done / open (carried over, the user's call):**
1. **Listen to and tune the SOUND ASSISTANT** (HOME's fifth page, 22 words; tables in tools/assistant/words.json -> tools/gen_assist.py -> app/synth/assist_tab.h). Weak: THICK, FUZZY off JUNO, PUNCHY on fast attacks. Nothing heard yet.
2. **Device check** of ASSIST, the GLO redesign and CPU / PEAK with LOAD = FULL / LITE / ECO (LITE is the sweet spot); backlog: LITE richer.
3. Preset duplicates (docs/PRESET-DUPES.md; 42 A/B WAVs in app/build/dupes-ab/, unjudged). Iconic sounds batch 2; the m-pyre sound study; wavetables only if RAM is freed (spare 8260 B).
4. A screen-reader `app/words.tsv` for the real pages; photos of the hardware if the user supplies them; MIDI out and clock if wanted.

Next session: "Read the Start here section of HANDOFF.md, then <listen to / tune the sound assistant | device check of ASSIST and GLO | the screen reader's words.tsv | LITE richer>."
