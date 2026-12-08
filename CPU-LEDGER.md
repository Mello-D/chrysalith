# CPU ledger

Where the audio's time goes, scene by scene, and every change the audit makes (CPU-AUDIT.md is the plan). Each
change adds a line under "Changes": what it saved, whether the sound is the same, and the user's verdict.

## How to measure

```
tools/bench/bench.py                         # all seven scenes, 4 runs each, both levels (~1 min)
tools/bench/bench.py S1 S2 --vs baseline     # two scenes, with the change against the saved baseline
tools/bench/bench.py --save NAME             # keep the results (tools/bench/results/NAME.json)
tools/bench/renders.py check                 # same sound? the quick render set vs HEAD, byte for byte (~20 s)
tools/bench/renders.py check --set full      # .. the full set: 364 WAVs (~4 min)
tools/bench/renders.py render OUTDIR         # the set as WAVs, for a listen
tools/bench/devbench.sh                      # the device's cost table (a test firmware; flash, photograph)
tools/bench/testsong.py                      # the test project again (tools/bench/chrysalith-cpu-tests.bak)
tools/bench/bench.py TA TB TC TD             # .. its sections, restored and loaded as on the FM-1, played
tools/bench/testsong2.py                     # the second test project (2026-12-04: MOD / UNI / FX / ALL on the S2D scene; tools/bench/chrysalith-cpu-tests2.bak)
tools/bench/testsong3.py                     # the third (REAL / CEIL / U+O / U+S / OSC: the worst realistic case, set 2's E split)
tools/bench/bench.py YA..YE ZA..ZE            # .. sets 2 and 3's sections, restored, loaded and played on the host
tools/bench/featcost.py [RUNS]                # each new feature's cost alone, ticks a sample (WALL, both cores), on the S2D scene
tools/bench/costs.py                         # every sound, K2..K4 effect and K1 pattern, scaled to the device (~20 s):
                                             # results/costs.json and the page build/bench/costs.html
```

**The test project (2026-11-27): the device read on the same music every time.** tools/bench/chrysalith-cpu-tests.bak
(a backup, version 2: the settings and the four projects) holds PROJECT 4: **A** S1 (CHORDS alone, C F Dm Em a bar
each, held and strummed, K2..K4 100), **B** S2D (16ths on all four tracks, every K2..K4 100: the bar), **C** S3
(the loop's CHORDS and drums, BASS and LEAD muted, knobs at power-on), **D** S2 (the loop and drums, every K2..K4
100). On the host each loads to its scene's load (WALL TA 264 / S1 277: held a bar, not 2 s; TB 549 / S2D 553; TC
292 / S3 292; TD 500 / S2 511). **On the FM-1:** the installer's backup page (http://localhost:8001/backup/), RESTORE
the file, SEL yes (it replaces the settings and all four projects); then SAVE, K1 PROJECT 4, K2 the section, K3
LOAD, OCT+; HOME, PLAY; GLO MENU's CPU STATS reset, ~30 s, photograph CPU / PEAK / DROPOUTS / VOICES CUT.

- **Units (host):** TSC ticks a sample (~ the host's cycles; this machine, WSL2). The host varies ±5–10 % run to run:
  4 runs, each row's least. Differences under ~5 % are noise.
- **Level 1** (few timers) gives the totals and the parts; **level 2** (timers inside the voices and the effects) the
  stages, each row its own time with the timers' own cost taken off (a lap timed against itself, ~30 ticks, x each
  row's count). Level 2's rows are summed over the parts.
- **Cores:** the host runs the second core's job inline; core 0 here is the audio half less that job, core 1 the job.
- **WALL is the device's readout (2026-11-26):** base's CPU (main_fm1.c) times core 0's whole audio block, its wait
  for the second core in it. So the number to bring down is **WALL = core 0's work + its wait** (the row split.wait: each
  chunk, the job's time less core 0's own work meanwhile), not the busier core's sum. Core 0's serial work (the
  sequencer, the plan, the mix, its parts' sums) is in WALL whatever the balance. `--cfg 'NAME VALUE'` builds the
  bench with a #define, for an A/B of a switch in the source.
- **Host is not the device:** the device paid ~2x the host's share for the effects' fixed charge (HANDOFF-ARCHIVE
  2026-11-24). The device's own numbers come from the devbench table and the GLO readout (CPU, PEAK, DROPOUTS,
  VOICES CUT), photographed at the checkpoints.
- The probes are in the source as macros (app/bench.h, rows in app/bench_rows.h) that are nothing unless
  tools/bench builds a copy with a bench_cfg.h beside it: the firmware and the normal host are untouched (364 WAVs
  byte for byte, the image the same size).

## The scenes

| | What | Window |
|---|---|---|
| S1 | The user's case: CHORDS (FM6 TINE EP, SELENITE) playing chords, K2..K4 100 % | 4 x C F Dm Em, 2 s each, strummed |
| S2 | The bar: demo.txt's loop (CHORDS BASS LEAD, FM6) + a drum beat (STUDIO KIT), all four tracks' K2..K4 100 % | 8 bars at 90 BPM |
| S2D | The device's S2 (the user's): the four power-on tracks, each recorded alone with 16ths on every step (held half a step; CHORDS a chord a 16th), every K2..K4 100 % | 8 bars |
| S3 | Everyday: the loop's CHORDS + the drum beat (BASS, LEAD muted), knobs at power-on | 8 bars |
| S4 | Each engine on part 0, its first preset, C3 G3 C4 E4 held, no effects | 2 s each |
| S5 | Each effect alone at full on part 0 (TINE EP), the same chord | 1.5 s each |
| S6 | Idle: power-on's project, nothing playing | 6 s |
| S7 | The loop playing, CHORDS' and LEAD's arps on (UP, HOLD) | 8 bars |

The scenes' scripts: tools/bench/bench.py `scene()` (written to build/bench/scenes/). S2 uses the power-on tracks; a
heavier-engine S2 can be added if the device says S2 passes easily.

## Baseline (2026-11-26, commit after 3165545; host)

Totals, TSC ticks a sample (core 0 / core 1 / both):

| Scene | core 0 | core 1 | both | busier |
|---|---|---|---|---|
| S1 | 212 | 284 | 496 | core 1 |
| S2 | 501 | 413 | 914 | core 0 |
| S3 | 275 | 237 | 512 | core 0 |
| S6 | 88 | 55 | 144 | core 0 |
| S7 | 260 | 256 | 517 | core 0 |

**S2, the bar (both cores 914):** DRUMS (part 3) 218 on core 0 alone (voices 84: DRUM 67; effects 134 at K 100),
CHORDS 179, BASS 194, LEAD 125; the plate 47, the parts' sums 59, the mix 29, the sequencer 7. Level 2: FM6 111
(operators 77), DRUM 67, the effects' setup 81, head 22, glide 14, shaping 13.

**S1 (both 496):** CHORDS' voices 206 (FM6 190: operators 145), its effects 99 (setup 29, CHORUS / DELAY / CRACKLE /
WOBBLE ~10..18 each), the plate 46, the parts' sums 52, the mix 30, the split's own 10, three idle parts ~32.

**S6, idle (both 144):** the parts' sums 55, the mix 28, each idle part's voices ~6 (track_render's setup: bends,
LFO) and effects ~7 (the presets' own DELAY / CHORUS floors), the plate asleep 4.

**S4, each engine (part 0's voices, a 4-note chord):** JUNO 595, HYBRID 376, DRIFT 234, FM6 224, STRINGS 199, VOICE
193, TERRAIN 166, NOISE 158, MINI 153, VECTOR 147, ACID 147, WSEQ 141, DIGITAL 136, WHEEL 116, MODAL 111, KALIMBA 99,
OMNI 97, GUITAR 46, ANALOG 44, VPS 39, PLAITS 39, ANIMAL 31, PHASE 28, DRUM 28, LOFI 19.

**S5, each effect alone (part 0's effects; own pass + the rest: setup, head, glide, out):** RES 83, PHONE 75, RADIO
73, SAT 57, PHASER 54, FOLD 54, SPUTTER 50, RING 48, GRAINS 47, CRUSH 47, COLOUR 46, SHIMMER 42, AMP 41, DELAY 41,
FORMANT 38, GLITCH 38, WARP 38, CHORUS 37, DOWNS 36, CRACKLE 35, FREEZE 35, SUBOCT 33, OCTUP 29, WOBBLE 29, DRIVE 26,
LOWPASS 26, TAPESTOP 24, WEAR 22, PAN 20, PATTERN 18 (mode 0: its fixed charge only), none 0.7. The fixed charge is
~16–20 a part with any effect on; the grit effects (SAT FOLD CRUSH RING AMP FORMANT DOWNS SPUTTER RADIO PHONE) ~32–49,
as they switch on the level match (agc).

**Device, the cost table (tools/bench/devbench.sh, flashed 2026-11-26; % of one core, the audio silent; read from
the user's photo):**
- Each effect alone at full (S5, a saw-ish tone in, the last part): NONE 0.3; LPF 3.5, WEAR 3.6, OCT 3.7, DRV 3.9,
  PAN 4.1, WOW 4.2, DUST 4.2, SUB 4.3, FRZ 4.4, DOWN 4.6, FOLD 5.0, CRSH 5.0, PAT 5.0, RING 5.1, GLT 5.1, TSTP 5.1,
  SAT 5.2, CHO 5.2, FORM 5.2, AMP 5.5, ECHO 5.7, WARP 5.7, PHS 5.8, SHIM 5.8, SPUT 6.0, COL 6.1, RAD 6.9, GRN 6.9,
  PHON 6.8, RES 9.3. **ALL (every effect at half) 64.8**; PLATE 3.1 (it was 5.8 before the half rate).
- Each engine's chord of four (S4): HYBR 37.8, STRI 32.2, JUNO 29.2, VOIC 22.4, FM6 20.8, DRIF 17.9, NOIS 15.4, WSEQ
  15.2, VECT 14.1, TERR 12.7, WHEE 12.4, DIGI 12.0, MODA 11.9, OMNI 11.3, KALI 10.9, ANIM 9.4, GUIT 8.3, MINI 8.0,
  ACID 6.1, ANAL 5.9, VPS 4.5, PLAI 4.1, PHAS 3.8, LOFI 2.4.
- **After the fix (lay_chs, 2026-11-26, the user's photo):** ALL **37.7**, COLD 40.7; the rest as above within ~0.5
  (RES 8.5, FM6 20.8, HYBR 37.1, JUNO 29.0, STRI 32.2).
- **Against the last table (2026-11-24, the ninth):** FM6 20.7 -> 20.8, NOIS 15.3 -> 15.4, the effects alone about
  the same (LPF 3.7 -> 3.5, RES 10.5 -> 9.3), but **ALL 33.5 -> 64.8: nearly doubled** with no single effect dearer.
  Something that only shows with many effects on together has grown since 2026-11-24 (candidates: the commits
  since, e.g. the knobs' character values, the glide's mask, ECHO at its rate, the effects interplay). A lead for
  area 2, and it bears on S2 (four parts, effects up).
- **The device differs from the host by engine:** host ticks per device % run ~10 for most (FM6 10.8), but JUNO 20,
  ACID 24, MINI 19 (dearer on the host), STRINGS 6.2, GUITAR 5.6, ANIMAL 3.3 (dearer on the device). Rank engines by
  the device: HYBRID, STRINGS, JUNO, VOICE, FM6.
- **GLO on the normal firmware (2026-11-26, the user's readings; CPU / PEAK / DROPOUTS / VOICES CUT, ~30 s after
  GLO MENU's CPU STATS reset):**
  - **S1** (CHORDS, TINE EP on SELENITE, chords, K2..K4 100): **65 % / 72 % / 0 / 0.** Passes, with ~30 % to spare.
  - **S2** (the user's own: all four power-on tracks, their default sounds and gems, ~16th notes on every track,
    every track's K2..K4 100): **185 % / 191 % / 4437 / 425.** Fails badly: the busier core needs ~1.9x its time,
    even with the load guard cutting voices. Denser than the bench's S2 (demo's loop is quarters and eighths), so
    more voices sound at once; the bench's S2 by the S1 ratio (65 % / host 284) would be ~115 %.
  - **What it means:** the bar (S2, DROPOUTS 0) needs the busier core roughly halved, ~185 -> under ~90 %. No single
    area does that; the ALL regression (effects together, 33.5 -> 64.8) and the kit pinned on core 0 are the two
    biggest suspects, as S2 is four parts with every effect knob up. A denser S2 for the bench (16ths on all four
    tracks) should be added so the host tracks the case the device fails.

- **GLO on the test project (2026-11-27, the user's readings; firmware 83add4b: area 4's plan, FM6's hand loop, area
  2's character values; CPU / PEAK / DROPOUTS / VOICES CUT, ~30 s after CPU STATS' reset):**
  - **A (S1): 63 % / 77 % / 0 / 0.** (Hand-played before: 65 / 72.)
  - **B (S2D): 159 % / 180 % / 3728 / 288.** (Hand-played before: 185 / 191 / 4437 / 425: not the same music, but
    the same kind; the gains since read ~1.15x.) Still fails: the bar (DROPOUTS 0) needs ~159 -> under ~90 %, **~1.8x
    more**. Device % per host WALL tick: A 0.24, B 0.29: the device pays more for B's (effects, the kit) than A's.
  - These are the baseline for every later reading: the same sections, the same reset.

- **Device, the cost table across the effect cuts (2026-11-27, the user's photos; devbench at 638b359 / d93e25b /
  5c553ea, the installer's list):** the cuts pay on the device too, every step:
  - **ALL 40.1 -> 36.1 -> 33.1** (-17 %), **COLD 45.1 -> 41.6 -> 39.3**: ALL stays ~5-6 under COLD in all three, so
    the effects' code still fits the flash cache with every effect on (the +2 KB of layers code, 52,784 -> 54,788 B,
    costs nothing seen here).
  - Alone: RES 8.5 -> 6.2 -> 3.7, PHS 5.6 -> 4.4 -> 4.1, RAD 5.9 -> 5.3 -> 4.8, PHON 6.0 -> 5.2 -> 4.8, SHIM 5.7 -> 5.7
    -> 4.6, GRN 6.7 -> 6.7 -> 5.4, COL 6.1 -> 5.9 -> 5.2, CHO 5.0 -> 4.5, FORM 4.4 -> 4.1, SUB 4.3 -> 3.8, DUST 4.0 ->
    3.7, FRZ 4.4 -> 4.2, SPUT 5.3 -> 4.8 -> 5.0; the rest within ~0.2. No effect got dearer.
  - The engines' chords unchanged (FM6 18.7 / 18.6 / 18.6, HYBR 37.7 / 37.8 / 37.3, JUNO 29.0 / 29.1 / 29.1).
  - **So GLO B's 153 -> 162 is not the effects' own cost.** Left: the whole scene's code against the cache (four
    parts' engines, the kit, the plate and the effects together, which the devbench never runs at once), or GLO B's
    run-to-run spread (153 and 162 were read on different flashes, never twice on one).
- **GLO B twice on each, one sitting (2026-11-28, the user's readings; CPU / PEAK / DROPOUTS / VOICES CUT):**
  - 638b359: 153 / 176 / 2640 / 205; 152 / 175 / 2637 / 205.
  - d93e25b: 156 / 176 / 2636 / 205; 156 / 175 / 2759 / 214.
  - 5c553ea (the release): 161 / 181 / 2636 / 205; 161 / 182 / 2640 / 205.
  - **The spread is ~1: the rise is real, 152.5 -> 156 -> 161 (+5.6 %)**, while the devbench's effects fell 17 %
    and the host's WALL 9 %. DROPOUTS and VOICES CUT barely move (the load guard holds them), so CPU is the reading.
  - **The layout moved:** layers.c sits before part_block, synth_render, every engine, the kit, the plate and the
    tables (SINE, the kits) in the flash, so all of that moved +306 B at d93e25b and +2002 B at 5c553ea (objdump -t).
    The cache maps by address within a 4 KB way (8 ways), so the same hot code lands on other sets: the devbench
    times one thing at a time and fits, the scene does not.
  - **The test (built 2026-11-28, the installer's list; tools/bench/devbench_pkgs.sh --pad: unrun code in layers.c,
    called from a setter under a test never true):** "5c553ea, engines placed as at 638b359" (pad 259: the code from
    part_block on at 638b359's sets, within 4 B) and "638b359, engines placed as at 5c553ea" (pad 247: at 5c553ea's
    sets, within 4 B). If the first reads ~152 and the second ~161, it is the layout, not the code.
  - **Read (2026-11-28, the user):** 5c553ea at 638b359's places 163 / 163 (PEAK 184 / 183); 638b359 at 5c553ea's
    places 151 / 151 (PEAK 172 / 173). **Not the layout:** each reads as its own build (161, 152.5) within ~2.
  - **What B runs (host TB, level 2, 2026-11-28):** DELAY, FORMANT, SHIMMER, RADIO, WOBBLE, CRACKLE, CRUSH, CHORUS,
    FOLD, FREEZE, WEAR; no RESONATOR, PHASER, SPUTTER, GRANULAR, COLOUR (the devbench's biggest falls). d93e25b's cuts
    in B: RADIO and CRUSH only (+3.5 on the device); 5c553ea's: FORMANT, SHIMMER, CRACKLE, CHORUS, FREEZE, RADIO's
    quarter rate, DELAY's mix (+5). Their code grew (bytes, 638b359 -> 5c553ea): FREEZE +506, the band +380, DELAY
    +368, CHORUS +338, SHIMMER +280, FORMANT +234: ~+2.1 KB of B's hot code.
  - **Next test, the cache's size (built, the installer's list):** 638b359 with a filler run before each part's
    layers every block (tools/bench/devbench_pkgs.sh --hot: n stores, ~8 n B; its own work ~2 n cycles a call,
    under ~1 % of a core at 4 KB): "+ 2 KB" (hot 256) and "+ 4 KB" (hot 512). ~152 both = the bytes cost nothing:
    the cuts' own work on the device (state, converts, the pairs). Rising ~+5 / ~+10 = B's hot code is past the
    cache: every hot byte costs, and the cuts must shrink code as well as work.
  - **Read (2026-11-28, the user; ~36 s runs, not ~30, so DROPOUTS / VOICES CUT ~1.2x):** + 2 KB: **181 / 183 %**
    (PEAK 202 / 202, DROPOUTS 3079 / 3114, VOICES CUT 241 / 243); + 4 KB: **204 / 209 %** (PEAK 231 / 229, DROPOUTS
    165 / 104, VOICES CUT 173 / 166). (The two pairs taken as + 2 KB then + 4 KB, the list's order.)
  - **The cache's size is the lever: ~+30 points for 2 KB of hot code, ~+54 for 4 KB, ~13-15 a KB** against 152.5,
    where the filler's own work is under ~1 point. B's hot code (both cores: they share one instruction cache,
    base/docs/SECOND-CORE.md) is well past 32 KB, so every hot byte run each block costs flash refills (~250-300
    cycles a 32 B line, if each call misses its whole body: 4 calls x 64 lines a block for 2 KB). This explains the
    cuts: more work saved, but ~2 KB more of B's hot code, most of it run every block.
  - The + 4 KB's DROPOUTS fall to ~100 (from ~3100) with CPU over 200 %: a different regime (the guard or the
    audio's own overrun handling), not understood; CPU is the reading.
  - **What it points to:** (1) the hot code into RAM: today the RAM code region (32 KiB, shared) holds only the
    flash's own routines (5,800 B: fl_prog_ram, fl_erase4k_ram ...), no audio code: ~26 KB free for it (.c1_text,
    SECOND-CORE.md; calls between the flash and RAM through PLAT_FAR, plat.h). The earlier "SRAM a little slower
    than the cache" (FM6's devbench, 2026-11-27) was measured alone, where the code fits; in B it misses.
    (2) Smaller hot code: the cuts' copies (the band's two, FREEZE's held branch, the echo's segment loops) and
    lay_block (19 KB) / ly_patp (19 KB). (3) Cost every change by its code bytes too, not only the host's ticks.
- **The RAM test (built 2026-11-28, the installer's list: "RAM test: release code (dc216a1), FM6 + kit + plate run
  from RAM"; tools/bench/ram_group.py engines, its crossings in tools/bench/ram_group.json):** the per-block call
  tree of FM6, the kit and the plate (roots fm6_render, fm6_block, drum_render, drum_bus, drum_mach_block,
  mi_reverb_process; read off the flash build's call graph) in .app_ram: **23,804 B, RAM code 29,604 B of 32 KiB,
  SRAM free 21,816 B**; every build check passes (ramcode.py: calls out of RAM or through a pointer only in the six
  vouched for). The moved functions within a few bytes of the flash build's (22,426 -> 23,492 B: fm6_block +1,048,
  fm6_sync inlined in it), so the same inlining: what changes is where the code runs. **What it took:** clang 4
  inlines nothing across sections, so every helper the tree inlines needs a RAM copy (NAME_r: ~60, the base's
  fastmath ones in the engines' prelude and the plate's unit); calls between RAM and the flash through a pointer
  (memset, memcpy, plat_core via fm1_cnum(), res_blob out; drum_bus, drum_mach_block, drum_gm_ix,
  mi_reverb_process in). A real change would want this done by hand in the sources (or base support for it).
  - **Read (the user, 2026-11-28, two 33 s runs): CPU 93 / 93 %, PEAK 110 / 111, DROPOUTS 227 / 227, VOICES CUT
    423 / 423** (the release: 161 / 183 / 4195 / 325). **-68 points from moving 23.8 KB**: the cache was the cost.
    B's average now under 100 %, its peak still over. VOICES CUT up ~100 (not understood: more blocks run, so more
    notes reach the voice limit? or the steal counts against a run with fewer dropped blocks); the sound not yet
    checked by the host instead (below). RAM code is now 29.6 of 32 KiB: little room for B's effects without a bigger region
    or smaller code.
  - **The same sound (host, 2026-11-28):** the generated app (build/bench/pkg/normal-dc216a1-ram-engines/app) in a
    worktree of dc216a1 (build/bench/ramhost), its host built (its .app_ram 33 KB on x86), tools/bench/renders.py
    check --set full --ref dc216a1: **364 WAVs, all the same bits.** The host runs FM6's C operators, not
    fm6_op_pi32.S, but the .S only changed section, not a byte of code.
- **The move by hand (2026-11-28, in the sources; ram_group.py no longer needed for it):** yh_compat.h `YH_RAM`
  (section .app_ram + `flatten`) and `YH_FAR` (plat.h PLAT_FAR's pointer; plat.h clashes with dsp.c). clang 4.0.1
  inlines a plain helper only within its own section (tested: a static inline into an .app_ram function stays a
  call), but `flatten` inlines every call it can, through levels the normal inliner already joined, so the ~60
  RAM copies of the test are gone: fastmath.h's helpers, clamp, fm6_sync are inlined into the RAM functions. Left
  as calls: the noinline ones (the kit's and the LCD-4's own, the erratum's yh_umulsh / yh_usmulsh: YH_RAM
  themselves) and two flatten does not reach (fm6_env_advance under fm6_env_get). Shared with XIP code, so
  renamed `_ram` in RAM and called far by a macro of the old name: yh_mulsh, tsvf_coef_k, fm6_env_advance. Out
  to XIP, far: plat_core (fm1_cnum; the BSP's inline read can't be included twice, inline asm outside the BSP is
  refused), memset, memcpy, res_blob. In, far: drum_bus (voice.c), drum_mach_block, mi_reverb_process (synth.c).
  FM6's four .S loops in .app_ram.fm6_op_* (fm6_asm.py writes it so). fm1.toml ram_code_allow: the seven.
  **23,972 B of .app_ram, 28 functions; SRAM free 21,688 B (8,192 spare); image 470,040 B (from 477,204: the RAM
  code is stored LZMA-packed)**; every check passes, fm6_asm_check 0 mismatches. **The same bits: the full render
  set (364 WAVs) before and after, both from this tree (renders.py render, sha256)**; check --ref HEAD can't judge
  it today: HEAD against itself differs (the ref worktree takes base at its commit, the tree has base's uncommitted
  lcd / input edits).
  - **Read (the user, 2026-11-28, ecf8f8d, two 30 s runs): CPU 96 / 97 %, PEAK 113 / 114, DROPOUTS 475 / 447,
    VOICES CUT 368 / 368** (the release before, 5c553ea: 161 / 183 / 4195 / 325; the generated test: 93 / 110 / 227
    / 423, 33 s runs). -65 points: the hand move keeps the test's win, ~3-4 points short of it. Not the RAM code:
    function for function the same as the test's within bytes (fm6_render +122, dx_run +54: the far calls to
    yh_mulsh, fm6_env_advance, tsvf_coef_k; the test's helper copies came out inlined there too), the app's code
    the same (dc216a1 = aa3defa in app/). What differs: the XIP side, B's hot code ~440 B lower (lay_block 0x2036422
    -> 0x203626a: other cache sets; the layout's effect read ~2 points before) and the XIP engines' calls to the
    three now through a pointer into RAM. DROPOUTS double near a PEAK of ~113 (they count blocks over the edge);
    not chased: the next group's ~13 KB matters more.
- **The RAM region is not 32 KiB:** fm1.toml has ram_layout = "packed" (base/device/app_packed.ld): .ram_text
  (the flash's routines, then .app_ram) is packed into one SRAM budget with .data, .bss and the pool, no cap of its
  own; the limit is SRAM free less the 8 KB spare (fm1.toml pool_spare; nothing uses the free SRAM at run time).
  Today 21.7 KB free: ~13.5 KB more code, ~19.5 KB with pool_spare = 2048. **Melodee** (keremimo/melodee) has
  RAMTEXT 0x7F00 for its flash and DSP routines and puts its whole audio graph (373 functions: the ISR, every
  enabled engine's callbacks, what they reach) in `.audio_text` in its POOL (0x57600, ~340 KB): tools/audio_ram.py
  over the LLVM IR after inlining sets each function's section and makes a call that crosses XIP / SRAM a volatile
  pointer load, its build checking every audio function's address; libc's memcpy / memset copies at the section's
  high end, within a direct call's reach of the XIP image's start. So the same idea at a larger scale, its region
  the pool's budget, not a fixed one.
- **What else of B runs every block (host coverage, S2D under gcov, 61,584 blocks; device sizes; "run" = the
  blocks gcov saw executed):** still in XIP, 33 functions called at least once in 10 blocks, 48.5 KB, ~33 KB of it
  run: lay_block 19,028 B (8 calls a block, 63 % run: ~12 KB), synth_render 6,610 (86 %), part_block 4,998 (8 a
  block, 72 %), ly_echo_p 4,586 (30 %), ly_freeze 1,340, ly_shim 1,040, lay_chs 852, synth_chord_plate 590,
  ly_chorus 1,032, ly_view_swap 460, parts_into 454, lay_row 370 (16 a block), harp_chord 568, ly_c_band 664, the
  small ly_c_* (~1.5 KB), drum_side_begin 512, fm6_done 238 (6 a block), mod_begin 1,164 (14 %). ly_patp is
  never called in S2D. What fits now (13.5 KB): synth_render + part_block + parts_into + lay_chs + fm6_done
  (~13.2 KB); lay_block, the biggest, needs ~19 KB: its cold branches out of line first (12 KB of it runs), or
  pool_spare lowered.

- **The second group and the rest of B's hot graph in RAM (2026-11-28, by hand as above):** `YH_RAM` + noinline on
  synth.c's synth_render, part_block, parts_into, split_voices, parts_job, syn_greedy; layers.c's lay_block and every
  noinline effect helper (ly_* / lay_*, 26 of them) but ly_patp, plus ly_note and ly_view_swap; voice.c's track_post,
  track_phaser, track_filter, tf_run, tf_sides; mod.c's mod_begin, mod_end, mod_voice, ms_tick; eng_drum.c's
  drum_side_begin; eng_fm6.c's fm6_done; yh_l as yh_l_ram (far by its old name, as yh_mulsh). **noinline on the
  drivers matters:** flatten alone put a whole copy of parts_into's tree in parts_job (31 KB) and split_voices (5 KB):
  .app_ram 90 KB. Out to XIP, far: plat_core (layers.c's LYG and lay_block's lc), plat_ticks24 (syn_t), the three
  cpu2 calls, memset / memcpy (yh_compat.h: macros on the device), a note's way in (trk_note_on1 / off1: 2.6 KB that
  pull in the voice allocator, run a note not a block), syn_shed (the load guard: rare, now noinline in XIP),
  track_comb (no preset's COMB), ly_patp (19 KB; PATTERN's buffer modes: never in S2D). In, far: synth_render
  (app.c). fm1.toml ram_code_allow: 22 functions. Left in XIP of S2D's list: synth_chord_plate / harp_chord (play.c,
  the UI's), ly_patp. **RAM code 84,016 B (the app's ~78.2 KB, 86 functions with the flash's own; ~54.2 KB new:
  lay_block 20,476, synth_render 6,368, part_block 5,108, ly_echo_p 4,584 ...); SRAM free 83,716 -> 29,476 B (8,192
  spare kept); image 472,008 -> 455,092 B;** every check passes. **The same bits: the full render set (364 WAVs)
  before and after from this tree (sha256), and all 54 host shots (basic, view, screens, demo) against HEAD's.**
  **Device (GLO B, the user, 8886ba8, two ~30 s runs): CPU 44 / 45 %, PEAK 54 / 56, DROPOUTS 0 / 0, VOICES CUT
  0 / 0** (from 96 / 97, 113 / 114, 475 / 447, 368 at ecf8f8d; 161 / 183 / 4195 / 325 at 5c553ea). B under half the
  core at its peak: the flash's cache misses were most of B's cost.

## Area 4's start (2026-11-26, results/a4-start.json; host, TSC ticks a sample)

| Scene | core 0 | core 1 | WALL (device's measure) | core 0's wait |
|---|---|---|---|---|
| S1 | 224 | 291 | 341 | 117 |
| S2 | 559 | 449 | 613 | 55 |
| S2D | 569 | 485 | 637 | 68 |
| S3 | 301 | 257 | 342 | 40 |
| S6 | 94 | 60 | 106 | 12 |

S2D (the device's 185 %): CHORDS 249 (FM6 voices 135, operators 137 over all parts), BASS 221, LEAD 164, DRUMS 212
(voices 73, effects 138), the plate 47, the sums 60, the mix 30, the sequencer 13. Effects 1.6x the voices (setup
101, the level match 64, DELAY 63, RADIO 41, SHIMMER 39). By S1's ratio (WALL 341 against the device's 65 %), S2D's 637
would read ~120 % on the device; it reads 185: the device pays more for the effects than the host does (as the
cost table said: the fixed charge ~2x).

### What the baseline says (leads for the areas)

1. ~~S2's busier core is core 0, by DRUMS: moving the kit's effects to core 1 is the biggest lever~~ **Tried
   (2026-11-26), no gain:** the bench's busier-core sum was the wrong measure (WALL, above). syn_plan already balances
   the parallel half by moving the other parts: by S2D's weights the best way the kit's move allows is ~3 % under
   today's (the ideal ~437 against 454), and with the effects weighted 2x as on the device, also ~3 %. Built and
   measured anyway (branch area4-kit-core1: same sound, WALL no better). Area 4's levers left: core 0's serial work
   and the idle parts (4. below), the wait (S1 117: one FM6 part, area 1).
2. **FM6's operators** are ~70 % of FM6's time (S1 145 of 190); FM6 is S1's limit on core 1 (area 1).
3. **The effects' fixed charge** (setup, head, glide, shaping): ~29 in S1, ~130 in S2 (area 2).
4. **Fixed costs with nothing playing:** the parts' sums (parts_into) ~28 a core, the mix ~28, the idle parts' voices
   and floors ~6–7 each: ~140 at idle (areas 4, 7). Not looked at before.
5. **The heaviest engines** for area 5, by the device: HYBRID (1.8x FM6), STRINGS (1.5x), JUNO (1.4x), VOICE, FM6.
8. **The device's ALL doubled since 2026-11-24** (33.5 -> 64.8; see the device table above): code size against the
   32 KB flash cache (lay_block 11.2 -> 26.2 KB, most of it 663b3b3's character); fixed (lay_chs, Changes): ALL 37.7,
   COLD 40.7 on the device (2026-11-26). ALL under COLD by ~3 as on 2026-11-24 (2.4): it fits again; the ~4 left over
   33.5 is the gems' and the character's own work.
6. **The sequencer and arps** cost ~4–7 (S7, S2): area 8 is small, as expected.
7. Seen while building S2 (the loop stopped, K2..K4 up): LEAD's effects kept running on silence (~116: SHIMMER,
   DELAY): the "asleep" test waits for the tails (HANDOFF's (1)); worth a look with area 4.

## Area 4's balance (2026-11-27, results/a4-balance.json; host, TSC ticks a sample)

**S1's wait was the host's own:** the plan's weights are plat_ticks24's ticks, which on the host are clock_gettime at
24 a us: ~170 a chunk of S1 on this machine (the device: ~22,000), the idle parts 1-2 ticks, the timer's own cost
in them. With them the host split S1's FM6 part about half the chunks; unsplit, the part went whole to core 1 and core
0 waited (117 of S1's WALL 341). The bench now times the plan by the TSC (synth.c syn_t: plat_ticks24 on the device
and the normal host): S1 split nearly always, its wait ~30. **The device's choice is not known** (its clock was never
too coarse, so it may have split S1 all along: S1's 65 % then already had it).

Then two changes to the plan, by interleaved A/B (4 scenes, 6 runs each, run twice):
- **The weights the mean of the last two chunks** (syn_smooth), not up at once and down 1/16 a chunk: a part stayed
  heavy ~20 chunks after its notes thinned, and a host hiccup held a part's weight up as long. WALL S1 288 -> 277,
  S2 547 -> 506, S2D 585 -> 550, S3 313 -> 281.
- **Each core's own time** (syn_wo: the core's time in parallel less what the weights count: the parts' sums, the
  kit's clock, the split's mix) in the plan's sums: S1 ~3 %, S2 ~2 % more.
- The kit's layers on core 1 (branch area4-kit-core1) measured again with the TSC clock: still no gain (S2 +0 %, S2D
  +7 %: noise); not kept.

| Scene | core 0 | core 1 | WALL | WALL at area 4's start |
|---|---|---|---|---|
| S1 | 255 | 227 | 278 | 341 |
| S2 | 481 | 423 | 503 | 613 |
| S2D | 503 | 461 | 544 | 637 |
| S3 | 274 | 229 | 294 | 342 |
| S6 | 79 | 40 | 84 | 106 |

(Against the start, part is the host's day: AUDIO, the work, is ~5-10 % under a4-start's in every scene.) The cores
are now within ~10 % in S2 / S2D; core 0's serial work (the mix ~29, the sequencer ~7-13, the plan ~3) and the
lumps (DRUM ~215 and the plate ~46 pinned here) are what's left: the rest of S2D's way down is compute (area 1 on).
**On the device:** the image +48 B; what it changes there is the plan's prediction only (its clock was fine), so
the GLO readout's CPU on S1 / S2D is the check (the user's photo).

## Where the device's FM6 cycles go (2026-11-26, the user's photo of `tools/bench/devbench.sh --fm6`)

Cycles at 360 MHz (synth/bench_fm6.c; each the least of 8 runs). **The clock is right**: CADD 2.2 for 2 instructions
(360 MHz, one instruction a cycle). **The latencies** (a result's use waits for it; the core is in order):

| Row | Reads | So |
|---|---|---|
| CADD (add + xor) | 2.2 | 1 an ALU instruction |
| CMUL (mul + xor) | 4.2 | a 32-bit multiply 3 |
| CM64 (mul64 + shift + xor) | 6.2 | a 64-bit multiply 4 |
| CLDR / CLDW (16 / 32-bit load, SRAM) | 5.1 / 5.2 | a load from SRAM 5 |
| CLDF (16-bit load, the flash: SINE) | 4.1 | from the flash cache 4 (quicker than SRAM) |

**fm6_op_run, cycles an operator-sample:** RIA (modulated, added) 44.2, RIS 40.2, RA 40.8, RS 35.5, FB 50.0.
RIA with one thing changed: VCPY (the skeleton, 8 instructions) 18.7, VNOS (no sine) 28.0, VNOM (no product) 35.8,
VM32 (the product 32-bit) 42.2, VRAM (the same code from SRAM) 44.6. FM6's chord 20.4 % (20.9 before).

**Why:** each sample is one serial chain (in[i] -> the phase -> SINE's index -> its two points -> the step's
multiply -> the 64-bit product -> out[i]'s read-add-write) and the in-order core waits at each link: ~20
instructions, ~44 cycles. Not the code's fetch (VRAM), not the flash (CLDF quicker than SRAM; the RAM sine of
f9b55ff the same), little the 64-bit product (VM32 -2). The sine costs ~16, the product ~8, the read-add-write of
out ~5 (RS against RA), the loop's taken branch ~6.

**The model** (tools/bench/pimodel.py, those latencies, the branch 6) gives RIA 44, VCPY 17, VNOS 28, VNOM 36, VM32
41, VRAM 44: within ~1.5 of every row. By it, overlapping samples is the lever, and the compiler won't: two or four
samples a loop (VU2 / VU4, the same bits: SAME 5) come out ~36 / ~37 a sample (the compiler regroups them lane by
lane; with memory barriers, VB2 / VB4, ~38 / ~43: it moves the arithmetic up to its loads; VU4 VB2 VB4 left off the
device: their loads sit beside 64-bit multiplies, the CPU erratum's check). Its options, over a
standalone copy: `-pi32v2-sched-type=3` VU2 ~33, `-post-RA-scheduler` ~32.5 (both for the whole unit). A loop
scheduled by hand (an assembly unit: fm1.toml `asm`) is issue-bound: ~(2 x 18 + 6) / 2 = ~21 a sample with two lanes,
under half of today's. Interleaving puts loads beside multiplies, so the product as two 32-bit multiplies, the same
bits: `(s * g) >> 15 == s * (g >> 15) + ((s * (g & 0x7FFF)) >> 15)` (|s| <= 2^15: each fits; no 64-bit multiply
left for the erratum). FM6's chord is ~1,665 cycles a sample (20.4 %); 4 notes of 6 operators at ~44 would be ~1,060 of it at most
(~64 %; its operator runs not counted on the device; S1's 20.5 a sample, host).

## FM6's operator loop by hand (2026-11-27; the user's devbench photo)

app/synth/fm6_op_pi32.S (written by tools/bench/fm6_asm.py), the device's fm6_op_run: fm6_core.c's C loop is
fm6_op_c, kept for the host, the emulator and the devbench's RIC row. Two samples side by side, two pairs a loop;
the product as two 32-bit multiplies (no 64-bit multiply at all); the table's index and fraction by uextra; out[]
loaded early and stored (the read-modify-write store holds the core ~5 cycles); the loop's end on the stack.

**The device (the first numbering, cycles an operator-sample):** RIA 35.1 (RIC, the C, 45.4), RIS 29.6, RA 33.3,
RS 28.5, **SAME 6.0** (the four loops' bits the C's); FM6's chord 20.4 -> **18.3 %**. The model had said ~24.

**Why: the code's fetch.** The model was within ~1.5 of every one-sample-a-loop row, ~5 under VU2 and ~11 under the
hand loops: what only interleaved code meets. A slow multiplier or load unit fits half of it (scratch fit). What fits
all: **the core fetches ~2 bytes of code a cycle** (~2 instructions ahead of issue, refetched after the taken
branch, which is 5). The hand loops are ~1 cycle a 2 bytes of their code (ma 266 B a loop of 4 samples: 33.2 against
35.1). pimodel.py now models it: every row of the photo within ~1.6 (RIA 34.2, RIS 31.2, RA 33.0, RS 30.0, RIC 45,
VU2 40.5, FB 49, VCPY 19, VNOS 28, VNOM 38, VM32 42, VRAM 45). So on this core **a 4-byte instruction costs 2 cycles**
once the waits are gone. The 2-byte forms (tools: assembled one by one): `+=`, `*=`, moves, `rA = rB + imm`, any
registers; loads and stores, `>>>` into another register, `-` only on r0..r7 (and a load's base); always 4 bytes:
`uextra`, the signed 16-bit loads (`h[..] (s)`), a three-register `&`, a branch on two registers (on 0: 2).

**Then, the second photo:** the registers renumbered for the short forms (fm6_asm.py `--search`, model RIA 31.2)
and the same loops from SRAM (MIA ..): **SAME 10.0** (every loop the C's bits, the SRAM copies too), but RIA 35.7,
RIS 30.0, RA 33.2, RS 27.9 (no better: the bytes were not it, or not all of it), **MIA 37.1, MIS 31.2, MA 34.9,
MS 31.8 (SRAM a little slower than the flash cache: not the fetch)**; FM6's chord 18.5. What the rows do say: an
added loop costs ~5 a sample more than a set one (loading out[] and adding: RIA 35.7 / RIS 30.0, RA 33.2 / RS
27.9) where in[]'s load costs ~2: a load soon after a store, or loads' own throughput. Fitted over both photos (15
rows), the fetch model and an "each kind of instruction holds the core N cycles" model (32-bit loads 3, uextra and
multiplies 2) fit about as well (~1.5 a row) and can't be told apart: every row so far is a latency chain, none a
throughput. **The third photo, throughput** (T* rows: 64 independent instructions of one kind, cycles an instruction, ~0.2 of
it the loop's): TADD 1.2, TA4 1.2 (a 4-byte ALU form: as fast: **not the fetch**), TUX 1.2, **TMUL 2.2, TLW 2.2,
TLHR 2.2** (a load from SRAM, word or half), TLHF 1.2 (the flash, one address), TST 1.7, TSL 1.5 and TLA 1.5 (each
pair ~3). So **a multiply and an SRAM access hold the core 2 cycles**; SRAM code is slower as its fetch shares SRAM
with the data (MIS 33.7). Those alone leave the hand loops ~6 a sample under the reading; the fit over all rows says
**a 16-bit load from the flash at scattered addresses (SINE as the loop reads it) holds ~3** (the latency rows never
saw it: CLDF and TLHF read one address), every row then within ~2.5. pimodel.py has these costs now (the fetch term
off). The hand loop a sample: 3 multiplies (6), 2 flash loads (~6), in[] / out[] loads and the store (~6), ~13 more.

**The fourth photo:** SAME 14.0; **TLHX 1.2** (scattered flash loads are not dear: the fit was wrong) and the packed
SRAM table **slower** (PIA 36.6, PIS 33.6, PA 34.1, PS 28.8 against RIA 35.1, RIS 29.9, RA 33.6, RS 27.9): **not
kept** (devbench-only code, left in for reference). Fitting unmeasured latencies over all four photos (19 rows) finds
nothing clean (~2-3 a row): the measured issue costs explain the one-sample loops, and dense interleaved code pays
~2-6 a sample more for a cause not found (candidates: results' write-back clashing, how many loads may be in
flight). **Stopped here (2026-11-27):** each round gained less; what's kept is the flash hand loop (RIA 45 -> ~35,
RS 32 -> 28, FM6's chord 20.4 -> 18.5 %, the same bits), and pimodel.py with the measured costs (an upper bound on
an interleaving gain).

| Loop (cycles an operator-sample) | C (device) | hand, first numbering (device) | renumbered (model / device) | from SRAM (device) |
|---|---|---|---|---|
| modulated, added (RIA, the most common) | 45.4 | 35.1 | 31.2 / 35.7 | 37.1 (packed SRAM table: 36.6) |
| modulated, set (RIS) | 38 (model) | 29.6 | 28.8 / 30.0 | 31.2 |
| added (RA) | 38 (model) | 33.3 | 30.5 / 33.2 | 34.9 |
| set (RS) | 32 (model) | 28.5 | 28.0 / 27.9 | 31.8 |

## Is it every engine? (2026-11-27, the model over the disassembly; nothing flashed)

`tools/bench/pimodel.py --loops app/build/chrysalith.dis FUNC...` lists each innermost loop of a function: its
instructions, forward branches, modelled cycles an iteration, and waits (cycles beyond one an issue slot). The model is
fitted only on FM6's loops: for long bodies with branches it is a triage, not a measure. Waits as a share of each
loop's cycles (forward branches taken as not taken; taking them all adds 5-15 points):
- **Every engine pays it.** The biggest loop of each: FM6 op_run 55 %, op_fb 43; HYBRID 33-45 (its six biggest of 38
  loops); STRINGS 49; JUNO 36; VOICE (formant) 47; DRIFT 32; NOISE 41; WSEQ 38; VECTOR 41; TERRAIN 33; DIGITAL 36;
  OMNI 36-43; ANIMAL 26-43; GUITAR 57; FMINI 34; ACID 36; ANALOG 39; VPS 41; PLAITS 38; PHASE 44; LOFI 37. The
  shared per-voice path pays it too: part_block's voice loop 39, tf_run (the filter) 33, mod_voice 33, the post's
  loop 59. Long bodies (DRIFT, TERRAIN, DIGITAL) wait least: the compiler finds independent work within one sample.
  Tight loops (FM6's operators, GUITAR's string, the kalimba's modes) wait most.
- **The compiler's schedulers for the o2 units (fm1.toml `o2_cflags`, device build):** `-post-RA-scheduler` models
  1-8 % faster loop by loop (FM6 op_run -6, GUITAR -11, PHASER -16, most -2..-6); with `-pi32v2-sched-type=3` too,
  about the same (the loops whose shape changed not comparable). **Both put a 64-bit multiply beside a load** (the
  CPU erratum's check names unison_spread and fm6_render; the normal build has none). Not kept, not flashed: a few
  per cent for a hazard to chase in two functions. o2_cflags reaches the host's o2 units as well (base's build.py
  o2_objects): a device-only key would be needed if it is ever wanted.
- **So:** the lever is overlapping work the compiler won't (two voices or two samples a loop), engine by engine. By
  the model a tight loop gains up to ~2x (FM6's ~44 -> ~21 by hand); a long body ~1.3-1.5x at most.

## Area 2: the effects' fixed charge (2026-11-27; host, TSC ticks a sample, results/a2-head.json)

- **Where it goes (level 2, fx.setup split by hand-placed laps, since taken out):** in S1 (one part shaped, K2..K4
  100) the setup's ~37 was mostly the character values: lay_chs ~17 (every on layer, ~5 a block: 9 values x 3 knobs
  through volatile loads, a division each) and lay_chr ~6.5 (DELAY's, CHORUS's, BITCRUSH's rows again, every block,
  on or off); the coefficients ~4, the rest ~5. S2D's 100: lay_chs ~60, lay_chr 18, coefficients 16. The knobs'
  shaped amounts (sx) change every block (S1: 172 of 56,509 blocks the same; S2D 1): no cache across blocks.
- **Changed (same bits):** lay_chs reads the knobs' character once a block, each value only over the knobs that set it,
  each set of knobs' weight once; DELAY's / CHORUS's / BITCRUSH's rows are lay_chs's when that layer is on (lay_row;
  lay_chr only for a layer off). Host: **S1 part 0's effects 109 -> 101.5, WALL -1 %; S2D's parts' effects -1..-8 %,
  WALL 554 -> 544 (-2 %)**; S3, S6 (not shaped) within noise. The device pays ~2x the host's share here: to read.
- **Asleep on silence works:** an idle part sleeps 3 s (LY_QUIET) after its last sound in, once its out is under
  -56 dB (S1, S6: parts 1-2 asleep after 4,135 blocks, then ~1 tick). Sleeping sooner gains nothing at the bar
  (S2D: every part plays) and only shortens a transition.
- **Found: a muted part still plays and its effects still run** (mute = synth_part_gain 0, app.c:1135; the sequencer
  still sends its notes). S3 (BASS, LEAD muted): their voices 44 + 20 and effects 45 + 44, **~150 of S3's ~510**.
  Skipping them changes the sound on unmute (a held note or an echo tail from the muted time would not come back):
  the user's decision (HANDOFF).
- **Left in the fixed charge (S2D, per sample over the parts):** the head 20, the glide 15, the shape 12, the
  coefficients 16, the stereo end 7; the level match (fx.chain.AGC, 64, FORMANT's loop ~19 of it) is the grit effects' own (area 3; at the block's rate since: ~9).

## The cost tables (2026-11-27, tools/bench/costs.py; the user: what to cull)

Every sound (862 over 25 engines; a chord of four held, its own preset effects on), every effect K2..K4 can hold (at
100 on section A's CHORDS, the knob's added cost) and every K1 pattern: host ticks, scaled to the device by each
engine's devbench ratio (0.03 ACID .. 0.16 ANIMAL device % a host tick; DRUM the median) and the effects' median
(0.074). Least of 3 runs; two runs agree within ~1-2 points. Estimates: a preset unlike its engine's first can scale
wrongly (PLAITS' models). **Dearest sounds:** HYBRID LADDER PAD ~76 %, PLAITS HARM BELL ~64, HYBRID WIDE SAWS 60,
PLAITS ADD PAD 60, STRINGS' ensembles 45-51; 275 sounds >= 25 %, 24 >= 40. **By engine (median):** STRINGS 37, JUNO
31, PLAITS 30, DRIFT 24, HYBRID 23 .. DRUM 5. **Knob effects:** RESONATOR ~13, BITCRUSH 11, PHASER 10.5, OLD PHONE 10,
AM RADIO 10, AMP 10, TAPE SATURATION 9 .. CHORUS 2, DELAY ~0 (TINE EP's own delay already runs); NOTE REPEATS ~6
(its notes). **K1:** 2-8. The page: build/bench/costs.html (published for the user).

## Changes

| Date | Area | Change | Scene | Before → after (host) | Device | Same sound | Verdict |
|---|---|---|---|---|---|---|---|
| 2026-11-26 | 1 | FM6's sine from a RAM table (SINE's point + the step to the next in one word: one 32-bit load from SRAM in place of two 16-bit ones from the flash; 4 KB of SRAM) and the operator with feedback fused with the next (fm6_op_fb2, 32-bit products; S1 runs ~3.9 feedback operators a sample, each a serial chain): **neither kept** (f9b55ff, taken out after the device's reading) | S1 S2D; S1 counted: 4.3 notes, 20.5 operator runs a sample | S1 FM6 ops 149 -> 147 (sine), 133 fused (level 2); WALL within the host's noise (±7 %) | devbench FM6's chord: as before 20.9, RAM sine 20.8, + fused 21.8 (the device's compiler lays the two chains one after the other and spills) | yes: 24 WAVs byte for byte | (no listen: not kept) |
| 2026-11-26 | 4 | The kit's layers on core 1 (drum_fx, a chunk late, as split_fx the other way round) and syn_plan trying every way: **not kept** (branch area4-kit-core1) | S1 S2 S2D S3 (`--cfg 'SYN_KIT2 0'` A/B) | WALL S2D 622 -> 651, S2 608 -> 617, S1 / S3 +4..10 % with no kit effects: noise; the plan's search +4 | - | yes: 24 WAVs byte for byte | (no listen: not kept) |
| 2026-11-26 | 2 | The ALL regression: the character a table a block (layers.c lay_chs; LCH / LWV / LPU loads, not ~130 lay_c1 calls), lay_block's code 26.2 -> 19.8 KB, to fit the device's 32 KB flash cache with many effects on; the devbench's COLD row back | S1, S2; devbench ALL | S2 957 -> 970 (+1 %, fx.setup 86 -> 99), S1 within noise: the host has no cache | ALL 64.8 -> 37.7, COLD 40.7 (2026-11-24: 33.5 / 35.9) | yes: 364 WAVs byte for byte | (no listen needed) |
| 2026-11-27 | 4 | The plan: the weights the mean of the last two chunks (was up at once, down 1/16), each core's own time (sums, kit clock, split's mix) in its sums; the bench times the plan by the TSC (the host's plat_ticks24 too coarse: S1's wait was the host's) | S1 S2 S2D S3, interleaved A/B | WALL S1 288 -> 277 (341 at the start, with the coarse clock), S2 547 -> 506, S2D 585 -> 550, S3 313 -> 281 | GLO's CPU on S1 / S2D: to read | yes: 24 WAVs byte for byte | - |
| 2026-11-27 | 1 | FM6's operator loop by hand (app/synth/fm6_op_pi32.S: two samples side by side, the product as two 32-bit multiplies, uextra, out loaded and stored; fm6_asm.py writes it, fm6_asm_check.py checks its bits); then its registers renumbered for the 2-byte encodings | the devbench | RIA 45.4 -> 35.1 cycles an operator-sample on the device (RIS 29.6, RA 33.3, RS 28.5); renumbered: model 31.2 | FM6's chord 20.4 -> 18.3 %; SAME 6.0; the code's fetch (~2 bytes a cycle) the limit | yes: SAME 6.0 on the device; host 24 WAVs (the C) | (no listen yet) |
| 2026-11-27 | 1 | FM6's hand loop: what limits it, four devbenches: a multiply and an SRAM access hold the core 2 cycles (throughput rows); not the fetch, not SRAM code (slower), not the flash loads; a packed SINE table in SRAM slower (PIA 36.6): not kept | the devbench | - | RIA ~35 kept (FM6 18.5 %) | SAME 14.0 | - |
| 2026-11-27 | 2 | The character values: lay_chs reads the knobs' character once a block, each value over only the knobs that set it, each set's weight once; DELAY's / CHORUS's / BITCRUSH's rows taken from lay_chs when on (lay_row), not recomputed | S1 S2D S3 S6 | S1 part 0 effects 109 -> 101.5 (WALL 281 -> 277); S2D WALL 554 -> 544; S3 S6 noise | GLO: to read | yes: 364 WAVs byte for byte | (no listen needed) |
| 2026-11-27 | - | The test project: a backup holds the projects too (app.h APP_BACKUP_OBJS, version 2; a restore reloads them), tools/bench/testsong.py records the scenes as PROJECT 4's sections A..D into tools/bench/chrysalith-cpu-tests.bak; bench.py TA..TD | TA..TD | each its scene's load (above) | to read with it | yes: 24 WAVs byte for byte | - |
| 2026-11-27 | 3 | The level match (ly_c_agc) at the block's rate: the powers in and out one-poled once a block from the block's sum of squares (0.002 a sample -> 0.0621 a block), the gain one Newton step from the last and smoothed once a block (0.0005 -> 0.01588), ramped across the block; was a divide and a Newton step a sample (ly_ps' ai buffer gone). FORMANT's loop given its own lap (it was billed to fx.chain.AGC) | S2D TB; costs.py | AGC + level_in 69 -> 9 (FORMANT ~19 of the old 64; ~40 alone); WALL S2D 544 -> ~500, TB 549 -> 501; knob table (device %): BITCRUSH 11.3 -> 7.3, AMP 9.6 -> 5.9, TAPE SAT 9.3 -> 6.1, OLD PHONE 10.4 -> 8.4, AM RADIO 9.9 -> 7.7, FORMANT 8.1 -> 5.9, RING MOD 7.3 -> 2.7, DOWNSAMPLE 7.1 -> 4.1, WAVEFOLDER 5.3 -> 2.9, SPUTTER 8.0 -> 7.6 | GLO: to read (B) | no: loud 100 ms windows within ~1.2 dB (gem_fx.py, the ten effects x 8 gems); the gain within ~0.7 dB of the old on the same input | the user: sounds fine (build/renders/agc) |
| 2026-11-27 | 3 | The dearest knob effects' own work (layers.c): RESONATOR's four combs at half the rate (pairs in averaged, out linear between, the damping re-matched: rda' = 1 - (1 - rda)^2); AM RADIO / OLD PHONE's band and clip at half the rate, the hum a pair at a time; PHASER's coefficient every 8 samples, ramped (not a divide a sample), the all-pass one multiply, **4 stages, was 6** (the user's pick); SPUTTER's tanh a cubic clip (no divide), its dropout threshold drawn every 4 samples; BITCRUSH a multiply for its divide | S5 (each alone, level 2, own); S2D TB; costs.py | own: RESONATOR 91 -> 50, PHASER 58 -> 34, RADIO 37 -> 27, PHONE 36 -> 26, SPUTTER 16.6 -> 15, BITCRUSH 5.2 -> 5.5 (the host's divide is cheap); WALL S2D ~499, TB ~500 (noise); knob table (device %, noisy): RESONATOR 13.4 -> 11.1, PHASER 8.8 -> 5.9, OLD PHONE 8.4 -> 6.7, AM RADIO 7.7 -> 6.5, SPUTTER 7.6 -> 3.9, BITCRUSH 7.3 -> 8.5 (untouched rows moved ±2.5 this run) | GLO B before this change (the user, after the level match): CPU 159 -> 153 %, PEAK 180 -> 174, DROPOUTS 3892, VOICES CUT 301; this change: to read | no: loud 100 ms windows (gem_fx.py, 6 effects x 8 gems) RESONATOR within ±0.3 dB, the bands ~0.5, PHASER 6-stage 0.02, SPUTTER ±1.7 (its dropouts), BITCRUSH 0.03; 4-stage PHASER other notches | the user: keep all, PHASER 4 (renders: before / after / 4 stages) |
| 2026-11-27 | 3 | Every effect's own work deeper (layers.c): RESONATOR a comb the chord has no note for (faded out) not run, its line cleared once (LY_RQ 2: a quarter of the rate tried, the user heard it duller and picked half); PHASER's all-passes at half the rate (pairs in, out linear between); SHIMMER / PLAY OF COLOUR's heads read at half the rate; GRANULAR's cloud at half the rate, its window from the length's inverse (no divide a grain a sample); FORMANT at half the rate, its state in registers (a function of its own); CHORUS's copies read at half the rate; FREEZE held read at half the rate; the octave down at half the rate; CRACKLE one draw a sample (an integer test), its level a block's peak; AM RADIO / OLD PHONE's band at a quarter of the rate when its low-pass is under ~4 kHz (hysteresis 3.6 / 4.4 kHz), else half; DELAY's mix loop a store at a time (no test a sample) | S5 (own, level 2); S2D TB | own: RESONATOR 51 -> 34, PHASER 35 -> 18, SHIMMER 36.5 -> 22, COLOUR 37 -> 23, GRANULAR 25 -> 17, FORMANT 26 -> 15, CHORUS 19 -> 14, CRACKLE 31 -> 9, FREEZE 18 -> 8, SUBOCT 17 -> 9, OCTUP 12 -> 8, RADIO / PHONE 26 -> 22, DELAY / WARP 24 -> 21; WALL S2D ~499 -> 469, TB ~500 -> 455 | **GLO B (the user, 5c553ea): CPU 162 % / PEAK 183 / DROPOUTS 4195 / VOICES CUT 325: worse** than 153 / 174 / 3892 / 301 (read after the level match, before d93e25b), while the host's WALL fell 9 %: the device pays for something the host does not (to find: devbench) | no: loud 100 ms windows (gem_fx.py, BLACK OPAL's bar at 127) within ~1 dB; FREEZE / GRANULAR one window -3.5 (their random heads); GRANULAR's cloud -0.24 dB in energy, duller; PLAY OF COLOUR's x 3 / x 4 fold back (the same intervals picked, other pitches heard) | the user: keep all (PLAY OF COLOUR and GRANULAR for the saving), RESONATOR at half (renders build/renders/cuts2) |
| 2026-11-28 | 3 | B's engines run from RAM, by hand (yh_compat.h YH_RAM / YH_FAR): FM6's render, the kit, the LCD-4 voice, the plate and FM6's .S loops in .app_ram (23,972 B), flatten in place of the test's RAM copies | the device build; host renders | none on the host (where code runs only) | GLO B (the user): 161 -> 96 / 97 %, PEAK 183 -> 113 / 114, DROPOUTS 4195 -> 475 / 447, VOICES CUT 325 -> 368 (the generated test: 93 / 110 / 227 / 423) | yes: 364 WAVs the same bits (before and after, this tree) | kept (read) |
| 2026-11-28 | - | SRAM for RAM code: the lattice view's cache packed (ui/view.c vw_pk 24,000 B: runs of ink 0 and literal inks a row; was 57.6 KB raw in the canvas), the canvas a run's 24 rows (APP_CANVAS_PX 240 x 24 + 2) | view basic screens demo, the splash | - | SRAM free 21,688 -> 50,948 B; the view's smoothness to look at | UI only: 70 shots and 589 cache pictures byte for byte | - |
| 2026-11-28 | - | SRAM for RAM code: the pattern buffer a pool of 2 for the four parts (layers.c LY_NPAT, ly_pat_plan at the chunk's start; a third part waits with PATTERN's buffer modes, GLITCH and TAPE STOP off) | the render set; 4 parts on the host | - | SRAM free 50,948 -> 83,716 B | yes: 364 WAVs byte for byte | the user's pick |
| 2026-11-28 | 3 | B's whole hot graph in RAM (yh_compat.h YH_RAM / YH_FAR, by hand): synth_render, part_block, parts_into, lay_block and the layers' helpers (but ly_patp), the part's filter / post / phaser, mod_begin / end / voice, drum_side_begin, fm6_done; RAM code 84,016 B, SRAM free 29,476 B | B | the same code, placed | GLO B (the user): 96 / 97 -> 44 / 45 %, PEAK 113 / 114 -> 54 / 56, DROPOUTS 475 / 447 -> 0 / 0, VOICES CUT 368 -> 0 / 0 | 364 WAVs, 54 shots, same bits | kept (read) |
| 2026-11-29 | 3 | The effect cuts weighed again (the user's A/Bs, build/renders/cuts3: each effect at 127 at 638b359, before the cuts, then at HEAD; BLACK OPAL's K2 bar): **three taken back**: PHASER six all-passes at the full rate again (LY_PHN 6; the coefficient every 8 samples, ramped, kept: 0.02 dB from the old); AM RADIO / OLD PHONE's band, clip and hum every sample again (ly_c_band / ly_c_hum the 638b359 sums, the low-pass's cap 15 kHz; bd_q, bd_u1, ap_u1 gone). Kept as cut: RESONATOR, SHIMMER, PLAY OF COLOUR, GRANULAR, FORMANT, CHORUS, FREEZE (the octaves' half rate: not on a knob, not heard) | - | own (from the rows above): PHASER ~18 -> ~58, RADIO / PHONE ~22 -> ~37 (to measure) | GLO B (the user, 1de07e0): CPU ~45 %, PEAK 59, DROPOUTS 0, VOICES CUT 0 (was 44-45 / 54-56 / 0 / 0) | no: third-octave bands of K2's bar at 127 within 0.07..0.33 dB mean (max 1.5) of 638b359, the cut ones 1.6..4.6 (max 14); the dry the same (ref.wav 0.01) | the user: PHASER, AM RADIO, OLD PHONE back |
| 2026-11-29 | - | The other scenes on the device (the user, 1de07e0; nothing changed) | TD; TB + K1's pattern on every track | host WALL: TB 456, TD 416, S2 433, S7 280, TC 271, TA 256 | GLO: D ~45 %; B + patterns CPU ~52 %, PEAK 64, DROPOUTS 0, VOICES CUT 0 | - | the user: fine |
