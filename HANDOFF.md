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

## Start here (2026-12-08, latest: BUGS AND IMPROVEMENTS, pushed, STABLE moved; NEXT: the user's pick)

**State.** `git log 3a9cd34..HEAD`: all pushed to main, `STABLE` is `985ce19 0.1` (the live site's manual, installer and firmware were rebuilt from it and checked: /, /emu/, /install/, /manual/ and the firmware bin all 200; ask before moving it again). `./build.sh`, `./build.sh --host`, tests/basic.txt and the area scripts pass. Done this session, one commit each, each with a test:
1. **ARP HOLD**: HOLD turned off with no key down let the latched notes go (arp.c arp_set; tests/arp_hold.txt).
2. **Layers' keys** (the user's call): REC, SEQ and HOME held put their functions on the white keys from F3 up in the order of the screen's grid (REC: F3 MODE G3 TAP A3 UNDO B3 RESTART C4 FOLLOW D4 BLUETOOTH E4 DEVICE F4..C5 sections A..E D5 LOOP/SONG E5 SONG REC; SEQ held: F3 CLR STEP G3 LANE A3 TRACK B3 ALL; HOME held was already F3..D4). The tests' key numbers, README, MANUAL, DESIGN and layer-rec / layer-seq pictures follow.
3. **FX held** works on the CRYSTAL page only (play.c fx_held; tests/fx_page.txt). Other pages keep their own K3 K4. SEQ's FILL is unchanged.
4. **tools/assistant/audit_params.py**: every engine slot at lo / hi against the preset, byte for byte (`audit_params.py ABS_OUTDIR [ENG..]`; env VEL (hex) and PICKS). Findings: ACID ACC / SWP need an accented note, NOISE TRK a note off C4, MINI MOD a MOD TO, ANALOG / PROPHET's patch settings are conditional (probe_cond.py); DRUM MORPH and FM6 SLOT are deliberately off the pages; **HYBRID M3 / M4 were dead** (no patch routes them) and are now off the edit pages (edit.c ed_eng_skip; tests/edpages.txt). Part-level controls: see 6.
5. **MANUAL §6** has a table of what each gem does to the sound.
6. **Part-level audit** (tools/assistant/audit_part.py, `audit_part.py ABS_OUTDIR [GROUP..]`: each envelope, LFO, matrix slot, step, drawn curve and insert parameter at its values on 4 engines, with the conditions it needs, byte for byte). **Found and fixed: the transport clock was never fed** (yh `ms_clock`, `song.playing`, `yh_six`): the modulation step sequence (MSEQ LEN DIV SLEW, steps 2..16) and the STEP matrix source did nothing past step 1, LFOs in time ran at 120 BPM, RETRIG BAR never fired. Now `synth_bar_pos` / `synth_echo_time` feed them (layers.c; tests/mseq.txt). No factory preset used any of it. The cold parts are called YH_FAR from flash to keep the SRAM headroom: **it is 8196 B against the 8192 B kept spare, 4 B of margin**, and `lfo_adv`, `lfo_x_tick` joined `ram_code_allow` (fm1.toml). Every other audited parameter changes the sound somewhere. Engine-specific, not dead: FM6 ignores ENV 1's SUS, FILTER, PITCH, LOOP, DELAY, HOLD, curves and VEL (its operators have their own envelopes) yet its ENV page lists them; FILTER+ SLOPE / DRIVE do nothing on ANALOG (it filters itself). **Two tests fail without this session's changes too:** demo.txt (`nev0` 2, wants 4) and userpre_page.txt (`prn` 1168, wants 1182).

**Small things noticed, not done:** (the ARP card labels are fixed: 2, PITCH, PLAYED.)

**Before anyone is pointed at the installer:** the build has not been run on a real FM-1 since the ASSIST and GLO redesigns, and the new layer keys have not been tried on the unit; the package identity `FM-1_74` (app/fm1.toml) is provisional; the gem icons and the grotto backdrop were made with Gemini and its terms are unconfirmed (LICENSING.md, Art). The rest of the old Start here still holds (GitHub Pages and STABLE, pushing only on "push", docs to keep true): it is in HANDOFF-ARCHIVE.md.

**Not done / open (the user's call):** FM6's ENV page lists ENV 1 controls it ignores (hide them as HYBRID M3/M4 were?); the demo.txt and userpre_page.txt failures; listen to and tune the SOUND ASSISTANT (weak: THICK, FUZZY off JUNO, PUNCHY on fast attacks; nothing heard yet); device check of ASSIST, GLO, the layer keys and LOAD modes; preset duplicates (docs/PRESET-DUPES.md); iconic sounds batch 2; the screen reader's `app/words.tsv`; MIDI out and clock.

Next session: "Read the Start here section of HANDOFF.md, then <listen to / tune the sound assistant | device check | the ARP card labels>."
