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

## Start here (2026-12-08, latest: PUBLIC DOCS written, committed locally, NOT pushed; NEXT: the user's pick)

**State.** README.md, docs/MANUAL.md (the one manual: app/docs is now a symlink to ../docs so fm1-base's site build still finds it), BUILDING.md, CONTRIBUTING.md and an updated LICENSING.md are in, with 34 screens of the host simulator in docs/img/ (palette PNGs at 2x, 376 KB in all; the hero is three of them side by side). `./build.sh`, `./build.sh --host` and tests/basic.txt pass. Nothing is pushed: say "push" and it is a plain `git push` (check `git log -1 --format=%ae` first).

**The brief's names were stale; the docs follow the code.** The four knobs are GEM, PATTERN, AGE, IMPURITY (HEAT and GROW are gone, DESIGN §1.5); the generator is the SEQ > IDEA page (37 genres, THROW), not a GEN page; there are 26 engines (not 31: that is Yehnah's store numbering) and 1,104 presets (counted from the *_NP defines and the PRESETS list); 4 tracks, 5 roles (CHORDS BASS LEAD DRUMS GUITAR). MIDI is in only (USB, TRS, Bluetooth); no MIDI out and no clock yet. `app/words.tsv` is still the template's three words (screen-reader text for the pages is not written).

**Docs to keep true:** the README's engine table and counts, the manual's pages (regenerate pictures by running app/tests/*.txt, then docs/img names are in the commit); docs/PRESET-DUMP.md and DESIGN.md are older builds (DESIGN §9.1's tables still list the pre-ASSIST pages).

**Not done / open (carried over, the user's call):** the same list as before (assistant listening and tuning, device check of ASSIST and GLO, LITE richer, preset duplicates, iconic sounds batch 2, the m-pyre study, README / LICENSING with any new third-party material). Also new: a screen-reader words.tsv, photos of the hardware if the user supplies them, and the Gemini terms for the gem icons (LICENSING.md).

Next session: "Read the Start here section of HANDOFF.md, then <push the docs | listen to / tune the sound assistant | device check of ASSIST and GLO | the screen reader's words.tsv>."
