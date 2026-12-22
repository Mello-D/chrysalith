# ALLOY's voice budget and chord playing (findings, 2026-12-21)

Status: built 2026-12-22 (see "What was built" at the end). The sections before it describe the 24-unit firmware this started from. Numbers are from the host simulator and the device bench figures already in `app/yh/voice.c`.

## How the limit works

A part's voices at most: `min(VOICES, ALLOY_ALLOW / alloy_vcost(patch))`, `ALLOY_ALLOW` = 24 (`app/yh/core.h`, `alloy_vnow` and `trk_nvoice` in `app/yh/voice.c`).
`alloy_vcost` is in units; on the device one unit is about 1.4 % of a core a voice (the 2026-12-13 bench). So 24 units is about a third of the render core a part may spend.
A loaded or generated patch also has its stored VOICES set to what 24 holds (`al_fit`, `al_gen` in `app/yh/eng_alloy.c`), so changing the allowance changes what presets load with.

The shared cost budget (`UCAP_BASE` 40 / `UCAP_FULL` 56) is not the limiter for chord parts: a part that plays chords or the plate counts a flat 4 a voice (`vcost`, `harp_on`), whatever its ALLOY patch costs. The real guards above the per-part allowance are the measured load ones (`synth_load`: tight over 65 %, a voice shed over 80 %).

## What it does today

- All 58 factory ALLOY presets cost 7 to 18 units a voice (median 11). At 24 units: 14 hold one voice, 42 hold two, 2 hold three, none hold four. SUPER KEYS, SUPER PAD and SUPER STRINGS cost 9, so two voices: a triad plays two of its three notes.
- Rolled patches (the ROLL cell, 40 rolls a type, default WEIGHT): about three quarters hold one voice. Voices held, mean: BASS 1.2, LEAD 1.05, PAD 1.3, KEYS 1.6, PLUCK 1.4, FX 1.15. A rolled PAD or KEYS costs 14 units a voice (range 7 to 32), so one voice is typical, and a patch over 24 units is still given one voice.
- WEIGHT (the RANDOM page): LITE asks for 3 voices of a light sound and gave a mean of 2.3 (5 of 20 rolls held only one); HEAVY always holds one by design.

## The symptom: a latched chord, then a plate key

Reproduced on the host (ALLOY INIT, LATCH on, C chord, then a plate key). With VOICES set to:

| VOICES held | the chord alone | after one plate key |
|---|---|---|
| 1 | only G3 sounds (the last note struck; each note takes the one voice) | nothing of the chord is left |
| 2 | C3 and G3 | G3 is taken: C3 and the plate note |
| 3 | C3, E3, G3 | E3 is taken: C3, G3 and the plate note |

Two causes:

1. **The latched-chord protection never applies.** `voice_latched` (`app/yh/voice.c`) is meant to make a latched chord's voices the last a new note takes (the 2026-11-20 fix for exactly this). It reads `t->nheld` and `t->held[]`, which nothing in this firmware writes (`arp.c` has its own `held[]`; the track struct's is never filled). It always returns 0, so latched voices are stolen like any held note: the oldest first, the lowest spared.
2. **With few voices there is nothing to protect.** With a one- or two-voice sound a chord and a plate note cannot both sound.

Side effects of the same limit: the CHORD page's 3RD, 5TH and INNER bends and the D#5 octave doubling do nothing on a two-voice sound (the middle note is not sounding).

## Options

| Option | What it does | Cost / risk |
|---|---|---|
| A. Fix `voice_latched` | Record the latched chord's notes per part (a few bytes a part, about 28 B of the 228 B free SRAM) and read them there. Latched voices go last again. | Tiny, safe. Does not help when the cap is below chord size plus the plate. |
| B. A larger allowance for chord parts | `alloy_vnow` uses a bigger allowance (for example 36, or 48) when `harp_on(t)`; `al_fit` / `al_gen` likewise, so presets load with more voices. Voices held by the 58 presets: at 24 units {1:14, 2:42, 3:2}; at 32 {1:3, 2:27, 3:26, 4:2}; at 36 {2:14, 3:27, 4:17}; at 48 {2:3, 3:11, 4:44}. | CPU. A 9-unit voice is about 12.6 % of the core, so 4 voices is about 50 % (36 units = 50 %, 48 = 67 %). The load guard (tight 65 %, shed 80 %) is the safety net; the shared budget will not stop it (see above). Needs a device check. |
| C. Smarter stealing | A single new note (the plate) takes a released tail, then another single note, before a chord's notes: needs a way to tell a chord's voices from singles (start time within a few ms, or a flag bit). With nothing else to take, either take the oldest or play nothing. | Moderate, in the RAM render path's neighbour (`voice_victim`); a chord can still lose a note on a one-voice sound. |
| D. Plate reserve | Chord parts get the allowance's voices plus 2 for the plate. | CPU only when the plate is played; the cap and the budget need care. |
| E. RANDOM minimum | A roll for a chord or pad type (or WEIGHT LITE) trims the patch until 3 voices fit (8 units a voice) instead of 1 to 2 voices of a rich patch (`vmin` in `al_gen`). | Rolled sounds get plainer; fixes the rolls, not the factory presets. |
| F. A voices readout | GLO shows voices held / cap for the selected part, so a short chord is visible. | UI only. |

## Recommendation

1. Do A now (a clear bug, small, no sound change).
2. Try B on the device with the experiment build below, before choosing the number: hold a six-note chord on SUPER KEYS with a plate note and read GLO > CPU's PEAK and CUT. If the peak stays under about 65 %, adopt 36 for chord parts. Then E for rolls (3 voices for chord and pad types), and F so a short chord is explained.
3. C and D only if B and E still leave plate over latched chord thin.

## Experiment build (not the repo)

`chrysalith-EXPERIMENT-allow36.fwsc` in the shared notes folder: the current firmware with `ALLOY_ALLOW` 36 for every ALLOY part (built in `build/bench/vb36`, untracked). SUPER KEYS then holds 4 voices. Flash it, hold a chord and the plate, and read GLO > CPU (CPU, PEAK, DROPOUTS, VOICES CUT). Flash the normal firmware afterwards.

Host probes used: `pvoices`, `busy0`, `brole0..4` (in the repo) and, only in the scratch copy, `pvcost` and `presweep`.

## What was built (2026-12-22)

1. **Latch fix.** The UI's LATCH now records its chord with `synth_latched` (`app/synth/synth.c`), filling `t->held[]` so `voice_latched` (`app/yh/voice.c`) works: a latched chord's voices are the last a new note takes. No new RAM.
2. **Allowance 24 to 32.** `ALLOY_ALLOW` is 32 (`app/yh/core.h`). SUPER KEYS (9 units a voice) holds 3 voices, enough for a triad. Tests that counted voices at 24 were updated (`alloy.txt`, `slots.txt`).
3. **Plate reserve.** A plate note (`synth_plate_on`, event `EV_ONP`, flag `voice_plate`) may use one voice beyond the part's cap (`PLATE_RESERVE` in `voice.c`). It takes the reserve voice first, then a free voice, then steals, so a plate note no longer takes a chord voice, even on a one-voice sound. Notes replayed from a recorded sequence are ordinary notes: no reserve. Cost: one flag byte; SRAM free 8400 B on the device build.
4. Test: `app/tests/latch_voices.txt` (host probe `pmask`: the held notes of part 0, one bit a note from 40).

### Device measurements (GLO > CPU, SUPER KEYS, chords latched, plate keys played fast)

| Build | PEAK | Dropouts | Voices cut |
|---|---|---|---|
| allowance 36 (4 voices) | 78 % | 0 | 0 |
| allowance 32 (3 voices) | 59 % | not recorded | not recorded |
| allowance 32 + plate reserve | 69 % | 0 | 0 |

36 was too close to the 80 % shed point, so 32 was chosen. Over 65 % the load guard stops adding voices (tail taken instead); cuts start at 80 %.

### Rolls and the readout (2026-12-22, second step)

- **RANDOM minimum.** The PAD and KEYS types now draw three to four voices (PAD) and three (KEYS) (`AL_TY` in `app/yh/eng_alloy.c`: `vlo` 3), and the roll trims a patch to fit 32/3 = 10 units a voice (`al_gen`'s `vmin` already follows `vlo`). WEIGHT HEAVY still asks for one voice on purpose. Host, 40 rolls a type, voices held: PAD {2: 6, 3: 33, 4: 1} (was 11 of 40 on one voice), KEYS {2: 11, 3: 29} (was 17 of 40 on one). BASS, LEAD, FX, ARP, PLUCK and PERC are unchanged (mostly one or two voices): a chord is not their job. A few PAD and KEYS rolls still hold two voices: their patch will not trim below 10 units.
- **Voices readout.** The PLAY page's info line (keys mode, octave) now ends the mode with the part's voices at most ("HARP LATCH +0 3V") for chord parts (`app/ui/view.c`, `synth_part_voices`). Not seen on a screenshot: check it on the device.

### Tried and reverted: the reserve voice outside the shared budget (2026-12-22)

`harp_on` is always 0 in this firmware, so the shared cost budget (`UCAP_BASE` 40) charges each part's real patch cost, not a flat 4. A heavy poly patch (TABLE PAD, VOWEL PAD and WRAP BRASS, 14 to 15 units a voice) holds two voices and cannot afford the reserve voice, so a plate key takes a chord voice. Host sweep of the 58 presets: 25 lose chord notes under plate keys, 19 of them mono basses and leads (a chord is one note there by design), the three above, and SWEEP LEAD, SWEEP BASS and UNI SYNC LEAD (one voice at 32 units).

An experiment let the reserve voice ignore the shared budgets. On the device, TABLE PAD with latched chords and fast plate keys peaked at 88 % and the load guard cut nearly every plate note. Reverted: the shared cap is what keeps those patches under the load guard's limits. Heavy patches keep trading a chord note for CPU.

### Tried and dropped: ALLOY's render path in RAM (2026-12-22)

CPU-LEDGER.md shows moving the FM6, kit, plate and layers' per-block code into RAM took the four-part test scene from 161 % to 44 % (the XIP cache, 32 KB shared by both cores, was the cost). ALLOY's render path (al_render 10 KB, al_src_basic 5 KB, the MULTI, ENS, ADD, VPS and UNISON sources: about 19.6 KB hot) still runs from flash, so it was tried the same way: YH_RAM on al_render, the sources, al_xtab and al_block; res_blob, al_fdesc, al_ss_init and fmx_geta called far; the tables read through a far res_blob. To make room for the test, one pattern buffer and a half-length echo. The build and its checks passed (RAM code 90 to 115 KB: flatten copied al_src_basic into two functions).

Device, SUPER KEYS, chords latched, fast plate keys, 3 chord voices plus the plate reserve: PEAK 69 % from flash, **68 % from RAM**, 0 dropouts, 0 cut either way. No gain, so nothing was kept (the scratch tree was never committed). ALLOY's cost is its own arithmetic, not cache misses, and the unit model holds: 4 voices x 9 units x ~1.4 % = ~50 %, plus ~19 % for everything else in the scene.

### The CPU work after the RAM test (2026-12-22)

- **Saw loops (kept, 9c722b8, c4973d2):** away from a saw's edge the anti-aliasing correction is 0, so those stretches run without tests (al_saw_run); every ALLOY preset renders byte-identical. Host bench, SUPER KEYS with a latched chord and plate keys: readout 448 to 388 (-13 %). Device: PEAK 69 % to 64 % (the host overstates this kind of saving by about half).
- **Where the ALLOY time goes (gprof, 58 presets):** al_src_basic about 35 %, the filter (al_proc) 26 %, the saws and their blep 12 %, the sine 8 %. Hoisting the filter's reciprocal is impossible (it follows the filter's own state); the table's two cubics cannot be blended first without the same operation count. Nothing left worth tuning by hand.
- **Voice split across the cores (not built):** the part's setup (LFOs, glide, matrix, engine block) mutates the part once a block and feeds every voice, and the track-level filter and effects run on the summed sound. Splitting voices means handing per-voice settings to the other core while both run, with races only the device can show. Estimated gain 64 % to about 55 %; judged not worth the risk.
- **Engine ranking (host S4):** PROPHET 629, JUNO 499, FM6/ALLOY/DRIFT about 250. PROPHET and JUNO spend about 35-40 % in dsp.c's ladder_tick (and its ly_rnd / ly_flr roundings).
- **Ladder rounding by sign bit (tried, reverted):** ly_rnd taking its half from the value's sign bit, byte-identical on 120 presets. Device, PROPHET init patch, peak of a held chord: 75 % on 9c722b8, 81 % with this change. The direction was wrong (a peak reading varies with how it is played, but not by 6 points in the wrong direction every time), so it was reverted. The union through memory probably costs more on the device than the compare.

### Not done

- A chord of three notes on a part with fewer than three voices still loses notes: the factory presets that cost over 16 units a voice (SWEEP LEAD, SWEEP BASS, UNI SYNC LEAD) hold one voice at 32 units; they are leads and basses.
- A chord note can still lose a voice when the shared 8-voice budget across parts is full.
