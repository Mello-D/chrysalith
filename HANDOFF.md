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

## Start here (2026-12-09, latest: ALLOY free routing, stages A1 + A2 done; NEXT: stage A3/B or the user's pick)

**State.** ALLOY (app/yh/eng_alloy.c, ENGI_ALLOY 13; proposal, decisions, measurements: docs/ENGINE-PROPOSAL-MEGA.md) is now a list of EIGHT SLOTS, each one module, run in order on two buses (A, B) that are summed at the end. Modules (core.h ALM_*, 6-bit MODULE field): sources SAWS, SAW, SQUARE, TRI, SINE, TABLE, FM, NOISE (COLOR), PULSE (WIDTH, OCT), SYNC (RATIO, OCT) at 88.2 kHz, halved, added to the slot's bus; processors FILTER (RES KEY MODE LP/BP/HP/NOTCH), DRIVE, FOLD (0 = bypass), LADDER, HIPASS, CRUSH (AMOUNT bits, RATE), TUBE (asymmetric clip: DRIVE, BIAS, SOFT/HARD, DC-blocked). Sources are RMS-matched (AL_RMS2); FORMANT DONE (module 18): three parallel TPT band-passes at a male voice's A E I O U formants (AMOUNT = VOWEL morph, S1 RES = peak width, S2 SHIFT = all peaks +-1 octave); measured peaks within 1 % of the table and -5/-11 dB for F2/F3; cost 2; level depends on pitch by nature (formants are fixed in Hz). PER-VOICE X DONE: a voice's own sources (ENV, VEL, KEY, RAND, ENV 2/3) on X1..X4 reach the S settings per voice (vmod_t.x[4], mod.c mod_voice, al_render adds it to the track's xo); measured: VEL changes the pulse width per note, ENV sweeps FM brightness. RANDOM DONE: two settings SEED (0 off, 1..127) and SIZE (2..8 slots) on the row RANDOM (P_ALSD, P_ALSZ; al_gen) fill the slot list deterministically from the seed: sources first (a FM/ring/second-bus roll with two or more), then a filter or ladder and other processors, cost kept <= 10 (alloy_cost, voice.c), at most two filters in a row; swept all 127 seeds x 6 sizes: none silent, none clipping, level spread 300..1300 rms. The seed/size are the edit entries; edits after it go over it (ed_restore / synth_edit_unpack put the seed first). S-setting modulation DONE: the matrix's X1..X4 destinations (20..23, shown only on ALLOY) are aimed by four engine settings (FX_ALX, P_AL24/25: 1 + 4 slot + setting) at any slot's S1..S4, per block, by a fraction of the setting's range (engine_t.modx / modx_name, mod.c); not built: COMB (RAM), more tables, formant, stereo, per-voice (envelope) modulation of the S settings. A slot's AMOUNT is the engine setting P_E0 + slot (matrix E1..E8, knobs reach it); MODULE, BUS and four settings S1..S4 are packed fields FX_ALB + 7 * slot + field in 24 bank words P_AL0.. (core.h ALB_SLOT; names by module in eng_alloy.c al_fdesc). VF ids past 0xCF live at 0x800 (core.h VF/VFK); sound_row_t ids are 16 bits. The EDIT page shows three rows a slot (MODULE BUS AMOUNT / S1..S3 / S4). An edit of any field of a bank word is ONE entry of the list (edit.c ed_cx: the word whole), so 8 slots fit SYN_EDIT_MAX 36.
- **Presets** (tools/alloy_presets.py, ALLOY_X, unchanged format) are converted to slots by al_pset: 0 SAWS, 1 the basic source, 2 HIPASS, 4..7 the old four stages (so the matrix's AMT 1..4 still reach them), 3 empty. Renders of all 16 match the old fixed layout in band energy (FM EP differs by phase: its feedback is chaotic). **The user decided: no more factory presets for ALLOY**; the job is components the user combines and validates by ear.
- **Tests:** alloy.txt (slot ids ix = 397 + 7 * slot + field; edit count, user-preset round trip, EDIT page), a 40-seed random-patch stress (all 8 slots random modules/settings: bounded, no NaN) was run by hand; all area scripts pass except the old demo.txt (nev0).
- **Not done (next):** Stage B DONE: a source's ROUTE = bus (A/B) + join (ADD, MULT = ring: bus x source, depth = amount; > FM = its signal phase-modulates the next basic source, amount = index 0..10 rad; order matters, a MULT slot before any source on its bus gives silence); the buses are just summed (no MIX level); vcost from slots is an estimate (voice.c), never benched on the unit;  new modules (RING, PHASE SHAPER, NOISE, a second table = stage D); rows show OFF slots (skip them if cheap); docs (README/MANUAL/site still say ALLOY "in development"; the sound assistant lacks ALLOY words); HYBRID mentions in tools; free RAM 9,588 B (8,192 kept spare); local commits unpushed (push only on "push", main only).
- **The user's rules in force:** measure before changing; never claim a sound is good (they judge: grit when it should be clean etc.); RMS-matched renders posted as files; propose then wait for anything that changes what a control does; textbook behaviour as-is, ask about taste only.

Next session: "Read the Start here section of HANDOFF.md, then <ALLOY stage B: the join modes (MULT, FM into the next slot) | the randomizer | component validation renders | docs>".
