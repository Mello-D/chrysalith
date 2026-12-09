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

## Start here (2026-12-09, latest: ALLOY, the chained "mega synth" engine; HYBRID retired; NEXT: the user's pick)

**State.** ALLOY (app/yh/eng_alloy.c, ENGI_ALLOY 13, GPL-3.0-only, ours; proposal and every decision, measurement and the user's verdicts: docs/ENGINE-PROPOSAL-MEGA.md) is built, tested in the host, 12 presets (tools/alloy_presets.py is their source; trims by hand from RMS of each note's first 500 ms). It has up to 7 saws (SUPER's oscillator) plus BASIC (SAW, SQUARE, TRI, SINE or **TABLE**: 8-frame wavetable with POS, OCT and four WARP read modes BEND MIRROR SYNC WRAP + AMT, tables in the resource region) through four stage slots in any order (FILTER, DRIVE, FOLD, LADDER); the modulation matrix's SHP moves POS. All commits are local; **nothing pushed since SUPER** (push only on "push", only main). **HYBRID is retired** (engine 29 reserved, plays as ANALOG's first): the app slot has ~13.5 KB free (image 568,064 of 581,564 B), free RAM 11,284 B.
- **The user's verdicts:** BEND BASS good; the first table presets "plain" -> the SHP motion (LFO/ENV on POS) made them "less plain" (not yet heard with effects on the unit). The table is duller than the Python sketch (24 harmonics vs 160, storage; accepted: revisit with the freed space, e.g. longer frames for the low copy). WARP's roughness on bright frames is the content, not a defect (sine frame is smooth).
- **Not done:** (1) WARP amount not modulatable (only POS); (2) the string bank / RESONATOR upgrade (a first attempt to make the layer ring in the host failed); (3) phase shaper / folder-as-source / ring mod / FM source (the keys and bells HYBRID gave up need FM, additive, formant); (4) the ladder's -57 dB floor, BASIC triangle aliasing, user-preset round trip and SOUND page not checked; (5) real vcost never benched on the unit; (6) README/MANUAL/site call ALLOY "in development"; sound assistant has no words for ALLOY/SUPER; level_adjust.h has no LVL_ALLOY; (7) tools mentioning HYBRID (renders, audit, assist, costs) were not updated, and tools/gen_preset_xt.py fails on FM6 / DX ORCHESTRA (before this work): preset_xt.h was edited by hand; (8) tests: demo.txt fails (nev0) as before.
- **The user's rules in force:** measure before changing; never claim a sound is good; RMS-matched renders posted as files; propose then wait for anything that changes what a control does; where the thing sounds so by its nature, build textbook behaviour and say so (memory known-behaviour-default).

Next session: "Read the Start here section of HANDOFF.md, then <the next ALLOY module (FM / ring / phase shaper source) | modulate WARP | the string bank | a second preset set | the sound assistant's words | the device check>."
