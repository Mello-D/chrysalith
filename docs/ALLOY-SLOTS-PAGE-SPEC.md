# ALLOY SLOTS page: a one-page grid for the eight slots (SPEC, a proposal)

Status: **BUILT 2026-12-14 (commits 74a9545, 56b4b2c, 325871d), not yet seen on the unit.** Built as an overlay on the existing page machinery:
the grid is `ui.sl_on` (play.c) with its own cursor; the old SLOT rows are gone from `ALLOY_ROWS[]`; EDIT cycles the page groups SLOTS, MOD TO,
RANDOM and then **the shared groups too** (FILTER, VOICE, OSC +, EQ, COMP, FLANGER, UNISON, FX ORDER, which the three-page cycle in
section 9 left out; they stay reachable: the user has not been asked). On those pages SELECT still walks the rows as before. Below is the
original proposal.

(Original status: proposed, not built.) The layout was worked out with the user (2026-12-14) through mock-ups (docs/img/slots-*.png, pictures
only, values invented). No screen code has changed. Nothing here is built until the user says so. The user's answers of 2026-12-14
are in (section 9): EDIT cycles SLOTS, MOD TO, RANDOM and back; K3 and K4 have no role; an unused cell is crossed with an X; SELECT wraps.

## 1. Why

Setting up an ALLOY sound today means walking about 40 rows of four with SELECT: for each of the 8 slots a SLOT row (MODULE, ROUTE,
AMOUNT), two SET rows (S1..S4) and two TUNE rows, then RANDOM and MOD TO. The order of the chain (a slot only affects what slots
before it put on its bus) and the buses are invisible, and there is no way to see the patch at once. The user found the layout
unintuitive.

The proposal: one page, SLOTS, a grid of 4 slots by 4 settings, with the chain drawn beside it.

## 2. What the code does today (read 2026-12-14)

- ALLOY's EDIT page is `ALLOY_ROWS[]` (eng_alloy.c): rows of four settings. `synth_edit_four()` is true for ALLOY: **SELECT lights a
  row** (`ed_select`, play.c, wraps round), **K1..K4 edit that row's four cells directly** (`ed_knob`; K1 scrolls only on engines that
  are not "of four").
- A slot's settings (core.h): `FX_ALB + 7s + f`, f = MODULE, ROUTE, AMOUNT (the engine setting `P_E0 + s`), S1..S4; and `FX_ALT + 4s + f`,
  f = SEMI, FINE, SYNC, WAVE (the tuning). So **11 settings a slot**.
- Hidden settings (`alloy_hidden`, eng_alloy.c): S1..S4 are hidden for an OFF slot or a descriptor "-" (`AL_F[15]`); the four tuning
  settings are hidden unless the module is a source other than NOISE; WAVE only for SAWS and TABLE. MODULE, ROUTE and AMOUNT are always there.
- Cell labels come from `al_fdesc` (module, field), so S1..S4 mean different things for each module (LADDER: CUTOFF.., ADD: PARTS, TILT, WANDER, SPEED).
- **The EDIT button, pressed again, goes HOME** (`section_go`, play.c). ENV and LFO have their own buttons. HOME held opens the reset layer.
- Every edited setting counts against SYN_EDIT_MAX (36 edits a part), as today.

## 3. The page

Mock-ups: docs/img/slots-a.png (start of the row) and slots-b.png (scrolled right). 480x480 = the 240x240 screen at 2x.

- Header and page bar as the other EDIT pages; the page name SLOTS is the lit one.
- **Four slots a screen** (rows 2..5 of 8 in the first mock-up), each a block: a thin **label strip** over a **row of four cells**.
- The cells are a **window of four columns** over the slot's columns: MODULE, ROUTE, AMOUNT, S1, S2, S3, S4, SEMI, FINE, SYNC, WAVE
  (11). Everything in the strip and the cells is **centred**.
- The label over each cell is that slot's own name for it (from `al_fdesc` / the tuning names), so a column never needs a header of its
  own. The label over the lit cell is pink; the lit cell has the pink outline. **No outline for the lit row, no minimap, no area below
  the grid.**
- A **left strip** (outside the grid) per slot: the slot number (pink when lit), and two thin vertical **bus lanes**, A (blue) and B
  (orange): a green dot on its lane for a source, a yellow square for a processor. A lane runs from the first slot that uses it to the
  last, through the visible rows only.
- **A processor that does nothing is red** (the user's idea, 2026-12-14): a processor changes only its own bus and only what slots
  before it put there (core.h / HANDOFF), so a processor with **no source before it on its bus** has all four of its cards drawn with a
  dark red fill and a red border (the lit cell keeps its pink border). The test is the slot's module and bus against the slots before
  it, including slots scrolled off the screen. It is not drawn for AMOUNT 0 or any other reason. There are no rings and no status
  sentence ("LADDER filters 1 2 on bus A" is not shown).
- Cells: MODULE is coloured green (source), yellow (processor), grey (OFF); ROUTE shows the bus and the join ("A +", "B", the + being
  ADD; ring-mod and FM as their own short marks), coloured by bus; a setting that does not apply to that slot or module is an **X
  cell**: the card's outline with two diagonals drawn corner to corner, no label, no value, not selectable (the user's idea).
- "<" and ">" show columns off to the side; a small marker shows the lit slot is n of 8 (the lit slot number is already pink on the left).

## 4. Controls

| Control | On the SLOTS page |
|---|---|
| SELECT | moves the lit slot down or up, one at a time; the four-row window follows; **wraps** from slot 8 to slot 1 and back (the user's answer) |
| K1 | moves the lit cell along the slot's columns, one a detent (fast turn: three, as `ed_scroll`), stopping at either end; the column window follows; it **skips the X cells** |
| K2 | changes the lit cell's value (`synth_edit_turn`, as `ed_knob` does); the text shown is `synth_edit_text` |
| K3, K4 | **no role** (the user: not needed at this stage) |
| EDIT | **cycles the ALLOY pages: SLOTS, MOD TO, RANDOM, then back to SLOTS.** It no longer goes HOME for ALLOY (today a second press goes HOME); HOME is reached by the HOME button |
| HOME held + K2 | RESET K2: the lit setting back to the preset's (as the reset layer today); RESET PAGE resets the lit slot's row; RESET ALL as today. K1, K3, K4 say "K1 SCROLLS" / nothing, as `home_key` does |
| ENV, LFO | unchanged (their own sections) |

When SELECT moves to a slot whose lit column is an X cell, the cursor goes to the nearest filled cell to the left (MODULE is never empty).
A module change (K2 on MODULE) redraws the row at once: the labels, the empty cells and the lanes follow.

## 5. Order and chain rules the page must keep true

- Slots run in list order. The slot number is the order. (There is no slot move, copy or insert in this version: section 9.)
- A processor changes only its own bus and only what slots before it put there; a source with ROUTE "> FM" modulates the next source.
- The lane and red-card drawing reads `al_mod_of` and ROUTE only; the page never writes anything the old pages did not.
- All edits go through the same ids as today (`FX_ALB`, `P_E0 + s`, `FX_ALT`), so presets, saves, the assistant (`alloy_target`)
  and the matrix (X1..X8 targets) are untouched, and the old rows' behaviour for them is identical.

## 6. What happens to the old pages

- The 40 `SLOT n`, `SLOT n SET`, `SLOT n TUNE` rows in `ALLOY_ROWS[]` are removed; the SLOTS page replaces them. RANDOM (4 rows) and MOD TO (4 rows) stay as rows of four.
- `synth_edit_four` stays for those two pages; a new page kind (call it `synth_edit_grid`) marks the SLOTS page.
- docs/MANUAL.md's ALLOY section is rewritten for the new page when it is built.

## 7. Cost and risk (checked against the last build)

- **Flash: the app slot is 581,564 B, the last image 579,664 B: about 1.9 KB spare.** The grid drawing and cursor code must fit. The
  removed rows (about 40 x 24 B) give back roughly 1 KB. Check the build's size line after each step.
- **SRAM: 8,244 B free against the 8,192 B kept spare: 52 B.** The new state is the lit slot, the lit column and the window tops
  (a few bytes, beside `ui.ecol`); no buffers. If a step makes the build report less than 8,192 B free, it is not committed.
- No audio code is touched. CPU is unaffected. The CPU erratum (no 64-bit multiply beside a load, no double) does not come up.
- Legibility is the open risk: at 1x a block is about 49 px, with a label about 10 px and a value about 34 px tall (the mock-up's
  sizes halved). The unit has the final say; the label size may have to grow and the block count fall to three.

## 8. Build order (each a local commit, tests before each)

1. The page model in `edit.c` / `synth.h`: the slot and column lists for a slot (the 11 settings, hidden rules, labels), host tests
   with `epg`-style expects (cell index, label and hidden state for several modules).
2. The cursor and the knobs (`play.c`): SELECT, K1 (skip empty), K2, edges, the cursor rule of section 4; host tests.
3. The drawing (`view.c`): grid, strips, lanes and red cards; **checked on the host simulator's screenshots**
   (app/build/host/*.png) for a source, a processor with feeds, a NOISE slot, an OFF slot, a full row of edits.
4. The EDIT cycling (once decided) and the reset layer.
5. Remove the old rows; MANUAL.md; the tests that name the old rows are changed to the new indexes.
6. `./build.sh` (read the whole tail), the host tests, then the user flashes and judges the readability.

## 9. Decisions that are the user's

Decided by the user, 2026-12-14:

1. **EDIT cycles SLOTS, then MOD TO, then RANDOM, then back to SLOTS** (the page bar in the mock-ups is in that order). EDIT's second
   press no longer goes HOME for ALLOY.
2. **K3 and K4 need no role at this stage.**
3. **A setting that does not apply to a row or column is drawn as an X** from corner to corner of its card.
4. **SELECT wraps.**
5. **Red cards for a processor with no source before it on its bus; the rings and the status sentence are dropped.**

Still open:

6. **Four slots a screen**: five would fit without the bottom area; the user asked for 4 x 4 as the maximum.
7. **Settings do not mean the same in every module** (S1..S4 differ): left as it is. Making them uniform would change the instrument.
8. SELECT onto a slot whose lit column is an X cell: the cursor goes to the nearest filled cell to the left
   (section 4); say if another rule is wanted.
