/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D; the arp's steps after Yehnah's seq.c (Leo Kuroshita, Hügelton Instruments; Clipper's TURNG
 * after isod89; GPL-3.0-only) */
/* NOTE REPEATS as a full arp (docs/DESIGN.md §3.3; the user, 2026-11-23: one arp, not a second beside it). A preset that
 * sets Yehnah's arp (synth_part_arp: MODE RATE OCT GATE SWING PROB HOLD ORDER) makes its track's NOTE REPEATS an arp with
 * those settings: the notes played are held, not sounded, and the arp steps through them on the tempo (RATE in note
 * values from the first key, OCT octaves, GATE of the step, SWING on the odd steps, PROB each step's chance, HOLD
 * latching them, ORDER low to high or as played), in Yehnah's modes. The gem's controls on top [guess]: a REPEAT
 * PATTERN chosen (K1) replaces the MODE (CLIMB UP, FALL DN, CLIMB + FALL UPDN, OCTAVES UP+8, FIFTHS UP over the notes
 * and their fifths, CHORD ARP CHORD, RANDOM RND), the REPEATS amount adds up to two octaves. A preset with no arp: NOTE
 * REPEATS is the echoes after a played note, as before (app.c echoes). Part of app.c's unity build: the state is
 * the audio interrupt's, changed under plat_lock by the main loop. */

enum { AM_OFF, AM_UP, AM_DN, AM_UPDN, AM_RND, AM_ORD, AM_REPEAT, AM_DNUP, AM_UP8, AM_CONV, AM_DIVG, AM_PINKY,
       AM_THUMB, AM_WALK, AM_CHORD, AM_TRNS, AM_SKIP, AM_HOLD, AM_TURING, AM_NMODES };   /* (Yehnah's seq.c AM_*: its
                                                         * strum modes, STRDN .. FAST, play as UP; no preset sets one) */
/* RATE (Yehnah's N_ADIV, then ours: 13, 14) in the sequencer's ticks, 48 a 1/16: 1/4 1/8 1/16 1/32 8T 16T 1/2 1/1 2BAR
 * 4BAR 1/4D 1/8D 1/16D, 1/32T 1/64 */
#define ARP_NRATE 15u
static const uint16_t ARP_TICKS[ARP_NRATE] = {192, 96, 48, 24, 64, 32, 384, 768, 1536, 3072, 288, 144, 72, 16, 12};

/* (2026-12-16) the GROOVE row's four settings live in the spare bits of the HOLD and ORDER bytes (the settings record keeps
 * its size: a saved project still loads, its groove off): HOLD bit 0 the latch, bits 1-2 the RATCHET (off, 2, 3, 4 a step),
 * bits 3-5 the ratchet's CHANCE (stored 7 less: 0 is 100%); ORDER bit 0 the order, bits 1-4 the ACCENT (0 off .. 15), bits
 * 5-6 the accent's EVERY (2 3 4 8 steps) */
#define AX_GET(b, sh, m) ((uint32_t)((b) >> (sh)) & (m))
#define AX_PUT(b, sh, m, v) ((b) = (uint8_t)(((b) & ~((m) << (sh))) | (((uint32_t)(v) & (m)) << (sh))))
static const uint8_t ARP_EVERY[4] = {2, 3, 4, 8};

typedef struct {
    uint8_t mode, rate, oct, gate, swing, prob, hold, order;   /* the preset's (synth_part_arp), 0 mode: no arp */
    uint8_t pat, more;                   /* the gem's: a REPEAT PATTERN (1..7, 0 none), octaves added */
    uint8_t held[16], nheld, phys;       /* the notes held, in the order played; keys physically down */
    uint8_t vel;                         /* the last played note's velocity: the arp's */
    uint8_t note, ch[3];                 /* sounding: the arp's note, CHORD's others */
    uint8_t walk;                        /* WALK's place, HOLD's steps held */
    uint8_t rn, rvel, rnt;               /* a ratchet's hits left, their velocity, the note to sound again (the GROOVE row is
                                          * read from set.arp: AX_*; CHORD does not ratchet) */
    uint16_t tm_reg;                     /* TURNG's register */
    uint8_t tm_on;
    uint32_t pos, idx, off;              /* samples into its step (0xFFFFFFF: fire now), the steps, its gate's samples left */
} arp_t;
static arp_t arp[NT];

static int arp_on(uint32_t tr) { return arp[tr % NT].mode != AM_OFF && ROLE(tr) != CR_DRUMS; }

static uint32_t arp_mode(const arp_t *a)          /* the MODE that plays: the gem's pattern over the preset's */
{
    static const uint8_t PAT_MODE[8] = {0, AM_UP, AM_DN, AM_UPDN, AM_UP8, AM_UP, AM_CHORD, AM_RND};
    uint32_t m = a->pat ? PAT_MODE[a->pat % 8u] : a->mode;
    return m >= AM_NMODES || m == AM_TRNS ? AM_UP : m;
}

static void arp_sound_on(uint32_t tr, uint32_t note, uint32_t vel)   /* (the audio interrupt) the arp's note */
{
    synth_note_on(tr, note, vel ? vel : 1u);
    vw_ev(tr, note, vel);
}

static void arp_silence(uint32_t tr)             /* the sounding arp note(s) end */
{
    arp_t *a = &arp[tr % NT];
    uint32_t i;
    for (i = 0; i < 3u; i++)
        if (a->ch[i]) {
            synth_note_off(tr, a->ch[i]);
            a->ch[i] = 0;
        }
    if (a->note)
        synth_note_off(tr, a->note);
    a->note = 0;
}

/* (main loop, after the track's sound) its preset's arp and the gem's pattern and amount; a change lets it go */
static void arp_set(uint32_t tr, const uint8_t *p, uint32_t pat, uint32_t more)
{
    arp_t *a = &arp[tr % NT];
    uint32_t f = plat_lock();
    uint8_t m = p[SYN_ARP_MODE];
    if (m != a->mode) {                          /* a new MODE: the note sounding ends; the notes held stay (the
                                                  * ARP page turned while playing), unless the arp is off */
        arp_silence(tr);
        if (m == AM_OFF || a->mode == AM_OFF)
            a->nheld = a->phys = 0;
    }
    a->mode = m;
    a->rate = (uint8_t)clamp(p[SYN_ARP_RATE], 0, (int32_t)ARP_NRATE - 1);
    a->oct = (uint8_t)clamp(p[SYN_ARP_OCT], 1, 4);
    a->gate = (uint8_t)clamp(p[SYN_ARP_GATE], 1, 127);
    a->swing = (uint8_t)clamp(p[SYN_ARP_SWING], 0, 100);
    a->prob = (uint8_t)clamp(p[SYN_ARP_PROB], 0, 127);
    if (a->hold && !(p[SYN_ARP_HOLD] & 1u) && !a->phys)   /* HOLD turned off with no key down: the latched notes go */
        a->nheld = 0;
    a->hold = (uint8_t)(p[SYN_ARP_HOLD] & 1u);
    a->order = (uint8_t)(p[SYN_ARP_ORDER] & 1u);
    if (!AX_GET(p[SYN_ARP_HOLD], 1, 3u))
        a->rn = 0;
    a->pat = (uint8_t)(pat % 8u);
    a->more = (uint8_t)(more > 2u ? 2u : more);
    plat_unlock(f);
}

/* the ARP section's two pages (the user, 2026-11-23: the arp its own control; the names after Yehnah's ARP and FEEL):
 *   ARP    K1 MODE  K2 RATE  K3 OCTAVES  K4 GATE
 *   FEEL   K1 SWING  K2 CHANCE  K3 HOLD  K4 ORDER
 * A track's arp is the preset's when the preset is chosen (arp_take), then the page's; MODE OFF: NOTE REPEATS is the
 * echoes again. DRUMS has none. */
static const uint8_t ARP_MODES[] = {AM_OFF, AM_UP, AM_DN, AM_UPDN, AM_DNUP, AM_UP8, AM_CONV, AM_DIVG, AM_PINKY, AM_THUMB,
                                    AM_WALK, AM_RND, AM_REPEAT, AM_SKIP, AM_HOLD, AM_CHORD, AM_TURING};
static const char *const ARP_MODE_N[] = {"OFF", "UP", "DOWN", "UP-DOWN", "DOWN-UP", "UP+OCT", "CONVERGE",
                                         "DIVERGE", "PINKY", "THUMB", "WALK", "RANDOM", "REPEAT", "SKIP", "HOLD", "CHORD",
                                         "TURING"};
#define ARP_NMODES (sizeof ARP_MODES)
/* RATE, slow to fast (ARP_TICKS' indices), and its names */
static const uint8_t ARP_RATES[ARP_NRATE] = {9, 8, 7, 6, 10, 0, 4, 11, 1, 5, 12, 2, 3, 13, 14};
static const char *const ARP_RATE_N[ARP_NRATE] = {"1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T", "1/2", "1/1", "2 BAR",
                                                  "4 BAR", "1/4 DOT", "1/8 DOT", "1/16 DOT", "1/32T", "1/64"};

static uint32_t arp_mode_at(uint32_t m)          /* a MODE's place in ARP_MODES (one not there: UP's) */
{
    uint32_t i;
    for (i = 0; i < ARP_NMODES; i++)
        if (ARP_MODES[i] == m)
            return i;
    return 1u;
}
static uint32_t arp_rate_at(uint32_t r)
{
    uint32_t i;
    for (i = 0; i < ARP_NRATE; i++)
        if (ARP_RATES[i] == r)
            return i;
    return 11u;
}

static int arp_ok(const uint8_t *p)              /* (settings_ok) */
{
    return p[SYN_ARP_MODE] < AM_NMODES && p[SYN_ARP_RATE] < ARP_NRATE && p[SYN_ARP_OCT] >= 1u && p[SYN_ARP_OCT] <= 4u &&
           p[SYN_ARP_GATE] >= 1u && p[SYN_ARP_GATE] <= 127u && p[SYN_ARP_SWING] <= 100u && p[SYN_ARP_PROB] <= 127u &&
           p[SYN_ARP_HOLD] < 64u && p[SYN_ARP_ORDER] < 128u;
}

/* a preset newly chosen (its stamp not the one taken): its arp into the track's (a mode the page lacks: UP; a preset
 * with none: OFF, the rest at the page's defaults) */
static void arp_take(uint32_t tr, const int16_t *p, uint16_t stamp)
{
    uint8_t *a = set.arp[tr % NT];
    if (set.arp_of[tr % NT] == stamp && arp_ok(a))
        return;
    set.arp_of[tr % NT] = stamp;
    a[SYN_ARP_MODE] = (uint8_t)(p[SYN_ARP_MODE] <= 0 ? AM_OFF : ARP_MODES[arp_mode_at((uint32_t)p[SYN_ARP_MODE])]);
    a[SYN_ARP_RATE] = (uint8_t)(p[SYN_ARP_MODE] <= 0 ? 2 : clamp(p[SYN_ARP_RATE], 0, 12));
    a[SYN_ARP_OCT] = (uint8_t)clamp(p[SYN_ARP_OCT], 1, 4);
    a[SYN_ARP_GATE] = (uint8_t)(p[SYN_ARP_MODE] <= 0 ? 64 : clamp(p[SYN_ARP_GATE], 1, 127));
    a[SYN_ARP_SWING] = (uint8_t)clamp(p[SYN_ARP_SWING], 0, 100);
    a[SYN_ARP_PROB] = (uint8_t)(p[SYN_ARP_MODE] <= 0 ? 127 : clamp(p[SYN_ARP_PROB], 0, 127));
    a[SYN_ARP_HOLD] = (uint8_t)(p[SYN_ARP_HOLD] != 0);
    a[SYN_ARP_ORDER] = (uint8_t)(p[SYN_ARP_ORDER] != 0);
}

/* (2026-12-16) the arp a roll set (edit.c ed_roll_arp), into the track's as a newly chosen preset's is, and set */
static void arp_from_roll(uint32_t tr)
{
    int16_t p[8];
    if (!synth_arp_take(tr, p))
        return;
    set.arp_of[tr % NT] = 0;                                          /* (so the stamp below is never the one taken) */
    arp_take(tr, p, 0xFFFFu);
    arp_set(tr, set.arp[tr % NT], snd[tr % NT].arp_pat, snd[tr % NT].arp_more);
}

/* (under plat_lock) a played note into the arp (Yehnah's arp_add): HOLD with no key down: a new set replaces the
 * latched one (a key it already plays stops it) */
static void arp_add(uint32_t tr, uint32_t note, uint32_t vel)
{
    arp_t *a = &arp[tr % NT];
    uint32_t i;
    a->vel = (uint8_t)(vel ? vel : 1u);
    if (a->hold && !a->phys) {
        for (i = 0; i < a->nheld && a->held[i] != note; i++)
            ;
        a->phys++;
        if (i < a->nheld) {
            a->nheld = 0;
            return;
        }
        a->nheld = 0;
    } else {
        a->phys++;
    }
    for (i = 0; i < a->nheld; i++)
        if (a->held[i] == note)
            return;
    if (a->nheld < 16u)
        a->held[a->nheld++] = (uint8_t)note;
    if (a->nheld == 1u) {
        a->pos = 0xFFFFFFFu;                     /* (the first note at once) */
        a->idx = 0xFFFFFFFFu;
    }
}

static void arp_remove(uint32_t tr, uint32_t note)   /* (under plat_lock) a played note let go */
{
    arp_t *a = &arp[tr % NT];
    uint32_t i, k = 0;
    if (a->phys)
        a->phys--;
    if (a->hold)
        return;
    for (i = 0; i < a->nheld; i++)
        if (a->held[i] != note)
            a->held[k++] = a->held[i];
    a->nheld = (uint8_t)k;
}

static uint32_t arp_rng(void)                    /* (the audio interrupt's own: the dice stay the generator's) */
{
    static uint32_t s = 0x2545F491u;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* TURNG (Clipper's, after Music Thing Modular's Turing Machine): an 8-bit register turning a step a note, its bits
 * never flipped (Yehnah's SPICE at 0: a locked loop), read as a place in the note list */
static uint32_t arp_turing(arp_t *a, uint32_t len)
{
    uint32_t r = a->tm_reg, bit;
    if (!a->tm_on) {                             /* (SEED 1, as Yehnah's) */
        uint32_t h = 0x9E3779B1u;
        h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 13;
        r = (h >> 8) & 0xFFFFu;
        a->tm_on = 1;
    }
    bit = (r >> 7) & 1u;
    r = ((r << 1) | bit) & 0xFFu;
    a->tm_reg = (uint16_t)r;
    return (r * len) >> 8;
}

/* the place in the note list the step a->idx plays (Yehnah's arp_pick); UP+8 adds its note */
static uint32_t arp_pick(arp_t *a, uint32_t m, uint32_t *list, uint32_t len)
{
    uint32_t i = a->idx, cyc, k, w;
    if (m == AM_UP8 && len < 64u)
        list[len++] = (uint32_t)clamp((int32_t)list[0] + 12 * (a->oct + a->more), 0, 127);
    cyc = len > 1u ? 2u * len - 2u : 1u;
    k = i % cyc;
    switch (m) {
    case AM_DN:
        return len - 1u - i % len;
    case AM_UPDN:
        return k < len ? k : cyc - k;
    case AM_DNUP:
        return k < len ? len - 1u - k : k - (len - 1u);
    case AM_RND:
        return arp_rng() % len;
    case AM_CONV:
    case AM_DIVG:
        k = i % len;
        if (m == AM_DIVG)
            k = len - 1u - k;
        return (k & 1u) ? len - 1u - k / 2u : k / 2u;
    case AM_PINKY:
        return len < 2u ? 0u : (k & 1u) ? len - 1u : k / 2u;
    case AM_THUMB:
        return len < 2u ? 0u : (k & 1u) ? 1u + k / 2u : 0u;
    case AM_WALK:
        w = a->walk;
        if (!i)
            w = 0;
        else if (w >= len)
            w = len - 1u;
        else if (len > 1u)
            w = !w ? 1u : w == len - 1u ? w - 1u : (arp_rng() >> 7) & 1u ? w + 1u : w - 1u;
        a->walk = (uint8_t)w;
        return w;
    default:
        return i % len;
    }
}

/* RATCHET: the step just sounded split into 2..4 hits (the same note, each a little softer), a step by CHANCE */
static void arp_ratchet(uint32_t tr, uint32_t vel)
{
    arp_t *a = &arp[tr % NT];
    const uint8_t *g = set.arp[tr % NT];
    a->rn = 0;
    if (!AX_GET(g[SYN_ARP_HOLD], 1, 3u) || (arp_rng() & 7u) < AX_GET(g[SYN_ARP_HOLD], 3, 7u))
        return;
    a->rn = (uint8_t)AX_GET(g[SYN_ARP_HOLD], 1, 3u);
    a->rvel = (uint8_t)vel;
    a->rnt = a->note;
}

static void arp_retrig(uint32_t tr, uint32_t rper)   /* (the audio interrupt) the next hit of a ratchet */
{
    arp_t *a = &arp[tr % NT];
    arp_silence(tr);
    a->rvel = (uint8_t)(a->rvel * 7u / 8u ? a->rvel * 7u / 8u : 1u);
    a->rn--;
    a->off = rper * a->gate / 128u;
    a->note = a->rnt;
    arp_sound_on(tr, a->note, a->rvel);
}

/* a step (Yehnah's arp_fire): the note list (held, sorted unless ORDER is PLAY, over OCT octaves), the note picked */
static void arp_fire(uint32_t tr, uint32_t period)
{
    arp_t *a = &arp[tr % NT];
    uint32_t list[64], len = 0, cnt = 0, i, j, o, m = arp_mode(a), oct = a->oct + a->more, vel;
    if (m == AM_HOLD && a->note && a->walk && a->walk <= 2u) {   /* HOLD: this step the note held */
        a->walk--;
        return;
    }
    for (i = 0; i < a->nheld; i++) {
        list[cnt++] = a->held[i];
        if (a->pat == 5u && cnt < 32u)          /* (FIFTHS: each note's fifth too) */
            list[cnt++] = (uint32_t)clamp((int32_t)a->held[i] + 7, 0, 127);
    }
    if (!a->order || a->pat == 5u)
        for (i = 1; i < cnt; i++)
            for (j = i; j > 0 && list[j - 1u] > list[j]; j--) {
                uint32_t x = list[j];
                list[j] = list[j - 1u];
                list[j - 1u] = x;
            }
    for (o = 0; o < oct; o++)
        for (i = 0; i < cnt && len < 64u; i++)
            list[len++] = (uint32_t)clamp((int32_t)list[i] + 12 * (int32_t)o, 0, 127);
    if (m == AM_REPEAT) {                        /* REPEAT: the last played note, no octaves */
        list[0] = a->held[a->nheld - 1u];
        len = 1;
    }
    if (!len)
        return;
    a->idx++;
    a->rn = 0;
    vel = a->vel;                                /* ACCENT: every EVERY-th step as played, the others softer */
    if (AX_GET(set.arp[tr % NT][SYN_ARP_ORDER], 1, 15u) && a->idx % ARP_EVERY[AX_GET(set.arp[tr % NT][SYN_ARP_ORDER], 5, 3u)])
        vel = vel * (100u - 5u * AX_GET(set.arp[tr % NT][SYN_ARP_ORDER], 1, 15u)) / 100u;
    if (!vel)
        vel = 1;
    j = m == AM_TURING ? arp_turing(a, len) : m == AM_CHORD ? 0u : arp_pick(a, m, list, len);
    if (j >= len)
        j = len - 1u;
    arp_silence(tr);
    if ((arp_rng() & 127u) > a->prob || (m == AM_SKIP && arp_rng() % 3u == 0u))
        return;                                  /* (PROB, SKIP: a rest) */
    a->off = period * a->gate / 128u;
    if (m == AM_HOLD) {                          /* HOLD: now and then this one on for 1 or 2 steps more */
        a->walk = arp_rng() % 10u < 3u ? (uint8_t)(1u + arp_rng() % 2u) : 0u;
        a->off += period * a->walk;
    }
    if (m == AM_CHORD) {                         /* CHORD: the first 4 held notes together, an octave up each step */
        uint32_t n = cnt < 4u ? cnt : 4u, up = 12u * (a->idx % (oct ? oct : 1u)), nt;
        for (i = 0; i < n; i++) {
            nt = (uint32_t)clamp((int32_t)list[i] + (int32_t)up, 0, 127);
            if (!i)
                a->note = (uint8_t)nt;
            else
                a->ch[i - 1u] = (uint8_t)nt;
            arp_sound_on(tr, nt, vel);
        }
        return;
    }
    a->note = (uint8_t)clamp((int32_t)list[j], 1, 127);
    arp_sound_on(tr, a->note, vel);
    arp_ratchet(tr, vel);
    if (a->rn)
        a->off = period / (1u + AX_GET(set.arp[tr % NT][SYN_ARP_HOLD], 1, 3u)) * a->gate / 128u;
}

/* (the audio interrupt, each slice of n frames) every arp's gate and steps (Yehnah's arp_step) */
static void arp_render(uint32_t n)
{
    uint32_t tr;
    for (tr = 0; tr < NT; tr++) {
        arp_t *a = &arp[tr];
        uint32_t period;
        int32_t sw;
        if (a->note) {
            if (a->off <= n)
                arp_silence(tr);
            else
                a->off -= n;
        }
        if (!arp_on(tr) || !a->nheld) {
            a->rn = 0;
            if (a->note)
                arp_silence(tr);
            continue;
        }
        period = ticks_samples(ARP_TICKS[a->rate % ARP_NRATE]);
        sw = (int32_t)a->swing * (int32_t)period / 250;
        a->pos += n;
        if (a->rn && a->pos < 0xFFFFFFFu) {      /* a ratchet's next hit: the hits at a step's equal parts */
            const uint32_t nh = 1u + AX_GET(set.arp[tr][SYN_ARP_HOLD], 1, 3u), rper = period / nh;
            if (a->pos >= (nh - a->rn) * rper)
                arp_retrig(tr, rper);
        }
        if (a->pos < period + (uint32_t)((a->idx & 1u) ? sw : -sw) && a->pos != 0xFFFFFFFu + n)
            continue;
        a->pos = 0;
        arp_fire(tr, period);
    }
}
