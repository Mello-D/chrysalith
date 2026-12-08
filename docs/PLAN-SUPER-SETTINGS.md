# SUPER: room for more than eight settings (plan, nothing built)
2026-12-08. For the user's approval. Read from the source; not yet tried.

## The limit that matters is not the bits
- Each engine has eight EDIT settings (P_E0..P_E7). More live in the packed slots P_LN0..P_LN6 (seven 16-bit track values that only DRUM and the engines' extras use), reached by an id VF(k) = 0xA0 + k.
- NFMX is 47 today (core.h), so VF ids run 0xA0..0xCE. A page row's id is one byte and 0xD0 and up are the menu rows. **Only one VF id (0xCF) is free.** Adding new ids means widening the row id, which touches every engine's page code and the editor wire: not a small change.
- The packed bits are not the limit either: P_LN0..P_LN6 hold about 112 bits, and other engines already share the same bits (one engine's values are live in a track at a time; its pset clears them).

## What I propose: reuse the ids that already exist
SUPER takes existing VF ids whose range fits, shows them under its own 3-letter labels (the sound_row_t `s[k]` field, as ANALOG does for RANGE / WAVE 2 / SYNC), and sets and clears them itself in a `pset` as PROPHET's does (eng_prophet.c prophet_pset). Nothing in shared code, no new ids, no extra RAM (free stays 8196 B), no preset-format change.

Slots that fit, by type (names are the existing descriptors; SUPER relabels):
| type | slots | count |
|---|---|---|
| 0..127 percent | FX_L1 FX_L2 FX_L3 FX_LN FX_MM FX_D_L2 FX_D_L3 FX_D_L4 FX_F_KT FX_P_FA FX_P_FD FX_P_FS FX_P_FR FX_P_PMB | 14 |
| -64..63 | FX_A_PW FX_P_PWA FX_A_PWM | 3 |
| on / off | FX_MO FX_MF FX_P_PDC FX_A_SYN | 4 |
So 14 + 3 + 4 = 21 more settings are reachable, 29 in all with the eight EDIT ones. Cost per setting: one SOUND-page row entry and a default in SUPER's pset. Presets set theirs from SUPER's own table (super_data.h, like PROPHET_X), so the "4 pairs per preset" limit of the generic preset extras does not apply.

## Costs and cautions
- A setting reused from another engine keeps that engine's range and default text: a 0..127 slot cannot be shown as 0..2. A mode with a few named choices has to be a percent slot read in bands, or an on/off pair.
- Saved projects and USER presets keep the raw slot values, as PROPHET's do: once shipped, a setting's slot is fixed for good. Decide the layout once.
- Motion / locks come with the id for free (P_COUNT + k): no extra work.
- Unchecked until built: that the SOUND page and the editor show an engine's own labels for reused ids on a new engine, and that a USER-preset round trip keeps them. First step if you approve: one setting, with a test for both.

## Proposed layout (the controls you chose so far)
- EDIT 1: SPREAD, SIDES, HPF, DRIFT.  EDIT 2: CUT, RES, FILTER (0 off, 1 on, 2 driven), DRIVE.
- Reserved in the packed slots (not built, no names yet): WIDTH (needs the stereo path you picked, option B, still a separate proposal), and room for 20 more.
- The first eight need no packed slot: the eight EDIT values are enough for what you have chosen. The packing is the headroom for later, built only when a control needs it.

## Open choices for you
1. Approve the reuse approach (vs widening the row id).
2. Whether DRIFT takes an EDIT slot (above) or a packed one.
