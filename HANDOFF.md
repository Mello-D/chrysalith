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

## Start here (2026-12-11, latest: ALLOY table banks + RANDOM movement + rows-of-four edit pages everywhere; NEXT: the user's report from the unit, then their pick)

**State (all committed locally, up to c1f910d, NOT pushed; the installer is current).**
- **ALLOY grew (2026-12-10..11):** X1..X8 matrix targets (X5..X8 live in bits 9..14 of slots 0..3's word0, FX_ALX5..8; mod.c MD_X5, engine hook modx k 0..7, 0xFF new block); a second wavetable bank VOCAL+ (OO AH EE, two digital frames, metal, two sync saws; AL_TAB3..5, tools/alloy_tables.py bank2(); picked by a TABLE slot's BANK, the WAVE tuning field, FX_ALT+3 per slot); six table presets (VOWEL PAD, CHOIR KEYS, DIGI LEAD, METAL BELL, SYNC TABLE, DIGI BASS: the user asked for these, the "no presets" note otherwise stands); gem icons nibble-packed to free app space.
- **RANDOM (al_gen / al_g_move, eng_alloy.c):** TYPE (ANY BASS LEAD PAD KEYS PLUCK FX ARP; AL_TY, FX_ALY) and now MOVEMENT: one to three matrix routes (LFO or envelope or velocity on a table position, pulse width, sync ratio, FM index, saw spread, filter cutoff), a second source tuned off, the table's bank, sends by type (AL_TX). tools/alloy_roll_stats.py rolls seeds on the host and scores MOVE (spectral-centroid wander), RICH (partials), DULL: before, MOVE median 0 and 23% DULL for ANY; after about 0.07 and 3%. The user heard the TYPE renders: "the sounds are all pretty good"; PLUCK decay lengthened (env 0,72,0,45) and they are fine with short plucks as long as they can be made longer.
- **EDIT / ENV / LFO pages are rows of four for EVERY engine (user's design, 2026-12-11):** three rows on screen (view.c vw_ed_rows), SELECT moves the row, K1..K4 are the cells, no K1 scroll. edit.c: ed_pg groups, ed_row() cuts a group of more than four into rows shared out evenly (5 = 3+2, 13 = 4+3+3+3), so the page count is rows, not groups (no ED_MAXPG limit on rows). synth_edit_four() is now always 1; ED_LIT/ED_K0 in play.c stay (4 / 0). HOME-held reset keys: F3 G3 A3 B3 = K1..K4 (keys 0 2 4 6), C4 page, D4 all. FX held: K3/K4 are AGE/IMPURITY on the lit row. ALLOY's own groups are split in ed_pg_build (MODULE/ROUTE/AMOUNT, SET, TUNE per slot, MOD TO x2). Tests rewritten for it (edpages.txt, guitar_edit.txt, the edit blocks of basic.txt, alloy.txt).
- **Build:** device build ok, app slot ~1.3 KB spare, SRAM free 8,212 B vs 8,192 kept (20 B margin: anything RAM-adding needs room made first: ui.ecol, ED_MAXPG, mod_begin RAM code are the tight spots). Host tests all pass except the old demo.txt (nev0 == 4, got 2, pre-existing).
- **Not verified on the unit:** X5..X8, BANK / VOCAL+, TYPE rolls and movement, the new presets, the rows-of-four screen (checked only in host screenshots, touch not checked), VOICES/COST/LEFT, ALLOY's voice cost (still a host estimate).
- **Open ideas (none started):** hide OFF slots in ALLOY's EDIT; RANDOM per-slot lock; sound-assistant words for ALLOY/SUPER; comb filter (RAM), 4-op FM, per-voice ensemble; a dull-roll gate in al_gen (re-roll when the movement is static); more movement variety (per type routes are first guesses); investigate demo.txt nev0.
- **Rules in force:** measure before changing; never claim a sound is good (they judge); RMS-matched renders posted as files; propose then wait for anything that changes what a control does; read the whole ./build.sh tail for FAIL / "checks failed" (not just "ok image"); one local commit per change with tests; never push unless told "push"; trailer "Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"; treat the user's name/email as private.

Next session: "Read the Start here section of HANDOFF.md, then <the user's notes from the unit on the new rows and rolls | hide OFF slots | RANDOM lock | dull-roll gate | sound assistant words for ALLOY>".
