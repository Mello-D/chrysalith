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


---

## Start here (2026-12-09, latest: ALLOY, the chained "mega synth" engine; HYBRID retired; NEXT: the user's pick)

**State.** ALLOY (app/yh/eng_alloy.c, ENGI_ALLOY 13, GPL-3.0-only, ours; proposal and every decision, measurement and the user's verdicts: docs/ENGINE-PROPOSAL-MEGA.md) is built, tested in the host, 12 presets (tools/alloy_presets.py is their source; trims by hand from RMS of each note's first 500 ms). It has up to 7 saws (SUPER's oscillator) plus BASIC (SAW, SQUARE, TRI, SINE or **TABLE**: 8-frame wavetable with POS, OCT and four WARP read modes BEND MIRROR SYNC WRAP + AMT, tables in the resource region) through four stage slots in any order (FILTER, DRIVE, FOLD, LADDER); the modulation matrix's SHP moves POS. All commits are local; **nothing pushed since SUPER** (push only on "push", only main). **HYBRID is retired** (engine 29 reserved, plays as ANALOG's first): the app slot has ~13.5 KB free (image 568,064 of 581,564 B), free RAM 11,284 B.
- **The user's verdicts:** BEND BASS good; the first table presets "plain" -> the SHP motion (LFO/ENV on POS) made them "less plain" (not yet heard with effects on the unit). The table is duller than the Python sketch (24 harmonics vs 160, storage; accepted: revisit with the freed space, e.g. longer frames for the low copy). WARP's roughness on bright frames is the content, not a defect (sine frame is smooth).
- **Not done:** (1) WARP amount not modulatable (only POS); (2) the string bank / RESONATOR upgrade (a first attempt to make the layer ring in the host failed); (3) phase shaper / folder-as-source / ring mod / FM source (the keys and bells HYBRID gave up need FM, additive, formant); (4) the ladder's -57 dB floor, BASIC triangle aliasing, user-preset round trip and SOUND page not checked; (5) real vcost never benched on the unit; (6) README/MANUAL/site call ALLOY "in development"; sound assistant has no words for ALLOY/SUPER; level_adjust.h has no LVL_ALLOY; (7) tools mentioning HYBRID (renders, audit, assist, costs) were not updated, and tools/gen_preset_xt.py fails on FM6 / DX ORCHESTRA (before this work): preset_xt.h was edited by hand; (8) tests: demo.txt fails (nev0) as before.
- **The user's rules in force:** measure before changing; never claim a sound is good; RMS-matched renders posted as files; propose then wait for anything that changes what a control does; where the thing sounds so by its nature, build textbook behaviour and say so (memory known-behaviour-default).

Next session: "Read the Start here section of HANDOFF.md, then <the next ALLOY module (FM / ring / phase shaper source) | modulate WARP | the string bank | a second preset set | the sound assistant's words | the device check>."


---

## (archived) Start here (2026-12-08, latest: BUGS AND IMPROVEMENTS, pushed, STABLE moved; NEXT: the user's pick)

**State.** `git log 3a9cd34..HEAD`: all pushed to main, `STABLE` is `985ce19 0.1` (the live site's manual, installer and firmware were rebuilt from it and checked: /, /emu/, /install/, /manual/ and the firmware bin all 200; ask before moving it again). `./build.sh`, `./build.sh --host`, tests/basic.txt and the area scripts pass. Done this session, one commit each, each with a test:
1. **ARP HOLD**: HOLD turned off with no key down let the latched notes go (arp.c arp_set; tests/arp_hold.txt).
2. **Layers' keys** (the user's call): REC, SEQ and HOME held put their functions on the white keys from F3 up in the order of the screen's grid (REC: F3 MODE G3 TAP A3 UNDO B3 RESTART C4 FOLLOW D4 BLUETOOTH E4 DEVICE F4..C5 sections A..E D5 LOOP/SONG E5 SONG REC; SEQ held: F3 CLR STEP G3 LANE A3 TRACK B3 ALL; HOME held was already F3..D4). The tests' key numbers, README, MANUAL, DESIGN and layer-rec / layer-seq pictures follow.
3. **FX held** works on the CRYSTAL page only (play.c fx_held; tests/fx_page.txt). Other pages keep their own K3 K4. SEQ's FILL is unchanged.
4. **tools/assistant/audit_params.py**: every engine slot at lo / hi against the preset, byte for byte (`audit_params.py ABS_OUTDIR [ENG..]`; env VEL (hex) and PICKS). Findings: ACID ACC / SWP need an accented note, NOISE TRK a note off C4, MINI MOD a MOD TO, ANALOG / PROPHET's patch settings are conditional (probe_cond.py); DRUM MORPH and FM6 SLOT are deliberately off the pages; **HYBRID M3 / M4 were dead** (no patch routes them) and are now off the edit pages (edit.c ed_eng_skip; tests/edpages.txt). Part-level controls: see 6.
5. **MANUAL §6** has a table of what each gem does to the sound.
6. **Part-level audit** (tools/assistant/audit_part.py, `audit_part.py ABS_OUTDIR [GROUP..]`: each envelope, LFO, matrix slot, step, drawn curve and insert parameter at its values on 4 engines, with the conditions it needs, byte for byte). **Found and fixed: the transport clock was never fed** (yh `ms_clock`, `song.playing`, `yh_six`): the modulation step sequence (MSEQ LEN DIV SLEW, steps 2..16) and the STEP matrix source did nothing past step 1, LFOs in time ran at 120 BPM, RETRIG BAR never fired. Now `synth_bar_pos` / `synth_echo_time` feed them (layers.c; tests/mseq.txt). No factory preset used any of it. The cold parts are called YH_FAR from flash to keep the SRAM headroom: **it is 8196 B against the 8192 B kept spare, 4 B of margin**, and `lfo_adv`, `lfo_x_tick` joined `ram_code_allow` (fm1.toml). Every other audited parameter changes the sound somewhere. Engine-specific, not dead: FM6 ignores ENV 1's SUS, FILTER, PITCH, LOOP, DELAY, HOLD, curves and VEL (its operators have their own envelopes) and its ENV page now hides them (edit.c ed_fm6_env1_dead; tests/edpages.txt); FILTER+ SLOPE / DRIVE do nothing on ANALOG (it filters itself). **Two tests fail without this session's changes too:** demo.txt (`nev0` 2, wants 4) and userpre_page.txt (`prn` 1168, wants 1182).

**Small things noticed, not done:** (the ARP card labels are fixed: 2, PITCH, PLAYED.)

**Before anyone is pointed at the installer:** the build has not been run on a real FM-1 since the ASSIST and GLO redesigns, and the new layer keys have not been tried on the unit; the package identity `FM-1_74` (app/fm1.toml) is provisional; the gem icons and the grotto backdrop were made with Gemini and its terms are unconfirmed (LICENSING.md, Art). The rest of the old Start here still holds (GitHub Pages and STABLE, pushing only on "push", docs to keep true): it is in HANDOFF-ARCHIVE.md.

**Not done / open (the user's call):** the demo.txt and userpre_page.txt failures; listen to and tune the SOUND ASSISTANT (weak: THICK, FUZZY off JUNO, PUNCHY on fast attacks; nothing heard yet); device check of ASSIST, GLO, the layer keys and LOAD modes; preset duplicates (docs/PRESET-DUPES.md); iconic sounds batch 2; the screen reader's `app/words.tsv`; MIDI out and clock.

Next session: "Read the Start here section of HANDOFF.md, then <listen to / tune the sound assistant | device check | the ARP card labels>."

## (archived) Start here (2026-12-08, latest: DOCS AND PAGES LIVE, pushed (main 68c3880); NEXT: the user's pick)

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

## (archived) Start here (2026-12-05, latest: SOUND ASSISTANT built, committed (79385e9); NEXT: listen to it / improve the tables (the user's call))

**ASSIST TUNING 2026-12-06 (after listening rounds with the user):** K2's amount follows a curve (edit.c as_curve, x^1.25: +5 is under half of +10). Words as the user defined them: TIGHT = sustain cut to 0 at +10 with decay >= 80 and release >= 80 (a faster decay is heard as a sudden drop: STRINGS fell 30 dB in 30-60 ms; release < ~80 is a hard cut), PUNCHY = attack only (ATK to 0 at +10, slower to 45 at -10; most presets already attack fast, so little to hear there), FAT = thickness + body + a little grit (extra bass via engine SUB/low params; the EQ low shelf is already at its limit), TINNY = thin telephone (lows cut, highs eased, mids pushed), THICK = thickness + body + width, CLEAR = brightness + less low mud. No compressor moves remain in TIGHT / PUNCHY (they lifted the tails). Heard OK by the user: SMOOTH, BOXY, CLEAR, DULL, BRIGHT, FAT, FUZZY on JUNO, TIGHT. Not good yet: FUZZY on DIGITAL / non-JUNO (DRIVE layer is mild there), THICK (not heard well), PUNCHY on already-fast attacks. gen_assist.py: SAFE (musical limits; "nosafe": true on a move skips it), SAFE_ENG (per-engine), ASL_GAIN volume layer move (posonly / negonly flags); tools/assistant/assist.py scan prints audibility tiers, level jumps and vanishing notes.

**ASSIST UPDATE 2026-12-06 (latest): the page is a LIST** (play.c as_*, view.c vw_pg_assist): axis headings, each word with its description and its amount -10..+10; K1 word (across axes), K2 amount (live), K3 next axis, OCT+ keeps EVERY moved word, OCT- puts the kept sound back (edit.c: as_tq = pending positions, as_log 96 entries, several words pending at once; commit(part), settle(part,on_page)). 31 words on 15 axes (SMOOTH CLEAR DULL TINNY NASAL BOXY new). **Bug fixed: as_run looked the engine up as SYN_ENGI[eng_req] (a double mapping); eng_req already is the ENGI_ number (eng_idx).** Musical limits (gen_assist.py SAFE, SAFE_ENG: ATK <= 18, FCUT >= 60, CP_MK <= 70, engine cutoffs >= 55, ...); a volume layer move ASL_GAIN (synth_trim_get/set; P_LEVEL does nothing to the sound) levels the weight / body / dark words. Scan: `python3 tools/assistant/assist.py DIR scan [WORDS]` (24 presets x +-5 / +-10: audibility tiers, level jumps, vanishing notes); tools/assistant/{sens,scan2,solve}.py are the sensitivity scan and solver. STILL WEAK: THICK FULL SQUASH GRITTY FUZZY CLEAR PUNCHY (little audible change), BOXY (wrong way on 12 presets). Nothing listened to since the second round was planned.

**SOUND ASSISTANT (2026-12-05, built, tested on the host, committed (latest 79385e9), NOT run on the device, nothing listened to).** **On the device: HOME's fifth page, ASSIST** (ui/play.c as_*, ui/view.c vw_pg_assist, synth/edit.c synth_assist_*): K1 AXIS (15 since VIBRATO; the first 14: TONE GRIT SPACE WEIGHT ATTACK TAIL MOTION WIDTH BODY BITE AGE ECHO PITCH LEVEL), K2 WORD (27, positive words only: BRIGHT FUZZY FAT PUNCHY WORN ECHOEY SQUASH ...; names <= 6 characters or the card clips), K3 POSITION -10..+10 per word, heard LIVE (2026-12-06, the user's design: a step moves each parameter a tenth of its range x the word's weight, so +10 / -10 are the limits; edit.c as_pos 162 B + as_log preview log: each click puts the logged values back, then applies the steps from the committed position); OCT+ keeps the position (per part and word, so another word can go on from it), OCT- / another word or part / leaving the page puts the kept sound back (synth_assist_settle each frame); a new sound (synth_sound, edit unpack) resets the positions, the edits stay; K4 unused; enum moves act from |3| steps and are not walked back by a lower kept position; positions are live memory only, not saved. (Old: K3 AMOUNT, K4 MORE / LESS, OCT+ applied, OCT- undid.) NOTE tools/assistant/assist.py still measures the OLD amount scheme. Screen (no lattice, bigger text): "MAKE THE SOUND" / "A LOT FATTER" (comparative; LESS: "LESS FAT"), the axis descriptor, the word descriptor (MORE or LESS text), then the changes this engine would make as "CONTROL +N" in 1 / 2 / 3 columns of four (no bars). A parameter move is an edit (kept over a preset, saved with the section); a layer move (DRIVE CHORUS DELAY PHASER PAN REVERB WEAR CRUSH CRACKLE WOBBLE DOWNSMPL) is LIVE only (a new preset drops it). **Data: tools/assistant/words.json (axes with descriptors, words with desc / opp_desc / comp, per-engine moves for 24 engines; drums generic) -> `tools/gen_assist.py` -> app/synth/assist_tab.h (run it after every edit).** **Off-device prototype: tools/assistant/assist.py ABS_OUTDIR [generic|juno|new|newgen]** (host commands `par`, `floor T NAME D`, `assist T WORD AMT [apply|undo]`): renders 14 presets per word and measures centroid / flatness / low share / attack / release / width / motion / crest; most words 10-13 right of 14; weak: PUNCHY 7, TIGHT 5, BITING 8, PITCH words DETUNE 5 and WOBBLY 6 (part detune only acts on unison presets; the motion measure is crude); SQUASH checked by velocity spread (10 dB -> 6 dB), the crest measure does not fit it. CLEAN-type words do nothing where the preset has nothing to remove (the device reads the real values: CLEAN changes something on 266 of 551 presets). **The tables are guesses checked by crude measurement; nothing heard.** HOME has 5 pages: tests/basic.txt SELECT counts at lines 242, 399, 773 were changed; tests/assist.txt is new (weak). **RAM: SQ_NSTRIKE 49 -> 44 paid the 80 B; 2026-12-06 the preset sort became a shell sort in place (pr_tmp 2560 B gone): free 10516 B (8192 spare), SQ_NSTRIKE stays 44 (measured: ECHO x8 on 4 tracks peaks 32 slots; PULSE / long fast ARP on 4 tracks already overflow 44).** Next: listen to it and tune by ear, drums, the layer moves saved, a PITCH that works without unison, a device feel / CPU check, more words (muffled, tinny, nasal ...) as mixes of the axes, a text-entry or free-sentence front end.
**PRESET REVIEW (2026-12-05, backlog 2; built and tested, NOT committed):** docs/PRESET-REVIEW-NEW.md (tools/renders/review_new.py: the scan; bank patches get only EQ / COMP / TEMPER). **Presets carry the new parameters through a sparse flash table**: tools/preset_xt.json {ENGINE SYM: {PRESET: {P_PARAM: v}}} -> tools/gen_preset_xt.py (run it after every edit; rows sorted by engine NUMBER) -> app/yh/preset_xt.h -> synth.c preset_xt after preset_extras (param_fit; P_VOICE also sets syn_mono); old ids only P_VOICE / P_DETUNE (OLD_OK). No SRAM cost (free 8196 B; flash +~7 KB). Tests: tests/presetxt.txt (host `expect xpN` = part 0's p[N]); modparams.txt now loads ANALOG INIT first (part 0's own preset sets some ids). **APPLIED (the user: "happy to apply", then "go ahead with all of them"): 304 presets, 1094 values**: the unison batch (17: pads UNI2 / NEON PAD UNI4, DETUNE 40; mono leads the one-note UNISON stack, DETUNE 30; PHASE EVEN, BLEND 70), and from tools/renders/review_batches.py (one rule table values(); `render` samples, `gate`, `apply`): ENV 2 -> CUT (slot 5, ENV 2 snap / swell by type, 56), DRIVE + 24 dB (8 ACID / HYBRID / MINI basses), COMP (50), EQ (70, LOW +2 MID -1 HIGH +2), TEMPER (83: JUST / MEANTONE / RAST), LFO 2 -> CUT (slot 6, 35). **Findings: SLOPE 24 dB alone changes nothing** (it acts on the part's own filter, open at CUT 127; ANALOG / MINI / PROPHET basses have their own): not applied; the apply step is GATED by measurement (gate.json: a feature is written only if the ON figure differs by >= 1 dB mean over 60 spectral bands: FENV 56 of 69, MOD 35 of 68, DRV 8 of 22). **Not done: FLANGER, OSC+, the other unison suggestions (218), the 56 duplicate removals; values are first guesses, nothing heard** (samples: app/build/review-batches, review-unison). Per-preset host cost: most <= 30 ticks, 8 presets 63 (DRIVE + 24 dB); a project of four stays inside REAL. This worktree's base submodule was set up by hand (a copy of the main checkout's uncommitted base changes): never commit it.
**Done (built, tests run, NOT yet committed): microtuning gap.** One param P_TEMPER (core.h after P_UBLEND; id 4421), editor row TUNING (edit.c ED_SHARED; edrows expectation 20 at the one screen, line 1213 of basic.txt). TEMPERAMENT 12-TET (0: bit for bit as before), JUST, PYTHAG, MEANTONE (1/4 comma), WERCK 3, RAST (3rd and 7th a quarter tone down); the offset by the note's degree above the part's SCL ROOT (P_ROOT), 1/16 semitone steps (6.25 ct; tables in flash, voice.c TEMPER_OFF / temper_off, added to the pitch sum in track_render). Checked by FFT (tools/renders/temper.py: E4 vs 12-TET: JUST -12.7 ct, PYTHAG +6.2, MEANTONE -12.7, WERCK 3 -6.2, RAST -49.8); WAVs in the scratch dir, **not listened to**. Test: tests/modsrc.txt. basic.txt baseline unchanged (all pass clean now). **SRAM free 8196 B (4 over the spare): no room left.** Not built: finer than 6.25 ct, per-note user tables, 24-TET. Wavetables stay deferred (RAM).
**Done (committed): unison gap.** Two params after P_FXS3 (core.h, params.c; ids 4096 + P_*: PHASE 4419, BLEND 4420), editor row UNISON (edit.c ED_SHARED; edrows expectation 19). PHASE: RANDOM (as before), ALIGNED (voices stacked), EVEN (voice j of n at j/n of a turn); BLEND 0..100: the outer detune places' level against the middle (100 as before = bit for bit; 0 = only the middle), for UNI and UNI2 / UNI4 (voice.c unison_phase / unison_blend). Stereo SPREAD **skipped by the user's choice** (the part bus is mono). RAM: the two params cost 64 B, paid by SQ_NSTRIKE 64 -> 60 (seq.c); **SRAM free 8228 B (36 over the spare): no room left.** Renders (app/build/unison/unison-phase.wav: RANDOM, ALIGNED, EVEN; unison-blend.wav: 100 sweeping down to 0; tools/renders/unison.py): **not yet listened to**. Test: tests/modsrc.txt. Baseline: tests/basic.txt passes clean (2026-12-08).
**Device bench prepared (not yet run: no device attached):** two cost-table firmwares in the installer's picker (http://localhost:8001/install/): `devbench-66d2c36` (before Phase 1) and `devbench-12ff983`. Flash each, photograph the screen, compare, flash the normal firmware again. For the modulation sources: load a project with matrix slots on LFO2..4 / ENV2 / ENV3 and read GLO CPU / PEAK.
**LOAD (2026-12-05, built and tested, committed with this note): GLO > PLAY, K3: FULL / LITE / ECO** (it was wired to nothing: voice.c sys_load had no writer; params.c's LOAD row is dead code here). synth_set_load / synth_get_load (voice.c, synth.h); saved with the device settings (app.c globals_t.load, in the old rsv bytes: an old record reads FULL); host `expect load`. FULL: bit for bit as before (checked: the REAL and CEIL sections of the third test file, WAV sha256 against the committed build). LITE: UNI4 acts as UNI2, no 24 dB stage, no FLANGER, FM6 two voices (as before). ECO: LITE + no DRIVE, no COMPRESSOR, no OSC+, and the old caps (4 voices a part, 6 in all). Host (WALL ticks, 5 runs): CEIL 487 -> LITE 464 -> ECO 347; REAL 547 -> 474 -> 397. **Device (the user, 2026-12-05, CEIL section, CPU / PEAK): FULL 60 / 108 % (5 dropouts, 14 voices cut), LITE 50 / 69 % (clean), ECO 38 / 60 % (clean)**: LITE is the sweet spot (the host showed far less: UNI4 -> UNI2 cuts the peaks). RAM: the checks cost 56 B of RAM code; paid by SQ_NSTRIKE 60 -> 57 (seq.c): **SRAM free 8196 B (4 over the spare)**. Not done: the reverb / chorus / slicer lightening the old comment describes (their code is not in this fork, nothing reads sys_load for them).
**CPU work from the device readings (2026-12-05):** test files 2 and 3 (tools/bench/testsong2.py / testsong3.py; bench.py scenes YA..YE, ZA..ZE; tools/bench/featcost.py = each feature alone). Device: set 2: BASE 43 / 61, MOD 38 / 57, UNI 43 / 67, FX 53 / 73, ALL 60 / 104 (4 dropouts, 9 voices cut); set 3: REAL 50 / 77 (clean), CEIL 55-65 / 107 (4 dropouts, 16 cut), UNI4+OSC+ 40 / 77, UNI4+sum effects 40-50 / 90 (2 cut), OSC+ alone 44 / 60. The costs add; no single feature dominates (host ticks, 3 parts: filter on +33, 24 dB +18, DRIVE +45, COMP +47, FLANGER +35..52, UNI4 +45, EQ +36, 5 mod slots +25, OSC+ +20..52 noisy); no same-sound saving found in them (per-sample float / fixed-point work, each skipped when neutral). Hence LOAD.
**Device bench file (2026-12-04):** tools/bench/chrysalith-cpu-tests2.bak (tools/bench/testsong2.py; host script command `epar` = `par` kept as an edit): PROJECT 4 A BASE (S2D), B MOD (matrix slots 1..5 on LFO2..4 / ENV2 / ENV3), C UNI (UNI4, PHASE EVEN, BLEND 50), D FX (24 dB + DRIVE, OSC+, EQ, COMP, FLANGER), E ALL (34 edits a track). Restore on the installer's backup page (it replaces the settings and all four projects, the first set's too), then SAVE, K1 PROJECT 4, K2 the section, K3 LOAD, OCT+, PLAY; read GLO CPU / PEAK; BASE against the others. Not yet run on the device.
**Known / not built:** stereo spread, a filter-envelope source, F2, the hardware MOD page (slots 1..4), ENV / LFO as matrix destinations; device CPU of Phases 1..3, the filter gap, OSC+, effects and unison unmeasured; **nothing from these sessions listened to**.
Next session: "Read the Start here section of HANDOFF.md, then <the m-pyre sound study (bass / guitar / drum sounds, github.com/historyofsky/m-pyre) | LITE richer (backlog 1) | wavetables if RAM is freed>." (the preset review is DONE for the user's list: the user, 2026-12-05, "they are all fine"; the other 218 unison suggestions were declined; FLANGER / OSC+ suggestions not applied) (inventory order: docs/SOUND-INVENTORY.md; RAM is the limit)

**Backlog (2026-12-05, the user's pick):** (1) **LITE richer**: LITE has ~31 points of device peak headroom (CEIL 69 %); measure which of its cuts (UNI4 -> UNI2, no 24 dB, no FLANGER) gives the saving and keep the rest, e.g. keep the 24 dB stage and only drop UNI4 to UNI2. (Not chosen: the guard switching to LITE by itself.) (2) **Full preset review for the improved engine parameters**: its own session (the unison PHASE / BLEND, TEMPER, filter slope / drive / ENV 2 -> CUT, OSC+, EQ / COMP / FLANGER, LFO 2..4 / ENV 2..3 and the 8 slots; budget: a project of four such parts must stay clear of REAL's 77 % device peak; the edit list holds 36 a part).
**Carried over, still the user's call:** which duplicate removals to apply (docs/PRESET-DUPES.md; 42 A/B WAVs in app/build/dupes-ab/ not yet judged). Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM.

## (archived) Start here (2026-12-04, latest: IDEA GROOVE, FEEL, DRUM PHRASING; all committed)

**Built, all committed, none listened to** (details in the numbered items below): GUITAR LATCH playback, IDEA drums as a groove the other tracks follow, 37 alphabetical genres, genre chord-set families, swing / shuffle, bass styles, chord-tone leads, GUITAR role from guitar presets, drum FEEL, drum phrasing (crash first, fill last, hat or ride). The "every 16 bars" idea is DISMISSED (the user): a pattern is the phrase.
**DONE (2026-12-04, the user: "sounds better"): SEQ's DRUM lanes and the kits' hit levels.**
1. K2 LANE on a DRUMS track walks the kit's sound order (`sp_lane_step`, seqpg.c: by the roll's row, then the lane); `sq_ui.lane` is still the DL_N index, saved events untouched. Test: basic.txt (the walk, 27 steps).
2. Kit levels: `app/crystal/drum_trim.h` DRUM_TRIM[kit][slot] (Q8) scales a hit's samples in eng_drum.c `drum_render` (a lane LEVEL only cuts), keyed on `dx_kit_no` (the section's kit, not the track's preset). GENERATED: tools/renders/drum_levels.py (one WAV a kit, peak and RMS 0.5 s; 18 sounds in turn at velocity 100) then tools/renders/drum_trim.py LEVELS.csv TARGET.csv (RMS toward each sound's median over the untrimmed kits, within +-1.5 dB left alone; iterate until it stops moving). Levelled by RMS, not peak: synthesized kicks / toms / hats carried ~2x the energy of the sampled kits at one peak. tools/renders/level_survey.py measures the other 26 engines (median peak ~2170). Open: HAT2 trims do nothing in kits where the second hat plays through the first's slot; sample-kit cowbells ~4 dB under (the engine's own -4 dB cut); LOFI DUST snares and some claps at the x4 limit.
Baseline: tests/basic.txt has 6 known failures (kl1, busy3 x3, edrows x2); the idea tests (idea, idea_all, idea_sound, idea128, idea_drums_keys, idea_groove, idea_feel, idea_phrase), seq128, guitar_latch, guitar_latch_rec pass.

**Done (2026-12-03 / 04), not yet heard:**
1. GUITAR LATCH while recording: the recording was fine; PLAYBACK did not hold (a recorded chord struck once). seq.c now re-strikes a sounding chord every `seq_hook_repeat(tr)` ticks (GUITAR's division, app.c) through `seq_hook_restrike`. Test: tests/guitar_latch_rec.txt.
2. IDEA drums are the GROOVE (ui/idea.c): each throw mutates the genre's bar (`ia_mut`: hits nudged / dropped, kick pickups, snare and hat ghosts, hat accents, open hat moved; the kick on 1 and 3 and the backbeat stay), a second bar a little further, a third for the end of every four bars, sometimes half time, fills (snare / toms / roll), crash at phrase starts for rock-like families, crash / ride / toms as the kit's KEY hits. Measured: 8 throws of ROCK, COUNTRY, BREAKBEAT, HOUSE, JAZZ give 8 different patterns each. The bass, chords and lead FOLLOW the drum track (`ia_groove_read`: kick / backbeat / hats by step, from the events on the first drum track; `ia_gv_hits`): bass on the kick (92 %) plus the genre cell's pickups, chords on the backbeat (a pad seldom), lead in the gaps. RHYTHM RANDOM and GENRE follow the drums when there are any; a chosen cell or GEM keeps its own timing. ALL / ALL+SOUND write the drums first; a single-track throw follows whatever drums are on the sequencer. Tests: tests/idea_groove.txt (kicklock1, evhash3 hooks in ui/play.c).
3. GENRES: 37, ALPHABETICAL (K1 walks them; RANDOM first). Added BAROQUE, BLUES, BOSSA NOVA, COUNTRY, DISCO, HIP HOP, METAL, ORCHESTRAL, POP, PUNK, REGGAE, ROCK, SOUL, each with a drum family (DF_ROCK .. DF_BOSSA), sound sets (guitar presets from the GUITAR engine: CRUNCH, OVERDRIVE, HIGH GAIN, CHUG, BLUES DRIVE ..; HARPSICHORD; brass sections) and kits. A genre row now carries `snd` (its IA_SND row) and `minor` (IA_MINOR is gone). Tests renumbered (idea.txt 29 / 24, idea_sound.txt 21 / 28, idea_drums_keys.txt 33 / 26; idea_all.txt runs all 37).
4. FEEL (2026-12-04, the user: "implement all of those"): (a) each genre names a FAMILY of chord sets (`fam`: the J-6's POP JAZZ BOSSA BLUES FUNK R&B NEOSOUL CLASSIC CINEMA SYNTH HOUSE EDM MODERN and guitchordi's GT ROCK / BLUES / POP / SOUL / FOLK / LOFI / AMB; `synth_chord_family`, harp.c) and an ALL+SOUND throw takes a random set of it (7ths, sus, real guitar shapes), the MAJ / MIN sets only where none is named; (b) SWING / SHUFFLE: `set.shuffle` (new, GLO > PLAY > SHUFFLE, seq.c `seq_shuffle`: the off eighths late, 66 = a triplet shuffle) beside `set.swing` (the 16ths); a +SOUND throw sets both from the genre (JAZZ 64, BLUES 66, COUNTRY 54, SOUL 52; 16ths: HIP HOP 58, LO-FI 60, FUNK / BROKEN 56, BREAKBEAT 54, HOUSE / DISCO 52), OCT- puts them back (SET_MAGIC bumped); (c) PROG has six: the genre's three, then three of its class (`IA_PCPOOL`: rock, pop, minor, jazz, blues, modal, dance, classical); (d) BASS STYLES (`bst`): GROOVE (the kick), WALK (quarters: root, third, fifth, an approach to the next chord: jazz, blues, baroque), OCT (disco), ROOT5 (country, folk, bossa, reggae), DRIVE (root eighths: rock, punk, metal, shoegaze), PEDAL (one note: ambient, soundtrack, impression); (e) LEAD: a motif on the chord's tones (on the beat), passing steps between, an answer bar that comes home to the root; (f) GUITAR: a +SOUND throw whose chord preset is a GUITAR-engine one makes the track a GUITAR role (any other: CHORDS) with the genre's strum mode (`gm`: ROCK down, COUNTRY bass+chord, REGGAE up, JAZZ / DISCO / FUNK block ..), repeat division (`gdiv`, SHOEGAZE 1/4, else OFF) and strummed figure (`gcell`); OCT- puts roles back; (g) on a DRUMS track K2 is FEEL (GENRE, TIGHT, LOOSE, WILD: how far the groove strays; `ia_ui.feel`). Test: tests/idea_feel.txt. Not done: a chord set per genre is random inside its family (no per-genre pick of the best set); the 16th grid has no triplets other than SHUFFLE; GUITAR down / up per hit is the ALT mode's count, not the grid.
5. DRUM PHRASING (2026-12-04, the user): a pattern, whatever its length, is a phrase: it STARTS WITH A CRASH (92 %, the crash families `ia_crash_at`: HOUSE, DISCO, SOUL, BLUES, COUNTRY, DNB, BROKEN, HARD, NEW, POST, INDIE, TRANCE, ELECTRO, BREAK, FUNK, ROCK, METAL, PUNK, POP; SHOEGAZE crashes through its OH lane) and ENDS WITH A FILL (92 %; 2 .. 8 steps, len / 8; none in DEEP, SPARSE, KLING, REGGAE, BOSSA, DUB, MINIMAL, FOLK; the hats, rim and cowbell stop; snare and toms mixed, a snare roll that swells, or the toms coming down); in 8 bars a short fill also closes the first four (55 %) and a crash opens bar 5 (70 %, every 4 bars). The time is kept on the HAT or the RIDE, picked per throw (`ia_ride_pct`: JAZZ always, METAL 50 %, ROCK / INDIE / BLUES 40 %, SOUL 30 %, POP / COUNTRY / BREAK / DNB 25 % ..), and in 4+ bars sometimes changed over half way (35 %); the ride has no ghosts. Longer than 8 bars (the user's "every 16 bars") needs the section / song layer: not built. Hooks ncrashT / ntomT; test tests/idea_phrase.txt.
Not listened to: the new genres' sounds, kit pairs and drum bars are first guesses (names checked against docs/PRESET-DUMP.md only; a name not found falls to the next in its list). Device build (after FEEL: flash image 543,820 B, SRAM unchanged): SRAM free 13,284 B (was 14,196: the groove state and the chord repeat), 8 KB spare kept. basic.txt: the same 6 baseline failures (kl1, busy3 x3, edrows x2); all idea tests, seq128, guitar_latch pass. Test-only host hooks added: evlenT, nkeyT, evhashT, kicklockT (ui/play.c).

**Carried over, still the user's call:** which duplicate removals to apply (docs/PRESET-DUPES.md, by cluster number or "all very close"; 42 A/B WAVs in app/build/dupes-ab/ not yet judged). Phase 5 drum work is done bar listening; see docs/DRUM-KEYMAP-PLAN.md. Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM.

## Start here (2026-12-02, latest: PRESET REVIEW DONE, WAITING ON THE USER'S PICKS)

**Done: the preset review** (docs/PRESET-REVIEW.md: a table per engine of which presets would gain, which function and why). **No preset was changed, none added.**
49 before/after WAVs (OFF, a gap, ON, one file each) in app/build/review/ (gitignored; regenerate with `./build.sh --host` then `python3 tools/renders/review.py ABSOLUTE_OUTDIR [NAME ...]`; the table `J` in that script holds every ON setting). All were posted in the conversation; **not yet judged**.
New host script command `par T ID V` (any parameter id of part T; an FX id is 0xA0 + its number: ANALOG's SUB / filter envelope are P_LN2..P_LN4 = 85..87, poly mod FX_MM 173 / FX_TU 172, ring 191, OSC 2 > PW 192, drift 73, VINT 125; see the table in the script).
Findings worth remembering: JUNO got no new engine function (its gain is PWM and VINTAGE on presets lacking them); PROPHET's own presets already use the engine's functions (4 would gain VINTAGE; the 125 converted patches stay); MODAL's new materials, GUITAR SITAR and PLAITS FM suit **new** presets only (no existing one gains); bass presets with TRANS are played that much higher in renders (a SUB under a note at 16 Hz is inaudible).

**Wider pass (same day, the user: "run the wider pass")**: docs/PRESET-REVIEW-WIDE.md, generated by `tools/renders/review_wide.py doc` (all 1078 presets of 26 engines, decoded from preset_pack.h, scored by rule); 53 more renders `wide-*.wav` (`review_wide.py render ABSOLUTE_OUTDIR`). The generic VINTAGE/DRIFT (voice.c, any engine but DRUM; only 36 presets set it) proposed for the analog-model engines: 191 tier A (poly sustained) + 168 tier B (lead/bass, lighter); a spread of each list is rendered, a pick applies to the whole list. JUNO caution: its DCOs are stable by design, so VINT there is taste; PWM is the Juno-true option (37 presets). The first pass (docs/PRESET-REVIEW.md) stands.

**DIGITAL WAVE (user, 2026-12-02): carriers only, 7 steps, level make-up** (eng_digital.c: CARR table, dg_sw, dg_mk). WAV = SINE, HALF-, HALF, ABS-, ABS, QRT-, QRT (value 0..6; '-' = half the wave, half the sine); the modulators stay sine; each step has a fixed gain (dg_mk, measured: the full steps land within ~1 dB of the sine's level on average 0.0 dB). In scripts the edit values are now 2 HALF, 4 ABS, 6 QRT (review.py, review_wide.py, gaps.py updated). Renders: app/build/review-wave7/ (full steps and `-soft`), not yet judged.

**APPLIED (the user, 2026-12-02: "apply all"; he has no time to go through them): every review list is in the presets, one commit each** (0c176d9 ANALOG 24; 555d0fb JUNO 88; 1169327 WHEEL 5, LOFI 2, GUITAR 3; 3d25394 VINTAGE + DRIFT on 265 presets of HYBRID, MINI, ACID, VECTOR, STRINGS; 67da839 PROPHET 18 of our own). Revert one group = revert its commit. VINT/DRIFT on presets now 377 of 1078 (was 36). Tools: tools/apply_review.py GROUP (rows into preset_pack.h, ANALOG's tables in eng_analog.c, PROPHET via tools/prophet_review.json merged by prophet_presets.py), tools/renders/check_applied.py ENGINE.. (each applied preset rendered as it now is vs its review render, spectral shape). **preset_pack.h is now the truth for these rows; the plain tables in eng_*.c (and hybrid_patches.h etc.) are NOT updated** (tests/pack_test.c, which would repack them, is not in this tree). Left out: PLAITS FM comparisons (not upgrades), MODAL/GUITAR/PLAITS new presets (the user's say-so); **77 rows could not take their VINT/DRIFT (no free packed extra: 4 pairs max), mostly the Juno-106 bank; ANALOG G-FUNK LD took no drift**. Not re-levelled: ANALOG SUB presets are a little louder (trims not redone); 'maybes' were applied too (ZAP, KOTO, SOFT FLUTE, STRING ORG). The ON values were first guesses: tune by ear.

**NEXT (the user's call):** tune what he hears off (any group), the 77 rows with no free extra (a wider extras row, or drop an old pair), new presets for the unused models (MODAL tubular / steelpan / pipes, GUITAR banjo / sitar, PLAITS FM, DIGITAL waves) only when he says.
Then: iconic sounds batch 2 (songs with documented patches; DX7 sounds; compressor/sidechain deferred), a device CPU bench of PROPHET and the new models.

---

# HANDOFF archive: earlier "Start here" sections, newest first

## (archived) Start here (2026-12-02, latest: ENGINE GAPS BUILT (a7ecc7f, 8e046f2); NEXT: PRESET REVIEW)

**Done last session: the remaining engine gaps** (report docs/ENGINE-GAPS.md, its last section lists what was built and what the code check corrected). Engine functions only, **no presets added**:
LOFI short noise register (WAVE NOIS, DUTY >= 96, shown REG LONG/SHORT); MODAL MODEL +TUBULAR STEELPAN PIPES (values 7..9); GUITAR MODEL +BANJO SITAR (4, 5; SITAR's bridge `buzz`);
DIGITAL operator WAVE (EDIT 8: SINE HALF ABS QRT; own SOUND row); PLAITS MODEL +FM (4: HARM ratio, TIMB index, MORPH feedback, AUX sub); WHEEL ROTR +V1 V2 V3 (scanner vibrato, rotor off).
Renders for listening: tools/renders/gaps.py ABSOLUTE_OUTDIR (uses the host script command `edit T K V`, new: sets part T's EDIT value K 0..7 after a `sound`); sent, **not yet judged**.
Not built: VOICE attack noise (no free EDIT slot / FX id), WSEQ user sequences (a UI job). Not benched on the device (all CPU figures are estimates). Free SRAM 17364 B, image 527944 B.
Already existed (do not re-propose): GUITAR legato, PHASE resonance waves, DIGITAL per-operator level and detune (FX_D_L2.. / T2..).

**NEXT TOPIC 1 (the user's order): the PRESET REVIEW.** Go through the existing presets of every engine with the new functions in view and decide which would sound better using them; propose, never change a preset's sound unasked.
Features to check each preset against:
- ANALOG: poly mod, ring mod, OSC2>PW, filter envelope, SUB, drift (brass, bells, plucks, sync leads, pads).
- JUNO: its new features (PWM pads etc.). PROPHET: Prophet-600 poly mod, key tracking, 8 wave combinations (its own presets after the user's listening; trims were auto-set).
- The new ones above: LOFI short noise (noise/hat presets), MODAL's three materials (no preset uses them yet: candidates for new presets), GUITAR BANJO/SITAR (same), DIGITAL's operator waves (EP, bass, organ presets), PLAITS FM (same), WHEEL V1..V3 (organ presets that use the rotor off or want a vibrato).
Method: list per engine which presets would gain and why (a short table), render before/after pairs (OFF then ON per working rule 3: `python3 tools/renders/iconic.py`, `tools/renders/gaps.py` as models; the `edit` command sets a value), post every WAV in the conversation, and let the user pick. New presets for the unused models are a separate, user-approved step (adding presets: the packed tables, tools/gen_presets.py; PROPHET's tools/prophet_presets.py is the worked example).
Then: iconic sounds batch 2 (songs with documented patches; DX7 sounds; compressor/sidechain deferred), a device CPU bench of PROPHET and the new models.

## (archived) Start here (2026-12-02, latest: PROPHET ENGINE (engine 30, 193 presets incl. 125 converted Prophet-600 patches); NEXT: PRESET REVIEW)

**Done last session: the PROPHET engine** (app/yh/eng_prophet.c, ENGI_PROPHET 30, NENGINES 31; in ENGINE_ORDER after PLAITS; SYN_PROPHET / IN_PROPHET;
vcost 6 = HYBRID's, an ESTIMATE: not yet benched on the device; image +6.2 KB to 520132 B, SRAM free unchanged 18404 B). A Prophet-5 after its
panel on ANALOG's pieces (an_osc/an_saw/an_pulse BLEP, the sync BLEP, the MOOG ladder with FMINI's resonance law, an_fl/an_fst filter envelope state):
OSC A (SAW/PLS/SAW+PLS, PW A, slave of SYNC), OSC B (SAW TRI PLS and combos, RANGE, DTN, PW B, MODE KEY/FIXED/LOW = low-frequency oscillator),
MIXER (MIX, NOISE, DRV), POLY MOD (sources: filter envelope FE AMT bipolar, OSC B B AMT, one sample late; destinations FREQ A/B/both, PW A/B/both,
FILTER on/off, cutoff coefficients every 16 samples), 4-pole ladder (MODL, CUT, RES, KTR), a filter envelope of its own (FX_P_FA..FR, always on) scaled
by the part's ENV>FILTER. LFO (wave/rate and the P_LD_* depths), GLIDE, UNISON and VINTG (drift) are the part's generic ones. New FX ids (core.h
FX_P_BM .. FX_P_PWA, NFMX now 46 of 48; FMX_BITS in P_LN0, LN2..LN6; params.c FMX_DESC). Not modelled: the Rev3 filter's exact curve, the 5-voice limit,
a separate mod-wheel amount. The three ANALOG special cases (voice.c track_post, params.c sound_gen_range, edit.c's FILTER row) cover PROPHET too.
**Presets**: the source is tools/prophet_presets.py (rows, packed extras, type letters, trims); run it to regenerate app/yh/preset_pack.h (it decodes the
current one, replaces PROPHET's rows, repacks with tools/gen_presets.py: the other engines' bytes stay identical, `--check` proves it) and
app/yh/prophet_data.h. 68 presets (28 factory-style, then batch 2: 40 song-inspired and technique sounds: LETS GO LEAD, HELLO SYNC, BURNING LEAD/BASS, DAVIS EYES, AIR TONIGHT, RUN LIKE LEAD, RIGHT PLACE, TELEKON PAD, PURPLE KEYS, sync/brass/string/pad/bass/pluck/mallet/key/FX/drum/arp variants; by ear from the technique, NOT from Sequential's licensed bank or patch sheets, which we must not copy; names are ours; the song pairings come from web sources, no exact values were found; batch-2 trims were auto-set from the raw render gains: sustained 12 dB, short 18 dB). The first 28: P5 BRASS / BRASS STAB, STRINGS / STRING PAD, PWM PAD, WARM PAD, P5 BASS, SQUARE BASS, POLY BASS, SYNC LEAD / SWEEP,
P5 LEAD, PWM LEAD, VIBRATO LEAD, POLY ZAP, LASER, POLY BELL, GLASS BELL, METAL HIT, P5 PLUCK, P5 CLAV, P5 KEYS, TRI KEYS, LFO WOBBLE, NOISE SWEEP, WIND,
ARP PLUCK, INIT. Adding one: add a P(...) line before INIT, rerun the tool; basic.txt's `turn PRESET 296` may need a nearby number. Renders:
`python3 tools/renders/iconic.py OUTDIR prophet-<name>` (all 28 are in SOUNDS; eight were sent, **not yet judged**: listening and the trims are the user's).
Open: a device CPU bench of PROPHET (VCOST is a guess; tools/bench), and the presets' levels (trims are by the raw render gains).

**Prophet-600 import (2026-12-02, the user: "convert all").** github.com/MarcGoudy/guru-600 (GPL-3.0, an FM-1 Prophet-600 firmware on Felucca) has 255 sounds. PROPHET now follows
its engine's laws (eng_p600.c; any of saw/tri/pulse per oscillator, A FRQ / B FRQ in semitones with 24 = the note, PW 2..98 %, poly mod in semitones to FREQ A
(5 oct envelope, 4 oct OSC B) / cutoff / PW A, KTR OFF..FULL as 0/64/127, the circuit's hiss for self-oscillation), so a patch carries over field for field
(tools/prophet_p600.json: parameter values only; tools/prophet_presets.py converts; my first 67 presets were re-expressed in the new laws by `legacy()`: they
should sound near what they did, **not re-listened**). Converted: the 100 v2022 community patches (101..200; authors in LICENSING.md) and Guru's 25 originals
(231..255, Marc Massé). **Withheld**: the 100 Sequential factory programs (no licence stated) and Guru's 30 Surge-XT-derived sounds (201..230, origin "surge", author Claes;
licence not confirmed: ask the user, or check Surge's factory-patch licence). Not carried: 12 patches' velocity>filter and every wheel setting, HPF/SUB/LFO B (none in these patches).
A Prophet-5 vs -600 note: same voice architecture, the 600 has 6 voices, MIDI, 100 programs; its poly mod has no PW (Guru adds it, as the 5's) and ours also reaches B.
Trims: tools/prophet_trims.json (auto from raw render gains: sustained 12 dB, short 18 dB; AW LASER HARP and a few are quiet by nature, capped +20 dB).
NFMX is 48, the limit: no more FX ids (FX_P_AF/BF the last). PR_MAX 1280 (presets.c). Free SRAM 17380 B.
**To add presets**: P(...) lines in tools/prophet_presets.py (first-law values, converted by legacy()) or JSON entries; run the tool, `./build.sh --host`, render, and
re-run the trim calibration (see git history of this session: render all with zero trims, trim = 2 x (gain - 12 or 18)).

**NEXT TOPIC 1 (next session, the user's order of 2026-12-02): the REMAINING ENGINE GAPS.** The review so far covered JUNO, ANALOG and the Prophet question (PROPHET is built).
Do it for the rest, each engine in app/yh (HYBRID, MINI/FMINI, DIGITAL, FM6, PHASE, LOFI, WHEEL, STRINGS, OMNI, KALIMBA, MODAL, GUITAR, ACID, DRIFT, PLAITS, VPS, WSEQ,
TERRAIN, VECTOR, VOICE, NOISE, DRUM): what the real instrument it models normally has, what our engine has, what is missing, with a cost (CPU, RAM, flash; NFMX is full at 48,
free SRAM 17380 B, the user's CPU baseline ~60 % peak, 4 tracks of 16ths) and a recommendation per gap. Report first; build nothing until the user picks.
**NEXT TOPIC 2 (later, the user's): a PRESET REVIEW.** The new ANALOG features (poly mod, ring mod, OSC2>PW, filter envelope, SUB, drift), the JUNO ones and now
PROPHET (and its Prophet-600 poly mod / key tracking / 8 wave combinations) may suit existing presets (ANALOG's brass, bells, plucks, sync leads, pads; JUNO's PWM pads; PROPHET's own after the user's listening). List which
presets would be better with them, render before/after pairs (OFF then ON shape per working rule 3), and let the user pick; never change a preset's sound
unasked. **Then** the review's remaining gaps (the rest of the engines), and iconic sounds batch 2 (HANDOFF item from 2026-12-01: songs with documented
patches; DX7 sounds; compressor/sidechain deferred).

## (archived) Start here (2026-12-01, latest: ICONIC SOUNDS ENGINE FEATURES BUILT (commit 07d3b0e); NEXT: per-engine feature review)

**Iconic sounds (resumed; user: "not the sounds but they sound good, a path worth continuing"; use songs with documented patches, e.g. Nightcall).**
Built in 07d3b0e: ANALOG sub-oscillator (ANALOG_X sub), the filter envelope of its own (new engine_t hook `.fenv`, the ADSR stays the amp;
ANALOG_X on/a/d/s/r), OSC 2 range/wave per preset (ANALOG_O2), drift via `XP(P_DRIFT + 1, v)` (127 = off). Presets: PROTOVISION BASS, PROTO OPT 1/2,
PROTO SUB BASS, NIGHTCALL BASS / PAD (ANALOG), NIGHTCALL ARP (JUNO), plus batch 1 (Take On Me, Jump, Da Funk...). Renders: `./build.sh --host` then
`python3 tools/renders/iconic.py build/iconic NAME...` (-20 dBFS RMS normalised); send each WAV with a caption; listening is the user's.
Open: Nightcall HPF mapping is a guess, bass LFO fade-in/wobble, pad PW 85 %, DX7 keys; CPU not re-measured (user's baseline ~60 % peak, 4 tracks of 16ths,
K2-K4 effects 100 %); new per-preset settings are table-only (no UI rows); batch 2 and DX7 sounds; compressor/sidechain deferred. Ask the user which
genres/eras come next. Packing the presets needs the scratch tree ~/fm1/.scratch-jiant (see git log / UPSTREAM.md).

**NEXT TOPIC (user's request, 2026-12-01): a review of every engine against the real instrument it models.** For each engine: what the real thing
normally has, what we have, what is missing. Start with JUNO (what a Juno-60/106 has: DCO saw/pulse/PWM, sub, noise, HPF 4 steps, 24 dB-ish IR3109
LPF, chorus I/II, ADSR, LFO with delay, portamento, etc.), then the rest. Also answer: do we have a proper PROPHET engine? (Prophet sounds are now
approximated with ANALOG/JUNO; a Prophet-5 has two oscillators with sync and poly-mod, filter env/LFO mod, unison). Report first with costs and a
recommendation per item; build nothing until the user picks.

**Ready-to-paste prompt for the next session:**
> Read HANDOFF.md (Start here). Two things. (1) Engine review: for each engine in app/yh (start with JUNO, then ANALOG, the rest after), list what the real
> instrument it models normally has, what our engine has, and what is missing, with a cost (CPU, RAM, flash) and a recommendation per gap. Also tell me
> whether we have a proper Prophet engine, and if not what it would take. Report first, build nothing until I pick. (2) After that, continue the iconic
> sounds work (batch 2, songs with documented patches; send WAVs; I listen) and ask which genres or eras come next.

**Done:** the GUITAR role (CR_GUITAR = 4, last of the cycle; `CR_CHORDY(r)` = CHORDS or GUITAR, used wherever the chord
keys, LEDs, chord rows apply). app/crystal/guitar.c: `gt_voice` (the chord's pitch classes to a guitar shape: open
strings or a 4-fret position, lowest string the root, else the fifth, doubling/muting/fret costs; cached by mask+root;
C x32010, Am x02210, F 133211, G 320003) and the strum jitter (humanity 20 %). app.c: `chord_notes` voices a GUITAR
track, `guitar_strum` (strings low to high over 50 ms + 4 x the STRUM knob's ms, string i at i x span/(n-1), timing
and velocity jitter, never earlier than the string before). The sequencer and LATCH strum the same way (both go
through chord_sound). play.c: a held GUITAR chord key strums again every 1/8 at the tempo, up and down in turn, stops
on release. Tests: basic.txt role cycle (LEAD > GUITAR > CHORDS), app/tests/guitar.txt (renders guitar-strum.wav).
Costs: free RAM 23,540 B (was 23,892).
**Then (same day): the controls and the plate.** `set.gtr[tr]` = {strum mode, repeat division, humanity %} (guitar.c GM_ /
GS_; defaults ALT, 1/8, 20; SET_MAGIC bumped). A GUITAR track's EDIT > SOUND page has a last row GUITAR: K1 STRUM (DOWN UP
ALT BLOCK BASS+CH UP-DN-UP), K2 REPEAT (OFF 1/4 1/8T 1/8 1/16T 1/16, at the track's tempo; no tempo control), K3 HUMAN
0..100 %; HOME resets them (play.c ge_* wrap the synth_edit_* calls). Gate and span stay the GATE and STRUM aids.
`guitar_strum(.., step)`; `gt_step[tr]` counts strums (ALT; a live key press restarts at down). The plate on GUITAR: the
nine white keys play the shape's strings low to high, then again an octave up (chord_notes of cur_chord, i % n, +12 x i / n).
Tests: guitar.txt, guitar_plate.txt, guitar_edit.txt (render guitar-modes.wav).
**Fixes (same day, after the user's first notes):** the EDIT row's values now redraw at once (view.c vw_sig_of hashes set.gtr);
LATCH on GUITAR repeats like a held key (play.c gl_at; test guitar_latch.txt, render guitar-latch.wav); a released GUITAR string
rings GT_RING_MS (2500 ms) before its note-off (app.c notes_off; a string struck again drops the late off). Then the ring is GT_RING_MS 12 s (the preset's own decay and
NVOICE 8 a part are the real limits); a new GUITAR chord damps the old chord's other strings after 150 ms (app.c gt_damp).
**Decay (user: follow the preset):** the GUITAR engine's string already decays by its preset (DECY, MUTE, DAMP; the ring cap only
ends a note late). eng_guitar.c: model T60s doubled (NYLON 9, STEEL 13, ELEC 15 s at A2) and the clamp 8 > 20 s: -40 dB at
2 s (PALM MUTE 1.8) to 8 s (SHOEGAZE GTR). The shared pool is GT_POOL 8 strings, NVOICE 8 a part.
**Long ring + muted presets (same day, the user's call):** GT_POOL 8 > 12 (RAM free 23.5 > 18.5 KB), model T60s NYLON 16 / STEEL 24 / ELEC 28 s, clamp 45 s
(the per-part NVOICE 8 stays the other limit); five chord-playable muted presets before INIT (MUTED NYLON / STEEL / SHAMISEN /
ELEC / DISTORTED; GUITAR_NP 39). preset_pack.h is regenerated with Yehnah's tools/gen_presets.py + tests/pack_test.c, which live
in ~/fm1/.scratch-jiant (copy it, add the rows to its eng_guitar.c plain table, `pack_test <dir>` then `gen_presets.py <dir> <dir>`).
Adding a preset to an engine shifts basic.txt's `PRESET 291` walk. Test guitar_long.txt (renders guitar-long.wav). Awaiting the
user's listening: the user kept the long ring and pool 12 (2026-12-01).
**Presets:** a mono preset (synth_preset_mono) is hidden from CHORDS/GUITAR in the PRESETS list and the preset knob (pst_fits,
pr_fits), and a role change onto them moves to the next chord-playable preset (test guitar_mono.txt).
**Not built:** guitchordi's three plate velocity rows (0.36 / 0.72 / 1.0), stopping the previous strum's tail on a new chord,
SHUFFLE / RND / FULL CHORD modes, gate as their per-step share; a sequenced chord strums once per step (no repeat); the
crystal's strum direction and HEAT dice and the VOICING aid are ignored on GUITAR; role symbol = three shortening bars.
Not listened to (the user's), CPU not measured. Options 4 to 6 of the guitar sound (KALIMBA body, cabinet/DIST,
multisamples) not started.

**Next topic (2026-12-01): the remaining flash.** Find out how much flash and RAM are left and what they could buy: a 5th or 6th track, more project
slots, more engines (backlog D's PLAITS models), more presets, longer sequences (128 steps). Report first with costs and a recommendation per item,
build nothing until the user picks. Known: app/build/chrysalith.bin 511,908 B, -res.bin 105,466 B, ELF text 543,460 / bss 370,756; free RAM 18.5 KB
(HANDOFF Start here); the flash capacity itself is not noted here, so find it (base/ docs, linker script).

**Topics left from the user's list (one per session):** gem vs crystal naming; more than 64 steps (128); the missing Yehnah
held layers (FX held, SCL held, EDIT held, REC extras, SEQ tools, SAVE layer, HOME's SWARM / IDEA ALL / FAVORITE).
**Parked:** the quiet Em (chord track, PYRITE, HARPMAJ1); boot pops at the headphone switch are hardware. **Backlog:** C. a
signature extra per gem's IMPURITY. D. PLAITS (2026-12-01, compared with github.com/aarongrando/jamesos-plaits: it ports all 24 Plaits models,
mostly bit-identical to official, no presets or control mapping in the repo): (a) new models Dual Wave (virtual analog) and Grain Cloud (swarm), our
own presets; Harmonic is probably our ADDTV already; (b) listening A/B of our 4 models against JamesOS's (build its package on the host, render same
notes, send WAVs) to decide whether to (c) fix our approximations (per-sample parameter smoothing, slope BLEP, particles diffuser) or take
JamesOS's engines (C++ sources, mixed licences, preset remap). The user wants the best sounds; speed is not an issue. **Findings to keep:** as in HANDOFF-ARCHIVE.md (gem blend, track_sound, gem_defaults.py).

## (archived) Start here (2026-12-01, latest: HELD-LAYER GRID COMMITTED (fa7a796); NEXT: FLASH BUDGET AND ENGINE SOUNDS)

**Done last session:** REC, SEQ and HOME held layers draw as one grid that fills the panel (view.c `vw_lgrid_over`,
`vw_lgrid_ink`, `vw_lcells`, `vw_lbox`): off, on (gem colour + dot), dim, pressed (white); no title row, no legend. Host-checked,
not tried on the device. **Yehnah held settings we still lack** (not built): FX held (REPEAT, STUTTER, ARP, RANDOM, LPF/HPF,
OCT, DECAY/ATTACK, DELAY, CLR PUNCH, mutes, macro knobs, latch); SCL held; EDIT held; REC extras (CLEAR, CLICK, REVERT ALL,
CLR FX, NAME, redo, COUNT-IN); SEQ tools (REVERSE, SHIFT, BEAT, REV/FILL LANE); a SAVE layer; HOME's SWARM, IDEA ALL, FAVORITE.

**This session's topic: available flash, and improving some engine sounds.**
- Flash is 1 MiB (base/docs/SD.md). Last device build (app/build): chrysalith.bin 508308 B = text.bin 456316 + data.bin 4172
  + ramtext.bin 83556 (RAM code, check how it is counted); the resource file chrysalith-res.bin is 105338 B. First job: get the
  real numbers from `./build.sh` (and the linker map / chrysalith.elf with `size`/`nm --size-sort`): flash used by code, by
  resources (samples, tables, fonts, crystal art), by the base, what is left, and what the biggest symbols are.
- Then, with the headroom known, the user wants some **engine sounds improved** (engines: app/synth, app/inst fm6.c / drum.c,
  app/h1, app/plate, app/seq). Ask which engines, if not named. Design changes to a sound's character are the user's: propose,
  then wait. Render WAVs (tools/shootout) and post them as playable files; listening is the user's.
- Remember the CPU erratum (no 64-bit multiply beside a load), no `double`, and that more sound data may mean more flash and
  more CPU: report both for each change.

**Topics left from the user's list (one per session):**
1. **Gem vs crystal naming** across the firmware (on-screen CRYSTAL = the page, GEM = the choice; code `set.crystal[]`).
2. **More than 64 steps** (e.g. 128): SQ_NSTEP 64, SQ_NEV 128, SQ_PACKED 6 bytes, the song store's 12-bit at/len (< 4096
   ticks = 85 steps at 48 ticks) would need widening, song.c asserts at lines 61, 67.
3. The missing Yehnah held layers above, if wanted.

**Parked:** the quiet Em (chord track, PYRITE, HARPMAJ1: no measurable drop in a render; may render again with tape saturation
or lower bass). Boot pops at the headphone power switch are hardware (no mute pin); a late I2S start changed nothing.
**Backlog:** C. a signature extra per gem's IMPURITY (CALCITE's second DELAY tap, DIAMOND's high shelf), held until A and B are heard.

**Findings to keep:** the gem is ~30 % of the knob at x = 0.2 and full from x = 0.5; `cr_character` blends tone/width/depth/hold
and feed/wob above 50 %; time and wkind are not blended; `track_sound` re-suits the gem (and resets both effects via `gem_set`)
on any preset change unless `set.picked`. `tools/renders/gem_defaults.py` renders each gem's two default effects.
**Tests, worktree notes, installer URL:** as in the archived Start here (HANDOFF-ARCHIVE.md).

## (archived) Start here (2026-11-30, latest: IDEA ALL AND SOUND BY GENRE, FIRST RUN; NEXT: THE USER'S EAR AND MARKS)

**Done this session (committed):** the IDEA page's K4 is now **what OCT+ throws**: TRACK, ALL (one genre and progression over every
track, each its role, one UNDO), TRK+SOUND, ALL+SOUND. **OCT+ throws** (it no longer "keeps": a throw stays until the next one),
**OCT- puts back** the patterns (seq_undo_mark once, the delete loop per track) AND, if the throw changed the sound, the page's own
snapshot (inst, preset, send, tempo of the four tracks, taken at the first throw). SOUND (ui/idea.c IA_SND, one row per genre, in
IA_GENRES' order): per role a list of presets by name (a name not found falls to the next; all 300 names were checked against
docs/PRESET-DUMP.md), the drum kit one of two, the reverb send from the genre's wet ((wet-50)*64/50), the **tempo a random value in
the genre's range** (applied only with SOUND). **ALL+SOUND also sets the song's key**: a chord set of the genre's mode (IA_MINOR bits: MIN1-8 or MAJ1-8) and a random root (harmony_set), put back by OCT-; TRK+SOUND keeps the song's key (the other tracks' notes are absolute). Not applied: the gem, the plate's size/tone, delay (the user, 2026-11-30). Yehnah's
tables used only 6 engines; our lists also use GUITAR, MODAL, KALIMBA, DRIFT, JUNO, MINI, STRINGS, WHEEL ... Fixed on the way: a
w[24] overflow in ia_knob's GENRE toast (stack smashing). Tests: idea.txt / idea_all.txt now throw with OCT+; tests/idea_sound.txt
(IDEA ALL, ALL+SOUND on JAZZ, OCT- puts tempo and sends back). Host tests and the device build pass; image 506,588 B, SRAM free 24,356 B.

**NEXT:** the user marks docs/PRESET-DUMP.md / the IA_SND lists (the 11 new genres' lists are first guesses; Yehnah's 13 are mine too:
his engine lists were not copied, only the idea); then the user plays the throws on the device. Open: a gem hint for a genre (not
applied), delay time and reverb type (not mapped), a held key for IDEA ALL (K4 chose it: no key taken), the OCT+ throw's tap on the
device, genre cards showing the tempo, a throw's sound preferring the preset's suited gem (in_suits) as a tiebreak.

**Not done / not seen on the device (from before and now):** the scroll's smoothness and cost; the three power-on
sounds; PAN's cost; MIXER's lattice simplified; toasts have no display; the old render scripts; the roll's look on the
device; SEQ on the device, the user's SEQ notes (backlog), SLD on a chord, ARP SEQ's CPU on CHORDS, JUMP / REV TIMES /
WALK / CLIMB RATE knobs, CALCITE's second DELAY tap, the dropped effects' code.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit`, and run tools/refresh.sh by hand after.
**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load"); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass. The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds.
**The installer is http://localhost:8001/install/ (./install.sh, a release build), not the raw .fwsc** (the user).
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**


## (archived) Start here (2026-11-30, latest: THE USER'S NOTES ON THE 2026-11-29 BATCH: HEAD, CARDS, MIXER, WRAP, DRUMS)

**Latest (the user's, 2026-11-30; DESIGN.md not yet updated for these):**
- **Head** (view.c vw_over): CRYSTAL, TRACKS, MIXER share one static head: row 1 the preset (left) and the chord, or the
  note held (right, FONT_M); row 2 `T1`, the BPM (red recording / green playing), the chord set and root. No gem, no
  symbol, **no messages** (app_say no longer shows in the head; knob-turn toasts have no place on screen now, the
  clear-track question has its page). Own heads (vw_head_own, vw_pr_over, vw_ed_over): PRESETS, EDIT / ENV / LFO, SCALE,
  GLO, ARP, SEQ, SAVE (title, place, track and preset). The page names centred under the head (VW_TABS 44); the bottom
  bar gone. VW_HEAD 60, VW_CARDS 188, cards 48 high (rows pages' VW_RCARD_H 36), PG_PAT / RW_Y0 / PR_ROW0 62.
- **Cards**: K1..K4 prefix gone, label centred (FONT_XS), the word one size (vw_cardword: cap 10.5, squeezed to 0.8,
  else it scrolls, ink clipped through a strip; vw_tick sweeps the card rows every 60 ms while one scrolls). PATTERN
  shows OFF at 0; LENGTH / TEMPO values bare numbers.
- **Lattice gone** from PRESETS, TRACKS, MIXER, EDIT / ENV / LFO, GLO, ARP (the scroll sweep would redraw it). MIXER's
  strips draw each track's own lattice (vw_pg_mixer: its gem's system and PATTERN, simplified), grayed above the level
  line, in the gem's colours below.
- HOME order CRYSTAL, PRESETS, TRACKS, MIXER. Choice settings wrap round (wrapn in play.c; the 0..127 ones clamp);
  two-value ones flip. Fixed velocity the default. A latched chord's key struck again strikes it again (no off).
  KEYS mode: every key the glow (the system LED level), held lit. DRUMS: OCT -3..+3 is the style (FLAM, GHOST, SHORT,
  plain, ratchet x2 / x4 / x8; a modifier key still wins).
- Host: basic, view, screens, demo pass; device build: every check passes, image 467,768 B, SRAM free 24,532 B (the
  scroll strip 3.6 KB).

**NEXT: the user's further feedback** on this batch (a new session takes it). **Not done / not seen on the device:** the
scroll's smoothness and cost; the three power-on sounds; PAN's cost; MIXER's lattice is simplified (no AGE shapes);
toasts have no display; the old render scripts. **Still from before:** SEQ on the device, the user's SEQ notes (backlog),
SLD on a chord, ARP SEQ's CPU on CHORDS, JUMP / REV TIMES / WALK / CLIMB RATE knobs, CALCITE's second DELAY tap, the
dropped effects' code.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit`, and run tools/refresh.sh by hand after.
**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load"); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass. The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds.
**The installer is http://localhost:8001/install/ (./install.sh, a release build), not the raw .fwsc** (the user).
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md.



## (archived) Start here (2026-11-29, latest: THE USER'S BATCH: HOME PAGES, MIXER, TRACKS, PLAY MODE, ARP ROWS, GEM SHAPES, SOUNDS)

**Latest (the user's list, 2026-11-29; DESIGN.md §2, §2.2, §9.1, §9.2):**
- HOME: CRYSTAL, PRESETS, MIXER, TRACKS (TRACK gone). **TRACKS** as Yehnah's: rows (role symbol, preset, engine,
  length, MUTE / SOLO / dB, the pattern), K1 ROLE · K2 MUTE (OFF SOLO MUTE) · K3 LENGTH · K4 TEMPO. **MIXER** as
  Yehnah's, the selected track: K1 LEVEL · K2 PAN · K3 MUTE · K4 SPACE (the user: SPACE in her DJ FILT's place);
  strips in each gem's colours (icon, facet column, send column, pan dot). OCT- on MIXER is plain OCT- again. New:
  synth_part_pan (synth.c, a balance; the send taken before it), set.pan / set.solo (settings "CRYK").
- The head: the preset's name large and the role's symbol (view.c vw_role_sym); no gem name, role word or engine.
  The page bar's pages centred.
- **GLO PLAY row: K1 MODE CHORD / KEYS** (KEYS: every pitched track a chromatic keyboard from F, CHORDS too; keyboard
  lights). **ARP one page of two rows** (ARP, FEEL); the rule "a section of settings is one page of rows" in §9.1.
- AGE's shapes per gem (view.c vw_motif); the splash's IMPURITY split back (splash.c: vw_split was left out).
- Power-on sounds: DIGITAL RHODES, OMNI SOFT BASS, KALIMBA KALIMBA (app.c INST0 / PRESET0). basic.txt puts FM6's old
  three back with a new host-only test command `sound T INST NAME` (app.c app_host_cmd), as its checks were FM6's.
- Flash (device build): app image 478,988 B of the 581,564 B slot (102,576 B free, 82 %); resource region 105,338 B of
  167,936 B (62,598 B free); the projects' pool 28 sectors, fixed.

**NEXT: the user tries it on the emulator / device**: the new head and symbols, MIXER and TRACKS, PLAY MODE KEYS, ARP
rows, the gems' AGE shapes, and **listens to the three new power-on sounds** (picks: choose others if they don't fit).
Not measured: the device's CPU with DIGITAL / OMNI / KALIMBA on (the ledger's S4 says each cheaper than FM6), PAN's cost.
**Still from before:** SEQ on the device (STEP, NOTE, SPICE, all 21 SPICE types, the clears), then the user's SEQ notes
(backlog); a listen to build/renders/gem_defaults/; a look at GLO's rows on the emulator.
**Not done:** SLD on a chord; ARP SEQ's CPU on CHORDS; JUMP / REV TIMES, WALK / CLIMB RATE have no knob; CALCITE's
second DELAY tap; the dropped effects' code still in layers.c / app.c / synth.c; the old render scripts assume K2..K4
and eight gems.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit` (git refuses a link there), and run tools/refresh.sh by hand after (the hook's fails without base).
**Tests:** ./build.sh (checks ok, image 478,988 B, SRAM free 28,132 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. The post-commit refresh is done when
`flock -n build/refresh.lock true` succeeds.
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-29, latest: FX HELD TURNS K3 / K4 TO THE EFFECTS; THE FX PAGE GONE)

**Latest (the user's, 2026-11-29; DESIGN.md §1.5.4):** FX held + K3 / K4 goes round AGE's / IMPURITY's effect list,
a detent an effect, from any page, at once (no 400 ms); K1 K2 nothing; the page doesn't change: K3 K4's cards show
the effects while FX is down (CRYSTAL as ever; card pages and EDIT ENV LFO GLO's lit row; MIXER and PRESETS the toast
only); FX lit while held. **The FX page is gone** (it only chose effects; nothing adjusts an effect itself: an FX page
only if effects get settings of their own). A tap of FX does nothing. SEQ's FILL still plays while FX is held; the old
gap (FX's press opened the page) is gone. play.c fx_held / fx_knob, view.c vw_fx_card; S_FX and PG_FX removed (the
"page" probe: SOUND 50, ENV 60, LFO 70, STEP 80, NOTE 81, SPICE 82). The user to try it on the emulator.

**NEXT: the user tries SEQ on the device** (http://localhost:8000/ or the installer): STEP, NOTE, SPICE on each role,
every SPICE type (all 21 kept to judge on the device: the list may shrink), and the clears. Then tunes or drops.
Still waiting from before: a listen to build/renders/gem_defaults/ (the nine gems' defaults); a look at GLO's rows and
the one-row cards on the emulator (long gem names, AMETHYST GEODE, the tightest).
**Not done:** SLD on a chord (notes only); the device's CPU with ARP SEQ on CHORDS not measured; JUMP / REV TIMES,
WALK / CLIMB RATE have no knob. CALCITE's second DELAY tap; the dropped effects' code (WAVEFOLDER .. PITCH DRIFT)
still in layers.c / app.c / synth.c; the old render scripts assume K2..K4 and eight gems.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit` (git refuses a link there), and run tools/refresh.sh by hand after (the hook's fails without base).
**Tests:** ./build.sh (checks ok, image 471,620 B, SRAM free 27,956 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. The post-commit refresh is done when
`flock -n build/refresh.lock true` succeeds.
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md.
**Backlog, the user's (2026-11-29):** come back to the SEQ notes (the user's notes on STEP / NOTE / SPICE after trying
them on the device: still to be given and worked through).

## (archived) Start here (2026-11-29, latest: GLO ONE PAGE OF ROWS, THE VELOCITY; THE CARDS IN ONE ROW; SEQ'S PAGES BUILT)

**Latest (the user's, 2026-11-29):** GLO is one page (was GLO, SPACE, MENU): rows of four cards, three shown, SELECT
the row (TIME; SPACE; KEYS: VELOCITY PLAYED / FIXED, CURVE -5..+5, FIXED AT 1..127, LEDS; CPU, any knob resets), and
EDIT ENV LFO's rows drawn the same way (view.c vw_rows_panels / vw_rows_over; DESIGN.md §2.2's end, §9.1). The
velocity settings are the instrument's own (app.c globals "GLG2"; play.c key_vel; base's touch_curve). Aftertouch:
the keys' pressure is read but nothing uses it (nothing to turn off). The values in the stroke font are capitals only
("1.3MS"). The user to look on the emulator.

**Latest (the user's, 2026-11-29):** every page's K1..K4 cards are one row of four, as the knobs (DESIGN.md §9.2, the
lattice page): view.c vw_card_at / vw_klabel / vw_word (squeezed, two lines), h1's g_text_sx (app/h1/UPSTREAM.md).
SEQ's roll 136 high (was 98). CRYSTAL's corner numbers (n/9, n/10, OFF) dropped: the places and the dim word show them.
The user to look on the emulator; long gem names (AMETHYST GEODE) are the tightest.

**NEXT SESSION (the user's, 2026-11-29): changing the effects with FX held.** Today the FX button opens the FX page,
where K3 and K4 each go through their own effect list (play.c fx_knob, one effect per click, wrapping round). The user
wants FX held + K3 / K4 to change AGE's and IMPURITY's effects from any page. Open questions for the user: what a tap
of FX still does (opens the FX page?) and whether the page stays; how this fits SEQ's FILL, which also needs FX held
(and FX's press opens the page: a known gap); what the screen shows while FX is held.
**Then: the user tries SEQ on the device** (http://localhost:8000/ or the installer): STEP, NOTE, SPICE on each role,
every SPICE type (the user kept all 21 to judge on the device: the list may shrink), and the clears. Then tunes or
drops. Still waiting from before: a listen to build/renders/gem_defaults/ (the nine gems' defaults; the previous Start
here, archived, has the list).

**Built this session (docs/DESIGN.md §4.2, the user confirmed the write-up):** SEQ opens STEP (SELECT: NOTE, SPICE; SEQ
again: HOME), app/ui/seqpg.c, a roll of the cursor's 16 steps in the open band (view.c vw_pg_roll). STEP K1 STEP K2 NOTE
(a chord: one on in its set) K3 LENGTH K4 MOVE; DRUMS K2 LANE (16: the 8 sounds and their retuned) K3 HIT K4 ACCENT.
NOTE K1 NOTE K2 K3 FLAG 1 / 2 (ACC SLD RATCH 2..8 ECHO CHANCE) K4 VELOCITY. SPICE K1 NOTE K2 TYPE (all 21) K3 value K4
which of two. SEQ held: B3 CLR STEP, D4 CLR LANE, D5 CLR TRACK, F5 CLR ALL (asked); REC held lost CLEAR / CLEAR ALL.
seq.c: an event's spice in sq_pat_t.sp[32] (kind's bits 1..6 point at it), edit calls (seq_ev_put / add / del,
seq_sp_set, seq_undo_mark); the player (sq_play): each track its own step map (JUMP, REV), passes, strikes queue
(RATCH, ECHO, PULSE, ARP), the bend (seq_bend, added in crystal_tick). song.c: sections "SEC6", the spiced events after
the events, a section refused past 3,584 B ("SAVE TOO FULL"). Tests: basic.txt's end (the pages, RATCH 3, TRIG 1:2,
BEND, a sweep of every TYPE playing on BASS, CHORDS, DRUMS).
**Not done:** SLD on a chord (notes only); the device's CPU with ARP SEQ on CHORDS (lists the pattern's chords in the
audio interrupt) not measured; JUMP / REV TIMES, WALK / CLIMB RATE have no knob; FILL needs FX held, but FX's press
also opens the FX page. From before: CALCITE's second DELAY tap; the dropped effects' code (WAVEFOLDER .. PITCH DRIFT)
still in layers.c / app.c / synth.c; the old render scripts assume K2..K4 and eight gems.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit` (git refuses a link there), and run tools/refresh.sh by hand after (the hook's fails without base).
**Tests:** ./build.sh (checks ok, image 471,204 B, SRAM free 27,972 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. The post-commit refresh is done when
`flock -n build/refresh.lock true` succeeds.
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md.
**Backlog, the user's (2026-11-29):** come back to the SEQ notes (the user's notes on STEP / NOTE / SPICE after trying
them on the device: still to be given and worked through).

## (archived) Start here (2026-11-29, latest: THE KNOB REDESIGN BUILT: GEM, PATTERN, AGE, IMPURITY; NINE GEMS; RENDERS SENT)

**NEXT: the user listens to build/renders/gem_defaults/** (each gem on its two defaults: `<n>-<gem>-age-<fx>.wav`,
`<n>-<gem>-impurity-<fx>.wav`; all three recorded tracks under the gem, the knob OFF a bar, 100 a bar, then 100 down
to 0 over four bars; tools/renders/gem_defaults.py) and the device, then tunes by ear: the nine ideas, the defaults,
the three new gems' properties and colours (first guesses), OCTAVE on CHORDS (the flip-flop on a chord: may be
rough), CALCITE's VINYL side at full (the crackle nearly all on one side), HEAT's reactions past half.

**Built this session (docs/DESIGN.md §1.5, the user confirmed the write-up):** K1 GEM (nine: DIAMOND, BISMUTH,
OBSIDIAN, STIBNITE, TOURMALINE, BLACK OPAL, PYRITE, AMETHYST GEODE, CALCITE; a gem picked loads its two effects, the
amounts kept), K2 PATTERN (ctl[0], as K1 was), K3 AGE (ctl[1]), K4 IMPURITY (ctl[2]); HEAT gone (its reactions folded
into each knob's top half, cr_character). crystal.c: CR_FX two lists (AGE 0..13, IMPURITY 14..28; 8 dropped, OCTAVE =
L_SUBOCT on every role), per-gem timings (cr_crystal_t t, t2), cr_heavy_owner / cr_grey and the greying gone.
layers.c: two knobs (SYN_NKNOB), ly_shape for nine gems, IMPURITY's side (DIAMOND, CALCITE: the grit's dirt more on one
side at the end) and band (AMETHYST: the dirt through a resonant band-pass at the chord's root); AGE's pulse on AGE's
effects only. app.c: settings CRYJ (ctl[3], fx[2]), NOTE REPEATS on the gem's timing (echo_ticks now uint16).
UI: the CRYSTAL cards (K1 the gem n/9 with nine dots), the FX page (K1 GEM, K2 free, K3 / K4 each round its own
list), HOME reset K1 = the gem's own two effects. view.c: HEAT's bloom, fuzz and palette shift gone. Icons:
gen_crystals.py's ICON_ORDER, the new three cut (assets/crystals/out). Presets' gems: SELENITE -> CALCITE, MALACHITE ->
AMETHYST GEODE, bells DIAMOND. Tests rewritten for the knobs (basic, view, demo's step2).
**Not done:** CALCITE's second DELAY tap (t2 is in the table, DELAY uses the 1/8 only); the dropped effects' code
(WAVEFOLDER, ECHO WARP, FREEZE, FORMANT, ENGINE CHAOS, GLITCH, NOTE LENGTH, PITCH DRIFT) is still in layers.c / app.c /
synth.c, unreachable from the knobs (a clean-up, and flash / CPU back); the old render scripts (gem_knobs.py, gems.py,
gem_fx*.py, all_gems.py) still assume K2..K4 and eight gems; the device's CPU with the band and side not measured.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit` (git refuses a link there), and run tools/refresh.sh by hand after (the hook's fails without base).
**Tests:** ./build.sh (checks ok, image 454,732 B, SRAM free 30,884 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. The post-commit refresh is done when
`flock -n build/refresh.lock true` succeeds.
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-29, latest: THE KNOB REDESIGN DECIDED, NOT BUILT; THE LATTICE'S IMPURITY A COLOUR SPLIT)

**NEXT, a new session: write the knob redesign into docs/DESIGN.md** (a new §1 section replacing §1.3 / §1.3b /
§1.3c's knob parts, §9.2's card and lattice lines: K1 GEM, K2 the patterns, K3 AGE, K4 IMPURITY, HEAT gone), **from the
decisions below; the user reads it and confirms (the per-gem ideas and the default effects are still theirs to
confirm), then build it.** Building, roughly: CR_FX split into two lists (8 dropped, OCTAVE added); CR_CRYSTALS nine
(DIAMOND, AMETHYST GEODE, CALCITE added, MALACHITE, SELENITE out; colours, palettes and properties for the new three;
icons from assets/crystals/src via tools/gen_crystals.py); per-gem timings in place of SYS_T / SYS_R / ZONE_GRID's;
the per-gem movement rules (§1.3b's table rewritten for nine gems and two knobs); the FX page (K1 GEM, K2 free, K3
AGE's effect, K4 IMPURITY's); the controls moved (ctl[0] the pattern to K2); the lattice's K-mapping in ui/view.c (the
split on K4, AGE's complexity on K3, the system from K2); the heavy greying gone; renders of each gem on its two
defaults to the user.

**The decisions (the user, 2026-11-29):**
K1 GEM, K2 the ten patterns (today's K1, unchanged; OFF shows the gem's own lattice, labelled just OFF), K3 AGE, K4
IMPURITY (0 pure). HEAT goes. Each knob one effect from its own list, the gem loading one of each. **Dropped** (the
user, from build/renders/fx_full: each effect at 127, plain): WAVEFOLDER, ECHO WARP, FREEZE, FORMANT, ENGINE CHAOS,
GLITCH, NOTE LENGTH, PITCH DRIFT. **New: OCTAVE, always an octave down** (on AGE; the gem shapes how the sub comes in).
**AGE:** DELAY, SHIMMER, PLAY OF COLOUR, GRANULAR, RESONATOR, CHORUS, PHASER, AUTO-PAN, HARMONY, VOICING, OCTAVE, NOTE
REPEATS, NOTE SCATTER, STRUM (every heavy effect: one heavy a track by construction, the greying goes). **IMPURITY:**
TAPE SATURATION, CASSETTE, VINYL, TAPE STOP, BITCRUSH, DOWNSAMPLE, AM RADIO, OLD PHONE, LOW-PASS, OVERDRIVE, AMP,
SPUTTER FUZZ, RING MOD, PITCH WOBBLE, LOOSE TIMING. **Gems (9):** DIAMOND, BISMUTH, OBSIDIAN, STIBNITE, TOURMALINE,
BLACK OPAL, PYRITE, AMETHYST GEODE, CALCITE (MALACHITE, SELENITE out; the new three's sheets, the user's, in assets/crystals/src, not cut yet).
No signature sound (tried as mock-ups, dropped). **The gem's movement (§1.3b) stays as it is** (the user heard full /
half / none, build/renders/move). **Per-gem timings** replace the system's (AGE's echo time etc.): DIAMOND 1/16 exact,
BISMUTH dotted 1/8, OBSIDIAN free, STIBNITE 1/32, TOURMALINE 1/4, BLACK OPAL 1/8T, PYRITE 1/8, AMETHYST 1/2, CALCITE 1/8 +
a second a 1/16 later; the gem's system only the picture now. Each gem one idea on both knobs (AGE how it moves,
IMPURITY where the dirt lands): DIAMOND glint at the note's start on the 1/16s / highs strong and spread; BISMUTH four
stairs a note (dotted 1/8) / higher notes more, the dirt stepped; OBSIDIAN free drift / clean to 60 % then shatters;
STIBNITE the note's start only (80 ms) / 1/64 jab trains; TOURMALINE builds while held / the velocity; BLACK OPAL 1/8T
pulses / six patches a bar; PYRITE hard on/off on the 1/8s / odd and even notes strong and faint; AMETHYST swells after
release / a ringing band round the root; CALCITE every movement twice (a 1/16 later, half) / L and R differently.
Defaults (AGE / IMPURITY): DIAMOND DELAY / OVERDRIVE, BISMUTH GRANULAR / DOWNSAMPLE, OBSIDIAN PHASER / BITCRUSH,
STIBNITE RESONATOR / RING MOD, TOURMALINE VOICING / AMP, BLACK OPAL SHIMMER / CASSETTE, PYRITE HARMONY / TAPE SAT.,
AMETHYST OCTAVE / OLD PHONE, CALCITE CHORUS / VINYL [the user to confirm the lot before building].

**Done this session (the lattice, ui/view.c; on the device, the user: "looks good"):** IMPURITY's look is a colour
split (vw_split: the whole lattice's rows, every line, point and AGE shape, fringed by two copies, the gem's highlight
left and bright right, 0.6 .. 4.6 px apart; the waves and specks gone; C, blur then static, held in reserve). The
sparks always on: ten drifting at random behind the lattice, 3..5 s lives (not HEAT's). HEAT keeps its bloom and fuzz
until it goes. **Renders and mock-ups** (the main checkout's build/renders: fx_full (each effect at 127, plain),
gem_sig, gem_sig2 (the dropped signatures), move (the movement full / half / none); build/shots/impurity_mock.png, the user picked D).
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit` (git refuses a link there), and run tools/refresh.sh by hand after (the hook's fails without base).
**Tests:** ./build.sh (checks ok, image 455,232 B, SRAM free 29,876 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. The post-commit refresh is done when
`flock -n build/refresh.lock true` succeeds.
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages; the
heavy ring / echo pools, the mute, S2's design limit. Details: HANDOFF-ARCHIVE.md (the 2026-11-29 GLO B / knob lag /
cuts section: CPU worst case B with patterns 52 %, peak 64 %).

## (archived) Start here (2026-11-29, latest: GLO B 44 %; KNOB LAG ON B FIXED; PHASER, AM RADIO, OLD PHONE UNCUT)

**The cuts weighed again (2026-11-29, the user's A/Bs, build/renders/cuts3/*-before-after.wav: each effect at 127 at
638b359, then at HEAD): the user took back PHASER (six all-passes, the full rate), AM RADIO and OLD PHONE (the band,
clip and hum every sample); the rest kept as cut** (RESONATOR, SHIMMER, PLAY OF COLOUR, GRANULAR, FORMANT, CHORUS,
FREEZE; the octaves' half rate is on no knob, not heard). Restored: third-octave bands within ~0.1..0.3 dB of
638b359 (build/renders/cuts3/restored/*-before-after.wav: pre-cut then restored). Image 455,304 B, RAM code 84,112 B,
SRAM free 29,428 B. **GLO B on 1de07e0 (the user): CPU ~45 %, PEAK 59, DROPOUTS 0, VOICES CUT 0** (from 44-45 / 54-56 /
0 / 0: the three cost ~1 point, ~3-5 at the peak). **(b) the other scenes (the user, 1de07e0): D ~45 % CPU, fine; B with
K1's pattern on every track (ly_patp from flash) CPU ~52 %, PEAK 64, DROPOUTS 0, VOICES CUT 0** (host WALL, 13c935a: TB
456, TD 416, S2 433, S7 280, TC 271, TA 256; none of A..D has a K1 pattern). No scene near 100: the headroom ~36 points
at the peak, the worst case read. (c) the lattice: fine for now (the user).
**Read this session (the user, 8886ba8, two ~30 s runs): GLO B CPU 44 / 45 %, PEAK 54 / 56, DROPOUTS 0 / 0, VOICES
CUT 0 / 0** (from 96 / 97, 113 / 114, 475 / 447, 368 at ecf8f8d; 161 / 183 / 4195 / 325 at 5c553ea). The flash's
cache misses were most of B's cost; B now peaks at ~55 % of the core. CPU-LEDGER.md has it (the section "The second
group and the rest of B's hot graph" and the Changes table). Nothing else changed: RAM code 84,016 B, SRAM free
29,476 B, image 455,092 B.
**Knob turns laggy on the device while B plays (the user, after the reading):** the lattice's packed cache (8766265)
had made a knob's sweep ~1.8x the drawing (host, view.txt: vw_work 159 ms against 87 before the packing; the
lattice itself the same, 29 ms, drawn in six-band groups). Now (ui/view.c): vw_put packs a six-band group at once,
each row once (was: every band's rows counted then packed, the cache after it moved a band at a time): the bands
after it parked at the cache's top, packed in place, moved back; vw_pack copies its inks by hand and skips 0s a word
at a time; vw_unpack's short runs by hand (memset / memcpy are far calls on the device). Host: ~159 -> ~128 ms. All
54 shots the same bits. **9f25ba5 crashed on boot after the splash (PC 0201DE0C, vw_work): the word scan loaded off a word (a run of 0s
ending before one) and the FM-1 faults on that (the host does not); fixed, on a word only.** **The user's readout (normal-4bee32c-stats, K2 on B): stopped 17 fps, 68 %, a sweep 49 ms, CPU 10 %; playing 9
fps, 64 %, a sweep 110 ms, CPU 44 %** (the audio's share ~87 ms of it, the rest the cache). A turn was 5-7 sweeps
(K2..K4's glide half way a sweep): ~0.6-0.8 s behind. **The user's pick: 3/4 of the way a sweep (~3 sweeps a turn;
not past it); the drawing in RAM (~13 KB of the ~21 KB free) held back, and the sound's gains are not to be given
up for the lattice.** **Still laggy at 3/4 (the user). The split (normal-ce2fcda-stats, B playing, K2 turning): a sweep 122 ms = L34 P6
K11 R55** (R: the runs' copy and push, the ripples' ink, the colour, the text, the blit; nothing one big); the core
full (drawing 56 % + audio 44 %). **The user's picks (2026-11-29): (1) a K1..K3 sweep only the lattice and the
cards of a knob that moved (vw_sig_of: the signature with the old controls; a glide's sweeps the lattice only), and
no lattice behind the head (VW_LAT0 VW_HEAD; the head's fade loops gone): a K2 sweep 28 bands -> 19, a glide's 13.
**The user on a79e36c: "Good now"** (knob lag closed). Held in reserve: (3) the ripples held while a knob
turns (R ~-40 %); (2) the drawing's hot loops in RAM (~10-13 KB).** **To read: the user's feel of a knob turn on B** (if still laggy: VW_STATS 1 for fps and
the build's ms; the K2..K4 glide (half way a sweep) makes ~7 sweeps of a turn).
**NEXT (the user's call; the headroom is ~45 points at the peak):** (a) DONE 2026-11-29 (above): the cuts weighed again: the effects' quality
cuts (CPU-LEDGER Changes, 2026-11-27: RESONATOR at half rate, PHASER 4 stages and half rate, the half-rate heads of
SHIMMER / PLAY OF COLOUR / GRANULAR / FORMANT / CHORUS / FREEZE / the octaves, RADIO / PHONE at a quarter) each
offered back as an A/B (the effect at 100 before, then after; gem_fx.py, BLACK OPAL's K2 bar at 127); the user picks
which come back, and each one's device cost is read on GLO B. (b) the other scenes on the device (S1..S7, the
demo), to see none is still over 100 (ly_patp for PATTERN scenes is still XIP: 19 KB, SRAM free 29 KB with 8 KB
spare). (c) the lattice on the device (VW_STATS 1). Melodee's IR pass is not needed for the audio graph.
**How to A/B a sound change (the user, 2026-11-27):** short and sharp: the effect at 100 before, then at 100 after, one
file each (gem_fx.py on HEAD (git stash, ./build.sh --host) and on the change, the SAME effect list; cut BLACK OPAL's
K2 bar at 127, [BAR - 0.4 s, 2 BAR], one gain for both halves).
**Same bits today:** render both sides from this tree (git stash; ./build.sh --host; renders.py render A --set full;
git stash pop; again into B; sha256 both). **Render into build/ (the big disk), not the scratchpad: /tmp is a 7.6 GB
tmpfs and the full set is 3 GB.** **Same pictures:** run basic / view / screens / demo into two folders and sha256
the PNGs. **RAM code:** YH_RAM / YH_FAR by hand (yh_compat.h); drivers need noinline too; tools/bench/ram_calls.py
<object> lists calls out of RAM (empty when the build links); fm1.toml ram_code_allow.
**Open, the user's:** the heavy ring a pool of 2, the echo a pool of 3 (16 KB each); the mute ((a) effects asleep,
(b) notes stopped too, (c) as now); S2's design limit; pool_spare.
**Tests:** ./build.sh (checks ok, image 455,092 B, SRAM free 29,476 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/fm6_asm_check.py after any change
to the .S (0 mismatches). The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds. base's
lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the
gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-28, latest: B'S WHOLE HOT GRAPH IN RAM)

**Done this session:** the rest of B's per-block code runs from RAM, by hand with YH_RAM / YH_FAR (CPU-LEDGER.md
"The second group and the rest of B's hot graph"): synth_render, part_block, parts_into, split_voices, parts_job,
syn_greedy (synth.c); lay_block and every noinline layer helper but ly_patp, ly_note, ly_view_swap (layers.c); the
part's filter / post / phaser, mod_begin / end / voice / ms_tick, drum_side_begin, fm6_done, yh_l (as yh_l_ram, far).
**The drivers need noinline as well as YH_RAM** (flatten alone copied parts_into's whole tree into parts_job: 90 KB).
Far to XIP: plat_core, plat_ticks24, the cpu2 calls, memset / memcpy (yh_compat.h macros, device only), a note's way
in (trk_note_on1 / off1: they pull in the allocator), syn_shed (now noinline), track_comb, ly_patp (19 KB, not in B).
**RAM code 84,016 B (~54 KB new); SRAM free 83,716 -> 29,476 B (8,192 spare); image 455,092 B; every check passes;
the full render set (364 WAVs) and all 54 host shots byte for byte.** A list of calls out of RAM from an object's
relocations (type 2 = a call) is quicker than the link's one error at a time: tools/bench/ram_calls.py
app/build/o2/synth_synth.o (empty when the build links).
**NEXT (the user): GLO B on the device**, this build (two ~30 s runs: CPU, PEAK, DROPOUTS, VOICES CUT; was 96 / 97,
113 / 114, 475 / 447, 368 at ecf8f8d). Then by what it reads: if B is under 100 % peak, the cuts (CPU-LEDGER) can be
weighed again; if not, what is left in XIP per block (perf counters or gcov again: the sequencer and app.c's own
per-block code, synth_chord_plate from play.c) and ly_patp for scenes with PATTERN (19 KB: too big for what is free
unless the ring / echo pools free 32 KB). Melodee's IR pass is no longer needed for the audio graph.
**How to A/B a sound change (the user, 2026-11-27):** short and sharp: the effect at 100 before, then at 100 after, one
file each (gem_fx.py on HEAD (git stash, ./build.sh --host) and on the change, the SAME effect list; cut BLACK OPAL's
K2 bar at 127, [BAR - 0.4 s, 2 BAR], one gain for both halves).
**Same bits today:** render both sides from this tree (git stash; ./build.sh --host; renders.py render A --set full;
git stash pop; again into B; sha256 both). **Render into build/ (the big disk), not the scratchpad: /tmp is a 7.6 GB
tmpfs and the full set is 3 GB.** **Same pictures:** run basic / view / screens / demo into two folders and sha256
the PNGs (the blit count varies run to run: not a check).
**Open, the user's:** the heavy ring a pool of 2, the echo a pool of 3 (16 KB each); the mute ((a) effects asleep,
(b) notes stopped too, (c) as now); S2's design limit; dropping heavy effects if the cuts are not enough; pool_spare.
**Tests:** ./build.sh (checks ok, image 455,092 B, SRAM free 29,476 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/fm6_asm_check.py after any change
to the .S (0 mismatches). The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds. base's
lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1; the view's smoothness since the cache packing);
the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects. Details:
HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-28, latest: SRAM FREED: THE VIEW'S CACHE PACKED)

**Done this session:** the lattice view's cache (ui/view.c) packed: the canvas cv_px 69,120 -> 11,522 B (app.h
APP_CANVAS_PX: a run's 24 rows), the cache 24,000 B packed (vw_pk: a row as runs of ink 0 and of literal inks, its
trailing 0s left out; 12.5 KB typically, 17.8 KB the most over 441 pictures the tests draw), drawn six bands at a
time in the canvas then packed (vw_put moves the bands after it), a run unpacks its rows, the ripple's push reads a
ring of 16 unpacked rows (vw_row); a band that does not fit is drawn in each run (vw_live: never in the tests). The
splash draws its lattice raw in vw_pk's bytes, 96 rows at a time. **SRAM free 21,688 -> 50,948 B; every check
passes; the pictures the same: all 70 host shots (view, screens, basic, the splash film's 16) and all 589 cache
dumps byte for byte; the same runs and builds (basic 32,461 / 7,410).** On the device, to look at: the view's
smoothness (a build now waits for the last blit, lcd_sync; a run unpacks), VW_STATS 1 if in doubt.
**Then (the user's pick): the pattern buffer a pool of 2** (layers.c LY_NPAT, ly_pat_plan at render_chunk's start,
before either core: a part that may record or read one this chunk, by its amount, target, floor or a knob's route
on PATTERN in a buffer mode, GLITCH or TAPE STOP, keeps or takes one; a third waits with those three off; an asleep
holder gives its up to one waiting). **SRAM free 50,948 -> 83,716 B; the full render set (364 WAVs) byte for byte;
checked on the host with four parts (the bench's copy, a print of the slots): two hold, a third waits and takes the
one let go, an asleep part's taken by one asking.** Measured before (demo + S1..S7, parts at once): the pattern
buffer 0, the heavy ring 2, the echo 3 (27 % of the demo), never 4. Still open (the user's): the heavy ring a pool
of 2 (16 KB), the echo a pool of 3 (16 KB); not needed now.
**NEXT TOPIC:** the second group in RAM (synth_render, part_block, parts_into, lay_chs, fm6_done: ~13.2 KB), then
lay_block (19 KB, ~12 KB run), then the rest of B's hot graph (48.5 KB in all now fits: 75.5 KB free less the spare): by hand with YH_RAM / YH_FAR as last session, the same bits (full render set before
and after), GLO B on the device (the user). Then Melodee's pass (tools/audio_ram.py, GPL-3.0, Kerem Kilic: sections
set over the IR after inlining; base's ir_pass runs before the optimiser, so base or the app's build needs a step
after it) if the rest of the graph is wanted.
**How to A/B a sound change (the user, 2026-11-27):** short and sharp: the effect at 100 before, then at 100 after, one
file each (gem_fx.py on HEAD (git stash, ./build.sh --host) and on the change, the SAME effect list; cut BLACK OPAL's
K2 bar at 127, [BAR - 0.4 s, 2 BAR], one gain for both halves).
**Same bits today:** renders.py check --ref HEAD differs against itself (base's uncommitted lcd / input edits are not
in the ref worktree): render both sides from this tree instead (git stash; ./build.sh --host; renders.py render A
--set full; git stash pop; again into B; sha256 both). **Same pictures:** the host's shots are deterministic: run the
tests into two folders and sha256 the PNGs (a CHRYS_SPLASH=1 script of `wait 320` / `shot` for the splash).
**Open, the user's:** the ring / echo pools above; the mute (a muted part still plays and its effects run: (a) effects
asleep, (b) notes stopped too, (c) as now); S2's design limit; dropping heavy effects if the cuts are not enough;
pool_spare.
**Tests:** ./build.sh (checks ok, image 472,008 B, SRAM free 83,716 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/fm6_asm_check.py after any change
to the .S (0 mismatches). The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds. base's
lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-28, latest: B'S ENGINES IN RAM, BY HAND)

**Done this session:** FM6's render, the kit (drum_render, dx_run, the LCD-4 voice), the plate and FM6's .S loops
run from RAM, marked by hand in the sources: yh_compat.h `YH_RAM` (section .app_ram + `flatten`: clang 4 inlines
only within a section, flatten inlines every call it can, so no RAM copies of helpers) and `YH_FAR` (a call that
crosses XIP / RAM, through a pointer). Shared noinline helpers (yh_mulsh, tsvf_coef_k, fm6_env_advance) live in
RAM as `NAME_ram`, called far through a macro of the old name; plat_core / memset / memcpy / res_blob called out
far; fm1.toml ram_code_allow names the seven RAM functions that do. app/yh/UPSTREAM.md lists the copied files'
edits. **23,972 B of .app_ram; SRAM free 21,688 B; every check passes; the same bits (full render set, 364 WAVs,
before and after from this tree).** tools/bench/ram_group.py is now only for test groups.
**GLO B read (the user, two 30 s runs): 96 / 97 %, PEAK 113 / 114, DROPOUTS 475 / 447, VOICES CUT 368** (from
161 / 183 / 4195 / 325; the generated test 93 / 110 / 227 / 423): the RAM code is the test's within bytes; the ~3-4
points are the XIP side (layout, the far calls into RAM). Asked (the user): Melodee's way for more in RAM: the
limit is SRAM (21.7 KB free), not the mechanism; SRAM's big ones cv_px 69 KB (splash canvas), ly_pat 64 KB (the
pattern effect: ly_patp never ran in B), ly_echo 64 KB, ly_ring 32 KB, the plate's buf 32 KB.
**The RAM region (answered):** not 32 KiB: ram_layout = "packed" puts .ram_text in one SRAM budget, no cap of its
own; the limit is SRAM free less pool_spare (8,192 B): ~13.5 KB more code now, ~19.5 KB with pool_spare = 2048
(the user's call: it is the margin for what comes next). Melodee puts its whole audio graph (373 functions) in its
POOL's `.audio_text` (~340 KB budget) by an LLVM-IR pass after inlining, with volatile pointers at the crossings
(CPU-LEDGER "The RAM region is not 32 KiB").
**What else of B (CPU-LEDGER, host gcov on S2D):** 48.5 KB still in XIP run at least once in 10 blocks, ~33 KB of
it executed: lay_block 19 KB (~12 KB run, 8 calls a block), synth_render 6.6, part_block 5.0, ly_echo_p 4.6 (30 %
run), ly_freeze 1.3, ly_shim 1.0, ly_chorus 1.0, lay_chs 0.85, the small ly_c_* ~1.5, fm6_done, parts_into.
**NEXT TOPIC (the user, 2026-11-28): free SRAM first, so B's whole hot graph can move to RAM (Melodee's way: ~48.5
KB of it runs at least once in 10 blocks; 21.7 KB free, 8 KB of it the spare).** The SRAM's big objects (nm, the
device build): cv_px 69,120 B (the lattice view's canvas, ui/view.c: 240 x 144 RGB565, drawn through vw_lut from an
ink index: as 8-bit indices 34.5 KB, or drawn in bands); ly_pat 65,536 (layers.c: the pattern buffer, 4 tracks x
8192 x 16 bits; ly_patp never ran in B); ly_echo 65,536 (ECHO's ping-pong lines, 4 x 2 x 4096); ly_ring 32,768
(the heavy ring, 4 x 4096); the plate's buf 32,768; ly 17,280; gt_line 8,704; uo_ring 8,192; fm6_note 6,528. Method:
for each, who uses it and when (can two never run at once on a track: share one buffer; can it be smaller, lower
rate, 8-bit); the UI ones (cv_px) without a sound change; anything that changes what the instrument can do at once
(two effects on one track that today can share a part) is the user's: propose, then wait. Then the second group in
RAM (synth_render, part_block, parts_into, lay_chs, fm6_done: ~13.2 KB, fits now; then lay_block, ~12 KB of its 19
run), and Melodee's pass (tools/audio_ram.py, GPL-3.0, Kerem Kilic: sections set over the IR after inlining; base's
ir_pass runs before the optimiser, so base or the app's build needs a step after it).
**How to A/B a sound change (the user, 2026-11-27):** short and sharp: the effect at 100 before, then at 100 after, one
file each (gem_fx.py on HEAD (git stash, ./build.sh --host) and on the change, the SAME effect list; cut BLACK OPAL's
K2 bar at 127, [BAR - 0.4 s, 2 BAR], one gain for both halves).
**Same bits today:** renders.py check --ref HEAD differs against itself (base's uncommitted lcd / input edits are not
in the ref worktree): render both sides from this tree instead (git stash; ./build.sh --host; renders.py render A
--set full; git stash pop; again into B; sha256 both).
**Open, the user's:** the mute (a muted part still plays and its effects run: (a) effects asleep, (b) notes stopped
too, (c) as now); S2's design limit; dropping heavy effects if the cuts are not enough; pool_spare.
**Tests:** ./build.sh (checks ok, image 470,040 B, SRAM free 21,688 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/fm6_asm_check.py after any change
to the .S (0 mismatches). The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds. base's
lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: EVERY EFFECT'S OWN WORK DEEPER)

**Done this session (the user listened: keep all; RESONATOR at half, not a quarter):** layers.c, each effect's own
work cut (S5 own, host ticks a sample): RESONATOR 51 -> 34 (a comb with no chord note not run; LY_RQ 2), PHASER 35 ->
18 (half the rate), SHIMMER 36.5 -> 22 / PLAY OF COLOUR 37 -> 23 (heads at half), GRANULAR 25 -> 17 (half, no divide),
FORMANT 26 -> 15, CHORUS 19 -> 14, CRACKLE 31 -> 9 (one draw a sample), FREEZE 18 -> 8, the octaver 17 -> 9, AM RADIO /
OLD PHONE 26 -> 22 (a quarter when the band is under ~4 kHz), DELAY 24 -> 21. WALL S2D ~499 -> 469, TB ~500 -> 455.
Heard by the user: PLAY OF COLOUR's x 3 / x 4 jumps fold to other pitches at half the rate, GRANULAR a little duller /
quieter: both kept for the saving (full-rate versions in the history if they bother later). CPU-LEDGER's row.
**The device got WORSE (the user, GLO B on 5c553ea): CPU 162 % / PEAK 183 / DROPOUTS 4195 / VOICES CUT 325**, against
153 / 174 / 3892 / 301 read after the level match (638b359; d93e25b, the dearest knob effects, was never read alone).
The host says -9 % (TB 500 -> 455). So the device pays for something the host hides.
**The topic was: why the device is slower after d93e25b + 5c553ea** (answered 2026-11-28, below: the cache's size). Suspects: (1) the flash
cache (32 KB; lay_block's passes run from the flash: the ALL regression 2026-11-26 was this, ALL 33.5 -> 64.8 with no
effect dearer alone): the new kernels add code (the band's two copies R 2 / 4, the shim kernel, the echo's segment
loops, FREEZE's held branch, FORMANT's function); (2) the device's own costs the host doesn't show: the extra state
loads / stores, the int -> float converts, ly_win / ly_rd at half the rate still per pair; (3) GLO's run-to-run spread
(read B twice). Method: tools/bench/devbench.sh on 638b359, d93e25b and 5c553ea (each effect alone, ALL, COLD: the
user flashes and photographs each); `size` / nm of layers.o's functions across the three; then keep the cuts the
device rewards and take back the ones it doesn't (the sound decisions stand: the user kept them all). After that:
the effects' fixed charge (S5's "rest", ~18-25 host ticks a sample for each part with any layer on: fx.setup ~8,
fx.head ~5, the out ~2-4, the level match ~3-7), then TAPE STOP 20 / GLITCH 17, DELAY 21, SPUTTER 15.
**Test firmwares in the installer (2026-11-27):** `tools/bench/devbench_pkgs.sh SHA...` (or `--normal SHA`, `--clear`)
builds release packages into build/devbench-fw/; tools/site_extras.py (run by refresh.sh / install.sh) adds them to a
"Firmware to install" list on localhost:8001/install/, the release first. No more copying over the release's file.
Ready now: DEVBENCH at 638b359, d93e25b, 5c553ea; the normal 638b359 and d93e25b (the release is 5c553ea's code).
**Read (the user's photos, CPU-LEDGER):** the devbench says the cuts pay on the device: ALL 40.1 -> 36.1 -> 33.1, COLD
45.1 -> 41.6 -> 39.3, RES 8.5 -> 3.7, no effect dearer, the engines flat: not the effects' code against the cache.
**GLO B twice on each (2026-11-28):** 638b359 153 / 152, d93e25b 156 / 156, 5c553ea 161 / 161: real, not spread. The
engines, kit, plate and tables sit after layers.c in the flash and moved +306 / +2002 B: other cache sets.
**Read (2026-11-28):** not the layout (5c553ea at 638b359's places 163; 638b359 at 5c553ea's 151). **The cache's
size:** 638b359 + 2 KB of code run every block reads 182 %, + 4 KB 206 % (from 152.5): ~13-15 points a KB of B's
hot code (both cores share one 32 KB instruction cache). The cuts saved work but added ~2 KB of B's hot code.
**NEXT TOPIC: B's hot code out of the cache's way.** (1) Into RAM: the RAM code region (32 KiB) holds only the
flash's routines (5.8 KB): ~26 KB free; `.c1_text` (base/docs/SECOND-CORE.md), calls across through PLAT_FAR
(plat.h). Candidates by B: FM6's render and ops, the kit (drum_render), B's effect kernels (DELAY, FREEZE,
SHIMMER, CHORUS, the band, FORMANT, CRACKLE, WOBBLE, the level match), the plate. A first test: one group in RAM,
GLO B. **Built (2026-11-28): "RAM test: release code (dc216a1), FM6 + kit + plate run from RAM"** in the installer's
list (tools/bench/ram_group.py engines + ram_group.json: 23.8 KB moved, the same inlining, checks pass): GLO B
twice against the release's 161. **Read (2026-11-28): 93 / 93 %, PEAK 110 / 111, DROPOUTS 227 (from 4195), VOICES
CUT 423 (from 325, not understood)**: -68 points; the cache is the lever. The same sound: the generated code on the host,
renders.py check --set full against dc216a1, 364 WAVs the same bits. **NEXT (the user, 2026-11-28): do it for real in the sources
(by hand, not ram_group.py's generated copies), and see what else of B can move to RAM** (the user's pointer:
https://github.com/keremimo/melodee, a firmware that runs some code from RAM: read how it places it and whether its
region is bigger): RAM code 29.6 of 32 KiB (can the region grow? SRAM free 21.8 KB). (2) Smaller code: the cuts' copies, lay_block / ly_patp (19 KB each). (3) Every
change's code bytes in the ledger beside its ticks. Test builds: tools/bench/devbench_pkgs.sh (--pad, --hot, --ram).
**How to A/B a sound change (the user, 2026-11-27):** short and sharp: the effect at 100 before, then at 100 after, one
file each (gem_fx.py on HEAD (git stash, ./build.sh --host) and on the change, the SAME effect list: the state carries
from effect to effect; cut BLACK OPAL's K2 bar at 127, [BAR - 0.4 s, 2 BAR], one gain for both halves: the renders
peak ~-28 dB). Byte compares can't isolate one effect: FM KALIMBA's own preset effects are cut ones too.
**Open, the user's:** the mute (a muted part still plays and its effects run: (a) effects asleep, (b) notes stopped
too, (c) as now); S2's design limit; dropping heavy effects if the cuts are not enough.
**Tests:** ./build.sh (checks ok, image 477,204 B, SRAM free 45,656 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check [--set full]
(same bits) or render OUTDIR; tools/bench/fm6_asm_check.py after any change to the .S. The post-commit refresh is done
when `flock -n build/refresh.lock true` succeeds. base's lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: THE DEAREST KNOB EFFECTS' OWN WORK)

**Done this session (the user listened: keep all, PHASER 4):** layers.c: RESONATOR's combs at half the rate (pairs
in averaged, out linear between, the damping re-matched); AM RADIO / OLD PHONE's band and clip at half the rate, the
hum a pair at a time; PHASER's coefficient every 8 samples (ramped) and **4 all-passes, was 6** (LY_PHN); SPUTTER a
cubic clip (no divide), its threshold every 4 samples; BITCRUSH a multiply for a divide. S5 own (host ticks a
sample): RESONATOR 91 -> 50, PHASER 58 -> 34, RADIO / PHONE ~37 -> ~26, SPUTTER 16.6 -> 15. WALL S2D / TB ~500
(unchanged within noise: B's effects are other ones too). Renders: before / after (gem_fx.py, LEAD on K2), CPU-LEDGER.
**The device's B on GLO** (the user, after the level match): CPU 153 % / PEAK 174 / DROPOUTS 3892 / VOICES CUT 301
(was 159 / 180); after this change: not read yet.
**NEXT TOPIC: the same cuts deeper and across every effect** (the user asked, 2026-11-27; sound-changing allowed,
renders before / after before anything is kept). Leads: S5 (tools/bench/bench.py S5 --level 2: each effect alone,
"own" its code, "rest" the fixed charge ~20-25 each) after this session: SHIMMER 35, COLOUR 37, GRAINS 28, GLITCH 28,
FORMANT 24, DELAY 23, WARP 23, TAPESTOP 20, CRACKLE 18, CHORUS 18, FREEZE 18, SUBOCT 17; the methods that worked:
half the rate where the band allows (out linear between pairs), a coefficient every 8 samples, no divide a sample
(the device's divide is dear; the host hides it), random draws less often. Deeper on these six: RESONATOR at a
quarter rate or skipping a comb that is silent, the band at a quarter rate (PHONE's band is under 3.4 kHz).
Then the fixed charge ("rest"). Check the device (GLO B) along the way: the knob table is only an estimate (its rows
move ±2.5 run to run).
**How to A/B a sound change:** tools/renders/gem_fx.py OUTDIR EFFECT ... on HEAD (git stash, ./build.sh --host) and on
the change, the SAME effect list; compare levels per 100 ms window over the loud ones; send the user one file each:
the BLACK OPAL section (the first 16 s) before, 1 s, after.
**Open, the user's:** the mute (a muted part still plays and its effects run: (a) effects asleep, (b) notes stopped
too, (c) as now); S2's design limit; dropping heavy effects if the cuts are not enough.
**Tests:** ./build.sh (checks ok, image 475,508 B, SRAM free 45,928 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check [--set full]
(same bits) or render OUTDIR; tools/bench/fm6_asm_check.py after any change to the .S. The post-commit refresh is done
when `flock -n build/refresh.lock true` succeeds. base's lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: THE LEVEL MATCH AT THE BLOCK'S RATE)

**Done this session:** the level match (layers.c ly_c_agc, switched on by the ten grit effects) once a block, not a
sample: S2D's AGC + level in 69 -> 9 host ticks, WALL S2D ~544 -> ~500, TB 549 -> 501; each grit effect -2..-4 device
points in the knob table (BITCRUSH 7.3, AMP 5.9, TAPE SAT 6.1, OLD PHONE 8.4, AM RADIO 7.7, FORMANT 5.9; CPU-LEDGER
Changes). Not the same bits (levels within ~1 dB): **the user listened: sounds fine** (renders build/renders/agc:
before, 1 s, after; each half: OFF 0-2.1 s, 127 at 3.0-5.3, the sweep 5.3-16). FORMANT's loop now has its own lap
(it was counted in fx.chain.AGC). The device's B on GLO: not read yet (before: 159 % / PEAK 180).
**What B is:** 3 x FM6 (CHORDS BASS LEAD) + the STUDIO KIT, every K2..K4 at 100, 16ths on every track. The effects are
the lever (host: ~55 % of B's time).
**NEXT TOPIC: the dearest knob effects' own work, sound-changing allowed** (the user approved, 2026-11-27; renders as
files, OFF / 100 / sweep, before anything is kept; removing an effect or a choice is proposed first). Device % now:
RESONATOR ~13, OLD PHONE 8.4, PHASER 8.8, AM RADIO 7.7, SPUTTER 7.6, BITCRUSH 7.3, VINYL 6.8, TAPE SAT 6.1, FORMANT
5.9, AMP 5.9 (lower rates, fewer stages, cheaper filters; effects asleep below -84 dB). The user's fallback if not
enough: drop the heavy ones (the gaps: tuned resonance, the phaser sweep, phone / radio band-limiting, the vowel
filter; STIBNITE MALACHITE PYRITE TOURMALINE OBSIDIAN would need new default effects): the user's decision.
**How to A/B a sound change:** tools/renders/gem_fx.py OUTDIR EFFECT ... on HEAD (git stash, ./build.sh --host) and on
the change, with the SAME effect list (a subset changes the run's history: the files then differ for that reason);
compare levels per 100 ms window over the loud ones.
**Open, the user's:** the mute (a muted part still plays and its effects run: (a) effects asleep, (b) notes stopped
too, (c) as now); S2's design limit. **The cost tables' caveats:** a short sound measured after it died reads near 0;
the knob table's rows move a few points run to run (CHORUS 3.3 -> 0.2 this time, untouched).
**Tests:** ./build.sh (checks ok, image 475,204 B, SRAM free 45,976 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check [--set full]
(same bits) or render OUTDIR; tools/bench/fm6_asm_check.py after any change to the .S. The post-commit refresh is done
when `flock -n build/refresh.lock true` succeeds. base's lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: THE TEST PROJECT, THE DEVICE'S BASELINE, THE COST TABLES)

**Done this session:** area 2's character values (same bits); a **test project** (tools/bench/chrysalith-cpu-tests.bak,
PROJECT 4: A S1, B S2D, C S3, D S2; restoring it and reading GLO: CPU-LEDGER "How to measure"; bench.py TA..TD plays
them on the host); **the device's baseline on it: A 63 % / PEAK 77 / 0 dropouts; B 159 % / 180 / 3728 / 288**; the
**cost tables** (tools/bench/costs.py, ~20 s: every sound, K2..K4 effect and K1 pattern as device % of one core;
CPU-LEDGER "The cost tables"; the page https://claude.ai/artifact/ApnqMBBKrgcRGHnpaHF8mp, republished from
build/bench/costs.html after a run).
**What B is:** 3 x FM6 (CHORDS BASS LEAD) + the STUDIO KIT, every K2..K4 at 100, 16ths on every track. Host: the
effects ~55 % of its time, the engines ~33, fixed (plate, mix, sums) ~12: **the effects are the lever.**
**NEXT TOPIC (the user, 2026-11-27): make the effects cheaper, and sound-changing cuts are welcome now.** The user
approved looking at changes that alter or cut sound for the CPU (still: listening is the user's: renders sent as
files, OFF / 100 / sweep, before anything is kept; a change that removes an effect or a choice is proposed first).
(1) **The level match first** (layers.c ly_c_agc + the level in: "fx.chain.AGC" 64, "level_in" 5 in S2D, host):
switched on by BITCRUSH, OLD PHONE, AM RADIO, AMP, TAPE SATURATION, FORMANT, WAVEFOLDER, RING MOD, DOWNSAMPLE, SPUTTER
FUZZ; make it cheaper (a block-rate gain? a cheaper detector?), measure the knob table again (costs.py) and B
(bench.py TB, then the user's GLO reading). (2) Then the dearest knob effects' own work, sound-changing allowed:
RESONATOR ~13 %, BITCRUSH 11, PHASER 10.5, OLD PHONE / AM RADIO 10, AMP 10, TAPE SATURATION 9, FORMANT 8, SPUTTER 8
(lower rates, fewer stages, cheaper filters; effects asleep below -84 dB). (3) The user's fallback if not enough:
drop the heavy ones; the gaps were listed (tuned resonance, the phaser sweep, phone / radio band-limiting, the vowel
filter; STIBNITE MALACHITE PYRITE TOURMALINE OBSIDIAN would need new default effects): the user's decision.
**Open, the user's:** the mute (a muted part still plays and its effects run: (a) effects asleep, (b) notes stopped
too, (c) as now); S2's design limit. **The cost tables' caveats:** a short sound measured after it died reads near 0
(JUNO PIANO I, HYBRID RESO ZAP ...): re-measure struck repeatedly if sounds are to be culled; the knob table's lower
rows move a few points run to run (the top nine steady).
**Tests:** ./build.sh (checks ok, image 475,236 B, SRAM free 45,720 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check [--set full]
(same bits) or render OUTDIR (for a listen); tools/bench/fm6_asm_check.py after any change to the .S. The post-commit
refresh is done when `flock -n build/refresh.lock true` succeeds. base's lcd.c and input edits stay uncommitted in
the submodule.

## (archived) Start here (2026-11-27, latest: AREA 2 BEGUN: THE CHARACTER VALUES CHEAPER (SAME BITS); MUTED PARTS STILL RUN)

**Done this session (CPU-LEDGER.md, "Area 2: the effects' fixed charge"):** the setup's cost was mostly the
character values (lay_chs, lay_chr: every on layer, every block; the knobs' shaped amounts change every block, so no
cache). lay_chs now reads the knobs' character once a block and each knob set's weight once; DELAY's / CHORUS's /
BITCRUSH's rows come from lay_chs when on (lay_row). **Same bits (364 WAVs).** Host: S1 part 0's effects 109 -> 101.5,
S2D WALL 554 -> 544 (-2 %). Asleep on silence works (3 s, then ~1 tick); sooner gains nothing at the bar.
**Found:** a **muted part still plays and its effects run** (mute = part gain 0, app.c:1135): in S3 the two muted
parts cost ~150 of ~510. **The user's decision (proposed 2026-11-27):** (a) a muted part's effects asleep, woken clean
on unmute (an echo tail from the muted time not heard after); (b) also its notes not sent (a held note does not come
back on unmute: it starts at the next step), voices then idle; (c) as now.
**The test project (the user's ask, 2026-11-27: the same music every reading):** tools/bench/chrysalith-cpu-tests.bak,
PROJECT 4's sections A S1, B S2D, C S3, D S2 (CPU-LEDGER "How to measure": restoring it, loading a section). A
backup now holds the four projects too (version 2). Made by tools/bench/testsong.py; again when SEC_MAGIC changes.
**Read on the device (the test project, 2026-11-27):** A (S1) 63 % / PEAK 77 / 0 dropouts; **B (S2D) 159 % / PEAK
180 / 3728 dropouts / 288 voices cut**: the bar needs ~1.8x more. The baseline for later readings (same sections).
**NEXT TOPIC: the decisions.** (1) The mute (above). (2) S2's design limit (voices a part, or what's dear at once:
proposed 2026-11-27): the optimisation so far ~1.15x on the device, the bar needs ~1.8x more; no area left looks like
that much without changing the sound. (3) Area 2 further only if worth it: the head 20, the glide 15, the shape 12,
the coefficients 16 (S2D, host), ~6 % of S2D together.
**Tests:** ./build.sh (checks ok, image 475,236 B, SRAM free 45,720 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check [--set full];
tools/bench/fm6_asm_check.py [dis] after any change to the .S. The post-commit refresh is done when `flock -n
build/refresh.lock true` succeeds. base's lcd.c and input edits stay uncommitted in the submodule.
**From before (still open):** the lattice on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6
operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: AREA 4 BALANCED; FM6'S OPERATOR LOOP BY HAND ON THE DEVICE, 45 -> 35 CYCLES)

**Done this session (CPU-LEDGER.md, "Area 4's balance" and "FM6's operator loop by hand"):**
(1) **Area 4** (9f7cd2a): S1's wait was the host's own (the plan's clock too coarse there); the bench times the plan
by the TSC; the plan's weights the mean of the last two chunks and each core's own time in its sums. Host WALL S1
341 -> 278, S2 613 -> 503, S2D 637 -> 544, S3 342 -> 294. **Not read on the device.**
(2) **FM6's operator loop by hand** (app/synth/fm6_op_pi32.S, written by tools/bench/fm6_asm.py; the C kept as
fm6_op_c for the host, the emulator and the devbench): in the normal firmware. Four devbench photos: **SAME 14.0**
(every hand loop the C's bits; tools/bench/fm6_asm_check.py simulates them off the device), RIA 45.4 -> ~35, RS 32
-> 28, **FM6's chord 20.4 -> 18.5 %**. What limits it (the throughput rows): a multiply and an SRAM load or store hold
the core 2 cycles; not the code's fetch, not SRAM code (slower), not the flash loads; a packed SINE table in SRAM was
slower (not kept). Dense interleaved code pays ~2-6 a sample more than tools/bench/pimodel.py says, cause not found:
the model (now with the measured costs) is an upper bound on an interleaving gain. Stopped there: each round gained
less.
**NEXT TOPIC: the device's readings, then the decision on S2.** (1) GLO's CPU (CPU, PEAK, DROPOUTS) on S1 and S2D on
the normal firmware (the user's photos): area 4's plan and FM6's loop together, against S1 65 % / S2D 185 %. (2)
With them, S2's design limit (voices a part, or what's dear at once: the user's decision, proposed 2026-11-27): the
optimisation so far looks like ~1.2-1.3x, S2 needs ~2x. (3) Then, only if worth it: the dear engines' loops (GUITAR,
HYBRID, STRINGS) two voices a loop in C, judged by pimodel.py's upper bound first (a gain under ~15 % by the model is
not worth a device round).
**Tests:** ./build.sh (checks ok, image 474,984 B, SRAM free 46,072 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass; tools/bench/renders.py check (the host's C);
tools/bench/fm6_asm_check.py [dis] after any change to the .S. The FM6 devbench: `tools/bench/devbench.sh --fm6`, then
`build.py build/bench/dev/app --release 0.1`, copied over build/site/firmware/chrysalith-0.1.fwsc after a refresh.
base's lcd.c and input edits stay uncommitted in the submodule. The post-commit refresh is done when `flock -n
build/refresh.lock true` succeeds.
**From before (still open):** the GLO readings; the lattice on the device (VW_STATS 1); the kit rows, a listen to
drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-27, latest: EVERY ENGINE PAYS THE CORE'S WAITS; THE COMPILER'S SCHEDULERS DON'T PAY)

**What was found (CPU-LEDGER.md, "Is it every engine?"):** `tools/bench/pimodel.py --loops <dis> FUNC...` (new: each
innermost loop's cycles and waits) over every engine's render and the shared voice path: **every engine's loops are
~30-55 % waits** (FM6's operators 55, GUITAR 57, most 35-45; the long bodies DRIFT / TERRAIN / DIGITAL least), and
the shared per-voice path (part_block, tf_run, mod_voice) too. The compiler's schedulers on the o2 units
(`o2_cflags = ["-mllvm", "-post-RA-scheduler"]`, with or without `-pi32v2-sched-type=3`) model only 1-8 % faster and
**put 64-bit multiplies beside loads** (unison_spread, fm6_render: the erratum's check): not kept, not flashed.
**The user's question this session:** is S2 (185 % / dropouts) asking too much of the FM-1? Answered in the
conversation: the hardware is ~8,160 cycles a sample a core at 44.1 kHz; optimisation can plausibly give ~1.3-1.6x
overall, S2 needs ~2x, so S2 as played likely also needs a design limit (voices per part, or what's dear at once):
**the user's decision** (rule 2), proposed, not done.
**NEXT TOPIC: the biggest non-compute lever first, then FM6 by hand.** (1) Area 4's split: S1's WALL 341 is core 0's
224 + a wait of 117 (host): a third of WALL is core 0 waiting for core 1; balance the parts between the cores. (2)
FM6's operator loop scheduled by hand (the plan in HANDOFF-ARCHIVE.md's 2026-11-26 section: an assembly unit, two
samples interleaved, the product as two 32-bit multiplies, modelled first, a bench_fm6.c row, the user's photo,
WAVs byte for byte). (3) Then the same in C for the tight loops of the dear engines (GUITAR's, HYBRID's biggest at
0x1450 with ladder_coef, STRINGS's at 0x190): two voices a loop, checked by the model before any device build.
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B, "no 64-bit multiply inlined beside a load");
./build.sh --host then basic.txt, view.txt, screens.txt, demo.txt pass. base's lcd.c and input edits stay uncommitted
in the submodule. The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds.
**From before (still open):** the GLO readings; the lattice on the device (VW_STATS 1); the kit rows, a listen to
drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects. Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: AREA 1 (FM6): WHERE THE DEVICE'S CYCLES GO, FOUND: LATENCY, ONE SAMPLE AT A TIME)

**NEXT TOPIC: IS IT EVERY ENGINE? (the user, 2026-11-27: before FM6's assembly).** The cause below is the core's,
not FM6's: any engine's serial per-sample chain pays it. First, cheapest first: (a) **triage from the disassembly**:
`tools/bench/pimodel.py` over each engine's hot loops (app/build/chrysalith.dis; extend it to list a function's every
loop, cycles and how many of them are waits), ranked against the full devbench's engine rows (HYBRID 1.8x FM6,
STRINGS 1.5x, JUNO 1.4x); (b) **one compiler switch for all of synth.c**: `-mllvm -post-RA-scheduler` (or
`-pi32v2-sched-type=3`) on the o2 unit (base/tools/build.py builds o2 units with the same flags: find the cleanest
per-app way, e.g. an fm1.toml key, noted for base), the full devbench (`tools/bench/devbench.sh`, no --fm6) built
with it for one photo of every engine row against the last one, every WAV byte for byte. Then decide: the switch
kept if it pays; engines with several voices interleaved two voices a loop (C, no erratum risk); assembly only for
the top one or two (FM6 below).
**THEN: FM6'S OPERATOR LOOP SCHEDULED BY HAND (an assembly unit).** The device's reading
(CPU-LEDGER.md, "Where the device's FM6 cycles go"): the clock is right; fm6_op_run is ~44 cycles an operator-sample
for ~20 instructions because each sample is one serial chain and the in-order core waits on each load (5 SRAM, 4
flash), multiply (3, 64-bit 4) and the loop's branch (~6). The compiler won't interleave samples: two or four at a
time (VU2 / VU4, the same bits; VU2 in bench_fm6.c) model at ~36; its scheduler options (`-pi32v2-sched-type=3`,
`-post-RA-scheduler`) ~33, and they would change all of synth.c. By hand, two lanes: ~21 a sample.
The plan: (1) write fm6_op_run's four loops (and fm6_op_fb if it pays: FB 50) as a pi32v2 assembly unit
(fm1.toml `asm = [...]`, assembled as felucca-bsp's .S are; app/build/chrysalith.dis shows the syntax), two samples
interleaved, and its C twin kept for the host (the host's and the emulator's builds use the C); (2) model it first
(`tools/bench/pimodel.py <dis> <func>`: within ~1.5 of every measured row); (3) a row in bench_fm6.c timing it and
SAME checking its bits, then the user's devbench photo; (4) every WAV byte for byte (tools/bench/renders.py check).
Mind the CPU erratum (base/bsp/docs/CPU.md): no 64-bit multiply with a load in flight beside it, and interleaving
puts loads everywhere: do the product as two 32-bit multiplies, the same bits, `s * (g >> 15) + ((s * (g & 0x7FFF))
>> 15)` (|s| <= 2^15), and no 64-bit multiply is left (check the build's mul64 note covers the .S unit too). fm6_core.c is a copied Yehnah file: any edit listed in app/yh/UPSTREAM.md.
**The FM6 devbench** (`tools/bench/devbench.sh --fm6`, synth/bench_fm6.c): latency rows, RIA..FB, variants, VU2
(not yet on the device: the model's ~36), SAME, FM6. To flash: then
`build.py build/bench/dev/app --release 0.1` (docs/img/screen.png copied to build/bench/dev/docs/img/), copied over
build/site/firmware/chrysalith-0.1.fwsc after the refresh. The app's checks forbid inline asm but
`asm volatile("" ::: "memory")`, and hex literals that look like addresses.
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass. base's lcd.c and input edits stay uncommitted in the submodule. The post-commit refresh
is done when `flock -n build/refresh.lock true` succeeds (never wait on the file).
**From before (still open):** S1's wait (117) is the split (area 4); the GLO readings; the lattice on the device
(VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects.
Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: AREA 1 (FM6): THE DEVBENCH'S FM6 MODE BUILT, AWAITING THE DEVICE'S READING)

**NEXT TOPIC: THE USER'S PHOTO OF THE FM6 DEVBENCH, then area 1 on from it.** `tools/bench/devbench.sh --fm6` builds
a devbench (CHRYS_DEVBENCH 2, app/synth/bench_fm6.c) whose screen is only FM6's micro rows, in tenths of a CYCLE at
360 MHz (plat_ticks24 * 15; header "CYCLES; FM6: %"), each the least of 8 runs:
- **The clock and the latencies** (chains of 64 dependent steps, checked in the disassembly: one instruction a step,
  or the step + `y ^= x`, so the compiler cannot fold them): CADD (add + xor: **2.0 if 360 MHz at one instruction a
  cycle**; 4.0: the clock half, or the core shared), CMUL (mul + xor), CM64 (64-bit mul + shift + xor), CLDR / CLDW
  (16 / 32-bit load from SRAM: load-use), CLDF (16-bit load from the flash, SINE).
- **fm6_op_run's loops**, cycles an operator-sample: RIA (modulated, added: the common one, ~20 instructions), RIS,
  RA, RS, FB (fm6_op_fb).
- **Variants of RIA, one thing changed**: VCPY (the skeleton: out += in + phase, 8 instructions), VNOS (no sine:
  64-bit product only), VNOM (no product: the sine only), VM32 (the product 32-bit), VRAM (RIA's loop byte for byte,
  run from SRAM: .app_ram). (VS1, the sine's one point, dropped: its 64-bit multiply sat beside a 16-bit load, the
  CPU erratum's check.)
- **FM6**: the engine's chord, % of a core, as the full devbench's (20.9 last time).
How to read it: CADD gives cycles a instruction (the clock). Then RIA minus VNOS = the sine's cost, minus VNOM = the
64-bit product's, VM32 vs RIA = 32-bit vs 64-bit, VRAM vs RIA = instruction fetch from the flash cache, VCPY = the
memory and loop floor. CM64 / CMUL / CLDx say which latency explains it. RIA x 20.5 runs a sample x 44,100 / 360 MHz
against FM6's % says how much of FM6 is the operators (the rest: envelopes, the note's own code).
**To flash it:** built (build/bench/dev/app/build/chrysalith-0.1.fwsc, 21:44); copy it over
build/site/firmware/chrysalith-0.1.fwsc after the refresh, install from localhost:8001/install/, photograph, then
flash the normal firmware back (tools/refresh.sh). To rebuild: `tools/bench/devbench.sh --fm6`, then
`build.py build/bench/dev/app --release 0.1` (docs/img/screen.png copied to build/bench/dev/docs/img/). The app's
checks forbid inline asm (only `asm volatile("" ::: "memory")`) and hex literals that look like addresses.
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B: the bench code is not in it); ./build.sh --host
then basic.txt, view.txt, screens.txt, demo.txt pass. base's lcd.c and input edits stay uncommitted in the submodule.
The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds (never wait on the file).
**From before (still open):** S1's wait (117) is the split (area 4); the GLO readings; the lattice on the device
(VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects.
Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: AREA 1 (FM6): THE RAM SINE AND THE FUSED FEEDBACK KERNEL TRIED ON THE DEVICE, NEITHER KEPT)

**NEXT TOPIC: AREA 1 GOES ON: WHERE THE DEVICE'S FM6 CYCLES GO.** The devbench's FM6 chord (TINE EP, S1's sound) is
~21 % of a core for 4 notes: ~70 cycles an operator-sample at 360 MHz for ~20 instructions (fm6_op_run's loop,
app/build/chrysalith.dis). The sine's loads are not it (below). Next: devbench rows timing one fm6_op_run block
alone, then variants of the loop (no sine; no 64-bit product: two 32-bit ones; the buffers elsewhere) to find the
stall; or the clock / plat_ticks24 itself. The host bench reads FM6 ±7 %: the devbench is the measure.

**This session (CPU-LEDGER.md, Changes):** S1 counted: 4.3 FM6 notes a block, 20.5 operator runs a sample, 3.9 the
feedback operator. Tried, same bits (24 WAVs), **neither kept**: the sine from a RAM table (one 32-bit load from SRAM
for two 16-bit ones from the flash) and the feedback operator fused with the next. Device (the user's devbench photo,
F6 rows, f9b55ff): as before 20.9, the RAM sine 20.8, + fused 21.8. Host: FM6 ops 149 -> 147 / 133, WALL in the
noise. Both taken out (fm6_core.c, eng_fm6.c, UPSTREAM.md as before f9b55ff); the devbench's engine timing kept as a
function (bench_dev.c syn_bench_engine) for the next rows. S1's wait (117) is the split: all of FM6's voices on core 1
(area 4: notes split over the cores). The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds
(the lock file always exists: never wait on it).
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py; tools/bench/renders.py check (24 WAVs the same).
base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000)
and the installer (localhost:8001/install/). To flash a test build (the devbench): `tools/bench/devbench.sh`, then
`build.py build/bench/dev/app --release 0.1` (docs/img/screen.png copied to build/bench/dev/docs/img/), copied over
build/site/firmware/chrysalith-0.1.fwsc after the refresh. The devbench's screen holds 60 rows: new rows past that are
cut (drop some layer rows first).
**From before (still open):** the GLO readings S1 65 / 72 / 0 / 0, S2 185 / 191 / 4437 / 425 (CPU-LEDGER.md); the
lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the
EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: AREA 1 (FM6) STARTED: THE RAM SINE ON; THE FUSED FEEDBACK KERNEL BUILT, OFF; THE DEVBENCH TIMES BOTH)

**NEXT: THE USER'S DEVBENCH READING, then area 1 on from it.** The devbench (tools/bench/devbench.sh) now ends with
**F6 0 / F6 1 / F6 2**: FM6's chord (TINE EP, S1's sound) with fm6_core.c's kernels as before (flash sine, 64-bit
products) / the RAM sine / the RAM sine + the feedback operator fused with the next (fm6_var, devbench builds only).
The FM6 row (the default: variant 2 in the devbench) was 20.8 on 2026-11-24. If F6 2 < F6 1: FM6_FUSE on in the normal
build. If F6 1 is not under F6 0: FM6_SINP off (4 KB of SRAM back).

**This session:** (1) **S1 counted** (a scratch build): 4.3 FM6 notes a block, 20.5 operator runs a sample, 3.9 of
them the feedback operator (one serial chain, ~20 cycles a sample on x86: ~half of FM6's operator time on the host).
(2) **The RAM sine** (FM6_SINP, on): fm6_sinp[1024], SINE's point and the step to the next in one word; one 32-bit
load from SRAM in place of two 16-bit ones from the flash; SRAM free 46,104 -> 42,008 B. Host: no change (L1 either way).
(3) **The fused kernel** (fm6_op_fb2, FM6_FUSE, off in the normal build): the feedback operator and the next in one
loop; its products as two 32-bit ones (fm6_gmul: a 64-bit one there tripped the erratum check). Host level 2: S1 FM6
ops 149 -> 133; WALL within the host's noise (A/Bs of 6..8 runs: ±7 %). On the device the compiler puts the two chains
one after the other and spills (~60 instructions a sample against 26 + 18): likely no gain, hence the devbench rows.
Both switches: 24 WAVs byte for byte. (4) **The device's FM6 is memory-bound, by the numbers:** 20.8 % for 4 notes
is ~70 cycles an operator-sample at 360 MHz for ~20 instructions: the stalls (the flash, the SRAM, the 64-bit
multiply's latency) are what to find, which the host can't show. The host bench reads FM6 ±7 %: use the devbench.
**Area 1's levers left:** what the F6 rows say; the 64-bit product in fm6_op_run (two 32-bit ones, as fm6_gmul) if
the multiply is slow; the release tail (FM6_DONE) and the skip threshold are sound-changing (renders for the user).
S1's wait (117) is the split: all of FM6's voices on core 1 (area 4: notes split over the cores).
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 42,008 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py; tools/bench/renders.py check (24 WAVs the same).
base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000)
and the installer (localhost:8001/install/), ~4.5 min. To flash a test build (the devbench): `tools/bench/devbench.sh`,
then `build.py build/bench/dev/app --release 0.1` (docs/img/screen.png copied to build/bench/dev/docs/img/), copied
over build/site/firmware/chrysalith-0.1.fwsc after the refresh.
**From before (still open):** the GLO readings S1 65 / 72 / 0 / 0, S2 185 / 191 / 4437 / 425 (CPU-LEDGER.md); the
lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the
EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: THE DENSER S2 (S2D) IN THE BENCH; AREA 4 STARTED: THE KIT'S EFFECTS ON CORE 1 TRIED, NO GAIN)

**NEXT TOPIC: AREA 1, FM6** (CPU-AUDIT.md; CPU-LEDGER.md "Area 4's start"). Start from
`tools/bench/bench.py S1 S2D --vs a4-start` and read the **WALL** row, not the busier core's.

**This session:** (1) **S2D** in tools/bench/bench.py: the user's device S2 (the four power-on tracks, each recorded
alone with 16ths on every step, held half a step, every K2..K4 100); saved in baseline.json and results/a4-start.json.
(2) **WALL, the device's measure:** base's CPU readout (base/device/main_fm1.c) times core 0's whole audio block, its
wait for the second core in it. The bench now prints WALL = core 0 + its wait (row split.wait, synth.c, bench builds
only), and `--cfg 'NAME VALUE'` builds with a #define for A/Bs. Host WALL: S1 341 (core 0 waits 117 on the FM6 part
on core 1), S2 613, **S2D 637**, S3 342, S6 106. By S1's ratio S2D would read ~120 % on the device; it reads 185: the
device's effects cost more than the host's. (3) **Area 4, the kit's effects on core 1: built, same sound, no gain,
not kept** (branch area4-kit-core1; ledger row). syn_plan already balances the parallel half by moving the other
parts; the ledger's lead came from the busier-core sum, which counts core 0's serial work (sequencer, plan, mix, sums).
**Area 4's levers left:** core 0's serial work and the idle parts' costs (S6 WALL 106 with nothing playing), the wait
(S1 117: FM6, area 1). The bar (S2D on the device, DROPOUTS 0) needs ~185 -> under ~90 %: it has to come from the
work itself (effects: areas 2 and 3; FM6: area 1), not the balance.
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B: unchanged); ./build.sh --host then basic.txt,
view.txt, screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py; tools/bench/renders.py check (24 WAVs
the same). base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/), ~4.5 min. To flash a test build (the devbench):
`tools/bench/devbench.sh`, then `build.py build/bench/dev/app --release 0.1` (docs/img/screen.png copied to
build/bench/dev/docs/img/), copied over build/site/firmware/chrysalith-0.1.fwsc after the refresh.
**From before (still open):** the GLO readings S1 65 / 72 / 0 / 0, S2 185 / 191 / 4437 / 425 (CPU-LEDGER.md); the
lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the
EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: THE CPU AUDIT'S AREA 2: THE "ALL" REGRESSION FIXED AND CONFIRMED ON THE DEVICE)

**NEXT TOPIC: THE DENSER S2 FOR THE BENCH, then the kit on core 0 (area 4), then FM6 (area 1)** (CPU-AUDIT.md,
CPU-LEDGER.md). Add to tools/bench/bench.py an S2 like the user's (four power-on tracks, their sounds and gems, 16ths
on every track, every K2..K4 100: the device's GLO 185 % / 191 / DROPOUTS 4437 / VOICES CUT 425), save a baseline
with it, then the kit's effects off core 0. Start from `tools/bench/bench.py S2 --vs baseline`.

**The ALL regression (this session, f4b6739 and after):** the devbench's ALL (every effect at half) went 33.5 -> 64.8
since 2026-11-24 with the host unchanged: **code size against the device's 32 KB flash cache.** lay_block's code
grew 11.2 KB (d63063f^) -> 14.1 (4ec5660, the gems) -> 15.8 (b5deee8) -> **25.0 (663b3b3, the character: ~130 lay_c1
calls written out by the LCH / LWV / LPU macros)**; ly_echo_p 0.5 -> 4.2 KB (ECHO's copies a storing rate). The fix,
same bits (364 WAVs): layers.c lay_chs, the character once a block into a table a core, the macros loads: lay_block
26.2 -> 19.8 KB. **Device: ALL 64.8 -> 37.7, COLD 40.7** (the devbench's COLD row: ALL's block with the cache emptied;
ALL ~3 under it, as on 2026-11-24: the code fits again). The ~4 over 33.5 is the gems' and the character's own work.
Host: S2 +1 % (fx.setup +12 ticks; no cache there). Still smaller if needed: the gems' shaping inlined in lay_block
(lay_shape / ly_shape), ly_echo_p's three copies. Real scenes (four parts, engines, the plate) are past 32 KB of code
anyway: code size stays a lever in every area.
**Tests:** ./build.sh (checks ok, image 474,152 B, SRAM free 46,104 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/), ~4.5 min.
To flash a test build (the devbench): `tools/bench/devbench.sh`, then `build.py build/bench/dev/app --release 0.1`
(docs/img/screen.png copied to build/bench/dev/docs/img/), copied over build/site/firmware/chrysalith-0.1.fwsc after
the refresh.
**From before (still open):** the GLO readings S1 65 / 72 / 0 / 0, S2 185 / 191 / 4437 / 425 (CPU-LEDGER.md); the
lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to drums, the FM6 operator rows, the
EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details: HANDOFF-ARCHIVE.md.

## (archived) Start here (2026-11-26, latest: THE CPU AUDIT'S PHASE 0 DONE AND THE FIRST DEVICE CHECKPOINT READ)

**NEXT TOPIC: THE CPU AUDIT, AREA 2 FIRST: THE "ALL" REGRESSION (CPU-AUDIT.md, CPU-LEDGER.md's device section).**
The device's S2 (the user's: four default tracks, ~16ths on all, every K2..K4 100) reads **CPU 185 %, PEAK 191 %,
DROPOUTS 4437, VOICES CUT 425**; S1 reads 65 / 72 / 0 / 0. The bar needs the busier core about halved. The devbench's
ALL (every effect at half) went 33.5 -> 64.8 since 2026-11-24 with no single effect dearer: find what grew (the
commits since 2026-11-24 touching app/synth/layers.c / synth.c; bisect with the devbench table, or the host's S5 / an
ALL scene if the host shows it), fix it, then add a denser S2 (16ths on all four tracks) to bench.py. After that:
the kit on core 0 (area 4), then FM6 (area 1). Start from CPU-LEDGER.md and `tools/bench/bench.py S2 --vs baseline`.

**Phase 0, built (2026-11-26):**
- **The probes:** app/bench.h (macros, empty in every normal build), the rows app/bench_rows.h (BN_ROW: name, level).
  Level 1 in synth.c (app_render, events, plan, the second core's job, the split, parts_into's each part voices / fx,
  the plate, the mix), level 2 in voice.c's track_render (each engine's render), fm6_core.c (the operators) and
  layers.c's lay_block (shape, glide, setup, head, each effect's pass, the stereo end). yh/UPSTREAM.md lists the two
  Yehnah files. The bench's own: synth/bench_syn.c (the sums, the calibration, the script's `bench` commands: start,
  stop, sound, fx, notes, up; app.c app_host_cmd hands them over in a bench build).
- **tools/bench/bench.py:** builds two copies of app/ in build/bench/app1, app2 with a generated bench_cfg.h (the
  level and bn_tsc, rdtsc: the firmware's checks allow no asm in app/), writes the scenes S1..S7, runs each 4x pinned
  (taskset), keeps each row's least, takes the timers' cost off, prints per core; --save / --vs NAME
  (tools/bench/results/; baseline.json is the Phase 0 baseline).
- **tools/bench/renders.py:** `render OUTDIR` (S1 S2 S3 S7 as WAVs, demo, drums; `--set full` adds all_gems and
  gem_fx on every effect) and `check` (the same set from a worktree of HEAD in build/bench/ref, base linked in, vs
  this tree, sha256 byte for byte). This session's probes: 364 WAVs the same; the image the same size (479,844 B:
  HANDOFF's 479,808 was stale).
- **tools/bench/devbench.sh:** the device's cost table brought back (synth/bench_dev.c, play.c bn_draw, under
  CHRYS_DEVBENCH): at power-on, the audio silent, each effect alone, ALL at half, the plate, each engine's chord, in
  % of a core, until a key; `--host` for a screenshot. Firmware: build/bench/dev/app/build/chrysalith.fwsc (built,
  NOT flashed).
- **CPU-LEDGER.md:** how to measure, the scenes, the baseline (host) and its leads, the changes table (empty).
**Defaults picked (the user may change):** S2 is the four power-on tracks (FM6 x 3 + STUDIO KIT) playing demo's loop
with a drum beat, all K2..K4 100 %; S7 is the loop with CHORDS' and LEAD's arps (no song mode, no ratchets: the
sequencer measured 4..7 ticks a sample, small). Host units are TSC ticks a sample, noise ±5..10 %.
**The device table: flashed and read (2026-11-26, CPU-LEDGER.md):** FM6 20.8, NOIS 15.4 as before, but ALL (every
effect at half) 33.5 -> 64.8 since 2026-11-24: a regression to find (area 2, maybe first). To flash a test build:
the installer's file chooser takes only M-VAVE's stock firmware, so build it as a release (`build.py
build/bench/dev/app --release 0.1`, docs/img/screen.png copied to build/bench/dev/docs/img/) and copy it over
build/site/firmware/chrysalith-0.1.fwsc (the normal one kept in build/bench/normal-0.1.fwsc; any commit's refresh
rebuilds it anyway). **GLO read (2026-11-26, the normal firmware, now flashed with the split, the plate at half rate, ECHO at its rate,
the bigger readout and the 64 px lattice):** S1 65 / 72 / 0 / 0; S2 185 / 191 / 4437 / 425 (CPU-LEDGER.md).
**Tests:** ./build.sh (checks ok, image 479,844 B, SRAM free 49,176 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in
the submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).
**From before (still open):** the lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to
drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details:
HANDOFF-ARCHIVE.md's 2026-11-26 sections.

## (archived) Start here (2026-11-26, latest: THE PLATE AT HALF RATE; THE EFFECTS' GLIDE TRIMMED (SAME BITS); ECHO AT ITS STORING RATE; A BIGGER CPU READOUT; THE LATTICE AT 64 PX; NOT FLASHED)

**NEXT TOPIC: THE CPU AUDIT (the user, 2026-11-26): CPU-AUDIT.md is the plan.** Everything that runs while sound plays,
reviewed for CPU; sound-changing savings allowed, each by an OFF / on listen (the user's verdict). Target: as low as
possible, the bar four parts with heavy effects and no dropouts (scene S2). Limits: common sense (an engine to 1 voice
no; 6 voices to 4 may be proposed). Start with Phase 0 (the kept bench in tools/bench/, the scenes S1..S7, the device
table, CPU-LEDGER.md), then the areas in order, one per session. The "Next, proposed" items below are areas 1 and 4.

**The user's case:** one FM6 chord track (TINE EP) playing chords, K2..K4 100, the GLO readout ~80 % (before the split
and this). The readout (base main_fm1.c cpu_q12) is the audio half's time smoothed over ~16 blocks: with the split it
follows the busier core a chunk. **How it was measured** (scratch, not kept): a copy of the repo with rdtsc around
render_chunk's pieces (the second core's job, this core's split layers + parts, the plate), counted only inside a
window of the script (the first knob turns: `turn K2 100 2`, else 100 detents x 80 ms eat the window), split forced
(syn_plan), best of 4 runs pinned (taskset): the host varies +-10 %. Per-block timers cost ~3 cycles a sample each
(inflate small costs); gprof's sampling too coarse. The script: 4 x (keys 0 4 2 3 each held 2 s, strummed).
**Measured (host cycles a sample, the chord sounding):** core 1 ~265 (the chord's layers 125 + the split's ~26 +
plate 68 + an idle part), core 2 ~255 (the chord's voices ~200: ~54 a voice, 3 mostly, 5 while a release overlaps,
+ two idle parts); the busier a chunk ~268. The three idle parts ~95 together (their layers asleep but still shaping
and gliding each block; their voices' blocks with none sounding; host-only clock_gettime in parts_into some of it).
- **(1) effects asleep under -84 dB:** ~0 here: the chord part's input is silent 1 % of blocks; idle parts' layers
  already asleep (LY_QUIET). Skipping their shape + glide, or idle parts' part_block: -12 / -22 of 500 total, and
  NOT the same samples (demo.txt's later WAVs differ: their state moves while idle). Not done.
- **(2) the plate at half rate: DONE (the user: "close enough", 2026-11-26).** app/plate/mi_reverb.c: a pair of
  samples in averaged, the loop at 22.05 kHz with Rings' lengths halved (the same room length), damping k(2-k), LFO
  incs for 22.05 kHz, the output linearly interpolated (the tail ends ~11 kHz). Plate 68 -> 38; both cores 500 -> 476
  (-5 %); the busier 268 -> 258 (-4 %: core 2's chord voices now the limit). Levels as before within 0.1 dB; the
  difference ~29 dB under the mix. Buffer 64 -> 32 KB: SRAM free 15,400 -> 48,152 B. Renders:
  build/renders/plate_half/ (off/, on/, the A/B WAVs). Not the same bits: every render's plate tail changed.
- **(3) shorter tails / fewer voices:** at most -4 % of the total even with no release at all (bounded by killing
  released voices): not worth the sound. Not done.
**The K2..K4 effects (the user asked: lighter versions, or capping the amount?), the chord part on SELENITE:**
- **Capping the amount saves nothing**: the part's effects ~75 cycles a sample at K 0 (the preset's own CHORUS 0.35,
  DELAY 0.20), ~120 at 25, the same at 50 / 75 / 100 (on SELENITE the amounts don't move past 25). An effect costs
  the same at any amount once on: the jump is the first of the knob's travel switching effects on. At 100: WOBBLE
  0.14, CRACKLE 0.65, WARP 0.67, DELAY 0.46, CHORUS 0.35. Choosing which effect sits on a knob costs ~nothing (a
  table); what costs is how many run together (a design lever: e.g. the preset's own stepping aside; the user's call).
- **Where (host, cycles a sample, K 100):** the block's setup ~40 (the glide ~16, the knobs' character values lay_c1
  ~11: 13 distinct calls a block, sx new every block (SELENITE follows the level) so nothing to reuse; lay_chr x 3
  ~5; the shaping ~4; WOW / CHORUS wander ~3.5), ECHO ~29, CHORUS (the stereo end) ~19, the chain ~23 (switching
  one off alone: WOBBLE ~17, CRACKLE ~20, CHORUS ~10..23, DELAY / WARP ~0..20: they interact), the head ~6.5. The
  device's ly_c_dust (CRACKLE) and ly_c_wow already keep their state in registers (~35 and ~48 instructions a sample):
  nothing same-bits left there (CRACKLE's two random draws a sample are its noise).
- **Done, the same bits: the glide** (layers.c lay_block; ly_t lok / lgen / lmask / cm): it visits only the layers a
  target, a floor or a route reaches (the mask anew when ly_gen moves) and those not yet at 0. 282 WAVs byte for byte
  (the chord case at K 0 and 100, demo.txt, all_gems.py, gem_fx.py on every audio effect on LEAD and five on CHORDS).
  Host: the chord part's effects -8 % at K 0, -6 % at 100; both cores, every part -7 % / -4 % (idle parts glide too).
  Image 477,528 B, SRAM free 48,104 B.
- **Done, changing the sound (the user: keep it, 2026-11-26): ECHO at its storing rate** (layers.c ly_echo_dk, ly_t
  eo[5]): the lines hold one sample in D (2, 4, 8), so once a D the lines are read (here and one store on), the
  feedback filter and the tone run (poles to the D-th), the repeats go out in straight lines between; a sample only the
  input summed and the repeats mixed. ECHO's own time (host) 34 -> 29 at K 0 (D 2), 32 -> 20 at K 100 (D 4); the
  device's old loop was 112..144 instructions a sample (not counted after). The difference 34..46 dB under the sound,
  22..27 at the loudest repeats. Renders: build/renders/echo_rate/. Image 478,632 B.
- **The presets' own effects (the user: keep them as they are, 2026-11-26):** 604 of 862 presets set a floor
  (synth.c syn_fx_floor, Yehnah's part effects: DELAY 456, CHORUS 365, DRIVE 155, PHASER 3, AUTO-PAN 0). Off on TINE
  EP: the chord part's effects 86 -> 10 at K 0 (all parts -20 %), 132 -> 112 at 100 (-5 %): auditioned
  (build/renders/own_fx/), not taken: the instrument's character.
- **Corrected:** the chain's fixed cost when any effect is on ~25 a sample (setup ~15, head ~6.5, out ~3), not 45..55.
- **Lighter versions looked at, not worth it:** CHORUS reads one delayed copy a side already (less: no width); WOBBLE
  and CRACKLE lean on the device. (Host scratch renders: /tmp is a 7.6 GB tmpfs; a full same-bits set ~2.6 GB.)
**The CPU readout bigger, with dropouts (the user's, 2026-11-26):** GLO shows a panel over the lattice (view.c
vw_stats, VW_STAT_Y 50, 70 px): the CPU now (24 px), PEAK (the worst half's %, synth.c load_diag.peak: measured on the
device only, 0 on the host), DROPOUTS (base's audio_xruns: halves missed), VOICES CUT (synth.c syn_shed: the load
guard's fades, never shown before), each since GLO MENU's new last row CPU STATS (any turn resets: play.c cpu_xr0,
synth_load_reset). The info line's CPU on the card pages 16 px bold (FONT_B, was 12), its "!N" dropouts since the
reset. Colours: red >= 85 % or any dropout, amber >= 70 % or any voice cut. Not seen on the device yet. Screenshots:
build/shots/glo-cpu-readout.png, glo-menu-cpu-stats.png. Image 479,808 B (FONT_L would add ~10 KB: not used).
**The lattice at 64 px (the user's, 2026-11-26, to flash and judge the screen's smoothness):** view.c VW_SP 48 -> 64
(the "2x zoom"), VW_R 8 -> 6 (the reach 384 px as before; the node tables smaller). Mock-ups at 32 / 48 / 64 / 80 px:
build/shots/zoom/. view.txt, screens.txt and basic.txt's 54 screenshots the same with VW_R 6 as with 8. The audio's
readout should not move (the screen draws in the time the audio leaves); to see frames a second, VW_STATS 1. If it
feels worse or too open: back to 48 (VW_R 8).
**Next, proposed (the user's call each):**
- The split's overhead on core 1 (~26 a sample: split_fx's ly_view_swap twice a chunk, the mix into syn_hr): could be
  the same samples; helps the readout only with core 2 lighter too.
- Core 2 is now the limit in this case: the chord voices (FM6, ~54 a voice). FM6's operator loop (fm6_op_run /
  fm6_op_fb) the place, same samples if possible.
- From before: the screen (frames: VW_SP 64 zoom; VW_STATS 1 on the device); if the split flaps on the device, a
  longer hysteresis in syn_plan.
**Pending from the user:** the device's readout in the same case (expected lower than ~80 % by the split's ~15-25 %
and this ~4 %); listen for anything odd (the split switching, the plate).
**Tests:** ./build.sh (checks ok, image 477,432 B, SRAM free 48,152 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).
**From before (still open):** the lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to
drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Details:
HANDOFF-ARCHIVE.md's 2026-11-26 sections (the split; the lattice).

## (archived) Start here (2026-11-26, latest: THE CPU: SAME-SOUND TRIMS AND ONE PART SPLIT OVER THE CORES; NOT FLASHED)

**The user's case (2026-11-26):** the GLO page's readout ~80 % with ONE FM6 track playing chords, K2..K4 at 100 %.
One part runs on one core (synth.c syn_plan: the heaviest part to the second core, the plate on this one), and this
core waits for it, so the readout is that part's voices + effects + the mix after. A part can't be split today.
**Measured (host, x86: shares, not the device's %; scratch tools, not kept):** cycle timers in a copy (part_block /
lay_block a part, the plate, app_render whole) and gprof (CC=a wrapper adding -pg [-g]; gprof -l for lines). The
user's case, a part's cycles a sample: voices 128, **effects 194**, plate 63, all 513 (mix, sequencer, others ~70).
Four parts at K2..K4 79 %: effects 55 %, voices 28 % (an FM6 chord ~20 %), plate 8 %, mix 9 %. In the effects: ECHO
(ly_echo_p) the biggest pass (~23 %); the setup a block ~25 % (the glide over 32 layers x 3 knobs never skips while
shaped; lay_chr / lay_c1 a block). The screen ~14 % of the host's work: not in the readout (audio on the first core
only), it takes what is left (frames). Cache misses no problem (the old table's MISS 0.3).
**Done (the same bits: every WAV byte for byte, old against new: the user's case on all gems, demo.txt, four parts,
gem_fx.py DELAY CHORUS BITCRUSH on every gem's knobs, 25 WAVs):**
1. layers.c ly_rk: the knobs whose route reaches each layer (kept by synth_layer_shape); the glide adds only those,
   skips a layer off and staying off; lay_chr / lay_c1 pass the rest by. Host: effects 194 -> 170.
2. ly_echo_p a copy each D (2, 4, 8) and tone or not (ly_echo_k, always inline; its state in locals a block). The
   device's loop 160 instructions (34 on the stack) -> 112..144. Host: effects 170 -> ~160. Not reached by a test:
   D 4 / 8 with the tone (the same kernel). Image 471,408 -> 474,608 B.
3. **One part split over the cores** (synth.c syn_plan / split_voices / split_fx, layers.c ly_view_t, ly_gp; the
   user's "savings elsewhere as well", 2026-11-26): the heaviest part's voices on the second core a chunk (64 frames)
   ahead, its layers on this one, so the whole mix comes out 1.5 ms later, every part alike. **The same samples, 64
   later**: every render (the 8 gems' cases with the planner and with the split forced, demo.txt, four parts, gem_fx
   DELAY CHORUS BITCRUSH's 73 raw WAVs) byte for byte against the unsplit build's, shifted 64. What made it exact:
   the split part's notes for the shaping (ly_note), the playhead, its main-loop settings (a chunk's copy swapped in
   for its layers), its send and gain, the plate skipping power-on's first chunk; never split with ENGINE CHAOS on
   or able to start (a knob's route: syn_splittable). Host, the chord case at steady state (all gems): the time both
   cores run 422 -> 333 (-21 %); per gem 9..31 %; none on a gem routing a knob to CHAOS. SYN_MAXN 256 -> 64 (its
   buffers: app_render's slices are 64): SRAM free 11,832 -> 15,400 B. Image 477,272 B. The host's planner splits only
   now and then (its clock too coarse for x86's chunks); the device's (~35,000 ticks a chunk) should hold it.
   A knob on SPACE (MASTER, the plate, the colour) lands 1.5 ms earlier against the sound than before (timing only).
**Pending from the user:** the device's readout in the same case (one FM6 chord track, K2..K4 100 %: ~80 % before;
expected ~15-25 % lower, less on a gem with ENGINE CHAOS on a knob); listen for anything odd (the split switching).
**Next, proposed (the user's call each):**
- Effects asleep under -84 dB (input and tails), as the plate: up to ~10 % on sparse parts (not the same bits).
- The plate at half rate (~4 %); FM6 chord tails shorter / fewer voices (the sound).
- The screen (frames, not the readout): the 2x zoom (VW_SP 64); VW_STATS 1 on the device to measure.
- If the split flaps on the device (a chunk with two layer passes each switch): a longer hysteresis in syn_plan.
**Tests:** ./build.sh (checks ok, image 477,272 B, SRAM free 15,400 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).
**From before (still open):** the lattice in the emulator and on the device (VW_STATS 1); the kit rows, a listen to
drums, the FM6 operator rows, the EDIT / ENV / LFO pages, the gem effects (build/renders/gem_fx_all/). Kit defaults,
flash options, the backlog and known gaps: HANDOFF-ARCHIVE.md, the 2026-11-26 section (the lattice).

## (archived) Start here (2026-11-26, latest: THE LATTICE MOVES WITH THE MUSIC, DRUMS TOO; NEXT THE CPU; HOST SIMULATOR ONLY)

**Done: the lattice moves with the music** (the user, 2026-11-25; DESIGN.md §9.2, app/ui/view.c). The user asked for
real movement of the lines, the music's colours noticeable on every gem (OBSIDIAN's weren't: its accent, red-orange, is
darker than its lavender lines, and its points sat in the accent at rest; TOURMALINE's pink too), and less cost.
- **No lattice behind the four cards** (pages with them: vw_build stops the lattice at VW_CARDS). Host bench, knob
  sweeps on four gems: the lattice's drawing -33 %, a build -25 %.
- **Every chord note a ripple**: app.c vw_ev keeps the last eight notes a track (vw_ev_note[NT][8]), VW_PULSES 6.
  DRUMS' hits (all through the pending notes, PD_ECHO: pend_render) ripple too, placed by lane (lane x 3); they never
  did before (the user, 2026-11-25: no lights on the drum track). vw_tick starts a track's count afresh when the track
  changes (before: the count was shared, so coming back flashed six stale notes).
- **Bigger, longer**: reach 80 px (was 32), ring half-width 16, 110 px/s, fade 1.25/s; faded over the open band's
  last 18 rows each way (vw_edge_fade).
- **The lines move**: vw_disp pushes outward from the note where the ring passes (up to VW_WARP 5 px); a run copies the
  cache through it (vw_copy: the push found every 8 px, every 4 rows, blended; a span pushed one whole pixel copied as
  one), and the lit lines and points are drawn along the push, a piece at a time (vw_edge, n >= len / 8).
- **Lit to the bright slot**: VW_LIT 0.9 (was base + 0.6 w through the accent), thicker; points rest at ink 0.47 (the
  lines' colour; was 0.62, the accent).
- Cost: a ripple's run ~3x what it was (host bench, chords over a pattern: 16 -> 47 ms of runs; first try 72, then
  ring early-outs, the push every 4 rows). The frame budget (VW_BUDGET_MS) holds; a busy frame shows it a frame later.
**Defaults to look at**: the lit line and the pushed line under it don't land on exactly the same pixels (a faint
double edge, zoomed; a glow at 1x); the ripple's row is the open band's middle (only x follows pitch); the warp's
strength and the lit level are one constant each (VW_WARP, VW_LIT).
**Pending from the user:** the look in the emulator (play a pattern and chords on OBSIDIAN, track 1 gem via TRACK K3)
and on the device (is the ripple smooth? VW_STATS 1 shows frames a second); then whether to try the 2x zoom (VW_SP 64)
for more savings. Shots: build/host's view.txt; the session's were scratch. From before: the kit rows (track 4, EDIT,
a DRUM-X kit), a listen to drums (the black keys, CHAOS), the FM6 operator rows, the EDIT / ENV / LFO pages, the gem
effects (build/renders/gem_fx_all/), a try on the device (CPU with several knobs up; boot_pack, the installer's region
write, the splash in FONT_M).
**The lattice: the user's verdict (2026-11-26): "looks good"** (the ripples, the warp, the colours, drums).
**Next (the user, 2026-11-26): the CPU is too high; find where it goes and cut it.** Start by asking the user where
they see it (the device's info line / CPU readout, which tracks, engines, gems, knobs, page) unless they said. What is
known (HANDOFF-ARCHIVE.md, the 2026-11-24 sections, "The CPU's whole story"): one heavy part ~55 % of a core, four may
play; the cores balanced by measured time (synth.c syn_plan); integer math no faster than float, the FPU only partly
pipelined (independent work ~1.4x), flash code as fast as RAM once cached; voice stealing by count only (voice.c), by
load not wired (base's APP_OVERLOAD hook, main_fm1.c, at 90 %, waits). The cost table and host dump were taken out:
65b28df has them (CHRYS_BENCH=1 / CHRYS_LYDUMP=path on the host) to bring back for measuring. The UI's share: VW_STATS 1
in app/ui/view.c (frames a second, the drawing's share); this session's ripples cost ~3x a run before (host bench).
Rules: measure before cutting; a change to the sound is the user's (render before and after with tools/renders/*.py,
cmp, send the WAVs); `unity_opt = "z"` is slower (not that way).
**Later candidates:** the 2x zoom (VW_SP 64); the kit's KIT 3 (BP FEEDBK HANDS IMAGE); the backlog.
**Kit defaults still to look at** (2026-11-25): the lane doesn't follow a played key (Yehnah's dx_follow did); kit edits
made on a DRUM-X kit stay counted on a MACHINE kit while hidden; SEND on a MACHINE kit sits on K4 with K2 / K3 empty.
**Still possible for flash if needed**: `unity_opt = "z"` (-15 KB, slower UI: the user said no CPU changes for now);
`font_pack` (-8 KB, ~6 KB SRAM); the gem icons (12.4 KB) to the resource region.
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** a reset reloads the preset under the edits left (synth_sound: a held chord cut); the HOME layer's keys
aren't lit; a reset of one knob on FX / TRACK etc. does nothing (only ALL); UNDO is forgotten when a section, song or
chain loads; a take during a song keeps no UNDO; app_backup_restored resets the music to the defaults (as a power-on).
gem_knobs.py still walks K2..K4 on the gems' own effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 471,408 B, SRAM free 11,960 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: THE KIT'S OWN SOUNDS ON EDIT, NO DRUM-X FEATURES; HOST SIMULATOR ONLY)

**Done: the kit's own sounds on EDIT** (the user, 2026-11-25; DESIGN.md §9.1), two commits. On a DRUMS track SOUND has
Yehnah's kit rows (her ui_dx.c, less SIDE) after DRUM's own: **SOUND 1** (SOUND PITCH PMOD PM.TYPE), **SOUND 2** (SOUND
DECAY NOISE COLOR), **SOUND 3** (SOUND MODE DRIVE), **SOUND 4** (SOUND LAYER FEEDBK SEND), then **LEVELS**, **LEVELS 2**
(P_LN0..7), then FILTER. SOUND (K1, BD .. CB) picks the lane for all four (a choice, as OP / STAGE). An LCD-4 / SMPL /
HORTATOR kit (a MACHINE) shows SOUND 4's SEND only.
**No DRUM-X features, only its sounds** (the user: "anything that is a specific drum x feature and not a sound (like
morph) should go"): synth.c syn_kit_flat makes a DRUM-X kit flat as it loads (patch A and B both what the preset's
MORPH played: sounds as before), so MORPH (hidden on the KIT row), the black keys' patch B (now retuned, as every
kit), a kit's SHAPE targets (ENV, LFO; MOD's SHP and E1: hidden / skipped) do nothing; ENGINE CHAOS on DRUM wanders
DECAY instead of MORPH; X-MOD stays out. Yehnah's files untouched.
**How it's kept**: a kit setting is an edit (app/synth/edit.c: ED_KIT0 + lane * 11 + field = 141..228, the engine's
own range: on DRUM the kit, on FM6 the operators, else MINI's settings: ed_kind), one per cell (MODE PM.TYPE DRIVE
each their own bits of the mode byte). Put back over a new kit (after dx_kit_load), dropped by another engine with
LEVELS (engine-own now), reset by the HOME layer, saved with the section. Index a byte: no format change.
Image 468.7 KB (+3.8 KB on the FM6 commit; 112.9 KB free), SRAM free 12,072 B.
**Checked**: basic.txt's DRUMS block (SMPL: 6 rows, SOUND 4 SEND only; DRUM-X: 9, PITCH 11 -> 16 kept over PRESET
+1 / -1, MODE, PM.TYPE, SEND, the HOME layer's K2, K4 and ALL), view, screens, demo, lcd_panel_test; the device build
ok. Shots: app/build/host/edit-kit.png, edit-kit-sound4.png, edit-kit-smpl-s4.png. No renders: a DRUM-X kit should
sound as before; the black keys on DRUM-X kits and CHAOS on drums differ (the user's listen).
**Defaults to look at**: the lane doesn't follow a played key (Yehnah's dx_follow did); kit edits made on a DRUM-X kit
stay counted on a MACHINE kit while hidden; SEND on a MACHINE kit sits on K4 with K2 / K3 empty.
**Pending from the user:** a look at the kit rows (the emulator: track 4, EDIT, a DRUM-X kit = PRESET to the first
kits) and a listen; the FM6 operator rows; from before: the EDIT / ENV / LFO pages, the gem effects
(build/renders/gem_fx_all/), a try on the device (CPU with several knobs up on all four tracks; boot_pack, the
installer's region write, the splash in FONT_M).
**Next (the user, 2026-11-25): the look of the lattice, and how it reacts to music playing.** Where it lives:
app/ui/view.c (its header: the CACHE / RUN drawing, ~6 ms a frame in 8-row bands; the K1..K4 shapes; a note's
ripple, VW_PULSES / VW_PULSE_R; HEAT's sparks, VW_NSPARK), DESIGN.md §9.2 (the lattice page) and §9.3; shots from
app/tests/view.txt (v0..v7 the gems, k1-* the LATTICE choices) into app/build/host. The user decides the look: show
shots (targeted), propose, then wait; keep the frame budget (the device's CPU; no CPU-heavy changes without asking).
Later candidates: the kit's KIT 3 (BP FEEDBK HANDS IMAGE); the backlog.
**Still possible for flash if needed**: `unity_opt = "z"` (-15 KB, slower UI: the user said no CPU changes for now);
`font_pack` (-8 KB, ~6 KB SRAM); the gem icons (12.4 KB) to the resource region.
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** a reset reloads the preset under the edits left (synth_sound: a held chord cut); the HOME layer's keys
aren't lit; a reset of one knob on FX / TRACK etc. does nothing (only ALL); UNDO is forgotten when a section, song or
chain loads; a take during a song keeps no UNDO; app_backup_restored resets the music to the defaults (as a power-on).
gem_knobs.py still walks K2..K4 on the gems' own effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 468.7 KB, SRAM free 12,072 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: FM6'S OPERATORS ON EDIT; HOST SIMULATOR ONLY)

**Done: FM6's operators on EDIT** (the user, 2026-11-25; DESIGN.md §9.1). On an FM6 track SOUND has Yehnah's three
operator rows (her ui_fm6op.c) after FM6's own: **OPERATOR** (OP RATIO FINE LEVEL), **OPERATOR 2** (OP MODE DETUNE VEL),
**OP ENV** (OP STAGE RATE LEVEL). OP (1/6..6/6) picks the operator for all three rows and STAGE (ATK DEC SUS REL) the
envelope stage RATE / LEVEL edit; both are choices, kept while you move between rows and tracks, not edits. The rest
write one byte of the track's patch (fm6_set_patch, its trim kept as Yehnah's), shown as she does (RATIO 0.50 / 1..31,
FIXED 1..1000 HZ, DETUNE -7..+7). EDIT's macros (ALG FB MLVL ..) still apply over the patch.
**How it's kept**: an operator byte is an edit like the others (app/synth/edit.c: index ED_OP0 + op * 14 + field,
172..255, so the section's one-byte index still fits: no format change). It counts toward the 24 a track, PRESET
keeps it (synth_sound puts it back after fm6_track_loaded, which loads the new preset's patch), another engine drops
it (the engine's own), the HOME layer resets it, a section saves it. SLOT stays left out (PRESET loads the patches).
Image 464.9 KB (+3.0 KB; 116.7 KB free), SRAM free 12,072 B.
**Checked**: basic.txt's new FM6 block (the rows, LEVEL 98 -> 88 kept over PRESET +1 / -1, the HOME layer's K4 reset,
the section save and reload), view, screens, demo, lcd_panel_test; the device build checks ok. Shot:
app/build/host/edit-fm6op.png. No renders (the sound engine is unchanged; the edits are the patch's own bytes).
**Pending from the user:** a look at the operator rows (the emulator: an FM6 track, EDIT, SELECT down to 3/9) and a
listen; from before: the EDIT / ENV / LFO pages and edits, the gem effects (build/renders/gem_fx_all/), a try on the
device (CPU with several knobs up on all four tracks; the boot with boot_pack, the installer's region write, the splash
in FONT_M).
**Next (the user, 2026-11-25): the kits' own sounds** (Yehnah's SOUND 1..4, LEVELS) on EDIT for a DRUMS track.
**Still possible for flash if needed**: `unity_opt = "z"` (-15 KB, slower UI: the user said no CPU changes for now);
`font_pack` (-8 KB, ~6 KB SRAM); the gem icons (12.4 KB) to the resource region.
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** a reset reloads the preset under the edits left (synth_sound: a held chord cut); the HOME layer's keys
aren't lit; a reset of one knob on FX / TRACK etc. does nothing (only ALL); UNDO is forgotten when a section, song or
chain loads; a take during a song keeps no UNDO; app_backup_restored resets the music to the defaults (as a power-on).
gem_knobs.py still walks K2..K4 on the gems' own effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 464.9 KB, SRAM free 12,072 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: FLASH FREED, 572.4 -> 461.9 KB; HOST SIMULATOR ONLY)

**Done: flash freed** (the user, 2026-11-25). The image is **461.9 KB of the 581.6 KB app slot (119.6 KB free**; was
9.2 KB). Two commits:
1. fm1-base's switches (app/fm1.toml): `font_trim` (-34.2 KB, the same pixels: basic.txt's 28 shots byte-identical),
   `boot_pack` (-6.7 KB), `ble_diag = false` (-7.8 KB, 2.8 KB SRAM back: only the link layer's counters, rings, the
   console's `blell` and the radio log's "BT ll"; Bluetooth MIDI and the BLE indicator as before); app.h
   `APP_BIG_FONT FONT_M` (-9.2 KB: the splash's name and the calibration screens, FONT_L out; the user saw the splash).
2. Yehnah's read-only tables in the resource region (-55.3 KB): every engine's presets and name pools, HYBRID's and
   FMINI's factory patches, FM6's voices, VECTOR's waves, TERRAIN's terrains, PLAITS' shapers. app/res/mkres.py TABLES
   reads them from her headers as copied; app/res/yh_res.h (YH_TAB, YH_PK, YH_POOL, YH_RES_OK) is how her code reads
   them, so the image's copies go unused (GEN/chrys_res_check.h checks their sizes); the edits to copied files are in
   app/yh/UPSTREAM.md. Tables read a sample (WSEQ_WAVE, PL_FOLD*) stay in the image: no change to the CPU (the region
   is read through the same cached flash window as the code; a lookup once a block or a preset). The region missing:
   no presets but INIT, VECTOR TERRAIN PLAITS silent (Yehnah's chord-harp fallbacks; the chords stay in the image).
   **Flash layout**: the region 0x97000..0xBFFFF (41 sectors, 105 KB used: ~59 KB spare, the PIANO / BASS samples of
   DESIGN §10 fit), the store's pool moved to 0xC0000..0xDBFFF (was 0xAF000; the free 68 KB gone into it). SONG_MAGIC
   SNG2, SEC_MAGIC SEC5: a device's songs from before load as defaults (rule 7).
**Checked**: a sound hash of every preset of every engine (862, a chord held and released; the harness is a scratch
file, sdump.c after tools/renders/preset_list.c) identical before and after, and no crash with the region empty;
basic, view, screens, demo pass; the web build; device build checks ok.
**Not checked on the device**: the boot with boot_pack, the region's 105 KB written by the installer (the package
carries it), the splash in FONT_M on the panel.
**Still possible if needed**: `unity_opt = "z"` (-15 KB, but the UI and the input scan slower: the user said no CPU
changes for now); `font_pack` (-8 KB, needs ~6 KB SRAM for a glyph cache); the gem icons (12.4 KB) to the region.
**Pending from the user:** a look at the EDIT / ENV / LFO pages (the emulator) and a listen to edits; from before:
listening to the gem effects (build/renders/gem_fx_all/), a try on the device (CPU with several knobs up on all four
tracks; now also the boot and the installer's region write).
**Next (the user, 2026-11-25): FM6's operators on EDIT**, then the kits' own sounds (Yehnah's SOUND 1..4, LEVELS).
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** a reset reloads the preset under the edits left (synth_sound: a held chord cut); the HOME layer's keys
aren't lit; a reset of one knob on FX / TRACK etc. does nothing (only ALL); UNDO is forgotten when a section, song or
chain loads; a take during a song keeps no UNDO; app_backup_restored resets the music to the defaults (as a power-on).
gem_knobs.py still walks K2..K4 on the gems' own effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 461.9 KB, SRAM free 12,104 B); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass; python3 base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: EDIT, ENV AND LFO: THE SOUND'S OWN SETTINGS; HOST SIMULATOR ONLY)

**Done: Yehnah's sound-editing pages on EDIT, ENV and LFO** (the user, 2026-11-25; DESIGN.md §9.1 has the rows and
the rules). One page each, the same on all three: the lattice behind, four rows of four, SELECT moves the lit row (stops
at the ends), K1..K4 its four settings, each row's place on its left ("3/8") and its name over its cells, the lit row
outlined in the gem's colours; the rows fill the whole middle (fewer than 4 stretched; no picture band). SOUND: the engine's own settings (Yehnah's
sound_row, flattened and packed four to a row), then FILTER, VOICE, GLIDE, DRIFT; ENV: 2 rows; LFO: 11 (LFO, TARGETS,
MOD 1..4, MSEQ, its steps). Left out: the part effects, the arp, the trim, the mod wheel, MOD's dead targets / sources,
FM6's SLOT. **Edits** (app/synth/edit.c, synth.h synth_edit_*): a bit a setting over the preset, the value in the
part's own p[]; PRESET keeps them (synth_sound puts them back), another engine drops the engine's own, ENGINE CHAOS
wanders round them; a section keeps them (sec_hd_t.ed, up to 24 a track; SEC_MAGIC "SEC4": old data loads as
defaults, rule 7), applied after the presets (song.c rec_apply(h)); power-on clears them. **The HOME layer** (HOME held;
HOME acts on release now): F3 G3 A3 B3 reset K1..K4 (the lit row's, back to the preset's; on CRYSTAL the knobs to 0),
C4 the page, D4 ALL (edits and the four knobs) [my defaults for the keys]. Host checks: edits, erow, edrows, edk1..4,
hlayer, sgsect; page 60 SOUND, 70 ENV, 80 LFO. Shots: app/build/host/edit-*.png.
**Room**: image 572.4 KB (was ~555; +17.3 KB: Yehnah's row tables, names and value formatting now used, the pages'
drawing ~1.5 KB); the app slot is 581.6 KB, **9.2 KB left** (the user, on memory: "where memory is becoming an issue,
we'll need to look at other options"). SRAM free 9,272 B (8192 kept spare).
**Known gaps (new):** a reset reloads the preset under the edits left (synth_sound: what sounds lets go, fading: a
held chord cut); FM6's operators and SLOT, a kit's own sounds (Yehnah's SOUND 1..4, LEVELS): the next step, agreed
later; the HOME layer's keys aren't lit; a reset of one knob on FX / TRACK etc. does nothing (only ALL).
**Pending from the user:** a look at the pages (the emulator) and a listen to edits; then FM6's operators and the
kits' sounds; from before: listening to the gem effects (build/renders/gem_fx_all/, tools/renders/gem_fx_all.py OUT),
a try on the device (CPU with several knobs up on all four tracks).
**Next (the user, 2026-11-25): free up flash.** The image is 572.4 KB of the 581.6 KB app slot (9.2 KB left;
app/build/sizes.json). Find what's big (llvm-nm -S --size-sort app/build/chrysalith.elf: the emsdk's
~/emsdk/upstream/bin/llvm-nm; the merged globals are mostly Yehnah's tables), what CHRYSALITH never uses (engines'
code paths and tables for Yehnah features not run here: the part effects, the arp, the slicer, the editor's wire,
motion, harp sets), and what could move to the resource region (as the SMPL samples did: app/res/mkres.py, 49 KB now;
presets already live there). Propose the cuts with their sizes before making them (changes to app/yh/ files go in
UPSTREAM.md); the sound must stay the same (host dumps / renders to compare). Then FM6's operators on EDIT.
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** UNDO is forgotten when a section, song or chain loads; a take during a song keeps no UNDO;
app_backup_restored resets the music to the defaults (as a power-on). gem_knobs.py still walks K2..K4 on the gems' own
effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 572.4 KB, SRAM free 9,272 B); ./build.sh --host then basic.txt (new at its
end: ENV's ATK kept through a preset change, SOUND's rows, LFO's 11, the HOME layer's F3 reset, a section save, RESET
ALL, the section back with its edit), view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py.
base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000)
and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: THE GEMS AS LENSES: ANY EFFECT ON ANY KNOB, A CHARACTER FROM THE GEM; HOST SIMULATOR ONLY)

**Done: the gems as lenses** (the user, 2026-11-25; DESIGN.md §1.3b, which has the table and the agreed rules). K1
LATTICE unchanged. K2 AGE, K3 IMPURITY, K4 HEAT each take any effect of one list (crystal.c CR_FX, 36: the 24 the
gems had, PITCH WOBBLE CHORUS AUTO-PAN LOW-PASS OVERDRIVE PHASER, and the aids NOTE REPEATS .. LOOSE TIMING); a gem
picked loads its own three (cr_crystal_t.fx, as before); the same effect may stack on two or three knobs (the user:
"try it"). **The FX button's page** (new, S_FX / PG_FX): K1 GEM, K2..K4 the effects, a detent each [my default; the
user said go with my picks]. Choosing an effect sets the track's picked bit (a preset no longer changes the gem).
**One heavy effect a track** (RESONATOR, SHIMMER with PLAY OF COLOUR, GRANULAR, FREEZE: the one 8 KB ring): the knob
scrolls onto a second one, it shows greyed (FX page and CRYSTAL page) and says "HEAVY FX ON K3 IMPURITY / PICK
ANOTHER"; it adds nothing (cr_grey, settings fxown: the knob that took the buffer first; cr_heavy_owner). **The
shaping** (layers.c lay_shape / ly_shape, a block of 32 samples): each knob's routes (synth_layer_shape: w, x, the
gem) and the track's notes (ly_note from synth_render's events), the playhead (ly_bar, free clock when stopped), the
level; 24 shapers (8 gems x AGE time / IMPURITY where+flaws / HEAT how it reacts), each the amount only (the band,
stereo and tone forms left for later, §1.3b); the shaping grows with the knob. The aids take the knob but no shaping.
settings_t: fx[NT][3], fxown[NT] (SET_MAGIC "CRYI", SEC_MAGIC "SEC3": old data loads as defaults, rule 7).
**Room**: image 536.6 KB (was 533.4), SRAM free 10,488 B (was 11,416).

**Done after (same day): the charts** (tools/renders/gem_fx_charts.py, host-only CHRYS_SHAPE_LOG / CHRYS_SHAPE_OFF)
found boosts past the knob clamped away at full (BISMUTH IMPURITY, TOURMALINE HEAT did nothing); fixed: the knob is
the peak, the gem dips below it; pitch, velocity, level read against the part's own range; OBSIDIAN strengthened.
Flagged after: DELAY: BISMUTH IMPURITY (0.9 dB), STIBNITE HEAT and OPAL HEAT (they act on knob moves, so the bar at
127 shows little); BITCRUSH: the AGE shapes correlate (> 0.9) on the demo lead (they all key off its notes).
**Done after (same day): the character** (DESIGN §1.3c, the user's: any effect on any knob, rule-based character
per gem and knob). The renders "all sound like slightly different variations of a delay": the shaping moved only the
amount. Now each gem has properties (cr_crystal_t: bright, wide, grit, heavy, unstable, wkind) and cr_character gives
each knob's effect a character from them (AGE: time from the system; IMPURITY: tone, width, grit; HEAT: feedback,
wobble of the gem's kind), blended in layers.c (lay_chr, lay_wob). First three: DELAY (echo time, the repeats' tone
and width, feedback, the time bending), BITCRUSH (sample held, smoothing, bits jumping, crackle), CHORUS (speed,
depth, width, wandering). Rendered v3 (gem_fx.py; gem_fx_charts.py now with brightness and width). SRAM free 9,768 B
(8192 kept spare: tight). The other 33 effects take no character yet.
**Done after (same day): the character on every effect** (the user: "the right approach, work it for all FX";
DESIGN §1.3c's table, effect by effect). layers.c: lay_c1 (one value of one layer), lay_pulse (AGE's pulse on the
gem's grid for effects with no time of their own), the macros LCH / LWV / LPU / LTN in lay_block; ly_c_dust,
ly_phaser, ly_c_fuzz, ly_c_ring, ly_shim, ly_grains, ly_freeze take their character as arguments; GLITCH and TAPE
STOP through ly_t (gl_*, ts_*); ENGINE CHAOS through lsh (cx_*, synth.c syn_chaos); the aids in app.c (aid_ch).
Image 550.9 KB (+11.6: lay_c1 noinline, inlined it was +30), SRAM free 9,560 B (8192 kept spare). The user, on memory:
"where memory is becoming an issue, we'll need to look at other options for freeing that up". tools/renders/
gem_fx_all.py renders every effect (shaped and plain), a tour WAV per effect and overview.html.
**Done after (same day): tuning by the overview** (gem_fx_all.py: every effect shaped and plain, the note effects
on CHORDS, each gem against its own plain render, a timing measure, the knob up 250 ms before the bar; in parallel,
~6 min). BISMUTH grittier, IMPURITY's grit wider; LOW-PASS, PHASER, OVERDRIVE stronger; the note effects' handles
(HARMONY AGE the system's interval, HEAT fuller; VOICING dark / bright paths, HEAT a voicing a chord by the dice;
STRUM AGE the grid's spread, HEAT up or down by the dice; NOTE REPEATS AGE the grid doubled, HEAT later; NOTE
LENGTH, LOOSE TIMING, PITCH DRIFT); STIBNITE 75 and BLACK OPAL 85 unstable, their HEAT moving held still too.
Likely subtle: 187 of 864 (from 264). Left by design: HARMONY's and VOICING's AGE on CHORDS (VOICING: none).
**Done after (same day): nothing without the gem** (the user: "there shouldn't be anything that doesn't have an
effect"). Every effect x knob x role now changes with the gem: 0 of 1,032 cells unchanged (the 36 effects on LEAD or
CHORDS, HARMONY VOICING STRUM on LEAD, the drum aids on DRUMS). Added: VOICING AGE (the system's voicing / interval),
NOTE SCATTER IMPURITY (the spray down or up) and AGE (spacing), DRUMS' aids (AGE the grid's steps, IMPURITY the
lanes, HEAT hot), the mono octaver's character, STRUM on BASS / LEAD through LOOSE TIMING (aid_chm), HARMONY CHORDS
HEAT by the dice, NOTE REPEATS IMPURITY patterns and HEAT skew, NOTE LENGTH free time and tone bands, TAPE STOP's
stillness; BLACK OPAL bright 70. FREEZE waits for a sound near its recent peak (it held silence on plucks). Render
bugs fixed: CHRYS_SHAPE_OFF now removes the character too (ly_plain; the plain renders kept it), the drums get a
beat recorded (gem_fx.py drum_beat), FREEZE and the note effects on CHORDS (CHORD_FX).
**Pending from the user:** listening (the overview, the tours: build/renders/gem_fx_all/, regenerate with
tools/renders/gem_fx_all.py OUT, ~6 min), then the rules tuned where they fall flat; a try on the device (CPU with
several knobs up on all four tracks; SRAM free 9,448 B, 1,256 above the spare).
**Next (the user, 2026-11-25): port Yehnah's sound-editing pages** (Yehnah's EDIT, ENV and LFO: MANUAL §11 and its
EDIT pages, ~/fm1/yehnah) onto CHRYSALITH's free EDIT, ENV and LFO buttons, so each engine's own parameters can be
tweaked from its preset (DESIGN §9.1 already names EDIT for this). Read Yehnah's pages and code first, then propose
how they fit (the lattice look, what saves with a section, how a gem's character sits on top) before building. (tools/renders/gem_fx.py: DELAY and BITCRUSH on every gem's three
knobs, LEAD's FM KALIMBA over the demo loop; sent, 2026-11-25): which gems' shapes work, which are too subtle or too
much (the shapers' numbers are first guesses in ly_shape). Then maybe: the band / stereo / tone forms (lustre,
pleochroism, swallowtail as L/R, iridescence as the tone); shaping the aids; a listen on the device (CPU: the glide
now runs every block while a knob is up). Still pending from before: the keys' lights, the song on the device.
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** UNDO is forgotten when a section, song or chain loads; a take during a song keeps no UNDO;
app_backup_restored resets the music to the defaults (as a power-on). gem_knobs.py still walks K2..K4 on the gems' own
effects (fine: they are the defaults).

**Tests:** ./build.sh (checks ok, image 536.6 KB, SRAM free 10,488 B); ./build.sh --host then basic.txt (new: the FX
page, TOURMALINE's three, SHIMMER then FREEZE greyed (grey 4, layer13 0), PLAY OF COLOUR sharing the shimmer's;
host expects fx2..fx4, grey; page 50 is FX), view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py.
base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000)
and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-25, latest: THE GEN PAGE REMOVED; POWER-ON STARTS FROM THE DEFAULTS; HOST SIMULATOR ONLY)

**Done: GEN removed** (the user, 2026-11-25: they don't like it in its current form). Gone: app/crystal/gen.c, gen.h,
app/jiant/ (JIANT's tables), app/res/gen_genres.txt and gen_sounds.txt (mkres.py now packs SMPL's samples alone: 7
blobs, 49 KB), tools/renders/gen.py; app.c's piece, form, RETRY and gen UNDO; the GEN page (SEQ is free again, as FX
ENV LFO EDIT); COMMIT on SAVE > PROJECT; the GEN chord set (synth_chord_gen_set / user_put / shape / key_sets);
seq_put, seq_splice, seq_undo_n, SQ_VOI; the host's gen commands (app_host_cmd and APP_HOST_CMD gone). The songs stay
whole: projects, sections A-E, ARRANGE, TRIM, the REC layer's sections, quick chains, SONG REC. seq_hook_bar now lives
in song.c (it only answers the song). DESIGN §6 marked RETIRED (kept as the record; the code is in c3b4119).
**Done: power-on from the defaults** (Yehnah's way, as its RESTORE LAST OFF; the option is gone from GLO MENU). Only
the instrument's own settings are kept: app.c globals_t (GLO_MAGIC "GLG1" in OBJ_SETTINGS: Bluetooth off, click,
count-in, REC mode, FOLLOW, LEDS, MASTER), saved once stopped and quiet 1.5 s (SAVE lit till then; music changes no
longer write the flash). The music (tracks, sounds, crystals, controls, arps, set, tempo, space, patterns) is
settings_defaults at every boot: a section loaded brings it back. OBJ_LIVE stays for the music kept while a song or
preview plays (packed through song.c's own live_buf, 768 B). SET_MAGIC unchanged (sections carry settings_t: SEC_MAGIC
now "SEC2"; old sections read as empty: no saved-data compatibility yet, rule 7).
**Room**: image 533.4 KB (was 572.2: 39 KB back), SRAM free 11,416 B (was 9,156).

**Pending from the user:** a listen on the device (the keys' lights; the song: section changes on the bar, the 60 ms
early settings; power-on now empty). **Next (the user, 2026-11-25): a discussion of the crystals and their
roles** (DESIGN §1.3, §1.4, §3; app/crystal/crystal.c). The user finds them limiting: K2-K4 should work as K1 does (any
effect on any crystal, the same list everywhere), and the crystal should decide HOW those effects change the sound,
drawn from its properties (crystal system, habit, lustre, colour, cleavage ..: not realistic, just interesting).
Ideas first, nothing built until the user picks. (The key / note placements were done in another session.)
**Backlog**: the song's left-outs (names, scenes, RECALL, the USB backup of projects); the device (update + region;
timing a section's load and settings before its bar). Whether to bring generation back in another form is the user's.
**Known gaps:** UNDO is forgotten when a section, song or chain loads (the stage is UNDO's buffer); a take during a
song keeps no UNDO; app_backup_restored resets the music to the defaults (as a power-on).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 533.4 KB, SRAM free 11,416 B);
./build.sh --host then basic.txt (its GEN sections gone; the song section now saves A-D by hand (B at 124 BPM with a
chord), arranges A x2 B x2, TRIM, plays it to its END STOP, then the REC layer, chains, SONG REC, and a reboot: LEDS
kept, the music its defaults, B loaded back), view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py.
base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000)
and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE SONG SYSTEM, PROJECTS SECTIONS ARRANGEMENT; HOST SIMULATOR ONLY)

**Done: songs** (the user, 2026-11-24; DESIGN.md §4.1, app/song/song.c, after Yehnah's songs). The user chose stored
sections (Yehnah's way) over regenerating, so GEN songs and their own ideas live side by side: **4 projects x 5
sections (A-E)**, each section the music's settings and its four patterns (packed, seq_pack: 6 B an event); an
arrangement of 16 rows (section, 1-64 bars, per-track TRIM cuts, END STOP x2..x8 LOOP). **SAVE** opens PROJECT
(K3 LOAD / CLEAR / ERASE, K4 SAVE / COMMIT, turned then OCT+; PLAY previews), ARRANGE (Yehnah's: SECT TIMES ROW,
OCT+ inserts, TIMES below x1 deletes, END) and TRIM. **COMMIT** writes the GEN piece in: its sections into A.., the
form's rows the arrangement, mutes and NUCLEATE's entries as cuts. **REC layer**: C#4..A#4 sections A-E (next bar;
several in one hold: a quick chain), B4 LOOP / SONG, C5 SONG REC. A section's settings go in up to 60 ms before its bar,
its patterns on the bar (seq_hook_bar now answers SQ_BAR_TOP / SQ_BAR_STOP). **Saving changed**: SAVE no longer saves
the settings; they save themselves once stopped 1.5 s (SAVE lit till then). **GLO MENU > RESTORE LAST** (ON by
default, a guess: Yehnah's is OFF) brings back the music and patterns at power-on, so a GEN piece's form no longer
sleeps after a reboot. Flash written only while stopped. Also in this commit: the previous session's uncommitted keys'
layouts and lights and GLO MENU work (below, archived), which shared the files.
**Store**: fm1-base's pool (APP_STORE_POOL, 28 sectors at 0xAF000): OBJ_SONGS, OBJ_LIVE + OBJ_LIVE0..3 (the music kept,
a track an object, packed through gen_out), OBJ_SEC0.. (20). The resource region cut to 24 sectors (60 KB used): the
installer must write it again after this update. Records stay under 3,584 B (the update loader's "AT" at 0xF06).
**RAM**: the stage shares UNDO's buffer (seq_scratch; seq_undo_lend while a section waits): SRAM free 9,156 B (8,192
kept spare). **Code +15.7 KB**: image 572.2 KB of 581.5 KB, 9.3 KB left: the next features need to watch it.
**Correction told to the user**: the "10.5 KB SRAM free" before already included the 8 KB kept spare (2.3 KB of room).

**Pending from the user:** the sounds pass's and genres pass's verdicts (~/fm1/renders/gen-sounds/, gen-genres/); a
listen on the device (the keys' lights, the song: section changes on the bar, the 60 ms early settings). **Next (the
user, 2026-11-24): the key / note placements for the track roles** (the user gives the specifics in that session).
**Backlog**: RANDOM and EXPLORE (HANDOFF-ARCHIVE.md's last Start here has what porting each takes); JIANT's DM_ALT /
CS_ALT; the song's left-outs (names, scenes, RECALL, the USB backup of projects); thinning by the notes' priorities;
JIANT's punch-in stutter, the break's octave-up last bar; the device (update + region; timing a section's making, the
SETS search, a piece on OCT+, and a section's load and settings before its bar).
**Known gaps:** UNDO is forgotten when a section, song or chain loads (the stage is UNDO's buffer); a take during a
song keeps no UNDO; SONG REC needs a section playing (a GEN piece not committed is none); COMMIT keeps the project's
other sections (only A.. as many as the form uses are written); the form's other gaps as before (sections mute rather
than thin; EXPLORE and JIANT's rootless pads not ported; a seed lands the same place in each list).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 572.2 KB, SRAM free 9,156 B);
./build.sh --host then basic.txt (a song section at its end: COMMIT, the song played, a section saved, live jumps, a
quick chain, ARRANGE, TRIM, SONG REC, RESTORE LAST on and off over reboots), view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py. base's lcd.c and input edits stay uncommitted in the submodule. Every commit refreshes the
emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE KEYS' LAYOUTS AND LIGHTS, YEHNAH'S LEDS, GLO MENU; HOST SIMULATOR ONLY)

**Done: the keys' layouts and lights** (the user, 2026-11-24; DESIGN.md §2.1a, §2.2's WHITE). BASS / LEAD WHITE: the
left 8 white keys tier 1, the right 8 tiers 1 and 2, the black keys tier 3 (each from the base note; the black keys
three octaves at most), lit / mid / glow by tier (crystal/tiers.c cr_keymap). CHORDS: Yehnah's harp_leds ported
(ui/play.c harp_lights: the plate's wave, LATCH, the bends, the sequencer's chord as held; app.c hk_trk_*). DRUMS:
playable keys lit, the rest dark. The lights composed as Yehnah's ui_leds (play.c lights). **GLO > MENU** (GLO's third
page): K1 the row, K2 the value (K3 K4 the next rows): LEDS 0 .. 5 (settings leds_dn, 5 the default), TEMPO, SWING,
CLICK, COUNT-IN; the user means MENU to take most of GLO's (not moved yet). **fm1-base edited** (uncommitted in the
submodule, beside the lcd.c edits): bsp/boards/fm1/fm1_input.h (Yehnah's dim levels 0 .. 5, fm1_led_hi, the mid level's
columns taking turns; tests/dim_test.c checks them), device/plat_fm1.c and host (plat_glow_level, plat_lights_hi,
plat_lights_breath; expect glow_level), web/emu. basic.txt: the new key maps, the lights, MENU. Not yet seen on the
device; the MENU page is the four cards, not a drawn list.

**Earlier the same day: the genres pass.**

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page, 43 genres, SETS or MODE harmony with everything aligned to the chords' source, RETRY / CLEAR a track.
**Steps 1 to 7 done**, then the sounds pass and the genres pass (HANDOFF-ARCHIVE.md's first sections). The region not
yet on the device (the installer must write it after the update: SMPL kits and the GEN tables missing until then; the
page then says NO TABLES: UPDATE). **The gems and the controls are the player's**: a piece picks only instrument and
preset, the preset's own gem, every control at 0.

**Done: the genres pass** (DESIGN.md §6.2's and §6.5's last notes). JIANT's method kept, the data ours, as the sounds
pass: **app/res/gen_genres.txt** holds a GENRE line a genre (bpm, swing, scales, prog, bars, harmony, form; a comment
where it differs from JIANT's, and why), our progressions (PR_ lines: ROYAL SOULDESC JUSTUS WATCH CREEP CANON, after
JIANT's 33: GEN_PR_N 39) and the forms' orders (FORM lines: 8 PARTS, 8 CLUB, 6 ARC, each row's bars written, no die
doubling or halving them). mkres.py gen_genres_read packs them over JIANT's rows (GEN_PROG, GEN_GENRE, and a new blob
GEN_FORM); gen.c gen_form reads GEN_FORM. Changed: the progressions of TRANCE SYNTH POP DARKWAVE INDIE SHOEGAZE DISCO
BOOM BAP NEO CLASSIC BROKEN (each checked to be picked: a mode that makes a chord diminished falls to the next one);
HARD TECHNO 140-155, DETROIT 120-130, DISCO 112-124 BPM; swing up in HOUSE FUNK BOOM BAP UK GARAGE JAZZ; BREAKS's
form CLUB. basic.txt's FORM tests moved to seeds that give the shapes they check (HOUSE seed 5, the waits for the new
bars). Renders: tools/renders/gen.py OUTDIR 0 genres (new: the changed genres back to back, cues.txt) and the form
mode (BREAKS added), in ~/fm1/renders/gen-genres/ (sent; the WAVs over 30 MB reach the desktop app only).

**Pending from the user:** the sounds pass's verdict (~/fm1/renders/gen-sounds/), the genres pass's
(~/fm1/renders/gen-genres/: genres-1-progressions, genres-2-feel, form-*), and a listen on the device. **Next (the user, 2026-11-24): the
key / note placements for the track roles** (where each role's notes sit: the user gives the specifics in that session).
**Backlog** (the user, 2026-11-24; looked at, nothing done):
- **RANDOM** (JIANT gen.c ~2316, gen_make): a genre from the seed; 45 % a hybrid (drums of B, bass of C, chords / arp /
  lead / space each B's or the base's on a coin, tempo and swing averaged, a name "EBM+JAZZ"). Cheap here: our GENR
  record is ggenre_t field for field (mkres.py REC), so a hybrid is a GENR_SIZE record in RAM that ggenre() returns;
  the piece (set.gen) must keep what was drawn (base, B, C, the coins), not "RANDOM", so RETRY, the form and a reboot
  agree (each track's part is made alone from its own stream). Not in DESIGN §6.1's knob yet (EXPLORE, RANDOM, 43?).
- **EXPLORE** (JIANT gen.c 1811-2010; its tables already in app/jiant/gen_tables.c:587, unused): gx_genre's field
  throws (as wild as COMPLEX) map onto the record the same way; gx_prog's non-functional progressions feed the plan
  (check §6.3's rule for the out-of-key ones). What needs our features or breaks our rules: per-track DIV, PLAYHEADS,
  MUTATE, step components (none of ours), any engine on any role (a piece picks only instrument and preset), the CPU
  budget (to measure again on ours). Per-track odd loop lengths fit (seq_set_steps). Plan its scope first.
- JIANT's per-genre neighbours for drums and chord play (DM_ALT, CS_ALT): only SR_ALT is ported (gen.c gen_sound).
Then, the user's choice among: what the verdicts say; the notes' priorities (sections thin rather than mute);
JIANT's punch-in stutter, the break's octave-up last bar; the device (update + region, timing the SETS search and a
section's making).
**Known gaps:** after a reboot the form sleeps until a new piece (patterns are not kept yet); UNDO after a take or a
CLEAR inside a form still makes those tracks the player's (by design: they are); the notes' priorities (§6.4) not kept,
so sections mute rather than thin; JIANT's punch-in stutter into the drop, the break's octave-up last bar and the drums
kept from the section before not ported; EXPLORE and JIANT's rootless pads not ported; JIANT's per-sound tweaks not
taken; the texture recipes unused; a seed lands the same place in each list for every genre (the forms' orders excepted:
their hash takes the genre); every C of PARTS lifts where the genre lifts, not only the last. The SETS search's and a
section's making time on the device not measured; a piece's making time on OCT+ not measured either.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 556.6 KB of the 581.5 KB
slot, SRAM free 10.5 KB); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py. tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 7, THE GEN PAGE, DONE IN THE HOST SIMULATOR; THE SOUNDS' VERDICT PENDING)

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page, 43 genres, SETS or MODE harmony with everything aligned to the chords' source, RETRY / CLEAR a track.
**Steps 1 to 7 done** (HANDOFF-ARCHIVE.md's first sections: the sounds pass the newest before this). The region not
yet on the device (the installer must write it after the update: SMPL kits and the GEN tables missing until then; the
page then says NO TABLES: UPDATE). **The gems and the controls are the player's**: a piece picks only instrument and
preset, the preset's own gem, every control at 0.

**Done: step 7, the GEN page** (DESIGN.md §6.1's "Built" note has it all). SEQ opens it; SELECT walks GEN (GENRE SEED
ENERGY FORM), PARTS (DRUMS BASS CHORDS LEAD), STYLE (COMPLEX SWING HUMAN HARMONY), CRYSTAL's cards over the lattice.
The page's knobs are its own (settings_t.genk, genk_seed; SET_MAGIC CRYH): OCT+ copies them into the piece's
(set.gen, which the form and RETRY use: turning a knob mid-piece no longer leaks into the next section) and makes it;
the same knobs again: a new seed first. OCT- on release: RETRY the selected track (works without a piece too). UNDO
(REC layer A3) now swaps back the piece's sounds, set, ROOT, GEN set, tempo, swing, the tracks' seeds and the form's
state with the patterns (app.c gen_undo_t; seq.c seq_undo_n tells whether the sequencer's last snapshot is the
piece's). gen_opts_t has SWING (gen_swing: AUTO the genre's). Over the cards: the form's rows as a strip with the
playhead; the piece and OCT+'s action (MAKE / NEW SEED). Choices left open by §6.1 are [guess]: the buttons (OCT-
RETRY, CLEAR via the REC layer), LEAD also setting the arp's amount, the knobs' steps, the page names PARTS and STYLE.
**Host:** the host's gen and genknob now set the page's knobs (gen copies them, as OCT+); genknob swing; expects piece
pgenre kgenre kseed kform kmade tseed preset; basic.txt's last section drives the page by its buttons and shoots
gen-page.png gen-parts.png gen-style.png gen-playing.png (app/build/host).
**Not done:** not on the device (needs the update and the region); EXPLORE not ported (GENRE starts at HOUSE).

**Pending from the user:** the sounds pass's verdict (~/fm1/renders/gen-sounds/, seed 10: which genres' sounds are
wrong, which presets never fit) and a listen on the device. **Then, the user's choice (2026-11-24): the same kind of
pass over the genres' other data: progressions, tempos, forms** (our own thought over JIANT's rows, as the sounds pass:
DESIGN.md §6.4's last note shows the method: app/res/gen_sounds.txt, mkres.py gen_sounds_read; renders by
tools/renders/gen.py).
**Known gaps:** after a reboot the form sleeps until a new piece (patterns are not kept yet); UNDO after a take or a
CLEAR inside a form still makes those tracks the player's (by design: they are); the notes' priorities (§6.4) not kept,
so sections mute rather than thin; JIANT's punch-in stutter into the drop, the break's octave-up last bar and the drums
kept from the section before not ported; EXPLORE and JIANT's rootless pads not ported; JIANT's per-sound tweaks not
taken; the texture recipes unused; a seed lands the same place in each list for every genre. The SETS search's and a
section's making time on the device not measured (a section is made twice at a boundary, in the main loop, and must
land within half a pass); a piece's making time on OCT+ not measured either.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 556.7 KB of the 581.5 KB
slot (the generator now linked: the page calls it), SRAM free 10.5 KB); ./build.sh --host then basic.txt, view.txt,
screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/build.sh fails to link (old). base's lcd.c edits
stay uncommitted in the submodule. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE SOUNDS PASS, DONE IN THE HOST SIMULATOR; RENDERS SENT, VERDICT PENDING)

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Steps 1 to 6 done (HANDOFF-ARCHIVE.md's
first sections; step 6, FORM, the newest); the region not yet on the device (the installer must write it after the
update: SMPL kits silent until then). **The gems and the controls are the player's** (the user, 2026-11-24): the
generator picks only the instrument and preset, the preset's own gem, every control at 0.

**Done: the sounds pass** (the user's choice: our own thought, JIANT's method kept; DESIGN.md §6.4's last note).
app/res/gen_sounds.txt is now the whole of it: JIANT's 28 recipes relisted, **17 of our own** (808 UPRIGHT FUNKBASS
CELLO PIANO CLAV SKANK HOUSEKEYS SUPERSAW NYLON HARP GTRLEAD HORN REED FLUTE SOLO ACIDLEAD) and **7 kits of our own**
(TRAP 80S ROCK JAZZ LOFI DEEP CINE), numbered after JIANT's; **ALT** lines (every recipe's two neighbours for the 30%
throw: a cousin in the same role; "SR_X, SR_X": no throw but itself); **GENRE** lines (each of the 43: its kit and its
BASS CHORDS ARP LEAD recipes, a comment saying what changed from JIANT's and why). mkres.py (gen_sounds_read) packs
the GENRE lines into the genre records over JIANT's snd, and errors on a genre missing, an unknown name, a recipe
without ALT or over 10 presets. gen.c gen_sound: a preset another track plays now weighs 0 (was 1; none left: the
likeliest): 430 pieces swept (43 genres x 10 seeds), none with a preset twice. The main changes: bands (POST PUNK
TRIBAL PUNK MOTORIK INDIE SHOEGAZE POST ROCK) a rock kit, chorus guitars and a guitar lead; FUNK the clavinet, slap
bass, guitar chops, horns; JAZZ BOSSA the upright, piano / nylon guitar, sax / flute, a jazz kit; DUB STEPPERS the
skank, a melodica-like reed / horns; TRAP the 808 and the trap bell; DUBSTEP the wobble; TECHNO TRANCE ITALO
DARKWAVE ELECTRO a sequenced bass (not a reese), TRANCE a supersaw; NEO CLASSIC IMPRESSION SOUNDTRACK piano, cellos,
harp, flute, a solo violin or wind; HOUSE the organ and the piano stab; drum boxes (KIT_80S) for the 80s synth genres.
**Host:** `presets` lists every instrument's presets (INST:NAME a line: the names gen_sounds.txt may use). basic.txt's
step 5 check now expects HOUSE seed 1's STAB CHORD with its gem PYRITE.
**Renders:** `tools/renders/gen.py OUTDIR SEED sounds`: every genre's piece once through (four bars, FORM LOOP), a WAV
a family (house-techno, synth-electro, bands, funk-hiphop-bass, dub-jazz-world, ambient-score-idm), OUTDIR/cues.txt
each genre's start time and its four presets. ~/fm1/renders/gen-sounds/, **seed 10** (chosen because no track takes
a neighbour on it: the genres' own recipes; seed 1 throws the bass on every genre). Sent to the user; **verdict
pending**: which genres' sounds are wrong, and which presets in a recipe never fit (move them down or out).

**Next, the user's choice (2026-11-24): step 7, the GEN page** (DESIGN.md §12 step 9; the sounds' verdict may still
come in and is folded in when it does; the genre rows' other data (progressions, tempos, forms) after; then the device runs it:
until then the code is mostly not linked; the SETS search's and a section's making time on the device not measured: a
section is made twice at a boundary, in the main loop, and must land within half a pass).
**Known gaps:** UNDO brings back the patterns, not the sounds, set / ROOT / GEN set a piece changed (step 7); UNDO or
CLEAR during a form makes the tracks the player's (the form then only mutes them); after a reboot the form sleeps
until a new piece (patterns are not kept yet); the notes' priorities (§6.4) not kept, so sections mute rather than
thin; JIANT's punch-in stutter into the drop, the break's octave-up last bar and the drums kept from the section
before not ported; EXPLORE and JIANT's rootless pads not ported; JIANT's per-sound tweaks not taken; the texture
recipes (NOISE TEXTURE) unused (four tracks); a seed lands the same place in each list for every genre (the throw and
the pick come from the track's seed alone), so one seed's renders show the same kind of pick across genres.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 521.7 KB, SRAM free 12.2 KB);
./build.sh --host then basic.txt, view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/
build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 6, FORM, DONE IN THE HOST SIMULATOR (NO PAGE YET))

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Steps 1 to 6 done (1 to 5:
HANDOFF-ARCHIVE.md's first sections); the region not yet on the device (the installer must write it after the update:
SMPL kits silent until then).
**The user's decision (2026-11-24): the gems and the controls are the player's.** The generator picks only the
instrument and preset: the preset's own gem, every control at 0, nothing moved by a section (K1..K4 are for the
player to add). Step 5's gem choice, home values and arc are removed (gen.c ggem / gcontrols / gen_sec_arc, app.c
ctl_on / set.arc; SET_MAGIC "CRYG": settings reset). Step 5's renders (~/fm1/renders/gen-step5/) predate this.
**Next, the user's choice (2026-11-24): a pass over the sound recipes, our own thought, not JIANT's taken as is.**
JIANT's 28 recipes and 8 kits (gen_tables.c RECIPE, SR_ALT; each genre's GENR_SND) are one author's hand-written
judgement. Go through the 43 genres, say what each one's bass, chords, lead and kit should sound like and why, and
pick from our presets (app/res/gen_sounds.txt and, where a genre's recipe itself is wrong for us, our own genre-to-sound
table); keep JIANT's methods. Renders for the user to judge. Later, the genre rows' other data (progressions, tempos,
forms) the same way, a family at a time. Comparison renders of the gem change: ~/fm1/renders/gen-compare/.

**Done: step 6, FORM** (DESIGN.md §6.5's "as built" note has the sections). gen.h / gen.c: FORM LOOP PARTS CLUB ARC, or
**AUTO (the default: the genre's, JIANT's table)**; **gen_form** the rows (a section, its bars, a multiple of the
pattern's four) from the seed, genre and form (JIANT's gform_order; ARC's orders ours: MELT or NUCLEATE first, ANNEAL
last); **gen_section** what a section mutes (by part), whether the parts enter one by one (NUCLEATE), the knobs it moves
(gen_opts_t's new fill / rot / dplus, COMPLEX), its lift (2 on PARTS' C where the genre has HX_LIFT), CHORDS held
(gen_hold: one chord struck softly each bar, MELT the first, ANNEAL the last); hm_rot (JIANT's gsec_rot: on the predominant). mkres.py exports FM_* and HX_LIFT.
seq: **seq_splice** (a pattern replaced without cutting what sounds; now: only where the playhead has passed),
**seq_pos**, **seq_hook_bar** (each bar's start, audio interrupt, before its events).
app.c: the knobs now live in the settings (**set.gen**, `#define gp`; set.piece the piece's seed; SET_MAGIC "CRYF":
settings reset). **gen_ctx** (the section's knobs, gen_root: the key the part is made in), the plan and kick handed
from the section's own chords and drums (gx_plan, gx_kick), not the patterns playing. **form_tick** (each frame, from
crystal_tick): stopped, the first row's parts; in the second half of a row's last pass the next section spliced in
(GP_NOW), whole once its row starts (GP_ALL); no 4 KB second buffer (SRAM free unchanged). **seq_hook_bar** sets the
section's mutes (form_mute: seq_hook_on plays nothing of a muted track) and the lift (set.root moved by the
difference; the scale follows in the main loop) on the bar. A track whose pattern is not as the generator left it
(pat_sig vs gen_sig) is the player's: only muted; none left, the form sleeps. A section's harmony is matched into the
piece's set (gen_harmony_sec: the set and GEN set never change mid-piece); the set search (gen_harmony_now) only on a
new piece or RETRY of the harmony track. RETRY makes the part as the section playing has it.
**Host:** `genknob form N`, `genform` (rows, live section, mutes, lift, ROOT, row); expect `formrows formlive formrow
formmute formlift evsT`; `gensnd` prints each track's sound, gem and controls. basic.txt's GEN step 6 section (CLUB's INTRO/DROP, a player's track kept, PARTS' lift
and break, ARC's MELT and NUCLEATE). Sweep: 43 genres x 2 seeds x 4 forms, every row a whole number of patterns.
**Renders:** `tools/renders/gen.py OUTDIR SEED form` (each piece once through its whole form; OUTDIR/rows.txt lists
the rows): ~/fm1/renders/gen-step6/ (HOUSE CLUB, SYNTH POP PARTS with the lift, DUB TECHNO ARC, D&B CLUB, DISCO PARTS,
AMBIENT ARC, seed 1), sent to the user; re-rendered without the gems' moves; verdict pending (the sections, how much each changes, MELT's cloud).
The older mode now pins FORM LOOP.

**Then (DESIGN.md §12 step 9):** 7. The GEN page (then the device runs it: until then the code is mostly not linked;
the SETS search's and a section's making time on the device not measured: a section is made twice at a boundary, in
the main loop, and must land within half a pass).
**Known gaps:** UNDO brings back the patterns, not the sounds, set / ROOT / GEN set a piece changed
(step 7); UNDO or CLEAR during a form makes the tracks the player's (the form then only mutes them); after a reboot the form sleeps until a new piece (patterns are not kept yet); the notes'
priorities (§6.4) not kept, so sections mute rather than thin; JIANT's punch-in stutter into the drop, the break's
octave-up last bar and the drums kept from the section before not ported; EXPLORE and JIANT's rootless pads not
ported; JIANT's per-sound tweaks not taken; the texture recipe unused (four tracks).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 521.7 KB, SRAM free 12.2 KB);
./build.sh --host then basic.txt, view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/
build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 5, THE SOUNDS AND THE CONTROLS' ARC, DONE IN THE HOST SIMULATOR (NO PAGE YET))

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Steps 1 to 5 done (1 the resource region,
2 DRUMS BASS, 3 CHORDS, 4 LEAD and the arp: HANDOFF-ARCHIVE.md's first sections); the region not yet on the device
(the installer must write it after the update: SMPL kits silent until then).

**Done: step 5, the sounds and the controls' arc** (DESIGN.md §6.4's note). JIANT's preset words name its own presets,
not ours, so **app/res/gen_sounds.txt** (CHRYSALITH's) lists each of its 28 recipes (SR_*) and 8 kits (KIT_*) as our
presets, INSTRUMENT:PRESET, the likeliest first; mkres.py packs it with JIANT's SR_ALT (GEN_SOUND). app/crystal/gen.c
**gen_sound** (the track's SOUND stream): the genre's recipe for the part (snd[]: the kit, bass, chords, arp, lead), a
neighbour 30 % of throws (SR_ALT, as JIANT); a preset by weight (3 3 2 2 1 ..; one another track took 1; FM6 on one
track at most); **the gem** (ggem): a gritty kit PYRITE (drums OBSIDIAN), wet >= 60 SELENITE (chords BLACK OPAL where
wet >= 75 or an ARC), HUMAN >= 50 TOURMALINE (chords, lead), a soft kit SELENITE, each 60 % (bass 35 %), else the
preset's in_suits; **the controls** (gcontrols): from 0, IMPURITY the kit's grit (6 .. 40, x 0.5 .. 1.2), AGE with
COMPLEX past 40, HEAT with ENERGY past 60, K1 PULSE (each beat) on held chords where HUMAN < 30, ECHO TAPS 2 on a wet
lead or arp; **the arc**: an offset a control (AGE IMPURITY HEAT) at the pattern's 5 quarter marks, linear between
(gen_arc_at), shapes rising / swell / last bar / breathing, 12 .. 52 by ENERGY and COMPLEX, a second smaller one with
COMPLEX; the control by the part (GARC_W; the drums HEAT mostly in their last bar). All [guesses, to the user's ears].
app.c: settings **arc[NT][3][5]** (SET_MAGIC "CRYA": settings reset); **gen_sounds** in gen_piece (each track whose
part plays: instrument, preset, gem picked, controls, arc; the preset's arp off); RETRY keeps the sound [guess].
**ctl_on** (the controls as heard: set.ctl + the arc at seq_step; stopped: as set) feeds ctl_apply_all; app_frame
re-applies when it moves (a 1/16 at most). The knobs and views still show the home values.
**Host:** `gensnd` (each track's sound, gem, K, arc); expect `gensndmiss` (names that are no preset: 0), `ctlonI`,
`arcmaxI`, `arcatN`, `arcup`. basic.txt's GEN step 5 section. A sweep (43 genres x 3 seeds): every track a sound, no
piece with two FM6, 21 / 21 / 28 / 12 distinct sounds on tracks 0..3.
**Renders:** tools/renders/gen.py (now writes OUTDIR/sounds.txt): ~/fm1/renders/gen-step5/ (16 genres, seed 1, each
its own sounds and arcs); sent to the user, their verdict pending (sounds per recipe, gems, how much arc).

**Next (DESIGN.md §12 step 9):** 6. FORM (LOOP PARTS CLUB ARC: sections made again from the seed or thinned; the
controls' arc a section, e.g. CLUB's build opening, ARC's GROW / ANNEAL; mutes). 7. The GEN page (then the device
runs it: until then the code is mostly not linked; the SETS search's time on the device not measured yet).
**Known gaps:** UNDO brings back the patterns, not the sounds, controls, arc, set / ROOT / GEN set a piece changed
(step 7); CLEAR (step 7) should clear the track's arc; EXPLORE and JIANT's rootless pads not ported; the notes'
priorities (§6.4, for FORM's thinning) not yet kept; JIANT's per-sound tweaks (ADSR, filter, LFO, mix) not taken
(presets play as designed); the texture recipe (JIANT's sixth track) unused (four tracks).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 519.7 KB, SRAM free 12.2 KB);
./build.sh --host then basic.txt, view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/
build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 4, LEAD AND THE ARP, DONE IN THE HOST SIMULATOR (NO PAGE YET))

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Steps 1 (the resource region), 2 (DRUMS,
BASS), 3 (the harmony, CHORDS) and 4 done; the region not yet on the device (the installer must write it after the
update: SMPL kits silent until then). Steps 2 and 3: HANDOFF-ARCHIVE.md's first sections.

**Done: step 4, LEAD and the arp.** mkres.py packs JIANT's ARP table (GEN_ARP: 16 arps {ord[8], rate, gate, mask}) and
the LD_* / AP_* enums. app/crystal/gen.c ports **gen_lead** (MOTIF and HOOK: a one-bar motif developed by a phrase
template, a period, a sentence, A A B A', call and response, the hook, with a varied bar's operator; OSTINATO, MECH,
SPARSE, TINTI; gl_write's polish: no b9 / tritone over the root, passing tones, no avoid note held, never past an
octave, a leap turned back, a coloured chord's moved tones followed) and **gen_arp** (the voiced chord in the genre's
order and rate, now and then a pedal, broken thirds, a zigzag; holes, ghosts and ties a figure of the bar). What
differs (§6.3's rule): the lead's mode is the **plan's scale** (the set's cr_scale) from ROOT (gl_key: degree 0 the
tonic, a chord's root as a degree), a chord tone a note of the set's chord; a coloured chord's tones are read from its
notes (a tone off the scale a semitone from the line's note); a suspension from its missing third; the genre's
pentatonic or blues (gen_pent: the harmony's own draw) is the lead's degrees, major or minor by the scale's third; the
arp's chord is voiced over the set's own notes by gvo_pick (now with a window: 48 .. 79); a ratchet two events.
gen_plan_t gains tonic and pent. app.c: **lead_part**: the first LEAD track plays the lead, a second the arp, then
alternating; where the genre's lead sleeps (LD_NONE or LEAD OFF) and its arp doesn't, the other way round [guess];
the track's octave moves both. RETRY on the harmony's CHORDS track remakes the LEAD tracks too.
**Host commands** add `genknob lead|arp N`, `genrole T R` (a track's role: a second LEAD for the arp). basic.txt's GEN
section checks the lead (HOUSE, JAZZ), a second LEAD's arp, RETRY, LEAD OFF; a sweep (43 genres x 2 seeds x 3
sources, lead and arp) gave no note off the scale or chord.
**Renders:** tools/renders/gen.py OUTDIR [SEED] [HARMONY] [arp]: ~/fm1/renders/gen-step4/ (the 16 genres with the lead
on its power-on preset) and gen-step4-arp/ (track 2 a second LEAD: the lead in its bass sound, track 3 the arp, no
bass); sent to the user, their verdict on the lines and the arps pending.

**Next (DESIGN.md §12 step 9):** 5. Sounds and the controls' arc (JIANT's recipes a role: each track's instrument,
preset and gem; then the lead and arp get their own sounds). 6. FORM. 7. The GEN page (then the device runs it: until
then the code is mostly not linked; the SETS search's time on the device not measured yet: 122 sets x 12 chords).
**Known gaps:** UNDO brings back the patterns, not the set / ROOT / GEN set a piece changed (step 7); EXPLORE and
JIANT's rootless pads not ported; the notes' priorities (§6.4, for FORM's thinning) not yet kept.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 519.1 KB, SRAM free 12.2 KB);
./build.sh --host then basic.txt, view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/
build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 3, CHORDS, BOTH SOURCES, DONE IN THE HOST SIMULATOR (NO PAGE YET))

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Steps 1 (the resource region), 2 (DRUMS,
BASS) and 3 done; the region not yet on the device (the installer must write it after the update: SMPL kits silent
until then). Step 2's story: HANDOFF-ARCHIVE.md's first section.

**Done: step 3, CHORDS.** mkres.py packs two more of JIANT's tables: GEN_PROG (the 33 progressions: n, degrees,
qualities | colours) and GEN_QSTACK (the qualities' stacks), and the enums gen.c reads (GEN_Q_*, GEN_F_*, GEN_HF_*,
GEN_VM_*, GEN_CS_*, GEN_PR_*, GEN_SC_*). app/crystal/gen.c ports gen_pick's key and progression, gplan (the minor
key's raised V, jazz's turnaround, secondary dominants, mixture), gcolour, gq_fix, gprog_ok, gsplit (hm_* there) as
**gen_harmony** (the CHORDS track's seed, its HARMONY stream: the first CHORDS track's makes the piece's harmony): a mode
of seven on C, the tonic apart (ROOT), the plan's chords as root + tones. The two sources (§6.3), app.c gen_harmony_now:
- **SETS**: gen_match scores every table set (HARP's 16, the J-6's 100, DARK's 6: synth_chord_key_sets) against the plan
  (a chord's root, its tones, a slash bass; the set's cr_scale against the mode); the nearest wins, near ties by the dice.
- **MODE**: gen_mode_set writes the plan's chords, then the mode's triads and sevenths, into the **GEN set** (USER's
  first slot, named "GEN": synth_chord_user_put, the shape the nearest of Yehnah's to the tones: synth_chord_shape), so
  the keys play the piece's chords and cr_scale gives the mode. Saved in the settings (set.gen_set, SET_MAGIC CRY9) and
  put back at load; the set selector reaches it once written.
- **AUTO** [guess]: the loop, seventh-loop and pop families take SETS when the best set's cost <= the plan's chords,
  else MODE (seed 1: jazz, bossa, film, ambient, boom bap, EBM, electro, shoegaze, post rock, broken go MODE).
Then ROOT = the tonic, harmony_set (the scale, the tiers), and **gen_chords** ports gen_pads (HOLD SWELL STAB PULSE DUB
SKANK COMP POWER DRONE SPARSE BROKEN TRANCE) with gvoice's voice-leading over the set's OWN notes: of 16 voicings
(**gen_voice**: the lowest notes inverted up, a slash bass kept under; the chord moved 0 +12 -12 +24) the least motion,
no second below G3, no close third at the bottom, CLOSE / OPEN / PLANE by the genre. **A chord event keeps its voicing
in val's top 4 bits** (seq.h SQ_ID, SQ_VOI: the chord ID stays as it is, < 4096); app.c's chord_notes applies it
before the crystal's voicing; every reader of a chord event masks SQ_ID [guess: the user may want the plain set
voicing; code 0 is that]. gen_piece: drums, then chords, then the rest. RETRY on the harmony's CHORDS track: new
chords, and the BASS tracks made again over them from their own seeds [guess]; one UNDO brings all back. CHORDS OFF
(genknob chords 0) leaves the CHORDS track as it is (the bass follows it) [guess]. Not ported: JIANT's rootless pads,
EXPLORE. **Known gap**: UNDO brings back the patterns, not the set / ROOT / GEN set a piece changed (step 7, the page).
**Host commands** add `genknob chords N`, `genknob harmony 0|1|2` (AUTO SETS MODE); `gendump T` on a CHORDS track
prints the set and each chord (step:name.voicing/steps[notes]). basic.txt's GEN section checks both sources, RETRY and
UNDO; a sweep (43 genres x 2 seeds x 3 sources) gave no bass note off its tiers.
**Renders:** tools/renders/gen.py OUTDIR [SEED] [HARMONY] (HARMONY 0 AUTO 1 SETS 2 MODE, "fixed" step 2's): the 16
genres, seed 1, AUTO: ~/fm1/renders/gen-step3/ (sent to the user; their verdict on the chords' parts and voicings).

**Next (DESIGN.md §12 step 9):** 4. LEAD and the arp (JIANT's gen_lead, gen_arp over the plan: gen_plan_now has the
chords' notes now). 5. Sounds and the controls' arc. 6. FORM. 7. The GEN page (then the device runs it: until then the
code is mostly not linked; the SETS search's time on the device not measured yet: 122 sets x 12 chords).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 518.4 KB, SRAM free 12.6 KB);
./build.sh --host then basic.txt, view.txt, screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/
build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: GEN STEP 2, DRUMS AND BASS, DONE IN THE HOST SIMULATOR (NO PAGE YET: NOTHING ON THE DEVICE CALLS IT))

**The plan** (the user, 2026-11-24; DESIGN.md §6, after JIANT's generator, github.com/juanjiant-bit/JIANT at 7c2ab68):
a GEN page (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), 43 genres, SETS or MODE
harmony with everything aligned to the chords' source, RETRY / CLEAR a track. Step 1 (the resource region) and step 2
done; the region not yet on the device (the installer must write it after the update: SMPL kits silent until then).

**Done: step 2, DRUMS and BASS.** JIANT's gen_tables.c copied as it is into app/jiant/ (UPSTREAM.md, LICENSE;
LICENSING.md). app/res/mkres.py reads its text (enums, drum maps and pools, bass archetypes, genre rows; JIANT's scale
numbers from its song_dice.c written in) and packs GEN_LANES / GEN_DMAP / GEN_BARCH / GEN_BSTEP / GEN_GENRE (5.4 KB; a
genre a 64 B record, GENR_* offsets in chrys_res.h: GR_ clashed with Yehnah's). app/crystal/gen.c (gen.h) ports
gen_drums (Grids levels vs ENERGY's density, the pools, ghosts, the variation bars, the fills, the trap rolls, the snare
laid back), gen_drums_idm, gen_bass (the archetypes against the kick: ANSWER / DOUBLE / INTERLOCK, gba_vary, walks,
approaches, the pickup, thinning) and gen_acid, each from its track's seed (cr_die: drums RHYTHM, bass MELODY; a
xorshift seeded from it). The bass's chords: the CHORDS track's chord events (gen_plan_now in app.c; none: the set's
chord 1) over the set's scale; a chord's 3 5 7 its own tones, 2 6 9 the scale's over its root. The tiers rule (§6.3):
a bass note AVOID (outside chord and scale) becomes the root unless it is a semitone into the next note (JIANT's
chromatic approaches kept [guess: the user may want them on the tiers too]). A part is 64 steps (four bars [guess]);
a drum hit is an event a lane (ratchet bits for JIANT's rolls; no chance per hit: not kept by our events), over 128
the weakest go. seq_put(tr, pat, snapshot) writes a part (UNDO brings back the piece). app.c: gp (the knobs, not saved
yet), gen_piece (tempo and swing from the genre, every track's seed from the piece's, the drums then the bass),
gen_retry, gen_part. EXPLORE not ported yet (with the page).
**Host commands** (ui/play.c app_host_cmd, until the page): `gen G [SEED]`, `genknob energy|complex|human|drums|bass N`,
`genchords K1 K2 ..` (the set's chords a bar each on CHORDS), `genretry T`, `gendump T` (a pattern as text); expect
genres, kicksT, offscaleT. basic.txt's last section checks them. Genre numbers: 0 HOUSE .. 5 TECHNO .. 12 EBM, 24 FUNK,
27 TRAP, 31 DRUM & BASS, 34 JAZZ, 41 IDM, 42 BROKEN (tools/renders/gen.py prints them from the payload).
**Renders:** tools/renders/gen.py OUTDIR [SEED]: 16 genres over chords 1 6 4 5 (HARP MAJ1), seed 1, two passes each:
~/fm1/renders/gen-step2/ (sent to the user; their verdict decides the drum kit / bass preset per genre in step 5).

**Next (DESIGN.md §12 step 9):** 3. CHORDS, both sources (SETS walks a set's chords; MODE writes the GEN set): JIANT's
gplan / gvoice / gen_pads, then gen_plan_now reads the generated plan. 4. LEAD and the arp. 5. Sounds and the
controls' arc. 6. FORM. 7. The GEN page (then the device runs it: until then the code is mostly not linked).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" stays; image 518.1 KB, SRAM free 12.9 KB:
gen.c's grids and the 1 KB gen_out); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py. tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the
submodule. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE TABLE READ (ALL 33.5, FM6 20.7) AND TAKEN OUT; THE LOAD GUARD PLAYED: OK)

**The user (2026-11-24):** four parts may play heavy, so as much headroom as possible; trims **where they do not
change the sound**, then the load guard (a voice let go before the audio breaks). The gem-defaults page after that.
The CPU's whole story: HANDOFF-ARCHIVE.md's first sections (newest first; the ninth and last table at the end of the
first).

**Done:** the ninth table flashed and read (65b28df: ALL 36.8 -> 33.5, FM6 22.4 -> 20.7, NOIS 17.1 -> 15.3; FOUT only
3.2 -> 2.7). Then the cost table and the host dump taken out (synth.c synth_bench / synth_lydump and the silence they
held, play.c bn_draw, layers.c LY_T, eng_fm6.c / fm6_core.c FM6_T: timing only, the sound untouched). SRAM free 9.1 ->
14.0 KB; image 562 KB. To time or dump again: 65b28df has both (CHRYS_BENCH=1 / CHRYS_LYDUMP=path on the host).

**The load guard (5a59c26, synth.c synth_load / syn_shed): played on the device (d63063f, the user, 2026-11-24): four
heavy parts, the CPU 70-80 %, sounds okay (hard to tell a fade from the strange settings that push the CPU).** At
70-80 % it is in the tight band (a new note takes a quiet tail), shedding only past 80 %. Over 65 % voice.c's load_tight;
the second core's 12 voices only after 16 halves under 50 % (a change: before, 12 whenever it ran); two halves over
80 %, or base's 90 %, one voice fades (~6 ms): the quietest released tail, else the oldest held that is no part's bass
or lead. load_diag.peak / .shed keep the peak % and the voices faded (nothing shows them).

**Next:**
1. The gem-defaults page.
If the guard is ever heard (clicks or dropouts: SYN_SHED / SYN_TIGHT_ON lower; voices fading too early: higher), the
knobs are SYN_TIGHT_ON / SYN_TIGHT_OFF / SYN_SHED / SYN_ROOM in synth.c; load_diag.peak / .shed could be shown then.
More trims only if the guard sheds too often (bit-exact first): KIT 13.8; HYBRID / STRINGS / DRIFT / WSEQ (per-sample
switches on constants as NOISE's); the part's own ~2.2 (voice.c track_render). Not bit-exact (the user's call,
renders first): the level match (agc) once a block; JUNO's ladder state in float.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" must stay; image 562 KB, SRAM 461.1 of
475 KB, 14.0 KB free); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py. Copied files changed: app/yh/UPSTREAM.md lists each. tools/shootout/build.sh fails to
link (old). base's lcd.c edits stay uncommitted in the submodule (charlesvestal/fm1-base). Every commit refreshes the
emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE LAYERS' PASSES TRIMMED (THE SAME BITS) AND THE LOAD GUARD; NOT FLASHED)

**The user (2026-11-24):** four parts may play heavy, so as much headroom as possible; trims **where they do not
change the sound**, then the load guard (a voice let go before the audio breaks). The gem-defaults page after that.
The CPU's whole story: HANDOFF-ARCHIVE.md's first sections (newest first).

**Not flashed yet** (7274249, a93d58d, 0bb0c9d, 5a59c26). The user flashes and reads the cost table (at power-on):
- The eighth table's lines to compare: FOUT 3.2 (-> ~0.5 expected, 7274249), the glide 0.8 a part (-> ~0.1) and the
  head 1.1 (-> ~0.9) (a93d58d), NOIS 17.1 (a little less).
- 0bb0c9d, the layers' other passes each in a noinline function of its own (layers.c; inside lay_block they spilled):
  the ring's (ly_res: RESONATOR a comb at a time over the block, the combs being apart; ly_shim, ly_grains,
  ly_freeze), the pattern pass (ly_patp, a copy a K1 pattern: no test of the pattern a sample; +13 KB of flash), the
  chain's passes that spilled (ly_c_*), PHASER, CHORUS (a copy with the rotary, one without), ECHO (its division by
  D, always 1/2/4/8, a product by 1 / D: exact). lay_block's per-sample loops no longer touch the stack. Expected: RES
  10.1 well down (its four combs were ~770 instructions a sample with the other heavy layers' code; now ~4 x 50), the
  pattern layer and ALL 36.8 down, each chain layer a little. The same bits: every preset's dump and the layer cases.
- 5a59c26, **the load guard** (synth.c synth_load / syn_shed, Yehnah's audio.c guard; app.c app_render times each half,
  device only): over 65 % voice.c's load_tight (a new note takes a tail under -50 dB first), off after 16 halves under
  60 %; the second core's 12 voices only after 16 halves under 50 %, back to 8 over 65 % (**a change**: before, 12
  whenever the second core ran); two halves in a row over 80 %, or base's 90 % (APP_OVERLOAD: app_overload), one
  voice fades (~6 ms) as the next half starts: the quietest released tail, else the oldest held voice that is no
  part's bass or lead (a latched chord's last). load_diag.peak / .shed keep the peak % and the voices faded (nothing
  shows them yet). Checked on the host with a faked load (a temporary hack, not committed): 85 % faded voices, 70 %
  only tightened, none: nothing. **Untested on the device**: the user plays four heavy parts and listens for clicks
  against fades.

**What was learnt (keep):** a pass in a noinline function of its own keeps its constants and state in registers
(lay_block spilled ~5-50 loads a sample a pass). A switch on a constant inside a sample loop: a copy each case
(always_inline + a switch outside: NOISE, ly_patp, ly_chorus). Independent delay lines (RESONATOR's combs) can run a
line at a time over the block with the same sums, the shared noise drawn first. A division by a power of two is a
product by its reciprocal, bit for bit. FM6's setup (FSET) has no 64-bit calls left: its 64-bit products are single
instructions; little to gain there. tools in the scratchpad (not kept): a loop finder over app/build/chrysalith.dis
(backward branches in a function, the [sp+..] accesses in each).

**How to check a trim (the sound unchanged):** `CHRYS_LYDUMP=path app/build/host/chrysalith_host SCRIPT OUTDIR` (any
script; it dumps and exits): before and after, `cmp`. For every preset (778 cases, 86 MB), change synth.c
synth_lydump's `pr < 6u` to `64u` in both builds (not committed). Then the table on the device.

**Next:**
1. The user flashes, reads the table, plays four heavy parts (the guard). If the guard fades too soon or too late:
   SYN_TIGHT_ON / SYN_SHED / SYN_ROOM in synth.c.
2. Then take the table and the dump off (synth_bench, syn_bench_*, syn_bn_dbg, SYN_BN, SYN_BN_LAYERS, bn_draw,
   bn_show, LY_T, ly_dbg, ly_dt, FM6_T, fm6_dbg, fm6_dt, synth_lydump, CHRYS_LYDUMP; ly_gen's bumps in synth.c's bench
   go with them).
3. Then the gem-defaults page.
More trims if the table asks (bit-exact only): KIT 13.9 (eng_drum.c / drumx_voice.c / drum_smpl.c); HYBRID /
STRINGS / DRIFT / WSEQ (Yehnah's, already block-structured; per-sample switches on constants as NOISE's); the part's
own ~2.2 (voice.c track_render). Not bit-exact (the user's call, renders first): the level match (agc) once a block;
JUNO's ladder state in float.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" must stay; image 566 KB, SRAM 466.1 of
475 KB, 9.1 KB free with the table); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py; the dump above. Copied files changed: app/yh/UPSTREAM.md lists each.
tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule
(charlesvestal/fm1-base). Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

**The ninth table (2026-11-24, flashed 65b28df), the last: the table and the dump then taken out.** ALL 33.5 (36.8),
COLD 35.9, MISS 0.3, NONE 0.1, PLATE 5.7, LOFI 2.4. FM6 20.7 (22.4) = FCOR 13.6 (14.9) + FOUT 2.7 (3.2: not the ~0.5
expected; the rest of the output loop, the peak pass and the DC blocker, is honest work) + FSET 2.0 + ~2.4; FV 4.0;
FM6T 20.7. NOIS 15.3 (17.1). The engines, a chord of four: HYBR 37.2 STRI 31.3 JUNO 28.8 VOIC 22.3 DRIF 17.9 WSEQ
15.2 KIT 13.8 VECT 13.5 TERR 12.5 WHEE 12.3 DIGI 11.8 MODA 11.9 OMNI 11.2 KALI 10.9 ANIM 9.6 GUIT 8.4 MIN1 8.0 ACID
6.1 ANAL 5.8 VPS 4.5 PLAI 3.9 PHAS 3.7. (Each layer alone not shown: SYN_BN_LAYERS was 0.)

## (archived) Start here (2026-11-24, latest: THREE MORE CPU TRIMS, THE SOUND THE SAME BITS; NOT FLASHED; THEN THE LOAD GUARD)

**The user (2026-11-24):** four parts may play heavy, so as much headroom as possible; trim more **where it does not
change the sound**, then the load guard (a voice let go before the audio breaks). The gem-defaults page after that.
The CPU's whole story this far: HANDOFF-ARCHIVE.md's last sections.

**Where it stands** (the cost table at power-on, % of one core; the last flashed: the eighth table):
- Layers: LPF alone 3.1, each layer alone 3 .. 10 (RES 10.1); ALL 36.8; ~3 a part fixed once any layer is on (the
  glide 0.8, the setup 0.7, the head 1.1, the output 0.6). PLATE 5.8 (it sleeps after 1 s of no send).
- Engines, a chord of four: HYBR 37.6 STRI 32.1 JUNO 28.8 FM6 22.4 VOIC 22.1 DRIF 18.0 NOIS 17.1 WSEQ 15.1 KIT 13.9
  VECT 13.8 .. LOFI 2.4 (the full list: the archive's last section). FM6 (default on the three melodic tracks): FCOR
  14.9, FOUT 3.2 (its call gone in 7274249: ~0.5 expected), FSET 2.1, ~2.2 the part's own.
- **Not flashed yet** (7274249 and this session's commit), each the same bits (the host dump of every preset of
  every engine, 778 cases, and the layer cases: byte for byte):
  - FM6's output product without the out-of-line call (FOUT 3.2 -> ~0.5 expected).
  - The layers' glide skipped once settled (layers.c lay_block: ly_gen, a part's targets or floors written, and
    ly_t's still / gseen / mxs): the glide moved nothing last block and no target changed since, so it would move
    nothing again. ~90 % of blocks skip it (host count): the glide's 0.8 a part -> ~0.1 expected.
  - The layers' head loop in its own function (ly_head): inside lay_block it spilled (~45 instructions a sample, the
    pass buffers' address rebuilt each sample); alone ~38. The head 1.1 -> ~0.9 expected.
  - NOISE's sample loop one copy a MODE (eng_noise.c noise_loop, always inline; UPSTREAM.md): no switch a sample.
    NOIS 17.1 -> a little less (a few branches a sample of ~80 instructions).
  The user flashes and reads the table: the glide and head lines are the check.

**What was learnt (keep):** the out-of-line 64-bit helpers are cheap enough as calls; what cost was 64-bit fixed point
a sample in long chains (float fixed those). Two samples a pass did nothing for FM6; nor do pointers in its operator
loops (LLVM turns them back into an index: the same code). An exact split of a product into two 32-bit multiplies
keeps the bits. The build has -ffp-contract=off, so moving float code into a function of its own keeps the bits.
lay_block is too big for the registers: its passes spill; a pass in a noinline function of its own (ly_head) fixes
that. Blep's division is only at a wrap (twice a period): not a hotspot.

**How to check a trim (the sound unchanged):** `CHRYS_LYDUMP=path app/build/host/chrysalith_host SCRIPT OUTDIR` (any
script; it dumps and exits; the case list on stderr): before and after, `cmp`. For every preset (778 cases, 86 MB),
change synth.c synth_lydump's `pr < 6u` to `64u` in both builds (not committed). Then the table on the device.

**Next, candidates (bit-exact only; measure each by the table):**
- The layers' other passes the same way as ly_head (lay_block's chain passes spill too: look at their loops in
  app/build/chrysalith.dis for `[sp+..]` loads a sample) and the output 0.6; the setup 0.7 (its tanh / nrm a block).
- FM6's FSET (fm6_note_compute: fm6_freq's (uint64_t) product six times a block a voice; the envelopes) and the
  part's own ~2.2 (voice.c track_render a block a voice).
- KIT 13.9 (eng_drum.c / drumx_voice.c / drum_smpl.c); HYBRID / STRINGS / DRIFT / WSEQ: per-sample switches on a
  constant (as NOISE's), loop-invariant loads.
- Not bit-exact (the user's call, renders first): the level match (agc) once a block; JUNO's ladder state in float.
Then **the load guard**: voice.c's load_tight / sys_load and the overload fade come with Yehnah's audio.c, which
CHRYSALITH does not use (nothing sets them); base calls APP_OVERLOAD at 90 % (main_fm1.c). Voices by count are
already shared (8, 12 with the second core; the oldest released taken). At the end take the table and the dump off
(synth_bench, syn_bench_*, syn_bn_dbg, SYN_BN, SYN_BN_LAYERS, bn_draw, bn_show, LY_T, ly_dbg, ly_dt, FM6_T, fm6_dbg,
fm6_dt, synth_lydump, CHRYS_LYDUMP; ly_gen's bumps in synth.c's bench go with them).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" must stay; image 551 KB, SRAM 466.0 of
475 KB, 9.1 KB free with the table); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py; the dump above. Copied files changed: app/yh/UPSTREAM.md lists each.
tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule
(charlesvestal/fm1-base). Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: MORE CPU TRIMS, THE SOUND UNCHANGED; THEN THE LOAD GUARD)

**The user (2026-11-24):** four parts may play heavy, so as much headroom as possible; trim more **where it does not
change the sound**, then the load guard (a voice let go before the audio breaks). The gem-defaults page after that.
The CPU's whole story this far: HANDOFF-ARCHIVE.md's last sections.

**Where it stands** (the cost table at power-on, % of one core; the last flashed: the eighth table):
- Layers (lay_block a layer at a time over the block, 2026-11-24): LPF alone 11.4 -> 3.1, each layer alone 3 .. 10
  (RES 10.1); ALL (every layer at half) 36.8; ~3 a part still fixed once any layer is on (the glide 0.8, the setup
  0.7, the head 1.1, the output 0.6). The cache: no problem (MISS 0.3). PLATE 5.8.
- Engines, a chord of four (part_block): HYBR 37.6 STRI 32.1 JUNO 28.8 FM6 22.4 VOIC 22.1 DRIF 18.0 NOIS 17.1 WSEQ 15.1
  KIT 13.9 (DRUM: BD SD CH OH at once) VECT 13.8 TERR 12.3 WHEE 12.3 DIGI 11.9 MODA 11.7 OMNI 11.2 KALI 10.7 ANIM 9.4
  GUIT 8.3 MINI 7.9 ACID 6.1 ANAL 5.8 VPS 4.5 PLAI 3.9 PHAS 3.8 LOFI 2.4. VOICE / JUNO / ACID were 58 / 55 / 13 (their
  filters now in float). **FM6 is the default on all three melodic tracks**: FCOR 14.9 (the six operators: ~25
  instructions an operator a sample, the in-order core ~2 cycles each), FOUT 3.2 (now fixed, not flashed: ~0.5
  expected), FSET 2.1 (the per-block setup), ~2.2 the part's own (voice.c).
- Not flashed yet (commit 7274249): FM6's output product without the out-of-line call.

**What was learnt (keep):** the out-of-line 64-bit helpers (yh_l etc., the CPU erratum, base/bsp/docs/CPU.md) are
cheap enough as calls; inlining them from 16-bit pieces was slower (and the compiler fuses such pieces back into one
64-bit multiply unless the mask is a volatile). What cost was 64-bit fixed point a sample in long chains (VOICE's
resonators, the ladder): float fixed those. Two samples a pass did nothing for FM6. An exact split of a product into
two 32-bit multiplies (when the ranges allow: write the bound down) removes a call and keeps the bits.

**How to check a trim (the sound unchanged):** synth.c's host dump: `CHRYS_LYDUMP=path app/build/host/chrysalith_host
SCRIPT OUTDIR` (any script; it dumps and exits): lay_block on a fixed chord (138 cases: each layer alone at 1 and 0.3
through its modes, all at half) and every engine's first 6 presets (a chord held 300 blocks, let go 100: 150 cases).
Dump before and after; byte for byte the same is the test (the session's compare scripts were in its scratchpad:
compare the files' bytes, or split by the case list it prints to stderr). The 36 renders (tools/renders/all_gems.py,
k1_modes, gems, new_layers) as before; all_gems' 16 differ from the session's start by the layers' random order (the
same kind of noise), unchanged since. Then the table on the device (CHRYS_BENCH=1 shows it on the host).

**Next session, candidates (bit-exact only; measure each by the table):**
- FM6's FSET (fm6_note_compute: six envelopes, fm6_freq's (uint64_t) products a block a voice) and the part's own
  ~2.2 (voice.c track_render / mod per voice: every engine pays it).
- The layers' fixed ~3: the glide (32 layers' targets read and glided each block, even those at 0), the head loop.
- KIT 13.9 (DRUM's voices: eng_drum.c / drumx_voice.c / drum_smpl.c), the plate (5.8: mi_reverb).
- NOISE (its per-sample switch on a constant mode: one loop a mode), HYBRID / STRINGS (per-oscillator loops: look for
  divisions a sample, e.g. blep's `ph / d` on each wrap; integer division is slow), DRIFT, WSEQ.
- Not bit-exact (the user's call, renders first): the level match (agc) once a block; JUNO's ladder state in float.
Then **the load guard**: voice.c's load_tight / sys_load and the overload fade come with Yehnah's audio.c, which
CHRYSALITH does not use (nothing sets them); base calls APP_OVERLOAD at 90 % (main_fm1.c). Voices by count are
already shared (8, 12 with the second core; the oldest released taken). At the end take the table and the dump off
(synth_bench, syn_bench_*, syn_bn_dbg, SYN_BN, SYN_BN_LAYERS, bn_draw, bn_show, LY_T, ly_dbg, ly_dt, FM6_T, fm6_dbg,
fm6_dt, synth_lydump, CHRYS_LYDUMP).

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" must stay; image 550 KB, SRAM 466.0 of
475 KB, 9.2 KB free with the table); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py; the dump and the renders above. Copied files changed: app/yh/UPSTREAM.md lists each.
tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule
(charlesvestal/fm1-base). Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: HEADROOM FOR FOUR HEAVY PARTS; FM6 SPLIT (OPERATORS 15, OUTPUT 3); THE OUTPUT'S CALL GONE, BUILT, NOT YET FLASHED)

**The user (2026-11-24):** one heavy part is ~55 %; four may play, so as much headroom as possible, the biggest
savers first, then voice stealing. The gem-defaults page waits until after this.

**Where it stands** (the CPU's history in HANDOFF-ARCHIVE.md): the cores balanced by measured time (synth.c
syn_plan); a part's layers moved whole to the other core gave nothing (one part's voices ~20 % + layers ~31 % are
one piece). With four parts both cores are full: only cheaper work helps, not moving it. Integer math is no faster
(the benchmark), the FPU only partly pipelined (independent work ~1.4x), flash code as fast as RAM once cached.

**Voice stealing:** by count, yes (voice.c: 8 voices shared, 12 with the second core; a new note takes the oldest
released). By load, no: voice.c's load_tight / sys_load / the 80 % overload guard came with Yehnah's audio.c, which
CHRYSALITH does not use, so nothing sets them. base's APP_OVERLOAD hook (main_fm1.c, at 90 %) is there to wire.

**The cost table** (play.c bn_draw, synth.c synth_bench: at power-on, the audio held silent, on the last part, in %
of one core; a table until a key, then the splash; host: CHRYS_BENCH=1).
**The first table (2026-11-24):** NONE 0.8; each layer alone at full 11.1 (LPF) .. 16.8 (RES): WOW 11.8 SAT 12.5
WEAR 11.3 DUST 12.0 CRSH 12.0 LPF 11.1 CHO 13.1 PAN 11.4 DRV 11.2 ECHO 13.2 RES 16.8 SHIM 13.1 GRN 13.0 FRZ 11.5
RING 12.2 PHS 12.8 FOLD 12.2 PAT 11.6 DOWN 11.8 AMP 12.4 RAD 14.0 PHON 13.9 FORM 12.6 SPUT 12.9 GLT 11.6 TSTP 11.6
WARP 12.9 COL 13.4 SUB 12.1 OCT 11.4; ALL (every layer at half) 39.5, COLD 41.5, **MISS 0.3** (the cache: no
problem; RAM / layout off the list), PLATE 5.8. So **~10 % of a core is a fixed charge once any layer is on**, a
part (four parts: ~40 %); the layers' own work is small beside it. The host shows the same shape (NONE 10, LPF 74,
ALL 893 ticks a run), spread over every stage, but the device pays ~2x the host's share for it: not found by reading
(the per-sample tests are ~36 float compares, the setup ~10 tanh / exp a block).
**The second table (2026-11-24)**, lay_block's stages, a block's average, LPF alone: GLD 0.9 SET 0.6 HED 1.1 **CHN
4.3 RNG 2.6 END 1.9** TL 0.0 (= 11.4); all at half: GLD 0.8 SET 1.3 HED 0.9 CHN 17.0 RNG 10.4 END 9.0 TL 0.1. The rest
as the first table. The cost was in the passes' per-sample loops: one loop over the samples testing every layer, so
big that its settings and tests were spilled to the stack and reloaded each sample (the .dis: [sp+..] everywhere).

**Done (built, not flashed): the passes a layer at a time over the block** (layers.c): the chain, each layer its own
loop over the block (the grit's level in, ais, and SPUTTER's envelope, ses, carried a sample at a time to their
later stage); the ring's pass as two loops, the heavy layer with GRAINS' cloud (the cloud reads what it records),
then the pattern buffer with what reads it (K1's pattern, GLITCH, TAPE STOP), each only when on; the stereo end a
layer at a time (left and right in ls / rs). The scratch pointers restrict. Checked by a host dump (synth.c
synth_lydump, CHRYS_LYDUMP=path, host only: lay_block on a fixed chord, each layer alone at 1 and 0.3 through its
modes, and all at half: 138 cases): every layer alone byte for byte the same; all at half the same with the random
layers left out (the random draws of layers in one pass interleave otherwise: the same kind of noise). Renders: 20 of
36 the same (k1_modes, gems, new_layers), all_gems' 16 differ by that; one pair (CHORDS, gem 4) sent to the user.

**The third table (2026-11-24, after it):** LPF alone 11.4 -> **3.7**; each layer alone now 3.7 (LPF) .. 10.5 (RES):
WOW 4.4 SAT 5.3 WEAR 3.8 DUST 4.3 CRSH 5.0 CHO 5.4 PAN 4.0 DRV 3.9 ECHO 5.7 SHIM 7.3 GRN 7.4 FRZ 5.5 RING 5.0 PHS 5.3
FOLD 5.2 PAT 5.6 DOWN 4.7 AMP 5.5 RAD 6.8 PHON 6.8 FORM 5.2 SPUT 6.0 GLT 5.4 TSTP 5.2 WARP 5.7 COL 7.5 SUB 4.5 OCT 3.9;
ALL 36.3 (was 39.5), COLD 38.5, MISS 0.3, PLATE 5.8. Stages, LPF alone: GLD 0.8 SET 0.7 HED 1.1 CHN 0.6 RNG 0.0 END 0.6;
all: SET 1.4 HED 1.0 CHN 15.0 RNG 10.3 END 7.9. So ~3 % a part is still fixed (the glide, the setup, the head, the
output); the grit layers (SAT AMP FOLD RING SPUT CRSH DOWN FORM RAD PHON) also turn on the level match (agc: two
divisions and a Newton step a sample, ~1 %).

**Done (built, not flashed), the sound unchanged (the dump the same as the flashed version):** the head's state in
registers over the block, K1's amount only when PATTERN is on; no stereo layer: the sound straight out; the setup's
coefficients (tanh, the one-poles) only for the layers on. **The table**: the stage rows off; **each engine** (not
DRUM): a chord of four (C3 G3 C4 E4) held on part 0, its first preset, part_block timed (the voices alone), in green
(names cut to 4 letters); all parts' sounds set again after (play.c: track_sound). ~2 s more at power-on (the
watchdog: 8 s).

**The fourth table (2026-11-24):** layers a little lower again (LPF 3.1 .. RES 9.9; ALL 36.8). **The engines, a chord
of four** (part_block): VOIC 57.7 JUNO 55.1 HYBR 37.1 STRI 31.9 FM6 21.1 DRIF 17.9 NOIS 16.9 WSEQ 15.3 VECT 13.7 ACID
12.8 TERR 12.5 WHEE 12.2 DIGI 11.8 MODA 11.8 OMNI 11.1 KALI 11.0 ANIM 9.5 GUIT 8.4 MINI 7.9 ANAL 5.7 VPS 4.5 PLAI 3.9
(read as 3.9) PHAS 3.8 LOFI 2.4. FM6 (TINE EP's) 21 %: the heavy part's voices of before. The user: the engines may
be rewritten where it saves without losing quality.

**Tried and taken back: the 64-bit helpers inline** (exact, from four 16 x 16 products): the fifth table JUNO 53.1,
VOICE 66.4 (worse), FM6 22.5: the out-of-line call with the CPU's own 32 x 32 -> 64 multiply was the cheaper. The
compiler also folded the 16-bit pieces back into one 64-bit multiply (fixed with a volatile mask, then dropped).

**Done (built, not flashed): the hot fixed-point filters in float** (copied files, UPSTREAM.md lists them): VOICE's four
resonators (eng_formant.c: Q30 coefficients as computed, as floats; the state the floats' bits) and the ladder
(dsp.c ladder_tick: JUNO, ACID, HYBRID's MOOG, the MOOG model; the stages kept as Q12 integers, so the other filter
models sharing them see the same). Host dump against before: ACID 94 .. 101 dB, JUNO 105 .. 110 dB, VOICE 77 .. 86 dB
SNR (rounding); every other case the same. A VOICE pair sent to the user.

**The sixth table (2026-11-24):** VOIC 57.7 -> **22.3**, JUNO 55.1 -> **29.0**, ACID 12.8 -> **6.1**; the rest as before
(HYBR 37.0 STRI 31.7 FM6 21.1 DRIF 17.9 NOIS 17.0 WSEQ 15.1 VECT 13.8 TERR 12.5 WHEE 12.1 MODA 11.9 DIGI 11.7 OMNI 11.2
KALI 11.0). **FM6 is the default on all three melodic tracks** (app.c settings_defaults: TINE EP, ROUND BASS, FM
KALIMBA; DRUM the fourth): the engine that matters most.

**Done (built, not flashed), byte for byte the same (the host dump):** FM6's operator loops two samples a pass (the
in-order core overlaps their chains), the gain's product from two 32-bit multiplies (fm6_gain: no 64-bit multiply
beside the sine's loads; fm6_op_run's and fm6_op_fb's widening multiplies gone from the .dis). **The table: KIT**
(DRUM: BD SD CH OH hit together on its part, the first 48 blocks, the least of 3; 60 entries now, the most it shows).

**The seventh table (2026-11-24):** FM6 22.3 (two-a-pass: no change, so not the operators); KIT 13.9; the rest as before.

**Built, not flashed: the table splits FM6** (the per-layer rows off: SYN_BN_LAYERS 0): FM6T, TINE EP's chord (the
CHORDS default), then preset 0's chord split by fm6_render's stages (eng_fm6.c FM6_T, fm6_dbg, fm6_dt): FSET (the
envelopes, frequencies: fm6_note_compute before the core), FCOR (fm6_core_render, the six operators), FOUT (the output
loop), FV (voices rendered a block, x 10). FM6 itself (part_block) minus their sum is the part's own (voice.c's
track_render, mod, engine_block). The sound unchanged (the dump the same).

**The eighth table (2026-11-24), FM6's split (preset 0, a chord of four):** FM6 22.4 = FCOR 14.9 (the six operators:
~25 instructions an operator a sample, the in-order core ~2 cycles each: honest work) + FOUT 3.2 (the output loop: an
out-of-line yh_mulsh a sample) + FSET 2.1 + ~2.2 the part's own (voice.c); FV 4.0; FM6T (TINE EP) 22.4.

**Done (built, not flashed), byte for byte the same:** FM6's output product from two 32-bit multiplies (eng_fm6.c, no
call); fm6_core.c's operators back to Yehnah's (two-a-pass and fm6_gain gained nothing: taken out). NOISE, DRIFT and
the like: their loops read, no out-of-line products or divisions a sample: honest work too (trims only).

**Next session**: the user flashes and photographs the table (FOUT should fall to ~0.5). Then the load guard
(voice.c's load_tight + the overload fade, from APP_OVERLOAD / the render's time: a voice let go before the audio
breaks), then smaller trims if wanted (the level match once a block: sound, renders; RES; NOISE's per-sample switch
unswitched). Take the table and the dump off at the end (synth_bench, syn_bench_*, syn_bn_dbg, SYN_BN, SYN_BN_LAYERS,
bn_draw, bn_show, LY_T, ly_dbg, ly_dt, FM6_T, fm6_dbg, fm6_dt, synth_lydump, CHRYS_LYDUMP).

**Tests:** ./build.sh (checks ok; image 549 KB, SRAM 465.7 of 475 KB, 9.4 KB free with the table); ./build.sh --host then
basic.txt, view.txt, screens.txt pass; the splash by CHRYS_SPLASH=1 on the host; python3 base/tests/lcd_panel_test.py;
a change to the layers or the render: tools/renders/all_gems.py (and k1_modes, gems, new_layers) rendered before and
after, cmp. tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule
(charlesvestal/fm1-base). Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE SPLIT: W/0 L0; A STEADY READING (T, 4 S AVERAGE) BUILT, NOT YET FLASHED)

**The benchmark flash read** (ninth flash, 2026-11-24): `IMA5 Q15 5 F8x 23 X255/392 R254/285`; the CPU 10 %.
- IMA 5, Q15 5: an integer multiply ~4 cycles, as a float's (MUL4). Fixed point buys nothing here: **(7) out**.
- F8x 23: 8 independent float multiplies ~2.9 cycles each, against 4 on a chain: the FPU only partly pipelined.
  Loops of independent samples would save at most ~28 % of a chain's time, for a rewrite of every layer: **(6) not now**.
- X hot 255 = R hot 254: code from the flash costs nothing once cached. Cold: X 392 vs R 285, ~10700 cycles of misses
  for 1.5 KB (~220 cycles a 32-byte line). The XIP cache is 32 KB (8 ways of 4 KB), shared with the fonts' reads;
  lay_block alone is 22.4 KB, and RAM has 12.6 KB free: **(3) / (4) only for misses; not measured as a cost yet**.
- **Picked (2)**: the one sure win, the sound unchanged. The seventh flash's split `A9/3 B51/28 R8 54%` (one heavy
  part on the second core, this core waiting) is what it targets.

**Done this session ((2), synth.c):**
- **The cores balanced by measured time** (syn_plan, in syn_c1's place): each part's voices (part_block) and layers
  (lay_block) timed every chunk by whichever core ran them, the plate's too, smoothed (up at once, down 1/16 a
  chunk: syn_wv, syn_wl, syn_wp); the parts dealt heaviest first to the lighter core (this one starting with the
  plate's; DRUM stays here).
- **A heavy part split** (lay_split): then up to 2 (SYN_NSPL) of the second core's parts keep their voices there and
  run their layers here, while that lowers the heavier core. The second core leaves each block (CTL) of the part's
  sound in a slot (syn_spl) and counts it ready (syn_spl_n, behind plat_cpu2_sync); this core, after its own parts
  and the plate, runs the layers block by block as they come: no delay (the same chunk). Never a part with ENGINE
  CHAOS (its voices read its layers' glide). If the second core is slow (2 ms), plat_cpu2_wait then the rest; if it
  drops the job with parts split, their blocks run twice once (a click; it is off until power-off then).
- Host (simulated second core, a job at once): the split taken in ~10 % of all_gems' chunks; all_gems, k1_modes,
  gems, new_layers (36 WAVs) byte for byte the same as before.
- **The benchmark off** (bn_*, BN_*, .app_ram empty); the info line shows the keys and `A.. B.. R..  %` again.

**The tenth flash** (2026-11-24, the split): `A33/25 B29/9 R9 55%` against `A9/3 B51/28 R8 54%`. The layers moved
(A's layers 3 -> 25, B's 28 -> 9), the work about the same (A + B + R: 71 against 68), but the % did not fall: this core
does 33 + 9 = 42 and the figure is 55, so ~10 % is unaccounted (likely waiting). Not yet known where.
**The eleventh flash** (two tries): `A31/23 B31/12 R9 W10/0 L0 38%` (a part split) and `A10/4 B30/27 R9 W12/0 L0 55%`
(none: right, 19 + 27 on this core would be 46 against 30). W/0: the split's blocks are never waited for; L0: the
hand-over is free (both taken off again). **The % is not the second's average**: base's audio_cpu_pct is the load
smoothed over ~16 blocks (main_fm1.c), a snapshot that jumps with each note (the user: hard to read; a photo just
after the chord); A.. B.. R.. W.. are the whole second's. This core's average is A + R + W: 50 (split) and 31.
**The twelfth flash (built, not flashed)**: the info line `A../.. B../.. R.. W.. T.. S..  ..%`, every figure but the
% the last 4 seconds' average (play.c): T this core's whole render (the steady figure to compare), S % of chunks with
a part split. The split now changes only past a 1/8 margin (syn_plan: was), not on each chunk's noise.

**Next session**: the user holds a chord (HARP LATCH, steady) on the heavy patch and reads T and S; then the same
with the split off (SYN_NSPL 0: a build) if T is not clearly below B + its wait. Keep the split if T falls; else
SYN_NSPL 0 (the balancing by time stays). Then take the CPU's and the layers' splits off (synth_cpu_split,
SYN_CPU_*, VW_CPU_WAIT, play.c's 4-second average; LY_M, LY_SPLIT, ly_st, synth_ly_split, ly_split*), then the
gem-defaults page (EDIT is free). Left open: (5) ECHO / the plate at a lower rate (the user's call).

**Tests:** ./build.sh (checks ok; image 547 KB, SRAM 462.5 of 475 KB, 12.6 KB free); ./build.sh --host then
basic.txt, view.txt, screens.txt pass; the splash by CHRYS_SPLASH=1 on the host; python3 base/tests/lcd_panel_test.py;
a change to the layers or the render: tools/renders/all_gems.py (and k1_modes, gems, new_layers) rendered before and
after, cmp. tools/shootout/build.sh fails to link (old). base's lcd.c edits stay uncommitted in the submodule
(charlesvestal/fm1-base). Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE BENCHMARK FLASH BUILT, NOT YET FLASHED; THE USER READS ITS NUMBERS)

**The user's numbers (2026-11-24, eighth flash):** `MUL4 DEN4 DIV6 CVT7` (cycles an operation, on a dependent chain).
Denormals cost nothing extra (DEN = MUL). Every float operation waits ~4 cycles for the one before, and the layers
are chains (x through each layer, each filter's state from the last sample): a few hundred operations x ~4, with
the loads, ~2200 cycles a sample (27 %) is about what they cost. Not a fault: their sums at this FPU's pace. So
shaving sums gives little each (WOW and CHORUS: ~1 %, under the readings' noise). The seventh flash (the passes):
`A9/3 B51/28 R8  54%`; the sixth (before them) `A7/2 B49/27 R8  52%`.

**How two other FM-1 firmwares handle the CPU** (read 2026-11-24; JIANT 82ed6ab, Melodee 165d177):
- JIANT: the sound all fixed-point (no float in fx.c, voice.c, dsp.c); parts split between the cores by each part's
  time, measured every block (up fast, down slow), not its voices (fx.c mc_split, mc_tk); the effect buses run a block
  late on the second core (0.7 ms, "inaudible"); core 0's hottest audio code in RAM (.hot_text); everything the audio
  interrupt reaches first in the flash, in a fixed order (tools/build.py audio_sections): +6 KB of UI code once moved
  the engines' code and took an FM-1 from fine to 94 % and crackling, the sound unchanged.
- Melodee: float kept (FM6), but its hot kernels (FM6 operators, fx, mix, drums) and their tables in RAM (.dsp_text,
  .dsp_tables); ECHO at FS/4 and REVERB at FS/8 by default (CLASSIC; full rate a setting); loops shaped so a block's
  samples are independent (each line, each operator over the block, arrays first, then the filters); exact
  dormancy fast paths (Chorus, quiet operators); a voice budget by engine weight and overload shedding. It found
  integer ramps slower than float in one engine (+19 %): measure, don't assume.

**Recommendations** (put to the user, 2026-11-24; (1) chosen): (recommendations given 2026-11-24): (1) a benchmark flash: integer
multiply latency, independent float multiplies (is the FPU pipelined?), a loop from the flash vs from RAM; (2) the
layers a chunk late on the lighter core, the cores balanced by measured time; (3) hot kernels in RAM; (4) the audio
code's flash layout fixed (fm1-base); (5) ECHO / the plate at a lower rate; (6) stateless layers in loops of their
own; (7) fixed-point layers, if (1) says integers are faster.

**Done this session:**
- **lay_block a pass at a time over the block** (layers.c): the head (the sound in, K1's amount, the patterns'
  clock and its step), the chain (OCTAVER .. CRACKLE), the ring's pass (RES / SHIMMER / GRAINS' recording / FREEZE,
  the pattern buffer, K1's patterns, GLITCH, TAPE STOP, GRAINS' cloud), the stereo end (PHASER, CHORUS, AUTO-PAN,
  PULSE, the cloud added, ECHO). Between them per sample, in ly_ps[core] (static: not on the second core's 2816-byte
  stack): the sound, K1's amount, the clock, its step, the cloud's L / R. Each layer's sums as before, in order.
  Checked on the host: tools/renders/all_gems.py (new: every gem on CHORDS and LEAD, K2..K4 up, K1 through its
  choices) + k1_modes, gems, new_layers: 36 WAVs. With the random draws of the ring's pass on their own stream and
  the cloud summed as now, old and new byte for byte the same (all 36). As shipped, 20 the same; where layers of
  the chain and of the ring's pass both draw random numbers, their draws interleave otherwise, and the cloud's sum
  rounds differently (1 LSB): from there the sound runs its own way (the same kind; a threshold, e.g. SPUTTER's gate,
  makes a hair a different decision). lay_block 22.4 KB; SRAM 460.3 of 475 KB.
- **The CPU benchmark** (above).
- **WOW and CHORUS a block at a time** (each delay a parabola through the block's samples 0, 16, 32, stepped; within
  84 dB of the old; flashed: no visible saving). CHORUS's fifth mode (LY_CHM[4], 900 + 420) read past its line past
  ~0.5: its depth now held within it (not heard by the user).
- **The split off** (LY_SPLIT 0 in layers.c: the marks compiled out, the info line's keys back; 1 puts it back).

**The benchmark flash (built 2026-11-24, ninth flash; not yet on the device).** The info line's left, once a
second, reads `IMA. Q15 . F8x . X../.. R../..` (synth.c bn_time, bn_loops; the CPU's split A.. B.. R.. not shown
beside it, for room: view.c):
- **IMA**: cycles a 32-bit integer multiply-add (y = y * a + b) on a chain. (A plain multiply chain the compiler
  folds to y * a^8, a^8 hoisted: seen in the .dis; inline asm to stop it the build refuses outside the BSP.) The
  add is ~1 cycle, so the multiply is about IMA - 1.
- **Q15**: cycles a (y * a) >> 15 on a chain (multiply + shift).
- **F8x**: cycles for 8 float multiplies on 8 independent chains (~8: the FPU pipelined, independent work is free
  beside a chain; ~32: not, MUL4 each whatever).
- **X hot/cold, R hot/cold**: one loop (64 one-pole stages over 32 samples, 461 instructions, 1.5 KB) from the
  flash and the same code from RAM (.app_ram), in hundreds of cycles a call: hot the least of 8 runs, cold its first
  run ever (the cache's misses for 1.5 KB). The two copies checked identical in the .dis (both called through a
  pointer, so neither is specialised). Expected hot ~164 (64 x 8 cycles x 32) if a stage is a mul + add chain.
Each loop checked in app/build/chrysalith.dis: 8 dependent operations a turn, one loop instruction, no branch.

**Next session**: the user flashes and reads the line. Then pick among (2)..(7) by it: F8x ~8 makes (6), loops
of independent samples / interleaved layers, the big win; IMA / Q15 well under 4 makes (7) fixed point worth it;
X cold - X hot large (per 1.5 KB) or X hot > R hot makes (3) / (4) worth it. The passes stay (no cost, the same
sound). When done, take both splits and the benchmark off (LY_M, LY_SPLIT, ly_st, synth_ly_split, bn_*, BN_*,
ly_split*, the info line's two blocks and view.c's `if (!ly_split_n)` around the CPU's split; synth_cpu_split and
SYN_CPU_*). Then the user's order: the gem-defaults page (EDIT is free).

**Tests:** ./build.sh (checks ok; image 550 KB, SRAM 462.6 of 475 KB, .app_ram 1.5 KB: the benchmark's loop); ./build.sh --host then basic.txt, view.txt,
screens.txt pass; the splash by CHRYS_SPLASH=1 on the host (a black first frame, the white name at 4.8 s);
python3 base/tests/lcd_panel_test.py; a change to the layers: tools/renders/all_gems.py
(and k1_modes, gems, new_layers) rendered before and after, cmp. tools/shootout/build.sh fails to link (plat_core, plat_cpu2_*, now
plat_ticks24 not stubbed: old). base's lcd.c edits stay uncommitted in the submodule (charlesvestal/fm1-base). Every
commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE USER'S NOTES AFTER FLASHING; THE CPU; K1 FIVE RHYTHMS)

**The user's notes (2026-11-24, after flashing):** colours right with the new init; K2..K4 good; the arp good. The
splash: a pattern first, then black, then the splash. K1: more rhythms wanted; PULSE, RETRIGGER, REVERSE clicked;
RESONATOR STEPS very quiet. The CPU: ~90 % with everything at full and a chord on one instrument.

**Done this session:**
- **The splash's pattern**: lcd_panel's init has no reset, so the panel shows its memory from sleep out with the
  backlight already on. base/device/lcd.c lcd_init now keeps the backlight off from fm1_lcd_hw_init until the panel is
  filled black and on (+ a 20 ms frame). (Also ends the old brief flash.) The base submodule's edits stay uncommitted
  in it (base is charlesvestal/fm1-base), as last session's lcd_panel ones.
- **K1's clicks** (layers.c): RETRIGGER and REVERSE cut the live sound to 0 in a sample where they took over; now
  ly_live fades it (128 samples), each pitched repeat faded where it starts its 1/32 again. REVERSE's real fault (old):
  a backwards 1/8 read past the pattern buffer's span (186 ms) into what was being recorded, a jump mid-part; now a
  backwards part plays at most LY_RVMAX then fades to live (12 ms fade at the end: the attack comes last). GLITCH's
  backwards 1/16 the same at slow tempos. PULSE's duck was one sample; now ~3 ms. RESONATOR STEPS: Q 30 (was 60), its
  level matched to what comes in (x 6 at most). Checked by a second-difference click count on the renders.
- **K1 crackle as it comes on** (the user heard it in the renders: the first ~0.5 s): turning K1 steps through every
  choice before it, and a change of pattern swapped the effect in a sample (ECHO TAPS also played its buffer's stale
  sound). Now a change fades the old pattern out and the new in (pfade, 256 samples each way), the buffer is cleared
  when it comes back on, and K1's amount ramps a sample at a time (pat_a). The rest of it (the user still heard it):
  ECHO TAPS (and RETRIGGER, REVERSE, GLITCH, TAPE STOP) read back past what the buffer had recorded since it came on,
  silence then a step into the sound; now ly_pbf fades a read in over what is recorded (pfill). Checked by a peak-to-mean
  score per 50 ms against CHOP's (scratchpad peaky.py): the burst 0.5 s after K1 comes on is gone.
- **K1: ten patterns, three rhythms each** (the user: more KINDS, not more rhythms; 30 choices; CR_NPAT 10, CR_NRHY 3 =
  synth.h SYN_PAT_RHY): PITCH STEPS (LY_PSR / LY_PSI, two heads on the pattern buffer, LY_PSW), HALF-SPEED (LY_HSM /
  LY_HSS), SCRATCH (LY_SCM / LY_SCS / LY_SCT, silent where the record turns). Each its own lattice (the user chose
  new forms over sharing): QUASICRYSTAL (Fibonacci-spaced rows at five-fold, vw_fib), DENDRITIC (six frost arms of a
  hex net, vw_keep), TWINNED (an oblique cell's lean mirrored every two rows: a herringbone). cr_system maps patterns
  8..10 past AMORPHOUS (zones CR_QUASI, CR_DENDRITIC, CR_TWINNED); ZONE_GRID's repeats for them are guesses. Shots:
  view.txt k1-22-quasi, k1-25-dendritic, k1-28-twinned.
- **The CPU**: (1) every part whose preset has its own effects (layer floors) ran the whole layer chain all the time,
  idle parts too: now a part's layers sleep (LY_QUIET 3 s of silence in, its own sound under -56 dB) and wake on sound.
  Side effect: CRACKLE / hum under that level stop 3 s after the playing. (2) The plate ran after both cores; now this
  core runs it while the second renders, on the send a chunk (5.8 ms) late (synth.c SYN_RVD). Host: the render 0.6 ->
  0.3 % of real time. A part's layers still run on the core of its voices: one heavy part is one core's.

**Next session**: the user flashes and checks: the splash; K1's ten patterns (renders sent: k1-01-chop .. k1-10-scratch,
OFF then rhythms 1..3, a bar each); **the CPU on the device** (the same chord, everything at full: was ~90 %). If still
high: which gem and instrument; next levers: RESONATOR (4 combs), AM RADIO / OLD PHONE, CRACKLE, WOBBLE are the
heaviest layers (host); splitting one part's voices over both cores is Yehnah's track_render (large). Then, the
user's order: the gem-defaults page (EDIT is free).

**Tests:** ./build.sh (checks ok; image 543 KB, SRAM 458.6 of 475 KB); ./build.sh --host then basic.txt, view.txt
(K1 to 30, the new lattices' shots), screens.txt pass; python3 base/tests/lcd_panel_test.py. tools/shootout/build.sh fails to link (plat_core,
plat_cpu2_* not stubbed: old, not this session's). Every commit refreshes the emulator (localhost:8000) and the
installer (localhost:8001/install/).

## (archived) Start here (2026-11-23, latest: THE LCD INIT AS M-VAVE'S; THE USER FLASHES, THEN NOTES)

**Done this session:** a GitHub note (Sloop 3, confirmed 2026-11-22 on a newer and an older FM-1) found newer FM-1
panels show wrong colours with the short ST7789 init (reset, sleep out, RGB565, MADCTL, INVON, NORON) that Felucca,
m-bootloader and fm1-base send, and right ones with M-VAVE fm1-open's full sequence. CHRYSALITH sent the short one
(fm1.toml had no lcd_panel). Now: **lcd_panel = true** in app/fm1.toml, and with it base/device/lcd.c's LCD_SEQ is
fm1-open's sequence in its order (DISPOFF + 100 ms, SLPOUT + 120 ms, porch, gate, VCOM 0x18, supplies, 60 Hz, gammas,
MADCTL, RGB565, E7 0, brightness 0x51 FF, INVON last; no reset, no NORON; its window and INVOFF left out as Sloop
does). The update loader's screen (base/bsp/loader/ldr_screen.c SCR_PANEL; tools/build.py passes it the flag) the
same. base/tests/lcd_panel_test.py checks both byte for byte against fm1-open's table. Same as the note already: pins,
SPI1 transport, init at BAUD 4, the 0x2A/0x2B/0x2C window; view.c and splash.c untouched (they send rows through
cv_blit, one window and DMA a run). **Left as it is:** drawing at LCD_BAUD 0 (~44 MHz effective; M-VAVE draws at 12 MHz)
-- the next thing to try only if a newer unit still misbehaves; the backlight on from fm1_lcd_hw_init during the init
(a brief flash at boot, cosmetic). **Not seen on a device yet**: the colours on the user's FM-1 with the new init.

**Next session**: the user flashes, then gives notes (the screen's colours with the new init, K1's rhythms, K2..K4 from
the last renders, the splash, the arp). Then, the user's order: the gem-defaults page (EDIT is free). **Not measured
on the device**: the CPU with the new layers and heavy engines; the splash's frame rate.

**Tests:** ./build.sh (checks ok; image 538 KB, SRAM 456.0 of 475 KB); ./build.sh --host then basic.txt, view.txt,
screens.txt pass; python3 base/tests/lcd_panel_test.py. Every commit refreshes the emulator (localhost:8000) and the
installer (localhost:8001/install/).

## (archived) Start here (2026-11-23, later: K1 IN THREE RHYTHMS, THE SPLASH, THE ARP PAGE; THE USER FLASHES, THEN NOTES)

**Done this session** (the user's three asks):
- **K1: three rhythms a pattern** (56a4333): K1 steps OFF, CHOP 1..3, ECHO TAPS 1..3 .. REVERSE 3 (CR_NPAT 7 x CR_NRHY
  3 = CR_STEPS 21); the card's word "CHOP 2", its corner "1/7" the pattern, the eight discs the pattern's place. The
  rhythms (synth/layers.c's tables, the mode SYN_LM_PAT 1..21) are guesses, DESIGN §1.3 lists them. Renders sent:
  pad-k1-<n><pattern>.wav (tools/renders/gem_knobs.py --rhythms OUTDIR pad: a bar OFF, then rhythms 1, 2, 3 two bars
  each); levels within 3 dB of OFF.
- **The splash** (468ef2e, ui/splash.c): a 5.2 s film over view.c's lattice, whole screen: BISMUTH, K1 OFF, fading in
  (0.5 s), then K2, K3, K4 each 0 -> 100 over 1 s and staying [guess: cumulative; BISMUTH for its colours], then the
  name fading in over a dimmed band. APP_SPLASH: the platform's still boot screen is its first frame. Any touch skips
  it. In the web emulator it plays; in the host tests only with CHRYS_SPLASH=1 (their early shots); a GIF was sent (50 ms frames from the
  host). **Not measured on the device**: its frame rate (a whole lattice a frame; the film is timed by the clock, so
  slow frames skip).
- **The ARP page**: the ARP button (was NEW SEED LATER), section S_ARP, two pages: ARP (K1 MODE: OFF UP DOWN UP-DOWN
  DOWN-UP UP+OCTAVE CONVERGE DIVERGE PINKY THUMB WALK RANDOM REPEAT SKIP HOLD CHORD TURING, K2 RATE slow to fast 4 BARS
  .. 1/32, K3 OCTAVES 1..4, K4 GATE) and FEEL (K1 SWING, K2 CHANCE, K3 HOLD, K4 ORDER). set.arp[NT][8] (Yehnah's
  synth_part_arp order), taken from the preset when a new one is chosen (set.arp_of: the stamp), then the page's;
  SET_MAGIC CRY8 (old settings: defaults). Turning MODE while playing keeps the held notes (they were dropped).
  Render sent: arp-modes.wav. **NEW SEED needs another button** (FX ENV LFO EDIT are free).

**Next session** (the user, 2026-11-23): a GitHub note about the LCD screen, checked against what the firmware does
(the user gives the link; base/'s LCD code, lcd_init / lcd_sync / cv_blit, and how view.c and ui/splash.c send rows).
**Then**: the user flashes, then gives notes (K1's rhythms, K2..K4 from the last renders, the splash, the arp). Then,
the user's order: the gem-defaults page (EDIT is free). **Not measured on the device**: the CPU with the new layers and
heavy engines; the splash's frame rate.

**Tests:** ./build.sh (checks ok; image 534 KB, SRAM 455.9 of 475 KB); ./build.sh --host then basic.txt (its K1..K4
section rewritten for the new routes), view.txt, screens.txt pass. Every commit refreshes the emulator
(localhost:8000) and the installer (localhost:8001/install/).

## (archived) Start here (2026-11-23: CHANGE OF PLAN: EVERY YEHNAH ENGINE PORTED AS IT IS; THE NEW THREE DROPPED)

**The user (2026-11-23), on build 24's renders:** not into the sampled instrument sound. The new plan: **port all of
Yehnah's engines and sounds exactly as they are** (DESIGN.md §1.1, step 7). The user's answers:
- **PIANO, E.PIANO, BASS removed** (done: their engines, mv.c, inst_tables.h, app/inst/ files, tools/instruments/; the
  Salamander / Growlybass credits; in git at 15558b8). Image 340 KB, RAM 77.0 of 96 KB (was 88.5), pool unchanged.
- **The source: the user's working copy ~/JIANT** (838505be and its uncommitted changes of 2026-11-20), as DRUM was;
  every eng_*.c there differs from the pinned 8edf62d (app/yh/UPSTREAM.md, tools/yh_files.txt `jiant:` lines).
- **"Exactly": a preset sounds as on Yehnah**: Yehnah's voice layer comes with them (voice.c: ADSR, filter, LFO, glide,
  unison, VINTAGE; mod.c's matrix), and **presets that set Yehnah's arp play it**.

**Decided (the user, 2026-11-23): no doubling up, reuse ours.** Yehnah's FX and arp code are NOT ported. A preset's
part FX feed CHRYSALITH's own: P_DIST (+ P_DTYPE, P_DTONE) -> OVERDRIVE, P_CHOR -> CHORUS, the PHASER (P_PHAMT..) ->
PHASER, AUTO PAN -> AUTO-PAN, P_DLY -> DELAY (layers.c; the preset's amount is the layer's floor, the gems' controls on
top); P_REV -> the plate (as now); the arp (P_AMODE ARATE AOCT AGATE ASWING APROB AHOLD AORDER) -> NOTE REPEATS (app.c aids(), REPEAT PATTERN:
CLIMB, FALL, ... CHORD ARP). NOTE REPEATS is only part of an arp: 1..6 echoes after a played note, each by chance, on
the gem's grid; no rate in note values, octave range, gate, swing or hold. So it is EXTENDED into a full arp (those
added to it, a preset's values its settings, the gems' controls on top), not a second arp beside it.
The mappings' curves are a guess until the user A/Bs them against Yehnah's own renders.

**Next (the user, 2026-11-23): ALL of step 7 in ONE session, and Yehnah's preset browser in our style.**
1. Yehnah's voice layer into synth.c (voice.c's ADSR, filter, LFO, glide, unison, VINTAGE; mod.c's matrix; FM6 and DRUM
   keep ownenv / oneshot). Copied, not rewritten (app/yh/, tools/yh_files.txt `jiant:` lines, UPSTREAM.md).
2. Every engine with all its presets (~/JIANT/firmware/src/engines.c's table, preset_pack.h from Yehnah's
   tools/gen_presets.py): FMINI, JUNO, STRINGS, GUITAR, KALIMBA, MODAL, HYBRID, WHEEL, then ACID ANALOG DIGITAL VOICE
   (eng_formant) OMNI PLAITS VECTOR WSEQ VPS TERRAIN PHASE DRIFT LOFI NOISE ANIMAL. Each preset's FX and arp onto ours
   (above). Commit after each group passes the tests, so a reset mid-way loses little; watch RAM and the image per
   engine (GUITAR's KS lines, WHEEL's rotary; now RAM 77.0 of 96 KB, image 340 KB). The instruments: app/inst/, one a
   Yehnah engine, PRESET walking them as now; each preset's suited gem a guess, as before.
3. **The preset browser**, Yehnah's PRESETS page (~/JIANT docs/MANUAL.md "### PRESETS"; ui.c) redesigned in
   CHRYSALITH's style (the lattice page's look, app/ui/view.c, DESIGN.md §9.2): one list over every engine's sounds,
   NAME / TYPE / ENGINE, filtered by TYPE, jumping by ENGINE and LETTER, sorted ENGINE / TYPE / A-Z. No user presets or
   favourites yet (rule 7: nothing saved). It changes what the instrument is: show the user a host screenshot
   (app/build/host/*.png) of the proposed page before building it out, and wait.
4. Renders for the user: a few presets of each engine through CHRYSALITH beside Yehnah's own render of the same preset
   (~/JIANT tests/hostsim.c), posted as files (rule 3), to check they sound as on Yehnah.

**Where things are.** Engines: app/synth/synth.c (SYN_ENG, SYN_ENGI: Yehnah's engine numbers), app/inst/ (one file an
instrument, inst.h IN_*); Yehnah's engine table: ~/JIANT/firmware/src/engines.c. Layers: synth/layers.c, DESIGN.md
§1.4. Gems: crystal/crystal.c, §1.3. Renders: tools/renders/*.py SCRIPT.txt, then
`app/build/host/chrysalith_host SCRIPT.txt OUTDIR`.

**Tests:** ./build.sh (checks ok; image 340 KB, RAM 77.0 of 96 KB, pool 332 of 344 KB); ./build.sh --host then basic.txt,
view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer (localhost:8001/install/).

## Start here (2026-11-23: STEP 6, PIANO, E.PIANO, BASS BUILT IN C (BUILD 24); NEXT: THE USER LISTENS)

**Built (build 24, host simulator and device build; not played on the device):** the three new instruments, each as
its prototype chosen by ear (2026-11-22), in app/synth/ (DESIGN.md §12.6):
- **PIANO** (eng_piano.c), preset GRAND: Salamander's fitted partials (the prototype's "B"), 40 components a zone (of up
  to 129: the low zones' residual about -29 dB, from C4 up all kept), two-pole resonators, the hammer's onset and thump.
- **E.PIANO** (eng_epiano.c), presets RHODES, SUITCASE (4.5 Hz tremolo), WURLI: the tine / reed modes and the pickups.
- **BASS** (eng_bass.c), preset FINGER: Growlybass's commuted waveguide, its loop at 22.05 kHz in 16-bit lines (the
  fits refitted for it), interpolated up; under E1 an octave up. (The files are named an octave high: E1 is "e2".)
- mv.c: float maths (no libm) and a voice arena shared across the parts (12 slots of 800 B, in RAM: a PIANO or E.PIANO
  voice one, a BASS voice three; the cheapest is stolen). instruments: app/inst/piano.c epiano.c bass.c (IN_PIANO
  IN_EPIANO IN_BASS after FM6 and DRUM: PRESET walks FM6 -> PIANO -> E.PIANO -> BASS). Suits [guess]: GRAND SELENITE,
  RHODES / SUITCASE PYRITE, WURLI BISMUTH, FINGER MALACHITE. Power-on sounds unchanged (FM6).
- tools/instruments/: gen_tables.py (-> app/synth/inst_tables.h; run with ~/fm1/.scratch-inst/venv, sources in
  ~/fm1/.scratch-inst/src), fit.py (the prototypes' fits, carried over), play.c + build.sh (the instruments on the
  prototypes' phrases, phrases/). Salamander's CC-BY credit: LICENSING.md and fm1.toml's credits (there is no about
  screen on the device yet).

**Checked against the prototypes' renders** (same phrases, 50 ms windows): levels within ~1-2 dB throughout, spectra
close (bass bands within ~1 dB after the 4-point interpolation). Levels set against FM6: RMS GRAND -19.5, RHODES -18.5,
WURLI -17.6, FINGER -20.4 dBFS on the phrases (TINE EP -16.6, ROUND BASS -24.1) [by ear: PN_GAIN EP_GAIN BS_GAIN].

**Rendered:** ~/fm1/renders/instruments/: piano-grand, epiano-rhodes / -suitcase / -wurli, bass-finger (dry, -20 dBFS
RMS) and beside each the prototype it came from (proto-*.wav), to A/B.

**Not done / not known:** the device's CPU for them is unmeasured (host: PIANO about twice E.PIANO and FM6's TINE EP;
a note's start costs a burst: PIANO's thump peak and E.PIANO's peak are found by running ~2,000 samples ahead). RAM now
88.5 of 96 KB (the arena 9.6 KB), image 383 KB, pool unchanged. Each instrument's render set through the gems' controls
(tools/renders/layers.py) not made yet.

**Next: the user listens** to ~/fm1/renders/instruments (each against its proto-*), then picks: (a) fixes by ear;
(b) the render set of each new instrument under the gems; (c) step 7, the ports; (d) step 9, NEW SEED and GROW; or
the gems never rendered in rule 3's shape (OBSIDIAN, MALACHITE's / BLACK OPAL's / SELENITE's K2..K4).

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2. Eight gems: crystal/crystal.c
(CR_CRYSTALS), DESIGN.md §1.3; the aids: app.c aids(); the layers: synth/layers.c, DESIGN.md §1.4. Renders:
tools/renders/*.py SCRIPT.txt, then `app/build/host/chrysalith_host SCRIPT.txt OUTDIR`; the instruments alone:
`tools/instruments/build.sh && build/instruments/play OUTDIR`.

**Tests:** ./build.sh (checks ok; image 383 KB, RAM 88.5 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt (now ends walking PRESET into PIANO, E.PIANO, BASS and playing each), view.txt pass. Every commit refreshes
the emulator (localhost:8000) and the installer (localhost:8001/install/).

## Start here (2026-11-23: THE OTHER GEMS BY EAR DONE: BISMUTH, TOURMALINE, PYRITE APPROVED AT BUILD 23)

**Rendered** (tools/renders/gems.py -> ~/fm1/renders/gems/): per gem <gem>-k1.wav (OFF, then K1's seven choices, two
bars each) and <gem>-k2/k3/k4.wav (rule 3's shape, K1 off). BISMUTH and PYRITE on LEAD, TOURMALINE on CHORDS.

**The user:** BISMUTH good (all four). TOURMALINE: K1 voicings, K2 strum, K4 ring mod fine; LOOSE TIMING inaudible.
PYRITE: SATURATION inaudible, TAPE WEAR should be stronger (harmony, overdrive no notes).

**Changed (build 23):** LOOSE TIMING (app.c aids, seq_hook_on): notes up to 90 ms
late (was 28), velocities +-35% (was 20), and on CHORDS each note of a chord its own lateness (was the chord together).
SATURATION (layers.c): drive 1 + 8 sat (was 2.5), the top rounded to sat_a 0.25 (was 0.35), head bump 0.6 (was 0.35).
TAPE WEAR: the top to wear_a 0.13 (was 0.3), hiss 0.02 (was 0.004), dropouts to 0.1 at full (was 0.4) and about 2.7x
as often. Peaks unchanged (about 6000).

**Approved:** build 23, "all good" (the user). The topic is done.

**Next: the user picks**, from the earlier list: (b) step 6,
PIANO, E.PIANO, BASS in C; (c) step 7, the ports; (d) step 9, NEW SEED and GROW. The other gems (OBSIDIAN, MALACHITE's
K2..K4, BLACK OPAL's K2..K4, SELENITE's K2..K4) were never rendered in rule 3's shape: gems.py's render() takes any.

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2. Eight gems: crystal/crystal.c
(CR_CRYSTALS), DESIGN.md §1.3; the aids: app.c aids(); the layers: synth/layers.c, DESIGN.md §1.4. Renders:
tools/renders/*.py SCRIPT.txt, then `app/build/host/chrysalith_host SCRIPT.txt OUTDIR`. The host's `expect echoes /
twin / voicing / strum` show an aid is on (render diffs between passes are not sample-aligned: don't diff them).

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE RESONATOR BOWED (BUILD 20); ITS CHOICES SET A; CHORUS, SHIMMER, DELAY GOOD)

**Before.** Build 19 gave STIBNITE's K1 set A (ROOT, ROOT + 5TH, LOW, CHORD, HIGH, KEY DRONE, CLUSTER; HANDOFF-ARCHIVE.md
has the details). The user: "still doesn't really seem to be doing much ... different notes after a few of the chords,
but not many". Why: the combs only ring what the soft pads already play; LOW, HIGH, KEY DRONE had little to ring.

**What changed (layers.c HV_RES).** The combs are bowed: each also takes noise at the sound's level (y->renv, a
one-pole on |x|, 0.002), its share sqrt(1 - fb^2) (Newton, per block) so every comb rings alike, the whole bow
LY_RNZ 40 x 1/sqrt(combs) / the choice's level (RW), so it is alike whatever the choice. Measured (the scratch
subtraction): each choice's effect now about the dry's level (-4.6 dB ROOT .. +0.2 CLUSTER; was 6 .. 10 dB under).
K2 full: RMS ~+5 dB over OFF, peaks 7900, none clip. Device CPU not measured (a rand, an abs and four MACs a sample
more): check if sound headroom gets short.

**Sent** (rule 3's shape, tools/renders/resonator.py -> ~/fm1/renders/resonator/): res-choices.wav (OFF, then each
choice), res-amount.wav (OFF, 100 = K2 full, then down to 0 over eight bars).

**Next, in order:** (1) the user's note on res-choices / res-amount (LY_RNZ, RW to refine); (2) an instrument
character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text. Option (b) the plate on
core 1 only if sound headroom runs short. Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4
HEAT). Eight gems: crystal/crystal.c (CR_CRYSTALS: each gem's K1 mode, its choices, what K1 turns on and the amount),
DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Renders: tools/renders/*.py SCRIPT.txt, then
`app/build/host/chrysalith_host SCRIPT.txt OUTDIR`; new renders take the shape in rule 3.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE RESONATOR'S CHOICES ARE SET A (BUILD 19); CHORUS, SHIMMER, DELAY GOOD)

**Before.** Build 18 made the resonator ring longer and louder: "better but still pretty close". The user picked set A
of the proposed choices (HANDOFF-ARCHIVE.md has the proposal and build 18's numbers).

**What changed.** STIBNITE's K1 (crystal.c; layers.c HV_RES): ROOT, ROOT + 5TH, LOW (the root's pitch class as low as
a comb reaches, 44 .. 88 Hz), CHORD (up to four of its notes; TRIAD and CHORD + 9TH gone), HIGH (the chord two octaves
up, damped less: 0.85, its delay 0.176), KEY DRONE (the key's tonic and fifth, from set.root via synth_chord_tune's
new ly_key, octave 3; not following the chord), CLUSTER. LOW, HIGH and KEY DRONE ring notes the chord barely has, so
each choice has a level (RW: LOW 1.7, HIGH 4.0, KEY DRONE 1.6, CLUSTER 1.15): all seven 6 .. 10 dB under the dry
(scratch measurement: the same passage with K1's turns as waits, subtracted). Peaks 6900, K2 full 7800: none clip.
Sent: ~/fm1/renders/k1-modes/k1-resonator-3.wav (OFF, then each choice, two bars).

**Next, in order:** (1) the user's note on k1-resonator-3; (2) an instrument character (the user is still deciding;
the frog was rejected), DESIGN.md §6/§9 older text. Option (b) the plate on core 1 only if sound headroom runs short.
Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4
HEAT). Eight gems: crystal/crystal.c (CR_CRYSTALS: each gem's K1 mode, its choices, what K1 turns on and the amount),
DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Renders: tools/renders/*.py SCRIPT.txt (k1_modes.py: the
four K1 modes), then `app/build/host/chrysalith_host SCRIPT.txt OUTDIR`; new renders take the shape in rule 3.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE RESONATOR RINGS LONGER AND LOUDER (BUILD 18); CHORUS, SHIMMER, DELAY GOOD)

**The user on the k1-* WAVs:** chorus, shimmer and delay good; the resonator "couldn't tell much difference".
Measured (scratch: the same passage with K1's turns replaced by waits, subtracted): the resonator was ~14 dB under the
dry, its choices within ~3 dB of each other. A comb's ring was set in periods (feedback 0.9 + 0.085 x), so a high note
died in a fraction of a second, and the in-loop damping's 0.8-sample delay left the combs flat (half a semitone on
the shortest).

**What changed (layers.c, HV_RES).** Every comb rings as long: T60 = 1 s + 3 s x the amount (2.4 s at K1's 45),
feedback 10^(-3 period / T60) (a cubic of exp, per block); its input 0.06 + 0.5 (1 - feedback); the period less
0.818 (the damping's delay); the wet 0.35 (was 0.15). Now ~6-9 dB under the dry, the choices ~4 dB apart; peaks
6900 (K2 full: 7800), none clip. Sent: ~/fm1/renders/k1-modes/k1-resonator-2.wav (compare k1-resonator.wav). Not
changeable here: on the demo's triads TRIAD and CHORD are the same notes (a chord of four would differ), and a comb on
the root already rings its octaves, so OCTAVES is close to ROOT. If the user still can't tell them apart, propose
other choices (theirs to pick).

**The user on k1-resonator-2:** "better but still pretty close"; asked for suggestions beyond TRIAD and CHORD. Proposed
(chat, 2026-11-23), awaiting their pick, nothing built: the choices that differ are ones that ring notes the chord
doesn't have, or a register it isn't in. Keep ROOT, ROOT + 5TH, CLUSTER; candidates for the other four: LOW (the
root two octaves down: a buzzing body), HIGH (the chord two octaves up: a glassy halo), KEY DRONE (the key's tonic and
fifth, set.root, not following the chord: a pedal the chords move against), SUS (root, 2nd, 4th, 5th), ADD 6/9 (root,
2nd, 6th: open, pentatonic), CHORD (one slot for the triad / chord). Then render OFF and each choice.

**Next, in order:** (1) the user's pick of resonator choices; (2) an instrument character (the user is still deciding;
the frog was rejected), DESIGN.md §6/§9 older text. Option (b) the plate on core 1 only if sound headroom runs short.
Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4
HEAT). Eight gems: crystal/crystal.c (CR_CRYSTALS: each gem's K1 mode, its choices, what K1 turns on and the amount),
DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Renders: tools/renders/*.py SCRIPT.txt (k1_modes.py: the
four K1 modes), then `app/build/host/chrysalith_host SCRIPT.txt OUTDIR`.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE K1 MODES RENDERED FOR LISTENING; THE CHOP ON THE BAR APPROVED)

**Settled.** Build 17's chop on the bar: "Chop 2 is good" (the user). Its notes are in HANDOFF-ARCHIVE.md.

**Sent, awaiting the user's ear.** tools/renders/k1_modes.py renders four WAVs (~/fm1/renders/k1-modes/), 90 BPM,
two bars with K1 at 0 then K1's seven choices two bars each, K2..K4 at 0 (only what K1 turns on with it):
k1-resonator (CHORDS on STIBNITE, L_RES 45), k1-chorus (CHORDS on MALACHITE, L_CHORUS 45), k1-shimmer (LEAD on
BLACK OPAL, L_SHIMMER 40), k1-delay (LEAD on SELENITE, L_DELAY 45; a phrase shows the rhythm better than held chords:
a default). Peaks ~6000 of 32767, none clip. The choices' names: crystal.c's table.

**Next, in order:** (1) the user's notes on the k1-* WAVs (choices to change, the K1 amounts 40/45 to refine);
(2) an instrument character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text. Option
(b) the plate on core 1 only if sound headroom runs short. Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4 HEAT).
Eight gems: crystal/crystal.c (CR_CRYSTALS: each gem's K1 mode, its choices, what K1 turns on and the amount),
DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Renders: tools/renders/*.py SCRIPT.txt, then
`app/build/host/chrysalith_host SCRIPT.txt OUTDIR`.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE CHOP STARTS ON THE BAR (BUILD 17): "CHOP 2 IS GOOD")

**What changed.** The chop was tempo-synced but free-running (its phase from whenever the layer came on). Now, while
the transport plays, its phase is set every block from the playhead: seq_playhead() (seq.c: ticks since step 1, the
fraction included, modulo 12 bars) -> app_render -> synth_bar_pos() -> lay_block (layers.c; lay_block got `at`, the
frames into the render, from synth.c). Every pattern's cycle divides 12 bars (the dotted one spans 3 bars), so each
pattern's downbeat is the bar's. Stopped or counting in: free-running as before. Swing doesn't move the chop (the
grid is straight). DESIGN.md §1.4 says so.

**Checked (not by ear).** In tools/renders/new_layers.py's layer-chop, the chord on bar 2 lands on a gate opening, and
the level folded over the pattern is open in the first half after each bar (the WAV starts ~75 ms after PLAY: the
host's `tap` holds the button). Sent: ~/fm1/renders/new-layers/layer-chop-2.wav (compare layer-chop.wav). How it
sounds is the user's call.

**Next, in order:** (1) the user's note on layer-chop-2 if any; (2) the rest by ear if wanted (resonator notes,
shimmer interval, chorus kinds, delay rhythms: the K1 modes; step2-*.wav covered some at 50); (3) an instrument
character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text. Option (b) the plate on
core 1 only if sound headroom runs short. Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4 HEAT).
Eight gems: crystal/crystal.c, DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Each gem's HEAT etc. route:
crystal.c's table (RING MOD: STIBNITE / TOURMALINE HEAT; PHASER: MALACHITE HEAT; WAVEFOLDER: OBSIDIAN HEAT; CHOP:
OBSIDIAN's K1, 85). Renders of the new layers: tools/renders/new_layers.py SCRIPT.txt, then
`app/build/host/chrysalith_host SCRIPT.txt OUTDIR`.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: VW_STATS OFF; THE NEW LAYERS HEARD: RING, FOLD, CHOP GOOD; THE PHASER DEEPENED (BUILD 16): "GOOD NOW")

**What changed.** VW_STATS is 0 (app/ui/view.c): no readout under the head. Its `stats:` label needed an empty
statement (`stats:;`) to compile with the block gone. Build 15 = build 14 without the readout (ready to flash).

**Renders sent (the new layers, by ear):** tools/renders/new_layers.py SCRIPT.txt, then
`app/build/host/chrysalith_host SCRIPT.txt OUTDIR`. It records demo.txt's loop, then: layer-ring (CHORDS on STIBNITE),
layer-phaser (CHORDS on MALACHITE), layer-fold (BASS on OBSIDIAN): HEAT 0 -> 127 over two passes (~21 s), then held;
layer-chop (CHORDS on OBSIDIAN): LATTICE through the seven chop patterns, two bars each. Copies are in
~/fm1/renders/new-layers/. Levels are steady through each sweep (RMS -27..-34 dB, peak <= 0.19): nothing drops out or
clips. Not heard by Claude: how they sound is the user's call.

**The user's notes:** ring mod, wavefolder, chop: good. The phaser: "didn't get enough phase". Why: its wet mix was the
amount itself (~0.8 at HEAT 127: notches only ~-14 dB), four stages (two notches), 300..2700 Hz linear. Now
(synth/layers.c, build 16): six all-passes (three notches), 160..2560 Hz even in pitch (1000 Hz x g^2, g = 1 +/- 0.6
at full), 0.4 Hz, the mix even (notches full depth) from half way, feedback to 0.72. Level unchanged (RMS within 1 dB).
Sent: ~/fm1/renders/new-layers/layer-phaser-2.wav.

The user on layer-phaser-2: "Good now" (2026-11-23). All four new layers settled.

**Next, in order:** (1) the chop bar-synced (it is tempo-synced only); (2) the rest by ear if wanted (resonator notes,
shimmer interval, chorus kinds, delay rhythms: the K1 modes; step2-*.wav covered some at 50); (3)
an instrument character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text. Option (b)
the plate on core 1 only if sound headroom runs short. Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4 HEAT).
Eight gems: crystal/crystal.c, DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Each gem's HEAT etc. route:
crystal.c's table (RING MOD: STIBNITE / TOURMALINE HEAT; PHASER: MALACHITE HEAT; WAVEFOLDER: OBSIDIAN HEAT; CHOP:
OBSIDIAN's K1, 85).

**Tests:** ./build.sh (checks ok; image 347 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## Start here (2026-11-23: THE SYNTH'S PARTS ON TWO CORES (BUILD 12 FLASHED: AUDIO CPU -10 POINTS, b UNCHANGED; BUILD 13: LONGER SWEEP FRAMES, READY TO FLASH)

**What changed (build 12).** The second core is on (app/fm1.toml cpu2 = true, cpu2_fallback = true: a failure means
one core until power-off, no restart; app_init plat_cpu2_set(1)). app/synth/synth.c render_chunk: each 64-frame slice,
syn_c1 picks the parts the second core renders (by load: voices sounding + 1 a part, the lighter core each in turn,
this core starting at 3 for the plate; never DRUM, whose MACHINE / clock drum_mach_block runs on this core each CTL);
parts_into(core, mask, n) into that core's own sums (syn_sum[2][3][256]) and scratch; this core waits, sums, then
the click, the plate and the clip as before. yh_compat.h MC_CPU() = plat_core() (Yehnah's per-core fm6_bus_c,
dx_core). plat.h can't be included in synth.c (its clamp clashes with dsp.c's): the four calls are declared there.
Host renders (demo-*.wav, step2-*.wav) are bit-identical to before. VW_STATS's readout now ends "2c" (two cores) or
"1c" (one: it failed or didn't start).

**The user's numbers before (build 11):** "b" after a fast AGE turn: 41 ms (other knobs 0), 71 ms (knobs 100);
audio CPU 40-50 % playing at knobs 0, 60-70 % at knobs 100.

**The user's numbers (build 12, "2c" shown):** b after a fast AGE turn 39 ms (knobs 0; was 41), 80 ms (knobs 100; was
71). Audio CPU 30-40 % at knobs 0 (was 40-50), 50-65 % with every track at 100 (was 60-70). So the audio's share fell
~10 points, and b did not follow. Why (reasoning, not measured): core 0 waits for core 1 inside the audio interrupt, so
the two never run beside the drawing; b is a sweep's WALL time over several frames (view.c vw_work: one 6-band
vw_build a frame, then the frame's other work and its pacing), so it moves with frames, not only CPU.

**Tried and dropped (uncommitted):** the render's hot code in RAM (.c1_text) to keep it out of the instruction
cache the drawing uses. RAM code can't call the flash directly (R_PI32V2_LONG_JUMP_23M2 "relocation truncated": a
pointer is needed, as PLAT_FAR), and -O2 leaves ~20 helpers out of line (ly_rand/ly_sin/ly_q.. in layers.c; mulq15,
pitch_inc, clamp in dsp.c; fm6_sin, fm6_note_*, fm6_lfo_*, fm6_sync in fm6_core.c / eng_fm6.c, whose anonymous struct
types can't be declared ahead from synth.c): all of them would have to go to RAM too (~16 KB; edits to copied files).
clang here is 4.0.1 (no #pragma clang section).

**Build 13 (ready to flash): faster sweeps, option (a).** view.c VW_SWEEP_MS 11 -> 15: frames start every 16 ms at
most (main_fm1.c), so a sweep stopping at 11 ms left ~5 ms of each frame idle. No extra CPU (the same drawing in fewer
idle gaps; the audio interrupt comes first anyway); ripples / cards draw a little less often while a knob turns.
Likely helps most at knobs 0 (short chunks); at knobs 100 a 6-band build may already overrun the frame.

**Build 14 (ready to flash): AGE's shapes whole.** The user (build 13: "feels good"): at AGE 100 some shapes had
their tops cut. Not build 13's doing: vw_lattice skipped a point more than 14 px outside the strip being built, and
the second shape (k5) reaches sp x 0.36 = 17 px since the 1.5x zoom; now the margin is that reach + 3.

**The user's numbers (build 14):** b 35 ms at knobs 0 (build 12: 39), 61 ms at knobs 100 (80); the shapes whole.
Asked about AGE's order (one diagonal through each cell, then two lines across it while the diagonal fades): as
designed (vw_lattice k3 ties, then k4's finer net, t3 = 0.22 x (1 - k4)); explained, no change asked.

**Next, in order:** (1) done: the user flashed build 14 and reads b (knobs 0 / 100; build 12: 39 / 80 ms). If b barely
moves, leave it (the user: no more CPU for it); option (b) the plate on core 1 only if sound headroom runs short.
(2) VW_STATS off when the user says; (3) later: the sound of the new layers by ear (step2-*.wav were sent), the
chop bar-synced, an instrument character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older
text. Untried: fm1.toml cpu_clock = 396 (past stock, dev only).

**Where things are (the lattice page).** The CRYSTAL page is the lattice page (app/ui/view.c, DESIGN.md §9.2): K1
LATTICE, K2 AGE, K3 IMPURITY, K4 HEAT; sweeps from a 240 x 240 ink cache, K2..K4 glide (vw_bv); the user kept every
AGE part and the finer net's waves / bloom. Eight gems: crystal/crystal.c, DESIGN.md §1.3.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/), which the user flashes from (with m-bootloader).

## Start here (2026-11-23: THE LATTICE PAGE SMOOTH ENOUGH FOR NOW (BUILD 11, FLASHED: "pretty good"); NEXT: THE SECOND CORE FOR THE SYNTH'S VOICES)

**Where things are.** The CRYSTAL page is the **lattice page** (app/ui/view.c, DESIGN.md §9.2): the track's gem's
lattice (zoomed: VW_SP 48), K1 LATTICE (a choice), K2 AGE, K3 IMPURITY, K4 HEAT; note ripples in the open band
(44-144); head (gem icon, role, preset, instrument, chord) over the lattice, faint; four cards just above the page bar
(146-222); no pattern on this page (the user, 2026-11-23). Eight gems: crystal/crystal.c, DESIGN.md §1.3.

**How it draws:** a 240 x 240 ink cache in the canvas's spare memory; a change (track / gem / knob) starts a SWEEP
from a snapshot, down the bands it touches, six bands built a pass and each run shown at once, 11 ms a frame
(VW_SWEEP_MS; 6 otherwise); K2..K4 GLIDE (vw_bv: each sweep half way to the knob) so a detent shows as several
pictures; between sweeps only moving bands (ripples, sparks, a lit card). The user keeps every AGE part and the
finer net's waves / bloom (they cost ~half the build with knobs up; the user chose the look).

**The user's device numbers (build 11):** "b" (a sweep's ms, in the VW_STATS readout under the head) after a fast
AGE turn: 41 ms with the other knobs at 0, 71 ms with them at 100. Earlier: audio CPU 40-50 % playing at knobs 0,
60-70 % at knobs 100 (drawing gets what the audio ISR leaves).

**Next, in order:** (1) **the second core for the synth's voices** (base/docs/SECOND-CORE.md, base/device/cpu2.c,
plat.h plat_cpu2_*; h1 gets 34 -> 44 fps from it): the audio's share falls, so sweeps (71 ms at knobs 100) speed up;
keep VW_STATS on to measure before / after (ask the user for b and CPU at knobs 0 and 100 after flashing); (2) then
VW_STATS off when the user says; (3) later: the sound of the new layers by ear (step2-*.wav were sent), the chop
bar-synced, an instrument character (the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text.
Possible lattice speed-ups not taken (the user kept the look): the finer net plain (~40 % with knobs up). Untried:
fm1.toml cpu_clock = 396 (past stock, dev only).

**Tests:** ./build.sh (checks ok; image 345 KB, RAM 72.1 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/), which the user flashes from (with m-bootloader).

## Start here (2026-11-23: THE LATTICE PAGE, ELEVENTH BUILD (GLIDE, HEAD LATTICE) READY TO FLASH; NEXT: ITS SMOOTHNESS ON THE DEVICE, BY THE USER'S NUMBERS)

**Where things are.** The CRYSTAL page is the **lattice page** (app/ui/view.c, DESIGN.md §9.2 and its notes): the
track's gem's crystal lattice in its colours, reshaped by K1 LATTICE (a choice: OFF = the gem's own system, then 7),
K2 AGE (complexity, growing smoothly), K3 IMPURITY (straight -> waves, specks), K4 HEAT (bloom, fuzz, sparks); note
ripples; the gem's icon (soft, from the user's Gemini sheets: tools/gen_crystals.py -> app/ui/gem_icons.h), header
(gem, role, preset, instrument, chord), four anti-aliased cards, the 16-step pattern, page bar (T1..T4, pages, BPM).
Eight gems and the 0-is-the-preset knob model: crystal/crystal.c, DESIGN.md §1.3 (renamed layers §1.4; new layers and
modes in synth/layers.c). h1's gfx (app/h1, MIT; FB_H a variable, UPSTREAM.md) draws it.

**How it draws (the user wants it as smooth as h1):** a full-screen ink CACHE (240 x 240 bytes) in the canvas's spare
memory (cv_px; runs of <= 24 rows use its first 11.5 KB); a change (track / gem / knob, or another page drawing)
starts a SWEEP from a snapshot of the knobs (build 7): down the bands it touches (only the lattice's and cards' rows,
40-191, when K1..K3 moved; all for track, gem, HEAT's colours), each run built into the cache and shown at once,
~11 ms a frame; a knob still turning starts the next sweep from the top ("b" = a sweep's ms). Otherwise only the bands
that move are redrawn (cache copy + ripples/sparks in the open band rows 44-114, the pattern, a lit card), round from
where the last frame stopped. The lattice is only between the head and the pattern. play.c: on this page the touch
keys, chords, harmony maps, messages and the transport mark only their rows (the keys' readings flicker on the
device: they used to force whole redraws every frame).

**The user's device numbers so far** (VW_STATS readout under the head: full screens of rows a second, drawing's share,
"b" the last build's ms, audio CPU): build 5: idle 0 fps 0 %, CPU 14 %; playing, knobs 0: 7-9 fps 25-38 %, CPU
40-50 %; knobs 100: 8-10 fps 40 %, CPU 60-70 %; "definitely feels better". Their last notes (fixed in build 6, not
yet felt): AGE jumped in steps, IMPURITY moved in small steps. Build 6: "still not great": one detent at a time is
fine, a fast turn jumps from the 0 look straight to the 100 look (a build then a whole show took too long; numbers
hard to read, the lag only while turning). Build 7 sweeps instead (above): "a lot better"; what still felt odd: AGE's
shapes round the points grew in ~5 jumps. Build 8: the shapes (and AGE's other parts) grow over wider stretches of
the knob (k2 0.12-0.62), the points' positions computed once per gem / K1 (vw_nx/ny), a sweep builds six bands per
lattice pass (host bench: sweeps ~20-25 % cheaper). **Ask first:** how AGE's shapes grow on build 8, and "b".
(A host bench of a sweep's build / show cost: scratch only, not kept; build ~70 % of a sweep at AGE 64.)
Build 8: "better again". The user keeps every AGE part, the finer net's waves and bloom too (they cost ~half the
build with all knobs up, the outer shape ~11-15 %). Build 9: the pattern is off the page (the user: more room for
the lattice): cards at 146, open band 44-144 (ripples at its middle), the lattice 44-222; the playhead no longer
redraws anything here. The lattice is NOT behind the head (since build 6); the host bench: putting it back costs a
knob sweep ~+30-35 % (the head's six bands built and shown each sweep). The user: leave it off (maybe again once
the voices are on the second core).
Build 9 on the device: "b" ~29 ms at AGE 0, ~42 ms on a fast turn to 100; the picture "busy/small". Build 10: the
lattice zoomed 1.5x (VW_SP 32 -> 48, VW_R 12 -> 8: the node table 5.4 -> 2.6 KB); host bench: a sweep ~10-15 %
cheaper at knobs 0, ~35-40 % with knobs up. Build 10: "feels quite good"; AGE's shapes at the points still grew a
bit jaggy ("more steps from not bloomed to fully bloomed"); the user asked for the lattice behind the head again.
Build 11: K2..K4 GLIDE: the picture draws vw_bv (floats), each sweep half way to the knob (a unit at least), so a
detent's 4 (or 8) shows as several pictures; the lattice behind the head again (VW_LAT0 0; faint, fainter at the top,
as before build 6; a knob sweep ~+30 % for it). **Ask first:** how AGE's growth and the head look on build 11, and "b".

**Next, in order:** (1) the user's feel and numbers on build 6; if knob turns are still stepped: faster builds (fewer
nodes/edges at high AGE, node positions computed once a build, a lower-detail preview while a knob turns, or the
build over fewer rows) and/or smaller knob steps; (2) switch VW_STATS off once they're happy; (3) the second core for
the synth's voices (plat.h plat_cpu2_*; h1 gets 34 -> 44 fps from it; audio CPU is 60-70 % with every knob at 100);
(4) later: the sound of the new layers by ear (step2-*.wav were sent), the chop bar-synced, an instrument character
(the user is still deciding; the frog was rejected), DESIGN.md §6/§9 older text. Untried: fm1.toml cpu_clock = 396
(past stock, dev only). Yehnah's own screen fix was LCD_BAUD 12 -> 20 MHz; fm1-base already runs ~44 MHz.

**Tests:** ./build.sh (checks ok; image 346 KB, RAM 69.5 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass; demo.txt renders step2-*.wav. Every commit refreshes the emulator (localhost:8000) and the
installer (localhost:8001/install/), which the user flashes from (with m-bootloader).

## Start here (2026-11-23: THE LATTICE PAGE AND THE EIGHT GEMS; FLASHED ONCE, THE USER'S NOTES DONE, SECOND BUILD READY TO FLASH; NEXT: THE USER FLASHES AGAIN AND READS THE NUMBERS)

**The user's notes on the first flash, done** (DESIGN.md §9.2 "After the first flash"): the lattice no longer drifts
(it jumped back: its offset wrapped by a screen distance); the page redraws only the 8-row bands that changed (a note's
ripple, HEAT's sparks, the playhead, a card), 96 rows a frame at most, h1's way (app/h1 gfx: FB_H a variable now); the
head shows the role, preset and instrument; the page bar T1..T4 left, the tempo right; K2..K4 4 a detent, 8 fast.
**VW_STATS is on** (ui/view.c): under the head, full screens a second, the drawing's share of the time, the audio's
CPU. Ask the user for those numbers at rest, playing, and turning a knob; switch it off once the page is smooth.
Not done: the second core (h1 gets 34 -> 44 fps from it; plat.h cpu2 jobs for the synth's voices).
Third build (same day): soft gem icons, IMPURITY as waves, the cards / bars / pattern drawn in anti-aliased ink, the
big words in h1's stroke font. Yehnah's screen-speed change was LCD_BAUD 4 -> 2 (12 -> 20 MHz, 2026-10-29); fm1-base
already runs it at 0 (~44 MHz). Untried here: fm1.toml cpu_clock = 396 (past stock; a dev build only).
The user's numbers on the third build: idle 6-8 fps at 99 % drawing, CPU 25 %; a page change 20-30 s; K2 full: the
bottom half never redrawn. Cause: play.c asked for a whole redraw whenever the touch keys' readings changed (always,
on the device), and chords played back did too; the work restarted at the top every frame. Fourth build: on the
lattice page those mark only their rows (the chord: the head), the work goes round from where it stopped (runs of 32
rows, about 6 ms a frame), the lattice culls its edges to the run, waves at most 8 segments, HEAT's bloom once an
edge. Next: the user's numbers again.
Their numbers on it: idle 0 fps 0 %, CPU 14 %; playing, knobs at 0: 11-13 fps, 43-46 %, CPU 40-60 %; knobs at 100:
2-3 fps, 97 %, CPU 65-75 % ("PRETTY laggy"). Fifth build: THE CACHE (ui/view.c): the still picture in ink (240 x 240
bytes) built once into the canvas's spare memory (runs of 24 rows take its first 11.5 KB) and again only when the
track, its gem or a control changes or another page drew; a moving row is the cache copied plus the moving ink
(ripples and sparks in the open band only, the pattern, a lit card). Ripples smaller; messages mark the head only.
The user asked whether to take the lattice from behind the head and the foot: with the cache that only speeds the
rebuilds (knob turns), not playing; their call after the numbers.
Numbers on it: idle 0/0 %, CPU 14 %; knobs 0: 7-9 fps, 25-38 %; knobs 100: 8-10 fps, 40 %, CPU 60-70 %: "definitely
feels better". Left: AGE jumped between steps, IMPURITY moved in small steps. Sixth build: AGE grows smoothly at one
spacing (ramps: centre points, shapes from nothing, ties reaching out, the finer net across, a second shape); the
specks fade in one by one; a build runs to its end from a snapshot of the knobs and is shown whole (no wipe), the next
starting from there; the lattice only between the head and the pattern (the user's idea); the readout's "b" is the
last build's ms.

### The first build's notes (still true)

**What changed** (the user's notes, this session; DESIGN.md §1.3, §1.4, §9.2 carry them):
- **Eight gems replace the crystals**: BISMUTH OBSIDIAN STIBNITE TOURMALINE SELENITE BLACK OPAL MALACHITE PYRITE
  (crystal/crystal.c: each its own system, two colours, a lattice palette, K1's choice, K2..K4's routes).
- **Every control starts at 0 = the preset, nothing added.** K1 LATTICE is a choice, a detent a step (OFF + 7; the
  picture's system and the gem's sound choice); K2 AGE, K3 IMPURITY (was PURITY, turned round), K4 HEAT are 0..127.
  No centre, no dead halves; the screen never says NOTHING (OFF at 0).
- **Effect names are generic, none from h1** (DUST -> CRACKLE, WOW -> PITCH WOBBLE, MUFFLE -> LOW-PASS, SWAY ->
  AUTO-PAN, DRIVE -> OVERDRIVE, ECHO -> DELAY ...). New in synth/layers.c: RING MOD, PHASER, WAVEFOLDER, CHOP, and the
  layers' modes (synth_layer_modes: the delay's rhythm, the chop's pattern, the resonator's notes, the shimmer's
  interval, the chorus's kind); the delay stores every 2nd/4th sample when long, so a 1/4 fits. app.c: HARMONY
  intervals, CHORD VOICING's seven, REPEAT PATTERN's seven.
- **The CRYSTAL page is the lattice page** (ui/view.c): the lattice full-screen in the gem's colours, drawn with h1's
  gfx (app/h1, FB 240 x 144) straight into cv_px and coloured in place; icon, track, chord, instrument line, four
  cards, the 16-step pattern, the pages (the system name sits in K1's card, not by the page names). A strip a frame.
- Gone: the grotto view (scene_art.h removed; the jpg and gen_scene.py kept), the frog prototype (the user didn't like
  it; a copy was left in the session's scratchpad only).
- Gem icons: tools/gen_crystals.py (sheets in assets/crystals/src -> pieces in assets/crystals/out; --icons ->
  app/ui/gem_icons.h).

**Tested**: ./build.sh (all checks ok: no 64-bit multiply beside a load, no soft-double; image 334 KB, RAM 69 of 96 KB,
pool 332 of 344 KB), basic.txt and view.txt pass (both rewritten for the new controls), demo.txt renders step2-*.wav
(the new controls under the power-on gems). **Not done**: flashed; the page's frame time and CPU on the device;
anything heard by the user (step2-*.wav sent); sound tuning of the new layers; the chop is tempo-synced but not
bar-synced.

**Next**: the user flashes (installer http://localhost:8001/install/ after this commit's refresh) and reports. Likely
follow-ups: the frame rate on the device (fewer edges, or only the moving parts redrawn), the routes by ear, the
character for each instrument (the user is still thinking about it), DESIGN.md §6/§9 older text.

## Start here (2026-11-23: THE EMULATOR AND THE LOCAL INSTALLER WORK; NEXT TOPIC: THE SPLASH AND CRYSTALS GROWING WITH THE NOTES)

**Test then install** (README.md): `./test.sh` builds the browser emulator and serves it (http://localhost:8000/, click "Switch on");
`./install.sh` builds a release package (app/build/chrysalith-0.1.fwsc), the site (build/site) and serves it (http://localhost:8001/install/,
Chrome or Edge). Both run in WSL and find Emscripten in ~/emsdk (6.0.13; not in base/.toolchain: setup_toolchain.sh has no emsdk step;
tools/emsdk_env.sh puts it on PATH). tools/serve.py is the no-cache server. app/fm1.toml now has author, description, tags, install,
screenshot (docs/img/screen.png), which a release build needs. Verified: the emulator shows the starting page in the browser pane; the
installer page serves (200). NOT tried: installing onto the FM-1 from the page, sound in the emulator, the cosmetic 404s (fonts, reader).

**The starting page** (committed): app/ui/view.c, scene_art.h (tools/gen_scene.py from assets/scene/grotto.jpg), tests app/tests/view.txt.
Still to do: the splash, crystals growing with the notes, the other pages in the same look; the redraw time and CPU are not measured on the device.

## Start here (2026-11-22: THE STARTING PAGE: the CRYSTAL page and its crystal view BUILT in the host simulator and as a device build, committed, not pushed, not played on the device; NEXT: the SPLASH, then crystals growing with the notes)

**Where things are.** As before: repo ~/fm1/crystal-fm1 in WSL, venv ~/fm1/venv, builds inside WSL (;
quote-heavy scripts go in a file). docs/DESIGN.md §9 is the page. Nothing has run on the FM-1 since step 1.

**What this session built** (the old Start here, step 6a, is in HANDOFF-ARCHIVE.md):
- **The art direction** (the user's): a pixel-art crystal grotto as the backdrop, each track's crystal growing all over it (not a row), the
  selected track's clusters glowing in full colour; bright and colourful, not dark; each crystal unique and like its real mineral. Made
  with Claude Design (canvas claude.ai/artifact/UP6TcLmAav5MaquZRh3shU: only a layout study; its art was poor) and an image generator
  (the user's scene PNG, assets/scene/grotto.jpg: the generator's terms are not recorded yet: note them in LICENSING.md).
- **tools/gen_scene.py** turns the scene into app/ui/scene_art.h (240 x 240, 64 colours, a byte a pixel, 57.6 KB in flash).
- **app/ui/view.c** (included by play.c before draw()): view_draw() draws the CRYSTAL page in two strips (rows 0..143, 144..239):
  scene, then 12 clusters (V_AT: x, y, direction, size, track; three a track, far to near), each in code from facets with its
  crystal's own form (quartz prisms, obsidian blades with red cracks, amber drops, jade boulders, moonstone cabochons with a sheen
  band, sunstone blocks with glints, star sapphire barrels with a six-ray star, bismuth hopper terraces), a rocky foot sampled from
  the scene's colour, then the panel (dimmed head and foot, text, K1..K4 bars, page row). K1 LATTICE: points, width, lean; K2 AGE:
  length and colour depth; K3 PURITY: clear to milky with specks; K4 HEAT: glow, sparkles, obsidian's cracks. Rotation by a 64-step
  sine table; integers only (the 64-bit multiply erratum). Other pages still use the old header / chord / bottom.
- **app/tests/view.txt** takes the screenshots (run: app/build/host/chrysalith_host app/tests/view.txt app/build/host/view).
- Device build: image 362 KB, RAM unchanged (63328 B), pool unchanged (the canvas is shared).

**Not done / not verified**: the splash (power-on: a frame of the main page with the crystals starting to grow; none yet: the page
opens straight on CRYSTAL); crystals growing / flashing with each note played (§9.3; the spec's hex automaton is not used: the cave
view replaced it, update §9.2-9.3); the other pages (TRACK, TRACKS, MIXER, SCALE, GLO, SPACE) in the same look; redraw time on the
device (each frame is ~12 clusters, polygons and glows: measure; the page redraws on change only); jade and bismuth could still
look better; the unselected tracks default to quartz / jade so the cave is mostly blue-green until a crystal is changed.

## Start here (2026-11-22: BUILD STEP 5, THE CHEAP LAYERS, BUILT IN THE HOST SIMULATOR AND AS A DEVICE BUILD, committed, not pushed, not played on the device; NEXT: THE USER LISTENS TO ~/fm1/renders/step5, THEN THE HEAVY LAYERS OR TUNING)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv. Run git and the builds inside
WSL (from Windows: `wsl -d Ubuntu -- bash -lc '...'`; quoting: put scripts with apostrophes in a file; from Git Bash
set MSYS_NO_PATHCONV=1). Install from Windows PowerShell: `py \\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d, pinned for FM6 and the chords), ~/JIANT (Yehnah's newer working copy: never edit it).
docs/DESIGN.md is the design (§1.4 the layers). Nothing has run on the FM-1 since step 1.

**What step 5 built** (DESIGN.md §1.4, §12.5):
- app/synth/layers.c (included by synth.c): per part, between its voices and the mix, in this chain order: SAT (tape
  saturation: compression, highs rounded, head bump), DRIVE (tanh with a little bias, level kept), WOW (a modulated delay:
  wow 0.55/0.93 Hz + flutter 6/10 Hz), WEAR (top fading, hiss, random dropouts), CRUSH (bits 15..4, sample hold), MUFFLE
  (two poles, 22 kHz..440 Hz), DUST (crackle + hiss scaled by the playing), CHORUS (two taps, left / right: the part turns
  stereo here), SWAY (L/R tremolo, 3.2 Hz), ECHO (ping-pong, a 1/16 a side, dark feedback, rings out slowly). All layers 0:
  the stage is skipped and the sound is the instrument's exactly. synth.h: synth_layers(part, float[SYN_NLAYERS]),
  synth_echo_time(samples) (app.c: a 1/16 = 48 ticks, from transport_apply), synth_send(part, n) (the track's reverb send;
  replaces synth_shape). The dry sum is stereo now (dry / dryr in render_chunk). Memory: ly_t and the echo lines live in
  the pool (ECHO 2 x 16 KB a track, WOW / CHORUS lines): **pool 325688 of 344064 B** (18 KB left); RAM 63104 of 98304.
- The sound verbs are gone: crystal.h's enum is L_WOW..L_ECHO (layers, 0..1) then the aids (A_*); cr_verbs(crystal, dev,
  role, vec) (no fallbacks; DRUMS' aids still remap onto GHOST RATCHET GROOVE FLAM); inst_t is {name, engine, suit} (inst/fm6.c,
  inst/drum.c: no map); synth_operators / synth_wobble / synth_flaw / synth_shape, the FLAW level and the level
  compensation are removed. A_DRIFT and A_GATE stay (aids).
- crystal.c's table: each crystal's four, from §1.4's sketch, layers not built yet standing in as the nearest cheap one
  (shimmer / freeze / resonator as CHORUS and ECHO, fold as DRIVE, ring mod nowhere): QUARTZ L echo+voicing, A tape sat, P
  below dust / above chorus+quant, H sway; OBSIDIAN L echo, A dust+muffle, P below crush / above quant+gate, H drive; AMBER
  L wow, A sat+wear, P below dust+drift, H drive+a little muffle; JADE L sat, A chorus+sway, P muffle, H drive; MOONSTONE L
  grid, A chorus+echo, P below wow, H note echoes+chorus; SUNSTONE L voicing+twin, A strum+chorus, P quant, H drive+sat; STAR
  SAPPHIRE L twin+voicing+echo, A chorus+echo, P below wow, H grains+sway; BISMUTH L grid+echo, A repeats, P below crush+quant,
  H grains+drive. **All first guesses: the user's ear decides.**
- Tests (basic.txt): the centre has no layers (`expect layers 0`), QUARTZ L / P / H turn on echo / dust / chorus / sway
  (`layerN`: layer N x 100); host and device builds pass.
- Renders: tools/renders/layers.py OUTDIR -> ~/fm1/renders/step5, 8 WAVs (one a crystal, ~104 s, 18 MB: all four tracks on
  that crystal; CHORDS, BASS, LEAD, DRUMS in turn; each control centre (CHORDS only), full up, full down).

**Not done**: the heavy layers (resonator, shimmer, grains, freeze) and the rest of §1.4's list (tape VARISPEED, RADIO, FOLD,
PHASER, REVERB, RING MOD, FORMANT, STUTTER, DUCK, OCTAVE, beds), measured on the device; the layers' CPU on the device (none
measured: every layer on at once on four tracks is the worst case); both cores; the voice budget; the layers' levels (the
sat / drive keep a 0.5 sine's level, the rest by ear); the screen does not name the layers yet (the crystal view, step 8).

**NEXT**: the user's notes on the renders (which layers, amounts and routes to change: crystal.c's table; layers.c's
constants), then the heavy layers or the next topic of step 6.

## Start here (2026-11-22: BUILD STEP 3, THE TRACK MODEL, BUILT AND COMMITTED, not pushed, not yet on the device; THE SWEEP RENDERS SENT; NEXT: THE USER'S NOTES ON THE SWEEPS, THEN BUILD STEP 4, DRUM)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv. Run git and the builds inside
WSL (from Windows: `wsl -d Ubuntu -- bash -lc '...'`; quoting: put scripts with apostrophes in a file). Install from
Windows PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d, pinned for app/yh), ~/JIANT (Yehnah's newer working copy, the user's SMPL kits; never edit it).
docs/DESIGN.md is the design (fourth version). Nothing has run on the FM-1 since step 1.

**What step 3 built** (DESIGN.md §12.3):
- Per track a ROLE (CHORDS / BASS / LEAD / DRUMS, at most one DRUMS: refused with `DRUMS IS TRACK n`; a role change on
  a recorded track asks, OCT+ clears it), an INSTRUMENT (app/inst/: FM6 only so far) with a preset, a CRYSTAL. Power-on
  as §2 with FM6 stand-ins: CHORDS TINE EP QUARTZ, BASS ROUND BASS JADE, LEAD FM KALIMBA MOONSTONE, DRUMS WOOD BARS
  QUARTZ (chromatic stand-in till step 4). Settings magic CRY6 (old settings load defaults: rule 7).
- app/crystal/crystal.c: the eight crystals' routes (`{verb, amount %, side}`, up to five a control), the verb vector
  (12 sound verbs + the aids ECHO GRID REPEATS TWIN VOICING STRUM QUANT GATE DRIFT GRAINS), the sound fallbacks of §1.2
  and the role's aid fallbacks [guess: CHORDS TWIN -> VOICING; BASS/LEAD VOICING -> TWIN, STRUM -> looser QUANT; DRUMS
  keeps only QUANT GATE DRIFT till its own aids in step 4], order/strain (kept for the view and generation), the dice.
  character.c and controls.c are gone.
- app/inst/fm6.c: FM6's verbs (header lists each). New synth calls for them (synth.h): `syn_ops_t.car_rate` (damped
  DECAY), `.body` (BODY above), `synth_wobble` (WOBBLE: vibrato above, wow below), `synth_flaw` (per-key detune; the app
  adds per-key level), `synth_colour` (SPACE's COLOUR: clean / tape / drive).
- app.c: aids per role (echoes climb or, REPEATS below, fall; grains; twin; voicing incl. close below; strum up / down;
  humanised playback with QUANT below; gate), bleed (§5) on PURITY. Per-track key maps (KEYS and BASE per track).
- Pages (§9.1): HOME CRYSTAL / TRACK (ROLE INSTRUMENT CRYSTAL SPACE-send) / TRACKS / MIXER; SCALE: SET ROOT KEYS BASE;
  GLO: GLO / SPACE (SIZE TONE COLOUR MASTER, MASTER -30..0 dB). The header shows the selected track's crystal.
- Tests: app/tests/basic.txt covers the step 3 pages and routes; demo.txt's stone renders removed.
- **tools/renders/sweeps.py OUTDIR**: the firmware in the host simulator, one preset (TINE EP) on CHORDS, each control
  swept 0 -> 127 under each crystal over nine chords (the fifth at the centre). Renders in ~/fm1/renders/step3 (32 WAVs,
  sent to the user). A probe (isolated chords at 0 / 64 / 127, band levels) found every control moving the sound by
  2..27 dB on both sides under every crystal (the plate's own modulation is ~1 dB); first-guess route additions made
  for that: QUARTZ PURITY above BRIGHT +35, MOONSTONE PURITY above STRIKE -70 / SWELL +40, SUNSTONE PURITY above BODY
  +50, STAR SAPPHIRE PURITY above DECAY +40 (all marked in crystal.c).

**Not done / left as guesses**: §5's HEAT role lean (dropped: it would move the centre off the preset); the override
table (crystal x instrument) not needed yet; the crystal view (step 7); NEW SEED / GROW (step 8). Humanised playback
skips the twin and echoes of a late note.

**NEXT**: the user's notes on the sweeps (refine routes / reaches in crystal.c and inst/fm6.c, re-render with
sweeps.py), then **build step 4**: DRUM ported (SMPL, DRUM-X, LCD-4) and the DRUMS role's keys (§2.3) and aids (GHOST
RATCHET GROOVE FLAM in cr_verbs' role table), both cores (mc_split), the budget measured on the device.

## Start here (2026-11-22: CRYSTALS, ROLES AND THE INSTRUMENTS AGREED; docs/DESIGN.md REWRITTEN (fourth version) AND COMMITTED; NEXT TOPIC: BUILD STEP 3, THE TRACK MODEL)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv. Run git and the builds inside
WSL. Install from Windows PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d, pinned for app/yh) and **~/JIANT (Yehnah's newer working copy: the user's SMPL drum kits, uncommitted
work there; its build/yehnah.elf sizes the engines; never edit it)**. Nothing has run on the FM-1 since step 1.

**docs/DESIGN.md is the design (fourth version, agreed 2026-11-22)**: per track a ROLE (any mix of CHORDS / BASS /
LEAD, at most one DRUMS, the kit only on DRUMS; a role change on a recorded track asks, then clears it), an INSTRUMENT
with a preset, and a CRYSTAL. The project-wide stone is gone (the user: it was never meant to stay). A crystal's habit /
inner structure / chemistry / response to energy choose the verbs LATTICE / AGE / PURITY / HEAT move (§1.3); each
instrument says what each verb means in its own physics (§1.2), with fallbacks so no knob is dead. The verbs' reaches
and the crystals' routes are first guesses (the user: "happy for you to have a first guess"), refined by ear.
**Every Yehnah engine and its presets comes across** (the user, flash allowing: it does, §10).

**The evidence** (outside the repo): `C:\Users\USER\AppData\Roaming\Claude\side-session-notes\local_7a6178d4-53bf-467a-b02f-3fc82094efd0\`
(WSL `/mnt/c/Users/USER/AppData/Roaming/Claude/side-session-notes/local_7a6178d4-53bf-467a-b02f-3fc82094efd0/`):
PROPOSAL-instruments.md (v7 = what became DESIGN.md §1-§3; v6 = the instruments), renders-v3/, renders-v4/,
renders-ab/. Prototypes (host, Python): ~/fm1/.scratch-inst/inst/*.py (piano / partials, epiano, waveguide ...).

**NEXT TOPIC: build step 3, the track model (DESIGN.md §12.3).** Per track ROLE, instrument and crystal; app/crystal/
crystal.c (the eight crystals' routes, side, fallbacks, the verb vector) replacing character.c; app/inst/ with FM6's
verb mapping (FM6 has every verb: STRETCH = §3.4's ratio species, BEAT = DTUN, DRIVE = FB ...); the hidden values kept
only for the view and generation (§3.1); the TRACK, SCALE (KEYS / BASE per track) and GLO SPACE pages (§9.1); the
stone removed (character.c, the STONE page). Renders: one FM6 preset with each control swept under each crystal,
posted to the user (rule 3). Defaults chosen: power-on as §2; until DRUM is ported (step 4) the DRUMS track plays
step 2's FM6 kit stand-in.

## Start here (2026-11-22: THE INSTRUMENTS RESEARCHED, RENDERED AND CHOSEN BY EAR; NOTHING BUILT IN THE REPO; NEXT TOPIC: THE CRYSTALS (and the roles), THEN THE DESIGN.md REVISION)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv. Run git and the builds inside
WSL. Install from Windows PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d, pinned for app/yh) and **~/JIANT (Yehnah's newer working copy: the user's SMPL drum kits, uncommitted
work there; never edit it)**. docs/DESIGN.md is the design as agreed BEFORE the change of plan; the build is at step 2
(96cfa09, a checkpoint: see HANDOFF-ARCHIVE.md for what step 2 built). Nothing has run on the FM-1 since step 1.

**The change of plan (the user, 2026-11-22)**: (1) real instruments with quality presets instead of FM6 stand-ins;
(2) a CRYSTAL chosen per track decides how LATTICE / AGE / PURITY / HEAT act on its instrument; (3) any instrument on
any track; (4) each track picks its role (CHORDS / BASS / LEAD / DRUMS: any mix, at most ONE DRUMS track), the role sets
the key layout. DESIGN.md §0-§3, §8, §9.1, §12 need revising for these (propose, then the user agrees: rule 2).

**The proposal and its evidence** (outside the repo, in the shared notes folder
`C:\Users\USER\AppData\Roaming\Claude\side-session-notes\local_7a6178d4-53bf-467a-b02f-3fc82094efd0\`, from WSL
`/mnt/c/Users/USER/AppData/Roaming/Claude/side-session-notes/local_7a6178d4-53bf-467a-b02f-3fc82094efd0/`):
`PROPOSAL-instruments.md` (v6 at the top = the decided instrument list; v4.4 = the crystals proposal; v4.5 = roles;
v4.2 = the drum machines; v3/v2 = research: FM-1 firmwares, free sample libraries, licences, flash and CPU), renders in
`renders-v3/` (drum machines, Yehnah engines), `renders-v4/` (A/B per instrument, README index), `renders-ab/` (one file
per instrument, each version in turn).

**Decided: the instruments (by ear, 2026-11-22)**: PIANO = new fitted-partials piano (each partial 3 damped components
fitted by matrix pencil to Salamander Grand recordings, CC-BY 3.0: credit; 14 KB tables; a synthesised hammer).
E.PIANO = new Rhodes model (tine modes, tone bar, nonlinear magnetic pickup) + Wurli model. BASS = new commuted
waveguide calibrated from Karoryfer Growlybass (CC0, 12 KB). From Yehnah (ports): GUITAR (NYLON + the ELEC presets),
KALIMBA (FiMba-1), MODAL (marimba, vibes, glock), FMINI (FMini-1 Minimoog: synth bass / lead / brass / winds /
strings / harp), JUNO, HYBRID, STRINGS (Solina), DRUM (SMPL the user's kits + DRUM-X + LCD-4), FM6 kept; WHEEL organ
proposed, not discussed. No VSCO samples (the user doesn't need realistic strings / brass / winds). Sample data ~76 KB,
code ~120-150 KB (estimates): fits the app slot (~375 KB free); the resource region (fm1-base `resources = FILE`, as
Yehnah's res.c) stays free. Both cores to be used as Yehnah does (fx.c mc_split: tracks to the less loaded core by
measured time; plus splitting a heavy track's voices).

**The prototypes** (host only, Python, in ~/fm1/.scratch-inst: inst/*.py, its own venv, downloaded sources in src/ ~515 MB,
never committed): piano.py, partials.py, waveguide.py, epiano.py, kalimba.py, looped.py, more.py, ab.py; Yehnah renders
via ~/fm1/.scratch-jiant/phrase (a phrase player over JIANT's hostsim). They become tools/instruments/ and C engines
when built.

**NEXT TOPIC: the crystals (then confirm the roles), then propose the DESIGN.md revision.** The user's intent: the
crystal's shape / structure / chemistry decides how the four knobs change the sound, considered per instrument (HEAT
on a piano and HEAT on a Rhodes may differ); each track picks its crystal (all different or all the same). The draft
(PROPOSAL v4.4): two layers, the instrument defines physical verbs (STRIKE, BRIGHT, DECAY, BODY, STRETCH, BEAT, DRIVE,
NOISE, WOBBLE + SWELL, SPACE, the role's aids), each crystal (QUARTZ, MOONSTONE, SUNSTONE, STAR SAPPHIRE, OBSIDIAN,
AMBER, JADE, BISMUTH) routes L / A / P / H to verbs from its mineral nature. Not yet agreed: whether the project-wide
stone goes, the names, a role change on a recorded track (clear after asking, or refuse). The verbs table needs
redoing for the decided instruments (FMINI, JUNO, HYBRID, Solina, MODAL, the new piano / e.piano / bass ...).

## Start here (2026-11-22: THE PANEL AS YEHNAH'S, AND BUILD STEP 2, THE FOUR CONTROLS AND THE STONES, BUILT AND COMMITTED, not pushed, not yet on the device; NEXT: THE USER LISTENS AND PLAYS)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv (`source ~/fm1/venv/bin/activate`
first). Run git and the builds inside WSL (Windows git refuses the repo: "dubious ownership"). Install from Windows
PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs
and ~/fm1/yehnah. **docs/DESIGN.md is the design**; app/ui/play.c's header is the panel map as built. The device has
no strcmp / string library beyond memset / memcpy (app.c's name_eq).

**The panel (the user's choice, DESIGN.md §9.1)**: as Yehnah's. SELECT walks pages, ALGO picks the track, PRESET the
sound (the stone's shortlist first), everywhere. HOME: CRYSTAL (K1..K4 the four controls, the stone's flavour words;
LATTICE shows its crystal system), TRACKS (K1 LEVEL K2 MUTE K3 LENGTH K4 TEMPO), MIXER (K1..K4 the levels in dB,
OCT- held + a knob: mute / unmute; OCT- alone acts on release there), STONE (K1 picks, OCT+ loads; with notes
recorded it asks "its sounds too?"). SEL: SCALE (SET in the stone's order, ROOT, BASS KEYS, LEAD KEYS). GLO: TEMPO
SWING CLICK COUNT-IN. FX ENV LFO EDIT free. HEAT is per track (no shared HEAT). No meters on MIXER yet.

**What step 2 built** (DESIGN.md §3, §1): app/crystal/crystal.h (rewritten: the controls' and stones' interface),
controls.c (the hidden values measured from the centre, so 64 everywhere = the preset exactly; the per-role mapping),
character.c (the eight stones, FM6 stand-ins by name). synth_operators now retunes modulators only and can drop
modulators (syn_ops_t fine_add, drop). app.c: ctl_apply_all (on a knob or a chord change: tension), a pending-note
scheduler (strums, echoes; app_render plays them), LEAD's twin, CHORDS' voicing, drift in crystal_tick (also sends
CHORDS' bends), REC Q from the armed track's PURITY, the stones (stone_load, shortlist-first orders). Settings
"CRY5": stone, seeds, levels, mutes. Tests: basic.txt (the panel, MIXER, centre = no offsets, each control's aid,
a stone loaded). Renders (demo.txt): step2-heat / -age / -purity / -lattice.wav and stone-moonstone / -obsidian /
-amber / -bismuth.wav in app/build/host (not yet heard). Device: flash 206 KB, RAM 55 KB, the multiply check ok.

**Best guesses taken in step 2** (to refine by ear):
- Every sound: HEAT MOD +36h' (+14 strain), FB / VMOD +3h', level -3.5 dB at full HEAT; AGE ATK +60a' (up only),
  DEC +30a', REL +70a', MEG +30a', send +40a', and below the centre up to 3 modulators dropped; PURITY DTUN +50 below
  (-30 above), modulators' fine up to +25 % by die, drift up to 12 cents (a ~50 s triangle), REC Q 100 -> 50.
- LATTICE's seven zones over the knob, TETRAGONAL (the centre) = the preset's ratios; the others set every
  modulator's ratio from the species (CUBIC 1 2 4 ... TRICLINIC 1 3.5 7) and the echo grid.
- Echoes climb the chord's tier-1/2 notes (CHORDS: from the top note) on the LATTICE grid; count 1 + 3 growth (BASS
  at most 2, LEAD + 2 AGE), each with a fixed die; velocity x0.62 (BASS x0.5) a repeat.
- CHORDS: open voicing above LATTICE +1/3 (second note up), wide above +2/3; strum up to 45 ms (PURITY down).
- LEAD's twin above AGE +0.1: an octave up (LATTICE centre), down (low), a fifth snapped to a good note (high).
- Stones: the table in character.c (sounds, sets, tempo, swing, space, start positions, reach, words); a stone's
  HEAT start leans BASS -6, LEAD +6. MIDI in plays plain notes (no twin, echoes). Not built: the bass glide / held
  root, the latch tail, vibrato, grains as such, the DRUMS aids (step 3), the stones' views (step 4).

**Not done / not checked**: nothing run on the FM-1 since step 1's first play (the panel, feel, CPU with echoes);
nobody has listened to step 2's renders; the manual (app/docs/MANUAL.md) and words.tsv are still the template's.

**CHANGE OF PLAN (the user, 2026-11-22, after step 2 was built; step 2 is a checkpoint: its controls mapping, the
pending-note scheduler, twin / voicing / echoes and the panel carry over, the stones as project characters do not):**
1. **Instruments, not FM6 presets.** Each track selects an INSTRUMENT, each with a few quality presets: acoustic piano,
   electric piano, guitar, bass guitar, Yehnah's sampled drums as the kit, a string section, a plucked instrument
   (kalimba), and more the session suggests. Quality first: **research** how best to emulate each within the FM-1's
   limits (flash ~1 MB in all with the app at 206 KB now, RAM 98 KB + pool, one core at ~10 % base, FM6 ~4.75 % a
   voice): Yehnah's engines (eng_drum and its samples, eng_juno, eng_guitar ...), physical models (Karplus-Strong,
   modal / Rhodes-style tines, bowed-string ensembles), small multisamples. Measure cost; render to compare.
2. **Crystals per track.** The crystal (the stones' role) is chosen per track and decides HOW the four controls act on
   the sound: a different structure, a different mapping (crystal/controls.c's per-role mapping becomes per-crystal).
3. **Any instrument on any track.**
4. **Track roles selectable.** Each track picks its role (CHORDS, BASS, LEAD, DRUMS); the role sets the key layout when
   the track is selected (today the roles are fixed to tracks 1..4).
DESIGN.md §0-§3, §8, §9.1 need revising for these first (propose, then the user agrees: rule 2).

**NEXT TOPIC: research and design the instruments (point 1), then propose the revised design for points 1-4** (an
instrument list with how each is made and what it costs, the per-track crystal and role model, the panel). The
step 2 renders (app/build/host/step2-*.wav, stone-*.wav) are still worth a listen for how the controls feel.

## Start here (2026-11-22: BUILD STEP 1, THE PLAYABLE CORE, BUILT AND COMMITTED, not pushed, not yet on the device; NEXT: THE USER PLAYS IT AND GIVES FEEDBACK)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv (`source ~/fm1/venv/bin/activate`
first). Run git and the builds inside WSL (Windows git refuses the repo: "dubious ownership"). Install from Windows
PowerShell: `py \\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs
and ~/fm1/yehnah. **docs/DESIGN.md is the design**; app/ui/play.c's header is the panel map as built.

**What step 1 built** (DESIGN.md §12.1): the synth's new calls (synth_shape; synth_operators through an FM6_SYNC_HOOK
in eng_fm6.c, listed in yh/UPSTREAM.md; synth_tune with a glide; synth_part_gain; synth_voice_cap /
synth_voices_busy; synth_click; the chord plate / root / set-name helpers; FM6 at 6 voices a part). app/crystal/tiers.c:
the scale, the tiers, WHITE / LIGHT / GUIDE. app/seq/: the sequencer, rewritten after Yehnah's (its seq.c is woven with
the pages left out). app.c + ui/play.c: the tracks, the play page, the key lights; ui/shell.c the template's helpers
(MPL-2.0). Tests: app/tests/basic.txt (tiers, key maps, REC / PLAY, UNDO, CLEAR ALL, SAVE). Renders: app/tests/demo.txt
writes app/build/host/demo-chords.wav and demo-loop.wav (the firmware itself, sent to the user, not yet heard). Device
build: flash 196 KB, RAM 53.6 KB, the multiply check ok.

**The user's answers (2026-11-22, after a first play on the FM-1)**: 4 bars at 1/16, COUNT-IN on and CLICK off, ONE
PASS as it is: kept (the global settings to revisit later). REC on a track change: **switches off by default** (REC
arms the new track); REC layer C4 FOLLOW (saved) brings back the arm moving with the selection: done (the commit after
884a346). CPU with all four tracks playing: ~50 %. Asked about a mixer: none yet (synth_part_gain exists, unused;
offered: hold a track button + PRESET, or a MIX page on GLO); waiting for the user's pick.

**The panel, redone as Yehnah's (2026-11-22, the user's choice; DESIGN.md §9.1)**: SELECT walks pages, ALGO picks
the track, PRESET the sound, everywhere. HOME: CRYSTAL (the four controls; the view later), TRACKS (K1 LEVEL K2 MUTE K3
LENGTH K4 TEMPO), MIXER (K1..K4 the levels in dB, OCT- held + a knob: mute / unmute). SEL: SCALE (SET ROOT BASS KEYS
LEAD KEYS). GLO: TEMPO SWING CLICK COUNT-IN. FX ENV LFO EDIT free. HEAT is per track now (no shared HEAT, §5). No
level meters on MIXER yet (the synth has no per-part peak).

**Best guesses taken in step 1** (the rest confirmed "all good"):
- Patterns default to 64 steps of 1/16 (4 bars); the GLO page's K3 sets the selected track's length in steps of 4
  (4..64); the division is fixed at 1/16. GLO: K1 TEMPO, K2 SWING, K3 LENGTH, K4 CLICK / COUNT-IN.
- COUNT-IN on by default (a bar), CLICK off (a synthesized tick). REC from stop starts the transport.
- ONE PASS keeps the transport playing after its pass (Yehnah stops it). LOOP overdubs; a recorded chord replaces the
  chords it covers (CHORDS is one chord after another). Bends are live only; a latched chord records held until the next.
- REC layer: F3 MODE, G3 TAP, A3 UNDO, B3 RESTART, C4 FOLLOW, G4 BLUETOOTH, A4 DEVICE, D5 CLEAR, F5 CLEAR ALL (asks: OCT+ yes).
  UNDO is one level over all tracks (the last take or clear; again: redo).
- DRUMS is a chromatic FM6 stand-in (WOOD BARS) until step 3. K1..K4 (LATTICE AGE PURITY HEAT) are kept per track and
  shown, but move nothing until step 2. HOME / ARP / SEQ only say what they will be.
- WHITE's black keys exist only where the keyboard has them (none between E-F, B-C): some passing notes are unreachable.
- Voice caps CHORDS 6, BASS 2, LEAD 3, DRUMS 3 (~14 FM6 voices at worst: measure on the device, the CPU is on screen).
- MIDI in plays and records the selected track's notes as they come (no key map). USER chord sets are skipped on ALGO.
- Patterns are not saved (rule 7); SAVE stores the settings (sounds, set, ROOT, tempo, key modes, octaves).

**Not done / not checked**: not run on the FM-1 yet (feel, CPU under a full loop, key lights); nobody has listened to
the renders; the manual (app/docs/MANUAL.md) and words.tsv are still the template's; app/crystal/crystal.h is still the
old generator-first sketch (revise in step 2).

**NEXT TOPIC: build step 2 (DESIGN.md §12.2): the four controls and the stones** (hidden values, the per-role mapping
through synth_shape / synth_operators / synth_tune, the eight stones with FM6 stand-ins; revise crystal.h). Step 1's
feedback so far is above; ask the user first whether the mixer (track levels) goes in, and how, and fold in anything
more they found while playing.


## Start here (2026-11-22: DESIGN WRITTEN AND AGREED (docs/DESIGN.md); NEXT TOPIC: BUILD STEP 1, THE PLAYABLE CORE)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv (`source ~/fm1/venv/bin/activate`
first). base/.toolchain links to ~/fm1/fm1-base/.toolchain. Run git and the builds inside WSL (Windows git refuses the
repo: "dubious ownership"). Install from Windows PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs
(JIANT, frasil, vesper-fm1, fm1-base, mi) and **~/fm1/yehnah** (firmware/src: seq.c, harp.c, panel.c, eng_drum.c,
eng_juno.c, eng_guitar.c ...; docs/MANUAL.md §2 panel, §7 sequencer, §8 chord modes, §12 REC layer).

**What exists**: the foundation (see HANDOFF-ARCHIVE.md: fm1-base submodule, app/synth/ with FM6 and the chord-ID
calls, app/plate/ reverb, a disposable bring-up screen) and **docs/DESIGN.md, the design, read it first**. Measured:
base ~10 % CPU, ~4.75 % an FM6 voice (12 voices ~77 % in all). app/crystal/crystal.h is the old generator-first sketch:
revise it to the design.

**The design in one paragraph** (the user's direction, 2026-11-22). CHRYSALITH is an instrument the user **plays**;
generation is only an option. Four tracks with fixed roles: CHORDS (Yehnah's HARP layout moved across as it is),
BASS and LEAD (each chord change sorts the notes into tiers from the chord; WHITE mode, the default, lays the good
notes across the white keys; LIGHT and GUIDE are the others), DRUMS (Yehnah's drum engine, to port). REC and PLAY work
as in Yehnah. The user picks each track's sound; LATTICE, AGE, PURITY, HEAT give it character (centre = the preset as
designed). The project's CHARACTER is a **stone** (QUARTZ, MOONSTONE, SUNSTONE, STAR SAPPHIRE, OBSIDIAN, AMBER, JADE,
BISMUTH; after jakehandy/h1's named instruments, but abstract, not genres). The test: really easy to make music that
**sounds good** (the harmony works); how it sounds is the stone's. Open points are **[guess]** in the design: the user
said to build on best guesses and give feedback after playing.

**NEXT TOPIC: build step 1, the playable core** (DESIGN.md §12): the synth's new calls (synth_shape,
synth_operators, synth_tune, synth_part_gain, synth_voice_cap / synth_voices_busy); the sequencer after Yehnah's seq.c
(PLAY, REC on the selected track, REC held = the REC layer's MODE TAP UNDO RESTART CLEAR; patterns up to 64 steps,
chords stored as chord IDs); CHORDS with the HARP layout (chord set on ALGO, ROOT on SELECT); the tiers and the
WHITE / LIGHT / GUIDE key maps for BASS and LEAD (§2.2) with the key LEDs; tracks on FX SEL ENV LFO; a plain play page
replacing the bring-up screen. FM6 sounds only (a sound per track on PRESET). Host tests for the tiers and key maps.
End with a device build and WAV renders for the user to play; then stop for feedback.

## Start here (2026-11-22: FOUNDATION DONE, COMMITTED (fe3cd41, not pushed); NEXT TOPIC: DESIGN THE GENERATOR)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu; the folder keeps its old name). Python venv
~/fm1/venv (`source ~/fm1/venv/bin/activate` first). base/.toolchain links to ~/fm1/fm1-base/.toolchain. Install from
Windows PowerShell: `py \\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References in ~/fm1/refs
(JIANT, frasil, vesper-fm1, fm1-base, mi): read-only.

**What exists** (commits 5cfc108 .. fe3cd41, all on the device and checked by the user):
- fm1-base as a submodule; the app in app/ is still the template's bring-up shell (a test screen): keys play FM6
  presets (PRESET picks one of 23), ARP turns the lowest 12 keys into chords (ALGORITHM picks the set), K1..K3 set the
  reverb (amount, length, brightness), the bottom line shows CPU % and dropouts. All of that screen is disposable.
- app/synth/: synth.h is the only door to the sound: synth_sound, synth_note_on/off, synth_chord_on/off/name/notes
  (chord IDs over HARP 16 sets, J-6 100, DARK, USER, GUITAR 50), synth_reverb_mix, synth_reverb_room, synth_render.
  Its own voice manager (4 parts, FM6 4 voices a part), an event queue (main loop takes plat_lock around calls).
- app/yh/: Yehnah's dsp.c, FM6 (fm6_core.c, eng_fm6.c, 23 presets), harp.c chord sets, generated tables.
- app/plate/: Mutable Instruments' Rings reverb (MIT), chosen by ear over FRASIL's CLOUD (tools/shootout renders WAVs).
- app/crystal/crystal.h: an INTERFACE SKETCH only (cr_idea_t: lattice age purity heat + seed; cr_hidden_t: order,
  strain, growth, phase; per-part RNG streams; cr_out_t). No .c yet. Revise freely.

**Measured on the FM-1** (one core): base ~10 % (platform + plate), ~4.75 % an FM6 voice: 12 voices ~67 %, 16 ~86 %
(too much). Plan: a VOICE BUDGET in the generator (~12 voices shared by the tracks, Age deciding who gets more);
fm1-base's second core (`cpu2 = true`) kept in reserve. Memory: flash 184 KB of 581, RAM 55 of 96 KB, pool 138 of 344.

**The user's brief** (their own words, condensed). Theme: crystal growth as symmetry breaking: a song starts as a
"melt" (noise, no key), nucleates from a seed, grows into structure, anneals into an ending. North star (2026-11-21):
**really easy and intuitive to make very beautiful sounds and music**. Each track has 4 controls:
- LATTICE: chord set family, meter / step grid, FM carrier:modulator ratio set
- AGE: active operators, mod envelope depth, attack / release / reverb length, phrase length, layer count, chord extension
- PURITY: ratio accuracy (detune, drift, feedback, noise), out-of-key note probability, timing looseness, chord substitution
- HEAT: modulation index / brightness, filter cutoff, step density, note probability, tempo feel, velocity variation
Rules: no control maps to one output only (hidden values such as order and strain from all four); track 1 sets the
lattice family and later tracks inherit it; heat shared by default; strain between mismatched tracks makes tension;
impurities bleed between neighbours; a track's whole state is the 4 values + an RNG seed (tiny, deterministic,
shareable); GROW expands an idea into a full song by advancing age over time; the UI stays 4 controls, new seed, grow,
track select; the display shows the crystals growing and interacting (hex-grid automaton or diffusion-limited
aggregation), growth events synced to the notes.

**Ideas already agreed in discussion** (not yet designed in detail): the melt is FM itself (high feedback, random
ratios = noise; ratios snapping to the lattice's integer set = crystal); no ugly corner (every control combination
sounds good; tension resolves); sound from the first second (boot plays a seed; NEW SEED always lands somewhere
lovely); lush by default; the reverb follows the controls (AGE its length, HEAT its brightness) and the anneal could
end on a long held tail. From JIANT's gen.c (~/fm1/refs/JIANT/firmware/src/gen.c): per-part RNG streams (gseed),
the harmony plan (gplan: degrees of a mode, substitutions by COMPLEX), voice leading (gvoice), Grids-style density
maps (a hit where the level clears the density: HEAT), its CPU cost model (gc_cost: our voice budget).

**NEXT TOPIC: design the generator, on paper first.** Write docs/DESIGN.md: the hidden values and their formulas
from the four controls; what each drives in the synth (synth.h's calls; FM6's macros ALG FB MOD RATIO MEG VMOD DETUNE;
which new synth calls are needed, e.g. operator ratios and per-part envelopes); harmony (lattice families as chord-ID
sets, substitution by purity), rhythm (grids, density by heat, phrase length by age), the song arc (melt, nucleate,
grow, anneal: what GROW advances, how long a song is), cross-track rules (inheritance, shared heat, strain, bleed), the
voice budget, the seed and its streams, the play page and the crystal view. Then STOP for the user's review: nothing
is implemented until they approve the design.

## Start here (2026-11-22: BUILD STEP 4, DRUM, BUILT IN THE HOST SIMULATOR AND COMMITTED, not pushed, not on the device; THE KNOBS REDESIGNED BY THE USER: LAYERS ON TOP; NEXT: AGREE THE LAYER LIST, THEN BUILD STEP 5, THE LAYERS)

**Where things are.** Repo: ~/fm1/crystal-fm1 in WSL (Ubuntu). Python venv ~/fm1/venv. Run git and the builds inside
WSL (from Windows: `wsl -d Ubuntu -- bash -lc '...'`; quoting: put scripts with apostrophes in a file; from Git Bash
set MSYS_NO_PATHCONV=1). Install from Windows PowerShell: `py \wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\base\tools\fm1_install.py
\wsl.localhost\Ubuntu\home\USER\fm1\crystal-fm1\app\build\chrysalith.fwsc`. References, read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d, pinned for FM6 and the chords), ~/JIANT (Yehnah's newer working copy: DRUM and the SMPL kits came
from it; never edit it). docs/DESIGN.md is the design. Nothing has run on the FM-1 since step 1.

**The user's change (2026-11-22): the controls ADD LAYERS on top of an untouched sound** (DESIGN.md §1.4, quoted
there). The preset plays exactly as designed; turning a control adds its layer (tape, dust, chorus, shimmer,
resonator ...); the crystal decides which layer each control adds and how. The sound verbs (§1.2, inst/fm6.c's map,
the routes onto V_* in crystal.c) are superseded; the playing aids stay. The step 3 sweep renders (and any notes on
them) no longer apply. §1.4 holds the proposed list of ~25 layers (after jakehandy/h1's COZY / TURBO knobs and FX) and a
first sketch of each crystal's four; **the user is to trim the list / agree the sketch first** (rule 2: it is what the
instrument IS).

**What step 4 built** (DESIGN.md §2.3, §12.4):
- app/yh/: Yehnah's DRUM from ~/JIANT (eng_drum.c, drumx_voice.c, drum_lcd4.c, drum_hort.c, drum_smpl.c,
  drum_smpl_data.h, and dsp.c), unedited; yh_compat.h has a newer Yehnah's types for it (yh_drum_engine_t,
  yh_drum_param_desc_t, step_t, the track fields); synth.c includes it with those renamed (UPSTREAM.md). SMPL in, HORT
  out, the plain preset table: 48 kits. fastmath.h is base's. tools/yh_files.txt has `jiant:` lines (sync_yh.sh).
- synth.c: SYN_DRUM (ENG_DRUM_SYN from ENG_DRUM's hooks): a hit is a note `SYN_HIT(lane, B side, touch)` (synth.h);
  drum_hit sets TOUCH (dx_in_tch), the B side (DRUM-X: MORPH to B; others: the lane retuned [guess]); a lane reuses its
  voice; drum_side_begin / drum_bus per block; drum_mach_block a block. Per-lane sends of the kits are dropped (the
  part's one send only).
- inst/drum.c: the kit untouched (no verb moves it). DRUMS plays DRUM only, DRUM no other role (inst_fits). Power-on
  DRUMS: STUDIO KIT (§2 named RUSTY: no such kit).
- ui/play.c drums_down: C4..C5 white the eight sounds, black keys B sides, F3 G3 A3 GHOST SHORT FLAM, B3 accent, D5 E5 F5
  x2 x4 x8, G5 a fill [guess, DESIGN §2.3]. A hit records as one event (+64 x ratchet, +256 fill: app.c drum_play);
  MIDI in on DRUMS: the GM drum map (gm_hit).
- Aids: A_GHOST A_RATCHET A_GROOVE A_FLAM (crystal.h); on DRUMS the other aids and some sound verbs pass to them (§1.3's
  TWIN -> RATCHET, ECHO -> GHOST, VOICING -> GROOVE, STRUM -> FLAM, the rest by kind); on playback by fixed dice
  (app.c drum_playback). These will move onto layers' terms in step 5.
- Tests: basic.txt's step 4 section (lanes, a lane's voice reused, touches, ratchet, PRESET within DRUM).
- Renders: tools/renders/drums.py OUTDIR (12 kits' beat, the touches on STUDIO and DRUM-X), ~/fm1/renders/step4, sent
  (14 WAVs). The kits peak ~4 dB under the FM6 chords.

**Not done**: both cores (mc_split; fm1-base's second core is not built in: fm1.toml) and the voice budget measured on
the device (the user's device); the sweep notes (superseded by the layers).

**NEXT** (the user, 2026-11-22: "Start with the cheap set"): **build step 5, the layers**, the cheap ones first: TAPE (wow / flutter, saturation, wear), DUST, CRUSH, MUFFLE, CHORUS, SWAY, DRIVE, ECHO; each crystal's four from §1.4's sketch as a first guess (layers not yet built fall to the nearest cheap one). How:
per-track layer stages in synth/ (cheap ones first: tape wow / saturation / wear, dust, crush, muffle,
chorus, sway, drive, echo; then resonator, shimmer, grains, freeze, measured), crystal.c's routes onto layers, the
sound verbs and inst maps retired, renders of each crystal's controls on one preset per role.

## Start here (2026-11-22: BUILD STEP 6a, THE HEAVY LAYERS, BUILT IN THE HOST SIMULATOR AND AS A DEVICE BUILD, committed, not pushed, not played on the device; NEXT: THE USER LISTENS TO ~/fm1/renders/step6)

**Where things are.** As before: repo ~/fm1/crystal-fm1 in WSL, venv ~/fm1/venv, builds inside WSL (`wsl -d Ubuntu -- bash -lc '...'`;
keep scripts with quotes in a file: from PowerShell the `\|` and apostrophes break). References read-only: ~/fm1/refs,
~/fm1/yehnah (8edf62d), ~/JIANT. docs/DESIGN.md §1.4 is the layers. Nothing has run on the FM-1 since step 1.

**What step 6a built** (layers.c, crystal.c; the old Start here is in HANDOFF-ARCHIVE.md):
- Four heavy layers, SYN_LY_RES / SHIMMER / GRAINS / FREEZE (crystal.h: L_RES L_SHIMMER L_GRAINS L_FREEZE, after L_ECHO; the
  aid A_GRAINS is now named NOTE GRAINS): **RESONATOR** four combs (1024 samples each) tuned to the current chord's notes
  (synth_chord_tune(chord_id, root), pushed from crystal_tick when the chord or ROOT changes; notes folded up an octave until
  the period fits), **SHIMMER** an octave-up two-head shifter fed back through the ring (each pass another octave, damped),
  **FREEZE** records until the knob passes 35 % then holds the last 70 ms as a drone (two crossfading heads, random starts;
  letting go below 1 % clears it), **GRAINS** six grain voices from the last 90 ms (rate 0.5..2, panned), added before the echo.
- **Buffer plan** (pool 331848 of 344064 B, 12 KB free; the build wants 8 KB): ONE 8 KB ring a track (ly_ring, 4096 x 16 bit)
  serves all four heavy layers; **a part's strongest heavy layer owns the ring** (keeps it while > 1 %), the others are silent
  till it lets go. Paid for by WOW and CHORUS lines now 16 bit and CHORUS's line cut to 1152 samples (wraps by compare).
  RAM unchanged (63328 B of 98304).
- crystal.c routes: QUARTZ P above RESONATOR (was a chorus stand-in); STAR SAPPHIRE L RESONATOR (with twin/voicing), A
  SHIMMER (+ a little chorus); MOONSTONE L above GRAINS (with the grid), A above SHIMMER, A below FREEZE; SUNSTONE A SHIMMER
  (+ strum). All first guesses. Still stand-ins: fold (DRIVE), ring mod (none), stutter (ECHO).
- basic.txt: QUARTZ P above is layer10 (L_RES) 57; host and device builds pass (the erratum check too). Renders: tools/renders/layers.py
  ~/fm1/renders/step6 (same 8 WAVs as step 5, now with the heavy layers; hear 1-quartz, 5-moonstone, 6-sunstone, 7-star-sapphire).

**Not done / not verified**: the heavy layers' CPU on the device (none measured; four tracks each on one is the worst case);
shimmer's character (a short feedback ring, the plate on the send adds the bloom); freeze needs ~70 ms of sound before it
latches and only re-captures after the knob returns below 1 %; resonator level (x += 0.15 * the combs' sum) and grains' level
by ear; both cores; the rest of §1.4 (VARISPEED, RADIO, FOLD, PHASER, REVERB, RING MOD, FORMANT, STUTTER, DUCK, OCTAVE, beds);
the screen does not name the layers yet (step 8).

**NEXT (the user's choice, 2026-11-22): the STARTING PAGE design**, using Claude Design for the imagery: what the FM-1 shows on power-on and on
the main play page (docs/DESIGN.md §9: 240 x 240 screen, the chord name on top, the crystal view in the middle, the track and
its four controls at the bottom). The user will flash and listen to step 6a (~/fm1/renders/step6, app/build/chrysalith.fwsc)
in their own time: their sound notes (routes, amounts, constants) and any glitches on the device come as separate requests.
## Start here (2026-11-23: THE STARTING PAGE (CRYSTAL page, grotto + crystal view) BUILT AND FLASHED; NEXT TOPIC: THE BROWSER EMULATOR AND A LOCAL INSTALLER SITE)

**Where things are.** Repo ~/fm1/crystal-fm1 in WSL, venv ~/fm1/venv, builds inside WSL (`wsl -d Ubuntu -- bash -lc '...'`). The user has flashed
the current build (app/build/chrysalith.fwsc: the starting page, step 6a's heavy layers) with fm1_install.py from PowerShell and wants to stop doing that.

**The starting page** (committed): app/ui/view.c (crystal view and the CRYSTAL page), scene_art.h (made by tools/gen_scene.py from
assets/scene/grotto.jpg, a Gemini image), tests app/tests/view.txt. Still to do there: the splash, crystals growing with the notes,
the other pages in the same look. Not measured on the device: the redraw time, CPU with the heavy layers.

**NEXT (the user's choice): an emulator they can test in before flashing, and a local installer to flash from, as for Yehnah.**
Yehnah (~/fm1/yehnah) has both: web/emu (the firmware as WebAssembly, drawn as an FM-1, mouse / touch / computer keyboard,
audio through a worklet; built by web/emu/build.sh with Emscripten, served with python3 -m http.server), a web installer
(web/installer, built with web/make_site.py into build/site, served locally by tools/serve_site.py with caching off, open
http://localhost:PORT/webapp/installer/), and BUILDING.md describing them. fm1-base (base/) already has the same pieces for any app:
`tools/build.py APP --web` (the browser emulator, parts in base/web/emu/parts, emu_web.c) and
`tools/make_site.py APP FWSC VERSION OUT_DIR` (the site with the installer, the emulator, the manual); base/web has installer.html, fm1ota.js (the update protocol in the browser),
the panel drawing. Emscripten (emcc) is NOT installed yet (not on PATH, not in base/.toolchain). The installer in the browser needs a
browser with Web MIDI (Chrome / Edge) on localhost. Aims: (1) emulator runs CHRYSALITH in the browser, with sound and the screen, from one
command; (2) a local site with the installer, served by a small script, to install app/build/chrysalith.fwsc without PowerShell;
(3) a short "test then install" section in README.md / BUILDING notes, and one script for each; (4) the checks (./build.sh, host test)
still pass. Do not push anything.

**Not done / not verified**: nothing of CHRYSALITH has been tried in a browser; the splash; the crystals' growth with the notes.

## (archived) Start here (2026-11-23: THE K1 MODES DONE: THE RESONATOR APPROVED AT BUILD 22; CHORUS, SHIMMER, DELAY GOOD)

**Before.** Build 20 bowed the resonator (HANDOFF-ARCHIVE.md). The user: "a bit too loud"; and a setting like this
(seven different resonators) should be stepped only, every choice at one good volume, the amount not mattering. K2's
new job, their pick of the proposed: RING LENGTH. Only the resonator changed: chorus, shimmer, delay were approved
with their amounts (if the user means it for every gem, apply it there too).

**What changed.** STIBNITE: K1 on sets L_RES 100 (was 45): the resonator is on or off, fading between. K2 RING LENGTH:
a new value L_RESLEN / SYN_LY_RESLEN after L_CHOP (CR_VERB_NAME "RING LENGTH"; not counted when layers.c decides a part
is silent), T60 = 0.6 + 5.4 len^2 s (0.6 at K2 0, 6 at full). The level: LY_RWET 0.045, each choice's direct level
RW and bow RB measured alike: every choice 6.7 .. 7.3 dB under the dry (the scratch subtraction; was about the dry's
level), and the same RMS over the whole ring-length sweep. Peaks 6700: none clip.

**Then** "a little quieter again": LY_RWET 0.032 (was 0.045): every choice 9.7 .. 10.3 dB under the dry, peaks 6400.

**Sent** (tools/renders/resonator.py -> ~/fm1/renders/resonator/): res-choices.wav (OFF, then each choice),
res-length.wav (OFF, CHORD at RING LENGTH 100, then down to 0 over eight bars). (res-amount.wav there is build 20's.)

**Approved:** build 22's resonator, "sounds good" (the user). The K1 modes topic is done.

**Next: the user picks** (2026-11-23: an instrument character is no longer wanted; the user tests the device's sound
headroom themself later, the bowed resonator included, builds 20..22). Open, from DESIGN.md §12 and the gems:
(a) the other gems by ear: BISMUTH's repeat patterns, TOURMALINE's voicings, PYRITE's harmonies (K1, never rendered
alone), then each gem's K2..K4 in rule 3's shape; (b) step 6, the new instruments in C from the prototypes: PIANO,
E.PIANO, BASS (only FM6 and the drums are built); (c) step 7, the ports (FMINI, JUNO, STRINGS, ...); (d) step 9, NEW
SEED and GROW (play.c says "LATER"). Option (b) the plate on core 1 only if headroom runs short. Untried: fm1.toml
cpu_clock = 396 (past stock, dev only).

**Where things are.** The lattice page: app/ui/view.c, docs/DESIGN.md §9.2 (K1 LATTICE, K2 AGE, K3 IMPURITY, K4
HEAT). Eight gems: crystal/crystal.c (CR_CRYSTALS: each gem's K1 mode, its choices, what K1 turns on and the amount;
K2..K4's routes), DESIGN.md §1.3; the layers: synth/layers.c, DESIGN.md §1.4. Renders: tools/renders/*.py SCRIPT.txt,
then `app/build/host/chrysalith_host SCRIPT.txt OUTDIR`; new renders take the shape in rule 3.

**Tests:** ./build.sh (checks ok; image 348 KB, RAM 78.8 of 96 KB, pool 332 of 344 KB); ./build.sh --host then
basic.txt, view.txt pass. Every commit refreshes the emulator (localhost:8000) and the installer
(localhost:8001/install/).

## (was Start here) (2026-11-23: STEP 7 DONE; EVERY PAGE OVER THE LATTICE; A/B NOTES WAIT FOR THE USER)

**Done this session (commits aa90e3a, b99b1f4, and the PRESETS mock-up after them):**
- **Every Yehnah engine and its presets, as they are**: all of app/yh/ now from ~/JIANT (838505b + its uncommitted
  changes; tools/yh_files.txt, `tools/sync_yh.sh ~/JIANT`), Yehnah's core.h, voice.c (ADSR, filter, LFO, glide, unison,
  VINTAGE, DRIFT, its voice budget: 8 voices between the parts, 12 with the second core), mod.c, engines.c, every
  eng_*.c, preset_pack.h. synth.c plays them through track_render and loads a preset as ui.c's preset_values.
  25 instruments (A to Z, IN_x == SYN_x), **862 presets**; tools/renders/preset_list.c lists them. A suited gem: FM6's
  table, else by sound type (inst.c, [guess]).
- **Preset FX onto our layers** (synth.c syn_fx_floor, layers.c ly_floor: floor + (1 - floor) x control): DIST ->
  OVERDRIVE, CHORUS, DELAY, PHASER amount, AUTO PAN depth, each 0..127 as 0..1 [guess]; REVERB the plate send (Yehnah's
  default sends apply: CHORUS 24, DELAY 28, REVERB 36); P_TRIM the part gain. None of Yehnah's FX code runs.
- **NOTE REPEATS grown into the arp** (app/arp.c, DESIGN §3.3): a preset that sets the arp (58: MINI's, JUNO ARP PLUCK
  and TURING JUNO, LOFI 8BIT ARP) holds the played notes and steps them as Yehnah's seq.c arp (its modes, RATE OCT GATE
  SWING PROB HOLD ORDER); the gem's REPEAT PATTERN replaces the mode, REPEATS adds octaves [guess]. Others: the echoes.
- **Memory / CPU**: fm1.toml `ram_layout = "packed"` (SRAM 453.9 of 475 KB, 21 KB free over the 8 KB spare); core.h
  NSTEP 1, voice.c COMB_LEN 4; every flagged 64-bit product through yh_l / yh_ul. Image 525 KB. **Not measured on the
  device**: the audio's CPU with the heavy engines (the build can't tell; yh_l adds a call per product in the filters).
- **Renders sent**: tools/renders/yehnah_ab.py OUTDIR [ENGINE..] (Yehnah's hostsim built from ~/JIANT into OUTDIR beside
  CHRYSALITH over MIDI, 120 BPM, CHRYSALITH's side raised to Yehnah's loudness: it sits 3..28 dB lower, most ~13).
  24 ab-<engine>.wav posted; the user's ears decide the floors' curves and the level.

**Then (the user, 2026-11-23: "a new look; the background maintained across all pages, for the selected track"; the
list and its sorts kept):** every page is drawn over the selected track's lattice (DESIGN §9.2), and PRESETS is built
out (§9.4: K1 TYPE, K2 ENGINE, K3 LETTER, K4 SORT, PRESET walking the list; kits only on DRUMS). basic.txt checks it.
PRESETS is HOME's last page for now (moving it after CRYSTAL would shift every page number the tests read; the user's
call).

**Next**: the user is flashing this build (notes on the new look, PRESETS, the CPU with heavy engines, the arp presets
and the A/B renders come back to a session of their own).

**Next session's topic (the user, 2026-11-23): K1..K4, what each does to the sound, gem by gem.** Since step 7 the
instruments are every Yehnah engine, and a preset's own FX now set the layers' floors (synth.c syn_fx_floor, layers.c
ly_floor: floor + (1 - floor) x control), so the controls were tuned on FM6 alone and may now act differently, or
double what a preset already has. Start by listening, not changing: render each gem's K1 choices and K2..K4 (rule 3's
shape: OFF, then 100, then 100 sweeping to 0) on a few presets of different engines and types (a pad, a pluck, a bass, a
lead with drive, an arp preset), post them, and list for the user, per gem, what each knob adds; then propose changes
and wait (rule 2: the controls are the user's). Where things are: the gems' table DESIGN §1.3 and crystal/crystal.c
(CR_CRYSTALS: routes from K1..K4 to layers and aids); the layers §1.4 and synth/layers.c; the aids app.c aids() and
app/arp.c (NOTE REPEATS); renders tools/renders/gems.py, layers.py, new_layers.py, k1_modes.py (they assume the old
power-on presets: check), tools/renders/yehnah_ab.py for driving presets by MIDI.

**Tests:** ./build.sh (checks ok; image 527 KB, SRAM 453.9 of 475 KB packed); ./build.sh --host then basic.txt, view.txt
pass (basic.txt checks the arp on MINI's RAVE ARP). Every commit refreshes the emulator (localhost:8000) and the
installer (localhost:8001/install/).

## (archived) Start here (2026-11-24, latest: THE GEN PAGE AGREED (DESIGN.md §6, AFTER JIANT); STEP 1, THE RESOURCE REGION, DONE (NOT ON THE DEVICE YET))

**The user (2026-11-24):** song generation modelled on JIANT's (github.com/juanjiant-bit/JIANT, GPL-3.0-only; its
firmware/src/gen.c and gen_tables.c, read at 7c2ab68). Agreed, all in DESIGN.md §6: a GEN page in JIANT's style and
our look (GENRE SEED ENERGY FORM; DRUMS BASS CHORDS LEAD; COMPLEX SWING HUMAN HARMONY), all 43 genres (refined by
playing), both harmony sources (Yehnah's SETS, or JIANT's MODE written into a GEN set so chords stay chord IDs) with
the user's rule that everything else aligns with the chords' source, the genre picking instruments, presets and gems,
JIANT's forms with ARC as GROW's arc. NEW SEED dropped: RETRY and CLEAR a track on the GEN page instead. The gem-
defaults page (the last session's next) waits.

**Done: step 1, the resource region** (fm1-base's: fm1.toml `resources`, `backup = true`; app.h APP_RES_BASE
0x97000, 69 sectors to 0xDBFFF, clear of the store). app/res/mkres.py (the build's gen step) packs the payload: "CRS1",
an index, the blobs (each 4-aligned; no sector reads "AT" at 0xF06, the update loader's record mark); GEN/chrys_res.h
numbers them. app/res/res.c `res_blob(id, &len)` (0 while the region is missing). First blobs: SMPL's seven samples
(drum_smpl.c under YH_SMPL_RES, listed in app/yh/UPSTREAM.md; a SMPL hit with no region: not started, silent; the
host test basic.txt checks both). **Image 562,400 -> 517,792 B (63.8 KB free in the 581,564 B slot)**; SRAM free
14.0 -> 13.6 KB (backup.c's 400 B; its 3840 B restore buffer is UNDO's patterns, seq_scratch, lent: the undo is
forgotten at app_ui_init). SAVE waits while a backup streams. **Not yet on the device:** the installer must write the
region after the update (fm1-base's installer page and fm1_install.py do: RES_REQ); until then SMPL kits are silent.
Check on the device: install, then a SMPL kit (DRUMS, preset 13+) plays.

**Next (the build order, DESIGN.md §12 step 9):**
2. DRUMS and BASS: the genre rows, drum maps, bass archetypes copied from JIANT's gen_tables.c (7c2ab68; credited in
   LICENSING.md), packed into the payload by mkres.py; app/crystal/gen.c with per-part streams (cr_die); renders.
3. CHORDS, both sources. 4. LEAD and the arp. 5. Sounds and the controls' arc. 6. FORM. 7. The GEN page.
More flash if needed: VEC_WAVE / TERRAIN / PKN_RES (24 KB) can go in the region the same way.

**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load" must stay; image 517.8 KB, SRAM 461.5 of
475 KB, 13.6 KB free); ./build.sh --host then basic.txt, view.txt, screens.txt pass; python3
base/tests/lcd_panel_test.py. Copied files changed: app/yh/UPSTREAM.md lists each. tools/shootout/build.sh fails to
link (old). base's lcd.c edits stay uncommitted in the submodule (charlesvestal/fm1-base). Every commit refreshes the
emulator (localhost:8000) and the installer (localhost:8001/install/). The load guard's knobs: HANDOFF-ARCHIVE.md.

## Start here (2026-11-30, latest: THE USER'S NOTES ON THE 2026-11-30 BATCH DONE; NEXT: YEHNAH'S IDEAS)

**Done this session (all committed, installer refreshed; the 2026-11-30 notes, DESIGN.md not yet updated for them):**
- **Head** (view.c vw_over / vw_head_own): the gem icon back on the left (text from VW_HX 32), the chord / note large
  (FONT_L, the gem's bright colour; a long name FONT_M / FONT_B), row 2 `T2 OCT +1 90 BPM <chord set> <root>` (the set
  always FONT_T; DRUMS no OCT). CHORDS shows the chord only; BASS / LEAD the track's last note (vw_ev_note, kept after
  release; `--` until one). The page row on a dark gray band (RGB 38,38,42).
- **Lattice ripples** start at a height by the octave (five heights over the open band). No lattice behind SEQ's pages.
- **STD chord sets** (yh/harp.c HARP_STD, listed in yh/UPSTREAM.md), appended after GUITAR's (HARP_S0): in the scale
  TRIAD 7TH ADD9 SUS2 SUS4, every key ALL MAJ / MIN / 7 / MAJ7 / MIN7 / 5. basic.txt: set 188 / 186. Yehnah's OMNI and
  PROG sets are NOT in (the user has not asked).
- **SEQ's roll** (view.c vw_pg_roll): no header line, rows from y 64 to 184. A melodic track: a keyboard on the left, 24
  semitones (5 px), the note in focus moves and the window follows within 3 of an edge (wlo[]). A chord track: a row a
  chord of the set, chord 1 at the top, the names on the left, the K2 card and toasts say CHORD.
- Host: basic, view, screens, demo pass; device build: every check passes, image 492,664 B, SRAM free 24,500 B.

**NEXT (the user): Yehnah's IDEAS** (generating chord progressions, melodies and rhythms). Yehnah's source is
~/JIANT (firmware/src/ideas.c; docs/MANUAL.md "IDEAS", I-TRK: GENRE, RHYTHM (twelve cells: TRESILLO, OFFBEAT, CALL ..),
ROLE, IDEA; IDEA ALL on HOME). Here the generators belong in app/crystal/ (rule above); chords are stored as chord IDs;
SEQ patterns are seq/seq.c's events (seq_ev_add). First: read what ideas.c does, then PROPOSE to the user how it fits
CRYSTAL (which control throws an idea, what a gem or a pattern has to do with it): a design decision, theirs.

## Start here (2026-11-30, latest: SEQ'S IDEA PAGE BUILT, FIRST SLICE; NEXT: MORE GENRES, IDEA ALL, THE USER'S EAR)

**Done this session (NOT committed yet; DESIGN.md §4.3 written):** SEQ has a fourth page, **IDEA** (ui/idea.c, part of play.c
after seqpg.c; P_IDEA / PG_IDEA; PAGE_N "IDEA"): K1 GENRE, K2 RHYTHM (RANDOM, GENRE, GEM, 19 cells), K3 PROG, K4 THROW; OCT+ keeps,
OCT- puts back (seq_clear's snapshot on the first throw, later throws delete events without one). By ROLE: CHORDS chord events
(the genre's progression mapped onto the chord set by chord roots), BASS, LEAD (scale degrees in the set's scale), DRUMS (the
genre's bar). 24 genres (13 of Yehnah's merged, 11 of ours written from web research 2026-11-30: DESIGN.md §4.3; each with a tempo hint in the toast); RANDOM leans to the track's gem 3:1; RHYTHM GEM uses the gem's
timing cells (triplet cells on a 12-step grid). The user's answers: seq page yes; merge duplicates, add missing genres
(ambient, shoegaze ...), a random option; drums in; gems may lean the rhythm. tests/idea.txt added; basic.txt's SELECT walks
now go round four SEQ pages (three `SELECT 2`s). Host: basic, view, screens, demo, idea pass; device build passes, image
499,016 B, SRAM free 24,372 B.

**NEXT (the user, 2026-11-30): a new session for (1) IDEA ALL and (2) applying presets by genre.**
(1) **IDEA ALL**: one genre and one progression thrown across every track that plays, each track its own role (Yehnah's
ix_all: one UNDO for all; refused while a song plays; a held key, which one is open: HOME's layer had D4 in Yehnah, here the
keys are taken by the REC / SEQ layers: look first). ui/idea.c's ia_throw works one track; split the genre / progression
choice from the writing so every track shares them, and one seq_undo_mark for the lot (seq_clear snapshots each call: use
the delete loop for the later tracks, as a re-throw does). The tracks' patterns may differ in length: ia_harmony takes it.
(2) **Presets by genre**: Yehnah's dstyle_t (~/JIANT song_dice.c) carries what we left out: e_bass / e_pad / e_lead / e_arp /
e_tex (the engines the genre likes for each role, three each), rtype / dtime (reverb types, delay times), wet, a drum kit
pair, and the song's tempo range (bpm_lo / bpm_hi, now in IA_GENRES, shown only). Decide with the user: which of these
a throw should apply (the track's instrument and preset by genre; the gem from the genre's hint; the tempo; the effects?),
whether it is a separate K (an IDEA page option: SOUND KEEP / GENRE) or part of the throw, and that OCT- must put it all
back (the sound, not only the pattern: seq_undo covers patterns only; look at how PRESETS and the track's instrument are
undone, if they are). CRYSTAL's instruments are inst/inst.h's INSTS and presets by name (app.c INST0 / PRESET0); the
engines in Yehnah's tables (EG_A, EG_FM ..) must be mapped to them. **Propose first, build after** (the user's rule for a
design decision). Also open: the user has not yet played the throws on the device (the figures are first guesses), the gem
hint is only in the toast, and the genre cards could show the tempo.

**Not done / not seen on the device (from before and now):** the scroll's smoothness and cost; the three power-on
sounds; PAN's cost; MIXER's lattice simplified; toasts have no display; the old render scripts; the roll's look on the
device; SEQ on the device, the user's SEQ notes (backlog), SLD on a chord, ARP SEQ's CPU on CHORDS, JUMP / REV TIMES /
WALK / CLIMB RATE knobs, CALCITE's second DELAY tap, the dropped effects' code.
**A worktree has no base** (the submodule is the main checkout's, with uncommitted edits): link it
(`rmdir base && ln -s /home/USER/fm1/crystal-fm1/base base`) to build, put the empty folder back before
`git commit`, and run tools/refresh.sh by hand after.
**Tests:** ./build.sh (checks ok, "no 64-bit multiply inlined beside a load"); ./build.sh --host then basic.txt, view.txt,
screens.txt, demo.txt pass. The post-commit refresh is done when `flock -n build/refresh.lock true` succeeds.
**The installer is http://localhost:8001/install/ (./install.sh, a release build), not the raw .fwsc** (the user).
**How to A/B a sound change (the user, 2026-11-27):** the effect at 100 before, then at 100 after, one file each, one
gain for both. **Render into build/ (the big disk), not the scratchpad.**

## Start here (2026-11-30, latest: GEM CHARACTER DISCUSSION (no code); NEXT: IMPLEMENT THE AGREED START, A THEN D2 THEN B)

**This session was design only: nothing built or committed.** The user agreed the recommendations "are a good start" and
asked for them in a new session. Work in this order, one commit each, the user listens between:
- **A. Sharper shapes** (synth/layers.c `ly_shape`, cheap): the gem's floor from 0.3 to ~0.1 on AGE; `d = min(1.5x,1)`
  reaching 1 at x = 0.5 (now ~0.67); make DIAMOND (1/16 fast, shallow), BLACK OPAL (1/8T slow, long tail) and CALCITE
  (the echo) differ in depth, not only grid; lower the narrow-range thresholds (nhi-nlo < 1 semitone, vhi-vlo < 4)
  or fall back to level / velocity, so a pedal bass or flat-velocity lead keeps DIAMOND / BISMUTH / TOURMALINE IMPURITY.
  Render A/B per [[render-ab-shape]]: the effect at 100 before, then at 100 after, one gain for both, into build/.
- **D2. Genre throw suggests the gem**: use `IA_GENRES[].gem` as a tiebreak among the SOUND lists' presets (ui/idea.c IA_SND),
  with `in_suits` as the other tiebreak; nothing is set, `set.picked` untouched.
- **B. Note effects obey the gem** (bigger; ask the user before starting): HARMONY, VOICING, OCTAVE?, REPEATS, SCATTER,
  STRUM, LOOSE get only the gem's timing today (crystal.c cr_verbs: only verbs < CR_NLAYERS carry `sh->w`, so only they
  go through ly_shape). PYRITE's and TOURMALINE's default AGE (HARMONY, VOICING) have no character. Feed `h` into those
  amounts as depth / probability per note; plumbing through the aid path.
- **C (held until A is heard):** a signature extra per gem's IMPURITY (CALCITE's second DELAY tap, DIAMOND high shelf).
**Findings to keep:** the gem is ~30 % of the knob at x = 0.2 and full from ~0.67 (`x*(1+d*(h-1))`); `cr_character` only
blends tone/width/depth/hold and feed/wob above 50 %; time and wkind are not blended (strongest knob wins); OBSIDIAN
IMPURITY returns the plain x below 60 %; DIAMOND / BLACK OPAL / CALCITE AGE are all a decaying pulse on a short grid,
PYRITE and STIBNITE AGE both gate, DIAMOND IMPURITY is subtle (grit 5), AMETHYST AGE peaks late. `track_sound` re-suits
the gem (and resets both effects via `gem_set`) on any preset change unless `set.picked`; IDEA's throw never sets the gem.
Not measured: CPU of any option (render and device check needed).

**Earlier open items** (from the IDEA session): the user marks docs/PRESET-DUMP.md / the IA_SND lists; plays the throws on
the device; delay time and reverb type not mapped by genre; a held key for IDEA ALL; genre cards showing the tempo.
**Tests, worktree notes, installer URL:** as in the archived Start here below.

## Start here (2026-12-01, latest: GEM CHARACTER A, D2 AND B DONE AND COMMITTED; NEXT: THE USER LISTENS, THEN THEIR NOTES)

**Done, one commit each:** A (75fa830: sharper shapes in `ly_shape`, narrow-range fallbacks), D2 (4220c69: IDEA's SOUND throw
prefers a preset whose gem is the genre's; the gem itself never set), B (note effects obey the gem): `layers.c` keeps the
gem's gain per knob each block (`ly_gn`, `synth_gem_gain(part, knob)`, 0..1 of the knob's amount, 1 when none or the host's
CHRYS_SHAPE_OFF); `app.c` `aid_gain(tr, mask)` weighs it by the knobs holding an aid, read at each note, and scales
REPEATS' and SCATTER's chance (`echoes`), STRUM's spacing (`chord_sound`), LOOSE's lateness (`seq_hook_on`), the twins'
velocity (HARMONY, VOICING: `note_sound`). So PYRITE's and TOURMALINE's AGE now pulse, build or swell with the gem.
**Not heard yet** (the user listens): A/B WAVs in build/gemchar/b_ab/ (before, gap, after, AGE at 100). **Not measured:**
CPU (B adds one store per knob per block). **Not covered by B:** OCTAVE?'s sub/up (the octaver, from HARMONY/VOICING when
the preset is mono, takes only the twins' gain), the drum aids, the chord's voicing (voice_lo/hi) and harmony notes
(on/off, not scaled), echo velocity.

**Backlog, to consider later:**
- **C. A signature extra per gem's IMPURITY** (CALCITE's second DELAY tap, DIAMOND's high shelf). Held until A and B are heard.
- B's gaps above, if the user wants the gem to reach them.

**Findings to keep:** the gem is ~30 % of the knob at x = 0.2 and full from x = 0.5 (`x*(1+d*(h-1))`, A); `cr_character`
blends tone/width/depth/hold and feed/wob above 50 %; time and wkind are not blended (strongest knob wins); `track_sound`
re-suits the gem (and resets both effects via `gem_set`) on any preset change unless `set.picked`. `tools/renders/gem_defaults.py`
renders each gem's two default effects (gem_fx.py and the other gem_*.py are stale: old 8-gem list).
**Earlier open items** (IDEA session): the user marks docs/PRESET-DUMP.md / the IA_SND lists; plays the throws on the device;
delay time and reverb type not mapped by genre; a held key for IDEA ALL; genre cards showing the tempo.
**Tests, worktree notes, installer URL:** as in the archived Start here (HANDOFF-ARCHIVE.md).

## Start here (2026-12-01, latest: ROLL FIX AND BOOT FADE COMMITTED; NEXT: THE USER'S REMAINING NOTES)

**Done this session:** the piano roll draws a long note on every page it reaches (f6b9a06); a boot fade in `app_render`
(1a4ac4b: 0.1 s silence, 0.3 s up) removed one pop. **Boot pops left** are heard with headphones at the power switch, on and
off: hardware (the headphone stage), the firmware has no mute pin; a 0.3 s late I2S start was tried and undone (no change).
**The quiet Em** (chord track, PYRITE, HARPMAJ1): rendered, no measurable level or brightness drop (rms equal, Em's upper
notes = C's); parked, the user may render again with tape saturation or a lower bass.

**Topics left from the user's list (one per session):**
1. **Held layers as a grid: DONE, uncommitted** (view.c `vw_lgrid_over` / `vw_lgrid_ink`, `vw_lcells`): REC, SEQ and HOME held
   draw one grid, cells in key order (4 / 3 / 2 columns); off, on (gem colour, dot), dim, pressed (white, from `ui.layer_keys`);
   Key LEDs untouched. Host-checked (basic, view, screens), not tried on the device. **Yehnah's held settings we
   lack:** FX held (perform effects: REPEAT 1/8 1/16 1/32, 1/2 TEMPO, STUTTER, ARP, RANDOM, LPF, HPF, OCT-/+, DECAY-, ATTACK+,
   DELAY S/L, CLR PUNCH, track mutes, 4 macro knobs, latch); SCL held (root on C4..B4, KNOB 1 strum); EDIT held (INIT, RECALL,
   drum-sound mutes); REC extras (CLEAR, CLICK, REVERT ALL, CLR FX, NAME, redo, COUNT-IN); SEQ tools (REVERSE, SHIFT <, SHIFT >,
   BEAT, REV LANE, FILL LANE, black-key lane pick); a SAVE layer (CLEAR PAT/SONG, DEL ROW, ERASE SECT/PROJ, NEW PROJ, SAVE/ERASE
   SND); HOME's SWARM actions, IDEA ALL, FAVORITE. Ours that he lacks: HOME's RESET K1..K4 / PAGE / ALL, SEQ's CLR TRACK / ALL.
2. **Gem vs crystal naming** across the firmware (on-screen CRYSTAL = the page, GEM = the choice; code `set.crystal[]`).
3. **More than 64 steps** (e.g. 128): SQ_NSTEP 64, SQ_NEV 128, SQ_PACKED 6 bytes, the song store's 12-bit at/len (< 4096
   ticks = 85 steps at 48 ticks) would need widening, song.c asserts at lines 61, 67.

**Backlog, to consider later:**
- **C. A signature extra per gem's IMPURITY** (CALCITE's second DELAY tap, DIAMOND's high shelf). Held until A and B are heard.
- B's gaps above, if the user wants the gem to reach them.

**Findings to keep:** the gem is ~30 % of the knob at x = 0.2 and full from x = 0.5 (`x*(1+d*(h-1))`, A); `cr_character`
blends tone/width/depth/hold and feed/wob above 50 %; time and wkind are not blended (strongest knob wins); `track_sound`
re-suits the gem (and resets both effects via `gem_set`) on any preset change unless `set.picked`. `tools/renders/gem_defaults.py`
renders each gem's two default effects (gem_fx.py and the other gem_*.py are stale: old 8-gem list).
**Earlier open items** (IDEA session): the user marks docs/PRESET-DUMP.md / the IA_SND lists; plays the throws on the device;
delay time and reverb type not mapped by genre; a held key for IDEA ALL; genre cards showing the tempo.
**Tests, worktree notes, installer URL:** as in the archived Start here (HANDOFF-ARCHIVE.md).

## Start here (2026-12-01, latest: GUITAR SOUND UPGRADES; NEXT: A GUITAR TRACK ROLE WITH A guitchordi-STYLE STRUM)

**Done this session (engine sound, app/yh/eng_guitar.c):** option 1 COMMITTED (f6047b2: stiffness allpass, pickup-position
comb for ELEC/BASS, pick/fret noise; +716 B flash, +288 B RAM). Option 2 (a second string polarization) was REJECTED by the
user ("sounds like a chorus"; the code is not kept in the repo). Option 3 (the string starts from a plucked triangle at the
pick point, `tri`/`tg` in gt_model_t, noise only the rough) is BUILT, host-tested, WAVs sent, NOT COMMITTED: ask whether it sounds
better, then commit or tweak. Options 4 to 6 (KALIMBA resonator body, cabinet/DIST, multisamples) not started. CPU of the guitar
changes not measured (was 7.7 % median per 4-note chord). Free RAM 23,892 B (8,192 kept spare).

**This topic: a GUITAR track role (the user's design, 2026-12-01).**
- A NEW ROLE (crystal.h `CR_CHORDS, CR_BASSR, CR_LEADR, CR_DRUMS, CR_NROLES`; ROLE_NAME/ROLE_VOICES in app.c, ROLE_AIDS in
  crystal.c, the role picker in ui/play.c:627, 29 `CR_CHORDS` uses in app/) with the SAME keys and LEDs as CHORDS; any
  preset can be played on it, so the strum is the role's, not a preset's. Chords only strum: single notes (BASS, LEAD) don't.
- **Strum as guitchordi does** (github.com/stoogs/guitchordi, firmware/app.c rhythm_start/rhythm_tick; fw_bank.h 404s; GPL-3.0
  project, so copying is allowed): sounding strings low to high (UP reverses; ALTERNATE reverses on odd steps); sweep span =
  K4 x 5 ms (default 50 ms, 0 to 250), string i at i * span/(count-1); BLOCK all at 0; BASS+CHORD: bass at 0, others 3 x spacing;
  UP-DN-UP span 30 to 120 ms. Humanity (default 20 %): timing jitter (rand % 177 - 88) frames at 44.1 kHz x humanity/10, kept
  non-decreasing; velocity jitter (rand % 201 - 100) x 0.0001 x humanity. Velocity the same on every string (default 0.8).
  **Holding the chord key repeats the strum** at the tempo (BPM 40 to 240, default 90) at a division (default 1/8), stopping on
  release (a started strum finishes; a new press restarts); gate FREE or 25/50/75/100 % of the step. A tap = one strum.
- **Voicings** (the user: "whatever would sound normal on a guitar"): guitchordi has a generated table (294 chords x 6 shapes),
  not retrievable. Plan: a small on-device voicer: from the chord's pitch classes, search standard tuning (E2 A2 D3 G3 B3 E4),
  frets 0 (open) or one hand position of 4 frets, every chord tone present, lowest played string the root (or the fifth),
  at least 4 strings, prefer open strings, fewer mutes and a low position; cache by (mask, root). No table, no flash.
- Today's strum: `chord_sound` in app.c (783): ascending notes, same velocity, up to 45 ms (A_STRUM aid), crystal-driven
  direction; the sequencer's chord playback goes through `seq_hook_on` (SQ_CHORD). A song/seq must play the same strum.
- Check before building: where held chord keys are handled (the CHORDS key path, A_REPEATS), what the saved settings validate
  (app.c ~1206: set.role < CR_NROLES), host tests (app/tests/basic.txt uses roles by index), and render strums with the host
  script (`sound 0 GUITAR NYLON`, `midi 90 ..`, `wav`); post the WAVs, listening is the user's.

## Start here (2026-12-02, latest: ANALOG POLY MOD, RING MOD, OSC2>PW AND THE 16-BIT EDIT INDEX BUILT (ea38389); NEXT: PROPHET ENGINE)

**Done last session (the engine review's first picks).** The review's report was delivered (JUNO, ANALOG, the rest; a Prophet-5 is only
approximated by ANALOG/JUNO). Built: ANALOG POLY MOD row (OSC2>F1 = OSC 2 frequency-modulates OSC 1; ENV>F1 = the filter envelope moves
OSC 1's pitch; reuse FX_MM / FX_TU), RING PW row (FX_A_RING, FX_A_PWM in P_LN5: ring mod level, OSC 2 > PW), the PW row now shapes OSC 2
only (OSC 1 follows SHAPE). Presets before INIT: POLY ZAP, POLY BELL, RING BELL, PWM PAD (ANALOG now 47). JUNO KTR needed nothing (already
adjustable). **The edit index is 16 bits** (synth/edit.c: a section's list is 4 bytes an edit, SYN_EDIT_MAX 21, magic SEC7; the choice
pseudo-indexes moved to 0xE000), so new FX_ ids may be added now: limits left are NFMX <= 48 (VF ids 0xA0..0xCF, the menu rows start 0xD0),
P_COUNT + NFMX <= 256 (motion ids, mod.c's `uint8_t kid`), and the section head: SEC_HEAD + 4*128*6 <= 3584 (21 edits fits, 22 does not).
Packed extras live in P_LN0..P_LN6 (FMX_BITS in core.h; FMX_DESC in params.c); a pset clears them to 0, so signed (bias) fields must be re-set.
Preset packing: the scratch tree ~/fm1/.scratch-jiant (sync its core.h's FX_ list and FMX_BITS; recipe in git history / UPSTREAM.md);
adding presets also needs ANALOG_NP, _PT, _TRIM, _O2, _X and basic.txt's `turn PRESET 296` / `-296` (a wrap: try nearby numbers).
Renders: `python3 tools/renders/iconic.py OUTDIR NAME...` (POLY ZAP, POLY BELL, RING BELL, PWM PAD added; listening is the user's: the four WAVs
were sent, not yet judged). Not built: poly-mod to the filter cutoff (a coefficient update per sample).

**NEXT TOPIC 1: a dedicated PROPHET engine and its presets** (the user: "then prophet engine and presets"). A new engine id after ENGI_HYBRID 29
(ENGINE_ORDER, names, voice.c cost entries, tests, resources). Prophet-5: two oscillators (saw / pulse+PW / triangle each, OSC B low-freq option),
OSC A+B sync, poly mod (FILTER ENV and OSC B as sources to OSC A freq / PW / filter cutoff, per-source amounts), mixer with noise, a 4-pole
CEM3320-style filter (resonance, key tracking, its own ADSR with amount), amp ADSR, LFO (tri/saw/square) with initial amount to pitch / PW /
filter, unison, glide, and per-voice analogue drift/detune. Reuse ANALOG's pieces where they fit (an_osc, filter model, fenv hook, poly mod
code) and decide, with the user, the CPU budget (their baseline ~60 % peak, 4 tracks of 16ths): propose before building, one question at most.
Then presets (famous Prophet-5 sounds: brass, strings, bass, poly-mod bells and zaps, sync lead, PWM pad).

**NEXT TOPIC 2 (separate session): a PRESET REVIEW.** The new ANALOG features (poly mod, ring mod, OSC2>PW, filter envelope, SUB, drift)
and the JUNO ones may suit existing presets (ANALOG's brass, bells, plucks, sync leads, pads; JUNO's PWM pads). List which presets would be
better with them, render before/after pairs (OFF then ON shape per working rule 3), and let the user pick; never change a preset's sound
unasked. **Then** the review's remaining gaps (the rest of the engines), and iconic sounds batch 2 (HANDOFF item from 2026-12-01: songs with
documented patches; DX7 sounds; compressor/sidechain deferred).

## Start here (2026-12-02, latest: DUPLICATE REVIEW DONE, WAITING ON THE USER'S PICKS)

**Done: FORM filter model** (commit 54aaa24): ANALOG's MODL > FORM (also VECTOR / PROPHET, untested there): CUT sweeps a vowel U O A E I through two band-pass formants, RES their sharpness (Q ~4..7); dsp.c fmod_*. No preset uses it yet; the user heard the vowels as clear; a FORM-based Nightcall bass preset was offered and declined ("that is fine").

**Done: the duplicate review** (docs/PRESET-DUPES.md, docs/preset-similarity.csv, tools/renders/dupes.py `render|doc|ab OUTDIR`). All 1118 presets of 26 engines rendered with one figure (C3 held, then a soft C4; DRUM: its eight lanes in turn), each preset in **its own fresh host process** (the first run shared one process and each preset's FX tails / sends leaked into the next: scores were understated; found 2026-12-02, fixed, the corrected numbers are the document's), measured (sustain / attack spectrum, level envelope, brightness movement, noise, width); score = 100 - 5 x distance; clusters (complete linkage, 70+): **54 clusters, 67 recommended removals (22 very close, 80+)**; keepers are protected when iconic or named in idea.c / app.c. **Nothing was removed.** 42 A/B WAVs (keeper, gap, the one to remove) in app/build/dupes-ab/ (gitignored), all posted, **not yet judged** (the user: "let me listen first"). Note for scripts: **on a DRUM part the host `midi` note picks the LANE as note mod 8** (not the GM map); a kit edit reaches the sound only on a DRUM-X kit (808 BOOM), not a MACHINE kit.

**Done: cymbal study for the 10-lane DRUM** (the user: 10 lanes is the way; "use the rest of this session to find samples worth using and good synth crash / ride; then a new session for the 10 lanes"). Why 8 lanes: DRUM-X after Microtonic (8 channels); step_t.hit / acc are one byte (a bit a lane), step_t.lm 3 bits x 8, masks `& 7`, P_LN0..7, the 8 white keys C4..C5 = the lanes; the 27 keys F3..G5 are all used except the black keys F#3 G#3 A#3 (the two new lanes could take F#3 and G#3). Cost: SRAM +~1.2 KB (drum_kit 4736 B for 6 parts x 8 lanes, ~99 B a lane) + ~1.5 KB steps; resource region 41 sectors = 167,936 B, ~116 KB used, **~51 KB free** (it shrinks with each preset batch); ~130 lines in 6 areas (core.h NLANE and step_t, drumx_voice.c / eng_drum.c masks and tables, P_LN ids, edit.c kit ids 141..228 -> +22, synth.c / synth.h SYN_HIT, UI pickers, 48 kits' lane tables, the song event lane bits). Unverified: the larger step_t in the pooled per-track sectors (4 KB), the song event's lane bits.
**Sample candidates**: Karoryfer Big Rusty Drums (CC0, the same library as our kick / snare / hat / tom; github.com/sfzinstruments/karoryfer.big-rusty-drums, branch main, Samples/{crash_17,ride_22,crash_sizzle_17,ride_sizzle_19,china_18}/...flac); tools/cymbal_samples.py FLAC_DIR OUT_DIR converts (mono, low-pass, decimate, fade, IMA ADPCM exactly as drum_smpl_data.h, decoded back with drum_smpl.c's arithmetic): 22.05 kHz 2.2 s = 24 KB, 1.5 s = 16.5 KB, 14.7 kHz 2.2 s = 16 KB. 13 candidate WAVs posted (app/build/cymbals/), **not yet judged**; the downloaded FLACs are in the session scratchpad only. **Synth cymbals**: DRUM-X lane rebuilt through the new host command `kit LANE FIELD V` (PITCH PMOD DECAY NOISE COLOR WAVE PM.TYPE DRIVE LAYER FEEDBK SEND = 0..10; WAVE = wave x 6 + filter x 2 + snap): METAL / BELL oscillator + HP / BP noise + long decay, "clang" = LAYER; 8 first-guess WAVs posted (app/build/cymbals-synth/), **not yet judged**. LCD-4's machine kits not yet looked at.
**More sample sources** (the user, after the first crashes: "not loving these crashes"): CC0 on sfzinstruments (checked on GitHub): Karoryfer Swirly Drums (Samples/wet|wetter/{crash,crash_broken,ride,china,splash}/*_vlN_rrN.wav, 12 velocity layers; 6 candidates posted, app/build/cymbals2/), Unruly Drums (r20 ride only), Virtuosity Drums (CC0, default branch master, tree not yet read), Big Rusty (also crash_sizzle, china, stack_3_layer, ride_sizzle). CC-BY-4.0 (attribution in LICENSING.md would be needed): DrumGizmo MuldjordKit and DRSKit, Wilkinson Naked Drums. SM Drums: public domain per the index, no GitHub licence field. Salamander: CC-BY-SA, avoid. **Synth cymbal guides** (read via the web-fetch agent): Gordon Reid, Sound on Sound Synth Secrets "Synthesizing Realistic Cymbals" (2002; FM ride: 1 kHz pulse FM-ing a 2.5 kHz square; ping = 24 dB band-pass swept down to 1 kHz over 0.2 s, tail = 12 dB high-pass 2.64 kHz opened over 200 ms and closed over 3.7 s, output decay ~0.75 s; the author says it is not very realistic), Cherry Audio TR-808 cymbal notes and Mode Audio Massive hat recipe (six inharmonic squares, two band-pass paths with their own decays, high-pass; the sources disagree on the squares' range, 200-800 Hz vs 2-5 kHz), James Clark's Nord Modular book 5.3 (noise-FM and 808 cymbals; white noise alone fails; decorrelate the noise sources). **The user's picks so far (2026-12-02): RIDE = Big Rusty ride_22/rd/oh/rd_vl6_rr1 (overhead mic, 22.05 kHz, 2.2 s = 24 KB; app/build/cymbals/ride_oh_vl6-22k-2.2s.wav); CRASH = Big Rusty crash_17/cr/oh/cr_vl4_rr1 (crash_oh_vl4-22k-2.2s.wav) only as the fallback; all synth cymbals (DRUM-X renders, the offline prototypes) and the Swirly crashes not wanted.** **LATER the same day: CRASH = Virtuosity Drums (CC0) oh crash vl3 rr1, Samples/oh/crash/oh_crash_crash_vl3_rr1.flac, 24 kHz (48 kHz source / 2), 2.0 s with a 0.8 s fade = 24,004 B; RIDE = Big Rusty ride oh vl6 at 1.5 s (0.6 s fade) = 16,541 B; together ~40.5 KB of the ~51 KB free in the resource region. The crash kept at as-recorded and +3 / +6 / +9 / +12 semitones (+9 and +12 sound like splashes); built by tools/cymbal_samples.py build(path, 2, length, fade). Not yet in the firmware (that is the 10-lane session).** **FINAL cymbal decision (the user): keep the originals: crash 2.0 s as recorded and +3 / +6 / +9 / +12 at their natural lengths (1.68 / 1.41 / 1.19 / 1.0 s; a lane's decay can only shorten, the shortened +9 / +12 were too short), ride 1.5 s; no longer crash.** Piano-roll idea (the user, after reading Melodee): Melodee's README itself describes a drum GRID (white keys = steps, black keys = lanes), so not a piano roll for drums; here a hit is an event whose value is SYN_HIT(lane, B side, touch) = lane + 8 b + 16 touch (lane = 3 bits, synth.h; seqpg.c's DL_N has 16 entries = 8 sounds x 2 sides), step_t.hit / acc (core.h) are one byte; a piano roll changes only how hits are entered and shown, the 10 voices (kit tables, levels, mutes, edit ids, samples) are needed whatever the editor looks like. **THE USER'S IDEAL FOR DRUMS (2026-12-02): the whole keyboard playable as different drum notes, the way piano keys are (not 8 or 10 fixed lanes; "we can only ever fit two toms"), with a piano-roll style editor.** Sketch (not scoped by code yet): a kit = a table of SLOTS (sound source: SMPL sample / DRUM-X params / LCD-4 part, pitch, decay, level, pan, send, choke group), the keys and notes address slots; a small voice POOL per DRUM part (stealing, choke groups) instead of one voice per lane; slots 0-7 = today's lanes so existing patterns, genre tables and the 48 kits keep working, new sounds (crash, ride, splashes, toms, a second kick ...) are slots 8+; the event's lane bits (SYN_HIT, 3 bits) become a slot number; the touch modifiers now on keys F3..G5 and on the OCT keys (OCT -1..-3 SHORT / GHOST / FLAM, +1..+3 ratchets) must move; the piano roll (view.c vw_pg_roll, melodic tracks only) would show drum names. Large: eng_drum.c, drumx_voice.c, drum_smpl.c, drum_lcd4.c, edit.c kit ids, seqpg.c, view.c, play keys, event / project / song formats, kit data; CPU of more drum voices unmeasured. **KEY-MAPPED KIT STATUS (2026-12-02, called done for now by the user): phases 1-4 are in (all local commits, nothing pushed). 27 play keys all drums (key hits through a per-machine key map; OCT keeps the touches / ratchets; ACCENT, FILL and the modifier keys dropped); 27 engine slots; SMPL kits have crash (slot 8), ride (9), kick 2 / snare 2 / closed hat 2 (10-12) with their own LEVELS 3 / 4 rows and SEND; both keys of a roll pair are one pitch; choke table; SEQ's drum piano roll (18 sound rows) with hit entry for the sounds with no lane. Goldens: tools/renders/drum_golden.py render / renderkeys + compare. NOT done (the user chose to skip): mutes (no mute UI exists at all) and send buses (SEND is inert in this fork: nothing reads dx_sb); per-kit key maps and slots for DRUM-X / LCD-4 (phase 5). Details and every finding: docs/DRUM-KEYMAP-PLAN.md Progress.** **PHASE 5 step 1 DONE (local commit, not yet heard): DRUM-X / LCD-4 kits play the SMPL crash and ride on the crash / ride keys (hit source per voice, `drum_lane_t.smp`); STEPS 2 AND 3 DONE (not yet heard): EDIT > SOUND > SOURCE / SOURCE 2 on DRUM-X / LCD-4 kits: KICKS SNARES TOMS HATS PERC each SYNTH / SAMPLE (`dx_smp`, default all SYNTH, STUDIO KIT's samples); phase 5 complete bar listening. See the plan's Phase 5 section.** **PLAN WRITTEN: docs/DRUM-KEYMAP-PLAN.md (code read, nothing built; phase 1 = engine slot table + key map + voice-pool hit state, slots 0..7 unchanged).** **DECISION (the user, 2026-12-02): PLAN THE KEY-MAPPED KIT (slot table + voice pool) as the next topic; 10 lanes / note-addressed cymbals are not wanted as stepping stones unless the plan finds them free. Reason: only key-mapping gives a free choice of toms, cymbals, extra kicks. Start with the plan (no code): slot table, voice pool, event slot field, where the touch modifiers go, level/mute UI for many slots, CPU measure of N voices.** Smaller step on the way: note-addressed cymbal voices for notes 49 / 51 / 55 / 57 / 59. More crash candidates posted (app/build/cymbals3/): SM Drums 13/15/16/17 in crashes (public domain), Virtuosity Drums oh / room / mid (CC0, 48 kHz source), MuldjordKit CrashL / CrashR (CC-BY-4.0). No guide gives a crash recipe. DRUM-X's one METAL oscillator plus noise (what the first 8 synth renders used) is far from these; a six-square / FM cymbal voice would be new engine code. Offline prototypes: tools/renders/cymbal_proto.py (numpy), 5 WAVs posted (app/build/cymbals-proto/), first attempts, not judged.

**NEXT (the user's call):** which duplicate removals to apply (by cluster number in the doc, or "all very close"); which cymbal samples and synth settings to keep, then a NEW SESSION for the 10-lane DRUM (propose the plan above first). Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM.

## Start here (2026-12-03, latest: SEQ 128-STEP STUDY DONE, USER CHOSE "LONGER PATTERN")

**Done: feasibility study** (docs/SEQ-128-FEASIBILITY.md, commits a8fdef6, 50117b3; no code changed). The real sequencer is app/seq/seq.c (event-based, 4 tracks, 48 ticks a step, per-track length 1..SQ_NSTEP already exists); `NSTEP` in yh/core.h is unused (yh_compat.h sets it to 1). 128 steps cost 0 B RAM / flash while SQ_NEV stays 128 (device build byte-identical with SQ_NSTEP = 128). **The one mandatory change: the saved event's 12-bit `at` / `len` (seq.c pack / unpack) top out at 4095 ticks (~step 85); re-split to 13 / 13 / 12 / 1 / 7 bits in the same 6 bytes, bump SEC7 to SEC8.** Raising only the constant silently loses events in saved sections. Also: JUMP max 63 and HOLD max 64 (seqpg.c SPC_MAX), "5/64" readout, LEN knob steps of 4, overview bar ticks, tests/basic.txt `steps0`.
**DECISION (the user, 2026-12-03): option (d), a longer pattern per track up to 128, default stays 64** (not two linked 64s). Still open: raise the 128-event cap (+64 B SRAM per event, needs a new section layout: its own step), default length, roll follows the playhead.
**NEXT SESSION (SEQ 128): build in the study's section 8 order:** 1 packing + SEC8 + a host round-trip test with events at tick 6000; 2 SQ_NSTEP 128, JUMP / HOLD maxes, basic.txt; 3 UI readout / overview / LEN acceleration; 4 idea.c at 128; 5 song / undo tests; device boot check (SRAM line unchanged). Baseline host test already fails 5 expectations (kl1, busy3 x3, edrows): compare before / after.

**Carried over, still the user's call:** which duplicate removals to apply (docs/PRESET-DUPES.md, by cluster number or "all very close"; 42 A/B WAVs in app/build/dupes-ab/ not yet judged). Phase 5 drum work (SOURCE rows, crash / ride on DRUM-X / LCD-4 kits) is done bar listening; see docs/DRUM-KEYMAP-PLAN.md. Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM. The old Start here (cymbal study, key-mapped kit status, FORM filter) is in HANDOFF-ARCHIVE.md.

## Start here (2026-12-03, latest: SEQ 128 STEPS BUILT, NOT YET ON A DEVICE)

**Done (docs/SEQ-128-FEASIBILITY.md section 8, steps 1 to 5):** saved events packed 13 / 13 / 12 / 1 / 7 bits, section magic SEC8; `SQ_NSTEP` 128, new patterns `SQ_DSTEP` 32 (the user's choice); JUMP to 127, HOLD to 128; overview ticks every 32 past 64, LEN knob by 8 past 64; IDEA thins dense cells and fills every 4 bars; tests: `expect seqrt` (basic.txt), tests/idea128.txt, tests/seq128.txt (record at tick 4608+, UNDO, save section, recall). basic.txt keeps its 6 baseline failures (kl1, busy3 x3, edrows x2); the idea tests pass; device build SRAM line unchanged (14,196 B free).
**Not done:** step 7, boot a device with a saved 128-step section and look at the overview / "5/128" readout / LEN knob on the screen (nothing seen on a screen yet); IDEA drum / bass / lead at 128 only read, not run. Still open (the user's call): event cap above 128 (+64 B SRAM per event, new section layout), roll follows the playhead. Test-only host hooks (ui/play.c): evatT, seqclr, seqrt, seqfill, seqspiceN, seqcheckN. Section record (SEC9, built from docs/SEQ-SECTION-LAYOUT-PLAN.md): head 168 B + the edits as long as they are (1 + 4 per edit a track) + events; `SEC_MAX` 3840 (the loader skips the data area, so no 0xF00 rule in the pool). Four full 128-step, 128-event tracks save with up to ~85 spiced events; 32 spiced a track is refused (TOO FULL, tests/seq128full.txt). Delta / varint events (plan option C) not built.


## Start here (2026-12-04, latest: BASS / LEAD KEY MODES; NEXT: UI REVIEW, LAG AND THE ROWS-OF-FOUR PAGES)

**Done this session (committed, none listened to): BASS / LEAD key layouts** (app/crystal/tiers.c, app.c `harmony_maps`).
1. How the keys work: the set's scale (`cr_scale`: the 7 most used pitch classes over its 12 chords; only 20 of the 189 sets fit one) and the sounding chord give each pitch class a tier (`cr_tiers`: BASS 1 = bass note, root, fifth; LEAD 1 = chord tones, 2 = fitting tensions, 3 = other scale notes). WHITE (default) puts tier 1 on the left 8 white keys, tiers 1+2 on the right 8, tier 3 on the 11 black keys, all rebuilt at each chord change. IDEA does NOT use these tiers (its bass / lead use scale-degree arithmetic and `ia_chord_for`, which picks the nearest-root chord: ~1 in 5 bass notes landed outside the sounding chord). The user is not focused on IDEA but is fine with the same logic in both; not changed.
2. New key mode **RUN** (SCL > KEYS, K3; fourth after WHITE LIGHT GUIDE, `cr_keymap_run`): the 16 white keys climb through every tier 1 and 2 note from the chord's root (a BASS's lowest note), round again an octave up; first note of a round lit, last the glow, others mid; black keys as WHITE's tier 3. WHITE is unchanged and both stay (the user). Test tests/keys_run.txt.
3. Both modes: the black keys no longer go silent. When the tier 3 notes run out within three octaves the top keys repeat the lowest (silent top black key was 922 of 2268 chords); a chord with no tier 3 note at all fills its black keys with tiers 1 and 2 (none silent in any chord).
4. `evdumpT` host hook (ui/play.c): prints a track's events and whether each note is in the sounding chord (the IDEA measurement). Table of every chord and its tiers: not in the repo (it was sent as chord_notes.csv; regenerate from tiers.c with a standalone C program including yh/harp.c and crystal/tiers.c).
5. Open, the user's call: the C over a major chord's third (the 4th as an avoid note) is a tier 3 passing note in WHITE and in RUN's black keys; a stricter or 4th-only avoid rule was offered, not decided. Leading notes (a semitone below a chord tone) and blues notes are not offered anywhere now (RUN's wider pool was dropped).
Baseline: tests/basic.txt has 6 known failures (kl1, busy3 x3, edrows x2); keys_run, keys_lead, the idea tests pass.

**UI session (2026-12-04): done and open.** (a) LAG, host-measured (not the device): PRESETS redrew via `pr_count`, a scan of the whole ~1100-entry list (a `synth_preset_mono` lookup each), twice per band run; now memoised in ui/presets.c (key: cursor, list size, track, role, sort, type). Host CPU a draw, PRESETS: 3.83 -> 1.24 us/row over a scripted visit, an idle 72-row frame 175 -> 34 us (CRYSTAL 0.4, SCALE 0.4, GLO 0.4, EDIT 0.74 us/row). Device cost not measured (no device); the host ratio is the evidence. Still costlier than the others: `pr_step` per row. The page redraws every frame while idle (the lattice's sparks), as CRYSTAL does. (b) REVIEW and (c) MOCK-UPS A..D posted (scratchpad mock.py); the user has NOT picked: no layout change made. Options: B overview list + lit row's big cards, C one row big + name strip, D table (columns = K1..K4), and cheap fixes inside A (clipped words: OCTAVES, ORDER, CUT, SET; K1..K4 numbers on the cards; a row ruler). Next: wait for the pick, then build it in view.c (vw_rows_panels / vw_rows_over) with a host screenshot.

**Carried over, still the user's call:** which duplicate removals to apply (docs/PRESET-DUPES.md, by cluster number or "all very close"; 42 A/B WAVs in app/build/dupes-ab/ not yet judged). Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM.

## Start here (2026-12-04, latest: UI LAG FIX + LAYOUT MOCK-UPS; NEXT: MODULATION DEPTH, PHASE 0)

**Done (committed): PRESETS lag fixed** (ui/presets.c `pr_count` memoised: a draw scanned the ~1100-entry list twice a band run; host 3.83 -> 1.24 us/row; the device not measured). **Row-page review and mock-ups A..D posted** (rows of four are hard to scan: 3 of 8 rows shown, clipped words, no K1..K4 numbers, no overview); the user then asked for a **page a setting** (e.g. FILTER with a graph above and K1..K4 under, HOME-style SELECT scroll). That layout is on hold until the settings list is fixed (below). No layout change has been made.

**NEW TOPIC (the user, 2026-12-04): deepen the sound editing.** Read docs/MOD-PLAN.md (the decisions, the settings list, the id-space obstacle, the phases, the CPU measurements). Decided: 4 LFOs and 3 envelopes a track, LFOs per track with RETRIG (not per voice), all of shaping, more sources and drawable curves; first plumbing (Phase 0), then LFO / ENV shaping (Phase 1). Open: the CPU budget (set a number before Phase 2); device CPU of the prototype (a devbench / GLO CPU read). The bench's S2D / S3 / S7 scenes are stale (tools/bench/bench.py demo_loop anchor, S3's `nev0`): fix first.
Next session: "Read the Start here section of HANDOFF.md and docs/MOD-PLAN.md, then do Phase 0 (the id space and plumbing, no sound change) and fix the bench scenes."
The wider inventory (docs/SOUND-INVENTORY.md) gives the order of all the gaps, confirmed by the user: 1 envelopes / LFOs / matrix, 2 filter, 3 shared oscillator section, 4 effects, 5 unison, 6 wavetables / microtuning.
Baseline: tests/basic.txt has 6 known failures (kl1, busy3 x3, edrows x2).

**Carried over, still the user's call:** which duplicate removals to apply (docs/PRESET-DUPES.md; 42 A/B WAVs in app/build/dupes-ab/ not yet judged). Then: iconic sounds batch 2, a device CPU bench of PROPHET / the new models / FORM.

## Start here (2026-12-04, latest: EFFECTS GAP DONE (EQ, COMP, FLANGER, FX ORDER); NEXT: unison (gap 5), or a device CPU bench (the user's call))

**Done (committed): effects gap.** voice.c track_fx runs four insert slots on the part's sum after the engines: PHASER (as before), EQ (LOW / HIGH one-pole shelves at 120 Hz / 5 kHz, a MID bell Q 1 at 200 Hz..6 kHz, +-12 dB), COMP (peak follower, log2 / exp2 estimates, RATIO OFF 2 4 8 20, THRESH, ATTACK, RELEASE, MAKEUP to +12 dB), FLANGER (128-sample line = 2.9 ms, triangle sweep, FDBK -90..90). Params P_EQ_LO.. P_FXS3 (core.h, params.c), editor rows EQ / COMP / COMP 2 / FLANGER / FLANGER 2 / FX ORDER (edit.c ED_SHARED); each inert at its default, default order PHASER EQ COMP FLANGER (a slot named twice runs once). Defaults bit for bit as before. **SRAM free 8228 B (36 over the spare): no room left; the flanger line is 128 samples for that.** Design calls I made (not the user's yet): the flanger is short (2.9 ms max delay), the compressor has no stereo link (the part sum is mono), and DIST / CHORUS / DELAY / REVERB are not in the reorderable slots. Rendered fx-eq / fx-comp / fx-flanger.wav (OFF, 100, sweep): **not yet listened to**. Test: tests/modsrc.txt runs them all and the reordering without a fault; the edrows expectation is 18.
**Device bench prepared (not yet run: no device attached to this session):** the devbench link was broken (a 'relocation truncated' in synth/bench_dev.c, already at ad4bb0b); fixed with far calls (12ff983). Two cost-table firmwares are in the installer's picker (http://localhost:8001/install/): `devbench-66d2c36` (before Phase 1) and `devbench-12ff983` (now). Flash each, photograph the screen (% of a core per engine chord S4 / effect S5), compare, then flash the normal firmware again. It does not exercise the new modulation sources: for those, load a project with matrix slots on LFO2..4 / ENV2 / ENV3 and read GLO CPU / PEAK.
**Known / not built:** unison stereo spread (mono part bus), a filter-envelope source, F2, the hardware MOD page (slots 1..4), ENV / LFO as matrix destinations; device CPU of Phases 1..3, the filter gap and OSC+ unmeasured; **nothing from these sessions listened to**. Baseline: tests/basic.txt 6 known failures (kl1, busy3 x3, edrows x2: 6 and 9).
**Next:** unison (gap 5: spread, blend, phase) or a device CPU bench, the user's call; RAM is the limit now (reclaim candidates in the RAM RECLAIM notes in git: 606a691's parent).
Next session: "Read the Start here section of HANDOFF.md, then <unison | a device CPU bench>."
The wider inventory (docs/SOUND-INVENTORY.md) gives the order of all the gaps, confirmed by the user: 1 envelopes / LFOs / matrix, 2 filter, 3 shared oscillator section, 4 effects, 5 unison, 6 wavetables / microtuning.
Baseline: tests/basic.txt has 6 known failures (kl1, busy3 x3, edrows x2).



## Start here (archived 2026-12-08, after the docs session)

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


## Start here (archived 2026-12-08, after the Pages session)

## Start here (2026-12-08, latest: PUBLIC DOCS written, committed locally, NOT pushed; NEXT: the user's pick)

**State.** README.md, docs/MANUAL.md (the one manual: app/docs is now a symlink to ../docs so fm1-base's site build still finds it), BUILDING.md, CONTRIBUTING.md and an updated LICENSING.md are in, with 34 screens of the host simulator in docs/img/ (palette PNGs at 2x, 376 KB in all; the hero is three of them side by side). `./build.sh`, `./build.sh --host` and tests/basic.txt pass. Nothing is pushed: say "push" and it is a plain `git push` (check `git log -1 --format=%ae` first).

**The brief's names were stale; the docs follow the code.** The four knobs are GEM, PATTERN, AGE, IMPURITY (HEAT and GROW are gone, DESIGN §1.5); the generator is the SEQ > IDEA page (37 genres, THROW), not a GEN page; there are 26 engines (not 31: that is Yehnah's store numbering) and 1,104 presets (counted from the *_NP defines and the PRESETS list); 4 tracks, 5 roles (CHORDS BASS LEAD DRUMS GUITAR). MIDI is in only (USB, TRS, Bluetooth); no MIDI out and no clock yet. `app/words.tsv` is still the template's three words (screen-reader text for the pages is not written).

**Docs to keep true:** the README's engine table and counts, the manual's pages (regenerate pictures by running app/tests/*.txt, then docs/img names are in the commit); docs/PRESET-DUMP.md and DESIGN.md are older builds (DESIGN §9.1's tables still list the pre-ASSIST pages).

**Not done / open (carried over, the user's call):** the same list as before (assistant listening and tuning, device check of ASSIST and GLO, LITE richer, preset duplicates, iconic sounds batch 2, the m-pyre study, README / LICENSING with any new third-party material). Also new: a screen-reader words.tsv, photos of the hardware if the user supplies them, and the Gemini terms for the gem icons (LICENSING.md).

Next session: "Read the Start here section of HANDOFF.md, then <push the docs | listen to / tune the sound assistant | device check of ASSIST and GLO | the screen reader's words.tsv>."

## Start here (2026-12-09, latest: SUPER, our own supersaw engine, PAUSED at the user's request; NEXT: the user's pick)

**State.** SUPER (app/yh/eng_super.c, ENGI_SUPER 31, IN_SUPER 26; GPL-3.0-only, ours) is built, tested in the host and has 21 presets; everything is pushed to main. It has been **listened to by the user only in the host's renders, never on a real FM-1**, and its voice cost (voice.c vcost 6) is an **unbenched estimate**: oscillator at 2x with a half-band decimator costs about 2.7x the 1x one in the host. docs/ENGINE-PROPOSAL-SUPERSAW.md has the plan and a decision log of every stage; docs/PLAN-SUPER-SETTINGS.md the packed-settings plan; docs/SOUND-SURVEY.md the survey (Shrub, InfeKt, h1 against ours) and the measurements (tools/measure/measure.py and response.py).
- **Stages done:** 1 oscillator (seven saws, two-sample B-spline PolyBLEP, Szabo's published detune offsets and centre / side curves, a per-note 12 dB high-pass), 2 measurements (aliasing, CPU) and the 2x oversampling the user chose for the top end, 3 filter and envelopes (an optional per-voice 12 dB self-singing filter, FILTER 0 = off by default: the user preferred the sound without it; the attack curve needs nothing, the part's A-CURVE exists), 4 controls (EDIT 1 SPREAD SIDES HPF DRIFT; EDIT 2 CUT RES FILTER DRIVE; DRIFT is each saw's slow pitch wander, top about +-10 cents, in tune by decision; voice.c's drift clock also ticks for SUPER), 5 presets (21, levels pulled to the survey median in app/yh/level_adjust.h LVL_SUPER by tools/renders/level_survey2.py and level_trim.py).
- **Not done (the user's order was: finish the engine, then more sounds, but they paused):** (1) the sound assistant has no words for SUPER (tools/assistant: write them, run the saturation check first); (2) stage 6: the transport-clock ducker (a pump on the beat grid without a DRUMS kick; the existing MASTER DUCK needs the kick) is a shared-code change to PROPOSE, one master control or per part; (3) per-saw stereo width (option B, shared stereo path: PROPOSE first; today width is the part's chorus); (4) stage 7: the device check and the real SUPER voice cost on a real FM-1; (5) README / MANUAL / site still call SUPER "in development" in one line each; the packed extra settings (PLAN-SUPER-SETTINGS.md: reuse existing VF ids, only one VF id is free) are approved and unbuilt, no control needs one yet.
- **Not claimed:** SUPER is not a JP-8000 recreation (never compared with a real recording; the user may supply one: the detune spread, the high-pass and the top end could then be measured against it). Its aliasing is -45 to -34 dB one saw C3 to C7.
- **The user's verdicts so far:** KEYS matches the sketch; ARP PLUCK, OCT BASS, STAB, SWEEP BASS good; both SOLO LEAD and SOLO WIDE kept; the first filter and the attack curves were not wanted / not heard; the second preset set (TRANCE LD, TRANCE PAD, SWEEP PAD, BRASS, SUB BASS, HOUSE BASS, STRINGS, OUTRUN ARP) has NOT been judged yet.
- **Pinned idea (not started): a wavetable engine** after Massive X's way of reading waves: docs/IDEA-WAVETABLE.md (assessment, the numpy sketch in tools/sketches/wavetable_sketch.py, the listening result: the user heard the sweep as clearly different from PHASE and TERRAIN and is thinking about the read modes). Propose first, build nothing without the user.
- **Other open items from the sound survey (docs/SOUND-SURVEY.md):** aliasing in DIGITAL, PHASE, VECTOR, VPS, FMINI, FORMANT, PLAITS, ACID, STRINGS; no limiter or dither at the master; chorus / delay interpolation. The older open list (demo.txt and userpre_page.txt failures, the SOUND ASSISTANT, the device check) is in HANDOFF-ARCHIVE.md.

Next session: "Read the Start here section of HANDOFF.md, then <judge the second SUPER preset set | the sound assistant's SUPER words | the ducker proposal | the device check>."

## Start here (2026-12-09, latest: ALLOY free routing, stages A1 + A2 done; NEXT: stage A3/B or the user's pick)

**State.** ALLOY (app/yh/eng_alloy.c, ENGI_ALLOY 13; proposal, decisions, measurements: docs/ENGINE-PROPOSAL-MEGA.md) is now a list of EIGHT SLOTS, each one module, run in order on two buses (A, B) that are summed at the end. Modules (core.h ALM_*, 6-bit MODULE field): sources SAWS, SAW, SQUARE, TRI, SINE, TABLE, FM, NOISE (COLOR), PULSE (WIDTH, OCT), SYNC (RATIO, OCT) at 88.2 kHz, halved, added to the slot's bus; processors FILTER (RES KEY MODE LP/BP/HP/NOTCH), DRIVE, FOLD (0 = bypass), LADDER, HIPASS, CRUSH (AMOUNT bits, RATE), TUBE (asymmetric clip: DRIVE, BIAS, SOFT/HARD, DC-blocked). Sources are RMS-matched (AL_RMS2); FORMANT DONE (module 18): three parallel TPT band-passes at a male voice's A E I O U formants (AMOUNT = VOWEL morph, S1 RES = peak width, S2 SHIFT = all peaks +-1 octave); measured peaks within 1 % of the table and -5/-11 dB for F2/F3; cost 2; level depends on pitch by nature (formants are fixed in Hz). PER-VOICE X DONE: a voice's own sources (ENV, VEL, KEY, RAND, ENV 2/3) on X1..X4 reach the S settings per voice (vmod_t.x[4], mod.c mod_voice, al_render adds it to the track's xo); measured: VEL changes the pulse width per note, ENV sweeps FM brightness. RANDOM DONE: two settings SEED (0 off, 1..127) and SIZE (2..8 slots) on the row RANDOM (P_ALSD, P_ALSZ; al_gen) fill the slot list deterministically from the seed: sources first (a FM/ring/second-bus roll with two or more), then a filter or ladder and other processors, cost kept <= 10 (alloy_cost, voice.c), at most two filters in a row; swept all 127 seeds x 6 sizes: none silent, none clipping, level spread 300..1300 rms. The seed/size are the edit entries; edits after it go over it (ed_restore / synth_edit_unpack put the seed first). S-setting modulation DONE: the matrix's X1..X4 destinations (20..23, shown only on ALLOY) are aimed by four engine settings (FX_ALX, P_AL24/25: 1 + 4 slot + setting) at any slot's S1..S4, per block, by a fraction of the setting's range (engine_t.modx / modx_name, mod.c); not built: COMB (RAM), more tables, formant, stereo, per-voice (envelope) modulation of the S settings. A slot's AMOUNT is the engine setting P_E0 + slot (matrix E1..E8, knobs reach it); MODULE, BUS and four settings S1..S4 are packed fields FX_ALB + 7 * slot + field in 24 bank words P_AL0.. (core.h ALB_SLOT; names by module in eng_alloy.c al_fdesc). VF ids past 0xCF live at 0x800 (core.h VF/VFK); sound_row_t ids are 16 bits. The EDIT page shows three rows a slot (MODULE BUS AMOUNT / S1..S3 / S4). An edit of any field of a bank word is ONE entry of the list (edit.c ed_cx: the word whole), so 8 slots fit SYN_EDIT_MAX 36.
- **Presets** (tools/alloy_presets.py, ALLOY_X, unchanged format) are converted to slots by al_pset: 0 SAWS, 1 the basic source, 2 HIPASS, 4..7 the old four stages (so the matrix's AMT 1..4 still reach them), 3 empty. Renders of all 16 match the old fixed layout in band energy (FM EP differs by phase: its feedback is chaotic). **The user decided: no more factory presets for ALLOY**; the job is components the user combines and validates by ear.
- **Tests:** alloy.txt (slot ids ix = 397 + 7 * slot + field; edit count, user-preset round trip, EDIT page), a 40-seed random-patch stress (all 8 slots random modules/settings: bounded, no NaN) was run by hand; all area scripts pass except the old demo.txt (nev0).
- **Not done (next):** Stage B DONE: a source's ROUTE = bus (A/B) + join (ADD, MULT = ring: bus x source, depth = amount; > FM = its signal phase-modulates the next basic source, amount = index 0..10 rad; order matters, a MULT slot before any source on its bus gives silence); the buses are just summed (no MIX level); vcost from slots is an estimate (voice.c), never benched on the unit;  new modules (RING, PHASE SHAPER, NOISE, a second table = stage D); rows show OFF slots (skip them if cheap); docs (README/MANUAL/site still say ALLOY "in development"; the sound assistant lacks ALLOY words); HYBRID mentions in tools; free RAM 9,588 B (8,192 kept spare); local commits unpushed (push only on "push", main only).
- **The user's rules in force:** measure before changing; never claim a sound is good (they judge: grit when it should be clean etc.); RMS-matched renders posted as files; propose then wait for anything that changes what a control does; textbook behaviour as-is, ask about taste only.

Next session: "Read the Start here section of HANDOFF.md, then <ALLOY stage B: the join modes (MULT, FM into the next slot) | the randomizer | component validation renders | docs>".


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
