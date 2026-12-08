# Modulation depth: plan (2026-12-04; the user's decisions marked)

Why: the sound editing is thin next to other firmware (4 LFOs, 3 envelopes, ~20 settings an LFO). Today a track has ONE LFO
(RATE WAVE PHASE FADE; fixed depths AMP PITCH FILTER SHAPE), ONE per-voice ADSR (ATK DEC SUS REL LOOP; fixed depths FILTER
PITCH SHAPE, and the same ADSR is the amplitude), a 4-slot matrix (SRC DEST AMT), a 16-step mod sequence (app/yh/mod.c,
voice.c, params.c). The filter envelope cannot differ from the amp envelope; two LFO rates cannot run at once.

## Decisions (the user, 2026-12-04)
- Build toward **4 LFOs and 3 envelopes** a track. **LFOs per track** (one phase a track, all voices share it) **with a
  restart mode** (RETRIG: FREE, NOTE, BAR/tempo); a per-voice LFO is NOT built (it costs voices x LFOs a block and RAM a voice).
- **Everything in the gap list**: shaping what exists, more sources, drawable curves; **first: plumbing, then LFO / ENV shaping.**
- The settings pages (page a setting, graph above, K1..K4 under; HOME-style SELECT scroll) follow once the settings list is
  fixed: the layout topic (HANDOFF) is paused for this.

## The settings (proposal; counts are new parameters a track)
| part | settings | new |
| --- | --- | --- |
| ENV 1 (amp, exists) | + DELAY, HOLD, A-CURVE, D/R-CURVE, VEL (velocity to depth) | 5 |
| ENV 2, ENV 3 | DELAY ATK HOLD DEC SUS REL, A-CURVE, D/R-CURVE, VEL, LOOP | 20 |
| LFO 1 (exists) | + SKEW, POLARITY (BI, UNI+, UNI-), SMOOTH (S&H), RETRIG, RANDOM, DEPTH, MODE, START, END | 9 |
| LFO 2..4 | RATE WAVE SKEW PHASE FADE POLARITY SMOOTH RETRIG, + RANDOM (S&H amount) DEPTH MODE (LOOP, ONE-SHOT) START, END (levels, for one-shot / ramp shapes) | 36 |
| Matrix | 4 slots -> 8; sources add LFO 2..4, ENV 2, ENV 3 | 12 + sources |
| Phase 3: curves | per LFO / ENV a shape of up to 8 points (x, y, curve), a blob, not parameters | ~170 B a track |
About 82 new parameter ids; P_COUNT 146 -> ~228 (added 2026-12-04, the user: RANDOM, DEPTH, MODE, START, END on every LFO; the wider survey of what a pro synth has is docs/SOUND-INVENTORY.md).

## The obstacle (Phase 0): ids (DONE 2026-12-04, as built)
Not as first proposed (new ids before P_E0). Built: the 85 new ids go AFTER P_E7 (core.h, `P_NEW0 = P_EN1_DLY` .. `P_COUNT`;
P_COUNT 146 -> 231): P_E0..P_E7 and every page / engine row keep their ids (uint8 rows, all < 0xA0, below VF 0xA0..0xCE and the
menu rows 0xD0..). The new ids are only ever the editor's 16-bit index `ix` (synth/edit.c: `ed_id` is the identity; a patch
setting is `P_COUNT + k`), never in a uint8 row. params.c: `track_desc` (a row's id: VF(k) = 0xA0 + k) and `track_desc_ix` (an
index). Persistence is the edit list (an edit is a bit a parameter, the value in p[]; `synth_edit_pack`, 16-bit index), so no
count mapping is needed; `params_by_count` (unused) knows the new layout. Defaults: synth_init and synth_sound set them from TP.
Host test: tests/modparams.txt (`expect modparams 0`: descriptor, default, edit kind, pack / unpack of every new id). The host
script's `par T ID V` takes 0x1000 + id for the new ones (0xA0 + k stays a patch setting). Motion is only a type in core.h (no
motion.c in this fork). LFO 2..4 have 13 settings each (the table's 36 was 3 short): 85 new ids, not 82.
**SYN_EDIT_MAX raised 21 -> 36 (2026-12-04, the user)**: the settings are saved only as edits over the preset; 36 is the most song.c's asserts allow (a section's head + edits + 128 events a track in one 3840 B store object; 40 fails). Past it: a smaller event record or a separate edits object. RAM cost of Phase 0: 4 x 85 x 2 = 680 B; SRAM free 12148 B (8192 spare).

## Phases (each: host CPU bench S1 before / after, device GLO CPU / PEAK, tests/basic.txt 6 baseline failures, a render to listen)
0. **Plumbing (DONE 2026-12-04)**: the id space, descriptors, defaults, get/set, save / load, motion, a host test. No sound change (bit for bit).
   The bench scenes are fixed (S2D S3 S7 run; baseline tools/bench/results/phase0-base.json).
1. **Shaping (DONE 2026-12-04; engine only, pages in Phase 4)**: LFO 1 SKEW POLARITY SMOOTH RETRIG; ENV 1 DELAY HOLD CURVES VEL; every one inert at its default (the old
   sound bit for bit: tools/bench/renders.py check).
2. **More sources (DONE 2026-12-04)**: ENV 2, 3 (per voice, voice.c env_x: ENV 1's shape on its own state, ex[2] a voice), LFO 2..4
   (per track, lfo_x_tick, state lx[3]), the matrix to 8 slots (mod.c msl(k): slots 1..4 where they were, 5..8 past P_E7), sources
   LFO2 LFO3 LFO4 ENV2 ENV3 appended to the source list (saved values keep their meaning). **Only what a slot reads runs**
   (mod_begin's lmask / emask): idle cost nil. RETRIG NOTE / BAR on every LFO (BAR: each bar of a playing transport, 4/4);
   RANDOM (this cycle's S&H value mixed in), DEPTH, MODE 1SHOT (one cycle, then held at its end; a note restarts it),
   START / END (the wave's low / high point at those % of the span: 0 / 127 is the plain wave) now read by LFO 1 too.
   Measured (host, S1, all 8 slots on the new sources vs none): -1 % (noise); S1 / S2D idle: within noise of the Phase 1 numbers.
   Device CPU not yet measured. Not built: ENV / LFO as matrix destinations (their rates); ENV 2 / 3 started while a note
   already sounds begin their attack when first read.
3. **Curves (DONE 2026-12-04, as built; simpler than the first plan)**: 7 drawn curves a track (LFO 1..4, ENV 1..3), each **8 nodes at even
   spacing (0..127) + LIN / SMOOTH**: 63 parameters (P_CV(s, j), core.h, past P_M8AMT) so the edit list persists them with no new
   blob format (an 8-node edit set eats edits from SYN_EDIT_MAX 36: a section holds ~4 curves' worth of edits with nothing else).
   Free x per point (the first plan's x, y, curve) is not built. An LFO's WAVE = CURVE (N_LWAVEC; AUTO PAN keeps its own list)
   plays the curve over a cycle; ENV n's CURVE ON (P_EN1..3_CRV) maps the envelope's level through it (a response curve, after
   the A / D curves, before VEL). The audio side reads the 9 parameters directly (voice.c cv_at: the node below and above x, LIN or smoothstep; no table: the
   first build's ctab[7][64] and cv_sync were dropped in the RAM-reclaim pass, -2 KB). Defaults: a rising line; everything OFF: sound bit for bit. RAM: made room first by
   VW_PK_N 24000 -> 19200 (ui/view.c; the splash draws 72 rows at a time, 3 runs); curves cost ~3.7 KB; SRAM free 9892 B.
4. **Pages**: the settings UI (pages, graphs).

## CPU (host measurements 2026-12-04, S1: 458 ticks a sample; tools/bench)
Existing control work: track_pre 14 (3 %, LFO tick and the engine block's setup), voice_mod 3 (<1 %). A prototype of LFO 2 and
ENV 2 (always on): the whole bench could not see it (inside the +-5..10 % noise); isolated: ~6 cycles an LFO tick, ~8 an ENV tick
(host), control block = 32 samples, so LFO ~0.2 ticks / sample a track, ENV ~0.25 a voice: ~0.2 % for 4 LFOs, ~1.7 % for 32
voices of one more ENV. The device is simpler and slower: allow 3..5x (to be measured: devbench / GLO CPU). Budget to set with
the user before Phase 2: the whole of Phases 1..3 should add no more than ~X % to S2D (open).
