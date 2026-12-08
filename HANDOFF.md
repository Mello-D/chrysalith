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

## Start here (2026-12-09, latest: SUPER, our own supersaw engine, PAUSED at the user's request; NEXT: the user's pick)

**State.** SUPER (app/yh/eng_super.c, ENGI_SUPER 31, IN_SUPER 26; GPL-3.0-only, ours) is built, tested in the host and has 21 presets; everything is pushed to main. It has been **listened to by the user only in the host's renders, never on a real FM-1**, and its voice cost (voice.c vcost 6) is an **unbenched estimate**: oscillator at 2x with a half-band decimator costs about 2.7x the 1x one in the host. docs/ENGINE-PROPOSAL-SUPERSAW.md has the plan and a decision log of every stage; docs/PLAN-SUPER-SETTINGS.md the packed-settings plan; docs/SOUND-SURVEY.md the survey (Shrub, InfeKt, h1 against ours) and the measurements (tools/measure/measure.py and response.py).
- **Stages done:** 1 oscillator (seven saws, two-sample B-spline PolyBLEP, Szabo's published detune offsets and centre / side curves, a per-note 12 dB high-pass), 2 measurements (aliasing, CPU) and the 2x oversampling the user chose for the top end, 3 filter and envelopes (an optional per-voice 12 dB self-singing filter, FILTER 0 = off by default: the user preferred the sound without it; the attack curve needs nothing, the part's A-CURVE exists), 4 controls (EDIT 1 SPREAD SIDES HPF DRIFT; EDIT 2 CUT RES FILTER DRIVE; DRIFT is each saw's slow pitch wander, top about +-10 cents, in tune by decision; voice.c's drift clock also ticks for SUPER), 5 presets (21, levels pulled to the survey median in app/yh/level_adjust.h LVL_SUPER by tools/renders/level_survey2.py and level_trim.py).
- **Not done (the user's order was: finish the engine, then more sounds, but they paused):** (1) the sound assistant has no words for SUPER (tools/assistant: write them, run the saturation check first); (2) stage 6: the transport-clock ducker (a pump on the beat grid without a DRUMS kick; the existing MASTER DUCK needs the kick) is a shared-code change to PROPOSE, one master control or per part; (3) per-saw stereo width (option B, shared stereo path: PROPOSE first; today width is the part's chorus); (4) stage 7: the device check and the real SUPER voice cost on a real FM-1; (5) README / MANUAL / site still call SUPER "in development" in one line each; the packed extra settings (PLAN-SUPER-SETTINGS.md: reuse existing VF ids, only one VF id is free) are approved and unbuilt, no control needs one yet.
- **Not claimed:** SUPER is not a JP-8000 recreation (never compared with a real recording; the user may supply one: the detune spread, the high-pass and the top end could then be measured against it). Its aliasing is -45 to -34 dB one saw C3 to C7.
- **The user's verdicts so far:** KEYS matches the sketch; ARP PLUCK, OCT BASS, STAB, SWEEP BASS good; both SOLO LEAD and SOLO WIDE kept; the first filter and the attack curves were not wanted / not heard; the second preset set (TRANCE LD, TRANCE PAD, SWEEP PAD, BRASS, SUB BASS, HOUSE BASS, STRINGS, OUTRUN ARP) has NOT been judged yet.
- **Pinned idea (not started): a wavetable engine** after Massive X's way of reading waves: docs/IDEA-WAVETABLE.md (assessment, the numpy sketch in tools/sketches/wavetable_sketch.py, the listening result: the user heard the sweep as clearly different from PHASE and TERRAIN and is thinking about the read modes). Propose first, build nothing without the user.
- **Other open items from the sound survey (docs/SOUND-SURVEY.md):** aliasing in DIGITAL, PHASE, VECTOR, VPS, FMINI, FORMANT, PLAITS, ACID, STRINGS; no limiter or dither at the master; chorus / delay interpolation. The older open list (demo.txt and userpre_page.txt failures, the SOUND ASSISTANT, the device check) is in HANDOFF-ARCHIVE.md.

Next session: "Read the Start here section of HANDOFF.md, then <judge the second SUPER preset set | the sound assistant's SUPER words | the ducker proposal | the device check>."
