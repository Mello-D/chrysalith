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

## Start here (2026-12-15, latest: ALLOY's wavetable brought closer to Shrub: bandwidth, warps, curves, unison, four new banks; flash freed by retiring ANIMAL, TERRAIN, VECTOR; NEXT: the user's report from the unit)

**State (all committed locally, NOT pushed; the installer is current). The plan and every decision, measurement and the numbers: docs/ALLOY-SHRUB-SCOPE.md (sections 3 to 8); flash: docs/FLASH-INVENTORY.md.**
- **Flash:** 4 sections a project (A to D; song pool now 24 sectors, resource region 45 sectors 0x97000..0xC3FFF); PROPHET_XT, J6_TY, J6_CH, GT_NOTES moved to the region; ANIMAL, TERRAIN and VECTOR retired (23 engines, 1,018 presets; their preset packs dropped from preset_pack.h). Build now: app slot 579,984 of 581,564 B (1.5 KB spare), resource region 182,992 of 184,288 B (1.3 KB spare), SRAM free 8,228 B vs 8,192 kept (36 B margin). Anything more for tables means another engine goes (the user's decision: PLAITS 8.9 KB, OMNI 8.0, DIGITAL 5.8).
- **ALLOY TABLE (eng_alloy.c, tools/alloy_tables.py):** bandwidth: bank 0 has 512- and 1024-sample copies (AL_TAB6/7, region), bank 1 a 512 copy (AL_TAB8, image). Eight warps (BEND MIRROR SYNC WRAP ASYM PWM FM RIPPLE). A position CURVE per slot (LIN EXP LOG S; FX_ALCV, P_LN7). UNISON (1 2 3 5) and DETUNE per slot (FX_ALUN/ALUS, P_LN6/5/4), as al_src_uni calling al_src_basic once a voice (the in-loop version cost every basic source 1 to 5 points on the unit; al_src_basic must stay as it is). Banks 2 to 5, spectral recipes in alloy_tables.py: ORGAN, EPIANO, CLAV, SWEEP (BANK is three bits, P_ALT bits 13..15; al_xtab picks the copy). SLOTS grid is 14 columns.
- **Voice cost on the unit (devbench --alloy, a voice's share of a core):** SAW 5.7, TABLE 13.3, each extra unison voice 9.3 (unison 5 is ~50 % of a core for one voice). alloy_vcost: TABLE 372 units + 335 a unison voice; ALLOW 24. TABLE patches at VOICES 8 hold about 2 voices.
- **Presets:** 12 new ALLOY presets use the new features (DRAWBAR ORGAN, ORGAN SWELL, EP TINE, BARK EP, CLAV FUNK, CLAV STAB, SWEEP LEAD, SWEEP BASS, RIPPLE KEYS, FM WARP LEAD, UNI SYNC LEAD, S CURVE PAD); a TABLE preset's fb byte is bank | curve << 3 | unison << 5, its warp byte warp | (detune + 1) << 3 (al_pset). Trims were matched by peak 30 ms RMS against the older table presets. tools/gen_preset_xt.py now skips rows for presets that no longer exist (FM6's DX bank, retired engines).
- **Not verified on the unit:** anything heard (bandwidth, warps, curves, unison, the four banks, the new presets); the CURVE / UNISON / DETUNE columns on the real screen; DRUM tracks after P_LN7 reuse (assumed kit loads set every lane level); CPU of the new banks; ADD (TK 250) and the 24-unit allowance are still estimates. The renders sent were bare-table best cases (about 1 dB or nothing on real presets).
- **Open ideas (none started):** user WAV tables (scope F); more tables (flash first); ORGAN at A6 and above is -43 dB inharmonic (a 64-sample copy would cost 1 KB); SWEEP above 875 Hz is the 6-harmonic copy (a 128-sample one is 2 KB); lighter extra unison voices (a linear read, ~6 %, would need its own function so al_src_basic stays as it is); hide OFF slots in ALLOY's EDIT; RANDOM per-slot lock; the manual's GLO pictures are stale.
- **Tests:** ./build.sh (read the tail for FAIL / "checks failed"), ./build.sh --host, then the host tests: all pass except the old demo.txt (nev0 == 4, got 2, pre-existing). Packages for the unit: tools/bench/devbench_pkgs.sh --alloy HEAD, then tools/refresh.sh to put them in the installer (a plain site_extras run does not rebuild the picker).
- **Rules in force:** measure before changing; never claim a sound is good (they judge); renders posted as playable files; propose then wait for anything that changes what a control does or what the instrument is; one local commit per change with tests; never push unless told "push"; never run tools/bench/devbench_pkgs.sh --clear (delete files by hand if asked); trailer "Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"; treat the user's name/email as private.

Next session: "Read the Start here section of HANDOFF.md, then <the user's notes from the unit on ALLOY's new TABLE features and presets | user WAV tables | retire an engine for more tables | lighter unison voices>".
