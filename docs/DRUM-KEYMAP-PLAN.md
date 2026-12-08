# DRUM key-mapped kit: plan (2026-12-02, no code yet)

Goal (the user): the keyboard plays many different drum sounds, like piano keys: several toms, several cymbals, a second kick,
and so on, not 8 fixed lanes. This is the only route to a free choice of toms and cymbals (10 lanes would add two sounds, still
one tom).

## What the code does today (read, not measured)

- A DRUM hit is already a MIDI note. `DRUM_GM[47][2]` (eng_drum.c) maps notes 35..81 to a lane (0..7) and a semitone offset;
  the octave bands outside 35..81 are the TOUCH / ratchet modifiers (`drum_oct_of`). So today's "toms" are one TOM lane pitched
  over -7..+12 semitones; the cymbals 49/51/55/57/59 all land on the BELL lane.
- The lane is also the voice identity: `drum_reuse` re-strikes the lane's one voice, so two toms (or crash and ride) cannot
  ring together, and they share one sample, one decay, one level, one pan, one send. This, not the key count, is the limit.
- `drum_lane_t drum_kit[NPART=6][8]` holds each lane's hit state (~99 B each, the DRUM-X or LCD-4 voice in a union). It is
  indexed by lane everywhere (`& (DV_NLANE-1)` masks, level params P_LN0..7, dx_kit[8], dx_lay[8], dx_snd[8], pans, mutes,
  groups, `DXG_LANE`, edit ids ED_KIT0 + lane*11 + field).
- LCD-4 and SMPL already pick a part/variant by note inside a lane (`ld_part_of`: three toms, crash part 9), but SMPL's
  `ht_pick` returns 0 and each SMPL lane is one `sm_lane_t` {sample, st, pitch env, drive, lp, gain, dec}.
- SMPL already has a pool: `sm_inst[8]`, shared by all parts, with oldest-stolen. The lane voice is only a handle into it.
- NVOICE = 8 voices per part (core.h), poly = DV_NLANE. The DRUM voice count is therefore already capped at 8 per part.
- Hit entry on the grid: `SYN_HIT(lane, B, touch)` = 3 lane bits (synth.h), `step_t.hit/acc` one byte each, play.c:324
  `(d-1)&7`, seqpg.c `DL_N` 16 entries (8 sounds x 2 sides), idea.c generators. These are the 8-lane parts. Notes on a step
  (`s->note[]`, up to 4) are not limited to 8 lanes.

## Design

1. **Slot** = one drum sound: sound source (SMPL sample ref, or DRUM-X lane params, or LCD-4 part) + pitch + decay + level +
   pan + send + choke group + mute group. A kit = a table of slots.
2. **Key map**: a per-kit `note -> (slot, semitone offset)` table replaces the global `DRUM_GM`. Default map = today's
   GM map with the former TOM lane split into slots for each GM tom, the former BELL lane split into cowbell / crash / ride /
   splashes. Slots 0..7 keep their current meaning (patterns, genre tables and 48 kits keep working unchanged).
3. **Voice pool, no memory growth**: hit state moves from `drum_kit[part][lane]` to the part's 8 voices (`t->v[i]`, there are
   already 8): 6 parts x 8 x ~99 B, the same as today. A voice remembers its slot; a re-strike of the same slot reuses its voice
   (as `drum_reuse` does today); the oldest voice is stolen when all 8 sound. Per-slot state that is not a hit (st, lp,
   pan, send, mute, level) lives in small slot arrays, not in the hit.
4. **Choke groups** replace the hard-coded closed-hat-chokes-open-hat (`drum_hit_choke(...DV_HATO)`): a group id per slot.
5. **Mixer/UI**: P_LN0..7 levels and 8 mute keys are lane-shaped. With 24..32 slots, LEVELS and mutes become "the selected slot"
   (EDIT page picks a slot by key; the kit page already has an `ed_lane`) rather than 32 level params. Open decision.
6. **Event / pattern format**: a hit = a note already; the 3 lane bits of `SYN_HIT` and the 1-byte `hit/acc` masks only matter
   for the grid. Options: (a) grid keeps 8 + 8 sides for slots 0..7 and slots 8+ are entered as notes (piano-roll style, the
   step's 4-note list), (b) widen. (a) first: no format break, lets the plan ship in phases.
7. **Piano roll for drums**: `vw_pg_roll` (view.c) is melodic-only; for a DRUM track it shows rows by key-map slot with the
   slot names (the user's "piano roll style" editing), reusing the step note list.
8. **Synth kits (DRUM-X, LCD-4)** get new slots too. LCD-4 already has a crash part and three toms; DRUM-X needs per-slot params
   (11 bytes each) and a cymbal sound the user will accept (the first synth cymbals were rejected; the SoS FM recipe is a
   candidate, offline prototypes in app/build/cymbals-proto/, not judged).
9. **SMPL kits**: slot table per kit (`sm_lane_t` 8 B x slots x 23 kits; 32 slots = ~6 KB, many slots share defaults) plus the new
   samples: crash 24,004 B and ride 16,541 B (resource region: ~51 KB free, ~11 KB after both; each extra sample, e.g.
   more toms, eats that, so toms come from pitching the existing tom sample unless a second tom sample fits).

## Costs and risks

- CPU: measured only on the host so far: a whole DRUM sample kit plays at ~3-4 % of one core on the device estimate (tools/bench
  costs.json, 4-note figure); cost scales with sounding voices, which stay capped at 8 per part, so more slots do not add
  load by themselves. Not measured on the device for the new shape.
- RAM: no growth if the hit state moves into the 8 voices; the slot arrays are small. To check at build time.
- Project / section format: the DRUM-X kit is saved per section (8 lanes x 11 B + lay + snd). 24 slots triples that; the
  section size and its save/load (project.c) must be read first. No saved-data compatibility is needed (rule 7).
- Edit ids: ED_KIT0 + lane*11 + field (141..228) and host `kit` command become slot-based; `ed_kf_*` and the kit page change.
- Mutes/groups: `DXG_LANE`, `dx_lane_muted`, the EDIT-held black-key mutes are 8-lane.
- Wide surface: eng_drum.c, drumx_voice.c, drum_smpl.c, drum_lcd4.c, drum_hort.c, edit.c, synth.c, voice.c (drum_reuse), seqpg.c,
  view.c, play.c, idea.c, project.c, params.c, ui_layer.c (mutes).

## Phases (each its own session, each leaves the build and the 48 kits unchanged in sound)

1. Engine only: slot table + key map + voice-pool hit state, slots 0..7 = today's lanes (golden-render check: every kit renders
   identically before and after; a host script compares the WAVs). Choke groups.
2. New SMPL sounds: crash, ride, tom set, cymbal pitches (the user's picks) as slots 8+; default key map to them.
3. Slot UI: levels, mutes, pan, send per selected slot; key names on the play keys; hit entry for slots 8+.
4. Drum piano roll in view.c.
5. DRUM-X / LCD-4 extra slots and a cymbal voice.

## Decisions for the user

- DECIDED (2026-12-02): 27 slots, one per play key (F3..G5, white and black); slot 0..7 stay today's lanes. OPEN: the default layout (how many toms, cymbals, kicks, snares, hats, percussion), which the user will give.
- Slots 8+ entered as notes on the grid (a) or a wider grid (b).
- Level/mute per selected slot (5) instead of one control per sound.

## The user's layout (2026-12-02): 27 sounds, one per play key, exactly full

2 kicks, 2 snares, 2 claps, 2 closed hats, 2 open hats, 4 toms with two keys each (8 keys), 3 crashes, 2 rides, 2 splashes, 1 rim,
1 cowbell. Proposed key order, low to high (a first draft, to be listened to and moved):

| keys | sounds |
|---|---|
| 1-2 | kick 1, kick 2 |
| 3 | rim |
| 4-5 | snare 1, snare 2 |
| 6-7 | clap 1, clap 2 |
| 8-9 | closed hat 1, 2 |
| 10-11 | open hat 1, 2 (each chokes with its closed hat) |
| 12-19 | toms: floor, low, mid, high, two keys each (reading: two pitches or two articulations per tom, to settle) |
| 20 | cowbell |
| 21-23 | crash (as recorded, +3, +6 st) |
| 24-25 | ride (as recorded, one pitch step) |
| 26-27 | splash (crash +9, +12 st) |

Notes: the old 8 lanes map to keys 1, 4, 6, 8, 10, a tom key, 3, 20 so slots 0..7 keep their patterns. Samples needed: the two
cymbals (40.5 KB); 2 kicks / 2 snares / 2 hats are the kit's existing samples; toms from the one tom sample, pitched.

### Correction (the user, same day): two adjacent keys per sound for rolls

Kicks, snares, closed hats and toms: each SOUND on two adjacent keys (a key map can point two keys at one slot, so the design is
unchanged; slots = sounds, keys = what is played). Count: kicks 2 sounds x 2 = 4 keys, snares 4, closed hats 4, toms 4 x 2 = 8
(20 keys), plus claps 2, open hats 2, crashes 3, rides 2, splashes 2, rim 1, cowbell 1 (13) = **33 keys for 22 sounds; the
keyboard has 27**. 6 keys too many: to decide (drop sounds, a second bank, or fewer paired sounds). The table above is
superseded.

### FINAL layout (the user, same day): 27 keys, 19 sounds

Dropped: both splashes, one clap, one open hat, one tom. Keys: kick 1 x2, kick 2 x2, snare 1 x2, snare 2 x2, closed hat 1 x2,
closed hat 2 x2 (adjacent pairs for rolls), toms low / mid / high x2 each (6), clap 1, open hat 1, rim 1, cowbell 1, crash x3,
ride x2 = 4+4+4+6+1+1+1+1+3+2 = 27. First key order (to listen to and move):

| keys | sounds |
|---|---|
| 1-2, 3-4 | kick 1, kick 2 (a pair each) |
| 5-6, 7-8 | snare 1, snare 2 |
| 9 | rim |
| 10 | clap |
| 11-12, 13-14 | closed hat 1, closed hat 2 |
| 15 | open hat (chokes with both closed hats) |
| 16-17, 18-19, 20-21 | toms low, mid, high |
| 22 | cowbell |
| 23-25 | crash (as recorded, +3, +6 st) |
| 26-27 | ride (as recorded, +3 st or a second sample, to settle) |

19 slots. Samples: only the two cymbals are new.

### Key order, revised (the user: rides and crashes after the hats)

1-4 kicks (2 pairs), 5-8 snares (2 pairs), 9 rim, 10 clap, 11-14 closed hats (2 pairs), 15 open hat, 16-17 rides, 18-20 crashes,
21-26 toms (low, mid, high, a pair each), 27 cowbell. Supersedes the order above; the key order is only the key map's table.

## Progress (2026-12-02)

- Phase 1 step 1 DONE (commit 5fc9eab): a hit's state is its voice's (`drum_kit[part][voice]`), lanes found through their voice
  (`drum_voice_of_lane`), closed-hat choke and B-side retune by lane; each lane keeps its noise sequence and output-filter tail
  (`drum_rng`, `drum_tail`) so kits sound as before. Check: `tools/renders/drum_golden.py render DIR` / `compare A B` (48 kits, a
  figure of every GM note, touch bands, retriggers, choke, chords): 0 of 48 differ by more than 16 LSB (worst 6). The compare is
  not bit-exact: one SMPL kit differs by a click-avoidance crossfade (a retrigger no longer joins the old sample's last value).
  Needed `always_inline` on the new helpers (the RAM-resident render cannot jump to flash helpers: R_PI32V2_LONG_JUMP_23M2).
- FOUND, not in the plan before: the DRUMS play-key layout (play.c `DRUM_KEY[NKEYS]`, NKEYS 27, F3..G5) already uses 8 of the 27
  keys as HELD MODIFIERS: F3 GHOST, G3 SHORT, A3 FLAM, B3 ACCENT, D5 X2, E5 X4, F5 X8, G5 FILL; F#3 G#3 A#3 are unused; the sounds
  take 16 keys (white = lanes, black = their B sides). Using all 27 keys as drums removes the modifier keys. GHOST / SHORT / FLAM and
  the ratchets x2 x4 x8 already exist on OCT (-3..+3, eng_drum.c `drum_oct_name`); ACCENT (velocity 127) and FILL (a roll over two
  steps) have no other home yet: to decide (e.g. a button, a held OCT-style key, or drop them).
- Remaining for phase 1: the per-kit key map replacing DRUM_GM (note -> slot, semitones) and the slot count 8 -> 27 through the
  8-wide tables (dx_kit / dx_lay / dx_snd, SM_KITS, LCD-4 part table, P_LN0..7, pans, mutes `dx_mute` bits, `DXG_LANE`, edit ids
  ED_KIT0 + lane*11, the host `kit` command, project save of the kit). Each step checked with the golden renders.
- DECIDED (the user, 2026-12-02): ACCENT and FILL are dropped with the modifier keys; touches and ratchets stay on OCT. All 27 keys
  are drums.
- Phase 1 pieces done (each built firmware + host, golden compare 0 of 48 differ, worst 0): `drum_km` key map per machine (all GM for now,
  eng_drum.c); `DV_NSLOT` 27 (drumx_voice.c) for the engine's per-slot noise / tail / pan state, `dx_kit` / `dx_lay` / `dx_snd` (slots 8.. copy
  their lane: `dx_slots_fill`, run on kit load and after an edit) and the mutes (`dx_mute` 32 bits, bit 4 + slot).
- FOUND: the kit's edit ids cannot grow with the slots (a page id is 8 bits: VF(k) = 0xA0 + k, 88 of ~95 used by 8 lanes x 11 fields; 10 lanes
  would not fit either). Making the ids address the SELECTED slot (ed_lane 0..26) would also merge the saved edits (a section's touched
  list is per id: synth_edit_pack reapplies them after the kit loads), so lane edits would stop being per lane. Left for the slot UI (phase 3):
  ids and levels stay 8 lanes until slots 8+ have keys and need editing; the engine's slots 8+ are inert until then.
- 27-key layout DONE in code, NOT heard or exercised in the host (2026-12-02): `DRUM_KEY` and the held modifiers (GHOST SHORT FLAM ACCENT X2 X4 X8 FILL) are gone
  from play.c; all 27 keys are drums in the revised order (synth.c `DRUM_KEYNOTE`: kicks x2 pairs, snares x2 pairs, rim, clap, closed hats x2
  pairs, open hat, 2 rides, 3 crashes, 6 toms, cowbell). A key plays a hit value from `synth_drum_key_val`: the key's GM note when it is a lane's
  note (the lane's hit, as before, the grid shows it), else a KEY hit (`SYN_KEY_FLAG` 512 | key | touch << 10 as a value, `SYN_KEYHIT` 128 + key + 32 touch
  as the 8-bit event, `ev_put` now keeps 8 bits). OCT keeps the touches / ratchets. Placeholders: the second kick / snare / closed-hat pairs repeat the
  first until phase 2 gives them slots. Known gaps: a key hit shows on the grid / lane filters by its low bits (val & 7), the gem's lane aids skip it
  (`drum_playback`), the grid has no row for it (the drum piano roll, phase 4).
- 27 keys TESTED in the host (script `key K down 100`, DRUMS on track 4 as `tools/renders/drums.py` does, STUDIO KIT): all 27 keys sound; the lane-note keys
  (0 kick, 4 snare, 8 rim, 9 clap, 10 closed hat, 14 open hat, 22 mid tom) match the same sounds struck by MIDI to within 5 LSB once aligned (the key path starts ~500
  samples later: it goes through the pending notes); key 26 (cowbell, note 56) is the lane's CB, which MIDI's gm_hit maps elsewhere; a key hit is the lane's sound
  pitched by the key map (key 1 = key 0 resampled -2 st: correlation 0.997); the six toms rise in pitch; OCT -1 SHORT, -2 GHOST (peak ~45 %), -3 FLAM (a grace hit),
  +1 / +2 ratchets x2 / x4 (extra onsets) work for a lane key and a key hit alike (x8 not counted by the crude onset detector). NOT done: an OCT test while recording,
  (`tools/renders/drums.py` now presses the new keys and sets the styles with OCT: it renders, the 14 WAVs are non-silent; not listened to).
- Choke groups DONE (engine): `DRUM_CHOKE[lane]` = the lanes a hit ends (closed hat -> open hat), applied by slot (`drum_choke_slot`: a slot past the 8 follows its
  lane's row, never ends its own slot's voice). Golden (it includes closed hat over open hat): 0 of 48 differ, worst 0. The table is per lane for now; per-kit
  groups come with the slot sounds (phase 2: crash / ride choking, the two closed hats and the open hat).
- CORRECTION (2026-12-02): `tools/renders/drum_golden.py` plays `midi 90 NN` on a part whose track is not the DRUMS role, so the notes reach the engine as
  HIT VALUES (synth.c `drum_hit`: lane = value & 7, B side bit 3, touch bits 4..5), not as GM notes: the golden renders cover the engine's lane hits (kits, retrigger,
  choke, chords) but NOT `drum_km` / the key map. My earlier "a note mapped to slot 13 renders the same" test was therefore empty. The key map is exercised only by
  the play keys' key hits (checked by hand in the host: pitch of key 1 = key 0 -2 st, toms rising, the cymbals below). A golden for the key map needs the keys (`key K down`).
- Phase 2 first piece DONE: SMPL's crash (slot 8, as recorded) and ride (slot 9) are in the resource region (`tools/cymbal_data.py` writes SM_CRASH 24,004 B and SM_RIDE
  16,541 B into drum_smpl_data.h from tools/cymbals/*.wav; resources 116,390 -> 156,954 B). `SMPL_CYM` (eng_drum.c) maps notes 49 / 57 / 55 / 52 to the crash (+0 / +3 /
  +6 / +9 st) and 51 / 59 / 53 to the ride (+0 / +3 / +5) on the SMPL machines only (the other machines keep the GM map). Slots past 8 are mixed as the BELL lane
  (`drum_slot_lane`: level, mute group, send, pan, choke row); the grid shows them on the BELL lane. Host: keys 15..19 (rides, crashes) sound; the pairs are the same sample pitched
  (ride +3: correlation 0.997; crash +3 / +6: 0.97 after alignment); levels crash peak ~2.8k, ride ~2.1k (kick 3.8k, snare 4.0k, hats 1.6k): by ear still to settle.
- KEY-PATH GOLDEN DONE: `tools/renders/drum_golden.py renderkeys DIR` (then `compare A B`) plays all 27 keys, the OCT styles on four keys, a retrigger, the hat choke and a chord
  through the DRUMS track (`sound 4 DRUM <kit>`, `turn ALGO 3`, `key K down V`): 22 s a kit, 48 distinct renders, two runs identical (worst 0). It is sensitive: moving one
  crash entry of `SMPL_CYM` by a semitone changes exactly the 23 SMPL kits (worst 3634 LSB). Use it for every further key-map / slot change: render a baseline from the commit before, then compare.
  Its first reference is this commit's tree (the keys did not exist at 5fc9eab).
- Phase 2 second piece DONE: kick 2, snare 2, closed hat 2 (the keys' second pairs) have sounds of their own on the SMPL machines. GM has no notes for them, so the keys play
  VIRTUAL notes 96..101 (`DRUM_VN`, eng_drum.c `drum_km`); on SMPL they are slots 10 / 11 / 12 = the kit's kick / snare / closed-hat lane with its OTHER sample (K1<->K2, S1<->S2, H1<->H2;
  the loose hat as a closed one gets a 220 ms decay cap), mixed as the KICK / SNARE / HATC lane (`drum_slot_lane`; so closed hat 2 chokes the open hat); on the other machines they
  are the first pair's sounds as before. Key-path golden vs the commit before: exactly the 23 SMPL kits differ (worst 8361 LSB: the new samples), the 25 others 0. The toms need no
  new slots: the GM map already pitches the pairs (-7 / -4, 0 / +3, +5 / +8 from the one tom sample). By ear still to do: all of phase 2's levels and pitches.
- FIX (the user, after listening, 2026-12-02): the two keys of a pair must be the SAME sound at the SAME pitch (fast rolls); my first key notes took the GM map's offsets (kick 36 / 35,
  snare 38 / 40, closed hat 42 / 44, toms -7 / -4 etc.), so a pair differed by 2..3 semitones. `DRUM_KEYNOTE` now has one note a pair (kick 36 36, snares 38 38, closed hats 42 42, the second pairs
  the virtual notes 96 / 98 / 100 twice, toms 41 41, 45 45, 48 48); checked in the host on STUDIO, DARK, DRUM-X and 808 CIRCUIT: all nine pairs render identically (max diff <= 16 LSB). The
  rides (51 / 59, +3 st) and the three crashes (49 / 57 / 55) are different sounds, not roll pairs, and stay pitched apart. Virtual notes 97 / 99 / 101 are unused now.
- Cymbal levels (2026-12-02, measured, then by ear): through the keys on STUDIO KIT the crash at gain 55 had as much 0.25 s RMS as the kick (646 vs 657) and 1 s RMS above it (470 vs 329),
  against the snare's 468 / 234; set to 40, then 29 on the user's ear ("still a bit loud", -2.8 dB) (at 40: crash 0.25 s RMS 471 ~ the snare's, 1 s 342, peak 2084 against the snare's 4018); the ride kept at 45 (0.25 s RMS 121, about 1.6x the closed hat's 75, a little under the open
  hat's 179, peak 2077). The same in every SMPL kit (SM_EXTRA, drum_smpl.c); the BELL lane's LEVEL (P_LN7) scales both until slots have levels of their own.
- PHASE 3 piece 1 DONE: levels of the slots past the lanes. Five new track parameters `P_LN8..P_LN12` (core.h, just before P_E0 as the count-mapped formats expect; ids 133..137, P_COUNT 146 <
  0xA0): crash, ride, kick 2, snare 2, closed hat 2 (`drum_slot_level`, eng_drum.c); the crash and ride no longer follow the BELL lane's level. Defaults 127 as the lanes' (key golden vs the commit before: 0 of 48
  differ). Host: `par 3 133 64` drops only the crash (peak 1526 -> 388, the others untouched); NOTE `sound N` / key renders use the 1-based track N = host part N-1 for `par` (DRUMS = `sound 4` = `par 3`).
  Next: LEVELS 3 / 4 rows on the edit page, then mutes and key names.
- PHASE 3 piece 2 DONE: the EDIT > SOUND page has LEVELS 3 (CRASH RIDE KICK2 SNR2) and LEVELS 4 (HAT2) after LEVELS 2, on the SMPL machines only (the other machines play the lanes' sounds on
  those keys, so the rows are not shown: `ed_kit_n`, edit.c). Checked by screenshots in the host (STUDIO KIT 8 rows of kit, DRUM-X 6); the audio and the golden are untouched.
- PHASE 3 piece 3 (key names), partly: `synth_drum_key_name(k)` (synth.c): KICK, KICK2, SNARE, SNARE2, RIM, CLAP, HAT, HAT2, OPEN, RIDE, RIDE2, CRASH, CRASH2, CRASH3, TOM L / M / H, COWBL (a pair of keys one name).
  SEQ's event text shows a key hit by that name (before it showed a lane by the hit's low bits) and `sp_hit_lane` puts a key hit on NO lane of the grid (before, a recorded crash showed on, and a step tap could toggle, a wrong lane).
  Audio and golden untouched (key golden vs the commit before: 0 of 48). The recorded-then-shown path was not seen in a screenshot (my recorded test hits landed on steps I did not look at); the lane hit
  BD does show. OPEN: where the name shows LIVE when a key is played (the home screen shows nothing of a drum hit but sparks on the crystal).
- PHASE 3 piece 4 (SEND state) DONE, with two FINDINGS: (1) EDIT > SOUND 4's SOUND cell now selects the slots past the lanes on the SMPL kits (CR RD BD2 SD2 CH2) and the SEND cell edits that slot's send
  (5 extra edit ids `ED_KITX0..` after the lanes', SEND only; `dx_own` keeps an edited slot's send from being overwritten by `dx_slots_fill`; host `kit 8..12 10 V`; screenshot-checked: CR, "25% DL", "1 EDIT").
  (2) THE SENDS DO NOTHING IN THIS FORK, for the 8 lanes too: `drum_side_begin` / `drum_side_of` fill the bus feeds `dx_sb` but nothing reads them (Yehnah's fx.c `drum_mix` is not here); the host
  renders of `kit 0 10 16 / 32 / 48` (chorus / delay / reverb at 100 %) are identical to no send (max diff 0). So per-slot SEND is state with no sound until the bus return is wired. (3) There is NO mute UI
  at all for DRUM lanes or slots (`dx_mute_set` has no caller; the "EDIT held + black keys" of the comments is Yehnah's, not in this app): the slot mute BITS exist in the engine, nothing sets them.
- PHASE 3 hit entry + PHASE 4 drum roll DONE (UI; audio and both goldens unchanged: 0 of 48 each):
  * The roll (view.c `vw_pg_roll`, kit branch) is a drum piano roll: the kit's 18 sounds (`SYN_NDROWS`, a pair of keys one row, KICK at the bottom .. COWBL at the top; `synth_drum_key_row` /
    `synth_drum_hit_row` / `synth_drum_row_name`, synth.c), 12 rows in a window (10 px a row, the name on the left) that follows the focus (STEP: the lane's row; NOTE / SPICE: the event's) as the melodic roll's
    does; an event outside it is a thin dim bar on the edge. A lane hit and a key hit land on the row of their sound.
  * STEP's LANE (K2) now cycles 26 lanes: the 16 lane hits, then KICK2 SNR2 HAT2 RIDE RIDE2 CRASH CRSH2 CRSH3 TOM L TOM H (the sounds with no lane): HIT (K3) enters / cycles them as for a lane
    (OFF HIT X2 X4 X8 SHORT GHOST FLAM FILL; a key hit's touch in bits 10..11), K4 accents, clear-lane and moving work on them (`sp_hit_lane` / `sp_lane_hit`, seqpg.c).
  * Host-checked: the screenshots show the entered CRASH / TOM L / CB 2 hits on their rows (4 events), the played-back pattern sounds (crash tails at steps 1 and 5, tom at 9).
  Still open in phase 3/4: mutes and sends (the user, 2026-12-02: skip both for now), a row's mute in the roll, TOUCH / ratchet shown on a hit, the roll's rows on non-SMPL kits (they show the same names).

## Phase 5 (sample sources on DRUM-X / LCD-4 kits), 2026-12-02

- STEP 1 DONE (crash and ride only): a hit now has a SOURCE of its own. `drum_lane_t.smp` = the sample engine (drum_smpl.c ht_*) plays this hit whatever the machine;
  `DRUM_HT(L)` replaces `HT_IS(dx_mach)` in every per-hit switch (live, trigger, choke, stop, env, note_on, render); `drum_slot_smp(slot)` is the per-slot source (step 1: slots 8 and 9,
  the crash and the ride, on every kit; no per-kit setting yet). `drum_km` now maps the cymbal notes (`SMPL_CYM`: crash 49 / 57 / 55 / china 52, ride 51 / 59 / 53) to slots 8 / 9 on EVERY machine
  (before: the BELL lane on DRUM-X and LCD-4). The hit state is a union (x = DRUM-X, lx = LCD-4 / SMPL): when a voice changes source in `drum_note_on` the sample instance is let go
  (`ht_stop`: sm_inst keeps a pointer to the voice's lx and would write into the DRUM-X hit) and the hit is cleared; `drum_mach_block` clears `smp` with the hits.
  Levels: SM_EXTRA's crash 29 / ride 45 and P_LN8 / P_LN9 as on the SMPL kits. MIDI notes 49..59 on DRUM-X / LCD-4 now play the samples too (the BELL lane keeps the cowbell, 56).
  Golden: `render` 0 of 48 differ (worst 0); `renderkeys` exactly the 25 DRUM-X / LCD-4 kits differ (indices 0..12, 20..31; worst 3327 LSB: the cymbals), the 23 SMPL kits 0.
  Measured through the keys (RMS 0.25 s): crash 280, ride ~110 on all four kits tried; kick ~1300, snare 340..490, closed hat 15..60. By ear still to do.
- STEP 2 DONE (the hats): a per-kit SOURCE setting, `dx_smp` (a bitmask of slots played by the sample engine; reset to 0 by every kit load, so the sound of every kit is as before until it is set);
  EDIT > SOUND on a DRUM-X / LCD-4 kit has a new row SOURCE (kit row 8, after LEVELS 2) with a cell HATS: SYNTH / SAMPLE (one edit id `ED_KITSH`, after the five slot SENDs, 8-bit page ids untouched; a section's
  touched list keeps it like any kit edit; host: `kit 13 0 V`). SAMPLE = the closed hat (lane 3), the open hat (lane 4) and closed hat 2 (slot 12: the keys' second pair, which on DRUM-X / LCD-4 played the first pair's
  sound) are the SMPL hats `SM_HYB` (drum_smpl.c, the STUDIO KIT's: H1 tight, H2 loose, closed hat 2 = H2 cut to 220 ms; levels as before through LEVELS / LEVELS 4). The sample engine gets `HT_HYB` as its `var`
  (the hit's `lp`) for a hybrid hit. The choke works per voice (`drum_hit_choke` goes by the struck voice's own source): measured on DRUM-X and 909 SWEEP, closed over open leaves a tail of RMS 28 (0.15..0.6 s)
  against 104 for the open hat alone. Pairs: keys 10 / 11 and 12 / 13 identical. Hats through the keys, RMS 0.25 s: closed 106, closed 2 131, open 235 (synth: 82..93, 76..89, 188..294).
  Golden with the setting OFF (the default): `render` 0 of 48, `renderkeys` 0 of 48 against step 1. By ear still to do.
- OPEN for step 3: a fully per-slot source needs per-slot sample lanes (SM_HYB generalised: kick, snare, toms, clap, rim, cowbell from which SMPL kit's samples?) and more SOURCE cells (the row has room for 3 more).
- STEP 3 DONE (every sound can be a sample): `dx_smp` is now five groups, `DXS_GROUP` (eng_drum.c): KICKS (kick lane 0, kick 2 slot 10), SNARES (lane 1, slot 11), TOMS (lane 5), HATS (lanes 3, 4, slot 12),
  PERC (clap 2, rim 6, cowbell 7); the crash and ride (8, 9) are always samples on these kits. EDIT > SOUND has SOURCE (KICKS SNARES TOMS HATS) and SOURCE 2 (PERC) rows after LEVELS 2 (DRUM-X / LCD-4 kits only); five edit
  ids `ED_KITSH + group` (host `kit 13 GROUP 1`, group 0..4), each SYNTH / SAMPLE. The sample sounds are the STUDIO KIT's lanes as recorded for every kit (`ht_run` with `HT_HYB` reads `SM_KITS[0]`, not the section's kit;
  the second kick / snare / closed hat the STUDIO KIT's other samples, as the SMPL kits do: `drum_km` takes the virtual notes to slots 10..12 when their group is samples). `SM_HYB` is gone (closed hat 2 is now the
  STUDIO lane's gain 31, not 34). Choke, pairs and levels as in step 2. Golden with all groups SYNTH (the default): `render` 0 of 48, `renderkeys` 0 of 48 against step 2. Tested on DRUM-X: each group changes only its own keys
  (kicks 0..3, snares 4..7, rim / clap / cowbell, toms, hats), and with all five on DRUM-X and 909 SWEEP render the same 27 keys exactly (all-sample, nothing of the synth left). Levels (RMS 0.25 s, all samples vs DRUM-X's
  synth): kick 930 vs 1870, snare 660 vs 300, rim 230 vs 400, clap 250 vs 410, hats as step 2. By ear still to do; the sample lanes' levels are the STUDIO KIT's (LEVELS on the page scale them).
