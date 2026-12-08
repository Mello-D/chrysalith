/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* SEQ's pages (docs/DESIGN.md §4.2), after Yehnah's SEQ > STEP, NOTE and SPICE (ui_input.c step_edit, note_edit,
 * comp_knob; ui.c nf_*, comp_*), over this firmware's events: a step is a 1/16 of the pattern, an event belongs to the
 * step it starts in (rounded: REC Q's early notes to the step they meant). SEQ held: the clears. Part of play.c.
 *
 *   STEP   K1 STEP  K2 NOTE (a chord: the chord one on in its set; below the lowest: NONE)  K3 LENGTH  K4 MOVE
 *          DRUMS: K1 STEP  K2 LANE  K3 HIT (OFF HIT X2 X4 X8 SHORT GHOST FLAM FILL)  K4 ACCENT
 *   NOTE   K1 NOTE (which event of the step)  K2 FLAG 1  K3 FLAG 2  K4 VELOCITY (DRUMS: K2 K3 nothing)
 *   SPICE  K1 NOTE  K2 TYPE  K3 its value  K4 which of the two components (1 / 2)
 *   SEQ held  F3 CLR STEP  G3 CLR LANE  A3 CLR TRACK  B3 CLR ALL (asked) */

static void ia_knob(uint32_t tr, uint32_t k, int32_t e);                 /* the IDEA page (idea.c, below) */
static void ia_card(uint32_t tr, uint32_t k, const char **name, char *w);
#define SQ_MAXAT 8u                                  /* events at a step the pages see */
#define SQ_VEL 96u                                   /* a new event's velocity (Yehnah's default) */
enum { SL_STEP = 0, SL_LANE = 2, SL_TRACK = 4, SL_ALL = 6 };   /* F3 G3 A3 B3: the grid's cells in order */
#define NSLAYER 4u
static const uint8_t SLAYER_K[NSLAYER] = {SL_STEP, SL_LANE, SL_TRACK, SL_ALL};
static const char *const SLAYER_N[NSLAYER] = {"CLR STEP", "CLR LANE", "CLR TRACK", "CLR ALL"};
static const char *const SLAYER_KEY[NSLAYER] = {"F3", "G3", "A3", "B3"};

static struct {
    uint8_t cur, lane, ni, cp;                       /* the cursor's step, DRUMS' lane, the event in focus, SPICE's slot */
    uint8_t fa, fb;                                  /* NOTE: the two flags shown (kept while the step holds just them) */
    uint32_t fkey;                                   /* .. for which event */
    int16_t last;                                    /* the note last played (an empty step's first) */
    uint32_t t;                                      /* SEQ went down (0: up) */
    uint8_t layer;                                   /* SEQ held: the clears */
} sq_ui = {.last = 60};

/* the DRUMS lanes (K2): the 16 lane hits (8 lanes x 2 sides), then the sounds that have no lane: KEY hits (synth.h SYN_KEYHIT; the key-mapped kit,
 * docs/DRUM-KEYMAP-PLAN.md), each by the first of its keys (SP_KEYLANE) */
#define SP_NLANES 26u
static const char *const DL_N[SP_NLANES] = {"BD", "BD 2", "SD", "SD 2", "CP", "CP 2", "CH", "CH 2", "OH", "OH 2", "TM", "TM 2",
                                            "RS", "RS 2", "CB", "CB 2",
                                            "KICK2", "SNR2", "HAT2", "RIDE", "RIDE2", "CRASH", "CRSH2", "CRSH3", "TOM L", "TOM H"};
static const uint8_t SP_KEYLANE[SP_NLANES - 16u] = {2, 6, 12, 15, 16, 17, 18, 19, 20, 24};
static uint32_t sp_lane_hit(uint32_t l) { return l < 16u ? (l >> 1) + 8u * (l & 1u) : SYN_KEY_FLAG | SP_KEYLANE[l - 16u]; }   /* a lane (DL_N's order): its hit value */
static uint32_t sp_hit_lane(uint32_t v)
{
    uint32_t j;
    if (!(v & SYN_KEY_FLAG))
        return ((v & 7u) << 1) | ((v >> 3) & 1u);
    for (j = 0; j < SP_NLANES - 16u; j++)               /* (a key hit: the lane of its sound; none if it has a lane's hit) */
        if (synth_drum_key_row(v & 31u) == synth_drum_key_row(SP_KEYLANE[j]))
            return 16u + j;
    return 0xFFu;
}
static uint32_t sp_lane_row(uint32_t l) { return synth_drum_hit_row(sp_lane_hit(l)); }   /* the roll's row of a lane */
/* K2's walk: the lanes in the kit's sound order (the roll's rows: kicks, snares, rim, clap, hats, open hat, rides, crashes, toms, cowbell),
 * a lane's own two sides together; sq_ui.lane stays the DL_N index, so saved events (hit values) are untouched */
static uint32_t sp_lane_step(uint32_t l, int32_t dir)
{
    uint32_t best = 0xFFFFu, bestk = dir > 0 ? 0xFFFFu : 0u, wrap = dir > 0 ? 0xFFFFu : 0u, wl = l, j;
    uint32_t cur = sp_lane_row(l) * 32u + l;
    for (j = 0; j < SP_NLANES; j++) {
        uint32_t k = sp_lane_row(j) * 32u + j;
        if (dir > 0) {
            if (k > cur && k < bestk) { bestk = k; best = j; }
            if (k < wrap) { wrap = k; wl = j; }
        } else {
            if (k < cur && k >= bestk) { bestk = k; best = j; }
            if (k >= wrap) { wrap = k; wl = j; }
        }
    }
    return best != 0xFFFFu ? best : wl;
}
enum { HM_OFF, HM_HIT, HM_X2, HM_X4, HM_X8, HM_SHORT, HM_GHOST, HM_FLAM, HM_FILL, NHM };
static const char *const HM_N[NHM] = {"OFF", "HIT", "X2", "X4", "X8", "SHORT", "GHOST", "FLAM", "FILL"};
static uint32_t hm_of(uint32_t v)
{
    if (v & DR_FILL)
        return HM_FILL;
    if (v >> 6 & 3u)
        return HM_X2 + (v >> 6 & 3u) - 1u;
    if (v & SYN_KEY_FLAG ? v >> 10 & 3u : v >> 4 & 3u)
        return HM_SHORT + (v & SYN_KEY_FLAG ? v >> 10 & 3u : v >> 4 & 3u) - 1u;
    return HM_HIT;
}
static uint32_t hm_val(uint32_t hit, uint32_t m)
{
    if (m == HM_FILL)
        return hit | DR_FILL;
    if (m >= HM_X2 && m <= HM_X8)
        return hit | (m - HM_X2 + 1u) << 6;
    if (m >= HM_SHORT && m <= HM_FLAM)
        return hit | (m - HM_SHORT + 1u) << (hit & SYN_KEY_FLAG ? 10 : 4);
    return hit;
}

static int sp_drums(uint32_t tr) { return ROLE(tr) == CR_DRUMS; }
static uint32_t sp_steps(uint32_t tr) { uint32_t n = seq_steps(tr); return n ? n : 1u; }
static uint32_t sp_cur(uint32_t tr)
{
    if (sq_ui.cur >= sp_steps(tr))
        sq_ui.cur = (uint8_t)(sp_steps(tr) - 1u);
    return sq_ui.cur;
}
static uint32_t sp_step_of(const sq_ev_t *e, uint32_t steps) { return ((uint32_t)e->at + SQ_TPS / 2u) / SQ_TPS % steps; }
/* the events at step st (ix: their indices, lowest first; on DRUMS by lane) */
static uint32_t sp_at(uint32_t tr, uint32_t st, uint8_t *ix)
{
    const sq_pat_t *p = seq_pat(tr);
    uint32_t i, n = 0, j;
    for (i = 0; i < p->n && n < SQ_MAXAT; i++) {
        uint32_t v = p->ev[i].val;
        if (sp_step_of(&p->ev[i], p->steps) != st)
            continue;
        for (j = n; j > 0 && p->ev[ix[j - 1u]].val > v; j--)
            ix[j] = ix[j - 1u];
        ix[j] = (uint8_t)i;
        n++;
    }
    return n;
}
static int32_t sp_hit_at(uint32_t tr, uint32_t st, uint32_t lane)   /* DRUMS: the lane's hit at step st, -1 none */
{
    const sq_pat_t *p = seq_pat(tr);
    uint32_t i;
    for (i = 0; i < p->n; i++)
        if (sp_step_of(&p->ev[i], p->steps) == st && sp_hit_lane(p->ev[i].val) == lane)
            return (int32_t)i;
    return -1;
}
static int32_t sp_focus(uint32_t tr)                  /* NOTE, SPICE: the event in focus, -1 none */
{
    uint8_t ix[SQ_MAXAT];
    uint32_t n = sp_at(tr, sp_cur(tr), ix);
    if (!n)
        return -1;
    if (sq_ui.ni >= n)
        sq_ui.ni = (uint8_t)(n - 1u);
    return ix[sq_ui.ni];
}
static void sp_note_text(uint32_t n, char *t)          /* "C4" */
{
    char b[8];
    text_cat(t, PC_N[n % 12u]);
    int_text((int32_t)(n / 12u) - 1, b);
    text_cat(t, b);
}
static void sp_ev_text(uint32_t tr, const sq_ev_t *e, char *t)   /* what an event plays */
{
    char b[24];
    if (sp_drums(tr)) {
        text_cat(t, e->val & SYN_KEY_FLAG ? synth_drum_key_name(e->val & 31u) : DL_N[sp_hit_lane(e->val)]);
    } else if (SQ_KIND(e->kind) == SQ_CHORD) {
        synth_chord_name(SQ_ID(e->val), set.root, b);
        text_cat(t, b);
    } else {
        sp_note_text(e->val & 127u, t);
    }
}
static void sp_step_text(uint32_t tr, char *t)        /* the cursor's step: "5/64", "5/128" */
{
    char b[8];
    int_text((int32_t)sp_cur(tr) + 1, b);
    text_cat(t, b);
    text_cat(t, "/");
    int_text((int32_t)sp_steps(tr), b);
    text_cat(t, b);
}
static void sp_del(uint32_t tr, uint8_t *ix, uint32_t n)   /* those events out, the highest index first */
{
    while (n--) {
        uint32_t j, hi = 0;
        for (j = 1; j <= n; j++)
            if (ix[j] > ix[hi])
                hi = j;
        seq_ev_del(tr, ix[hi]);
        ix[hi] = ix[n];
    }
}
static int sp_editing_refused(void)                   /* a song playing: its patterns come and go */
{
    if (ch.running) {
        app_say("SEQ", "STOP THE SONG");
        return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------------------------------------- STEP --- */
static void sp_step_note(uint32_t tr, int32_t e)      /* K2: the notes (chords) at the step */
{
    uint8_t ix[SQ_MAXAT];
    uint32_t st = sp_cur(tr), n = sp_at(tr, st, ix), i;
    const sq_pat_t *p = seq_pat(tr);
    char t[24] = "";
    if (!n) {                                         /* empty: the note (chord) last played */
        sq_ev_t ne = {(uint16_t)(st * SQ_TPS), SQ_TPS, 0, SQ_NOTE, SQ_VEL};
        if (e < 0)
            return;
        if (CR_CHORDY(ROLE(tr))) {
            ne.kind = SQ_CHORD;
            ne.val = (uint16_t)SQ_ID(cur_chord);
        } else {
            ne.val = (uint16_t)sq_ui.last;
        }
        if (seq_ev_add(tr, &ne) < 0) {
            app_say(CR_CHORDY(ROLE(tr)) ? "CHORD" : "NOTE", "PATTERN FULL");
            return;
        }
        sp_ev_text(tr, &ne, t);
        app_say(CR_CHORDY(ROLE(tr)) ? "CHORD" : "NOTE", t);
        return;
    }
    for (i = 0; i < n; i++) {                         /* below the lowest: NONE (the step emptied) */
        const sq_ev_t *o = &p->ev[ix[i]];
        int32_t v = SQ_KIND(o->kind) == SQ_CHORD ? (int32_t)(SQ_ID(o->val) % 12u) + e : (int32_t)o->val + e;
        if (v < (SQ_KIND(o->kind) == SQ_CHORD ? 0 : 1)) {
            sp_del(tr, ix, n);
            app_say(CR_CHORDY(ROLE(tr)) ? "CHORD" : "NOTE", "NONE");
            return;
        }
    }
    for (i = 0; i < n; i++) {
        sq_ev_t o = p->ev[ix[i]];
        if (SQ_KIND(o.kind) == SQ_CHORD) {
            uint32_t id = SQ_ID(o.val);
            o.val = (uint16_t)(id / 12u * 12u + (uint32_t)clamp((int32_t)(id % 12u) + e, 0, 11));
        } else {
            o.val = (uint16_t)clamp((int32_t)o.val + e, 1, 127);
            sq_ui.last = (int16_t)o.val;
        }
        seq_ev_put(tr, ix[i], &o);
    }
    sp_ev_text(tr, &p->ev[ix[0]], t);
    app_say(CR_CHORDY(ROLE(tr)) ? "CHORD" : "NOTE", t);
}
static void sp_step_len(uint32_t tr, int32_t e)       /* K3: a step a detent; down from one step the notes go */
{
    uint8_t ix[SQ_MAXAT];
    uint32_t n = sp_at(tr, sp_cur(tr), ix), i, steps = sp_steps(tr);
    const sq_pat_t *p = seq_pat(tr);
    int32_t l = 0;
    char t[16] = "";
    if (!n) {
        app_say("LENGTH", "NO NOTE HERE");
        return;
    }
    for (i = 0; i < n; i++)
        if (e < 0 && p->ev[ix[i]].len <= SQ_TPS) {
            sp_del(tr, ix, n);
            app_say("LENGTH", "NONE");
            return;
        }
    for (i = 0; i < n; i++) {
        sq_ev_t o = p->ev[ix[i]];
        l = clamp(((int32_t)o.len + SQ_TPS / 2) / SQ_TPS + e, 1, (int32_t)steps);
        o.len = (uint16_t)(l * SQ_TPS);
        seq_ev_put(tr, ix[i], &o);
    }
    int_text(l, t);
    text_cat(t, l == 1 ? " STEP" : " STEPS");
    app_say("LENGTH", t);
}
static void sp_step_move(uint32_t tr, int32_t e)      /* K4: on to the next step with room, past what's in the way */
{
    uint8_t ix[SQ_MAXAT], jx[SQ_MAXAT];
    uint32_t steps = sp_steps(tr), c = sp_cur(tr), n, k, q = c, i;
    int32_t h = sp_drums(tr) ? sp_hit_at(tr, c, sq_ui.lane) : -1;
    const sq_pat_t *p = seq_pat(tr);
    char t[16] = "";
    if (sp_drums(tr)) {
        n = h >= 0 ? 1u : 0u;
        ix[0] = (uint8_t)(h < 0 ? 0 : h);
    } else {
        n = sp_at(tr, c, ix);
    }
    if (!n) {
        app_say("MOVE", "NO NOTE HERE");
        return;
    }
    for (k = 1; k < steps; k++) {
        uint32_t s = (uint32_t)(((int32_t)c + (e > 0 ? (int32_t)k : -(int32_t)k)) % (int32_t)steps + (int32_t)steps) % steps;
        if (sp_drums(tr) ? sp_hit_at(tr, s, sq_ui.lane) < 0 : !sp_at(tr, s, jx)) {
            q = s;
            break;
        }
    }
    if (q == c) {
        app_say("MOVE", "NO ROOM");
        return;
    }
    for (i = 0; i < n; i++) {                         /* (its place off the grid kept) */
        sq_ev_t o = p->ev[ix[i]];
        int32_t len = (int32_t)steps * SQ_TPS, at = (int32_t)o.at + ((int32_t)q - (int32_t)c) * SQ_TPS;
        o.at = (uint16_t)(((at % len) + len) % len);
        seq_ev_put(tr, ix[i], &o);
    }
    sq_ui.cur = (uint8_t)q;
    text_cat(t, "STEP ");
    sp_step_text(tr, t);
    app_say("MOVE", t);
}
static void sp_drum_hit(uint32_t tr, int32_t e)       /* DRUMS K3: the lane's hit at the step, round its modes */
{
    uint32_t c = sp_cur(tr), hit = sp_lane_hit(sq_ui.lane), m;
    int32_t h = sp_hit_at(tr, c, sq_ui.lane);
    const sq_pat_t *p = seq_pat(tr);
    m = h < 0 ? HM_OFF : hm_of(p->ev[h].val);
    m = (uint32_t)((((int32_t)m + (e > 0 ? 1 : -1)) % (int32_t)NHM + (int32_t)NHM) % (int32_t)NHM);
    if (m == HM_OFF) {
        if (h >= 0)
            seq_ev_del(tr, (uint32_t)h);
    } else if (h < 0) {
        sq_ev_t ne = {(uint16_t)(c * SQ_TPS), SQ_TPS, (uint16_t)hm_val(hit, m), SQ_NOTE, SQ_VEL};
        if (seq_ev_add(tr, &ne) < 0) {
            app_say("HIT", "PATTERN FULL");
            return;
        }
    } else {
        sq_ev_t o = p->ev[h];
        o.val = (uint16_t)hm_val(hit, m);
        seq_ev_put(tr, (uint32_t)h, &o);
    }
    app_say(DL_N[sq_ui.lane], HM_N[m]);
}
static void sp_drum_acc(uint32_t tr, int32_t e)       /* DRUMS K4: the hit at 127, or back */
{
    int32_t h = sp_hit_at(tr, sp_cur(tr), sq_ui.lane);
    sq_ev_t o;
    if (h < 0) {
        app_say("ACCENT", "NO HIT HERE");
        return;
    }
    o = seq_pat(tr)->ev[h];
    o.vel = (uint8_t)(e > 0 ? 127u : SQ_VEL);
    seq_ev_put(tr, (uint32_t)h, &o);
    app_say("ACCENT", e > 0 ? "ON" : "OFF");
}

/* ---------------------------------------------------------------------------------------------- NOTE --- */
/* the flags (Yehnah's ui.c NF_*): ACC SLD the spice's bits, RATCH 2..4 its RATCH, RATCH 5..8 an ECHO with EVEN (carg
 * hits - 2) and ECHO in the first component, CHANCE its prob */
enum { NF_OFF, NF_ACC, NF_SLD, NF_R2, NF_R3, NF_R4, NF_R5, NF_R6, NF_R7, NF_R8, NF_ECHO, NF_CHANCE, NF_N };
static const char *const NF_N_[NF_N] = {"OFF", "ACC", "SLD", "RATCH 2", "RATCH 3", "RATCH 4", "RATCH 5", "RATCH 6",
                                        "RATCH 7", "RATCH 8", "ECHO", "CHANCE"};
static uint32_t nf_mask(const sq_sp_t *s)
{
    uint32_t m = 0, r = (s->fl & SQF_RATCH) >> SQF_RATCH_SH;
    if (s->fl & SQF_ACC)
        m |= 1u << NF_ACC;
    if (s->fl & SQF_SLD)
        m |= 1u << NF_SLD;
    if (r)
        m |= 1u << (NF_R2 + r - 1u);
    if (s->comp == SQC_ECHO)
        m |= s->carg & SQ_ECHO_EVEN ? 1u << (NF_R2 + (uint32_t)(s->carg & 0x7Fu) % 7u) : 1u << NF_ECHO;
    if (s->prob)
        m |= 1u << NF_CHANCE;
    return m;
}
static void nf_off(sq_sp_t *s, uint32_t f)
{
    if (f == NF_ACC)
        s->fl &= (uint8_t)~SQF_ACC;
    else if (f == NF_SLD)
        s->fl &= (uint8_t)~SQF_SLD;
    else if (f >= NF_R2 && f <= NF_R4)
        s->fl &= (uint8_t)~SQF_RATCH;
    else if ((f >= NF_R5 && f <= NF_R8) || f == NF_ECHO) {
        if (s->comp == SQC_ECHO)
            s->comp = s->carg = 0;
    } else if (f == NF_CHANCE)
        s->prob = 0;
    if (s->comp == SQC_RATCH && !(s->fl & SQF_RATCH))   /* (SPICE's marks go with what they show) */
        s->comp = s->carg = 0;
    if (s->comp2 == SQC_RATCH && !(s->fl & SQF_RATCH))
        s->comp2 = s->carg2 = 0;
    if (s->comp == SQC_CHANCE && !s->prob)
        s->comp = s->carg = 0;
    if (s->comp2 == SQC_CHANCE && !s->prob)
        s->comp2 = s->carg2 = 0;
}
static void nf_on(sq_sp_t *s, uint32_t f)             /* a RATCH takes another's place; ECHO the first component */
{
    if (f == NF_ACC)
        s->fl |= SQF_ACC;
    else if (f == NF_SLD)
        s->fl |= SQF_SLD;
    else if (f >= NF_R2 && f <= NF_R4) {
        if (s->comp == SQC_ECHO && (s->carg & SQ_ECHO_EVEN))
            s->comp = s->carg = 0;
        s->fl = (uint8_t)((s->fl & ~SQF_RATCH) | (f - NF_R2 + 1u) << SQF_RATCH_SH);
    } else if (f >= NF_R5 && f <= NF_R8) {
        s->fl &= (uint8_t)~SQF_RATCH;
        s->comp = SQC_ECHO;
        s->carg = (uint8_t)(SQ_ECHO_EVEN | (f - NF_R2));
    } else if (f == NF_ECHO) {
        if (s->comp != SQC_ECHO || (s->carg & SQ_ECHO_EVEN)) {
            s->comp = SQC_ECHO;
            s->carg = 1;                              /* (x3) */
        }
    } else if (f == NF_CHANCE && !s->prob)
        s->prob = 50;
}
static void nf_pair(uint32_t tr, int32_t ei, const sq_sp_t *s)   /* the two flags shown */
{
    uint32_t m = nf_mask(s), key = tr << 16 | (uint32_t)ei << 8 | sp_cur(tr), f, n = 0;
    uint32_t want = (sq_ui.fa ? 1u << sq_ui.fa : 0u) | (sq_ui.fb ? 1u << sq_ui.fb : 0u);
    if (key == sq_ui.fkey && m == want)
        return;
    sq_ui.fkey = key;
    sq_ui.fa = sq_ui.fb = NF_OFF;
    for (f = 1; f < NF_N && n < 2u; f++)
        if (m >> f & 1u) {
            if (n++ == 0u)
                sq_ui.fa = (uint8_t)f;
            else
                sq_ui.fb = (uint8_t)f;
        }
}
static int sp_sp_put(uint32_t tr, uint32_t i, const sq_sp_t *s)
{
    if (seq_sp_set(tr, i, s) < 0) {
        app_say("SPICE", "NO ROOM: 32 A TRACK");
        return -1;
    }
    return 0;
}
/* NOTE's K1: on to the next (dir 1) or the last (-1) note of the pattern: the step's other events first, then the
 * steps on, round the pattern's ends; the cursor moves to its step. 0: the pattern holds no note */
static int sp_note_walk(uint32_t tr, int32_t dir)
{
    uint8_t ix[SQ_MAXAT];
    uint32_t steps = sp_steps(tr), cur = sp_cur(tr), n = sp_at(tr, cur, ix), d;
    if (dir > 0 && (uint32_t)sq_ui.ni + 1u < n) {
        sq_ui.ni++;
        return 1;
    }
    if (dir < 0 && sq_ui.ni > 0u && n) {
        sq_ui.ni--;
        return 1;
    }
    for (d = 1; d <= steps; d++) {                    /* (the last: the cursor's own step again, a lone note's other end) */
        uint32_t st = dir > 0 ? (cur + d) % steps : (cur + steps - d % steps) % steps, m = sp_at(tr, st, ix);
        if (m) {
            sq_ui.cur = (uint8_t)st;
            sq_ui.ni = (uint8_t)(dir > 0 ? 0u : m - 1u);
            return 1;
        }
    }
    return 0;
}
static void sp_note_knob(uint32_t tr, uint32_t k, int32_t e)
{
    uint8_t ix[SQ_MAXAT];
    uint32_t n = sp_at(tr, sp_cur(tr), ix);
    int32_t ei = sp_focus(tr);
    char t[40] = "";
    if (k == 0u) {                                    /* a note a detent, through every note of the pattern (the cursor goes with it) */
        if (!sp_note_walk(tr, e > 0 ? 1 : -1)) {
            app_say("NOTE", "NO NOTES");
            return;
        }
        n = sp_at(tr, sp_cur(tr), ix);
        ei = ix[sq_ui.ni];
        int_text((int32_t)sp_cur(tr) + 1, t);
        text_cat(t, " ");
        sp_ev_text(tr, &seq_pat(tr)->ev[ei], t);
        app_say("NOTE", t);
        return;
    }
    if (ei < 0) {
        app_say(k == 3u ? "VELOCITY" : "FLAG", "NO NOTE HERE");
        return;
    }
    if (k == 3u) {                                    /* VELOCITY 1 .. 127 */
        sq_ev_t o = seq_pat(tr)->ev[ei];
        o.vel = (uint8_t)clamp((int32_t)o.vel + e, 1, 127);
        seq_ev_put(tr, (uint32_t)ei, &o);
        int_text(o.vel, t);
        app_say("VELOCITY", t);
        return;
    }
    if (sp_drums(tr)) {
        app_say("A KIT", "NOTE + VELOCITY");
        return;
    }
    {
        sq_sp_t s = *seq_sp(tr, (uint32_t)ei);
        uint32_t cur, other, f;
        int32_t dir = e > 0 ? 1 : -1;
        nf_pair(tr, ei, &s);
        cur = k == 1u ? sq_ui.fa : sq_ui.fb;
        other = k == 1u ? sq_ui.fb : sq_ui.fa;
        f = cur;
        for (;;) {                                    /* on to the next flag the other one is not */
            int32_t g = (int32_t)f + dir;
            if (g < 0 || g >= (int32_t)NF_N) {
                f = cur;
                break;
            }
            f = (uint32_t)g;
            if (f == NF_OFF || f != other)
                break;
        }
        if (f == cur)
            return;
        if (cur != NF_OFF)
            nf_off(&s, cur);
        if (f != NF_OFF)
            nf_on(&s, f);
        if (sp_sp_put(tr, (uint32_t)ei, &s))
            return;
        if (k == 1u)
            sq_ui.fa = (uint8_t)f;
        else
            sq_ui.fb = (uint8_t)f;
        if (!(nf_mask(&s) >> other & 1u))             /* (a RATCH set took the other's place) */
            *(k == 1u ? &sq_ui.fb : &sq_ui.fa) = NF_OFF;
        sq_ui.fkey = tr << 16 | (uint32_t)ei << 8 | sp_cur(tr);
        app_say(k == 1u ? "FLAG 1" : "FLAG 2", NF_N_[f]);
    }
}

/* --------------------------------------------------------------------------------------------- SPICE --- */
/* TYPE's list: OFF, CHANCE, RATCH, the ARPs four entries each (their RANGE), then the rest in Yehnah's order */
#define SPT_N 31u
static void spt_at(uint32_t i, uint32_t *c, uint32_t *rng)
{
    *rng = 0;
    if (i == 0u)
        *c = SQC_NONE;
    else if (i == 1u)
        *c = SQC_CHANCE;
    else if (i == 2u)
        *c = SQC_RATCH;
    else if (i < 15u) {
        *c = SQC_ARPN + (i - 3u) / 4u;
        *rng = (i - 3u) % 4u;
    } else
        *c = SQC_TRIG + (i - 15u);
}
static uint32_t spt_of(uint32_t c, uint32_t arg)
{
    if (c == SQC_CHANCE)
        return 1u;
    if (c == SQC_RATCH)
        return 2u;
    if (c >= SQC_ARPN && c <= SQC_ARPS)
        return 3u + (c - SQC_ARPN) * 4u + SQ_ARNG(arg);
    if (c >= SQC_TRIG && c < SQC_N)
        return 15u + (c - SQC_TRIG);
    return 0u;
}
static const char *const SPC_N[SQC_N + 2] = {"OFF", "NOTES", "SEQ", "SCALE", "TRIG", "RAND", "OCT", "TONAL", "BEND", "ECHO",
                                             "PULSE", "JUMP", "REV", "FILL", "KILL", "WALK", "CLIMB", "TOUCH", "CHORD",
                                             "HOLD", "CHANCE", "RATCH"};
/* each component's value range (Yehnah's CP_AMIN / CP_AMAX / CP_ADEF; CHORD the chord of the step's set; HOLD steps) */
static const uint8_t SPC_MIN[SQC_N] = {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
static const uint8_t SPC_MAX[SQC_N] = {0, 0, 0, 0, 11, 7, 5, 14, 24, 6, 3, 127, 0, 0, 0, 0, 0, 2, 11, 128};
static const uint8_t SPC_DEF[SQC_N] = {0, 0, 0, 0, 0, 2, 0, 9, 7, 1, 0, 0, 0, 0, 0, 0x40, 0x00, 0, 0, 4};
static const char *const TRIG_N[12] = {"1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "1:8", "FIRST", "!FIRST"};
static const char *const OCT_N[6] = {"+1", "-1", "+1 / 2", "-1 / 2", "+/-", "RND"};
static const char *const ORD_N[4] = {"UP", "DN", "UP-DN", "RND"};
static const char *const ARATE_N[8] = {"1/32", "1/32T", "1/64", "1/64T", "1/128", "1/16", "1/8", "1/4"};   /* at 1/16 */
static const uint8_t ARATE_ORD[8] = {7, 6, 5, 0, 1, 2, 3, 4};   /* the knob's order: 1/4 1/8 1/16 x2 .. x8 */
static const uint8_t WDEG[4] = {3, 5, 7, 12};
static const uint8_t ADEG[4] = {3, 5, 8, 15};
static const char *const TOUCH_N[3] = {"SHORT", "GHOST", "FLAM"};

static void spc_text(uint32_t tr, const sq_ev_t *e, const sq_sp_t *s, uint32_t c, uint32_t a, char *t)   /* its value */
{
    char b[24];
    int32_t v;
    switch (c) {
    case SQC_CHANCE:
        int_text(s->prob, b);
        text_cat(t, b);
        text_cat(t, " %");
        break;
    case SQC_RATCH:
        text_cat(t, "X");
        int_text((int32_t)((s->fl & SQF_RATCH) >> SQF_RATCH_SH) + 1, b);
        text_cat(t, b);
        break;
    case SQC_ARPN:
    case SQC_ARPQ:
    case SQC_ARPS:
        text_cat(t, ARATE_N[SQ_ARATE(a) % 8u]);
        text_cat(t, " ");
        text_cat(t, ORD_N[SQ_AORD(a)]);
        break;
    case SQC_TRIG: text_cat(t, TRIG_N[a % 12u]); break;
    case SQC_RAND:
    case SQC_TONAL:
        v = c == SQC_RAND ? (int32_t)a : (int32_t)a - 7;
        if (c == SQC_TONAL && v > 0)
            text_cat(t, "+");
        int_text(v, b);
        text_cat(t, b);
        text_cat(t, " DEG");
        break;
    case SQC_OCT: text_cat(t, OCT_N[a % 6u]); break;
    case SQC_BEND:
        v = (int32_t)a - 12;
        if (v > 0)
            text_cat(t, "+");
        int_text(v, b);
        text_cat(t, b);
        text_cat(t, " ST");
        break;
    case SQC_ECHO:
        text_cat(t, "X");
        int_text((int32_t)(a & 0x7Fu) + 2, b);
        text_cat(t, b);
        if (a & SQ_ECHO_EVEN)
            text_cat(t, " EVEN");
        break;
    case SQC_PULSE:
        text_cat(t, "EVERY ");
        int_text((int32_t)a + 1, b);
        text_cat(t, b);
        break;
    case SQC_JUMP:
        text_cat(t, "TO ");
        int_text((int32_t)a + 1, b);
        text_cat(t, b);
        break;
    case SQC_WALK:
    case SQC_CLIMB:
        text_cat(t, ORD_N[SQ_WMODE(a)]);
        text_cat(t, " ");
        int_text(c == SQC_WALK ? WDEG[SQ_WRNG(a)] : (int32_t)SQ_WRNG(a) + 1, b);
        text_cat(t, b);
        text_cat(t, c == SQC_WALK ? " DEG" : " OCT");
        break;
    case SQC_TOUCH: text_cat(t, TOUCH_N[a % 3u]); break;
    case SQC_CHORD:
        synth_chord_name((SQ_KIND(e->kind) == SQ_CHORD ? SQ_ID(e->val) / 12u : set.chord_set) * 12u + a % 12u, set.root, b);
        text_cat(t, b);
        break;
    case SQC_HOLD:
        if (!a) {
            text_cat(t, "TO END");
        } else {
            int_text((int32_t)a, b);
            text_cat(t, b);
            text_cat(t, a == 1u ? " STEP" : " STEPS");
        }
        break;
    default:
        break;
    }
    (void)tr;
}
static void spt_text(uint32_t c, uint32_t a, char *t)  /* the TYPE's name (an ARP's with its RANGE) */
{
    char b[8];
    text_cat(t, SPC_N[c < SQC_N + 2u ? c : 0u]);
    if (c >= SQC_ARPN && c <= SQC_ARPS) {
        text_cat(t, " ");
        int_text(c == SQC_ARPS ? ADEG[SQ_ARNG(a)] : (int32_t)SQ_ARNG(a) + 1, b);
        text_cat(t, b);
        text_cat(t, c == SQC_ARPS ? "D" : "OCT");
    }
}
static void sp_spice_knob(uint32_t tr, uint32_t k, int32_t e)
{
    int32_t ei;
    sq_sp_t s;
    uint8_t *cp, *ap;
    char t[24] = "";
    if (k == 0u) {
        sp_note_knob(tr, 0u, e);
        return;
    }
    if (k == 3u) {                                    /* which component */
        sq_ui.cp = (uint8_t)(e > 0 ? 1u : 0u);
        app_say("SPICE", sq_ui.cp ? "2 OF 2" : "1 OF 2");
        return;
    }
    if ((ei = sp_focus(tr)) < 0) {
        app_say(k == 1u ? "TYPE" : "VALUE", "NO NOTE HERE");
        return;
    }
    s = *seq_sp(tr, (uint32_t)ei);
    cp = sq_ui.cp ? &s.comp2 : &s.comp;
    ap = sq_ui.cp ? &s.carg2 : &s.carg;
    if (k == 1u) {                                    /* TYPE: an entry a detent, round */
        uint32_t i = spt_of(*cp, *ap), c, rng, other = sq_ui.cp ? s.comp : s.comp2, n;
        int32_t d = e > 0 ? 1 : -1;
        for (n = (uint32_t)clamp(e > 0 ? e : -e, 1, 4); n; n--)   /* (an entry a detent; CHANCE or RATCH passed over
                                                                * when the step has it already, NOTE's or the other
                                                                * slot's: the step has it once) */
            do {
                i = (uint32_t)((((int32_t)i + d) % (int32_t)SPT_N + (int32_t)SPT_N) % (int32_t)SPT_N);
                spt_at(i, &c, &rng);
            } while ((c == SQC_CHANCE && (other == SQC_CHANCE || (s.prob && *cp != SQC_CHANCE))) ||
                     (c == SQC_RATCH && (other == SQC_RATCH || ((s.fl & SQF_RATCH) && *cp != SQC_RATCH))));
        spt_at(i, &c, &rng);
        if (*cp == SQC_CHANCE && c != SQC_CHANCE)     /* (a mark left: what it showed goes) */
            s.prob = 0;
        if (*cp == SQC_RATCH && c != SQC_RATCH)
            s.fl &= (uint8_t)~SQF_RATCH;
        if (c >= SQC_ARPN && c <= SQC_ARPS) {
            int keep = *cp >= SQC_ARPN && *cp <= SQC_ARPS;   /* (ARP to ARP: the ORDER and RATE kept) */
            *ap = keep ? SQ_ARG(SQ_AORD(*ap), SQ_ARATE(*ap), rng) : SQ_ARG(0u, 7u, rng);
        } else if (c == SQC_CHANCE) {
            *ap = 0;
            if (!s.prob)
                s.prob = 50;
        } else if (c == SQC_RATCH) {
            *ap = 0;
            if (!(s.fl & SQF_RATCH))
                s.fl |= 1u << SQF_RATCH_SH;
        } else if (c != *cp) {
            *ap = c < SQC_N ? SPC_DEF[c] : 0u;
        }
        *cp = (uint8_t)c;
        if (sp_sp_put(tr, (uint32_t)ei, &s))
            return;
        spt_text(c, *ap, t);
        app_say("TYPE", t);
        return;
    }
    {                                                 /* K3: the TYPE's value */
        uint32_t c = *cp;
        int32_t d = clamp(e, -4, 4);
        if (c == SQC_NONE || c == SQC_REV || c == SQC_FILL || c == SQC_KILL) {
            app_say("VALUE", "-");
            return;
        }
        if (c == SQC_CHANCE)
            s.prob = (uint8_t)clamp((int32_t)s.prob + e, 1, 100);
        else if (c == SQC_RATCH)
            s.fl = (uint8_t)((s.fl & ~SQF_RATCH) |
                             (uint32_t)clamp((int32_t)((s.fl & SQF_RATCH) >> SQF_RATCH_SH) + d, 1, 3) << SQF_RATCH_SH);
        else if (c >= SQC_ARPN && c <= SQC_ARPS) {    /* RATE x ORDER, the rates slowest first, round */
            uint32_t r;
            int32_t i;
            for (r = 0; r < 8u && ARATE_ORD[r] != SQ_ARATE(*ap); r++)
                ;
            i = (int32_t)((r % 8u) * 4u + SQ_AORD(*ap)) + d;
            i = (i % 32 + 32) % 32;
            *ap = SQ_ARG((uint32_t)i % 4u, ARATE_ORD[i / 4], SQ_ARNG(*ap));
        } else if (c == SQC_WALK || c == SQC_CLIMB) {   /* MODE x RANGE */
            int32_t i = (((int32_t)(SQ_WMODE(*ap) * 4u + SQ_WRNG(*ap)) + d) % 16 + 16) % 16;
            *ap = SQ_WARG(SQ_WRATE(*ap), (uint32_t)i / 4u, (uint32_t)i % 4u);
        } else if (c == SQC_ECHO) {
            *ap = (uint8_t)((*ap & SQ_ECHO_EVEN) | (uint32_t)clamp((int32_t)(*ap & 0x7Fu) + d, 0, 6));
        } else if (c == SQC_JUMP) {
            *ap = (uint8_t)clamp((int32_t)*ap + e, 0, (int32_t)sp_steps(tr) - 1);
        } else {
            *ap = (uint8_t)clamp((int32_t)*ap + d, SPC_MIN[c], SPC_MAX[c]);
        }
        if (sp_sp_put(tr, (uint32_t)ei, &s))
            return;
        spc_text(tr, &seq_pat(tr)->ev[ei], &s, c, *ap, t);
        app_say(SPC_N[c], t);
    }
}

/* ----------------------------------------------------------------------------------- the page's knobs --- */
static void sp_knob(uint32_t tr, uint32_t pg, uint32_t k, int32_t e)
{
    char t[24] = "";
    if (pg == P_STEP && k == 0u) {                    /* STEP: the cursor, stopping at either end */
        sq_ui.cur = (uint8_t)clamp((int32_t)sp_cur(tr) + e, 0, (int32_t)sp_steps(tr) - 1);
        sq_ui.ni = 0;
        sp_step_text(tr, t);
        app_say("STEP", t);
        return;
    }
    if (pg == P_IDEA) {
        ia_knob(tr, k, e);
        return;
    }
    if (sp_editing_refused())
        return;
    if (pg == P_NOTE) {
        sp_note_knob(tr, k, e);
    } else if (pg == P_SPICE) {
        sp_spice_knob(tr, k, e);
    } else if (sp_drums(tr)) {
        if (k == 1u) {
            sq_ui.lane = (uint8_t)sp_lane_step(sq_ui.lane % SP_NLANES, e > 0 ? 1 : -1);
            app_say("LANE", DL_N[sq_ui.lane]);
        } else if (k == 2u) {
            sp_drum_hit(tr, e);
        } else {
            sp_drum_acc(tr, e);
        }
    } else if (k == 1u) {
        sp_step_note(tr, e);
    } else if (k == 2u) {
        sp_step_len(tr, e);
    } else {
        sp_step_move(tr, e);
    }
}

/* the page's card k: its name, its word */
static void sp_card(uint32_t tr, uint32_t pg, uint32_t k, const char **name, char *w)
{
    static const char *const N_STEP[4] = {"STEP", "NOTE", "LENGTH", "MOVE"};
    static const char *const N_KIT[4] = {"STEP", "LANE", "HIT", "ACCENT"};
    static const char *const N_NOTE[4] = {"NOTE", "FLAG 1", "FLAG 2", "VELOCITY"};
    static const char *const N_SPICE[4] = {"NOTE", "TYPE", "VALUE", "SPICE"};
    const sq_pat_t *p = seq_pat(tr);
    uint8_t ix[SQ_MAXAT];
    uint32_t c = sp_cur(tr), n = sp_at(tr, c, ix);
    int32_t ei = sp_focus(tr);
    char b[8];
    k &= 3u;
    if (pg == P_IDEA) {
        ia_card(tr, k, name, w);
        return;
    }
    if (pg == P_STEP) {
        *name = sp_drums(tr) ? N_KIT[k] : CR_CHORDY(ROLE(tr)) && k == 1u ? "CHORD" : N_STEP[k];   /* (a chord track: CHORD) */
        if (k == 0u) {
            sp_step_text(tr, w);
        } else if (sp_drums(tr)) {
            int32_t h = sp_hit_at(tr, c, sq_ui.lane);
            if (k == 1u)
                text_cat(w, DL_N[sq_ui.lane]);
            else if (k == 2u)
                text_cat(w, HM_N[h < 0 ? HM_OFF : hm_of(p->ev[h].val)]);
            else
                text_cat(w, h < 0 ? "-" : p->ev[h].vel >= 127u ? "ON" : "OFF");
        } else if (!n) {
            text_cat(w, "-");
        } else if (k == 1u) {
            sp_ev_text(tr, &p->ev[ix[0]], w);
            if (n > 1u) {
                text_cat(w, " +");
                int_text((int32_t)n - 1, b);
                text_cat(w, b);
            }
        } else if (k == 2u) {
            int32_t l = ((int32_t)p->ev[ix[0]].len + SQ_TPS / 2) / SQ_TPS;
            int_text(l < 1 ? 1 : l, w);
            text_cat(w, l <= 1 ? " STEP" : " STEPS");
        } else {
            text_cat(w, "< >");
        }
        return;
    }
    *name = pg == P_NOTE ? N_NOTE[k] : N_SPICE[k];
    if (k == 0u) {
        if (ei < 0) {
            text_cat(w, "-");
        } else {
            sp_ev_text(tr, &p->ev[ei], w);
            if (n > 1u) {
                text_cat(w, " ");
                int_text((int32_t)sq_ui.ni + 1, b);
                text_cat(w, b);
                text_cat(w, "/");
                int_text((int32_t)n, b);
                text_cat(w, b);
            }
        }
        return;
    }
    if (pg == P_SPICE && k == 3u) {
        text_cat(w, sq_ui.cp ? "2 OF 2" : "1 OF 2");
        return;
    }
    if (ei < 0) {
        text_cat(w, "-");
        return;
    }
    {
        const sq_sp_t *s = seq_sp(tr, (uint32_t)ei);
        if (pg == P_NOTE) {
            if (k == 3u) {
                int_text(p->ev[ei].vel, w);
            } else if (sp_drums(tr)) {
                text_cat(w, "-");
            } else {
                sq_sp_t c2 = *s;
                nf_pair(tr, ei, &c2);
                text_cat(w, NF_N_[k == 1u ? sq_ui.fa : sq_ui.fb]);
            }
        } else {
            uint32_t cc = sq_ui.cp ? s->comp2 : s->comp, a = sq_ui.cp ? s->carg2 : s->carg;
            if (k == 1u)
                spt_text(cc, a, w);
            else if (cc == SQC_NONE || cc == SQC_REV || cc == SQC_FILL || cc == SQC_KILL)
                text_cat(w, "-");
            else
                spc_text(tr, &p->ev[ei], s, cc, a, w);
        }
    }
}

/* ------------------------------------------------------------------------------------- SEQ held: clears --- */
static void sp_layer_key(uint32_t k)
{
    uint32_t tr = set.sel, n, i;
    uint8_t ix[SQ_MAXAT];
    char t[24] = "";
    if (k == SL_TRACK) {
        seq_clear(tr);
        app_say("CLR TRACK", ROLE_NAME[ROLE(tr)]);
    } else if (k == SL_ALL) {
        ui.ask = ASK_CLEARALL;
        app_say("CLEAR ALL?", "OCT+ YES");
    } else if (k == SL_STEP) {                        /* the cursor's step emptied, the cursor on */
        if (sp_editing_refused())
            return;
        n = sp_at(tr, sp_cur(tr), ix);
        if (n) {
            seq_undo_mark();
            sp_del(tr, ix, n);
        }
        text_cat(t, "STEP ");
        sp_step_text(tr, t);
        app_say("CLEARED", t);
        sq_ui.cur = (uint8_t)((sp_cur(tr) + 1u) % sp_steps(tr));
        sq_ui.ni = 0;
    } else if (k == SL_LANE) {                        /* DRUMS: every hit of STEP's lane */
        const sq_pat_t *p = seq_pat(tr);
        if (!sp_drums(tr)) {
            app_say("CLR LANE", "DRUMS ONLY");
            return;
        }
        if (sp_editing_refused())
            return;
        seq_undo_mark();
        for (i = p->n; i-- > 0;)
            if (sp_hit_lane(p->ev[i].val) == sq_ui.lane)
                seq_ev_del(tr, i);
        app_say("CLR LANE", DL_N[sq_ui.lane]);
    }
}
static void sp_poll(void)                             /* (every frame) the note last played, for an empty step */
{
    if (last_note >= 0 && ROLE(set.sel) != CR_DRUMS && !CR_CHORDY(ROLE(set.sel)))
        sq_ui.last = (int16_t)last_note;
}
