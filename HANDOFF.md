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

## Start here (2026-12-08, latest: FIRST PUBLIC PUSH DONE (github.com/Mello-D/chrysalith, main 34ffb36); NEXT: the user's pick)

**State.** CHRYSALITH is public. `./build.sh` (device: image 570,456 B, SRAM spare 8260 B) and `./build.sh --host` with tests/basic.txt both pass clean (no known failures any more); the device build has not been run on hardware since the ASSIST row and GLO redesigns, and little of the sound work has been listened to.

**What changed for the push (2026-12-08).**
- `base/` (fm1-base f908d83 + felucca-bsp 7b77bfb, both MPL-2.0) is now VENDORED: plain files, no submodule, our edits included (LCD panel init, Yehnah's LED levels). Edit it in place; commit like any other file. `base/.toolchain` is a local symlink, ignored; `base/.venv` and the toolchain are set up by `base/tools/setup_toolchain.sh`.
- History was squashed to one commit (author `Mello-D@users.noreply.github.com`), merged with GitHub's stub "Initial commit". The old 463-commit history is local only (branch `old-history`, other local branches, and `~/fm1/chrysalith-full-history-2026-12-08.bundle`). **Push only `main`; never `--all`** (the old commits carry a personal email and paths).
- The 14 DX7 ROM1A voices were dropped (licence unknown); `tools/add_fm6_voices.py` is gone; yehnah_fm6.h is generated again. Nothing may be added from a source whose licence isn't stated: LICENSING.md lists every part.
- `app/yh/UPSTREAM.md` lists every edit to a copied file (also eng_wheel / eng_lofi / eng_kalimba / eng_modal / SM_CRASH, SM_RIDE); `tools/sync_yh.sh` warns it overwrites them. Upstream pin: Yehnah's working copy `~/JIANT` at 838505b.
- The 44 top-level `app/*.png` screenshots are untracked (ignored by /app/*.png; docs/img/ ones stay). `.claude/agents/checker.md` is tracked; `.claude/worktrees/` is ignored. Our source files carry `SPDX-License-Identifier: GPL-3.0-only`; give new ones the same.
- The post-commit hook (tools/githooks, tools/setup_hooks.sh once per clone) still refreshes the emulator and installer; the hook is per clone, so run setup_hooks.sh in any fresh clone.

**Pushing from here on.** Plain `git push` (main tracks origin/main). Keep commits free of personal paths, emails and tokens (this clone's git user.email is the noreply address, 2026-12-08; keep it). Check `git log -1 --format=%ae` before pushing.

**Not done / open (carried over, the user's call):**
1. **Listen to and tune the SOUND ASSISTANT** (HOME's fifth page: one scrolling row of 22 words, K1 scrolls, K2..K4 the lit words' amounts, OCT+ keeps, OCT- puts the kept sound back; tables in tools/assistant/words.json -> `tools/gen_assist.py` -> app/synth/assist_tab.h). Weak: THICK, FUZZY off JUNO, PUNCHY on fast attacks. Nothing heard yet.
2. **Device check** of ASSIST, the GLO redesign (five row-pages, four direct cards), CPU / PEAK with LOAD = FULL / LITE / ECO (LITE is the sweet spot: CEIL 50 / 69 %); backlog 1: LITE richer.
3. Preset duplicates: which removals to apply (docs/PRESET-DUPES.md; 42 A/B WAVs in app/build/dupes-ab/, unjudged). Iconic sounds batch 2; the m-pyre sound study (github.com/historyofsky/m-pyre); wavetables only if RAM is freed (spare is 8260 B, all of it kept).
4. README is now a public one (status, licence, built-on): keep it true as features land; LICENSING.md and firmware.json credits (app/fm1.toml is their source) must follow any new third-party material.

Next session: "Read the Start here section of HANDOFF.md, then <listen to / tune the sound assistant | device check of ASSIST and GLO | LITE richer | the m-pyre sound study>."
