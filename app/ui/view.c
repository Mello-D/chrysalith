/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The CRYSTAL page (docs/DESIGN.md §9): the selected track's crystal LATTICE fills the screen behind everything, in its
 * gem's colours, and the four controls reshape it:
 *   K1 LATTICE   the system: at OFF the gem's own (cr_system), then CUBIC .. TRICLINIC, QUASICRYSTAL, DENDRITIC, TWINNED,
 *                one a pattern (glass: none)
 *   K2 AGE       the pattern's complexity: a plain net, a point in each cell's centre, a shape round every lattice
 *                point in the system's symmetry, the centres tied in, a finer net, a second shape
 *   K3 IMPURITY  the lattice split in colour (2026-11-29, the user's pick; the waves and specks were too busy): all
 *                of it (lines, points, AGE's shapes) fringed by two copies, the highlight left and bright right, further
 *                apart as it rises
 *   K4 HEAT      still at 0, then a bloom, fuzz shaken off the lines
 * Always: ten sparks drifting about behind the lattice (2026-11-29, the user; HEAT's until then)
 * The lattice holds still; what moves is what happens: every note the track plays sends a ripple from where its pitch
 * sits, its ring pushing the lines out and lighting them to the gem's bright slot as it passes; the sparks drift
 * about behind the lattice, each where the dice put it (both in the open band between the head and the cards; no lattice behind the cards). Over it:
 * the gem (its icon, gem_icons.h from the user's sheets), its name, the track's role, preset and instrument, the chord;
 * the four controls as cards (what each does on this gem, its value); the track's pattern (16 steps, the playhead); the
 * track, the pages and the tempo.
 *
 * Drawn as h1 does it (the user, 2026-11-23: "h1 feels MUCH smoother"): only what changed, and the still part once.
 *   THE CACHE  the still picture in ink, all of it (240 x 240): the lattice and the panels' ink (darkened
 *              lattice, the cards' outlines, big words and bars), with h1's anti-aliased primitives (app/h1/gfx.c, MIT).
 *              Packed (2026-11-28, SRAM for code: 57.6 KB raw, 12.5 KB packed typically, 17.8 KB the most the tests
 *              drew): a row as runs of ink 0 (a byte: 1..128 of them) and of other ink (a byte, then 1..128 inks), its
 *              trailing 0s left out, the rows in order in VW_PK_N bytes. Drawn six bands at a time into the canvas
 *              (cv_px, 240 x 24 x 2 bytes: 48 rows of ink), packed from there; a run unpacks its rows into the canvas,
 *              and the ripple's push reads rows through a ring of 16 unpacked (vw_row). A band that does not fit is
 *              drawn in each run instead (vw_live; the push does not read it). Built again only when what it shows
 *              changes (the track, its gem, a control) or another page drew on the canvas, about 6 ms a frame.
 *   A RUN      rows that moved: their cache copied into the canvas, the moving ink over it (a ripple's brighter lines
 *              and points, the sparks, the pattern's cells and notes, a lit card), turned to colour in place through the
 *              gem's palette, the text and the icon, sent.
 * The screen is 30 bands of 8 rows; a band is marked when something in it moves, and the work goes round from where it
 * stopped, about 6 ms a frame, so the keys are read between and nothing waits behind a part that keeps moving. Part of
 * app.c's unity build (play.c includes it). Single-precision floats. */
#include "h1/gfx.h"

#define VW_PULSES 6u                             /* (a chord's notes each one) */
#define VW_PULSE_R 80.0f                         /* a ripple's reach (32 until 2026-11-25) */
#define VW_PULSE_W 16.0f                         /* .. its ring's half-width */
#define VW_PULSE_V 110.0f                        /* .. how fast it spreads, px a second */
#define VW_PULSE_STEP_MS 33u                     /* .. how often it moves (a frame, 16 ms, until 2026-12-07) */
#define VW_NOTEFX 0                              /* what a note does on the lattice: 1 = a flash at its node and light running out along the bonds
                                                  * (small boxes, a partial-width blit each); 0 = the ripple (the open band's rows, full width) */
#define VW_NFX 6u                                /* .. the notes at once */
#define VW_NFX_MS 500u                           /* .. one's life */
#define VW_NFX_GLOW_MS 350u                      /* .. the flash's */
#define VW_NFX_HOPS 2                            /* .. how far along the bonds the light goes */
#define VW_NFX_SPEED 0.006f                      /* .. hops a ms (6 a second) */
#define VW_NFX_TAIL 0.9f                         /* .. the light's length, hops */
#define VW_NFX_STEP_MS 33u                       /* .. it moves this often (a frame is 16) */
#define VW_NRC 10u                               /* the dirty boxes kept (merged when they meet) */
#define VW_PULSE_FADE 1.25f                      /* .. how fast it fades, a second (a full one: 0.8 s) */
#define VW_WARP 5.0f                             /* .. how far it pushes the lines out, px at its strongest */
#define VW_LIT 0.9f                              /* the ink a ripple lights a line to: the palette's bright slot (the
                                                  * accent, 0.58, is darker than the lines on some gems: obsidian's) */
#define VW_NSPARK 0u                            /* the sparks drifting behind the lattice: none (10 until 2026-12-07: they kept ~2000 rows a second
                                                  * redrawn on a still page; the user: they can go if it helps the lag; the drawing stays, set it back) */
#define VW_SPLIT(p) ((p) > 0.02f ? 0.6f + 4.0f * (p) : 0.0f)   /* IMPURITY's colour split: the copies' offset, px (side
                                                  * to side, as a lens's fringes; 3.2 at the top until 2026-11-29, the
                                                  * user: more double vision) */
#define VW_SPLIT_L 0.58f                         /* .. the left copy's ink: the gem's highlight */
#define VW_SPLIT_R 0.82f                         /* .. the right's: its bright */
#define VW_IMP_MODE 11                           /* IMPURITY (K4), the user's pick 2026-12-07: 11 = the lines jagged (a sawtooth, deeper as it rises) with the points pushed off
                                                  * their places, the bonds still tied to them. The others, tried and kept: 0 the colour split (two coloured copies), 1 bonds
                                                  * missing, 2 faded, 3 strained, 4 stained, 5 cracked, 6 7 each bond turned, 8 points pushed, 9 points pushed and bonds bent,
                                                  * 10 jags alone */
#define VW_IMP_JAG 2.6f                          /* (mode 10: how far a jag goes off the line at the top, px) */
#define VW_IMP_JAG_STEP 8.0f                     /* (.. the length of a step, px) */
#define VW_IMP_KINK 0.3f                         /* (mode 9: how far a bond's middle goes, of its length, at the top: +-0.3) */
#define VW_IMP_IRR 0.3f                          /* (modes 8, 9, 11: how far the points go at the top, of the spacing: +-0.15) */
#define VW_IMP_VAC 1                             /* IMPURITY (K4) as vacancies: bonds missing, more as it rises (the user, 2026-12-07: the colour split's copies
                                                  * of every line looked busy; 0 restores the split, below) */
#define VW_IMP_VAC_MAX 0.5f                      /* .. the share of bonds gone at the top */
#define VW_BAND 8                                /* rows a band; 30 of them */
#define VW_BUDGET_MS 12u                         /* a frame's drawing stops after a run that passes this */
#define VW_SWEEP_MS 15u                          /* .. while a sweep is under way (a knob turning): most of a
                                                  * frame (the main loop starts one every 16 ms at most) */
#define VW_STATS 0                               /* (a test build: frames a second and the drawing's share, shown) */
#define VW_HEAD 60                               /* the head's rows (shaded): its two lines, the page names under them (the user, 2026-11-30) */
#define VW_OPEN0 60                              /* the open band: where things move over the lattice */
#define VW_OPEN1 150
#define VW_CARDS 188                             /* the four cards: one row, as the knobs (the user, 2026-11-29) */
#define VW_CARD_W 56                             /* .. a card's size, 58 apart */
#define VW_CARD_H 48                             /* (the one row's cards: taller, the bottom bar gone) */
#define VW_RCARD_H 36                            /* the rows pages' cards */
#define VW_HX 32                                 /* the head's text starts here: the gem stands left of it (the user, 2026-11-30) */
#define VW_TABS 44                               /* the page names, centred under the head's two lines */
#define VW_TABS_H 16
#define VW_PK_N 19200u                           /* the cache packed: its bytes (the tests' most 17.8 KB; the splash
                                                  * draws its lattice in them raw, 72 rows at a time; was 24000 / 96 rows:
                                                  * 4.8 KB of SRAM for the modulation curves, MOD-PLAN Phase 3) */

static struct {
    float x, y, r, a;
} vw_pulse[VW_PULSES];
static struct { uint32_t t0, age, prev; int8_t i, j; uint8_t v, on; } vw_fx[VW_NFX];   /* the notes' light: when, its last drawn step, its node, its strength */
static int16_t vw_rc[VW_NRC][4];                 /* the dirty boxes: x0, y0, x1, y1 (the open band, CRYSTAL only) */
static uint32_t vw_nrc;
static int32_t vw_cx0 = 0, vw_cx1 = 240;         /* the columns the run draws (all, or a box's) */
static uint32_t vw_nspark, vw_cur;               /* (vw_nspark: the sparks, set at a build) */               /* (vw_cur: the band the next frame's work starts at) */
static uint32_t vw_seen_n, vw_last_ms, vw_pals, vw_dirty, vw_lit_card;
static uint32_t vw_sig, vw_cvh;                  /* what the cache shows, the canvas's rows (another page's: lost) */
#define VW_RUN_BANDS 3u                          /* a run's bands at most: the canvas's 24 rows */
static uint32_t vw_sweep, vw_ready;              /* the bands a sweep has still to show; those of them built */
static uint8_t vw_bgem, vw_btr, vw_bctl[CR_NCTL];       /* the gem, track and controls the cache draws (the snapshot) */
static float vw_bv[CR_NCTL];                           /* .. K2..K4 as drawn (0..127): gliding to vw_bctl's, so a detent's
                                                  * step is shown as several pictures */
static uint8_t vw_glide;                         /* (still gliding) */
static uint32_t vw_build_t0, vw_st_build;        /* (a sweep's start; how long the last one took, ms) */
#define VW_LAT0 VW_HEAD                          /* the lattice's rows: below the head (none behind it: the user,
                                                  * 2026-11-29, a knob's sweep a third fewer rows; behind it until
                                                  * then), down to the page bar (a page with the four cards: down to
                                                  * them, none behind; vw_build) */
#define VW_LAT1 240
static uint32_t vw_st_rows, vw_st_ms, vw_st_at, vw_st_fps, vw_st_busy;
#ifdef VW_TRACE
static uint32_t vw_tr_fr, vw_tr_runs, vw_tr_rows, vw_tr_bld, vw_tr_at, vw_tr_sweeps;
static uint64_t vw_tr_us;
#include <stdio.h>
#include <time.h>
static uint64_t vw_tr_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u; }
#endif
#if VW_STATS
static uint32_t vw_sp_t[4], vw_sp_ms[4];          /* (a sweep's lattice, panels, packing, runs: ticks; the last one's ms) */
#define VW_PH0() const uint32_t vw_sp0 = plat_ticks24()
#define VW_PH(k) (vw_sp_t[k] += plat_ticks24() - vw_sp0)
#else
#define VW_PH0() do { } while (0)
#define VW_PH(k) do { } while (0)
#endif
static uint8_t vw_lut_gem = 0xFFu, vw_base;      /* (vw_base: drawing the cache, else a run's moving ink) */
static uint8_t vw_pk[VW_PK_N];                   /* the cache packed: row y's bytes vw_pko[y] .. vw_pko[y + 1] */
static uint16_t vw_pko[241];
static uint32_t vw_live;                         /* bands that did not fit: drawn in each run */
static uint8_t vw_rr[16][240], vw_rrt[16];       /* rows unpacked for the push (row y in slot y & 15, its tag y + 1) */
static float vw_t;
#define VW_SP 80.0f                              /* the lattice's spacing (32 until 2026-11-23: busy, small; 48 until 2026-11-26: the user, 2x for smoothness) */
#define VW_R 6                                   /* the lattice: points -VW_R .. VW_R+1 each way (x VW_SP: 384 px, as before) */
static int16_t vw_nx[2 * VW_R + 2][2 * VW_R + 2], vw_ny[2 * VW_R + 2][2 * VW_R + 2];   /* .. where they are, in 1/16 pixel (2026-12-18: 16 bits, 784 B of SRAM for the bend work; the grid reaches about +-1100 px) */
#define VW_Q(v) ((int16_t)(((v) < 0.0f ? (v) * 16.0f - 0.5f : (v) * 16.0f + 0.5f)))
#define VW_UQ(q) ((float)(q) * 0.0625f)
static uint8_t vw_node_z = 0xFFu, vw_node_gem = 0xFFu, vw_node_p;
static uint8_t *vw_ink;                          /* the ink being drawn: where it is, its first row, its rows */
static int32_t vw_y0, vw_hb;
static int vw_in(int32_t y, int32_t h) { return y < vw_y0 + vw_hb && y + h > vw_y0; }   /* rows y.. in it */

static void vw_mark(int32_t y, int32_t h)        /* rows y .. y+h-1 to be redrawn */
{
    int32_t b0 = y / VW_BAND, b1 = (y + h - 1) / VW_BAND;
    b0 = b0 < 0 ? 0 : b0;
    b1 = b1 > 29 ? 29 : b1;
    for (; b0 <= b1; b0++)
        vw_dirty |= 1u << b0;
}
static uint16_t vw_lut[256];                     /* the ink's colours (byte-swapped for the canvas) */

/* the systems (and three forms) as two cell vectors (lengths, the angle between), whether their cells have diagonals, and the
 * sides of the shape round each point; glass last (its points scattered) */
static const struct { float a, b, gam; uint8_t diag, sides; } VW_SYS[CR_NZONES] = {
    {1.0f, 1.0f, 0.25f, 0, 4},       /* CUBIC (the angle in turns) */
    {1.0f, 1.0f, 0.3333f, 1, 6},     /* HEXAGONAL */
    {1.3f, 1.3f, 0.1667f, 1, 3},     /* TRIGONAL */
    {1.0f, 1.45f, 0.25f, 0, 4},      /* TETRAGONAL */
    {0.85f, 1.3f, 0.25f, 1, 4},      /* ORTHORHOMBIC (a centred cell) */
    {0.95f, 1.35f, 0.2944f, 0, 4},   /* MONOCLINIC */
    {0.9f, 1.25f, 0.2056f, 1, 3},    /* TRICLINIC */
    {1.0f, 1.0f, 0.1667f, 1, 5},     /* AMORPHOUS (glass) */
    {0.7f, 0.7f, 0.2f, 0, 5},        /* QUASICRYSTAL: five-fold, its rows spaced long and short as Fibonacci's chain:
                                      * ordered, never repeating */
    {0.62f, 0.62f, 0.3333f, 1, 6},   /* DENDRITIC: a hexagonal net, only six branching arms of it kept (frost) */
    {0.6f, 0.65f, 0.18f, 0, 4},      /* TWINNED: an oblique cell, its lean mirrored every two rows (a zigzag) */
};
static uint8_t vw_keep[2 * VW_R + 2][2 * VW_R + 2];   /* DENDRITIC: the points its arms hold */

static float vw_fib(int32_t n)                    /* Fibonacci's chain: point n, spacings 1 and the golden ratio */
{
    float v = ((float)n + 0.5f) * 0.618034f;
    int32_t f = (int32_t)v - (v < 0.0f && (float)(int32_t)v != v ? 1 : 0);
    return ((float)n + 0.618034f * (float)f) * (1.0f / 1.381966f);
}

static float vw_hash(int32_t a, int32_t b)       /* 0 .. 1, the same for the same (a, b) */
{
    uint32_t h = (uint32_t)a * 0x85EBCA6Bu ^ ((uint32_t)b + 0x632BE5ABu) * 0xC2B2AE35u;
    h ^= h >> 13;
    h *= 0x27D4EB2Du;
    h ^= h >> 15;
    return (float)(h & 0xFFFFu) * (1.0f / 65536.0f);
}

/* the palette: black, shadow, the lines, the highlights, bright, white-hot at ink 0 .16 .44 .58 .82 1 */
static void vw_palette(uint32_t gem)
{
    static const float POS[6] = {0.0f, 0.16f, 0.44f, 0.58f, 0.82f, 1.0f};
    const cr_crystal_t *c = &CR_CRYSTALS[gem % CR_NCRYSTALS];
    uint32_t v;
    if (gem == vw_lut_gem)
        return;
    vw_lut_gem = (uint8_t)gem;
    for (v = 0; v < 256u; v++) {
        float x = (float)v * (1.0f / 255.0f), q, rgb[3];
        uint32_t k, i;
        for (k = 1; k < 5u && x > POS[k]; k++)
            ;
        q = (x - POS[k - 1u]) / (POS[k] - POS[k - 1u]);
        for (i = 0; i < 3u; i++) {
            float a = k == 1u ? 0.0f : (float)c->pal[k - 2u][i], b = (float)c->pal[k - 1u][i];
            rgb[i] = a + (b - a) * q;
        }
        vw_lut[v] = swap16(RGB((uint32_t)rgb[0], (uint32_t)rgb[1], (uint32_t)rgb[2]));
    }
    vw_pals++;
}

/* how much of a ripple shows at row y: fading out over the open band's last 18 rows each way (it ends there) */
static float vw_edge_fade(float y)
{
    float a = (y - (float)VW_OPEN0) * (1.0f / 18.0f), b = ((float)VW_OPEN1 - y) * (1.0f / 18.0f);
    a = a < b ? a : b;
    return a <= 0.0f ? 0.0f : a >= 1.0f ? 1.0f : a * a * (3.0f - 2.0f * a);
}

/* a ripple's brightness at (x, y) */
static float vw_wave(float x, float y)
{
    float w = 0.0f;
    uint32_t i;
    for (i = 0; i < VW_PULSES; i++)
        if (vw_pulse[i].a > 0.0f) {
            float dx = x - vw_pulse[i].x, dy = y - vw_pulse[i].y, l2 = dx * dx + dy * dy, ro = vw_pulse[i].r + VW_PULSE_W;
            float ri = vw_pulse[i].r - VW_PULSE_W, d;
            if (l2 >= ro * ro || (ri > 0.0f && l2 <= ri * ri))
                continue;
            d = sqrtfx(l2) - vw_pulse[i].r;
            w += vw_pulse[i].a * (1.0f - d * d * (1.0f / (VW_PULSE_W * VW_PULSE_W)));
        }
    return w > 0.0f ? w * vw_edge_fade(y) : w;
}

/* a ripple's push at (x, y): outward from where the note hit, where its ring is passing; the lines move with it (the
 * cache copied through it in a run, vw_copy; a lit line drawn along it, vw_edge) */
static int vw_disp(float x, float y, float *ox, float *oy)
{
    uint32_t i;
    int any = 0;
    float e = vw_edge_fade(y);
    *ox = *oy = 0.0f;
    if (e <= 0.0f)
        return 0;
    for (i = 0; i < VW_PULSES; i++)
        if (vw_pulse[i].a > 0.0f) {
            float dx = x - vw_pulse[i].x, dy = y - vw_pulse[i].y, l2 = dx * dx + dy * dy, ro = vw_pulse[i].r + VW_PULSE_W;
            float ri = vw_pulse[i].r - VW_PULSE_W, l, d;
            if (l2 >= ro * ro || (ri > 0.0f && l2 <= ri * ri))   /* (outside its ring: no root taken) */
                continue;
            l = sqrtfx(l2);
            d = l - vw_pulse[i].r;
            if (l > 0.5f) {
                float u = d * (1.0f / VW_PULSE_W), f = (1.0f - u * u);
                f = vw_pulse[i].a * VW_WARP * e * f * f / l;
                *ox += dx * f;
                *oy += dy * f;
                any = 1;
            }
        }
    return any;
}

/* whether a ring may pass over the box x0..x1, y0..y1 (its nearest and farthest points against each ring's edges) */
static int vw_ring_box(float x0, float y0, float x1, float y1)
{
    uint32_t i;
    for (i = 0; i < VW_PULSES; i++)
        if (vw_pulse[i].a > 0.0f) {
            float cx = vw_pulse[i].x, cy = vw_pulse[i].y, ro = vw_pulse[i].r + VW_PULSE_W, ri = vw_pulse[i].r - VW_PULSE_W;
            float nx = cx < x0 ? x0 - cx : cx > x1 ? cx - x1 : 0.0f, ny = cy < y0 ? y0 - cy : cy > y1 ? cy - y1 : 0.0f;
            float fx = cx - x0 > x1 - cx ? cx - x0 : x1 - cx, fy = cy - y0 > y1 - cy ? cy - y0 : y1 - cy;
            if (nx * nx + ny * ny < ro * ro && (ri <= 0.0f || fx * fx + fy * fy > ri * ri))
                return 1;
        }
    return 0;
}

/* one edge. The cache's: straight (IMPURITY's colour split is vw_split's, over the whole lattice), a bloom and fuzz by HEAT. A run's: drawn again, a piece
 * at a time, each as bright as the ripple passing it (up to the palette's bright slot) and pushed as the ripple pushes
 * the cache under it. Culled to the rows being drawn. */
static void vw_edge(float x0, float y0, float x1, float y1, float base, int32_t seed, float p)
{
    float dx = x1 - x0, dy = y1 - y0, len = sqrtfx(dx * dx + dy * dy), a;
    float px[33], py[33];
    int32_t n, i;
    if (len < 1.0f)
        return;
    if (VW_IMP_MODE == 1 && p > 0.02f && vw_hash(seed, 77) < VW_IMP_VAC_MAX * p)   /* IMPURITY: this bond is missing, in the cache and under a ripple alike */
        return;
    if (VW_IMP_MODE == 2 && p > 0.02f)                    /* faded: bonds at different strengths */
        base *= 1.0f - 0.8f * p * vw_hash(seed, 78);
    if (VW_IMP_MODE == 3 && p > 0.02f) {                  /* strained: each point shifted, the same whichever bond reaches it */
        float am = 7.0f * p;
        const int32_t ax = (int32_t)(x0 * 2.0f), ay = (int32_t)(y0 * 2.0f), bx = (int32_t)(x1 * 2.0f), by = (int32_t)(y1 * 2.0f);
        x0 += (vw_hash(ax, ay) - 0.5f) * 2.0f * am;
        y0 += (vw_hash(ay + 5, ax) - 0.5f) * 2.0f * am;
        x1 += (vw_hash(bx, by) - 0.5f) * 2.0f * am;
        y1 += (vw_hash(by + 5, bx) - 0.5f) * 2.0f * am;
        dx = x1 - x0;
        dy = y1 - y0;
        len = sqrtfx(dx * dx + dy * dy);
    }
    if ((VW_IMP_MODE == 6 || VW_IMP_MODE == 7) && p > 0.02f) {   /* misaligned: each bond turned a little (6: about its middle; 7: about its first point) */
        const float a = (vw_hash(seed, 82) - 0.5f) * 2.0f * 0.09f * p, cs = cos_turns(a), sn = sin_turns(a);
        const float cx = VW_IMP_MODE == 6 ? 0.5f * (x0 + x1) : x0, cy = VW_IMP_MODE == 6 ? 0.5f * (y0 + y1) : y0;
        const float ux = x0 - cx, uy = y0 - cy, vx = x1 - cx, vy = y1 - cy;
        x0 = cx + ux * cs - uy * sn;
        y0 = cy + ux * sn + uy * cs;
        x1 = cx + vx * cs - vy * sn;
        y1 = cy + vx * sn + vy * cs;
        dx = x1 - x0;
        dy = y1 - y0;
        len = sqrtfx(dx * dx + dy * dy);
    }
    if (VW_IMP_MODE == 4 && p > 0.02f && vw_hash(seed, 79) < 0.7f * p)   /* stained: some bonds in the bright colour */
        base = base + (0.9f - base) * 0.9f;
    if (VW_IMP_MODE == 5 && p > 0.02f && vw_base && vw_hash(seed, 80) < 0.85f * p) {   /* cracked: a gap in the bond */
        float u0 = 0.25f + 0.4f * vw_hash(seed, 81), u1 = u0 + 0.12f + 0.3f * p;
        u1 = u1 > 1.0f ? 1.0f : u1;
        if (u0 * len > 0.5f)
            g_line(x0, y0, x0 + dx * u0, y0 + dy * u0, 1.1f, base);
        if ((1.0f - u1) * len > 0.5f)
            g_line(x0 + dx * u1, y0 + dy * u1, x1, y1, 1.1f, base);
        return;
    }
    {
        float m = 3.0f, lo = y0 < y1 ? y0 : y1, hi = y0 < y1 ? y1 : y0;
        if (hi + m < (float)vw_y0 || lo - m > (float)(vw_y0 + vw_hb))
            return;
    }
    if (!vw_base) {                                       /* (a run's: only where a ring may pass; the bend's room kept) */
        float m = 3.0f;
        if (!vw_ring_box((x0 < x1 ? x0 : x1) - m, (y0 < y1 ? y0 : y1) - m, (x0 < x1 ? x1 : x0) + m, (y0 < y1 ? y1 : y0) + m))
            return;
    }
    a = base;
    n = 1;
    if (!vw_base && n < (int32_t)(len * (1.0f / 8.0f)))
        n = (int32_t)(len * (1.0f / 8.0f));               /* (a lit line in pieces: the ripple's light and push along it) */
    n = n < 1 ? 1 : n > 8 ? 8 : n;
    if ((VW_IMP_MODE == 10 || VW_IMP_MODE == 11) && p > 0.02f) {                 /* IMPURITY: the line jagged, tiny steps off to either side of it (its ends kept) */
        const float amp = VW_IMP_JAG * p, ux = -dy / len, uy = dx / len;
        n = (int32_t)(len * (1.0f / VW_IMP_JAG_STEP));
        n = n < 2 ? 2 : n > 32 ? 32 : n;
        for (i = 0; i <= n; i++) {
            float u = (float)i / (float)n, o = i == 0 || i == n ? 0.0f : (i & 1 ? amp : -amp);   /* (alternate sides, the same distance: a sawtooth) */
            px[i] = x0 + dx * u + ux * o;
            py[i] = y0 + dy * u + uy * o;
        }
    } else
    if (VW_IMP_MODE == 9 && p > 0.02f) {                  /* IMPURITY: the bond itself bent, a point of its own pushed off to the side (its ends kept: still tied) */
        const float kn = (vw_hash(seed, 83) - 0.5f) * 2.0f * VW_IMP_KINK * p * len;
        const float nx = -dy / len * kn, ny = dx / len * kn;
        n = n < 2 ? 2 : n;
        for (i = 0; i <= n; i++) {
            float u = (float)i / (float)n, tent = 1.0f - (u < 0.5f ? 1.0f - 2.0f * u : 2.0f * u - 1.0f);
            px[i] = x0 + dx * u + nx * tent;
            py[i] = y0 + dy * u + ny * tent;
        }
    } else
    for (i = 0; i <= n; i++) {
        float u = (float)i / (float)n;
        px[i] = x0 + dx * u;
        py[i] = y0 + dy * u;
    }
    if (!vw_base) {                                       /* a run's: the pieces a ripple passes, lit and pushed */
        float w[32], ox, oy;
        int lit = 0;
        for (i = 0; i < n; i++) {
            w[i] = vw_wave(0.5f * (px[i] + px[i + 1]), 0.5f * (py[i] + py[i + 1]));
            w[i] = w[i] > 1.0f ? 1.0f : w[i];
            lit |= w[i] >= 0.03f;
        }
        if (!lit)
            return;
        for (i = 0; i <= n; i++) {
            vw_disp(px[i], py[i], &ox, &oy);
            px[i] += ox;
            py[i] += oy;
        }
        for (i = 0; i < n; i++)
            if (w[i] >= 0.03f)
                g_line(px[i], py[i], px[i + 1], py[i + 1], 1.1f + 0.9f * w[i], base + (VW_LIT - base) * w[i]);
        return;
    }
    for (i = 0; i < n; i++)
        g_line(px[i], py[i], px[i + 1], py[i + 1], 1.1f, a);
}

static void vw_shape(float x, float y, float r, uint32_t sides, float rot, float a)   /* a polygon round a point */
{
    float xy[16];
    uint32_t k;
    for (k = 0; k < sides && k < 8u; k++) {
        xy[2 * k] = x + cos_turns(rot + (float)k / (float)sides) * r;
        xy[2 * k + 1] = y + sin_turns(rot + (float)k / (float)sides) * r;
    }
    g_poly(xy, (int)sides, 1, 0.9f, a);
}

/* a star round a point: n points at radius r, the n between at r * in (in 1: a 2n-gon), rot its turn */
static void vw_star(float x, float y, float r, float in, uint32_t n, float rot, float w, float a)
{
    float xy[32];
    uint32_t k;
    n = n > 8u ? 8u : n;
    for (k = 0; k < 2u * n; k++) {
        float rr = k & 1u ? r * in : r, t = rot + (float)k / (float)(2u * n);
        xy[2 * k] = x + cos_turns(t) * rr;
        xy[2 * k + 1] = y + sin_turns(t) * rr;
    }
    g_poly(xy, (int)(2u * n), 1, w, a);
}

/* AGE's shapes, each gem its own (the user, 2026-11-29: "only a couple of shapes"; until then the system's polygon,
 * three, four or six sides, for all). r the shape's size, k2 the first's growth, k5 the second's (the cache only):
 *   DIAMOND     a sharp eight-point star (the brilliant's facets); then a ring of eight spokes (its fire)
 *   BISMUTH     stepped squares, one in another (the hopper's stairs); then a wider stair, turned
 *   OBSIDIAN    a ring (conchoidal glass); then a shell of arcs, broken
 *   STIBNITE    a fan of needles from the point; then longer blades through it
 *   TOURMALINE  a triangle and its striations; then the other way, a hexagram
 *   BLACK OPAL  a hexagon; then six flecks round it (its play of colour)
 *   PYRITE      a square, a smaller one turned in it; then a cube seen on its corner
 *   AMETHYST    a ring of teeth pointing in (a geode's lining); then a ring outside them
 *   CALCITE     a rhomb; then the same rhomb again, offset (its double image) */
static void vw_motif(uint32_t gem, float x, float y, float r, float rot, float k2, float k5, float a)
{
    float r2 = r * k2, r5 = r * 1.64f * k5;
    uint32_t q;
    switch (gem) {
    case CRY_DIAMOND:
        if (k2 > 0.0f)
            vw_star(x, y, r2 * 1.15f, 0.42f, 8u, rot, 0.9f, a);
        if (k5 > 0.0f)
            for (q = 0; q < 8u; q++) {
                float t = rot + (float)q / 8.0f + 1.0f / 16.0f;
                g_line(x + cos_turns(t) * r5 * 0.62f, y + sin_turns(t) * r5 * 0.62f, x + cos_turns(t) * r5,
                       y + sin_turns(t) * r5, 0.8f, 0.5f);
            }
        break;
    case CRY_BISMUTH:
        if (k2 > 0.0f) {
            vw_star(x, y, r2, 1.0f, 2u, rot + 0.125f, 0.9f, a);
            vw_star(x, y, r2 * 0.62f, 1.0f, 2u, rot + 0.125f, 0.8f, a * 0.85f);
            vw_star(x, y, r2 * 0.3f, 1.0f, 2u, rot + 0.125f, 0.7f, a * 0.7f);
        }
        if (k5 > 0.0f)
            vw_star(x, y, r5, 1.0f, 2u, rot, 0.8f, 0.55f);
        break;
    case CRY_OBSIDIAN:
        if (k2 > 0.0f)
            g_ring(x, y, r2 * 0.85f, 0.9f, a);
        if (k5 > 0.0f)
            for (q = 0; q < 3u; q++)
                g_arc(x, y, r5 * (0.78f + 0.11f * (float)q), rot + 0.31f * (float)q, rot + 0.31f * (float)q + 0.2f, 0.8f,
                      0.55f);
        break;
    case CRY_STIBNITE:
        if (k2 > 0.0f)
            for (q = 0; q < 5u; q++) {
                float t = rot + 0.18f + 0.07f * (float)q;
                g_line(x, y, x + cos_turns(t) * r2 * 1.3f, y + sin_turns(t) * r2 * 1.3f, 0.8f, a);
            }
        if (k5 > 0.0f)
            for (q = 0; q < 2u; q++) {
                float t = rot + 0.25f + 0.5f * (float)q + 0.03f;
                g_line(x - cos_turns(t) * r5 * 0.3f, y - sin_turns(t) * r5 * 0.3f, x + cos_turns(t) * r5,
                       y + sin_turns(t) * r5, 0.9f, 0.55f);
            }
        break;
    case CRY_TOURMALINE:
        if (k2 > 0.0f) {
            float h = r2 * 0.5f;
            vw_shape(x, y, r2, 3u, rot + 0.25f, a);
            g_line(x - h * 0.86f, y + h * 0.2f, x + h * 0.86f, y + h * 0.2f, 0.7f, a * 0.7f);
        }
        if (k5 > 0.0f)
            vw_shape(x, y, r5 * 0.8f, 3u, rot + 0.75f, 0.55f);
        break;
    case CRY_OPAL:
        if (k2 > 0.0f)
            vw_shape(x, y, r2, 6u, rot, a);
        if (k5 > 0.0f)
            for (q = 0; q < 6u; q++) {
                float t = rot + (float)q / 6.0f + 1.0f / 12.0f;
                g_disc(x + cos_turns(t) * r5, y + sin_turns(t) * r5, 0.5f + 0.9f * k5, 0.6f);
            }
        break;
    case CRY_PYRITE:
        if (k2 > 0.0f) {
            vw_star(x, y, r2, 1.0f, 2u, rot + 0.125f, 0.9f, a);
            vw_star(x, y, r2 * 0.7f, 1.0f, 2u, rot, 0.7f, a * 0.8f);
        }
        if (k5 > 0.0f) {                              /* (a cube on its corner: a hexagon and its Y) */
            vw_shape(x, y, r5, 6u, rot + 1.0f / 12.0f, 0.55f);
            for (q = 0; q < 3u; q++) {
                float t = rot + 0.25f + (float)q / 3.0f;
                g_line(x, y, x + cos_turns(t) * r5, y + sin_turns(t) * r5, 0.7f, 0.45f);
            }
        }
        break;
    case CRY_AMETHYST:
        if (k2 > 0.0f)
            vw_star(x, y, r2, 0.45f, 7u, rot, 0.85f, a);
        if (k5 > 0.0f)
            g_ring(x, y, r5, 0.8f, 0.5f);
        break;
    default:                                          /* CALCITE */
        if (k2 > 0.0f) {
            float xy[8], c0 = cos_turns(rot), s0 = sin_turns(rot), c1 = cos_turns(rot + 0.29f), s1 = sin_turns(rot + 0.29f);
            xy[0] = x + c0 * r2 * 1.1f;  xy[1] = y + s0 * r2 * 1.1f;
            xy[2] = x + c1 * r2 * 0.7f;  xy[3] = y + s1 * r2 * 0.7f;
            xy[4] = x - c0 * r2 * 1.1f;  xy[5] = y - s0 * r2 * 1.1f;
            xy[6] = x - c1 * r2 * 0.7f;  xy[7] = y - s1 * r2 * 0.7f;
            g_poly(xy, 4, 1, 0.9f, a);
            if (k5 > 0.0f) {
                float d = r * 0.45f * k5;
                for (q = 0; q < 8u; q += 2u) {
                    xy[q] += d;
                    xy[q + 1u] += d * 0.6f;
                }
                g_poly(xy, 4, 1, 0.7f, 0.5f * k5);
            }
        }
        break;
    }
}

/* AGE's parts grow one after another, each over its own stretch (0 before it, 1 after) */
static float vw_ramp(float c, float a, float b) { return c <= a ? 0.0f : c >= b ? 1.0f : (c - a) / (b - a); }

/* the lattice into the ink being drawn (screen coordinates; vw_y0, vw_hb its rows): the cache's, or a run's ripples.
 * What it draws is the build's snapshot (vw_bgem, vw_bctl), so a build is one picture however the knobs move meanwhile.
 * AGE grows it smoothly at one spacing: the cells' centre points come up, a shape round each point grows from
 * nothing, the centres' ties reach out to the corners, a finer net reaches across each cell, a second shape grows. */
static void vw_lattice(void)
{
    uint32_t z = cr_system(vw_bgem, vw_bctl[0]);
    float c = vw_bv[1] * (1.0f / 127.0f), p = vw_bv[2] * (1.0f / 127.0f);
    float sp = VW_SP, rot, ax0, ax1, bx0, bx1, irr, reach;
    float k1 = vw_ramp(c, 0.03f, 0.3f), k2 = vw_ramp(c, 0.12f, 0.62f), k3 = vw_ramp(c, 0.42f, 0.75f);
    float k4 = vw_ramp(c, 0.58f, 0.94f), k5 = vw_ramp(c, 0.8f, 1.0f);
    int32_t i, j, R = VW_R, y0 = vw_y0, hb = vw_hb;
    g_origin(0.0f, (float)-y0);
    g_mode(G_MAX);
    g_dim(1.0f);
    rot = 0.03f + 0.02f * vw_hash((int32_t)vw_bgem, 7);   /* (still: each gem its own small turn) */
    ax0 = cos_turns(rot) * sp * VW_SYS[z].a;
    ax1 = sin_turns(rot) * sp * VW_SYS[z].a;
    bx0 = cos_turns(rot + VW_SYS[z].gam) * sp * VW_SYS[z].b;
    bx1 = sin_turns(rot + VW_SYS[z].gam) * sp * VW_SYS[z].b;
    irr = z == CR_AMORPHOUS ? 0.55f : z == CR_TRICLINIC ? 0.35f : 0.0f;
    if ((VW_IMP_MODE == 8 || VW_IMP_MODE == 9 || VW_IMP_MODE == 11))                                 /* IMPURITY: every point pushed off its place, the bonds still tied to them: each bond turns, one
                                                           * shorter, one longer, the shape bending (the user, 2026-12-07) */
        irr += VW_IMP_IRR * p;
    reach = sp * (VW_SYS[z].a + VW_SYS[z].b + irr) + 8.0f;
    if (vw_node_z != z || vw_node_gem != vw_bgem || vw_node_p != (uint8_t)((VW_IMP_MODE == 8 || VW_IMP_MODE == 9 || VW_IMP_MODE == 11) ? vw_bv[2] : 0.0f)) {   /* the points (the gem, K1 and K4 move them) */
        vw_node_z = (uint8_t)z;
        vw_node_gem = vw_bgem;
        vw_node_p = (uint8_t)((VW_IMP_MODE == 8 || VW_IMP_MODE == 9 || VW_IMP_MODE == 11) ? vw_bv[2] : 0.0f);
        const float tbx = cos_turns(rot + 0.5f - VW_SYS[z].gam) * sp * VW_SYS[z].b;   /* (TWINNED's cell, its lean
                                                                                   * mirrored) */
        const float tby = sin_turns(rot + 0.5f - VW_SYS[z].gam) * sp * VW_SYS[z].b;
        for (j = -R; j <= R + 1; j++) {
            float cx = bx0 * (float)j, cy = bx1 * (float)j;   /* (row j's offset: TWINNED's sums its rows' cells) */
            if (z == CR_QUASI) {
                cx = bx0 * vw_fib(j);
                cy = bx1 * vw_fib(j);
            } else if (z == CR_TWINNED) {
                int32_t m;
                cx = cy = 0.0f;
                for (m = 0; m < (j < 0 ? -j : j); m++) {
                    int32_t row = j < 0 ? -1 - m : m, band = (row < 0 ? row - 1 : row) / 2;
                    float sg = j < 0 ? -1.0f : 1.0f;
                    cx += sg * (band & 1 ? tbx : bx0);
                    cy += sg * (band & 1 ? tby : bx1);
                }
            }
            for (i = -R; i <= R + 1; i++) {
                float fi = z == CR_QUASI ? vw_fib(i) : (float)i;
                vw_nx[i + R][j + R] = VW_Q(120.0f + ax0 * fi + cx + (vw_hash(i, j) - 0.5f) * sp * irr);
                vw_ny[i + R][j + R] = VW_Q(120.0f + ax1 * fi + cy + (vw_hash(j, i) - 0.5f) * sp * irr);
                vw_keep[i + R][j + R] = z != CR_DENDRITIC;
            }
        }
        if (z == CR_DENDRITIC) {                          /* six arms, each with side branches at 60 degrees,
                                                           * shorter towards the tips */
            static const int8_t D[6][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};
            int32_t a, t, s2, e;
            vw_keep[R][R] = 1;
            for (a = 0; a < 6; a++)
                for (t = 1; t <= 6; t++) {
                    vw_keep[R + D[a][0] * t][R + D[a][1] * t] = 1;
                    if (t == 2 || t == 4)
                        for (e = 5; e <= 7; e += 2)       /* (the arms either side: a - 1, a + 1) */
                            for (s2 = 1; s2 <= 3 - t / 2; s2++)
                                vw_keep[R + D[a][0] * t + D[(a + e) % 6][0] * s2]
                                       [R + D[a][1] * t + D[(a + e) % 6][1] * s2] = 1;
                }
        }
    }
#define VW_NODE(I, J, X, Y)                                                                                             \
    do {                                                                                                               \
        X = VW_UQ(vw_nx[(I) + R][(J) + R]);                                                                                   \
        Y = VW_UQ(vw_ny[(I) + R][(J) + R]);                                                                                   \
    } while (0)
    for (i = -R; i <= R; i++)
        for (j = -R; j <= R; j++) {
            float x, y, x1, y1, x2, y2, x3, y3;
            int32_t sd = (i * 131 + j * 17) & 0xFFFF;
            VW_NODE(i, j, x, y);
            if (x < -reach || x > 240.0f + reach || y < (float)y0 - reach || y > (float)(y0 + hb) + reach)
                continue;                                 /* (a cell's reach: its edges from a point off the screen
                                                           * still cross it) */
            VW_NODE(i + 1, j, x1, y1);
            VW_NODE(i, j + 1, x2, y2);
            VW_NODE(i + 1, j + 1, x3, y3);
            if (z == CR_DENDRITIC) {                      /* (only along its arms; no cells) */
                if (vw_keep[i + R][j + R]) {
                    if (vw_keep[i + 1 + R][j + R])
                        vw_edge(x, y, x1, y1, 0.44f, sd * 3 + 1, p);
                    if (vw_keep[i + R][j + 1 + R])
                        vw_edge(x, y, x2, y2, 0.44f, sd * 3 + 2, p);
                    if (vw_keep[i + 1 + R][j + 1 + R])
                        vw_edge(x, y, x3, y3, 0.44f, sd * 3 + 3, p);
                }
                continue;
            }
            vw_edge(x, y, x1, y1, 0.44f, sd * 3 + 1, p);
            vw_edge(x, y, x2, y2, 0.44f, sd * 3 + 2, p);
            if (VW_SYS[z].diag && VW_SYS[z].gam < 0.25f)  /* the cell's short diagonal: an acute cell's runs across
                                                           * (trigonal's equal triangles), an obtuse one's along */
                vw_edge(x1, y1, x2, y2, 0.3f + 0.1f * k3, sd * 3 + 3, p);
            else if (VW_SYS[z].diag)
                vw_edge(x, y, x3, y3, 0.3f + 0.1f * k3, sd * 3 + 3, p);
            if (k1 > 0.0f) {                              /* AGE: a point at each cell's centre, coming up */
                float mx = 0.5f * (x + x3), my = 0.5f * (y + y3);
                if (vw_base)
                    g_disc(mx, my, 0.4f + 0.6f * k1, 0.5f * k1);
                if (k3 > 0.0f && k4 < 1.0f && !VW_SYS[z].diag) {   /* .. tied to the corners, reaching out (the
                                                                     * finer net takes their place) */
                    float t3 = 0.22f * (1.0f - k4);
                    vw_edge(mx, my, mx + (x - mx) * k3, my + (y - my) * k3, t3, sd * 5 + 6, p);
                    vw_edge(mx, my, mx + (x3 - mx) * k3, my + (y3 - my) * k3, t3, sd * 5 + 7, p);
                }
            }
            if (k4 > 0.0f) {                              /* AGE: a finer net across each cell, reaching across */
                float fa = 0.16f + 0.18f * k4, ax = 0.5f * (x + x1), ay = 0.5f * (y + y1), bx = 0.5f * (x2 + x3), by = 0.5f * (y2 + y3);
                float cx = 0.5f * (x + x2), cy = 0.5f * (y + y2), dx = 0.5f * (x1 + x3), dy = 0.5f * (y1 + y3);
                float mx = 0.5f * (ax + bx), my = 0.5f * (ay + by);
                vw_edge(mx + (ax - mx) * k4, my + (ay - my) * k4, mx + (bx - mx) * k4, my + (by - my) * k4, fa, sd * 5 + 4, p);
                vw_edge(mx + (cx - mx) * k4, my + (cy - my) * k4, mx + (dx - mx) * k4, my + (dy - my) * k4, fa, sd * 5 + 5, p);
            }
        }
    for (i = -R; i <= R; i++)                             /* the lattice points, and AGE's shapes round them */
        for (j = -R; j <= R; j++) {
            float x, y, w = 0.0f, mg = sp * 0.36f + 3.0f, ox, oy;   /* (the reach: the second shape's, its line) */
            VW_NODE(i, j, x, y);
            if (!vw_keep[i + R][j + R] || x < -mg || x > 240.0f + mg || y < (float)y0 - mg || y > (float)(y0 + hb) + mg)
                continue;
            if (!vw_base) {
                w = vw_wave(x, y);
                if (w < 0.03f)
                    continue;
                w = w > 1.0f ? 1.0f : w;
                vw_disp(x, y, &ox, &oy);                  /* (pushed, as the cache under it) */
                x += ox;
                y += oy;
            }
            g_disc(x, y, 1.4f + 1.5f * w, 0.47f + 0.53f * w);   /* (in the lines' colour at rest: the gem's other
                                                                  * colours kept for the music; 0.62 until 2026-11-25) */
            if (k2 > 0.0f)                                /* AGE's shapes: the gem's own (vw_motif) */
                vw_motif(vw_bgem, x, y, sp * 0.22f, rot + (z == CR_TRICLINIC || z == CR_AMORPHOUS ? vw_hash(i, j) : 0.0f),
                         k2, vw_base ? k5 : 0.0f, 0.58f + 0.4f * w);
        }
#undef VW_NODE
    g_origin(0.0f, 0.0f);
}

/* the ink of rows y .. y+h-1, x .. x+w-1 kept k/256: a panel the lattice shows through, darker */
static void vw_dim(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t k)
{
    int32_t r, i, ya = y - vw_y0, yb = ya + h;
    ya = ya < 0 ? 0 : ya;
    yb = yb > vw_hb ? vw_hb : yb;
    x = x < 0 ? 0 : x;
    w = x + w > 240 ? 240 - x : w;
    for (r = ya; r < yb; r++) {
        uint8_t *d = vw_ink + r * 240 + x;
        for (i = 0; i < w; i++)
            d[i] = (uint8_t)((d[i] * k) >> 8);
    }
}

/* a rounded rectangle's outline in ink, anti-aliased (corners of radius r) */
static void vw_rrect(float x, float y, float w, float h, float r, float a)
{
    g_line(x + r, y, x + w - r, y, 1.0f, a);
    g_line(x + r, y + h, x + w - r, y + h, 1.0f, a);
    g_line(x, y + r, x, y + h - r, 1.0f, a);
    g_line(x + w, y + r, x + w, y + h - r, 1.0f, a);
    g_arc(x + r, y + r, r, 0.5f, 0.75f, 1.0f, a);
    g_arc(x + w - r, y + r, r, 0.75f, 1.0f, 1.0f, a);
    g_arc(x + w - r, y + h - r, r, 0.0f, 0.25f, 1.0f, a);
    g_arc(x + r, y + h - r, r, 0.25f, 0.5f, 1.0f, a);
}

/* a big word in h1's stroke font, fitted to w: cap height 9 down to 7, then squeezed (to 0.68 wide); still too long,
 * two lines at its space nearest the middle (cap 6.5, squeezed as needed); no space, smaller (to 5) */
static float vw_fit(const char *s, float w, float z, float zmin)   /* (sets g_text_sx; the cap height) */
{
    g_text_sx = 1.0f;
    while (z > zmin && g_text_w(s, z) > w)
        z -= 0.5f;
    while (g_text_sx > 0.69f && g_text_w(s, z) > w)
        g_text_sx -= 0.04f;
    return z;
}
static void vw_word(float x, float y, float w, const char *s, float a)
{
    float z = vw_fit(s, w, 9.0f, 7.0f);
    char l1[32];
    const char *l2;
    uint32_t n = 0, i, cut = 0;
    while (s[n])
        n++;
    for (i = 1; i + 1 < n; i++)                           /* the space nearest the middle */
        if (s[i] == ' ' && (!cut || (i > n / 2 ? i - n / 2 : n / 2 - i) < (cut > n / 2 ? cut - n / 2 : n / 2 - cut)))
            cut = i;
    if (g_text_w(s, z) > w && (!cut || cut >= sizeof l1))
        while (z > 5.0f && g_text_w(s, z) > w)
            z -= 0.5f;
    if (g_text_w(s, z) <= w || !cut || cut >= sizeof l1) {
        g_text(x, y + (9.0f - z) * 0.5f, s, z, 1.25f, a, 0);
        g_text_sx = 1.0f;
        return;
    }
    for (i = 0; i < cut; i++)
        l1[i] = s[i];
    l1[cut] = 0;
    l2 = s + cut + 1;
    z = vw_fit(g_text_w(l1, 6.5f) > g_text_w(l2, 6.5f) ? l1 : l2, w, 6.5f, 5.5f);   /* (the longer line sets both) */
    g_text(x, y - 2.5f, l1, z, 1.2f, a, 0);
    g_text(x, y - 2.5f + z + 2.5f, l2, z, 1.2f, a, 0);
    g_text_sx = 1.0f;
}

/* a card's word (the user, 2026-11-30): one size throughout (the stroke font, cap 11), centred in the card; one too long
 * for it scrolls, a pause at each end (drawn into a strip, clipped to the card's inner width, shown as ink). The cards'
 * rows are marked again while one scrolls (view_anim) */
#define VW_CW_Z 10.5f
#define VW_CW_ROWS 15
static uint32_t vw_page(void);
static uint32_t vw_cw_buf[VW_CW_ROWS * 240 / 4 + 1];
static uint32_t vw_cw_ms;                                  /* (when a scrolling word was last drawn) */
/* the words that scroll (a card's name too long for it): not drawn into the cache (a rebuilt band every 60 ms, the lattice's
 * and the panels' work again, was most of a CRYSTAL page's drawing: the stats build, 2026-12-07: 41 % busy idle, 102 % with the sequencer
 * playing) but kept here and drawn as moving ink in the runs, in a small box of their own (vw_cw_draw) */
static uint32_t vw_page(void);
#define VW_NCW 8u
#define VW_CW_STEP_MS 33u
static struct { float x, y, w, a; char s[24]; uint8_t on, pg; } vw_cwt[VW_NCW];   /* (pg: the page it belongs to) */
static void vw_cw_forget(void) { uint32_t i; for (i = 0; i < VW_NCW; i++) vw_cwt[i].on = 0; }
static void vw_cw_set(float x, float y, float w, const char *s, float a, int on)   /* (the word at this place: kept, or let go) */
{
    uint32_t i, f = VW_NCW;
    for (i = 0; i < VW_NCW; i++) {
        if (vw_cwt[i].on && (int32_t)vw_cwt[i].x == (int32_t)x && (int32_t)vw_cwt[i].y == (int32_t)y) {
            f = i;
            break;
        }
        if (!vw_cwt[i].on && f == VW_NCW)
            f = i;
    }
    if (f == VW_NCW)
        return;
    vw_cwt[f].on = 0;
    if (!on)
        return;
    vw_cwt[f].x = x;
    vw_cwt[f].y = y;
    vw_cwt[f].w = w;
    vw_cwt[f].a = a;
    for (i = 0; i < 23u && s[i]; i++)
        vw_cwt[f].s[i] = s[i];
    vw_cwt[f].s[i] = 0;
    vw_cwt[f].on = 1;
    vw_cwt[f].pg = (uint8_t)vw_page();
}
static void vw_cardword(float x, float y, float w, const char *s, float a)
{
    float tw;
    int32_t top = (int32_t)y - 2, r, c, c0 = (int32_t)(x + 0.5f), c1 = (int32_t)(x + w + 0.5f);
    uint32_t ms = plat_ms(), hold = 700u, span;
    float off, cyc;
    g_text_sx = 1.0f;
    tw = g_text_w(s, VW_CW_Z);
    while (g_text_sx > 0.81f && tw > w) {                 /* (squeezed a little first, to 0.8) */
        g_text_sx -= 0.04f;
        tw = g_text_w(s, VW_CW_Z);
    }
    if (tw <= w) {
        if (vw_base)
            vw_cw_set(x, y, w, s, a, 0);
        g_text(x + (w - tw) * 0.5f, y, s, VW_CW_Z, 1.25f, a, 0);
        g_text_sx = 1.0f;
        return;
    }
    if (vw_base) {                                        /* (building the cache: the word kept to be drawn in each run, none in it) */
        vw_cw_set(x, y, w, s, a, 1);
        g_text_sx = 1.0f;
        return;
    }
    cyc = tw + 14.0f;                                     /* (the word again behind it, a gap between) */
    span = hold + (uint32_t)(cyc * 36.0f);                /* 28 px a second */
    {
        uint32_t ph = ms % span;
        off = ph < hold ? 0.0f : (float)(ph - hold) * (1.0f / 36.0f);
    }
    g_target(vw_cw_buf);                                  /* the strip, cleared; the word drawn into it */
    g_fb_rows = VW_CW_ROWS;
    g_clear();
    g_origin(0.0f, (float)-top);
    g_text(x - off, y, s, VW_CW_Z, 1.25f, a, 0);
    g_text(x - off + cyc, y, s, VW_CW_Z, 1.25f, a, 0);
    g_text_sx = 1.0f;
    g_origin(0.0f, (float)-vw_y0);                        /* back to the ink */
    g_target((uint32_t *)(void *)vw_ink);
    g_fb_rows = (int)vw_hb;
    for (r = 0; r < VW_CW_ROWS; r++) {                    /* the strip's columns of the card, over the ink (the larger) */
        int32_t yy = top + r - vw_y0;
        const uint8_t *src = (const uint8_t *)(const void *)vw_cw_buf + r * 240;
        uint8_t *dst;
        if (yy < 0 || yy >= vw_hb)
            continue;
        dst = vw_ink + yy * 240;
        for (c = c0 < 0 ? 0 : c0; c < c1 && c < 240; c++)
            if (src[c] > dst[c])
                dst[c] = src[c];
    }
}

/* the kept words, drawn into a run's ink where its rows and columns reach one */
static void vw_cw_draw(void)
{
    uint32_t i;
    for (i = 0; i < VW_NCW; i++) {
        const int32_t top = (int32_t)vw_cwt[i].y - 2, c0 = (int32_t)(vw_cwt[i].x + 0.5f), c1 = (int32_t)(vw_cwt[i].x + vw_cwt[i].w + 0.5f);
        if (!vw_cwt[i].on || vw_cwt[i].pg != vw_page() || top >= vw_y0 + vw_hb || top + VW_CW_ROWS <= vw_y0 || c0 >= vw_cx1 || c1 <= vw_cx0)
            continue;
        vw_cardword(vw_cwt[i].x, vw_cwt[i].y, vw_cwt[i].w, vw_cwt[i].s, vw_cwt[i].a);
    }
}

/* a card's place: K1..K4 in one row, as the knobs */
static void vw_card_at(uint32_t pg, uint32_t k, int32_t *x, int32_t *y, int32_t *w, int32_t *h)
{
    (void)pg;
    *x = 4 + (int32_t)k * 58;
    *y = VW_CARDS;
    *w = VW_CARD_W;
    *h = VW_CARD_H;
}

/* a card's header, its name alone (the user, 2026-11-30: no K1..K4), centred in the card, one size throughout (FONT_XS) */
static void vw_klabel(int32_t x, int32_t y, uint32_t k, const char *name, uint16_t col)
{
    int32_t tw = text_w(&FONT_XS, name);
    (void)k;
    cv_text(x + (VW_CARD_W - tw) / 2, y, &FONT_XS, name, col);
}

/* ------------------------------------------------------------------------------------------- PRESETS --- */
/* The PRESETS page (§9.4): the lattice behind as on CRYSTAL, the head (the gem, PRESETS, the filter and sort, the place
 * in the list), seven rows of the list round the track's own preset (NAME, TYPE, ENGINE; the engines parted by a
 * line when sorted by engine; a bar for where the window is), four cards in a row: K1 TYPE, K2 ENGINE, K3 LETTER,
 * K4 SORT */
#define PR_ROW0 62                                   /* the list's first row */
#define PR_RH 17                                     /* a row's height */
#define PR_NROW PR_WIN                               /* rows shown, the cursor the top one (the user, 2026-12-08) */
#define PR_CARDS VW_CARDS                            /* the cards' row */
/* (2026-11-23, the user: the lattice behind every page) which page the lattice carries */
enum { PG_CRYSTAL, PG_TRACKS, PG_MIXER, PG_PRESETS, PG_SCALE, PG_ARP,
       PG_PROJECT, PG_ARRANGE, PG_TRIM, PG_LAYER, PG_ASK, PG_EDIT, PG_HLAYER, PG_STEP, PG_NOTE, PG_SPICE, PG_IDEA, PG_SLAYER,
       PG_GLO, PG_ASSIST, PG_BEND };
static uint32_t vw_page(void)
{
    if (ui.ask)
        return PG_ASK;
    if (ui.layer)
        return PG_LAYER;
    if (ui.hlayer)
        return PG_HLAYER;
    if (sq_ui.layer)
        return PG_SLAYER;
    if (ui.sec == S_SEQ)
        return PG_STEP + ui.page[S_SEQ] % NSEQP;
    if (ED_SEC(ui.sec))
        return PG_EDIT;
    if (ui.sec == S_SCL)
        return ui.page[S_SCL] >= 1u ? PG_BEND : PG_SCALE;
    if (ui.sec == S_GLO)
        return PG_GLO;
    if (ui.sec == S_ARP)
        return PG_ARP;
    if (ui.sec == S_SONG)
        return PG_PROJECT + ui.page[S_SONG] % NSONGP;
    switch (ui.page[S_HOME]) {
    case P_TRACKS: return PG_TRACKS;
    case P_MIXER: return PG_MIXER;
    case P_ASSIST: return PG_ASSIST;
    case P_PRESETS: return PG_PRESETS;
    default: return PG_CRYSTAL;
    }
}
static int vw_seq_page(uint32_t pg) { return pg >= PG_STEP && pg <= PG_IDEA; }
static int vw_cards_page(uint32_t pg) { return pg <= PG_MIXER || pg == PG_BEND || (pg >= PG_SCALE && pg <= PG_TRIM && pg != PG_ARP) || vw_seq_page(pg); }
static int vw_song_page(uint32_t pg) { return pg >= PG_PROJECT && pg <= PG_TRIM; }
static int vw_open_page(uint32_t pg) { return vw_cards_page(pg) && pg != PG_BEND && pg != PG_TRACKS && pg != PG_MIXER && !vw_seq_page(pg); }   /* the open
                                                                                    * band shows the lattice */
static int vw_pr_mode(void) { return vw_page() == PG_PRESETS; }
static void vw_role_sym(int32_t x, int32_t y, uint32_t role, uint16_t col);
static uint16_t vw_mix(uint16_t a, uint16_t b, uint32_t k);

static void vw_pr_card_word(uint32_t tr, uint32_t k, char *w, uint32_t at)
{
    uint16_t me = pr_list[at];
    const int none = pr_type == PR_USER && !(me & PR_UBIT);      /* (USER with no user sound: nothing to name) */
    w[0] = 0;
    if (k == 0u)
        text_cat(w, pr_type ? pr_tname(pr_type) : "ALL");
    else if (k == 1u)
        text_cat(w, none ? "-" : synth_engine_name(pr_eng(me)));
    else if (k == 2u) {
        w[0] = none ? '-' : pr_name(me)[0];
        w[1] = 0;
    } else if (pr_type == PR_USER) {                      /* K4 ACTION (REPLACE names the slot it would replace) */
        text_cat(w, pr_act == 1u ? "SAVE NEW" : pr_act == 2u ? "REPLACE" : pr_act == 3u ? "DELETE" : "OFF");
    } else
        text_cat(w, PS_SORT_N[pr_sort % PS_NSORT]);
    (void)tr;
}

static uint32_t pr_count_user(void) { return up_n(); }
static void vw_pr_panels(uint32_t tr)
{
    uint32_t k, at, rank, n;
    int32_t r;
    char w[24];
    pr_sync(tr);
    if (pr_built != pr_sort)                              /* (the list is being sorted: its rows when it is) */
        return;
    at = pr_at(tr);
    n = pr_count(at, &rank);
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    vw_dim(0, VW_HEAD, 240, PR_CARDS - VW_HEAD - 2, 52u);  /* the list: the lattice dim behind it */
    for (r = 0; r < (int32_t)PR_NROW; r++) {
        int32_t i = pr_row(at, (uint32_t)r);
        float y = (float)(PR_ROW0 + r * PR_RH);
        if (i < 0 || (pr_type == PR_USER && !pr_count_user()))
            continue;
        if (r == 0) {                                    /* the track's own: lifted, outlined */
            vw_dim(4, (int32_t)y - 1, 230, PR_RH, 330u);
            vw_rrect(4.5f, y - 1.5f, 228.0f, (float)PR_RH, 4.0f, 0.62f);
        }
    }
    if (n > 1u) {                                         /* where the window is in the list */
        float y0 = (float)PR_ROW0, h = (float)(PR_NROW * PR_RH) - 4.0f, f = (float)rank / (float)(n - 1u);
        g_line(236.5f, y0, 236.5f, y0 + h, 1.0f, 0.18f);
        g_line(236.5f, y0 + f * (h - 12.0f), 236.5f, y0 + f * (h - 12.0f) + 12.0f, 1.6f, 0.7f);
    }
    for (k = 0; k < 4u; k++) {                            /* K1..K4: a card each, in a row */
        float cx = 4.5f + (float)k * 58.0f, cy = (float)PR_CARDS + 0.5f;
        if (!vw_in((int32_t)cy, VW_CARD_H + 1))
            continue;
        vw_dim((int32_t)cx, (int32_t)cy, VW_CARD_W, VW_CARD_H, 70u);
        vw_rrect(cx, cy, VW_CARD_W - 1.0f, VW_CARD_H - 1.0f, 4.0f, 0.36f);
        vw_pr_card_word(tr, k, w, at);
        vw_cardword(cx + 4.0f, cy + 19.0f, (float)VW_CARD_W - 9.0f, w, 0.97f);
    }
    if (vw_in(VW_TABS, VW_TABS_H))
        vw_dim(0, VW_TABS, 240, VW_TABS_H, 40u);
    g_origin(0.0f, 0.0f);
}

static void vw_pr_over(uint32_t tr)
{
    static const char *const KN[4] = {"TYPE", "ENGINE", "LETTER", "SORT"};
    const cr_crystal_t *c = CRYSTAL(tr);
    uint32_t k, at, rank, n;
    int user;
    int32_t r;
    pr_sync(tr);
    rank = 0;
    n = 0;
    at = 0;
    if (pr_built == pr_sort) {                            /* (else the list is being sorted a step a frame: the head as ever, SORTING for the rows) */
        at = pr_at(tr);
        n = pr_count(at, &rank);
    }
    user = pr_type == PR_USER;
    char t[40], s[16];
    if (vw_in(0, VW_HEAD - VW_TABS_H)) {                  /* its own head (the user, 2026-11-30: a settings page may): the
                                                           * title, the filter and sort, the place in the list */
        char m[12];
        t[0] = 0;
        int_text(n ? (int32_t)rank + 1 : 0, t);
        cv_text(234 - text_w(&FONT_M, t), 1, &FONT_M, t, C_WHITE);
        int_text((int32_t)n, m);
        s[0] = 0;
        text_cat(s, "OF ");
        text_cat(s, m);
        cv_text(234 - text_w(&FONT_T, s), 27, &FONT_T, s, RGB(185, 195, 235));
        cv_text(VW_HX, 4, &FONT_B, "PRESETS", c->hi);
        t[0] = 0;
        if (user) {                                       /* (the bytes left of the bank's room, DESIGN §9.4.1) */
            char b[12];
            int_text((int32_t)up_free(), b);
            text_cat(t, "USER SOUNDS  ");
            text_cat(t, b);
            text_cat(t, " B LEFT");
        } else {
            text_cat(t, pr_type ? pr_tname(pr_type) : "ALL TYPES");
            text_cat(t, "  BY ");
            text_cat(t, PS_SORT_N[pr_sort % PS_NSORT]);
        }
        cv_text(VW_HX, 26, &FONT_XS, t, RGB(150, 160, 210));
    }
    for (r = 0; r < (int32_t)PR_NROW; r++) {              /* the rows: NAME, TYPE, ENGINE */
        int32_t i = pr_built == pr_sort ? pr_row(at, (uint32_t)r) : -1, y = PR_ROW0 + r * PR_RH, me = r == 0;
        uint16_t e;
        const char *en;
        if (pr_built != pr_sort) {
            if (r == 3 && vw_in(y, PR_RH))
                cv_text(11, y + 1, &FONT_S, "SORTING...", RGB(150, 160, 210));
            continue;
        }
        if (i < 0 || !vw_in(y, PR_RH) || (user && !n))
            continue;
        e = pr_list[i];
        cv_text(11, y + 1, me ? &FONT_B : &FONT_S, pr_name(e), me ? c->hi : RGB(220, 225, 245));
        if (e & PR_UBIT) {                                /* a user sound: "U4+7" (slot 4, seven edits) where the type goes */
            char u[16], b[8];
            u[0] = 'U';
            u[1] = 0;
            int_text((int32_t)(e & 0xFFu), b);
            text_cat(u, b);
            if (up_edits(e & 0xFFu)) {
                text_cat(u, "+");
                int_text((int32_t)up_edits(e & 0xFFu), b);
                text_cat(u, b);
            }
            cv_text(150, y + 4, &FONT_T, u, me ? c->hi : c->main);
        } else {
            cv_text(150, y + 4, &FONT_T, PT_ABBR[pr_ty(e) % SYN_NTYPES], me ? c->hi : c->main);
        }
        en = synth_engine_name(pr_eng(e));
        cv_text(228 - text_w(&FONT_T, en), y + 4, &FONT_T, en, me ? C_WHITE : RGB(130, 145, 200));
    }
    for (k = 0; k < 4u; k++) {                            /* the cards' small words (their big ones are ink) */
        int32_t cx = 4 + (int32_t)k * 58, cy = PR_CARDS;
        if (vw_in(cy, 18))
            vw_klabel(cx, cy + 2, k, k == 3u && user ? "ACTION" : KN[k], c->main);
    }
    if (user && !n && vw_in(PR_ROW0 + 3 * PR_RH, PR_RH * 2)) {        /* (no user sound yet) */
        cv_text(11, PR_ROW0 + 3 * PR_RH + 1, &FONT_S, "NO USER SOUNDS YET", RGB(150, 160, 210));
        cv_text(11, PR_ROW0 + 4 * PR_RH + 2, &FONT_T, "K4 ACTION: SAVE NEW, THEN OCT+", RGB(130, 145, 200));
    }
}

/* ------------------------------------------------------------------------ rows of cards: EDIT ENV LFO, GLO --- */
/* (the user, 2026-11-29; EDIT ENV LFO §9.1 the user's, 2026-11-25) the lattice dim behind; rows of four cards, three
 * shown, each card as the page bar's (its label "K2 RATIO", its word, a bar): a row's name and its place ("3/8") over
 * it; the lit row bright (K1..K4 turn it; SELECT moves it, the rows scrolling to keep it second where they can); an
 * edit (EDIT ENV LFO) its label in the gem's colour and a mark */
/* FX held (DESIGN.md §1.5.4): K3 K4's cards, on any page of cards or rows, AGE's and IMPURITY's effect and amount */
static int vw_fx_card(uint32_t tr, uint32_t k, const char **name, char *w, int32_t *bar)
{
    static const char *const N[CR_NK] = {"AGE", "IMPURITY"};
    if (k < 2u || !fx_held())
        return 0;
    *name = N[(k - 2u) % CR_NK];
    w[0] = 0;
    text_cat(w, ctl_word(tr, k));
    *bar = set.ctl[tr][(k - 1u) % CR_NCTL];          /* (K2..K4 are ctl[0..2]) */
    return 1;
}

/* EDIT ENV LFO: the sound's own pages (the user's redesign, 2026-12-08). SELECT turns the page; K1 scrolls its columns; K2 K3 K4 are
 * the three lit ones, big cards under a summary row of nine boxes (the lit three centred, outlined: each its tag and how far its
 * value is along its range). The band under the head names the page */
#define ES_Y 32                                          /* the summary row: its boxes' top, height */
#define ES_H 38
#define ES_P 26                                          /* .. up to nine boxes, 26 apart, the row centred; the lit three moves along it */
#define EC_Y 92                                          /* the lit cards */
#define EC_H 128
#define EC_W 74
static float vw_ed_norm(uint32_t tr, uint32_t ix)
{
    float v;
    if (ix >= GE_IX) {
        uint32_t f = ix - GE_IX, mx = f == GS_MODE ? GM_N - 1u : f == GS_DIV ? GT_DIVS - 1u : GT_HUM_MAX;
        return mx ? (float)set.gtr[tr][f] / (float)mx : 0.0f;
    }
    v = synth_edit_norm(tr, ix);
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}
/* the strip is drawn each frame over the cache (the cache holds only the dimmed lattice behind it: a slide is only these rows
 * drawn again, not a sweep of the cache): ed_pos the column at the first lit card, gliding to the one K1 chose */
static float ed_pos;
static uint32_t ed_pos_key, ed_seen, ed_tick_ms;
static __attribute__((noinline)) void vw_ed_panels(uint32_t tr)
{
    (void)tr;
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    vw_dim(0, VW_HEAD, 240, 240 - VW_HEAD, 52u);          /* the lattice dim behind the strip */
    vw_dim(0, ES_Y - 3, 240, 240 - ES_Y + 3, 70u);        /* .. darker where the boxes and cards are */
    g_origin(0.0f, 0.0f);
}
static void vw_ed_tag(const char *l, char *t)             /* a column's tag in the summary row: 3 characters */
{
    uint32_t n = 0, i = 0, d = 0, len = 0;
    char b[24];
    while (l && l[i] && len < 23u) {
        if (l[i] != ' ')
            b[len++] = l[i];
        i++;
    }
    b[len] = 0;
    for (i = 0; i < len; i++)                              /* (X>Y: the first letter, '>', the one after it) */
        if (b[i] == '>' && i && i + 1u < len) {
            t[0] = b[0], t[1] = '>', t[2] = b[i + 1u], t[3] = 0;
            return;
        }
    while (len > d && d < 2u && b[len - 1u - d] >= '0' && b[len - 1u - d] <= '9')   /* (a number at the end is kept: SLOT 1, OP 2) */
        d++;
    for (i = 0; i + d < len && n + d < 3u; i++)
        t[n++] = b[i];
    for (i = len - d; i < len; i++)
        t[n++] = b[i];
    t[n] = 0;
}
static void vw_ed_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t col)   /* an outline, its corners cut */
{
    cv_rect(x + 1, y, w - 2, 1, col);
    cv_rect(x + 1, y + h - 1, w - 2, 1, col);
    cv_rect(x, y + 1, 1, h - 2, col);
    cv_rect(x + w - 1, y + 1, 1, h - 2, col);
}
static void vw_ed_meter(int32_t x, int32_t y, int32_t w, float v, uint16_t on, uint16_t off)
{
    int32_t f = (int32_t)(v * (float)w + 0.5f);
    cv_rect(x, y, w, 3, off);
    if (f > 0)
        cv_rect(x, y, f, 3, on);
}
static float vw_ed_start(uint32_t n)                      /* the first box of the summary row (a fraction while it slides): 0 until the lit three reach its middle, then it follows them, to the end */
{
    float s = ed_pos - 3.0f, mx = n > 9u ? (float)(n - 9u) : 0.0f;
    return s < 0.0f ? 0.0f : s > mx ? mx : s;
}
/* a row's name on the grids' left strip: the spaces left out ("ENV 1" is ENV1), cut to fit the 30 px, the lit row bright */
static void vw_rowname(const char *nm, int32_t my, uint16_t col)
{
    char t[12];
    uint32_t n = 0;
    for (; *nm && n < 10u; nm++)
        if (*nm != ' ')
            t[n++] = *nm;
    t[n] = 0;
    while (n > 1u && text_w(&FONT_T, t) > 30) {
        t[--n] = 0;
    }
    cv_text(1, my - 6, &FONT_T, t, col);
}
#define GX0 32                                          /* GLO, ARP and ALLOY's SLOTS: the cards' first x, the pitch, the width (the row's name or number is on the left) */
#define GPT 52
#define VW_GW 50
#define GTY 21                                          /* EDIT ENV LFO: the page tabs along the top, their y (13 high); the cards' rows from GYE, four columns across the screen */
#define GYE 42
#define TX0 4
#define TPT 59
#define TW 55
/* a card of the grids: x, the strip's y (the card 13 below, 34 high, 50 wide), the setting (SYN_EDIT_NONE: crossed out corner to corner), its label over it, lit, a red card (a processor with no source), the value's colour */
static __attribute__((noinline)) void vw_gcard(uint32_t tr, int32_t x, int32_t y, int32_t w, uint32_t ix, const char *txt, const char *l, int lit, uint32_t dead, uint16_t vcol)
{
    static const felucca_font_t *const BIG[3] = {&FONT_M, &FONT_B, &FONT_T};
    const cr_crystal_t *c = CRYSTAL(tr);
    const int32_t ch = 34, cy = y + 13;
    char t[40];
    uint32_t f;
    if (ix == SYN_EDIT_NONE && !txt) {
        int32_t i;
        vw_ed_box(x, cy, w, ch, RGB(50, 54, 80));
        for (i = 2; i < w - 3; i += 2) {
            cv_rect(x + i, cy + 2 + i * (ch - 6) / (w - 4), 2, 1, RGB(50, 54, 80));
            cv_rect(x + w - 2 - i, cy + 2 + i * (ch - 6) / (w - 4), 2, 1, RGB(50, 54, 80));
        }
        return;
    }
    if (txt) {                                        /* (GLO's: the word as it is) */
        t[0] = 0;
        text_cat(t, txt);
    } else {
        ge_text(tr, ix, t);
    }
    if (dead)
        cv_rect(x + 1, cy + 1, w - 2, ch - 2, RGB(58, 22, 30));
    vw_ed_box(x, cy, w, ch, lit ? c->hi : dead ? RGB(225, 70, 80) : RGB(60, 66, 100));
    if (lit)
        vw_ed_box(x + 1, cy + 1, w - 2, ch - 2, c->hi);
    cv_text(x + (w - text_w(&FONT_T, l ? l : "")) / 2, y, &FONT_T, l ? l : "", lit ? c->hi : RGB(110, 120, 170));
    for (f = 0; f < 2u && text_w(BIG[f], t) > w - 4; f++)
        ;
    cv_text(x + (w - text_w(BIG[f], t)) / 2, cy + ch / 2 - (int32_t)BIG[f]->h / 2, BIG[f], t, vcol);
}
/* ALLOY's SLOTS grid (docs/ALLOY-SLOTS-PAGE-SPEC.md): four slots of 48 px, each a label strip over four cells; the slot number and the A / B lanes on the left, a processor with no source before it on its bus in red,
 * a setting the slot has no use for crossed out */
static void vw_tabs(uint32_t tr, uint32_t pg);
static __attribute__((noinline)) void vw_sl_grid(uint32_t tr)
{
    static const uint16_t LANE[2] = {RGB(60, 90, 170), RGB(170, 110, 50)}, BUS[2] = {RGB(130, 150, 230), RGB(255, 170, 80)};
    const cr_crystal_t *c = CRYSTAL(tr);
    uint32_t r, k, b, lo[2] = {8, 8}, hi[2] = {0, 0}, inf[8];
    for (r = 0; r < 8u; r++) {
        inf[r] = synth_edit_slotinfo(tr, r);
        if (inf[r] & 3u) {
            b = inf[r] >> 2 & 1u;
            lo[b] = r < lo[b] ? r : lo[b];
            hi[b] = r;
        }
    }
    for (r = 0; r < 4u; r++) {
        const uint32_t s = (uint32_t)ui.sl_t + r, kind = inf[s] & 3u, dead = inf[s] >> 5 & 1u;
        const int32_t y = GYE + (int32_t)r * 48, cy = y + 13, ch = 34, my = cy + ch / 2;
        char nb[4];
        int_text((int32_t)s + 1, nb);
        cv_text(1, my - 8, &FONT_B, nb, s == ui.sl_r ? c->hi : RGB(110, 120, 170));
        for (b = 0; b < 2u; b++) {
            const int32_t lx = 20 + 9 * (int32_t)b;
            if (lo[b] <= s && s <= hi[b] && lo[b] != hi[b]) {
                const int32_t top = s == lo[b] ? my : y, bot = s == hi[b] ? my : y + 48;
                cv_rect(lx, top, 2, bot - top, LANE[b]);
            }
            if (kind && (inf[s] >> 2 & 1u) == b) {
                if (kind == 1u) {
                    cv_rect(lx - 3, my - 1, 8, 3, RGB(110, 230, 140));
                    cv_rect(lx - 1, my - 3, 4, 7, RGB(110, 230, 140));
                } else {
                    cv_rect(lx - 4, my - 3, 10, 7, RGB(255, 226, 122));
                }
            }
        }
        for (k = 0; k < 4u; k++) {
            const uint32_t col = (uint32_t)ui.sl_f + k;
            const int32_t x = GX0 + (int32_t)k * GPT;
            const int lit = s == ui.sl_r && col == ui.sl_c;
            const char *l = 0;
            const uint32_t ix = synth_edit_slotcell(tr, s, col, &l);
            vw_gcard(tr, x, y, VW_GW, ix, 0, l, lit, dead,
                     col == 0u ? (kind == 1u ? RGB(110, 230, 140) : kind == 2u ? RGB(255, 226, 122) : RGB(120, 128, 170)) : col == 1u ? BUS[inf[s] >> 2 & 1u] : C_WHITE);
        }
    }
    vw_tabs(tr, SYN_EP_SOUND);
}
/* the page TABS along the top: four names, each over a column of cards, the lit one filled; a small arrow in the first or last where more are hidden, and, with more than four, a bar under them with a thumb the window's size and place */
static void vw_tabs(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    uint16_t f[GR_MAX];
    const uint32_t n = gr_scan(tr, pg, f), cur = gr_cur(tr, f, n, ed_page(tr, pg)), top = gr_win(pg, cur, n);
    uint32_t r;
    for (r = 0; r < 4u && top + r < n; r++) {
        const uint32_t g = top + r, me = g == cur;
        const int32_t x = TX0 + (int32_t)r * TPT;
        const char *nm = gr_name(tr, pg, f[g]);
        const uint16_t col = me ? C_BLACK : RGB(120, 130, 180);
        char t[12];
        uint32_t k = 0;
        if (me)
            cv_rect(x, GTY, TW, 13, c->hi);
        else
            vw_ed_box(x, GTY, TW, 13, RGB(60, 66, 100));
        for (; nm[k] && k < 10u; k++)
            t[k] = nm[k];
        t[k] = 0;
        while (k > 1u && text_w(&FONT_T, t) > TW - 14)
            t[--k] = 0;
        cv_text(x + (TW - text_w(&FONT_T, t)) / 2, GTY + 6 - (int32_t)FONT_T.h / 2, &FONT_T, t, col);
        if ((r == 0u && top > 0u) || (r == 3u && top + 4u < n)) {
            const int32_t d = r == 0u ? 1 : -1, ax = r == 0u ? x + 3 : x + TW - 4;
            for (k = 0; k < 3u; k++)
                cv_rect(ax + d * (int32_t)k, GTY + 6 - (int32_t)k, 1, 1 + 2 * (int32_t)k, col);
        }
    }
    if (n > 4u) {
        const int32_t tw = 4 * TPT - 4, th = tw * 4 / (int32_t)n, tx = TX0 + (tw - th) * (int32_t)top / (int32_t)(n - 4u);
        cv_rect(TX0, GTY + 15, tw, 2, RGB(30, 34, 56));
        cv_rect(tx, GTY + 15, th, 2, c->hi);
    }
}
/* ALLOY's other pages as the same grid: the page group's rows four at a time, each a label strip over its cells; the row number on the left (pink if lit); a cell the row has not is crossed out */
static __attribute__((noinline)) void vw_gd_grid(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    const uint32_t cur = ed_page(tr, pg);
    uint32_t r0, r1, r, k;
    gd_range(tr, pg, &r0, &r1);
    vw_tabs(tr, pg);
    for (r = 0; r < 4u && r0 + ui.gd_t[pg] + r < r1; r++) {
        const uint32_t pi = r0 + ui.gd_t[pg] + r, n = ge_cols(tr, pg, pi), me = pi == cur;
        const int32_t y = GYE + (int32_t)r * 48;
        uint16_t cix[4];
        const char *clab[4];
        if (n > 4u)
            continue;
        ge_cols_at(tr, pg, pi, 0, 4, cix, clab);
        for (k = 0; k < 4u; k++) {
            vw_gcard(tr, TX0 + (int32_t)k * TPT, y, TW, k < n ? cix[k] : SYN_EDIT_NONE, 0, clab[k], me && k == ui.gd_c, 0, me ? C_WHITE : RGB(160, 168, 210));
        }
    }
    if (synth_edit_on_random(tr, pg, cur)) {              /* (2026-12-16) RANDOM: what the roll made, under its rows, and the keys */
        char t[48];
        uint32_t l;
        const int32_t y0 = GYE + (int32_t)(r1 - r0 < 4u ? r1 - r0 : 4u) * 48 + 2;
        for (l = 0; l < 4u; l++) {
            synth_edit_roll_text(tr, l, t, sizeof t);
            cv_text(TX0, y0 + (int32_t)l * 12, &FONT_T, t, l == 3u ? RGB(150, 200, 255) : C_WHITE);
        }
    }
}
static __attribute__((noinline)) void vw_ed_over(uint32_t tr)
{
    static const char *const TITLE[SYN_NEP] = {"SOUND", "ENV", "LFO"};
    static const felucca_font_t *const BIG[4] = {&FONT_L, &FONT_M, &FONT_B, &FONT_T};
    const cr_crystal_t *c = CRYSTAL(tr);
    uint32_t pg = ui.sec - S_EDIT, ne = synth_edit_count(tr), p = ed_page(tr, pg), n = ge_cols(tr, pg, p), c0 = ed_col(tr, pg), ix;
    const uint32_t lit4 = ED_LIT(tr, pg);                 /* (3, or 4 on a page of four: K1..K4) */
    float st = vw_ed_start(n);
    int32_t x, j, cf = (int32_t)st - 1 < 0 ? 0 : (int32_t)st - 1, cn = (int32_t)n - cf < 0 ? 0 : (int32_t)n - cf > 16 ? 16 : (int32_t)n - cf;
    int32_t x0 = (240 - (n > 9u ? 9 : (int32_t)n) * ES_P) / 2;
    uint16_t cix[16];                                     /* (the columns in reach, found in one pass: both rows ask for them) */
    const char *clab[16], *l;
    char t[40];
    if (vw_in(0, VW_HEAD - VW_TABS_H)) {                  /* the head: the title, the engine, the sound, the edits; HOME's page band under them */
        const char *pn = synth_preset_name(INST(tr)->engine, set.preset[tr]);
        int32_t ex = 234, px, pw;
        const felucca_font_t *pf = &FONT_XS;
        char sn[24];
        uint32_t k = 0;
        t[0] = 0;
        if (ne) {
            int_text((int32_t)ne, t);
            text_cat(t, ne == 1u ? " EDIT" : " EDITS");
            ex -= text_w(&FONT_T, t);
            cv_text(ex, 5, &FONT_T, t, c->hi);
            ex -= 8;
        }
        if (sl_on(tr)) {                                  /* (ALLOY's SLOTS: what is left of the part's 24 units, red at none; the voices playing) */
            const int32_t lf = synth_edit_left(tr);
            char lt[16];
            lt[0] = 0;
            text_cat(lt, "LEFT ");
            int_text(lf, lt + 5);
            ex -= text_w(&FONT_T, lt);
            cv_text(ex, 5, &FONT_T, lt, lf <= 0 ? RGB(225, 70, 80) : lf < 6 ? RGB(255, 226, 122) : RGB(150, 160, 210));
            ex -= 8;
        }
        x = cv_text(8, 2, &FONT_B, TITLE[pg], c->hi) + 8;
        if (pg == SYN_EP_SOUND)
            x = cv_text(x, 5, &FONT_T, INST(tr)->name, RGB(150, 160, 210)) + 8;
        px = ex - x;
        sn[0] = 0;
        while (pn[k] && k < 23u) {                        /* (the sound's name, cut to fit the room between the title and the edits) */
            sn[k] = pn[k];
            sn[k + 1u] = 0;
            if (text_w(pf, sn) > px && pf == &FONT_XS)
                pf = &FONT_T;
            if (text_w(pf, sn) > px) {
                sn[k] = 0;
                break;
            }
            k++;
        }
        pw = text_w(pf, sn);
        cv_text(120 - pw / 2 < x ? x : 120 - pw / 2 + pw > ex ? ex - pw : 120 - pw / 2, pf == &FONT_XS ? 3 : 5, pf, sn, C_WHITE);   /* (centred, if the title and edits leave room) */
    }
    if (!vw_in(GTY - 1, 240 - GTY + 1))
        return;
    if (lit4 == 4u) {
        if (sl_on(tr))
            vw_sl_grid(tr);
        else
            gd_fix(tr), vw_gd_grid(tr, pg);
        return;
    }
    if (cn)
        ge_cols_at(tr, pg, p, (uint32_t)cf, (uint32_t)cn, cix, clab);
    for (j = cf; j < cf + cn; j++) {                      /* the summary row: a box for each column (none empty), the row centred; the lit three outlined */
        int32_t bx = x0 + (int32_t)(((float)j - st) * (float)ES_P + 0.5f);
        int lit = j >= (int32_t)c0 && j < (int32_t)(c0 + lit4);
        if (bx < 0 || bx + ES_P - 2 > 240 || (ix = cix[j - cf]) == SYN_EDIT_NONE)   /* (only whole boxes: one half in at an edge looks cut) */
            continue;
        l = clab[j - cf];
        vw_ed_box(bx, ES_Y, ES_P - 2, ES_H, lit ? c->main : RGB(60, 66, 100));
        vw_ed_tag(l, t);
        cv_text(bx + (ES_P - 2 - text_w(&FONT_XS, t)) / 2, ES_Y + 8, &FONT_XS, t, lit ? C_WHITE : RGB(110, 120, 170));
        vw_ed_meter(bx + 3, ES_Y + ES_H - 9, ES_P - 8, vw_ed_norm(tr, ix), lit ? c->hi : RGB(90, 96, 140), RGB(40, 42, 62));
        if (ge_touched(tr, ix))
            cv_rect(bx + ES_P - 8, ES_Y + 3, 3, 3, c->hi);
    }
    {                                                     /* (the lit three, tight round their boxes: it moves with ed_pos) */
        int32_t hx = x0 + (int32_t)((ed_pos - st) * (float)ES_P + 0.5f) - 1, hw = (int32_t)(n < lit4 ? n : lit4) * ES_P + 1;
        cv_rect(hx, ES_Y - 2, hw, 1, c->hi);
        cv_rect(hx, ES_Y + ES_H + 1, hw, 1, c->hi);
        cv_rect(hx, ES_Y - 2, 1, ES_H + 4, c->hi);
        cv_rect(hx + hw - 1, ES_Y - 2, 1, ES_H + 4, c->hi);
    }
    if (n > lit4) {                                       /* the hint under the cards: K1 scrolls the columns, where it is */
        char a[8];
        t[0] = 0;
        int_text((int32_t)c0 + 1, t);
        text_cat(t, "-");
        int_text((int32_t)c0 + 3, a);
        text_cat(t, a);
        text_cat(t, " OF ");
        int_text((int32_t)n, a);
        text_cat(t, a);
        cv_text(120 - text_w(&FONT_XS, "< K1 SCROLL >") / 2 - 38, EC_Y + EC_H + 5, &FONT_XS, "< K1 SCROLL >", c->hi);
        cv_text(234 - text_w(&FONT_XS, t), EC_Y + EC_H + 5, &FONT_XS, t, RGB(130, 145, 200));
    }
    for (j = (int32_t)ed_pos - 1; j < (int32_t)ed_pos + 5; j++) {   /* the cards, sliding the same */
        int32_t cx = (lit4 == 4u ? 3 : 5) + (int32_t)(((float)j - ed_pos) * (lit4 == 4u ? 59.0f : 78.0f) + 0.5f), cw = lit4 == 4u ? 56 : EC_W;
        int lit = j >= (int32_t)c0 && j < (int32_t)(c0 + lit4);
        float v;
        uint32_t f;
        int32_t fb;
        int fxc;
        const char *fxn;
        if (cx + cw <= 12 || cx >= 228 || j < cf || j >= cf + cn || (ix = cix[j - cf]) == SYN_EDIT_NONE)   /* (a sliver at the edge is not drawn) */
            continue;
        l = clab[j - cf];
        ge_text(tr, ix, t);
        v = vw_ed_norm(tr, ix);
        fxc = 0;
        if (lit && vw_fx_card(tr, (uint32_t)(j - (int32_t)c0) + (lit4 == 4u ? 0u : 1u), &fxn, t, &fb)) {   /* (FX held: K3 K4 are AGE and IMPURITY) */
            l = fxn;
            v = (float)fb / 127.0f;
            fxc = 1;
        }
        vw_ed_box(cx, EC_Y, cw, EC_H, lit ? c->main : RGB(60, 66, 100));
        if (lit) {
            char kk[3] = {'K', (char)(lit4 == 4u ? '1' + (j - (int32_t)c0) : '2' + (j - (int32_t)c0)), 0};
            cv_text(cx + 6, EC_Y + 6, &FONT_XS, kk, c->hi);
        }
        cv_text(cx + (cw - text_w(&FONT_XS, l ? l : "")) / 2, EC_Y + 20, &FONT_XS, l ? l : "", lit ? c->main : RGB(110, 120, 170));
        for (f = 0; f < 3u && text_w(BIG[f], t) > cw - 8; f++)
            ;
        cv_text(cx + (cw - text_w(BIG[f], t)) / 2, EC_Y + EC_H / 2 - (int32_t)BIG[f]->h / 2 - 2, BIG[f], t, lit ? C_WHITE : RGB(120, 128, 170));
        vw_ed_meter(cx + 7, EC_Y + EC_H - 10, cw - 14, v, lit ? c->hi : RGB(90, 96, 140), RGB(40, 42, 62));
        if (!fxc && ge_touched(tr, ix))
            cv_rect(cx + cw - 9, EC_Y + 7, 3, 3, c->hi);
    }
}
/* a frame of the strip: the glide of ed_pos to the column K1 chose (a page or engine change: at once), and anything the strip
 * shows having changed (a value, the preset, the edits): its rows drawn again */
static void view_ed_tick(void)
{
    uint32_t tr = set.sel, pg, p, h, now = plat_ms();
    float to, d;
    if (vw_page() != PG_EDIT || !ED_SEC(ui.sec) || ui.ask || ui.layer)
        return;
    pg = ui.sec - S_EDIT;
    p = ed_page(tr, pg);
    to = (float)ed_col(tr, pg);
    h = (tr * 0x9E3779B1u ^ pg << 8 ^ p << 12 ^ set.inst[tr] << 16 ^ set.preset[tr] << 20) * 0x01000193u;
    if (h != ed_pos_key) {                                /* (another page, track or sound: its position at once) */
        ed_pos_key = h;
        ed_pos = to;
    }
    d = to - ed_pos;
    if (d != 0.0f) {                                      /* (gliding: a slide is drawn again every frame) */
        float st = (float)(now - ed_tick_ms > 33u ? 33u : now - ed_tick_ms) * (1.0f / 90.0f);
        ed_pos += d * (st > 1.0f ? 1.0f : st);
        if (d > -0.03f && d < 0.03f)
            ed_pos = to;
        vw_mark(GTY - 1, 240 - GTY + 1);
    }
    ed_tick_ms = now;
    h = (h ^ (uint32_t)fx_held() << 5 ^ set.fx[tr][0] << 6 ^ set.fx[tr][1] << 12 ^ (uint32_t)set.ctl[tr][1] << 18 ^ (uint32_t)set.ctl[tr][2] << 24) * 0x01000193u;
    h = ((((synth_edit_sig() ^ h) * 0x01000193u ^ set.gtr[tr][0]) * 0x01000193u ^ set.gtr[tr][1]) * 0x01000193u ^ set.gtr[tr][2]) * 0x01000193u ^
        (uint32_t)to << 24 ^ (uint32_t)ui.sec ^ (uint32_t)ui.sl_on << 8 ^ (uint32_t)ui.sl_r << 9 ^ (uint32_t)ui.sl_c << 12 ^ (uint32_t)ui.sl_f << 16 ^ (uint32_t)ui.sl_t << 20 ^ (uint32_t)ui.gd_c << 3 ^ (uint32_t)ui.gd_t[0] << 26 ^ (uint32_t)ui.gd_t[1] << 28 ^ (uint32_t)ui.gd_t[2] << 30 ^ (uint32_t)(ui.gr_t[0] | ui.gr_t[1] << 3 | ui.gr_t[2] << 6) << 17;
    if (h != ed_seen) {                                   /* (a value, the preset, the edits, the page: the strip and head again) */
        ed_seen = h;
        vw_mark(GTY - 1, 240 - GTY + 1);
        vw_mark(0, VW_HEAD);
    }
}

/* GLO and ARP: their rows (play.c GLO_N / ARP_KNOB_N, glo_cell / arp_text) as the EDIT grid: four rows at a time, the band under the head names the lit row, SELECT the row, K1 along it, K2 the value */
static __attribute__((noinline)) void vw_glo_over(uint32_t tr)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    const int arp = vw_page() == PG_ARP;
    const uint32_t nrow = arp ? NAROW : NGROW, lit = arp ? ui.arow : ui.grow;
    uint32_t k, r;
    char w[32], nb[4];
    int32_t b;
    if (vw_in(0, VW_HEAD - VW_TABS_H)) {                  /* the head: GLO, all the tracks, no gem; ARP, this track and its preset */
        cv_text(8, 2, &FONT_B, arp ? "ARP" : "GLO", c->hi);
        if (arp) {
            const char *pn = synth_preset_name(INST(tr)->engine, set.preset[tr]);
            int32_t x;
            nb[0] = 'T';
            nb[1] = (char)('1' + tr);
            nb[2] = 0;
            x = cv_text(52, 3, &FONT_XS, nb, TR_RGB[tr]) + 8;
            cv_text(x, 3, text_w(&FONT_XS, pn) + x <= 230 ? &FONT_XS : &FONT_T, pn, C_WHITE);
        } else {
            cv_text(120 - text_w(&FONT_XS, "ALL TRACKS") / 2, 3, &FONT_XS, "ALL TRACKS", C_WHITE);
        }
    }
    if (!vw_in(ES_Y - 2, 240 - ES_Y + 2))
        return;
    if (!arp)
        glo_fix();
    for (r = 0; r < 4u && (arp ? 0u : ui.gl_t) + r < nrow; r++) {
        const uint32_t row = (arp ? 0u : ui.gl_t) + r, me = row == lit;
        const int32_t y = ES_Y + (int32_t)r * 48;
        vw_rowname(arp ? AROW_N[row] : GROW_N[row], y + 13 + 17, me ? c->hi : RGB(110, 120, 170));
        for (k = 0; k < 4u; k++) {
            const int ok = arp || k < glo_n(row);
            static const char *const DG_N[4] = {"D NOW", "REST", "FIRM NOW", "FIRM PEAK"};   /* (DIAGNOSTIC: the CPU row with PRESS BEND on) */
            const char *l = arp ? ARP_KNOB_N[row % NAROW][k] : row == 4u && ui.pbend ? DG_N[k] : GLO_N[row][k];
            if (arp)
                arp_text(tr, row, k, w, &b);
            else
                glo_cell(row, k, w, &b);
            vw_gcard(tr, GX0 + (int32_t)k * GPT, y, VW_GW, ok ? 0u : SYN_EDIT_NONE, ok ? w : 0, l, me && k == ui.gd_c, 0, me ? C_WHITE : RGB(160, 168, 210));
        }
    }
}
static void view_glo_tick(void)                           /* the words shown (CPU is live): drawn again when one changes */
{
    const int arp = vw_page() == PG_ARP;
    uint32_t h = ((arp ? ui.arow : ui.grow) | (uint32_t)ui.gd_c << 4 | (uint32_t)ui.gl_t << 8) * 0x9E3779B1u, k, i, r;
    char w[32];
    int32_t b;
    static uint32_t seen;
    if ((vw_page() != PG_GLO && !arp) || ui.ask || ui.layer)
        return;
    for (r = 0; r < (arp ? NAROW : NGROW); r++)
        for (k = 0; k < 4u; k++) {
            if (arp)
                arp_text(set.sel, r, k, w, &b);
            else
                glo_cell(r, k, w, &b);
            for (i = 0; w[i]; i++)
                h = (h ^ (uint8_t)w[i]) * 0x01000193u;
            h = (h ^ (uint32_t)(b + 1)) * 0x01000193u;
        }
    h = (h ^ set.sel) * 0x01000193u;
    if (h != seen) {
        seen = h;
        vw_mark(0, 240);
    }
}

/* ---------------------------------------------------------------------------------------- the other pages --- */
/* Every page over the lattice (the user, 2026-11-23): the head and the page bar as CRYSTAL's; the pages of four values
 * (TRACK, TRACKS, SCALE, GLO, SPACE) as CRYSTAL's four cards, a small line of the track's keys, the next chord and the
 * CPU above them; TRACKS its four patterns in the open band; MIXER, the REC layer and a question a panel each */
#define PG_INFO (VW_CARDS - 14)                      /* the small line above the cards */
#define SG_Y 74                                      /* the SAVE pages: their picture's top (to the small line) */
#define PG_PAT 62                                    /* TRACKS: the patterns' panel; SEQ's pages: the roll */
#define TK_RH 31                                     /* TRACKS: a row's height (four to the cards) */
#define PG_PANEL 46                                  /* MIXER, the layer, a question: the panel's top .. */
#define PG_PANEL1 219                                /* .. its bottom */

/* page pg's card k: its name, its word, a 0..127 bar (-1 none) */
static void pg_card(uint32_t tr, uint32_t pg, uint32_t k, const char **name, char *w, int32_t *bar)
{
    static const char *const N_TRACKS[4] = {"ROLE", "MUTE", "LENGTH", "TEMPO"};
    static const char *const N_MIXER[4] = {"LEVEL", "PAN", "MUTE", "SPACE"};
    static const char *const N_SCALE[4] = {"SET", "ROOT", "KEYS", "BASE"};
    w[0] = 0;
    *bar = -1;
    k &= 3u;
    if (vw_fx_card(tr, k, name, w, bar))
        return;
    switch (pg) {
    case PG_STEP:
    case PG_NOTE:
    case PG_SPICE:
    case PG_IDEA:
        sp_card(tr, pg - PG_STEP, k, name, w);
        break;
    case PG_MIXER:
        *name = N_MIXER[k];
        if (k == 0u) {
            level_text(tr, w);
            if (set.mute >> tr & 1u) {                    /* (MUTE has its own card: the level) */
                char d[8];
                w[0] = 0;
                text_cat(w, set.level[tr] < 0 ? "-" : "+");
                int_text(set.level[tr] < 0 ? -set.level[tr] : set.level[tr], d);
                text_cat(w, d);
                text_cat(w, " dB");
            }
            *bar = (set.level[tr] - LVL_OFF) * 127 / (LVL_MAX - LVL_OFF);
        } else if (k == 1u) {
            pan_text(tr, w);
        } else if (k == 2u) {
            text_cat(w, MUTE_N[mute_of(tr)]);
        } else {
            send_text(tr, w);
            *bar = set.send[tr] + 64;
        }
        break;
    case PG_TRACKS:
        *name = N_TRACKS[k];
        if (k == 0u)
            text_cat(w, ROLE_NAME[ROLE(tr)]);
        else if (k == 1u)
            text_cat(w, MUTE_N[mute_of(tr)]);
        else if (k == 2u) {
            int_text((int32_t)seq_steps(tr), w);
        } else {
            int_text(set.tempo, w);
        }
        break;
    case PG_SCALE:
        *name = N_SCALE[k];
        if (k == 0u)
            synth_chord_set_name(set.chord_set, w);
        else if (k == 1u)
            text_cat(w, PC_N[set.root]);
        else if (k == 2u)
            text_cat(w, plain_keys(tr) ? "KEYS" : follows(tr) ? KM_NAME[set.kmode[tr]] : "-");
        else
            base_text(tr, w);
        break;
    case PG_BEND: {                                       /* TOP LOW SPREAD ALL: cents */
        static const char *const N_BEND[8] = {"TOP", "LOW", "SPREAD", "ALL", "3RD", "5TH", "COLOUR", "INNER"};
        const uint32_t kk = k + (ui.page[S_SCL] == 2u ? 4u : 0u);
        const int32_t v = synth_bend_get(tr, kk), a = v < 0 ? -v : v, m = k + (ui.page[S_SCL] == 2u ? 4u : 0u) == 3u ? 32 : 48;
        *name = N_BEND[kk];
        text_cat(w, v < 0 ? "-" : v > 0 ? "+" : "");
        if (kk == 3u) {                                    /* ALL: cents */
            int_text(a * 25 / 4, w + (v != 0));
        } else {                                          /* TOP LOW SPREAD: semitones, in quarters */
            static const char *const Q[4] = {"", ".25", ".5", ".75"};
            int_text(a / 4, w + (v != 0));
            text_cat(w, Q[a & 3]);
        }
        *bar = (v + m) * 127 / (2 * m);
        break;
    }
    case PG_PROJECT:
    case PG_ARRANGE:
    case PG_TRIM:
        *name = SONG_KNOB_N[pg - PG_PROJECT][k];
        song_card(pg - PG_PROJECT, k, w);
        break;
    default:
        *name = "";
        break;
    }
}

static uint32_t pg_signature(uint32_t tr, uint32_t pg)   /* what a page's ink shows */
{
    uint32_t s = pg * 0x27d4eb2du, k, i;
    char w[32];
    const char *n;
    int32_t b;
    if (pg == PG_MIXER || pg == PG_TRACKS)                /* (the strips, rows: every track's) */
        s ^= tr ^ (uint32_t)set.mute << 8 ^ (uint32_t)set.solo << 12;
    if (pg == PG_BEND)                                    /* (the keyboard: the keys held, the chord, the set) */
        s ^= ui.keys * 0x9e3779b1u ^ (uint32_t)ui.page[S_SCL] << 28 ^ cur_chord * 0x85ebca6bu ^ (uint32_t)set.root << 20 ^ (uint32_t)ui.latch_on << 24;
    if (pg == PG_GLO || pg == PG_ARP)
        return s;
    if (!vw_cards_page(pg) || pg == PG_CRYSTAL)
        return s;
    for (k = 0; k < 4u; k++) {
        pg_card(tr, pg, k, &n, w, &b);
        for (i = 0; w[i]; i++)
            s = (s ^ (uint8_t)w[i]) * 0x01000193u;
        s = (s ^ (uint32_t)(b + 1)) * 0x01000193u;
    }
    return s;
}

/* ---------------------------------------------------------------------------------------- the held layers' grid --- */
/* REC, SEQ and HOME held: one grid of cells, a cell a key the layer uses, in key order, four columns for REC's 14, three
 * for HOME's 6, two for SEQ's 4. A cell is OFF (dim fill, soft outline), ON (the setting is on: the gem's colour filled,
 * a lit dot, bright outline), DIM (cannot be used now: outline and word dim) or PRESSED (the key is down: white fill, dark
 * word). The ink pass draws the outlines, the over pass the fills, the words */
enum { LC_OFF, LC_ON, LC_DIM };
typedef struct { uint8_t st, down; char nm[12], key[4], val[16]; } vw_lc_t;
#define LC_MAX 14u
#define LC_Y0 (PG_PANEL + 18)
#define LC_Y1 (PG_PANEL1 - 2)
static uint32_t vw_lcells(uint32_t tr, uint32_t pg, vw_lc_t *c)
{
    uint32_t i, n = pg == PG_LAYER ? NLAYER : pg == PG_SLAYER ? NSLAYER : NHLAYER;
    for (i = 0; i < n; i++) {
        const char *nm = pg == PG_LAYER ? LAYER_N[i] : pg == PG_SLAYER ? SLAYER_N[i] : HLAYER_N[i];
        const char *ky = pg == PG_LAYER ? LAYER_KEY[i] : pg == PG_SLAYER ? SLAYER_KEY[i] : HLAYER_KEY[i];
        uint32_t k = pg == PG_LAYER ? LAYER_K[i] : pg == PG_SLAYER ? SLAYER_K[i] : HLAYER_K[i];
        vw_lc_t *o = &c[i];
        o->st = LC_OFF;
        o->nm[0] = o->val[0] = 0;
        o->down = (uint8_t)(ui.layer_keys >> k & 1u);
        text_cat(o->nm, nm);
        o->key[0] = 0;
        text_cat(o->key, ky);
        if (pg == PG_LAYER) {
            int sec = i >= LAYER_SEC0 && i < LAYER_SEC0 + APP_NSECT;
            if (k == L_BLE || k == L_SONG) {
                o->nm[0] = 0;
                text_cat(o->nm, k == L_BLE ? "BLE" : "SONG");
            }
            if ((k == L_MODE && set.recmode == SQ_ONCE) || (k == L_BLE && !set.ble_off) || (k == L_FOLLOW && set.rec_follow) ||
                (k == L_SONG && live.mode) || (k == L_SREC && live.srec) || (sec && live.cur == (int8_t)(i - LAYER_SEC0)))
                o->st = LC_ON;
            else if (sec && !sec_is_used(i - LAYER_SEC0))
                o->st = LC_DIM;
            if (k == L_MODE)
                text_cat(o->val, set.recmode == SQ_ONCE ? "ONE PASS" : "LOOP");
            else if (k == L_FOLLOW)
                text_cat(o->val, set.rec_follow ? "ON" : "OFF");
            else if (k == L_SONG)
                text_cat(o->val, live.mode ? "SONG PLAY" : "LOOP PLAY");
        } else if (pg == PG_SLAYER) {
            if (k == SL_STEP) {
                text_cat(o->val, "STEP ");
                sp_step_text(tr, o->val);
            } else if (k == SL_LANE) {
                if (ROLE(tr) == CR_DRUMS)
                    text_cat(o->val, DL_N[sq_ui.lane]);
                else
                    o->st = LC_DIM;
            } else if (k == SL_TRACK) {
                text_cat(o->val, ROLE_NAME[ROLE(tr)]);
            } else {
                text_cat(o->val, "EVERY TRACK");
            }
        } else {
            const char *l = 0;
            if (i < 4u && ED_SEC(ui.sec)) {
                const uint32_t ek = ED_K0(tr, ui.sec - S_EDIT);
                if (i == 0u && ek) {
                    text_cat(o->val, "SCROLL");
                } else if (ed_col(tr, ui.sec - S_EDIT) + i - ek < ge_cols(tr, ui.sec - S_EDIT, ed_page(tr, ui.sec - S_EDIT)) &&
                           ge_col(tr, ui.sec - S_EDIT, ed_page(tr, ui.sec - S_EDIT), ed_col(tr, ui.sec - S_EDIT) + i - ek, &l) != SYN_EDIT_NONE && l) {
                    text_cat(o->val, l);
                } else {
                    o->st = LC_DIM;
                }
            } else if (i < 4u && ui.sec == S_HOME && ui.page[S_HOME] == P_CRYSTAL) {
                text_cat(o->val, ctl_word(tr, i));
            } else if (i == 4u) {
                if (ED_SEC(ui.sec) || (ui.sec == S_HOME && ui.page[S_HOME] == P_CRYSTAL))
                    text_cat(o->val, PAGE_N[ui.sec][ui.page[ui.sec] % SEC_NP[ui.sec]]);
                else
                    o->st = LC_DIM;
            } else if (i == 5u) {
                text_cat(o->val, "EDITS + KNOBS");
            } else if (i == 6u || i == 7u) {                  /* the play mode: the one on lit */
                o->st = set.playmode == i - 6u ? LC_ON : LC_OFF;
                text_cat(o->val, set.playmode == i - 6u ? "ON" : "");
            } else {
                o->st = LC_DIM;
            }
        }
    }
    return n;
}
static void vw_lbox(uint32_t n, uint32_t i, int32_t *x, int32_t *y, int32_t *w, int32_t *h)
{
    uint32_t cols = n > 8u ? 4u : n > 4u ? 3u : 2u, rows = (n + cols - 1u) / cols;
    int32_t gap = 4;
    *w = (224 - (int32_t)(cols - 1u) * gap) / (int32_t)cols;
    *h = (LC_Y1 - LC_Y0 - (int32_t)(rows - 1u) * gap) / (int32_t)rows;
    if (*h > 56)
        *h = 56;
    *x = 8 + (int32_t)(i % cols) * (*w + gap);
    *y = LC_Y0 + (int32_t)(i / cols) * (*h + gap);
}
static void vw_lgrid_ink(uint32_t tr, uint32_t pg)
{
    vw_lc_t c[LC_MAX];
    uint32_t n = vw_lcells(tr, pg, c), i;
    for (i = 0; i < n; i++) {
        int32_t x, y, w, h;
        vw_lbox(n, i, &x, &y, &w, &h);
        if (!vw_in(y, h + 1))
            continue;
        vw_rrect((float)x + 0.5f, (float)y + 0.5f, (float)w - 1.0f, (float)h - 1.0f, 4.0f,
                 c[i].down ? 1.0f : c[i].st == LC_ON ? 0.8f : c[i].st == LC_DIM ? 0.14f : 0.34f);
    }
}
static void vw_lgrid_over(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *cr = CRYSTAL(tr);
    vw_lc_t c[LC_MAX];
    uint32_t n = vw_lcells(tr, pg, c), i;
    int32_t x;
    for (i = 0; i < n; i++) {
        int32_t bx, by, bw, bh, ty;
        uint16_t fill, ink, sub;
        vw_lbox(n, i, &bx, &by, &bw, &bh);
        if (!vw_in(by, bh))
            continue;
        if (c[i].down) {
            fill = C_WHITE;
            ink = C_BLACK;
            sub = vw_mix(C_WHITE, C_BLACK, 150);
        } else if (c[i].st == LC_ON) {
            fill = vw_mix(C_BLACK, cr->main, 120);
            ink = C_WHITE;
            sub = C_WHITE;
        } else if (c[i].st == LC_DIM) {
            fill = vw_mix(C_BLACK, cr->main, 10);
            ink = C_DIM;
            sub = C_DIM;
        } else {
            fill = vw_mix(C_BLACK, cr->main, 36);
            ink = C_WHITE;
            sub = C_GRAY;
        }
        cv_rect(bx + 1, by + 1, bw - 2, bh - 2, fill);
        ty = c[i].val[0] ? by + 4 : by + (bh - 8) / 2;
        cv_text(bx + 5, ty, &FONT_XS, c[i].nm, ink);
        if (c[i].val[0])
            cv_text(bx + 5, ty + 12, &FONT_T, c[i].val, sub);
        x = text_w(&FONT_T, c[i].key);
        cv_text(bx + bw - 4 - x, by + bh - 9, &FONT_T, c[i].key, sub);
        if (c[i].st == LC_ON || c[i].down)                /* the lit dot: the setting is on / the key is down */
            cv_rect(bx + bw - 7, by + 4, 3, 3, c[i].down ? C_BLACK : cr->hi);
    }
}

static void vw_pg_panels(uint32_t tr, uint32_t pg)
{
    uint32_t k;
    int32_t r;
    char w[32];
    const char *n;
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    if (vw_cards_page(pg)) {
        for (k = 0; k < 4u; k++) {                        /* K1..K4: a card each, as CRYSTAL's */
            int32_t b, x, y, cw, ch;
            float cx, cy, bw;
            vw_card_at(pg, k, &x, &y, &cw, &ch);
            cx = (float)x + 0.5f;
            cy = (float)y + 0.5f;
            bw = (float)cw - 13.0f;
            if (!vw_in(y, ch + 1))
                continue;
            pg_card(tr, pg, k, &n, w, &b);
            vw_dim(x, y, cw, ch, 70u);
            vw_rrect(cx, cy, (float)cw - 1.0f, (float)ch - 1.0f, 4.0f, 0.36f);
            vw_cardword(cx + 4.0f, cy + 19.0f, (float)cw - 9.0f, w, 0.97f);
            if (b >= 0) {
                float by = cy + (float)ch - 5.5f;
                g_line(cx + 6.0f, by, cx + 6.0f + bw, by, 2.6f, 0.2f);
                if (b)
                    g_line(cx + 6.0f, by, cx + 6.0f + bw * (float)b / 127.0f, by, 2.6f, 0.66f);
            }
        }
        if (pg == PG_TRACKS) {                            /* the rows, the selected one framed */
            vw_dim(0, PG_PAT, 240, VW_CARDS - 2 - PG_PAT, 52u);
            vw_rrect(2.5f, (float)(PG_PAT + (int32_t)tr * TK_RH) + 1.5f, 235.0f, (float)TK_RH - 2.0f, 4.0f, 0.5f);
        } else if (pg == PG_MIXER) {                      /* the strips, the selected one framed */
            vw_dim(0, PG_PAT, 240, VW_CARDS - 2 - PG_PAT, 52u);
            vw_rrect(2.5f + (float)tr * 60.0f, (float)PG_PAT + 1.5f, 55.0f, (float)(VW_CARDS - 4 - PG_PAT) - 1.0f, 4.0f,
                     0.5f);
        } else if (vw_seq_page(pg) || pg == PG_BEND)
            vw_dim(0, PG_PAT, 240, VW_CARDS - 2 - PG_PAT, 52u);
        else if (vw_song_page(pg))
            vw_dim(0, SG_Y - 4, 240, PG_INFO + 14 - (SG_Y - 4), 90u);
        else
            vw_dim(0, PG_INFO - 2, 240, 16, 90u);
    } else {
        vw_dim(0, PG_PANEL, 240, PG_PANEL1 - PG_PANEL, 52u);
        if (pg == PG_ASK)
            vw_rrect(8.5f, 90.5f, 222.0f, 70.0f, 5.0f, 0.6f);
        else if (pg == PG_LAYER || pg == PG_SLAYER || pg == PG_HLAYER)
            vw_lgrid_ink(tr, pg);
    }
    if (vw_in(VW_TABS, VW_TABS_H))
        vw_dim(0, VW_TABS, 240, VW_TABS_H, 40u);
    g_origin(0.0f, 0.0f);
}

/* TRACKS (Yehnah's, 2026-11-29): a row a track: its role's symbol and number, its preset and engine, the length, MUTE or
 * SOLO, the level; under them its pattern, the playhead over it. The selected row framed, a silent one dimmed */
static void vw_pg_tracks(void)
{
    uint32_t tr, i;
    for (tr = 0; tr < NT; tr++) {
        const sq_pat_t *p = seq_pat(tr);
        int32_t y = PG_PAT + (int32_t)tr * TK_RH, len = (int32_t)p->steps * SQ_TPS, x0 = 10, w = 220, st = seq_step(tr);
        int32_t yb = y + TK_RH - 5, x;
        int sel = tr == set.sel, off = track_silent(tr);
        uint16_t tc = off ? C_DIM : TR_RGB[tr], gc = off ? C_DIM : CRYSTAL(tr)->hi;
        char t[16];
        const char *pn = synth_preset_name(INST(tr)->engine, set.preset[tr]);
        uint32_t m = mute_of(tr);
        if (!vw_in(y, TK_RH))
            continue;
        vw_role_sym(9, y + 5, ROLE(tr), tc);
        t[0] = (char)('1' + tr);
        t[1] = 0;
        x = cv_text(25, y + 4, &FONT_XS, t, tc);
        if (sel && seq_armed() == (int32_t)tr)
            cv_rect(x + 2, y + 8, 4, 4, C_REC);
        x = cv_text(40, y + 4, &FONT_XS, pn, off ? C_DIM : sel ? C_WHITE : C_GRAY);
        if (x + 5 + text_w(&FONT_T, INST(tr)->name) < 150)
            cv_text(x + 5, y + 6, &FONT_T, INST(tr)->name, RGB(130, 145, 200));
        level_text(tr, t);
        if (m == 2u) {
            t[0] = 0;
            text_cat(t, "MUTE");
        } else if (m == 1u) {
            t[0] = 0;
            text_cat(t, "SOLO");
        }
        cv_text(230 - text_w(&FONT_T, t), y + 6, &FONT_T, t, m == 2u ? C_REC : m ? RGB(255, 226, 122) : off ? C_DIM : C_WHITE);
        int_text((int32_t)p->steps, t);
        cv_text(186 - text_w(&FONT_T, t), y + 6, &FONT_T, t, sel ? C_GRAY : C_DIM);
        cv_rect(x0, yb, w, 1, C_LINE);                    /* the pattern */
        for (i = 0; i <= p->steps; i += p->steps > 64u ? 32u : 16u)   /* the bars (every 2 past 4 bars) */
            cv_rect(x0 + (int32_t)i * w / (int32_t)p->steps, yb - 10, 1, 11, C_LINE);
        for (i = 0; i < p->n; i++) {
            const sq_ev_t *e = &p->ev[i];
            int32_t a = x0 + (int32_t)e->at * w / len, b = x0 + ((int32_t)e->at + e->len) * w / len, h;
            if (b > x0 + w)
                b = x0 + w;
            if (b - a > 3)                                /* (a gap: one event after another reads as two) */
                b--;
            if (b <= a)
                b = a + 1;
            h = SQ_KIND(e->kind) == SQ_CHORD ? 9 : 2 + (int32_t)(e->val % 12u) * 7 / 12;
            cv_rect(a, yb - h, b - a, h, sel ? gc : off ? C_DIM : vw_mix(C_BLACK, gc, 160));
        }
        if (st >= 0)
            cv_rect(x0 + st * w / (int32_t)p->steps, yb - 11, 2, 12, C_WHITE);
    }
}

/* SEQ's pages: the roll of the cursor's 16 steps (Yehnah's roll_view, in the lattice's look): the step's place and what
 * it holds on top; the steps across, the cursor's lit, the beats marked; each event a bar from its step for its length
 * (a note by its pitch, a chord the band's middle, a kit by its lane, STEP's lane lit), a spiced one dotted; the
 * playhead */
static void vw_pg_roll(uint32_t tr, uint32_t pg)
{
    const sq_pat_t *p = seq_pat(tr);
    uint32_t steps = sp_steps(tr), c = sp_cur(tr), b0 = c / 16u * 16u, i, nb = steps - b0 < 16u ? steps - b0 : 16u;
    int32_t x0 = 22, sw = 13, y0 = PG_PAT + 2, h = 120, st = seq_step(tr), lo = 127, hi = 0, kit = sp_drums(tr);
    static int16_t wlo[NT] = {-1, -1, -1, -1};          /* the window's lowest note, a track each (see the pitch range) */
    uint32_t nf;
    const int chd = CR_CHORDY(ROLE(tr));               /* a chord track: a row a chord of the set (the user, 2026-11-30) */
    const int32_t rh = chd || kit ? 10 : 5;                      /* (a row's height: the roll fills the space between the head and the cards) */
    int32_t fr = -1;                                     /* (its focused chord's row) */
    if (chd) {
        x0 = 44;
        sw = 12;
    }
    if (kit) {                                         /* the drum roll: a row a sound of the kit (18), its name on the left */
        x0 = 34;
        sw = 12;
    }
    uint8_t ix[SQ_MAXAT];
    char t[32], w[24];
    /* the pitch range (the user, 2026-11-30: a piano roll scrolls): a keyboard down the left, 24 semitones of it. The note
     * in focus (the step's; none when it is empty) moves up and down the roll as it is turned, and the window follows it
     * once it comes within 3 semitones of an edge, as a piano roll does */
    nf = kit ? 0u : sp_at(tr, c, ix);
    if (chd) {                                        /* the set's 12 chords, the first at the top: the name, its row */
        if (nf && SQ_KIND(p->ev[ix[pg == PG_STEP || sq_ui.ni >= nf ? 0u : sq_ui.ni]].kind) == SQ_CHORD)
            fr = (int32_t)(SQ_ID(p->ev[ix[pg == PG_STEP || sq_ui.ni >= nf ? 0u : sq_ui.ni]].val) % 12u);
        for (i = 0; i < 12u; i++) {
            int32_t y = y0 + (int32_t)i * rh;
            char *e;
            cv_rect(x0, y, 16 * sw, rh, i & 1u ? RGB(24, 27, 46) : RGB(32, 36, 60));
            cv_rect(x0, y + rh - 1, 16 * sw, 1, RGB(14, 16, 28));
            cv_rect(2, y, 40, rh - 1, (int32_t)i == fr ? TR_RGB[tr] : RGB(60, 66, 104));
            synth_chord_name((uint32_t)set.chord_set * 12u + i, set.root, t);
            while (t[0] && text_w(&FONT_T, t) > 38) {   /* (a long name cut to the strip) */
                for (e = t; e[1]; e++)
                    ;
                *e = 0;
            }
            cv_text(3, y - 1, &FONT_T, t, (int32_t)i == fr ? C_BLACK : C_WHITE);
        }
    } else if (!kit) {
        int32_t f = -1, wv = wlo[tr % NT];
        if (nf && SQ_KIND(p->ev[ix[pg == PG_STEP || sq_ui.ni >= nf ? 0u : sq_ui.ni]].kind) == SQ_NOTE)
            f = (int32_t)(p->ev[ix[pg == PG_STEP || sq_ui.ni >= nf ? 0u : sq_ui.ni]].val & 127u);
        if (wv < 0) {                                /* never placed: round the pattern's notes' middle, else middle C */
            int32_t a = 127, z = 0;
            for (i = 0; i < p->n; i++)
                if (SQ_KIND(p->ev[i].kind) == SQ_NOTE) {
                    int32_t v = (int32_t)(p->ev[i].val & 127u);
                    a = v < a ? v : a;
                    z = v > z ? v : z;
                }
            wv = (z >= a ? (a + z) / 2 : ROLE(tr) == CR_BASSR ? 36 : 60) - 12;
        }
        if (f >= 0 && f < wv + 3)
            wv = f - 3;
        else if (f > wv + 20)
            wv = f - 20;
        wlo[tr % NT] = (int16_t)clamp(wv, 0, 127 - 23);
        lo = wlo[tr % NT];
        hi = lo + 23;
        for (i = 0; i < 24u; i++) {                   /* the keyboard (a key 4 rows) and the grid's rows: the black keys darker */
            int32_t v = lo + (int32_t)i, y = y0 + (hi - v) * rh, pc = v % 12, blk = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            cv_rect(x0, y, 16 * sw, rh, blk ? RGB(10, 11, 20) : RGB(32, 36, 60));
            cv_rect(2, y, blk ? 12 : 18, rh - 1, blk ? RGB(20, 22, 36) : RGB(150, 156, 185));
            if (pc == 0) {                            /* a C: its line, its name */
                cv_rect(x0, y + rh - 1, 16 * sw, 1, RGB(60, 66, 104));
                int_text(v / 12 - 1, w);
                t[0] = 'C';
                t[1] = 0;
                text_cat(t, w);
                cv_text(4, y - 4, &FONT_T, t, C_BLACK);
            }
        }
        for (i = 0; i < 24u; i++)                     /* the note in focus, on the keyboard */
            if (f >= 0 && lo + (int32_t)i == f)
                cv_rect(2, y0 + (hi - f) * rh, 18, rh - 1, TR_RGB[tr]);
    } else {                                          /* the drum roll: the kit's sounds (SYN_NDROWS), KICK at the bottom as a piano's low notes, 12 of them in
                                                       * the window (a row 10 high, its name), which follows the focus as the melodic roll's does */
        static int16_t kwlo[NT];
        int32_t fr2 = (int32_t)sp_lane_row(sq_ui.lane), kw = kwlo[tr % NT];
        uint32_t nk = sp_at(tr, c, ix);
        if (pg != PG_STEP && nk) {                    /* NOTE, SPICE: the event in focus's row */
            if (sq_ui.ni >= nk)
                sq_ui.ni = (uint8_t)(nk - 1u);
            fr2 = (int32_t)synth_drum_hit_row(p->ev[ix[sq_ui.ni]].val);
        }
        if (fr2 < kw + 1)
            kw = fr2 - 1;
        else if (fr2 > kw + 10)
            kw = fr2 - 10;
        kwlo[tr % NT] = (int16_t)clamp(kw, 0, (int32_t)SYN_NDROWS - 12);
        lo = kwlo[tr % NT];
        hi = lo + 11;
        for (i = 0; i < 12u; i++) {
            const uint32_t rw = (uint32_t)lo + i;
            int32_t y = y0 + (hi - (int32_t)rw) * rh;
            cv_rect(x0, y, 16 * sw, rh, rw & 1u ? RGB(24, 27, 46) : RGB(32, 36, 60));
            cv_rect(2, y, 30, rh - 1, (int32_t)rw == fr2 ? TR_RGB[tr] : RGB(60, 66, 104));
            cv_text(3, y - 1, &FONT_T, synth_drum_row_name(rw), (int32_t)rw == fr2 ? C_BLACK : C_WHITE);
        }
    }
    for (i = 0; i <= 16u; i++) {                      /* the steps, the beats */
        int32_t x = x0 + (int32_t)i * sw;
        cv_rect(x, y0, 1, h, i % 4u == 0u ? RGB(72, 80, 128) : RGB(34, 38, 62));
    }
    if (c >= b0 && c < b0 + nb)                       /* the cursor's step */
        cv_rect(x0 + (int32_t)(c - b0) * sw + 1, y0 + h, sw - 1, 3, C_WHITE);
    if (nb < 16u)                                     /* past the pattern's end */
        cv_rect(x0 + (int32_t)nb * sw + 1, y0 + h / 2, (int32_t)(16u - nb) * sw - 1, 1, RGB(60, 60, 80));
    if (kit)                                          /* STEP's lane */
        cv_rect(x0, y0 + (hi - (int32_t)sp_lane_row(sq_ui.lane)) * rh + rh / 2, 16 * sw, 1, RGB(90, 70, 60));
    for (i = 0; i < p->n; i++) {
        const sq_ev_t *e = &p->ev[i];
        int32_t s = (int32_t)sp_step_of(e, steps) - (int32_t)b0, l = ((int32_t)e->len + SQ_TPS / 2) / SQ_TPS, y, eh, xa, xb;
        uint16_t col;
        if (l < 1)
            l = 1;
        if (s >= (int32_t)nb || s + l <= 0 || (kit && s < 0))           /* (a long note runs on over the pages: drawn on each it reaches) */
            continue;
        xa = x0 + (s < 0 ? 0 : s) * sw + (s < 0 ? 1 : 2);
        xb = x0 + (s + l) * sw - 1;
        if (xb > x0 + (int32_t)nb * sw - 1)
            xb = x0 + (int32_t)nb * sw - 1;
        if (kit) {
            uint32_t ln = sp_hit_lane(e->val);
            int32_t rw = (int32_t)synth_drum_hit_row(e->val);
            const int out = rw < lo || rw > hi;
            rw = rw < lo ? lo : rw > hi ? hi : rw;    /* (outside the window: at its edge, thin and dim) */
            y = y0 + (hi - rw) * rh + (out ? rw == lo ? rh - 3 : 0 : 1);
            eh = out ? 3 : rh - 2;
            xb = xa + sw - 4;
            col = out ? C_DIM : ln == sq_ui.lane ? TR_RGB[tr] : C_GRAY;
        } else if (SQ_KIND(e->kind) == SQ_CHORD) {
            y = y0 + (int32_t)(SQ_ID(e->val) % 12u) * rh + 1;
            eh = rh - 2;
            col = TR_RGB[tr];
        } else {
            int32_t v = (int32_t)(e->val & 127u);
            v = v < lo ? lo : v > hi ? hi : v;        /* (outside the window: at its edge) */
            y = y0 + (hi - v) * rh;
            eh = rh - 2;
            col = TR_RGB[tr];
        }
        if (s == (int32_t)(c - b0))
            col = C_WHITE;
        cv_rect(xa, y, xb - xa > 1 ? xb - xa : 1, eh, col);
        if (s < 0)
            continue;
        if (SQ_SPI(e->kind))                          /* spiced */
            cv_rect(xa, y - 3, 2, 2, C_HI);
    }
    if (st >= (int32_t)b0 && st < (int32_t)(b0 + nb))
        cv_rect(x0 + (st - (int32_t)b0) * sw, y0 - 2, 2, h + 2, C_WHITE);
}

/* MIXER (Yehnah's, in the lattice's look; 2026-11-29; the user, 2026-11-30): a strip a track, the track's own lattice (its
 * gem's system, as CRYSTAL draws it, smaller) filling the strip, the level a line across it: the lattice above the level
 * grayed, below it in the gem's colours. SPACE's send a thin column at the strip's right edge, the pan a dot on a line,
 * MUTE / SOLO or the level in dB under it. A track a solo silences dimmed; the selected one framed (vw_pg_panels) */
#define MX_Y0 64                                     /* the lattice's box: its top .. */
#define MX_H 80                                      /* .. its height */
#define MX_W 44                                      /* .. and width, from the strip's x + 5 */
#define MX_SP 15.0f                                  /* the lattice's spacing there */
/* a line, clipped to the box, in cd below the level row ly and cu above it */
static void vw_mx_line(float x0, float y0, float x1, float y1, int32_t bx, int32_t ly, uint16_t cu, uint16_t cd)
{
    float dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    int32_t i, steps = (int32_t)n + 1;
    if ((x0 < (float)bx && x1 < (float)bx) || (x0 > (float)(bx + MX_W) && x1 > (float)(bx + MX_W)) ||
        (y0 < (float)MX_Y0 && y1 < (float)MX_Y0) || (y0 > (float)(MX_Y0 + MX_H) && y1 > (float)(MX_Y0 + MX_H)))
        return;
    for (i = 0; i <= steps; i++) {
        float f = (float)i / (float)steps;
        int32_t x = (int32_t)(x0 + dx * f), y = (int32_t)(y0 + dy * f);
        if (x >= bx && x < bx + MX_W && y >= MX_Y0 && y < MX_Y0 + MX_H)
            cv_pset(x, y, y >= ly ? cd : cu);
    }
}
/* ASSIST (the user, 2026-12-08): HOME's fifth page, the words in one row by axis, as EDIT's columns: a summary row of boxes (a word's
 * first three letters and where its amount is, -10..+10) over three big cards, K1 scrolls, K2 K3 K4 are the lit words' amounts, heard
 * live; OCT+ keeps, OCT- puts the kept sound back */
#define AS_SY 64
#define AS_SH 32
#define AS_CY 100
#define AS_CH 110
static void vw_as_panels(void)
{
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    vw_dim(0, VW_TABS, 240, VW_TABS_H, 40u);
    vw_dim(0, VW_HEAD, 240, 240 - VW_HEAD, 52u);
    vw_dim(0, AS_SY - 3, 240, 240 - AS_SY + 3, 70u);
    g_origin(0.0f, 0.0f);
}
static void vw_as_meter(int32_t x, int32_t y, int32_t w, int32_t q, uint16_t on, uint16_t off)   /* -10 .. +10 from the middle */
{
    int32_t h = w / 2, f = (q < 0 ? -q : q) * h / 10;
    cv_rect(x, y, w, 3, off);
    if (f > 0)
        cv_rect(q >= 0 ? x + h : x + h - f, y, f, 3, on);
    cv_rect(x + h, y - 1, 1, 5, on);
}
static __attribute__((noinline)) void vw_as_over(uint32_t tr)
{
    static const felucca_font_t *const BIG[3] = {&FONT_L, &FONT_M, &FONT_B};
    const cr_crystal_t *c = CRYSTAL(tr);
    const uint32_t n = as_n(), c0 = as_c0();
    float st = vw_ed_start(n);
    int32_t j, cf = (int32_t)st - 1 < 0 ? 0 : (int32_t)st - 1, cn = (int32_t)n - cf > 16 ? 16 : (int32_t)n - cf;
    int32_t x0 = (240 - (n > 9u ? 9 : (int32_t)n) * ES_P) / 2;
    char t[40];
    if (!vw_in(AS_SY - 2, 240 - AS_SY + 2))
        return;
    for (j = cf; j < cf + cn; j++) {                      /* the summary row: a box a word, the lit three outlined */
        int32_t bx = x0 + (int32_t)(((float)j - st) * (float)ES_P + 0.5f);
        int lit = j >= (int32_t)c0 && j < (int32_t)c0 + 3;
        const uint32_t w = as_wd((uint32_t)j);
        const char *nm = synth_assist_wname(w);
        if (bx < 0 || bx + ES_P - 2 > 240)
            continue;
        t[0] = nm[0], t[1] = nm[1], t[2] = nm[1] ? nm[2] : 0, t[3] = 0;
        vw_ed_box(bx, AS_SY, ES_P - 2, AS_SH, lit ? c->main : RGB(60, 66, 100));
        cv_text(bx + (ES_P - 2 - text_w(&FONT_XS, t)) / 2, AS_SY + 7, &FONT_XS, t, lit ? C_WHITE : RGB(110, 120, 170));
        vw_as_meter(bx + 3, AS_SY + AS_SH - 9, ES_P - 8, synth_assist_q(tr, w), lit ? c->hi : RGB(90, 96, 140), RGB(40, 42, 62));
    }
    {                                                     /* (the lit three, tight round their boxes) */
        int32_t hx = x0 + (int32_t)((ed_pos - st) * (float)ES_P + 0.5f) - 1, hw = 3 * ES_P + 1;
        cv_rect(hx, AS_SY - 2, hw, 1, c->hi);
        cv_rect(hx, AS_SY + AS_SH + 1, hw, 1, c->hi);
        cv_rect(hx, AS_SY - 2, 1, AS_SH + 4, c->hi);
        cv_rect(hx + hw - 1, AS_SY - 2, 1, AS_SH + 4, c->hi);
    }
    for (j = (int32_t)ed_pos - 1; j < (int32_t)ed_pos + 5; j++) {   /* the cards, sliding the same */
        int32_t cx = 5 + (int32_t)(((float)j - ed_pos) * 78.0f + 0.5f), cw = EC_W, q, y, f;
        int lit = j >= (int32_t)c0 && j < (int32_t)c0 + 3;
        uint32_t w;
        const char *nm, *d, *fxn;
        int32_t fb;
        if (cx + cw <= 12 || cx >= 228 || j < 0 || j >= (int32_t)n)   /* (a sliver at the edge is not drawn) */
            continue;
        w = as_wd((uint32_t)j);
        q = synth_assist_q(tr, w);
        nm = synth_assist_wname(w);
        d = q >= 0 ? synth_assist_wdesc(w) : synth_assist_wodesc(w);
        vw_ed_box(cx, AS_CY, cw, AS_CH, lit ? c->main : RGB(60, 66, 100));
        if (lit) {
            char kk[3] = {'K', (char)('2' + (j - (int32_t)c0)), 0};
            cv_text(cx + 6, AS_CY + 4, &FONT_XS, kk, c->hi);
        }
        t[0] = 0;
        if (lit && vw_fx_card(tr, (uint32_t)(j - (int32_t)c0) + 1u, &fxn, t, &fb)) {   /* (FX held: K3 K4 are AGE and IMPURITY) */
            cv_text(cx + (cw - text_w(&FONT_XS, fxn)) / 2, AS_CY + 18, &FONT_XS, fxn, c->main);
            for (f = 0; f < 2 && text_w(BIG[f + 1], t) > cw - 8; f++)
                ;
            cv_text(cx + (cw - text_w(BIG[f + 1], t)) / 2, AS_CY + 56, BIG[f + 1], t, C_WHITE);
            vw_ed_meter(cx + 7, AS_CY + AS_CH - 10, cw - 14, (float)fb / 127.0f, c->hi, RGB(40, 42, 62));
            continue;
        }
        cv_text(cx + (cw - text_w(&FONT_XS, nm)) / 2, AS_CY + 18, &FONT_XS, nm, lit ? c->main : RGB(110, 120, 170));
        {                                                 /* what it does, in up to three lines of the room */
            int32_t line = 0, p = 0, len = 0, sp = -1, i = 0;
            char ln[24];
            for (;;) {
                const char ch = d[i];
                if (ch == ' ' || !ch) {
                    ln[len] = 0;
                    if (len && text_w(&FONT_T, ln) > cw - 8 && sp >= 0) {   /* too wide: the line ends at the last space */
                        ln[sp] = 0;
                        cv_text(cx + (cw - text_w(&FONT_T, ln)) / 2, AS_CY + 34 + line * 12, &FONT_T, ln, lit ? RGB(185, 195, 235) : RGB(110, 120, 170));
                        if (++line >= 3)
                            break;
                        i = p + sp + 1;
                        p = i;
                        len = 0;
                        sp = -1;
                        continue;
                    }
                    if (!ch) {
                        cv_text(cx + (cw - text_w(&FONT_T, ln)) / 2, AS_CY + 34 + line * 12, &FONT_T, ln, lit ? RGB(185, 195, 235) : RGB(110, 120, 170));
                        break;
                    }
                    sp = len;
                }
                if (len < 22)
                    ln[len++] = ch ? ch : ' ';
                i++;
            }
        }
        t[0] = 0;
        if (q > 0)
            text_cat(t, "+");
        int_text(q, t + (q > 0 ? 1 : 0));
        for (f = 0; f < 2 && text_w(BIG[f], t) > cw - 8; f++)
            ;
        cv_text(cx + (cw - text_w(BIG[f], t)) / 2, AS_CY + 70, BIG[f], t, lit ? C_WHITE : RGB(120, 128, 170));
        vw_as_meter(cx + 7, AS_CY + AS_CH - 10, cw - 14, q, lit ? c->hi : RGB(90, 96, 140), RGB(40, 42, 62));
    }
    t[0] = 0;                                             /* under the cards: K1 scrolls, what OCT+ OCT- do, where the lit three are */
    cv_text(5, AS_CY + AS_CH + 5, &FONT_XS, "< K1 >", c->hi);
    if (synth_assist_pending())
        cv_text(120 - text_w(&FONT_T, "OCT+ KEEPS   OCT- BACK") / 2, AS_CY + AS_CH + 6, &FONT_T, "OCT+ KEEPS   OCT- BACK", RGB(255, 176, 32));
    {
        char a[8];
        int_text((int32_t)c0 + 1, t);
        text_cat(t, "-");
        int_text((int32_t)c0 + 3, a);
        text_cat(t, a);
        text_cat(t, " OF ");
        int_text((int32_t)n, a);
        text_cat(t, a);
        cv_text(235 - text_w(&FONT_XS, t), AS_CY + AS_CH + 5, &FONT_XS, t, RGB(130, 145, 200));
    }
}
static void view_as_tick(void)                            /* a frame of the row: the glide to K1's column, and anything shown changing */
{
    uint32_t tr = set.sel, h, now = plat_ms(), n, k;
    float to, d;
    static uint32_t seen;
    if (vw_page() != PG_ASSIST || ui.ask || ui.layer)
        return;
    n = as_n();
    to = (float)as_c0();
    h = (tr * 0x9E3779B1u ^ 0xA55u << 8 ^ set.inst[tr] << 16 ^ set.preset[tr] << 20) * 0x01000193u;
    if (h != ed_pos_key) {                                /* (another track or sound: its position at once) */
        ed_pos_key = h;
        ed_pos = to;
    }
    d = to - ed_pos;
    if (d != 0.0f) {
        float st = (float)(now - ed_tick_ms > 33u ? 33u : now - ed_tick_ms) * (1.0f / 90.0f);
        ed_pos += d * (st > 1.0f ? 1.0f : st);
        if (d > -0.03f && d < 0.03f)
            ed_pos = to;
        vw_mark(AS_SY - 3, 240 - AS_SY + 3);
    }
    ed_tick_ms = now;
    for (k = 0; k < n; k++)
        h = (h ^ (uint32_t)(synth_assist_q(tr, as_wd(k)) + 11)) * 0x01000193u;
    h = (h ^ (uint32_t)fx_held() ^ synth_assist_pending() << 1 ^ set.ctl[tr][1] << 8 ^ set.ctl[tr][2] << 16 ^ (uint32_t)to << 24) * 0x01000193u;
    if (h != seen) {
        seen = h;
        vw_mark(AS_SY - 3, 240 - AS_SY + 3);
    }
}

/* CHORD (SEL's second page), laid out as Yehnah's HARP screen (ui_lzpage.c graph_harp, without its pen line): the seven white chord
 * keys 32 px wide from x 8, the five black ones 20 px hanging from their top (after white 0 1 2 4 5); a chord's name stacked on its
 * key, its root first and the rest broken where a chord name reads (the white keys' from their foot, the black ones' from their top);
 * the sounding chord, and a key held, pressed in and tinted. Under them the plate: nine strings 24 px apart from x 12 with their note
 * and octave under, and the black keys' functions hanging between the strings (the bends -8 +8 -2 +2, L latch; F#4 GLD, the chord
 * glide, which Yehnah leaves blank) */
#define CK_Y 64
#define CK_WH 62
#define CK_BH 38
static void vw_ol(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)     /* a box's outline */
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}
/* a chord's name in lines: the root (a flat or sharp with it), the rest packed in lines of w px at the places a name breaks */
static uint32_t vw_cklines(const char *nm, int32_t w, char ln[4][10])
{
    const uint32_t r = nm[0] && (nm[1] == '#' || nm[1] == 'b') ? 2u : 1u;
    uint32_t n = 0, p, s = r, len = 0, i;
    while (nm[len])
        len++;
    for (i = 0; i < r; i++)
        ln[0][i] = nm[i];
    ln[0][r] = 0;
    n = 1;
    while (s < len && n < 4u) {
        uint32_t e = s + 1u, q;
        for (p = s + 1u; p <= len; p++) {                 /* the longest run of parts that goes in the width */
            const char c = nm[p], d = nm[p - 1u];
            const int dg = c >= '0' && c <= '9', dq = d >= '0' && d <= '9';
            if (p < len && c != '(' && c != '/' && d != ',' && !(c == 'a' && nm[p + 1u] == 'd') && c != 'M' &&
                !(c == 's' && nm[p + 1u] == 'u') && (dg == dq || d == '(' || c == ','))
                continue;
            {
                char b[10];
                for (q = s; q < p && q - s < 9u; q++)
                    b[q - s] = nm[q];
                b[q - s] = 0;
                if (e == s + 1u || text_w(&FONT_XS, b) <= w)
                    e = p;
                if (text_w(&FONT_XS, b) > w)
                    break;
            }
        }
        for (q = s; q < e && q - s < 9u; q++)
            ln[n][q - s] = nm[q];
        ln[n][q - s] = 0;
        while (ln[n][0] && text_w(&FONT_XS, ln[n]) > w) {   /* (cut to fit) */
            uint32_t z = 0;
            while (ln[n][z])
                z++;
            ln[n][z - 1u] = 0;
        }
        n++;
        s = e;
    }
    return n;
}
static void vw_ckname(const char *nm, int32_t x, int32_t w, int32_t y0, int32_t y1, int top, int32_t foot, int32_t gap, uint16_t fg)
{
    char ln[4][10];
    uint32_t n, i;
    int32_t h, y;
    n = vw_cklines(nm, w, ln);
    for (;;) {
        h = 12;                                           /* the root's line, the others' */
        for (i = 1; i < n; i++)
            h += 9;
        if (h <= y1 - y0 || n <= 1u)
            break;
        n--;                                              /* (does not go in: the last part left out) */
    }
    y = top ? y0 : y1 - h;
    for (i = 0; i < n; i++) {
        const int32_t lh = i ? 9 : 12;
        const felucca_font_t *f = i ? &FONT_XS : &FONT_T;
        const int32_t tw = text_w(f, ln[i]);
        if (!top && y < foot && tw > gap)                 /* (above the black keys' foot: only what goes between them) */
            ln[i][0] = 0;
        cv_text(x + (w - tw) / 2, y, f, ln[i], fg);
        y += lh;
    }
}
static void vw_pg_chord(uint32_t tr)
{
    static const uint8_t WH[12] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};     /* C .. B: a white key */
    const cr_crystal_t *g = CRYSTAL(tr);
    const uint16_t cw = g->main, cb = g->hi;
    const int32_t py0 = CK_Y + CK_WH + 6, py1 = py0 + 32, by = CK_Y + CK_WH + 4;
    uint32_t k, wi = 0, nb = 0, pass, ns = 0;
    uint8_t nt[SYN_NPLATE];
    if (!vw_in(PG_PAT, VW_CARDS - PG_PAT))
        return;
    synth_chord_plate(cur_chord, set.root, nt);
    for (pass = 0; pass < 2u; pass++)                     /* the chord keys: the white, the black over them */
        for (k = 0, wi = 0, nb = 0; k < SYN_CHORDS_A_SET; k++) {
            const uint32_t white = WH[(5u + k) % 12u];
            const int32_t on = (ui.keys >> k & 1u) || chord_id(k) == cur_chord;
            static const uint8_t BX[5] = {0, 1, 2, 4, 5};
            char nm[24];
            int32_t x, dy = on ? 1 : 0;
            if ((white ? 0u : 1u) != pass) {
                if (white)
                    wi++;
                else
                    nb++;
                continue;
            }
            synth_chord_name(chord_id(k), set.root, nm);
            if (white) {
                x = 8 + (int32_t)wi * 32;
                cv_rect(x + 1, CK_Y + dy, 30, CK_WH, on ? vw_mix(C_BLACK, cw, 56) : C_BLACK);
                vw_ol(x + 1, CK_Y + dy, 30, CK_WH, on ? cw : vw_mix(C_BLACK, cw, 110));
                vw_ckname(nm, x + 2, 28, CK_Y + 4 + dy, CK_Y + CK_WH - 3 + dy, 0, CK_Y + CK_BH + 2, 10, on ? C_WHITE : RGB(185, 195, 235));
                wi++;
            } else {
                x = 8 + ((int32_t)BX[nb % 5u] + 1) * 32 - 10;
                cv_rect(x, CK_Y - 1 + dy, 20, CK_BH, on ? vw_mix(C_BLACK, cb, 70) : vw_mix(C_BLACK, cb, 24));
                vw_ol(x, CK_Y - 1 + dy, 20, CK_BH, on ? cb : vw_mix(C_BLACK, cb, 120));
                vw_ckname(nm, x + 1, 18, CK_Y + 3 + dy, CK_Y + CK_BH - 3 + dy, 1, 0, 99, on ? C_WHITE : RGB(185, 195, 235));
                nb++;
            }
        }
    cv_rect(12, py0 - 3, 216, 1, vw_mix(C_BLACK, C_GRAY, 120));
    cv_rect(12, py1 + 3, 216, 1, vw_mix(C_BLACK, C_GRAY, 120));
    for (k = SYN_CHORDS_A_SET; k < 27u; k++) {            /* the plate: its strings (the white keys), and the black keys between them */
        const uint32_t white = WH[(5u + k) % 12u], down = ui.keys >> k & 1u;
        if (white) {
            uint32_t i, pl = 99;
            const int32_t x = 12 + (int32_t)ns * 24 + 12;
            for (i = 0; i < SYN_NPLATE; i++)
                pl = PLATE_K[i] == k ? i : pl;
            if (pl < SYN_NPLATE && nt[pl]) {
                char t[8], o[2];
                t[0] = 0;
                text_cat(t, PC_N[nt[pl] % 12u]);
                o[0] = (char)('0' + (int32_t)nt[pl] / 12 - 1);
                o[1] = 0;
                text_cat(t, o);
                if (down)
                    cv_rect(x - 4, py0, 9, py1 - py0, vw_mix(C_BLACK, cw, 50));
                cv_rect(x, py0, 1, py1 - py0, down ? cw : vw_mix(C_BLACK, cw, 150));
                cv_text(x - text_w(&FONT_XS, t) / 2, py1 + 5, &FONT_XS, t, down ? C_WHITE : RGB(150, 160, 210));
            }
            ns++;
        } else if (ns) {
            const int32_t x = 12 + (int32_t)ns * 24 - 9, on = down || (k == K_LATCH && ui.latch_on);
            const char *lab = k == K_GLIDE ? "GLD" : k == K_LATCH ? "L" : k == K_OCTDN ? "-8" : k == K_OCTUP ? "+8"
                            : k == K_TONEDN ? "-2" : "+2";
            cv_rect(x, by + (on ? 1 : 0), 18, 22, on ? vw_mix(C_BLACK, cb, 70) : vw_mix(C_BLACK, cb, 24));
            vw_ol(x, by + (on ? 1 : 0), 18, 22, on ? cb : vw_mix(C_BLACK, cb, 120));
            cv_text(x + 9 - text_w(&FONT_XS, lab) / 2, by + 5 + (on ? 1 : 0), &FONT_XS, lab, on ? C_WHITE : RGB(185, 195, 235));
        }
    }
}

static void vw_pg_mixer(void)
{
    uint32_t tr;
    for (tr = 0; tr < NT; tr++) {
        const cr_crystal_t *g = CRYSTAL(tr);
        char t[16];
        int32_t x = (int32_t)tr * 60, off = track_silent(tr), bx = x + 5, i, j;
        int32_t lit = (set.level[tr] - LVL_OFF) * MX_H / (LVL_MAX - LVL_OFF), snd = (set.send[tr] + 64) * MX_H / 127;
        int32_t ly = MX_Y0 + MX_H - lit;
        uint32_t m = mute_of(tr), z = cr_system(set.crystal[tr], set.ctl[tr][0]);
        uint16_t main = off ? C_DIM : g->main, hic = off ? C_DIM : g->hi, gray = vw_mix(C_BLACK, C_GRAY, 100);
        float rot = 0.03f + 0.02f * vw_hash((int32_t)set.crystal[tr], 7), sp = MX_SP, cx = (float)bx + MX_W * 0.5f,
              cy = (float)MX_Y0 + MX_H * 0.5f;
        float ax = cos_turns(rot) * sp * VW_SYS[z].a, ay = sin_turns(rot) * sp * VW_SYS[z].a;
        float bx_ = cos_turns(rot + VW_SYS[z].gam) * sp * VW_SYS[z].b, by_ = sin_turns(rot + VW_SYS[z].gam) * sp * VW_SYS[z].b;
        if (!vw_in(PG_PAT, VW_CARDS - PG_PAT))
            continue;
        cv_rect(bx, MX_Y0, MX_W, MX_H, vw_mix(C_BLACK, main, 24));
        for (j = -8; j <= 8; j++)                         /* the lattice: each cell's two edges, and its diagonal */
            for (i = -8; i <= 8; i++) {
                float px = cx + ax * (float)i + bx_ * (float)j, py = cy + ay * (float)i + by_ * (float)j;
                float x1 = px + ax, y1 = py + ay, x2 = px + bx_, y2 = py + by_, x3 = x1 + bx_, y3 = y1 + by_;
                vw_mx_line(px, py, x1, y1, bx, ly, gray, hic);
                vw_mx_line(px, py, x2, y2, bx, ly, gray, hic);
                if (VW_SYS[z].diag && VW_SYS[z].gam < 0.25f)
                    vw_mx_line(x1, y1, x2, y2, bx, ly, gray, hic);
                else if (VW_SYS[z].diag)
                    vw_mx_line(px, py, x3, y3, bx, ly, gray, hic);
            }
        cv_rect(bx, ly, MX_W, 1, off ? C_DIM : C_WHITE);  /* the level */
        cv_rect(bx + MX_W + 2, MX_Y0, 3, MX_H, vw_mix(C_BLACK, main, 50));   /* SPACE */
        cv_rect(bx + MX_W + 2, MX_Y0 + MX_H - snd, 3, snd, vw_mix(C_BLACK, hic, 200));
        {                                                 /* the pan: a dot on a line */
            int32_t py = MX_Y0 + MX_H + 8, px = bx + MX_W / 2 - 2 + set.pan[tr] * 20 / 64;
            cv_rect(bx, py + 1, MX_W, 1, vw_mix(C_BLACK, main, 120));
            cv_rect(bx + MX_W / 2 - 1, py - 1, 1, 5, C_GRAY);
            cv_rect(px - 2, py - 1, 5, 5, off ? C_DIM : C_WHITE);
        }
        if (m) {
            t[0] = 0;
            text_cat(t, MUTE_N[m]);
        } else {
            level_text(tr, t);
        }
        cv_text(bx + MX_W / 2 - text_w(&FONT_T, t) / 2, MX_Y0 + MX_H + 17, &FONT_T, t,
                m == 2u ? C_REC : m ? RGB(255, 226, 122) : off ? C_DIM : C_WHITE);
    }
}

/* the SAVE pages' pictures (song/song.c): PROJECT the five sections (EMPTY, USED, NOW: playing; the one picked
 * framed); ARRANGE the rows as a strip, each as long as its bars (the one on framed, the one playing lit, the
 * playhead), END after them; TRIM a lane a track over the rows, the cuts dark, the part framed */
static uint32_t sg_view_sig(void)                     /* what the pictures show */
{
    const song_t *g = song_cur();
    const uint8_t *b = (const uint8_t *)g;
    uint32_t h = 2166136261u ^ sidx.cur, i;
    for (i = 0; i < sizeof *g; i++)
        h = (h ^ b[i]) * 16777619u;
    h = (h ^ sec_used[sidx.cur]) * 16777619u;
    h = (h ^ (uint32_t)(live.cur + 1) ^ (uint32_t)(live.req + 1) << 4 ^ (uint32_t)ch.running << 8 ^ (uint32_t)ch.row << 9 ^
         (uint32_t)ch.loop << 14 ^ live.srec << 15 ^ live.mode << 17) * 16777619u;
    h = (h ^ ui.sg_sect ^ (uint32_t)ui.arr_row << 4 ^ (uint32_t)ui.trim_tr << 10 ^ (uint32_t)ui.trim_row << 12 ^
         (uint32_t)ui.arr_sect << 18 ^ (uint32_t)ui.arr_bars << 21) * 16777619u;
    return h;
}
static void vw_pg_song(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    const song_t *g = song_cur();
    int playing = ch.running && !ch.loop;
    uint32_t r, tot = 0, at = 0;
    char t[48], w[16];
    for (r = 0; r < g->n; r++)
        tot += g->row[r].bars;
    if (pg == PG_PROJECT && vw_in(SG_Y + 4, 40)) {
        for (r = 0; r < APP_NSECT; r++) {
            int32_t x = 10 + (int32_t)r * 45, y = SG_Y + 6, used = sec_is_used(r), now = live.cur == (int8_t)r;
            char l[2] = {(char)('A' + r), 0};
            cv_rect(x, y, 40, 32, now ? c->main : used ? C_LINE : RGB(30, 34, 52));
            if (r == ui.sg_sect) {
                cv_rect(x - 2, y - 2, 44, 2, C_WHITE);
                cv_rect(x - 2, y + 32, 44, 2, C_WHITE);
                cv_rect(x - 2, y, 2, 32, C_WHITE);
                cv_rect(x + 40, y, 2, 32, C_WHITE);
            }
            cv_text(x + 15, y + 4, &FONT_B, l, now ? C_BLACK : used ? C_WHITE : C_GRAY);
            cv_text(x + 4, y + 21, &FONT_XS, now ? "NOW" : used ? "USED" : "EMPTY", now ? C_BLACK : C_GRAY);
        }
    } else if (pg == PG_ARRANGE && vw_in(SG_Y + 10, 30)) {
        uint32_t span = tot + (ui.arr_row >= g->n ? ui.arr_bars : 0u);
        int32_t y = SG_Y + 14;
        if (!span)
            span = 1;
        for (r = 0; r < g->n; r++) {
            int32_t a = 8 + (int32_t)(at * 210u / span), b = 8 + (int32_t)((at + g->row[r].bars) * 210u / span);
            char l[2] = {(char)('A' + g->row[r].sec), 0};
            int lit = playing && ch.row == r;
            cv_rect(a, y, b - a - 1, 16, lit ? c->main : sec_is_used(g->row[r].sec) ? C_LINE : C_REC);
            if (r == ui.arr_row)
                cv_rect(a, y + 18, b - a - 1, 2, C_WHITE);
            if (b - a > 9)
                cv_text(a + 2, y + 3, &FONT_XS, l, lit ? C_BLACK : C_WHITE);
            at += g->row[r].bars;
        }
        if (ui.arr_row >= g->n) {                     /* END: the row OCT+ would add, a ghost */
            int32_t a = 8 + (int32_t)(at * 210u / span);
            cv_rect(a, y + 18, 230 - a, 2, C_WHITE);
        }
        end_text(g->end, w);
        cv_text(222 - text_w(&FONT_XS, w) + 10, y - 12, &FONT_XS, w, C_GRAY);
        if (playing && seq_pos() >= 0) {              /* the playhead: the row's bars gone by */
            uint32_t before = 0, done;
            for (r = 0; r < ch.row && r < g->n; r++)
                before += g->row[r].bars;
            done = ch.row < g->n && ch.remaining <= g->row[ch.row].bars ? g->row[ch.row].bars - ch.remaining : 0u;
            cv_rect(8 + (int32_t)((before + done) * 210u / span), y - 2, 2, 20, C_WHITE);
        }
    } else if (pg == PG_TRIM && vw_in(SG_Y, 52) && g->n) {
        for (tr = 0; tr < NT; tr++) {
            int32_t y = SG_Y + 2 + (int32_t)tr * 12;
            at = 0;
            cv_text(2, y, &FONT_XS, tr == ui.trim_tr ? ">" : " ", C_WHITE);
            for (r = 0; r < g->n; r++) {
                const song_row_t *w2 = &g->row[r];
                int32_t a = 10 + (int32_t)(at * 222u / tot), b = 10 + (int32_t)((at + w2->bars) * 222u / tot);
                int32_t ca = (int32_t)(w2->cut[tr][0] * (uint32_t)(b - a) / w2->bars), cb = (int32_t)(w2->cut[tr][1] * (uint32_t)(b - a) / w2->bars);
                int lit = playing && ch.row == r;
                if (ca + cb < b - a - 1)
                    cv_rect(a + ca, y, b - a - 1 - ca - cb, 9, lit ? c->main : tr == ui.trim_tr ? C_LINE : RGB(60, 66, 96));
                if (r == ui.trim_row % g->n && tr == ui.trim_tr) {
                    cv_rect(a, y - 1, b - a - 1, 1, C_WHITE);
                    cv_rect(a, y + 9, b - a - 1, 1, C_WHITE);
                }
                at += w2->bars;
            }
        }
    }
    if (!vw_in(PG_INFO, 14))
        return;
    t[0] = 0;                                         /* the small line: what plays, what OCT+ / PLAY do */
    if (live.srec)
        text_cat(t, live.srec == 2u ? "SONG REC " : "SONG REC NEXT BAR ");
    if (ch.running && ch.loop)
        text_cat(t, "CHAIN ");
    else if (playing)
        text_cat(t, "SONG ");
    if (live.cur >= 0) {
        sec_letter((uint32_t)live.cur, w);
        text_cat(t, w);
        text_cat(t, " ");
    }
    if (live.req >= 0) {
        text_cat(t, "> ");
        sec_letter((uint32_t)live.req, w);
        text_cat(t, w);
        text_cat(t, " ");
    }
    if (!t[0]) {
        int_text((int32_t)g->n, w);
        text_cat(t, w);
        text_cat(t, g->n == 1u ? " ROW " : " ROWS ");
        int_text((int32_t)tot, w);
        text_cat(t, w);
        text_cat(t, " BARS");
    }
    cv_text(8, PG_INFO, &FONT_T, t, RGB(185, 195, 235));
    {
        const char *m = pg == PG_ARRANGE ? "OCT+ INSERT" : pg == PG_TRIM ? "PLAY SONG"
                        : ui.sg_act3 || ui.sg_act4 ? "OCT+ GO" : sec_is_used(ui.sg_sect) ? "PLAY HEAR IT" : "";
        cv_text(232 - text_w(&FONT_T, m), PG_INFO, &FONT_T, m, C_HI);
    }
}


static void vw_pg_over(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    uint32_t k, i;
    char t[48], w[32];
    const char *n;
    int32_t b, x, o = set.oct[tr];
    if (pg == PG_GLO) {
        vw_glo_over(tr);
        return;
    }
    if (pg == PG_ASSIST) {
        vw_as_over(tr);
        return;
    }
    if (pg == PG_ARP) {
        vw_glo_over(tr);
        return;
    }
    if (vw_cards_page(pg)) {
        for (k = 0; k < 4u; k++) {                        /* the cards' small words (their big ones are ink) */
            int32_t cx, cy, cw, ch;
            vw_card_at(pg, k, &cx, &cy, &cw, &ch);
            if (!vw_in(cy, 18))
                continue;
            pg_card(tr, pg, k, &n, w, &b);
            vw_klabel(cx, cy + 2, k, n, c->main);
        }
        if (pg == PG_TRACKS) {
            vw_pg_tracks();
        } else if (pg == PG_MIXER) {
            vw_pg_mixer();
        } else if (pg == PG_BEND) {
            vw_pg_chord(tr);
        } else if (vw_seq_page(pg)) {
            vw_pg_roll(tr, pg);
        } else if (vw_song_page(pg)) {
            vw_pg_song(tr, pg);
        } else if (vw_in(PG_INFO - 2, 17)) {              /* the keys, the next chord, the CPU */
            uint32_t cpu = plat_cpu_pct(), xr = plat_xruns() - cpu_xr0;
            t[0] = 0;
            text_cat(t, plain_keys(tr) ? "KEYS" : CR_CHORDY(ROLE(tr)) ? (ui.latch_on ? "HARP LATCH" : "HARP")
                        : ROLE(tr) == CR_DRUMS ? "KIT" : KM_NAME[set.kmode[tr]]);
            text_cat(t, o < 0 ? " -" : " +");
            int_text(o < 0 ? -o : o, w);
            text_cat(t, w);
            x = cv_text(8, PG_INFO, &FONT_T, t, RGB(185, 195, 235));
            if (map_chord != cur_chord) {                 /* the next chord, as the bass and lead already see it */
                synth_chord_name(map_chord, set.root, w);
                x = cv_text(x + 10, PG_INFO, &FONT_T, "> ", RGB(130, 145, 200));
                x = cv_text(x, PG_INFO, &FONT_T, w, C_WHITE);
            }
            if (FM1B_BLE)
                cv_text(x + 10, PG_INFO, &FONT_T, "BLE", plat_ble_connected() ? C_HI : RGB(90, 100, 150));
            t[0] = 0;
            int_text((int32_t)cpu, w);
            text_cat(t, w);
            text_cat(t, "%");
            if (xr) {
                text_cat(t, " !");
                int_text((int32_t)xr, w);
                text_cat(t, w);
            }
            x = 232 - text_w(&FONT_B, t);                 /* (16 px: the user's, 2026-11-26) */
            cv_text(x, PG_INFO - 2, &FONT_B, t,
                    xr || cpu >= 85u ? C_REC : cpu >= 70u ? RGB(255, 176, 32) : RGB(130, 145, 200));
        }
    } else if (pg == PG_LAYER || pg == PG_SLAYER || pg == PG_HLAYER) {   /* a held layer: its keys as a grid */
        vw_lgrid_over(tr, pg);
    } else if (pg == PG_ASK) {
        const char *q = ask_text();
        cv_text((240 - text_w(&FONT_B, q)) / 2, 104, &FONT_B, q, C_WHITE);
        cv_text((240 - text_w(&FONT_XS, "OCT+ YES    OCT- NO")) / 2, 132, &FONT_XS, "OCT+ YES    OCT- NO", C_HI);
    }
}

/* the panels' still ink, into the cache over the lattice: the head and the bars darkened, the cards (darkened, their
 * outlines, big words and bars), the pattern's panel */
static void vw_panels(uint32_t tr)
{
    uint32_t i, k;
    int32_t r;
    if (vw_pr_mode()) {
        vw_pr_panels(tr);
        return;
    }
    if (vw_page() == PG_EDIT) {
        vw_ed_panels(tr);
        return;
    }
    if (vw_page() == PG_GLO || vw_page() == PG_ARP) {
        vw_ed_panels(tr);
        return;
    }
    if (vw_page() == PG_ASSIST) {
        vw_as_panels();
        return;
    }
    if (vw_page() != PG_CRYSTAL) {
        vw_pg_panels(tr, vw_page());
        return;
    }
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    for (k = 0; k < 4u; k++) {                            /* K1..K4: a card each */
        float cx = 4.5f + (float)k * 58.0f, cy = (float)VW_CARDS + 0.5f, by = cy + (float)VW_CARD_H - 4.5f,
              bw = (float)VW_CARD_W - 13.0f;
        uint32_t v = k ? vw_bctl[k - 1u] : vw_bgem;      /* (K2..K4: ctl[0..2]) */
        const char *w;
        char s[24];
        if (!vw_in((int32_t)cy, VW_CARD_H + 1))
            continue;
        vw_dim((int32_t)cx, (int32_t)cy, VW_CARD_W, VW_CARD_H, 70u);
        vw_rrect(cx, cy, VW_CARD_W - 1.0f, VW_CARD_H - 1.0f, 4.0f, 0.36f);
        if (k == 1u) {                                    /* (PATTERN: OFF when none is chosen) */
            ctl_text(tr, k, s);
            w = s;
        } else {
            w = ctl_word(tr, k);
        }
        vw_cardword(cx + 4.0f, cy + 19.0f, (float)VW_CARD_W - 9.0f, w, v || k == 0u ? 0.97f : 0.4f);
        if (k == 0u) {                                    /* the gem: its nine places */
            for (i = 0; i < CR_NCRYSTALS; i++) {
                float sx = cx + 6.0f + (float)i * (bw / (float)(CR_NCRYSTALS - 1u));
                g_disc(sx, by, i == v ? 2.0f : 1.1f, i == v ? 0.7f : 0.3f);
            }
        } else if (k == 1u) {                             /* a choice: its places */
            uint32_t pv = v ? (v - 1u) / CR_NRHY + 1u : 0u;   /* (the pattern's place; its rhythm in the words) */
            for (i = 0; i <= CR_NPAT; i++) {
                float sx = cx + 6.0f + (float)i * (bw / (float)CR_NPAT);
                g_disc(sx, by, i == pv ? 2.0f : 1.1f, i == pv ? 0.7f : i < pv ? 0.46f : 0.22f);
            }
        } else {
            g_line(cx + 6.0f, by, cx + 6.0f + bw, by, 2.6f, 0.2f);
            if (v)
                g_line(cx + 6.0f, by, cx + 6.0f + bw * (float)v / 127.0f, by, 2.6f, 0.66f);
        }
    }
    if (vw_in(VW_TABS, VW_TABS_H))
        vw_dim(0, VW_TABS, 240, VW_TABS_H, 40u);
#if VW_STATS
    if (vw_in(152, 28))                                   /* (the readout's backing: the lattice nearly gone behind it) */
        vw_dim(4, 152, 170, 28, 16u);
#endif
    g_origin(0.0f, 0.0f);
}

/* spark i at time t (the user, 2026-11-29: floating about at random, behind the lattice): each lives 3..5 s,
 * fading in and out, at a place and a drift the dice give each life; 0 when it is out of the open band */
static float vw_spark_at(uint32_t i, float t, float *x, float *y)
{
    const float life = 3.0f + 2.0f * vw_hash((int32_t)i, 21), c = t / life + vw_hash((int32_t)i, 22);
    const int32_t n = (int32_t)c, k = (int32_t)i * 977 + n;
    const float u = c - (float)n, ang = vw_hash(k, 3), v = (4.0f + 10.0f * vw_hash(k, 4)) * life * u;
    *x = vw_hash(k, 1) * 240.0f + cos_turns(ang) * v;
    *y = (float)VW_OPEN0 + 4.0f + vw_hash(k, 2) * (float)(VW_OPEN1 - VW_OPEN0 - 8) + sin_turns(ang) * v;
    return *y < (float)VW_OPEN0 + 2.0f || *y > (float)VW_OPEN1 - 2.0f ? 0.0f : sin_turns(0.5f * u);
}

/* a spark drawn behind: a soft dot at (x, y), as bright as a, only where the ink under it is darker than the lines */
static void vw_spark_dot(float x, float y, float a)
{
    int32_t px, py, x0 = (int32_t)x - 2, y0 = (int32_t)y - 2;
    for (py = y0; py <= y0 + 4; py++) {
        uint8_t *row;
        if (py < vw_y0 || py >= vw_y0 + vw_hb)
            continue;
        row = vw_ink + (py - vw_y0) * 240;
        for (px = x0; px <= x0 + 4; px++) {
            float dx = (float)px + 0.5f - x, dy = (float)py + 0.5f - y, cov = 1.0f - (dx * dx + dy * dy) * (1.0f / 3.2f);
            uint32_t v;
            if (px < 0 || px >= 240 || cov <= 0.0f || row[px] >= 60u)   /* (a line there: the spark behind it) */
                continue;
            v = (uint32_t)(229.0f * a * (cov > 1.0f ? 1.0f : cov));
            if (v > row[px])
                row[px] = (uint8_t)v;
        }
    }
}


/* ---- a note's light (VW_NOTEFX 1): a flash at the lattice point nearest its pitch, and light running out along the four bonds
 * from it, 3 hops, a tail behind the head. A few small boxes redrawn (partial-width blits), not the open band's rows. Its state
 * (age) moves every VW_NFX_STEP_MS; every drawing uses that age, so a redraw of any box shows the same picture. */
static const int8_t VW_FXD[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static int vw_fx_node(int32_t i, int32_t j, float *x, float *y)
{
    if (vw_node_z == 0xFFu || i < -VW_R || i > VW_R + 1 || j < -VW_R || j > VW_R + 1)
        return 0;
    *x = VW_UQ(vw_nx[i + VW_R][j + VW_R]);
    *y = VW_UQ(vw_ny[i + VW_R][j + VW_R]);
    return 1;
}
/* the point u hops along bond d from a note's node */
static int vw_fx_at(uint32_t f, uint32_t d, float u, float *x, float *y)
{
    const int32_t k = (int32_t)u, i = vw_fx[f].i + VW_FXD[d][0] * k, j = vw_fx[f].j + VW_FXD[d][1] * k;
    float x0, y0, x1, y1;
    const float fr = u - (float)k;
    if (!vw_fx_node(i, j, &x0, &y0) || !vw_fx_node(i + VW_FXD[d][0], j + VW_FXD[d][1], &x1, &y1))
        return 0;
    *x = x0 + (x1 - x0) * fr;
    *y = y0 + (y1 - y0) * fr;
    return 1;
}
/* the light's tail and head along its bonds at an age (hops; 0 if it is not on yet / is over) */
static int vw_fx_span(uint32_t age, float *tail, float *head)
{
    const float hu = (float)age * VW_NFX_SPEED;
    *head = hu > (float)VW_NFX_HOPS ? (float)VW_NFX_HOPS : hu;
    *tail = hu - VW_NFX_TAIL > 0.0f ? hu - VW_NFX_TAIL : 0.0f;
    return *tail < *head;
}
static void vw_fx_put(int32_t x, int32_t y, uint32_t v)
{
    uint8_t *row;
    if (x < vw_cx0 || x >= vw_cx1 || y < vw_y0 || y >= vw_y0 + vw_hb || y < VW_OPEN0 || y >= VW_OPEN1)
        return;
    row = vw_ink + (y - vw_y0) * 240 + x;
    if (v > *row)
        *row = (uint8_t)(v > 255u ? 255u : v);
}
static void vw_fx_dot(float x, float y, float rad, float a)   /* a soft dot of ink, as bright as a (0..1) */
{
    const int32_t r = (int32_t)rad + 1, cx = (int32_t)x, cy = (int32_t)y;
    int32_t px, py;
    for (py = cy - r; py <= cy + r; py++) {
        if (py < vw_y0 || py >= vw_y0 + vw_hb || py < VW_OPEN0 || py >= VW_OPEN1)
            continue;
        for (px = cx - r; px <= cx + r; px++) {
            const float dx = (float)px + 0.5f - x, dy = (float)py + 0.5f - y, cov = 1.0f - (dx * dx + dy * dy) / (rad * rad);
            if (cov > 0.0f)
                vw_fx_put(px, py, (uint32_t)(112.0f + 117.0f * a * (cov > 1.0f ? 1.0f : cov)));
        }
    }
}
static void vw_fx_draw(void)
{
    uint32_t f, d;
    for (f = 0; f < VW_NFX; f++) {
        float tail, head, a;
        const uint32_t age = vw_fx[f].age;
        if (!vw_fx[f].on)
            continue;
        {
            const float fa = (float)age / (float)VW_NFX_MS;
            a = (float)vw_fx[f].v * (1.0f / 255.0f) * (1.0f - fa * fa);   /* (full for a while, then gone) */
        }
        if (!vw_fx_span(age, &tail, &head))
            continue;
        for (d = 0; d < 4u; d++) {
            float u, x, y;
            int32_t bx0 = 10000, by0 = 10000, bx1 = -10000, by1 = -10000;
            for (u = tail;; u = (float)((int32_t)u + 1) < head ? (float)((int32_t)u + 1) : head) {   /* (the bond's box: skipped if the run is not in it) */
                if (!vw_fx_at(f, d, u, &x, &y))
                    break;
                bx0 = (int32_t)x < bx0 ? (int32_t)x : bx0;
                bx1 = (int32_t)x > bx1 ? (int32_t)x : bx1;
                by0 = (int32_t)y < by0 ? (int32_t)y : by0;
                by1 = (int32_t)y > by1 ? (int32_t)y : by1;
                if (u >= head)
                    break;
            }
            if (bx1 < vw_cx0 - 2 || bx0 > vw_cx1 + 2 || by1 < vw_y0 - 2 || by0 > vw_y0 + vw_hb + 2)
                continue;
            for (u = tail; u <= head; u += 0.02f) {       /* (about a pixel a step) */
                float x, y;
                const float q = (u - tail) / (head - tail + 0.001f);
                int32_t px, py;
                if (!vw_fx_at(f, d, u, &x, &y))
                    break;
                {                                         /* (a line a pixel wide, as the lattice's own: the point's share to each pixel round it, the
                                                           * strongest at full light) */
                    const float fx = x - 0.5f, fy = y - 0.5f, ix = (float)(int32_t)(fx < 0.0f ? fx - 1.0f : fx), iy = (float)(int32_t)(fy < 0.0f ? fy - 1.0f : fy);
                    const float wx = fx - ix, wy = fy - iy, lit = a * (0.35f + 0.65f * q);
                    float w[4] = {(1.0f - wx) * (1.0f - wy), wx * (1.0f - wy), (1.0f - wx) * wy, wx * wy}, m = 0.0f;
                    uint32_t k;
                    px = (int32_t)ix;
                    py = (int32_t)iy;
                    for (k = 0; k < 4u; k++)
                        m = w[k] > m ? w[k] : m;
                    for (k = 0; k < 4u; k++)
                        if (w[k] > 0.3f * m)
                            vw_fx_put(px + (int32_t)(k & 1u), py + (int32_t)(k >> 1), (uint32_t)(112.0f + 117.0f * lit * w[k] / m));
                }
            }
        }
    }
}

/* a run's moving ink over its copied cache: the ripples and the sparks (in the open band only), a lit card's outline,
 * the pattern's cells and notes (the playhead moves them) */
static void vw_moving(uint32_t tr)
{
    uint32_t i, now = plat_ms();
    vw_cw_draw();                                         /* (a card's scrolling word) */
    if (!vw_open_page(vw_page()))                         /* (a panel over the open band: nothing moves there) */
        return;
    int32_t ya = vw_y0 > VW_OPEN0 ? vw_y0 : VW_OPEN0, yb = vw_y0 + vw_hb < VW_OPEN1 ? vw_y0 + vw_hb : VW_OPEN1;
    if (ya < yb) {                                        /* the open band's rows of this run: the ink narrowed to them */
        uint8_t *ink0 = vw_ink;
        int32_t y00 = vw_y0, hb0 = vw_hb, any = 0;
        for (i = 0; i < VW_PULSES; i++)
            any |= vw_pulse[i].a > 0.0f;
        vw_ink = ink0 + (ya - y00) * 240;
        vw_y0 = ya;
        vw_hb = yb - ya;
        g_target((uint32_t *)(void *)vw_ink);
        g_fb_rows = (int)vw_hb;
        if (any)
            vw_lattice();
        g_origin(0.0f, (float)-vw_y0);
        for (i = 0; i < vw_nspark; i++) {                 /* the sparks, where they are now */
            float x, y, a = vw_spark_at(i, vw_t, &x, &y);
            if (a > 0.02f)
                vw_spark_dot(x, y, a);
        }
        g_origin(0.0f, 0.0f);
        vw_ink = ink0;
        vw_y0 = y00;
        vw_hb = hb0;
        g_target((uint32_t *)(void *)vw_ink);
        g_fb_rows = (int)vw_hb;
    }
#if VW_NOTEFX
    vw_fx_draw();
#endif
    g_origin(0.0f, (float)-vw_y0);
    g_mode(G_MAX);
    if (ui.touched < 4u && now - ui.touched_at < 1500u) {   /* a card turned a moment ago: its outline lit */
        int32_t x, y, cw, ch;
        vw_card_at(vw_page(), ui.touched, &x, &y, &cw, &ch);
        if (vw_in(y, ch + 1))
            vw_rrect((float)x + 0.5f, (float)y + 0.5f, (float)cw - 1.0f, (float)ch - 1.0f, 4.0f, 0.66f);
    }
    g_origin(0.0f, 0.0f);
}

static uint16_t vw_mix(uint16_t a, uint16_t b, uint32_t t)   /* a towards b, t 0..256 */
{
    uint32_t ar = a >> 11, ag = a >> 5 & 63u, ab = a & 31u, br = b >> 11, bg = b >> 5 & 63u, bb = b & 31u;
    return (uint16_t)(((ar * (256u - t) + br * t) >> 8) << 11 | ((ag * (256u - t) + bg * t) >> 8) << 5 |
                      ((ab * (256u - t) + bb * t) >> 8));
}

/* the overlays' text, over the coloured ink (screen coordinates; the canvas holds the run's rows, the rest clipped) */
/* a role's symbol, 12 x 10 from (x, y), in col (the user, 2026-11-29: the role a symbol, not a word, in the head):
 * CHORDS three stacked bars, BASS one thick bar low, LEAD a note, DRUMS four pads */
static void vw_role_sym(int32_t x, int32_t y, uint32_t role, uint16_t col)
{
    switch (role) {
    case CR_CHORDS:
        cv_rect(x, y, 12, 2, col);
        cv_rect(x, y + 4, 12, 2, col);
        cv_rect(x, y + 8, 12, 2, col);
        break;
    case CR_GUITAR:                                   /* GUITAR: the bars of CHORDS, strummed (each one shorter) */
        cv_rect(x, y, 12, 2, col);
        cv_rect(x + 2, y + 4, 10, 2, col);
        cv_rect(x + 4, y + 8, 8, 2, col);
        break;
    case CR_BASSR:
        cv_rect(x, y + 6, 12, 4, col);
        cv_rect(x, y + 2, 2, 4, col);
        break;
    case CR_LEADR:
        cv_rect(x + 1, y + 6, 5, 4, col);
        cv_rect(x + 5, y, 2, 8, col);
        cv_rect(x + 7, y, 4, 2, col);
        cv_rect(x + 9, y + 2, 2, 2, col);
        break;
    default:
        cv_rect(x, y, 5, 4, col);
        cv_rect(x + 7, y, 5, 4, col);
        cv_rect(x, y + 6, 5, 4, col);
        cv_rect(x + 7, y + 6, 5, 4, col);
        break;
    }
}

/* the head's first line, left: the track's preset, large where it fits (the user, 2026-11-30: no gem, no symbol) */
static void vw_head_preset(uint32_t tr, int32_t room)
{
    const char *pn = synth_preset_name(INST(tr)->engine, set.preset[tr]);
    if (VW_HX + text_w(&FONT_B, pn) <= room)
        cv_text(VW_HX, 4, &FONT_B, pn, C_WHITE);
    else
        cv_text(VW_HX, 6, &FONT_XS, pn, C_WHITE);
}

/* the settings pages' own heads (the user, 2026-11-30: where it makes sense): the page's name, its place on the right,
 * under the name the track and its preset (GLO: all the tracks) */
static int vw_own_head(uint32_t pg) { return pg == PG_SCALE || pg == PG_BEND || vw_seq_page(pg) || vw_song_page(pg); }
static void vw_head_own(uint32_t tr, uint32_t pg)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    char t[40], s[24], m[12];
    int32_t x;
    t[0] = 0;
    s[0] = 0;
    if (ui.sec == S_SEQ)
        text_cat(t, "SEQ ");
    else if (ui.sec == S_SONG)
        text_cat(t, "SAVE ");
    text_cat(t, PAGE_N[ui.sec][ui.page[ui.sec] % SEC_NP[ui.sec]]);
    cv_text(VW_HX, 4, &FONT_B, t, c->hi);
    m[0] = 0;
    if (pg == PG_SCALE || pg == PG_BEND) {                          /* the root, and the chord set */
        text_cat(m, PC_N[set.root]);
        synth_chord_set_name(set.chord_set, s);
    } else if (pg == PG_GLO) {                            /* the row: 3 OF 5 */
        const uint32_t n = NGROW;
        int_text((int32_t)ui.grow + 1, m);
        text_cat(s, "OF ");
        int_text((int32_t)n, s + 3);
    } else if (vw_seq_page(pg)) {                         /* the step under the cursor: 5 OF 16 */
        int_text((int32_t)sp_cur(tr) + 1, m);
        text_cat(s, "OF ");
        int_text((int32_t)sp_steps(tr), s + 3);
    } else {                                              /* the section */
        m[0] = (char)('A' + ui.sg_sect);
        m[1] = 0;
        text_cat(s, "SECTION");
    }
    cv_text(234 - text_w(&FONT_M, m), 1, &FONT_M, m, C_WHITE);
    cv_text(234 - text_w(&FONT_T, s), 27, &FONT_T, s, RGB(185, 195, 235));
    if (pg == PG_GLO) {
        cv_text(VW_HX, 26, &FONT_XS, "ALL TRACKS", RGB(150, 160, 210));
    } else {
        const char *pn = synth_preset_name(INST(tr)->engine, set.preset[tr]);
        t[0] = 'T';
        t[1] = (char)('1' + tr);
        t[2] = 0;
        x = cv_text(VW_HX, 26, &FONT_XS, t, TR_RGB[tr]) + 8;
        cv_text(x, 26, text_w(&FONT_XS, pn) + x <= 190 ? &FONT_XS : &FONT_T, pn, C_WHITE);
    }
}

static void vw_over(uint32_t tr)
{
    const cr_crystal_t *c = CRYSTAL(tr);
    uint32_t i, k;
    char t[32], s[24];
    int32_t x, sw;
    if (vw_own_head(vw_page()) && vw_in(0, VW_HEAD - VW_TABS_H))
        vw_head_own(tr, vw_page());
    else if (!vw_pr_mode() && vw_page() != PG_EDIT && vw_page() != PG_GLO && vw_page() != PG_ARP && vw_in(0, VW_HEAD - VW_TABS_H)) {   /* the head, the same on CRYSTAL, TRACKS, MIXER (and the pages without their own) (the user, 2026-11-30): the
                                                           * preset and the chord (or the note held), under them the track,
                                                           * the tempo, the chord set. No page's title, no messages */
        s[0] = 0;
        if (CR_CHORDY(ROLE(tr))) {                      /* CHORDS: the chord (the plate's notes not shown: the user, 2026-11-30) */
            synth_chord_name(cur_chord, set.root, s);
        } else if (ROLE(tr) != CR_DRUMS) {                /* the others (the user, 2026-11-30): this track's last note, kept
                                                           * after it is let go, not the chord */
            uint32_t n = vw_ev_n[tr];
            if (n) {
                uint32_t nt = vw_ev_note[tr][(n - 1u) & 7u];
                text_cat(s, PC_N[nt % 12u]);
                int_text((int32_t)nt / 12 - 1, t);
                text_cat(s, t);
            } else {
                text_cat(s, "--");
            }
        }
        {                                                 /* large, in the gem's bright colour; a long name a smaller face */
            const felucca_font_t *cf = text_w(&FONT_L, s) <= 84 ? &FONT_L : text_w(&FONT_M, s) <= 84 ? &FONT_M : &FONT_B;
            sw = text_w(cf, s);
            cv_text(234 - sw, cf == &FONT_L ? 2 : 4, cf, s, c->hi);
        }
        vw_head_preset(tr, 234 - sw - 8);
        t[0] = 'T';
        t[1] = (char)('1' + tr);
        t[2] = 0;
        x = cv_text(VW_HX, 26, &FONT_XS, t, TR_RGB[tr]) + 6;
        if (ROLE(tr) != CR_DRUMS) {                       /* the octave (DRUMS' OCT is the style, on its card) */
            t[0] = 0;
            text_cat(t, "OCT ");
            if (set.oct[tr] > 0)
                text_cat(t, "+");
            int_text(set.oct[tr], s);
            text_cat(t, s);
            x = cv_text(x, 26, &FONT_XS, t, c->main) + 8;
        }
        int_text(set.tempo, t);
        text_cat(t, " BPM");
        x = cv_text(x, 26, &FONT_XS, t,
                    seq_recording() || seq_armed() >= 0 || seq_counting() ? C_REC : seq_playing() ? C_GO : RGB(130, 145, 200)) + 10;
        synth_chord_set_name(set.chord_set, t);
        text_cat(t, " ");
        text_cat(t, PC_N[set.root]);
        cv_text(x, 26, &FONT_T, t, RGB(185, 195, 235));   /* (always the small face: it does not change with the chord) */
    }
    if (vw_pr_mode()) {
        vw_pr_over(tr);
        goto tabs;
    }
    if (vw_page() == PG_EDIT) {
        vw_ed_over(tr);
        goto tabs;
    }
    if (vw_page() != PG_CRYSTAL) {
        vw_pg_over(tr, vw_page());
        goto tabs;
    }
    for (k = 0; k < 4u; k++) {                            /* K1..K4: a card's small words (its big one is ink) */
        int32_t cx = 4 + (int32_t)k * 58, cy = VW_CARDS;
        uint32_t v = card_v(tr, k);
        if (!vw_in(cy, 18))
            continue;
        vw_klabel(cx, cy + 2, k, k != 1u || !v ? CTL_NAME[k] : CR_ZONE_NAME[cr_system(set.crystal[tr], v)],
                  c->main);                                  /* (K2: the pattern's system; one row: the corner's 6/9, 3/10, OFF gone; the places
                                                         * and the word's dimming show them) */
    }
tabs:
    if (!vw_in(VW_TABS, VW_TABS_H))
        goto stats;
    {                                                     /* the pages, centred under the head */
        int32_t w = 0, gap = 10;
        if (ED_SEC(ui.sec) || vw_page() == PG_GLO || vw_page() == PG_ARP)   /* (EDIT ENV LFO GLO ARP: the band is in the head, vw_ed_tabs) */
            goto stats;
        for (i = 0; i < SEC_NP[ui.sec]; i++)
            w += text_w(&FONT_XS, PAGE_N[ui.sec][i]) + gap;
        cv_rect(0, VW_TABS - 1, 240, VW_TABS_H + 1, RGB(38, 38, 42));   /* (a band of its own: the page row, apart from the head) */
        x = 120 - (w - gap) / 2;
        for (i = 0; i < SEC_NP[ui.sec]; i++)
            x = cv_text(x, VW_TABS + 1, &FONT_XS, PAGE_N[ui.sec][i],
                        i == ui.page[ui.sec] ? RGB(255, 226, 122) : RGB(130, 145, 200)) + gap;
    }
stats:;                                                 /* (empty when VW_STATS is off) */
#if VW_STATS
    if (vw_in(153, 13)) {                                 /* (a test build, below the open band, off the page names and the note light: full screens a second, the drawing's share
                                                           * of the time, the audio's CPU) */
        uint32_t cpu = plat_cpu_pct();
        t[0] = 0;
        int_text((int32_t)vw_st_fps, t);
        text_cat(t, "fps ");
        int_text((int32_t)vw_st_busy, s);
        text_cat(t, s);
        text_cat(t, "% cpu ");
        int_text((int32_t)cpu, s);
        text_cat(t, s);
        text_cat(t, plat_cpu2_on() ? "% 2c" : "% 1c");     /* (the cores rendering) */
        cv_text(7, 153, &FONT_T, t, plat_xruns() || cpu >= 85u ? C_REC : RGB(150, 160, 210));
    }
    if (vw_in(166, 13)) {                                 /* (the last sweep's ms: lattice, panels, packing, runs) */
        static const char L[4] = {'L', 'P', 'K', 'R'};
        uint32_t k;
        t[0] = 0;
        for (k = 0; k < 4u; k++) {
            char u[3] = {L[k], 0, 0};
            text_cat(t, u);
            int_text((int32_t)vw_sp_ms[k], s);
            text_cat(t, s);
            text_cat(t, k < 3u ? " " : "");
        }
        cv_text(7, 166, &FONT_T, t, RGB(150, 160, 210));
    }
#endif
}

/* a ripple's rows (what its light reaches, in the open band) */
static void vw_mark_pulse(uint32_t i)
{
    int32_t r = (int32_t)(vw_pulse[i].r + VW_PULSE_W + 2.0f), y0 = (int32_t)vw_pulse[i].y - r, y1 = (int32_t)vw_pulse[i].y + r;
    y0 = y0 < VW_OPEN0 ? VW_OPEN0 : y0;
    y1 = y1 > VW_OPEN1 ? VW_OPEN1 : y1;
    if (y1 > y0)
        vw_mark(y0, y1 - y0);
}


/* a box to redraw: in the open band (kept to its rows); on CRYSTAL a box of its own (partial-width), elsewhere the bands' rows */
static void vw_mark_box(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int open)
{
    uint32_t i, j;
    x0 = x0 < 0 ? 0 : x0;
    x1 = x1 > 240 ? 240 : x1;
    if (open) {                                           /* (the note light: kept to the open band) */
        y0 = y0 < VW_OPEN0 ? VW_OPEN0 : y0;
        y1 = y1 > VW_OPEN1 ? VW_OPEN1 : y1;
    }
    if (x1 <= x0 || y1 <= y0)
        return;
    if (vw_page() != PG_CRYSTAL) {
        vw_mark(y0, y1 - y0);
        return;
    }
    for (i = 0; i < vw_nrc; i++) {                        /* (one it meets or nearly fills: both as one, when the box of both is not much more than
                                                           * the two) */
        const int32_t ux0 = x0 < vw_rc[i][0] ? x0 : vw_rc[i][0], uy0 = y0 < vw_rc[i][1] ? y0 : vw_rc[i][1];
        const int32_t ux1 = x1 > vw_rc[i][2] ? x1 : vw_rc[i][2], uy1 = y1 > vw_rc[i][3] ? y1 : vw_rc[i][3];
        const int32_t ox = (x1 < vw_rc[i][2] ? x1 : vw_rc[i][2]) - (x0 > vw_rc[i][0] ? x0 : vw_rc[i][0]);
        const int32_t oy = (y1 < vw_rc[i][3] ? y1 : vw_rc[i][3]) - (y0 > vw_rc[i][1] ? y0 : vw_rc[i][1]);
        const int32_t both = (x1 - x0) * (y1 - y0) + (vw_rc[i][2] - vw_rc[i][0]) * (vw_rc[i][3] - vw_rc[i][1]) - (ox > 0 && oy > 0 ? ox * oy : 0);
        if ((ux1 - ux0) * (uy1 - uy0) * 10 <= both * 13) {
            vw_rc[i][0] = (int16_t)ux0;
            vw_rc[i][1] = (int16_t)uy0;
            vw_rc[i][2] = (int16_t)ux1;
            vw_rc[i][3] = (int16_t)uy1;
            return;
        }
    }
    if (vw_nrc == VW_NRC) {                               /* (full: the new one joins the box it adds least area to) */
        uint32_t best = 0;
        int32_t bc = 0x7FFFFFFF;
        for (i = 0; i < vw_nrc; i++) {
            const int32_t ux = (x1 > vw_rc[i][2] ? x1 : vw_rc[i][2]) - (x0 < vw_rc[i][0] ? x0 : vw_rc[i][0]);
            const int32_t uy = (y1 > vw_rc[i][3] ? y1 : vw_rc[i][3]) - (y0 < vw_rc[i][1] ? y0 : vw_rc[i][1]);
            const int32_t c = ux * uy - (vw_rc[i][2] - vw_rc[i][0]) * (vw_rc[i][3] - vw_rc[i][1]);
            if (c < bc) {
                bc = c;
                best = i;
            }
        }
        vw_rc[best][0] = (int16_t)(x0 < vw_rc[best][0] ? x0 : vw_rc[best][0]);
        vw_rc[best][1] = (int16_t)(y0 < vw_rc[best][1] ? y0 : vw_rc[best][1]);
        vw_rc[best][2] = (int16_t)(x1 > vw_rc[best][2] ? x1 : vw_rc[best][2]);
        vw_rc[best][3] = (int16_t)(y1 > vw_rc[best][3] ? y1 : vw_rc[best][3]);
        (void)j;
        return;
    }
    vw_rc[vw_nrc][0] = (int16_t)x0;
    vw_rc[vw_nrc][1] = (int16_t)y0;
    vw_rc[vw_nrc][2] = (int16_t)x1;
    vw_rc[vw_nrc][3] = (int16_t)y1;
    vw_nrc++;
}

static void vw_mark_rect(int32_t x0, int32_t y0, int32_t x1, int32_t y1) { vw_mark_box(x0, y0, x1, y1, 1); }

/* the boxes a note's light covers at an age: its flash, and each bond's lit stretch (its points at the ends and at each hop between) */
static void vw_fx_mark_at(uint32_t f, uint32_t age)
{
    float tail, head, x, y;
    uint32_t d;
    if (!vw_fx_span(age, &tail, &head))
        return;
    for (d = 0; d < 4u; d++) {                            /* (a bond's lit stretch in boxes of at most ~700 px: a slanting bond's one box would be mostly
                                                           * empty) */
        float u = tail;
        int32_t bx0 = 10000, by0 = 10000, bx1 = -10000, by1 = -10000;
        for (;;) {
            float uu;
            for (uu = u;; uu += 0.1f) {                   /* (the stretch from u to the next hop's point, or the head) */
                const float to = (float)((int32_t)u + 1) < head ? (float)((int32_t)u + 1) : head;
                const int32_t nx0 = bx0, ny0 = by0, nx1 = bx1, ny1 = by1;
                if (uu > to)
                    uu = to;
                if (!vw_fx_at(f, d, uu, &x, &y))
                    break;
                bx0 = (int32_t)x < bx0 ? (int32_t)x : bx0;
                bx1 = (int32_t)x > bx1 ? (int32_t)x : bx1;
                by0 = (int32_t)y < by0 ? (int32_t)y : by0;
                by1 = (int32_t)y > by1 ? (int32_t)y : by1;
                if ((bx1 - bx0 + 8) * (by1 - by0 + 8) > 700 && nx1 >= nx0) {   /* (too big: the box before this point, a new one from it) */
                    vw_mark_rect(nx0 - 3, ny0 - 3, nx1 + 4, ny1 + 4);
                    bx0 = bx1 = (int32_t)x;
                    by0 = by1 = (int32_t)y;
                }
                if (uu >= to)
                    break;
            }
            if (u >= head)
                break;
            u = (float)((int32_t)u + 1) < head ? (float)((int32_t)u + 1) : head;
        }
        if (bx1 >= bx0)
            vw_mark_rect(bx0 - 3, by0 - 3, bx1 + 4, by1 + 4);
    }
}

/* a note: its light at the lattice point nearest its pitch (the five heights of the open band, the pitches across it) */
static void vw_fx_spawn(uint32_t note, uint32_t vel)
{
    uint32_t f = 0, k;
    int32_t i, j, bi = 0, bj = 0;
    float tx = 24.0f + (float)(note % 24u) * (192.0f / 23.0f), ty, bd = 1e9f;
    ty = (float)VW_OPEN0 + (0.15f + 0.7f * (float)((note / 12u) % 5u) * 0.25f) * (float)(VW_OPEN1 - VW_OPEN0);
    if (vw_node_z == 0xFFu)
        return;
    for (i = -VW_R; i <= VW_R + 1; i++)
        for (j = -VW_R; j <= VW_R + 1; j++) {
            const float dx = VW_UQ(vw_nx[i + VW_R][j + VW_R]) - tx, dy = VW_UQ(vw_ny[i + VW_R][j + VW_R]) - ty, dd = dx * dx + dy * dy;
            if (dd < bd) {
                bd = dd;
                bi = i;
                bj = j;
            }
        }
    for (k = 0; k < VW_NFX; k++)                          /* (a free place, else the oldest) */
        if (!vw_fx[k].on) {
            f = k;
            break;
        } else if (vw_fx[k].t0 < vw_fx[f].t0) {
            f = k;
        }
    if (vw_fx[f].on)
        vw_fx_mark_at(f, vw_fx[f].age);                   /* (the one it replaces: cleared) */
    vw_fx[f].t0 = plat_ms();
    vw_fx[f].age = vw_fx[f].prev = 0;
    vw_fx[f].i = (int8_t)bi;
    vw_fx[f].j = (int8_t)bj;
    vw_fx[f].v = (uint8_t)(255.0f * (0.4f + 0.6f * (float)vel * (1.0f / 127.0f)));
    vw_fx[f].on = 1;
    vw_fx_mark_at(f, 0);
}

/* every VW_NFX_STEP_MS: each note's light moves on; the boxes it was in and is in are marked */
static void vw_fx_tick(uint32_t now)
{
    static uint32_t last;
    uint32_t f;
    if (now - last < VW_NFX_STEP_MS)
        return;
    last = now;
    for (f = 0; f < VW_NFX; f++) {
        uint32_t age;
        if (!vw_fx[f].on)
            continue;
        age = now - vw_fx[f].t0;
        vw_fx[f].prev = vw_fx[f].age;
        vw_fx_mark_at(f, vw_fx[f].prev);
        if (age >= VW_NFX_MS) {
            vw_fx[f].on = 0;
            continue;
        }
        vw_fx[f].age = age;
        vw_fx_mark_at(f, age);
    }
}

/* the notes since the last frame, the clock; the bands that move marked: the ripples, the sparks, a card let go */
static uint32_t vw_bands(int32_t y, int32_t h);
static void vw_tick(uint32_t tr)
{
    uint32_t now = plat_ms(), n = vw_ev_n[tr], i;
    float dt = (float)(now - vw_last_ms) * 0.001f;
    vw_last_ms = now;
    dt = dt > 0.1f ? 0.1f : dt;
    vw_t += dt;
    static uint32_t seen_tr = 0xFFu;
    if (tr != seen_tr) {                                  /* (another track: its notes from now; the count is each
                                                           * track's own) */
        seen_tr = tr;
        vw_seen_n = n;
    }
    if (n - vw_seen_n > VW_PULSES)                       /* (more than it can show: the newest) */
        vw_seen_n = n - VW_PULSES;
    for (; vw_seen_n != n; vw_seen_n++) {                 /* each note since: a ripple where its pitch sits */
        uint32_t note = vw_ev_note[tr][vw_seen_n & 7u], k = 0;
#if VW_NOTEFX
        vw_fx_spawn(note, vw_ev_vel[tr][vw_seen_n & 7u]);
        continue;
#endif
        for (i = 1; i < VW_PULSES; i++)
            if (vw_pulse[i].a < vw_pulse[k].a)
                k = i;
        if (vw_pulse[k].a > 0.0f)
            vw_mark_pulse(k);
        vw_pulse[k].x = 24.0f + (float)(note % 24u) * (192.0f / 23.0f);
        {                                                 /* its height by the octave (the user, 2026-11-30: spread over the band, not one line):
                                                   * five heights cycling, 15 % .. 85 % of the open band */
            float fy = 0.15f + 0.7f * (float)((note / 12u) % 5u) * 0.25f;
            vw_pulse[k].y = (float)VW_OPEN0 + fy * (float)(VW_OPEN1 - VW_OPEN0);
        }
        vw_pulse[k].r = 0.0f;
        vw_pulse[k].a = 0.4f + 0.6f * (float)vw_ev_vel[tr][vw_seen_n & 7u] * (1.0f / 127.0f);
    }
#if VW_NOTEFX
    vw_fx_tick(now);
#endif
    {                                                     /* the ripples spread VW_PULSE_STEP_MS at a time: each step redraws the open band's rows
                                                           * round them (a ring 40..200 rows tall), a frame's worth of the screen */
        static float pacc;
        pacc += dt;
        if (pacc >= (float)VW_PULSE_STEP_MS * 0.001f) {
            const float dtp = pacc;
            pacc = 0.0f;
            for (i = 0; i < VW_PULSES; i++)
                if (vw_pulse[i].a > 0.0f) {
                    vw_mark_pulse(i);                     /* (where it was) */
                    vw_pulse[i].r += dtp * VW_PULSE_V;
                    if (vw_pulse[i].r > VW_PULSE_R)
                        vw_pulse[i].r = VW_PULSE_R;
                    vw_pulse[i].a -= dtp * VW_PULSE_FADE;
                    vw_mark_pulse(i);                     /* (where it is; a last frame to clear it) */
                }
        }
    }
    for (i = 0; i < vw_nspark; i++) {                     /* the sparks: marked when one has moved half a pixel (or its light a
                                                           * tenth) since the last mark: one drifts under 0.25 px a frame, so
                                                           * most frames mark none (all of the open band's rows, every frame,
                                                           * until 2026-12-07) */
        static float mx[VW_NSPARK + 1u], my[VW_NSPARK + 1u], ma[VW_NSPARK + 1u];
        float x, y, a, dx, dy;
        int32_t p, q;
        a = vw_spark_at(i, vw_t, &x, &y);
        dx = x - mx[i];
        dy = y - my[i];
        if (dx < 0.5f && dx > -0.5f && dy < 0.5f && dy > -0.5f && a - ma[i] < 0.1f && ma[i] - a < 0.1f)
            continue;
        p = (int32_t)my[i];
        q = (int32_t)y;
        if (p > VW_OPEN0 - 3 && p < VW_OPEN1 + 3)
            vw_mark(p - 3, 7);
        if (q > VW_OPEN0 - 3 && q < VW_OPEN1 + 3)
            vw_mark(q - 3, 7);
        mx[i] = x;
        my[i] = y;
        ma[i] = a;
    }
    if (vw_song_page(vw_page())) {                        /* the SAVE pages: their picture, as it changes or a bar
                                                           * goes by */
        static uint32_t seen;
        int32_t pos = seq_pos();
        uint32_t h = sg_view_sig() ^ (uint32_t)(pos >= 0 ? pos / (int32_t)SQ_BAR + 1 : 0) * 2654435761u;
        if (h != seen) {
            seen = h;
            vw_mark(SG_Y - 2, PG_INFO + 14 - (SG_Y - 2));
        }
    }
    if (ui.touched < 4u && ui.touched != vw_lit_card)     /* a card lit, or let go */
        vw_lit_card = ui.touched;
    if (vw_lit_card < 4u && now - ui.touched_at >= 1500u) {
        int32_t x, y, cw, ch;
        vw_card_at(vw_page(), vw_lit_card, &x, &y, &cw, &ch);
        vw_mark(y, ch);
        vw_lit_card = 4u;
        ui.touched = 4u;
    }
    {                                                     /* the head's words changed: its rows again */
        static uint32_t hseen;
        uint32_t h = ((uint32_t)(last_note + 1) * 31u + cur_chord) * 31u + set.tempo;
        h = (h * 31u + set.preset[tr] + 64u * set.inst[tr]) * 31u + set.chord_set;
        h = (h * 31u + set.root + 16u * (uint32_t)(set.oct[tr] + 4)) * 31u + vw_ev_n[tr] * 7u + tr + 8u * (uint32_t)(seq_recording() + 2 * (seq_armed() >= 0) + 4 * seq_counting() + 8 * seq_playing());
        if (h != hseen) {
            hseen = h;
            vw_mark(0, VW_TABS);
        }
    }
    {                                                     /* the scrolling words: their boxes again every VW_CW_STEP_MS (CRYSTAL: a box of their own, partial-width;
                                                           * the other pages: the rows' bands). They were a sweep of the cards' bands every 60 ms until 2026-12-07 */
        static uint32_t cw_last;
        if (now - cw_last >= VW_CW_STEP_MS) {
            uint32_t k;
            cw_last = now;
            for (k = 0; k < VW_NCW; k++)
                if (vw_cwt[k].on && vw_cwt[k].pg == vw_page())
                    vw_mark_box((int32_t)(vw_cwt[k].x + 0.5f), (int32_t)vw_cwt[k].y - 2, (int32_t)(vw_cwt[k].x + vw_cwt[k].w + 0.5f), (int32_t)vw_cwt[k].y - 2 + VW_CW_ROWS, 0);
        }
    }
#if VW_STATS
    {
        static uint32_t rd_at;
        if (now - vw_st_at >= 1000u) {                    /* (once a second) */
            vw_st_fps = (vw_st_rows + 120u) / 240u;
            vw_st_busy = vw_st_ms * 100u / (now - vw_st_at);
            vw_st_rows = vw_st_ms = 0;
            vw_st_at = now;
        }
        if (now - rd_at >= 250u) {                        /* (the readout's rows again four times a second: a blit that lands on them without its text
                                                           * (the user, 2026-12-07: it kept blacking out) is gone in a quarter second) */
            rd_at = now;
            vw_mark(153, 26);
        }
    }
#endif
}

/* the canvas as ink: on a word (h1's gfx writes words), 48 rows of it (APP_CANVAS_PX) */
static uint8_t *vw_cv_ink(void) { return (uint8_t *)(cv_px + (((uintptr_t)cv_px & 2u) ? 1u : 0u)); }

/* row r (240 inks) packed into o (242 bytes at most): its bytes. One pass, the literal inks copied as they are found
 * (no memcpy: a far call on the FM-1) */
static uint32_t vw_pack(uint8_t *o, const uint8_t *r)
{
    uint32_t n = 240u, i = 0, j, len = 0;
    while (n && !r[n - 1u])
        n--;
    for (; i < n; i = j) {
        j = i;
        if (!r[i]) {
            while (j & 3u && j < n && !r[j] && j - i < 128u)
                j++;
            while (!(j & 3u) && j + 4u <= n && j - i <= 124u && !*(const uint32_t *)(const void *)(r + j))   /* (a
                                                                       * word of 0s at a time, on a word only: r is on one,
                                                                       * and the FM-1 faults on a load off one) */
                j += 4u;
            while (j < n && !r[j] && j - i < 128u)
                j++;
            o[len++] = (uint8_t)(j - i - 1u);
        } else {
            uint8_t *const h = o + len++;
            while (j < n && r[j] && j - i < 128u)
                o[len++] = r[j++];
            *h = (uint8_t)(0x7Fu + j - i);
        }
    }
    return len;
}

/* the cache's row y unpacked into d (the trailing 0s by memset: one call a row) */
static void vw_unpack_to(uint8_t *d, uint32_t y, uint32_t upto)   /* (a row's first upto columns: the rest not read) */
{
    const uint8_t *p = vw_pk + vw_pko[y], *pe = vw_pk + vw_pko[y + 1u];
    uint8_t *const de = d + 240, *const lim = d + upto;
    while (p < pe && d < lim) {
        uint32_t c = *p++;
        if (c < 0x80u) {                                  /* (a run's bytes by hand: memset / memcpy are far calls
                                                           * on the FM-1, and the runs short) */
            uint8_t *const e = d + c + 1u;
            while (d < e)
                *d++ = 0;
        } else {
            const uint8_t *const e = p + c - 0x7Fu;
            while (p < e)
                *d++ = *p++;
        }
    }
    if (d < lim)
        memset(d, 0, (uint32_t)(lim - d));
    (void)de;
}
static void vw_unpack(uint8_t *d, uint32_t y) { vw_unpack_to(d, y, 240u); }

/* bands b .. e-1's rows (src: their 8 x 240 inks each, in order) into the cache, packed: the bands after them parked
 * at the cache's top, the rows packed in place once, the bands after them moved back down (a band with no room for
 * its rows: none of it, drawn in each run: vw_live) */
static void vw_put(uint32_t b, uint32_t e, const uint8_t *src)
{
    const uint32_t y0 = b * VW_BAND, y1 = e * VW_BAND, tl0 = vw_pko[y1], tail = vw_pko[240] - tl0;
    const uint32_t top = VW_PK_N - tail;                  /* (where the bands after them wait) */
    uint32_t r, k, at = vw_pko[y0];
    for (r = tail; r--;)                                  /* (up: from the end; no memmove on the FM-1) */
        vw_pk[top + r] = vw_pk[tl0 + r];
    for (k = b; k < e; k++) {
        const uint32_t a0 = at;
        vw_live &= ~(1u << k);
        for (r = 0; r < VW_BAND; r++) {
            vw_pko[k * VW_BAND + r] = (uint16_t)at;
            if (at + 242u > top) {                        /* (a row's most: no room) */
                vw_live |= 1u << k;
                break;
            }
            at += vw_pack(vw_pk + at, src + ((k - b) * VW_BAND + r) * 240u);
        }
        if (vw_live >> k & 1u) {
            at = a0;
            for (r = 0; r < VW_BAND; r++)
                vw_pko[k * VW_BAND + r] = (uint16_t)at;
        }
    }
    for (r = 0; r < tail; r++)                            /* (back down: from the start) */
        vw_pk[at + r] = vw_pk[top + r];
    for (r = y1; r <= 240u; r++)
        vw_pko[r] = (uint16_t)(vw_pko[r] - tl0 + at);
    for (r = 0; r < 16u; r++)                             /* (their rows unpacked: stale) */
        if (vw_rrt[r] > y0 && vw_rrt[r] <= y1)
            vw_rrt[r] = 0;
}

/* the cache empty (all ink 0; the splash drew in its bytes) */
static void vw_pk_clear(void)
{
    memset(vw_pko, 0, sizeof vw_pko);
    memset(vw_rrt, 0, sizeof vw_rrt);
    vw_live = 0;
}

/* the cache's row y, unpacked (for the push), or 0 in a band drawn in each run */
static inline const uint8_t *vw_row(uint32_t y)
{
    const uint32_t q = y & 15u;
    if (vw_live >> (y / VW_BAND) & 1u)
        return 0;
    if (vw_rrt[q] != y + 1u) {
        vw_unpack(vw_rr[q], y);
        vw_rrt[q] = (uint8_t)(y + 1u);
    }
    return vw_rr[q];
}

/* what the cache shows: the track, its gem, its controls (the cache is built again when this changes) */
static uint32_t vw_sig_of(const uint8_t *ctl)          /* .. with these K1..K4 */
{
    uint32_t tr = set.sel, s = tr * 0x9E3779B1u ^ set.crystal[tr] * 0x85EBCA77u, k;
    for (k = 0; k < CR_NCTL; k++)
        s = (s ^ ctl[k]) * 0x01000193u;
    s = (s ^ pg_signature(tr, vw_page())) * 0x01000193u;   /* (the page and what its ink shows) */
    s = (((s ^ (uint32_t)fx_held()) * 0x01000193u ^ set.fx[tr][0]) * 0x01000193u ^ set.fx[tr][1]) * 0x01000193u;   /* (FX
                                                          * held: the effects on K3 K4's cards) */
    if (vw_page() == PG_EDIT)                             /* (EDIT ENV LFO: the strip is drawn over the cache each frame, view_ed_tick: only the section here) */
        s = (s ^ 0x2545f491u ^ ui.sec) * 0x01000193u;
    if (vw_pr_mode())                                     /* (PRESETS: its list and knobs) */
        pr_sync(tr);
    if (vw_pr_mode())
        s = ((((((s ^ 0x5bd1e995u ^ set.inst[tr]) * 0x01000193u ^ set.preset[tr]) * 0x01000193u ^ pr_type) * 0x01000193u ^ pr_sort) * 0x01000193u ^ pr_act) * 0x01000193u ^ pr_want ^ (pr_built != pr_sort ? pr_srt.i + pr_srt.gi * 4099u : 0u) ^ (pr_gen << 8 | up_n())) * 0x01000193u ^ (pr_slot(tr) << 16 | up_free());
    return (s * 0x01000193u) | 1u;                         /* (mixed once more: the | 1u would hide bit 0 of the last
                                                           * value, ROW 1 and ROW 0 the same signature, the box stuck) */
}
static uint32_t vw_signature(void) { return vw_sig_of(set.ctl[set.sel]); }

/* bands b .. e-1 of the cache built: the lattice (between the head and the pattern) and the panels' ink */

#if VW_IMP_MODE == 0
/* IMPURITY's colour split (2026-11-29, the user's pick): the lattice's rows as drawn, two copies of everything in them
 * (lines, points, the shapes AGE brings in) offset either side, the left in the gem's highlight, the right in its
 * bright, under the ink (the brighter ink wins, as g_mode G_MAX draws) */
static void vw_split(uint8_t *ink, int32_t rows, float p)
{
    const float d = VW_SPLIT(p);
    const int32_t di = (int32_t)d;
    const uint32_t f = (uint32_t)((d - (float)di) * 256.0f), L = (uint32_t)(VW_SPLIT_L * 255.0f),
                   R = (uint32_t)(VW_SPLIT_R * 255.0f);
    uint8_t row[240];
    int32_t y, x;
    if (d <= 0.0f)
        return;
    for (y = 0; y < rows; y++) {
        uint8_t *q = ink + y * 240;
        for (x = 0; x < 240; x++)
            row[x] = q[x];
        for (x = 0; x < 240; x++) {
            int32_t a = x + di, b = x - di;              /* (the left copy: what lies d to the right; the right's: to
                                                          * the left) */
            uint32_t l = (a < 240 ? row[a] * (256u - f) : 0u) + (a + 1 < 240 ? row[a + 1] * f : 0u);
            uint32_t r = (b >= 0 ? row[b] * (256u - f) : 0u) + (b - 1 >= 0 ? row[b - 1] * f : 0u);
            uint32_t v;
            l >>= 8;                                     /* (as the lines' ink, 0.44 its full: its coverage) */
            r >>= 8;
            l = l >= 112u ? L : l * L / 112u;
            r = r >= 112u ? R : r * R / 112u;
            v = l > r ? l : r;
            if (v > q[x])
                q[x] = (uint8_t)v;
        }
    }
}
#endif

static void vw_build(uint8_t *ink, uint32_t b, uint32_t e)   /* (ink: band b's first row) */
{
    uint32_t tr = set.sel, t0 = plat_ms();
    int32_t ya, yb, lat1;
    vw_ink = ink;
    vw_y0 = (int32_t)(b * VW_BAND);
    vw_hb = (int32_t)((e - b) * VW_BAND);
    g_target((uint32_t *)(void *)vw_ink);
    g_fb_rows = (int)vw_hb;
    g_clear();
    vw_base = 1;
    ya = vw_y0 > VW_LAT0 ? vw_y0 : VW_LAT0;
    lat1 = vw_cards_page(vw_page()) ? VW_CARDS : VW_LAT1;   /* (the user, 2026-11-25: none behind the cards) */
    yb = vw_y0 + vw_hb < lat1 ? vw_y0 + vw_hb : lat1;
    if (vw_page() == PG_BEND || vw_page() == PG_PRESETS || vw_page() == PG_TRACKS || vw_page() == PG_MIXER || vw_page() == PG_EDIT || vw_page() == PG_GLO ||
        vw_page() == PG_ARP || vw_page() == PG_ASSIST || vw_seq_page(vw_page()))
        yb = ya;                                          /* (the user, 2026-11-30: no lattice on these, as it hardly shows;
                                                           * a scrolling word's rows are built again and again) */
    if (ya < yb) {                                        /* (the ink narrowed to the lattice's rows) */
        uint8_t *ink0 = vw_ink;
        int32_t y00 = vw_y0, hb0 = vw_hb;
        vw_ink = ink0 + (ya - y00) * 240;
        vw_y0 = ya;
        vw_hb = yb - ya;
        g_target((uint32_t *)(void *)vw_ink);
        g_fb_rows = (int)vw_hb;
        {
            VW_PH0();
            vw_lattice();
#if VW_IMP_MODE == 0
            vw_split(vw_ink, vw_hb, vw_bv[2] * (1.0f / 127.0f));
#endif
            VW_PH(0);
        }
        vw_ink = ink0;
        vw_y0 = y00;
        vw_hb = hb0;
        g_target((uint32_t *)(void *)vw_ink);
        g_fb_rows = (int)vw_hb;
    }
    {
        VW_PH0();
        vw_panels(tr);
        VW_PH(1);
    }
    vw_base = 0;
    vw_st_ms += plat_ms() - t0;
}

/* the cache's rows y0 .. y0+h-1 into the ink: as they are, or, in the open band where a ripple is passing, pushed as it
 * pushes (each pixel from where the push brought it: the push found every 8 px along a row, between them in steps) */
static void vw_copy(uint8_t *ink, int32_t y0, uint32_t h)
{
    uint32_t i;
    int32_t y, x, any = 0, ny0 = -100, nx[62], ny[62];
    for (i = 0; i < h; i++)                               /* (the bands drawn in each run: vw_run) */
        if (!(vw_live >> (((uint32_t)y0 + i) / VW_BAND) & 1u))
            vw_unpack_to(ink + i * 240u, (uint32_t)y0 + i, (uint32_t)vw_cx1);
    if (!vw_open_page(vw_page()))
        return;
    for (i = 0; i < VW_PULSES; i++)
        any |= vw_pulse[i].a > 0.0f;
    if (!any)
        return;
    for (y = y0 < VW_OPEN0 ? VW_OPEN0 : y0; y < y0 + (int32_t)h && y < VW_OPEN1; y++) {
        int32_t ox[31], oy[31], c, near = 0;
        uint8_t *row = ink + (uint32_t)(y - y0) * 240u;
        for (i = 0; i < VW_PULSES; i++) {                 /* (a row no ring crosses: as it is) */
            float d = (float)y - vw_pulse[i].y;
            d = d < 0.0f ? -d : d;
            near |= vw_pulse[i].a > 0.0f && d < vw_pulse[i].r + VW_PULSE_W;
        }
        if (!near)
            continue;
        if ((y & ~3) != ny0) {                            /* (the push found every 4 rows, between them blended) */
            ny0 = y & ~3;
            for (c = 0; c < 62; c++) {
                float fx, fy;
                vw_disp((float)((c % 31) * 8), (float)(ny0 + (c / 31) * 4), &fx, &fy);
                nx[c] = (int32_t)(fx * 256.0f);           /* (8.8) */
                ny[c] = (int32_t)(fy * 256.0f);
            }
        }
        for (c = 0; c < 31; c++) {
            int32_t t = y - ny0;
            ox[c] = nx[c] + (((nx[c + 31] - nx[c]) * t) >> 2);
            oy[c] = ny[c] + (((ny[c + 31] - ny[c]) * t) >> 2);
        }
        for (c = 0; c < 30; c++) {
            int32_t ax = ox[c], ay = oy[c], sx = (ox[c + 1] - ax) >> 3, sy = (oy[c + 1] - ay) >> 3;
            int32_t px0 = (ax + 128) >> 8, py0 = (ay + 128) >> 8, px1 = (ox[c + 1] + 128) >> 8, py1 = (oy[c + 1] + 128) >> 8;
            if (px0 == px1 && py0 == py1) {               /* (the span pushed a whole pixel's same: copied as one, or
                                                           * left when that is none) */
                int32_t fy = y - py0, fx = c * 8 - px0;
                if (!px0 && !py0)
                    continue;
                if (fx >= 0 && fx <= 232 && fy >= 0 && fy <= 239) {
                    const uint8_t *s = vw_row((uint32_t)fy);
                    if (s)
                        memcpy(row + c * 8, s + fx, 8u);
                    continue;
                }
            }
            for (x = c * 8; x < c * 8 + 8; x++, ax += sx, ay += sy) {
                int32_t fx = x - ((ax + 128) >> 8), fy = y - ((ay + 128) >> 8);
                fx = fx < 0 ? 0 : fx > 239 ? 239 : fx;
                fy = fy < 0 ? 0 : fy > 239 ? 239 : fy;
                {
                    const uint8_t *s = vw_row((uint32_t)fy);
                    if (s)
                        row[x] = s[fx];
                }
            }
        }
    }
}

/* one run of rows y0 .. y0+h-1 (built): the cache copied into the canvas, the moving ink, colour, text, sent */
static void vw_run(int32_t y0, uint32_t h)
{
    uint32_t tr = set.sel, i, n, t0 = plat_ms();
    uint8_t *ink = vw_cv_ink(), first;
#ifdef VW_TRACE
    const uint64_t tr_t0 = vw_tr_now();
#endif
    cv_begin(240, h, C_BLACK);
    vw_cvh = h;
    cv_oy = -y0;
    n = 240u * h;
    for (i = (uint32_t)y0 / VW_BAND; i * VW_BAND < (uint32_t)y0 + h; i++)   /* (a band not in the cache: drawn) */
        if (vw_live >> i & 1u)
            vw_build(ink + (i * VW_BAND - (uint32_t)y0) * 240u, i, i + 1u);
    vw_copy(ink, y0, h);
    vw_ink = ink;
    vw_y0 = y0;
    vw_hb = (int32_t)h;
    g_target((uint32_t *)(void *)ink);
    g_fb_rows = (int)h;
    vw_palette(vw_bgem);
    vw_moving(tr);
    first = ink[0];                                       /* ink to colour in place, from the end (a byte to a pixel) */
    for (i = n; i-- > 1u;)
        cv_px[i] = vw_lut[ink[i]];
    cv_px[0] = vw_lut[first];                             /* (pixel 0's ink may sit in pixel 1: read before) */
    vw_over(tr);
    cv_blit(0, (uint32_t)y0);
    vw_st_rows += h;
#ifdef VW_TRACE
    vw_tr_runs++;
    vw_tr_rows += h;
    vw_tr_us += vw_tr_now() - tr_t0;
#endif
    vw_st_ms += plat_ms() - t0;
}


/* one box of the open band (CRYSTAL: nothing else is drawn there): the cache's rows, the moving ink in its columns only, those
 * columns alone coloured and sent (w * h <= 2880 px: past the ink in the canvas) */
static void vw_run_rect(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    const uint32_t tr = set.sel, w = (uint32_t)(x1 - x0), h = (uint32_t)(y1 - y0);
    uint8_t *const ink = vw_cv_ink();
    uint16_t *const out = cv_px + 2882;
    uint32_t i, r, c;
#ifdef VW_TRACE
    const uint64_t tr_t0 = vw_tr_now();
#endif
    lcd_sync();                                           /* (the last blit may still read the canvas) */
    cv_w = 240u;
    cv_h = h;
    cv_oy = -y0;
    cv_y0 = 0;
    cv_y1 = (int32_t)h;
    vw_cvh = h;
    vw_cx0 = x0;
    vw_cx1 = x1;
    for (i = (uint32_t)y0 / VW_BAND; i * VW_BAND < (uint32_t)y1; i++)
        if (vw_live >> i & 1u)
            vw_build(ink + (i * VW_BAND - (uint32_t)y0) * 240u, i, i + 1u);
    vw_copy(ink, y0, h);
    vw_ink = ink;
    vw_y0 = y0;
    vw_hb = (int32_t)h;
    vw_cx0 = x0;
    vw_cx1 = x1;
    g_target((uint32_t *)(void *)ink);
    g_fb_rows = (int)h;
    vw_palette(vw_bgem);
    vw_moving(tr);
    for (r = 0; r < h; r++)
        for (c = 0; c < w; c++)
            out[r * w + c] = vw_lut[ink[r * 240u + (uint32_t)x0 + c]];
    vw_cx0 = 0;
    vw_cx1 = 240;
    lcd_blit((uint32_t)x0, (uint32_t)y0, w, h, out);
#ifdef VW_TRACE
    vw_tr_runs++;
    vw_tr_rows += h * w / 240u;
    vw_tr_us += vw_tr_now() - tr_t0;
#endif
}

/* the work, about VW_BUDGET_MS a frame (VW_SWEEP_MS while a picture is being swept in). A change to what the cache
 * shows starts a sweep from a snapshot of the knobs: down the bands it touches (the lattice's and the cards' when only
 * K1..K3 moved; all of them for a new track or gem, HEAT's colours, or a canvas another page drew on), each run built
 * into the cache and shown at once, so a turn shows from its first frame. A knob still turning starts the next sweep
 * from the top. Meanwhile, and between sweeps, the marked bands, on round from where the last frame stopped (those
 * the sweep has still to reach left to it). */
static uint32_t vw_bands(int32_t y, int32_t h) { return ((1u << ((y + h + VW_BAND - 1) / VW_BAND)) - 1u) & ~((1u << (y / VW_BAND)) - 1u); }   /* rows y.. */
static void vw_work(void)
{
    uint32_t t0 = plat_ms(), seen = 0, sig = vw_signature(), k, all = (1u << 30) - 1u;
    if (cv_w != 240u || cv_h != vw_cvh) {                 /* (cv_*: another drawing took the canvas) */
        vw_sig = 0;
        vw_sweep = vw_ready = 0;
        vw_cvh = cv_h;
    }
    if (!vw_sweep && (sig != vw_sig || vw_glide)) {      /* a sweep: the snapshot, the bands it touches */
        uint32_t snap = !vw_sig || vw_bgem != set.crystal[set.sel] || vw_btr != set.sel, whole = snap;
        const uint32_t osig = vw_sig;
        uint8_t oc[CR_NCTL];
        memcpy(oc, vw_bctl, CR_NCTL);
        vw_sig = sig;
        vw_bgem = set.crystal[set.sel];
        vw_btr = set.sel;
        vw_glide = 0;
        for (k = 0; k < CR_NCTL; k++) {
            float d;
            vw_bctl[k] = set.ctl[set.sel][k];
            d = (float)vw_bctl[k] - vw_bv[k];             /* K2..K4 drawn: 3/4 of the way a sweep, a unit at
                                                           * least (half until 2026-11-28: the user, ~3 sweeps a
                                                           * turn, not 5-7: a sweep ~110 ms on the device with B) */
            if (snap || k == 0u || (d <= 1.0f && d >= -1.0f))
                vw_bv[k] = (float)vw_bctl[k];
            else {
                const float st = d * 0.75f + (d > 0.0f ? 0.5f : -0.5f);
                vw_bv[k] += (st > 0.0f ? st : -st) < (d > 0.0f ? d : -d) ? st : d;   /* (not past it) */
                vw_glide = 1;
            }
        }
        if (whole) {
            vw_cw_forget();                               /* (every band built again: the scrolling words kept again) */
            vw_sweep = all;
        }
        else if (vw_page() == PG_CRYSTAL && vw_sig_of(oc) == osig) {   /* (only K1..K3 moved, or a glide: the lattice
                                                                     * and the cards of a knob that moved, the user
                                                                     * 2026-11-29; a card's ink is its own knob's) */
            vw_sweep = vw_bands(VW_LAT0, VW_CARDS - VW_LAT0);
            for (k = 0; k < CR_NCTL; k++)             /* (ctl[k] is card K(k + 2)'s: all in one row) */
                if (vw_bctl[k] != oc[k])
                    vw_sweep |= vw_bands(VW_CARDS, VW_CARD_H + 1);
        } else
            vw_sweep = vw_bands(VW_LAT0, VW_LAT1 - VW_LAT0);
#ifdef VW_TRACE
        vw_tr_sweeps++;
#endif
        vw_nspark = VW_NSPARK;                            /* the sparks: always (the user, 2026-11-29) */
        vw_build_t0 = t0;
    }
    while (vw_sweep) {                                    /* the sweep: down its bands, built six at a time (the
                                                           * lattice's loop once for them), shown a run at a time */
        uint32_t b = 0, e;
        while (!(vw_sweep >> b & 1u))
            b++;
        if (!(vw_ready >> b & 1u)) {
            uint8_t *const sc = vw_cv_ink();               /* (drawn in the canvas, then packed) */
            for (e = b; e < 30u && e - b < 6u && (vw_sweep >> e & 1u); e++)
                vw_ready |= 1u << e;
            lcd_sync();                                   /* (the last run's blit may still read the canvas) */
            vw_build(sc, b, e);
#ifdef VW_TRACE
            vw_tr_bld += e - b;
#endif
            {
                VW_PH0();
                vw_put(b, e, sc);
                VW_PH(2);
            }
        }
        for (e = b; e < 30u && e - b < VW_RUN_BANDS && (vw_ready >> e & 1u); e++)
            ;
        for (k = b; k < e; k++) {
            vw_sweep &= ~(1u << k);
            vw_ready &= ~(1u << k);
            vw_dirty &= ~(1u << k);
        }
        {
            VW_PH0();
            vw_run((int32_t)(b * VW_BAND), (e - b) * VW_BAND);
            VW_PH(3);
        }
        if (!vw_sweep) {
            vw_st_build = plat_ms() - vw_build_t0;
#if VW_STATS
            for (k = 0; k < 4u; k++) {
                vw_sp_ms[k] = vw_sp_t[k] / 24000u;
                vw_sp_t[k] = 0;
            }
#endif
        }
        if (plat_ms() - t0 >= VW_SWEEP_MS)
            return;
    }
    while ((vw_dirty & ~vw_sweep) && seen < 30u) {
        uint32_t b = vw_cur % 30u, e = b, q, d = vw_dirty & ~vw_sweep;
        if (!(d >> b & 1u)) {
            vw_cur = b + 1u;
            seen++;
            continue;
        }
        while (e < 30u && e - b < VW_RUN_BANDS && (d >> e & 1u))
            e++;
        for (q = b; q < e; q++)
            vw_dirty &= ~(1u << q);
        vw_run((int32_t)(b * VW_BAND), (e - b) * VW_BAND);
        vw_cur = e % 30u;
        seen += e - b;
        if (plat_ms() - t0 >= VW_BUDGET_MS)
            break;
    }
    while (vw_nrc && plat_ms() - t0 < VW_BUDGET_MS) {      /* the note light's boxes: each in runs of its rows (a canvas holds 2880 px) */
        int32_t x0, y0, x1, y1, step;
        vw_nrc--;
        x0 = vw_rc[vw_nrc][0];
        y0 = vw_rc[vw_nrc][1];
        x1 = vw_rc[vw_nrc][2];
        y1 = vw_rc[vw_nrc][3];
        if (vw_page() != PG_CRYSTAL) {                    /* (another page: the bands, as the light was marked there) */
            vw_mark(y0, y1 - y0);
            continue;
        }
        step = 2880 / (x1 - x0);
        step = step > 24 ? 24 : step;
        for (; y0 < y1; y0 += step)
            vw_run_rect(x0, y0, x1, y0 + step < y1 ? y0 + step : y1);
    }
}


/* the page, all of it (a redraw asked for): marked, drawn over the next frames (the cache kept if still good) */
static void view_draw(void)
{
    if (!vw_last_ms)
        vw_last_ms = plat_ms();
    vw_dirty = (1u << 30) - 1u;
    vw_nrc = 0;                                           /* (all of it is drawn: no box still to do) */
    vw_tick(set.sel);   /* (the scrolling words are kept: the cache is, and they are in it only as these) */
    vw_work();
}

/* a frame: what moved, redrawn */
static void view_anim(void)
{
#ifdef VW_TRACE
    {
        uint32_t now = plat_ms();
        vw_tr_fr++;
        if (now - vw_tr_at >= 1000u) {
            fprintf(stderr, "TRACE t=%u page=%u frames=%u runs=%u rows=%u builds=%u sweeps=%u us=%u\n", now, vw_page(), vw_tr_fr, vw_tr_runs, vw_tr_rows, vw_tr_bld, vw_tr_sweeps, (uint32_t)vw_tr_us);
            vw_tr_us = 0;
            vw_tr_fr = vw_tr_runs = vw_tr_rows = vw_tr_bld = vw_tr_sweeps = 0;
            vw_tr_at = now;
        }
    }
#endif
    view_ed_tick();
    view_as_tick();
    view_glo_tick();
    vw_tick(set.sel);
    if (vw_dirty || vw_sweep || vw_glide || vw_nrc || vw_signature() != vw_sig)
        vw_work();
}

/* a part of the page changed: its rows */
static void view_mark_bar(void) { vw_mark(VW_TABS, VW_TABS_H); }
static void view_mark_head(void) { vw_mark(0, VW_HEAD); }
/* another page drew on the canvas: the cache is lost */
static void view_lost(void) { vw_cvh = 0xFFFFu; }
