# Plan: a section record that holds four full 128-step tracks with spice

**Built 2026-12-03: options A and B (SEC9).** The loader check came out as hoped: `LDR_DATA_LO / HI` (ldr_core.c:49-50) skip the data area 0x97000..0xE0000, which holds the pool, so no guard was needed. Planning text below as written. Follows the seq128full test (tests/seq128full.txt).

## The problem, in numbers

A section is ONE store object: a head, then each track's events (6 B) and spiced events (7 B).

| Part | Bytes |
|---|---|
| Head (`sec_hd_t`): 20 fixed + `settings_t` 148 + edits 4 x 85 = 340 | **508** |
| 4 tracks x 128 events x 6 B | 3072 |
| `SEC_MAX` (3584 B, the "0xF00 rule", song.c:63-65) | 3584 |
| Room left for spiced events with all tracks full | **4 B = 0 records** |
| Worst case: 4 x 32 spiced x 7 B | 896 |

Worst case total: 508 + 3072 + 896 = **4476 B**, 892 B over. Not caused by 128 steps (the 128-event cap and the 508 B head were
already there at 64 steps), but 128-step patterns make full tracks likely. The refusal today is "SAVE: TOO FULL"; nothing is lost.

## Why not a second object (the obvious fix)

The store pool is 28 sectors for 26 objects (SONGS, LIVE, LIVE0..3, SEC0..19), a sector a copy, and two sectors are the spare that
copy-on-write needs (app.h:36-45, base/device/storage.c). Two sectors per section is 20 more objects: no room. The resource region
below the pool has about 11 KB free (156,954 of 167,936 B): two sectors, not twenty. Fewer sections (4 projects x 5 to 2 x 5) would
free them but takes a feature from the player. **Not recommended.**

## Options that fit in one sector

| | What | Frees | Cost | Worst case fits? |
|---|---|---|---|---|
| A | **Sparse edits in the head**: store each track's edits as a count plus 4 B each, not a fixed 85 B (340 B) | about 300 B typical (worst: unchanged) | song.c only (`hd_pack`, `rec_settings`, `sec_hd_t`), SEC9 | no |
| B | **Lift `SEC_MAX` to 3840** (the pool's real limit, `ST_PAYLOAD_MAX`), if the loader's update-record rule cannot hit pool sectors; else guard the 2 bytes at payload 3590..3591 so they are never "AT" | +256 B | a check, then one constant and two asserts | no |
| C | **Delta / varint events** (events sorted by tick; `at` as the gap, `len`, `val`, `vel` as short varints): about 4.5 B an event on a 1/16 grid, worst 7 B | about 770 B on four full tracks | `seq_pack` / `sq_unpack` rewritten, `SQ_PACKED` is no longer fixed (it sizes `live_buf`, `sec_rec_t`, `SQ_PACKMAX`), spiced index follows the sort | only on typical data; a pathological pattern can still refuse |
| D | Two sectors a section | enough | needs a pool of 46 objects | **no room** |

A + B together: head about 170 B typical, 3840 limit: 3840 - 170 - 3072 = **598 B, 85 spiced events** of the 128 possible. Enough for
every realistic pattern (spice is per event the player edited), not for all four tracks at 32 spiced each. With C added the worst
realistic case fits; the absolute worst (every event a chord with a wide gap, 32 spiced each) still refuses with a clear message.

## Recommendation

Do **A and B** (small, local, low risk), then decide on C only if a real pattern still hits TOO FULL. Keep the refusal message.

1. **Verify B's premise first.** Read what flash range the update loader scans for records (base/bsp/loader/ldr_core.c around
   `ldr_is_record` and its caller; plat.h:385-389 says the XDATA windows, not the store pool). If the pool is outside its scan, the
   0xF00 rule does not apply to the pool and `SEC_MAX` can be `ST_PAYLOAD_MAX` (3840). If unsure, add the 2-byte guard.
2. **A: sparse edits.** `synth_edit_pack` writes 85 B a track (`SYN_EDIT_BYTES`); store `count` then `count x 4`. `sec_hd_t` becomes a
   fixed part (magic, steps, n, nsp, cur, settings) plus a variable tail, so `SEC_HEAD` is no longer a constant: `rec_ok`, `sec_scan`
   (`plat_store_head`, reads a fixed prefix only: keep steps, n, nsp in the prefix), `live_save` / `live_load` and the head object
   (OBJ_LIVE) all move to a length. Magic SEC9; old sections are not read (rule 7).
3. **B: the constant.** `SEC_MAX` 3840, the two `_Static_assert`s (song.c:67-68) rewritten to the new fixed part, `sec_rec_t`
   (`NT * SQ_PACKMAX` + head) still under `seq_scratch` (4880 B): 3968 + 508 = 4476, fine.
4. **Tests.** seq128full: with A + B, one track's 8 spiced events must save; keep a case that still refuses (all four tracks full
   and 32 spiced each = 4476 B) so the message path stays covered. Round-trip every spice field (`seqcheck` extended).
5. **Device.** Boot with a saved full section; SRAM line must not move (the buffers are the same size); a backup / restore round
   trip over USB (APP_BACKUP_OBJS lists the sections).

Size: A about 4 files (song.c, synth.c edit pack/unpack, app.h comment, the tests), B 2 lines plus the loader check. C is a separate
day of work and should wait.

## Open questions for the user

1. Is "full tracks plus up to about 85 spiced events" enough (A + B), or must all four tracks hold 32 spiced each (needs C, and
   even then not guaranteed)?
2. Is the loader check allowed to decide B, or do you want the 2-byte guard regardless?
