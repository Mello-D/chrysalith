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

## Start here (2026-12-09, latest: ALLOY feature-complete on the host and documented; NEXT: bench on the unit, then the user's pick)

**State.** ALLOY (app/yh/eng_alloy.c, ENGI_ALLOY 13; proposal and measurements: docs/ENGINE-PROPOSAL-MEGA.md; user description: docs/MANUAL.md "ALLOY, the build-your-own engine") is eight slots run in order on two buses, 19 module numbers (core.h ALM_*: sources SAWS SAW SQUARE TRI SINE TABLE FM NOISE PULSE SYNC; processors FILTER LADDER HIPASS DRIVE FOLD CRUSH TUBE FORMANT), join modes ADD / MULT / > FM, sources level-matched by RMS, FOLD/DRIVE/TUBE 0 = bypass. All of it is local commits on main (about 11 unpushed; push only on "push").
- **Modulation.** Matrix X1..X4 (MD_X1) reach any slot's S setting through the "MOD TO" rows (engine hook modx; per block). A voice's own sources (ENV, VEL, KEY, RAND, ENV 2/3) on X1..X4 act per voice (vmod_t.x, mod.c mod_voice, added to the track's xo in al_render).
- **RANDOM.** Row RANDOM = SEED (0 off, 1..127) and SIZE (2..8): P_ALSD, P_ALSZ, engine hook onput -> al_gen fills the slots (deterministic, cost <= 10 by alloy_cost in voice.c, at most two filter-type stages in a row). Swept all seeds x 6 sizes: none silent, none clipping. ed_restore / synth_edit_unpack apply the seed first so later edits go over it.
- **FORMANT.** Module 18: three parallel TPT band-passes at male A E I O U formants (AMOUNT = VOWEL morph, S1 RES, S2 SHIFT +-1 octave), measured peaks within 1 % of the table, cost 2. Processors run at 44.1 kHz (sources at 88.2 kHz then decimated).
- **Tuning (2026-12-09).** Each source has SEMI, FINE, RESET (key sync) and, for SAWS, WAVE (saw / square / tri / sine): one extra word a slot (P_ALT0..7, fields FX_ALT + 4 * slot + field, two's complement by FMX_SGN). Raw ids >= P_COUNT moved by 8 (slot field ix base 409, FX_ALT ix 469).
- **PHASER.** Module 19: four first-order all-passes swept by a sine LFO (MIX = AMOUNT, RATE, DEPTH, CENTER, FDBK), cost 1; measured notches and a moving sweep.
- **Gaps left from the review of what a synth has:** per-source stereo (engines are mono: needs a stereo voice path), a comb filter (RAM), a second wavetable (material), per-slot envelopes (ENV 2/3 on X1..X4 cover it).
- **ALLOY VOICES / COST / LEFT (2026-12-10):** the part's VOICES (FX_ALV, P_AL24's top four bits, 0 = 4) and an allowance of 24 units (ALLOY_ALLOW) against VOICES x alloy_vcost; ed_put refuses an edit (module, S1, S3, VOICES) that takes it over; loads and RANDOM set VOICES by al_fit; ed_get computes COST (FX_ALC) and LEFT (FX_ALL). A unit is ~12.5 host ticks a voice (50 for a chord of four). Heavy presets (TABLE PAD, FM BELL...) now hold one voice. The device's real figures: unit readings so far are in the entries below.
- **ALLOY's voice weight is measured now (2026-12-09, voice.c alloy_vcost):** ticks a sample per module from the host bench (tools/bench; one SAW 164, SAWS x5 278, SQUARE 215, TABLE 464 (+110 warp), FM 819, FILTER +144, LADDER +235, FORMANT +184, PHASER +132, HIPASS +74, FOLD +94), ~50 ticks a unit, ANALOG 4. alloy_cost stays RANDOM's own budget (the same seeds, the same sounds). FM and TABLE patches now hold fewer voices under the 40 budget (a TABLE PAD chord of three keeps two; LOAD FULL gives 56). Unit readings so far (the first chord of the default set, 5 saws): ALLOY 37-39 % CPU, SUPER 62 % before its side saws went to the note rate.
- **APP SLOT IS FULL (2026-12-09).** The app slot is 581,564 B (fm1pkg_make.APP_SLOT); from FORMANT's commit to the PHASER's the device build FAILED that check (images 581.7 to 589.1 KB) and was reported as built because only the `ok image` line was read: ALWAYS read the whole `./build.sh` tail for FAIL / `checks failed`. Fixed by: ALLOY's code at `minsize` (al_render, the sources, al_proc, al_gen ...: NOT BENCHED on the unit, expect ALLOY's CPU to be somewhat higher than the estimate), ALLOY's field descriptors shared by slot (params.c fmx_desc), AS_MOVES deduped (gen_assist.py), al_g_set table-driven, fmx_geta / fmx_seta out of line for the two's-complement tuning fields, and a field-by-field copy of vmod_t in voice.c (a struct copy became a memcpy call from RAM code). Image now 580,636 B, 928 B under the slot. Bench ALLOY on the unit; if too slow, take minsize off al_dec / al_src_saws first (about 840 B).
- **Tests.** alloy.txt (slot ids ix = 401 + 7 * slot + field, id = 4096 + ix; RANDOM seed id 352, size 353; matrix slot 5 = ids 4315..4317); all area scripts pass except the old demo.txt (nev0, pre-existing). Measurement scripts in /tmp/claude-1000/al/val (run.py) are not in the repo.
- **Not done.** (1) NOTHING HAS BEEN HEARD OR TIMED ON THE UNIT: the voice cost (alloy_cost) is an estimate from host timings; bench an 8-slot chain with LADDER, FM, FORMANT. (2) RAM: free 9,076 B vs 8,192 spare, so a comb filter will not fit without making room. (3) EDIT page rows show OFF slots. (4) RANDOM has no per-slot lock and does not set X targets. (5) No second wavetable (an extra table only helps with different material: render the existing table's sweep first). (6) The sound assistant: ALLOY has slot-aware moves (ASF_SLOT, alloy_target, words.json AL_*; satcheck results in tools/assistant/VOCAB.md); SUPER has none beyond the generic words. (7) demo.txt nev0 failure not investigated.
- **The user's rules in force:** measure before changing; never claim a sound is good (they judge); RMS-matched renders posted as files; propose then wait for anything that changes what a control does; textbook behaviour as-is, ask about taste not correctness; no ALLOY presets, components for the user to combine; one local commit per change with tests; commit trailer "Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>".

Next session: "Read the Start here section of HANDOFF.md, then <bench ALLOY's cost on the unit | sound assistant words for ALLOY and SUPER | hide OFF slots in EDIT | RANDOM lock | investigate demo.txt>".
