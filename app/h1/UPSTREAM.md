# Upstream

| Source | Commit | Licence | Used for |
| --- | --- | --- | --- |
| h1, github.com/jakehandy/h1 (Jake Handy) | `4cff936` | MIT (`LICENSE`) | `core/gfx.c`, `core/gfx.h`, `core/mathx.h`: anti-aliased vector drawing into an 8-bit ink buffer, for the lattice page (`app/ui/view.c`) |

## Changes to copied files

Each changed line carries a `(CHRYSALITH: ...)` comment.

- `gfx.h`: `FB_W` / `FB_H` are the taller strip of the screen (240 x 144), not all of it; `g_fb_w` is a pointer to the buffer
  being drawn, set by the new `g_target()` (the page draws into the canvas's own memory).
- `gfx.c`: no framebuffer of its own (the caller's, `g_target`).
- `mathx.h`: `rsqrtf` renamed `h1_rsqrtf` by a macro (the host's math.h declares one).
- `gfx.h` / `gfx.c`: `FB_H` is a variable (`g_fb_rows`, up to `FB_HMAX`, 144), so a band of any height can be drawn
  (the lattice page redraws only the rows that changed); the bed's array is `FB_HMAX` rows.
- `gfx.h` / `gfx.c`: `g_text_sx`, the text squeezed across (1 as drawn): the cards of one row fit a long word (2026-11-29).
