/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The sequencer (seq.h). Part of app.c's unity build (plat.h and synth.h in scope).
 *
 * Time: the transport counts ticks (SQ_TPS a 1/16 step) from the top, below zero in the count-in. Each track's place is
 * the tick modulo its length; an event starts when its place comes round (an odd step's SWING later) and ends len
 * ticks on. Recording keeps a press until its release (seq_rec_on, seq_rec_off), then writes one event: its start on
 * the grid as REC Q says, its length as held (on the grid at REC Q 100). An event that lands ahead of the playhead is
 * marked SQ_NEW and skipped the first time round: the player has just played it. A chord recorded on CHORDS replaces the
 * chords it covers (the track is one chord after another), and while it is held the recorded chords keep quiet. */
#include "seq.h"

#define SQ_FS 44100u                                 /* the platform's sample rate */
#define SQ_BAR (16 * SQ_TPS)
#define SQ_BEAT (4 * SQ_TPS)
#define SQ_NACT 16u                                  /* events sounding a track at once */
#define SQ_NREC 12u                                  /* presses held while recording */

typedef struct { uint8_t used, kind, n, hold, vel, notes[6]; int32_t end, rep_at, rep; } sq_act_t;   /* (hold: a HOLD's) */
typedef struct { uint8_t used, tr, kind, vel; uint16_t val, gen; int32_t on; } sq_rec_t;   /* (gen: in the handle) */

static sq_pat_t sq_pat[SQ_TRACKS] __attribute__((section(".pool")));
/* UNDO's patterns (before the last take or clear), in a buffer the app also lends a USB restore or resource transfer
 * (app.h APP_BACKUP_BUF: stopped, main loop; seq_undo_forget after) */
uint8_t seq_scratch[sizeof(sq_pat_t) * SQ_TRACKS] __attribute__((section(".pool"), aligned(4)));
#define sq_undo_pat ((sq_pat_t *)seq_scratch)
_Static_assert(sizeof(sq_pat_t) * SQ_TRACKS >= 3840u, "UNDO's buffer: a restore's 3840 B (plat.h APP_BACKUP_BUF)");
static uint8_t sq_undo_ok;
void seq_undo_forget(void) { sq_undo_ok = 0; }
static sq_act_t sq_act[SQ_TRACKS][SQ_NACT];
static sq_rec_t sq_rec[SQ_NREC];

static volatile uint8_t sq_on;                       /* playing */
static volatile int32_t sq_pos;                      /* the tick to come (< 0: counting in) */
static uint32_t sq_frac;                             /* samples into it, x 256 */
static volatile uint32_t sq_tick_len = 3528000u / 90u;   /* a tick in samples x 256: 44100 x 60 x 256 / (BPM x 4 x 48) */
static volatile uint8_t sq_swing_pct = 50, sq_shuffle_pct = 50, sq_click_on, sq_cin_on, sq_q = 100, sq_mode = SQ_LOOP;
static volatile int8_t sq_arm = -1;
enum { RS_OFF, RS_WAIT, RS_ON };
static volatile uint8_t sq_rs;                       /* recording: off, waiting for step 1 (ONCE), on */
static volatile int32_t sq_rec_end;                  /* ONCE: the tick the pass ends */
static uint8_t sq_took;                              /* this arming has taken its UNDO snapshot */
static volatile uint8_t sq_chord_held;               /* a chord held while recording CHORDS: its recorded ones quiet */
static volatile uint32_t sq_pass_done;               /* ONCE passes completed (the UI says so) */
static void sq_rec_close(int32_t now);

static int32_t sq_mod(int32_t a, int32_t m) { a %= m; return a < 0 ? a + m : a; }
static int32_t sq_len(uint32_t tr) { return (int32_t)sq_pat[tr].steps * SQ_TPS; }

/* where an event starts, swing included (ticks into the pattern) */
static int32_t sq_start(const sq_ev_t *e, int32_t len)
{
    int32_t at = e->at, d = ((int32_t)sq_swing_pct - 50) * SQ_TPS / 50;
    if ((at / SQ_TPS) & 1)
        at += d;
    else if ((at / SQ_TPS) % 4 == 2)                 /* SHUFFLE: the off eighths late (the beat's long and short) */
        at += ((int32_t)sq_shuffle_pct - 50) * (4 * SQ_TPS) / 100;
    return sq_mod(at, len);
}

/* ------------------------------------------------------------------------------------- the audio side --- */
/* each track's place: the step it plays (its own map: on from step to step, unless a JUMP or a REV turned it), the
 * passes of its pattern since the top, a TONAL's degrees for the rest of the pass, the pitch it bends (BEND, SLD) */
typedef struct {
    uint8_t cur, rev;                                /* the step playing; REV: going back to step 1 */
    int16_t next;                                    /* JUMP: the step after this one (-1 none) */
    uint16_t pass;
    int8_t tonal;
    int16_t last;                                    /* SLD: the note before (-1 none) */
    int32_t b_from, b_to, b_t0, b_len, b_end;        /* the bend (cents): from .. to over b_len ticks, held to b_end */
} sq_trk_t;
static sq_trk_t sq_trk[SQ_TRACKS];
static volatile int32_t sq_bend_c[SQ_TRACKS];        /* the bend now (cents; the main loop reads it: seq_bend) */
/* strikes to come: a ratchet's, an echo's, a pulse's, an arpeggio's notes (ticks since the top) */
#define SQ_NSTRIKE 44u                               /* (49 -> 44: 80 B for the ASSIST page's undo log and state (edit.c as_log, ui.as_*); 57 -> 52: 80 B for DRIVE's DC blocker (16 B pool, 44 B RAM code); 52 -> 49: 48 B for the BASS drive (pool, 12 floats); was 64: 64 B for the unison gap's two parameters, then 60 -> 57 for LOAD's checks in the RAM code) */
typedef struct { int32_t at; uint16_t val, len; uint8_t used, tr, kind, vel; int8_t shift; } sq_strike_t;
static sq_strike_t sq_str[SQ_NSTRIKE];
static uint32_t sq_rnd_s = 0x2545F491u;
static uint32_t sq_rnd(void)
{
    sq_rnd_s ^= sq_rnd_s << 13;
    sq_rnd_s ^= sq_rnd_s >> 17;
    sq_rnd_s ^= sq_rnd_s << 5;
    return sq_rnd_s;
}

static void sq_off_all(uint32_t tr, int chords_only)  /* (chords only: a HOLD's ring on) */
{
    uint32_t i;
    for (i = 0; i < SQ_NACT; i++) {
        sq_act_t *a = &sq_act[tr][i];
        if (a->used && (!chords_only || (a->kind == SQ_CHORD && !a->hold))) {
            seq_hook_off(tr, a->notes, a->n);
            a->used = 0;
        }
    }
}
static void sq_str_drop(uint32_t tr)                  /* the track's strikes to come gone */
{
    uint32_t i;
    for (i = 0; i < SQ_NSTRIKE; i++)
        if (sq_str[i].used && sq_str[i].tr == tr)
            sq_str[i].used = 0;
}
static void sq_trk_reset(uint32_t tr)
{
    sq_trk[tr] = (sq_trk_t){0, 0, -1, 0, 0, -1, 0, 0, 0, 0, 0};
    sq_bend_c[tr] = 0;
}
static void sq_strike(uint32_t tr, int32_t at, uint32_t kind, uint32_t val, uint32_t vel, int32_t len, int32_t shift)
{
    uint32_t i;
    for (i = 0; i < SQ_NSTRIKE; i++)
        if (!sq_str[i].used) {
            sq_str[i] = (sq_strike_t){at, (uint16_t)val, (uint16_t)(len < 1 ? 1 : len), 1, (uint8_t)tr, (uint8_t)kind,
                                      (uint8_t)(vel < 1u ? 1u : vel > 127u ? 127u : vel), (int8_t)shift};
            return;
        }
}

static void sq_fire_v(uint32_t tr, uint32_t kind, uint32_t val, uint32_t vel, int32_t len, int32_t shift, int hold, int32_t t)
{
    uint32_t i;
    sq_act_t *a = 0;
    for (i = 0; i < SQ_NACT && !a; i++)
        if (!sq_act[tr][i].used)
            a = &sq_act[tr][i];
    if (!a) {                                        /* all sounding: the one ending first makes room */
        a = &sq_act[tr][0];
        for (i = 1; i < SQ_NACT; i++)
            if (sq_act[tr][i].end < a->end)
                a = &sq_act[tr][i];
        seq_hook_off(tr, a->notes, a->n);
    }
    if (kind == SQ_CHORD)
        sq_off_all(tr, 1);                           /* (a chord ends the one before) */
    a->n = (uint8_t)seq_hook_on(tr, kind, val, vel, shift, a->notes);
    a->kind = (uint8_t)kind;
    a->hold = (uint8_t)(hold != 0);
    a->end = t + (len > 0 ? len : 1);
    a->used = a->n != 0u;
    a->vel = (uint8_t)vel;
    a->rep = kind == SQ_CHORD ? (int32_t)seq_hook_repeat(tr) : 0;   /* (GUITAR: strums again at its division) */
    a->rep_at = t + a->rep;
    if (kind == SQ_CHORD)
        seq_hook_chord(val, 1);
}
static void sq_fire(uint32_t tr, const sq_ev_t *e, int32_t t)
{
    sq_fire_v(tr, SQ_KIND(e->kind), e->val, e->vel, e->len, 0, 0, t);
}

/* ------------------------------------------------------------------------- the spice (DESIGN.md §4.2) --- */
static const uint8_t SQ_TRIGS[12][2] = {{1, 2}, {2, 2}, {1, 3}, {2, 3}, {3, 3}, {1, 4}, {2, 4}, {3, 4}, {4, 4}, {1, 8},
                                        {0, 1}, {0, 2}};   /* a of b passes; {0,1} FIRST, {0,2} NOT FIRST */
static const uint8_t SQ_RATES[8] = {2, 3, 4, 6, 8, 1, 1, 1}, SQ_SLOW[8] = {0, 0, 0, 0, 0, 0, 2, 4};
static const uint8_t SQ_WRATES[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 16};
static const uint8_t SQ_WDEGS[4] = {3, 5, 7, 12}, SQ_SDEGS[4] = {3, 5, 8, 15};
static int sq_trig_ok(uint32_t a, uint32_t pass)
{
    const uint8_t *g = SQ_TRIGS[a % 12u];
    if (!g[0])
        return g[1] == 1u ? pass == 0u : pass != 0u;
    return pass % g[1] == (uint32_t)g[0] - 1u;
}
static int32_t sq_walk(uint32_t a, uint32_t pass, uint32_t moves)   /* WALK / CLIMB: the moves made this pass */
{
    uint32_t i = pass / SQ_WRATES[SQ_WRATE(a) % 12u], p;
    switch (SQ_WMODE(a)) {
    case 0: return (int32_t)(i % (moves + 1u));                        /* UP */
    case 1: return -(int32_t)(i % (moves + 1u));                       /* DOWN */
    case 2:                                                            /* UP-DN: there and back */
        p = i % (2u * moves);
        return (int32_t)(p <= moves ? p : 2u * moves - p);
    default:                                                           /* RND: the same every time round */
        p = (i % (moves + 1u)) * 2654435761u;
        return (int32_t)((p >> 16) % (moves + 1u)) - (int32_t)(moves / 2u);
    }
}
static int32_t sq_pat_note(uint32_t tr, uint32_t i, int32_t shift, int32_t deg)   /* a note moved */
{
    int32_t n = (int32_t)(sq_pat[tr].ev[i].val & 127u);
    if (deg)
        n = seq_hook_deg(n, deg);
    return n + shift;
}
/* a step's notes as a list (the ARP's: NOTES its own, SEQ the pattern's, SCALE the scale up from its lowest), over its
 * RANGE, in its ORDER */
static uint32_t sq_arp_list(uint32_t tr, const sq_ev_t *e, uint32_t c, uint32_t a, uint8_t *out)
{
    uint8_t nt[12];
    uint32_t n = 0, i, j, r = SQ_ARNG(a), m = 0;
    if (c == SQC_ARPQ) {                             /* every note of the pattern, once, low to high */
        for (i = 0; i < sq_pat[tr].n && n < 12u; i++) {
            uint8_t v[6];
            uint32_t k, q = seq_hook_notes(tr, SQ_KIND(sq_pat[tr].ev[i].kind), sq_pat[tr].ev[i].val, v);
            for (k = 0; k < q && n < 12u; k++) {
                for (j = 0; j < n && nt[j] != v[k]; j++)
                    ;
                if (j == n)
                    nt[n++] = v[k];
            }
        }
    } else {
        n = seq_hook_notes(tr, SQ_KIND(e->kind), e->val, nt);
    }
    if (!n)
        return 0;
    for (i = 1; i < n; i++)                          /* (low to high) */
        for (j = i; j > 0 && nt[j - 1u] > nt[j]; j--) {
            uint8_t x = nt[j];
            nt[j] = nt[j - 1u];
            nt[j - 1u] = x;
        }
    if (c == SQC_ARPS) {                             /* the scale up from the lowest, 3 5 8 15 degrees */
        for (i = 0; i < SQ_SDEGS[r] && m < 16u; i++)
            out[m++] = (uint8_t)clamp(seq_hook_deg(nt[0], (int32_t)i), 0, 127);
    } else {
        for (j = 0; j <= r; j++)                     /* 1..4 octaves */
            for (i = 0; i < n && m < 16u; i++)
                out[m++] = (uint8_t)clamp((int32_t)nt[i] + 12 * (int32_t)j, 0, 127);
    }
    if (SQ_AORD(a) == 1u || SQ_AORD(a) == 2u) {     /* DOWN; UP-DN: up then back down, the ends once */
        uint8_t b[16];
        uint32_t k = 0;
        if (SQ_AORD(a) == 2u)
            for (i = 0; i < m; i++)
                b[k++] = out[i];
        for (i = m; i-- > 0;)
            if (SQ_AORD(a) == 1u || (i > 0u && i + 1u < m && k < 16u))
                b[k++] = out[i];
        for (i = 0; i < k; i++)
            out[i] = b[i];
        m = k;
    }
    return m;
}
static int sq_step_used(uint32_t tr, uint32_t st)      /* PULSE: a step that holds an event */
{
    uint32_t i, steps = sq_pat[tr].steps;
    for (i = 0; i < sq_pat[tr].n; i++)
        if (((uint32_t)sq_pat[tr].ev[i].at + SQ_TPS / 2u) / SQ_TPS % steps == st)
            return 1;
    return 0;
}

/* event e of track tr starts at tick t (its step playing: sq_trk's): played as its spice says */
static void sq_play(uint32_t tr, const sq_ev_t *e, int32_t t)
{
    sq_trk_t *k = &sq_trk[tr];
    const sq_pat_t *p = &sq_pat[tr];
    uint32_t j = SQ_SPI(e->kind), kind = SQ_KIND(e->kind), val = e->val, vel = e->vel, i, drums = 0, reps, even = 0;
    int32_t len = e->len, shift = 0, deg = k->tonal, armed = (int32_t)tr == sq_arm, hold = 0, arp = -1;
    uint8_t cc[2] = {0, 0}, ca[2] = {0, 0};
    sq_sp_t s = {0, 0, 0, 0, 0, 0};
    if (j && j <= SQ_NSP)
        s = p->sp[j - 1u];
    cc[0] = s.comp;
    ca[0] = s.carg;
    cc[1] = s.comp2;
    ca[1] = s.carg2;
    if (s.prob && sq_rnd() % 100u >= s.prob)        /* CHANCE */
        return;
    for (i = 0; i < 2u; i++) {                       /* the conditions: TRIG, FILL */
        if (cc[i] == SQC_TRIG && !sq_trig_ok(ca[i], k->pass))
            return;
        if (cc[i] == SQC_FILL && !seq_hook_fill())
            return;
    }
    drums = (uint32_t)seq_hook_kit(tr);              /* (a kit: no pitch) */
    reps = ((s.fl & SQF_RATCH) >> SQF_RATCH_SH) + 1u;
    if (s.fl & SQF_ACC)
        vel = 127;
    for (i = 0; i < 2u; i++) {
        uint32_t a = ca[i];
        switch (cc[i]) {
        case SQC_KILL:                               /* what the track sounds cut first */
            sq_off_all(tr, 0);
            sq_str_drop(tr);
            break;
        case SQC_JUMP:
            if (!armed)
                k->next = (int16_t)(a % p->steps);
            break;
        case SQC_REV:
            if (!armed && k->cur)
                k->rev = 1;
            break;
        case SQC_RAND: deg += (int32_t)(sq_rnd() % (2u * a + 1u)) - (int32_t)a; break;
        case SQC_OCT: {
            static const int8_t OCT[4] = {12, -12, 12, -12};
            if (a < 2u)
                shift += OCT[a];
            else if (a < 4u)
                shift += k->pass & 1u ? OCT[a] : 0;
            else if (a == 4u)
                shift += k->pass & 1u ? -12 : 12;
            else
                shift += sq_rnd() & 1u ? 12 : -12;
            break;
        }
        case SQC_TONAL:                              /* the rest of the pass moved */
            deg += (int32_t)a - 7 - k->tonal;
            k->tonal = (int8_t)((int32_t)a - 7);
            break;
        case SQC_WALK: deg += sq_walk(a, k->pass, SQ_WDEGS[SQ_WRNG(a)]); break;
        case SQC_CLIMB: shift += 12 * sq_walk(a, k->pass, SQ_WRNG(a) + 1u); break;
        case SQC_TOUCH:
            if (drums)
                val = (val & ~0x30u) | ((a % 3u) + 1u) << 4;
            break;
        case SQC_CHORD:
            if (kind == SQ_CHORD)
                val = SQ_ID(val) / 12u * 12u + a % 12u;
            break;
        case SQC_HOLD:
            hold = 1;
            len = a ? (int32_t)a * SQ_TPS : ((int32_t)p->steps - (int32_t)k->cur) * SQ_TPS;
            break;
        case SQC_ECHO:
            reps = (a & 0x7Fu) + 2u;
            even = a & SQ_ECHO_EVEN;
            break;
        case SQC_ARPN:
        case SQC_ARPQ:
        case SQC_ARPS:
            arp = (int32_t)i;
            break;
        default:
            break;
        }
    }
    if (!drums && kind == SQ_CHORD && deg)           /* a chord: a degree is the next chord of its set */
        val = SQ_ID(val) / 12u * 12u + (uint32_t)clamp((int32_t)(SQ_ID(val) % 12u) + deg, 0, 11);
    else if (!drums && deg)
        val = (uint32_t)clamp(seq_hook_deg((int32_t)(val & 127u), deg), 1, 127);
    if (drums)
        shift = 0;
    for (i = 0; i < 2u && !drums; i++)               /* the glides: BEND over the step, SLD from the note before */
        if (cc[i] == SQC_BEND) {
            k->b_from = 0;
            k->b_to = ((int32_t)ca[i] - 12) * 100;
            k->b_t0 = t;
            k->b_len = SQ_TPS;
            k->b_end = t + len;
        }
    if (!drums && (s.fl & SQF_SLD) && k->last >= 0 && kind == SQ_NOTE) {
        k->b_from = (k->last - (int32_t)(val & 127u) - shift) * 100;
        k->b_to = 0;
        k->b_t0 = t;
        k->b_len = SQ_TPS / 2;
        k->b_end = t + SQ_TPS / 2;
    }
    if (!drums && kind == SQ_NOTE)
        k->last = (int16_t)((int32_t)(val & 127u) + shift);
    if (!drums && kind == SQ_NOTE && (cc[0] == SQC_CHORD || cc[1] == SQC_CHORD)) {   /* a note: the chord on it */
        uint8_t v[6];
        uint32_t n = seq_hook_chord_on(val & 127u, ca[cc[0] == SQC_CHORD ? 0 : 1] % 12u, v), q;
        for (q = 0; q < n; q++)
            sq_strike(tr, t, SQ_NOTE, v[q], vel, len, shift);
        return;
    }
    if (arp >= 0) {                                  /* the ARP: its notes over the event's length */
        uint8_t l[16];
        uint32_t a = ca[arp], m = sq_arp_list(tr, e, cc[arp], a, l), r = SQ_ARATE(a) % 8u, q;
        int32_t dt = SQ_SLOW[r] ? SQ_SLOW[r] * SQ_TPS : SQ_TPS / SQ_RATES[r], at, total = len < SQ_TPS ? SQ_TPS : len;
        if (!m || drums) {
            sq_fire_v(tr, kind, val, vel, len, shift, hold, t);
            return;
        }
        if (kind == SQ_CHORD)
            seq_hook_chord(val, 1);
        for (q = 0, at = 0; at < total && q < 32u; at += dt, q++) {
            uint32_t x = SQ_AORD(a) == 3u ? sq_rnd() % m : q % m;
            sq_strike(tr, t + at, SQ_NOTE, l[x], vel, dt, shift);
        }
        return;
    }
    if (reps > 1u) {                                 /* RATCH, ECHO: strikes over the step (an ECHO fading) */
        int32_t dt = SQ_TPS / (int32_t)reps;
        for (i = 0; i < reps; i++) {
            uint32_t v = vel;
            if (i && !even && !(s.fl & SQF_RATCH))
                v = vel * (uint32_t)(100 - 18 * (int32_t)(i > 5u ? 5u : i)) / 100u;
            else if (i && !even)
                v = vel * 85u / 100u;
            sq_strike(tr, t + (int32_t)i * dt, kind, val, v, dt, shift);
        }
    } else {
        sq_fire_v(tr, kind, val, vel, len, shift, hold, t);
    }
    for (i = 0; i < 2u; i++)                         /* PULSE: again on the empty steps after it */
        if (cc[i] == SQC_PULSE) {
            uint32_t every = ca[i] % 4u + 1u, st;
            for (st = k->cur + every; st < p->steps; st += every) {
                if (sq_step_used(tr, st))
                    break;
                sq_strike(tr, t + (int32_t)(st - k->cur) * SQ_TPS, kind, val, vel * 80u / 100u, len, shift);
            }
        }
}

/* a step starts (tick t, on the grid): each track on to its next step */
static void sq_steps_on(int32_t t)
{
    uint32_t tr;
    for (tr = 0; tr < SQ_TRACKS; tr++) {
        sq_trk_t *k = &sq_trk[tr];
        uint32_t steps = sq_pat[tr].steps ? sq_pat[tr].steps : 1u;
        if (t == 0) {                                /* the top */
            sq_trk_reset(tr);
        } else if ((int32_t)tr == sq_arm) {          /* recording: the plain map (what is played lands where heard) */
            k->cur = (uint8_t)((uint32_t)(t / SQ_TPS) % steps);
            k->rev = 0;
            k->next = -1;
            if (!k->cur)
                k->pass++;
        } else if (k->next >= 0) {
            k->cur = (uint8_t)((uint32_t)k->next % steps);
            k->next = -1;
            k->rev = 0;
        } else if (k->rev) {
            if (k->cur == 0u || k->cur >= steps) {   /* back at step 1: forwards again */
                k->rev = 0;
                k->cur = (uint8_t)(1u % steps);
            } else {
                k->cur--;
            }
        } else {
            k->cur = (uint8_t)((k->cur + 1u) % steps);
            if (!k->cur) {
                k->pass++;
                k->tonal = 0;
            }
        }
        if (k->cur >= steps)
            k->cur = 0;
    }
}

static void sq_bend_tick(uint32_t tr, int32_t t)
{
    sq_trk_t *k = &sq_trk[tr];
    int32_t c = 0;
    if (t < k->b_end) {
        int32_t d = t - k->b_t0;
        c = d >= k->b_len || k->b_len <= 0 ? k->b_to : k->b_from + (k->b_to - k->b_from) * d / k->b_len;
    }
    sq_bend_c[tr] = c;
}

static void sq_tick(void)
{
    int32_t t = sq_pos;
    uint32_t tr, i;
    if (sq_mod(t, SQ_BEAT) == 0 && (sq_click_on || t < 0))
        synth_click(sq_mod(t, SQ_BAR) == 0);
    if (t >= 0) {
        if (sq_mod(t, SQ_BAR) == 0) {                /* (before the bar's events: the form's mutes and key, the song) */
            uint32_t b = seq_hook_bar((uint32_t)(t / SQ_BAR));
            if (b != SQ_BAR_ON) {                    /* (a section in from its top, or the song's end) */
                sq_rec_close(t);
                for (tr = 0; tr < SQ_TRACKS; tr++) {
                    sq_off_all(tr, 0);
                    sq_str_drop(tr);
                }
                sq_arm = -1;
                sq_rs = RS_OFF;
                if (b == SQ_BAR_STOP) {
                    sq_on = 0;
                    return;
                }
                t = 0;
            }
        }
        if (sq_mod(t, SQ_TPS) == 0)
            sq_steps_on(t);
        for (tr = 0; tr < SQ_TRACKS; tr++) {         /* what ends now */
            for (i = 0; i < SQ_NACT; i++) {
                sq_act_t *a = &sq_act[tr][i];
                if (a->used && a->end <= t) {
                    seq_hook_off(tr, a->notes, a->n);
                    a->used = 0;
                } else if (a->used && a->rep > 0 && t >= a->rep_at) {
                    seq_hook_restrike(tr, a->notes, a->n, a->vel);
                    a->rep_at += a->rep;
                    if (a->rep_at <= t)
                        a->rep_at = t + a->rep;
                }
            }
            sq_bend_tick(tr, t);
        }
        for (i = 0; i < SQ_NSTRIKE; i++)             /* the strikes due */
            if (sq_str[i].used && sq_str[i].at <= t) {
                sq_strike_t s = sq_str[i];
                sq_str[i].used = 0;
                sq_fire_v(s.tr, s.kind, s.val, s.vel, s.len, s.shift, 0, t);
            }
        if (sq_arm >= 0) {                           /* ONCE: the pass starts at the track's step 1, ends a length on */
            int32_t len = sq_len((uint32_t)sq_arm);
            if (sq_rs == RS_WAIT && sq_mod(t, len) == 0) {
                sq_rs = RS_ON;
                sq_rec_end = t + len;
            } else if (sq_rs == RS_ON && sq_mode == SQ_ONCE && t >= sq_rec_end) {
                sq_rec_close(t);                     /* the pass is whole: what is still held ends here */
                sq_rs = RS_OFF;
                sq_arm = -1;
                sq_pass_done++;
            }
        }
        for (tr = 0; tr < SQ_TRACKS; tr++) {         /* what starts now, and a step ahead (CHORDS: the keys' maps) */
            sq_pat_t *p = &sq_pat[tr];
            int32_t len = sq_len(tr), in = sq_mod(t, SQ_TPS), now = (int32_t)sq_trk[tr].cur * SQ_TPS + in;
            int32_t ahead = sq_mod(now + SQ_TPS, len);
            for (i = 0; i < p->n; i++) {
                sq_ev_t *e = &p->ev[i];
                int32_t s = sq_start(e, len);
                if (s == now) {
                    if (e->kind & SQ_NEW)
                        e->kind &= (uint8_t)~SQ_NEW;
                    else if (!(sq_chord_held && SQ_KIND(e->kind) == SQ_CHORD && (int32_t)tr == sq_arm))
                        sq_play(tr, e, t);
                } else if (s == ahead && tr == 0u && SQ_KIND(e->kind) == SQ_CHORD && !(e->kind & SQ_NEW)) {
                    seq_hook_chord(e->val, 0);
                }
            }
        }
    }
    sq_pos = t + 1;
}

void seq_render(uint32_t frames)
{
    if (!sq_on)
        return;
    sq_frac += frames << 8;
    while (sq_frac >= sq_tick_len) {
        sq_frac -= sq_tick_len;
        sq_tick();
    }
}

/* -------------------------------------------------------------------------------------- the main loop --- */
void seq_init(void)
{
    uint32_t tr;
    memset(sq_pat, 0, sizeof sq_pat);
    for (tr = 0; tr < SQ_TRACKS; tr++)
        sq_pat[tr].steps = SQ_DSTEP;                 /* 2 bars of 1/16 */
}

uint32_t seq_passes(void) { return sq_pass_done; }

void seq_play(int on)
{
    uint32_t f = plat_lock(), tr;
    if (on && !sq_on) {
        sq_pos = sq_cin_on && sq_arm >= 0 ? -SQ_BAR : 0;
        sq_frac = sq_tick_len;                       /* (the first tick at once) */
        if (sq_arm >= 0)
            sq_rs = sq_mode == SQ_ONCE ? RS_WAIT : RS_ON;
        sq_on = 1;
    } else if (!on && sq_on) {
        sq_on = 0;
        sq_rec_close(sq_pos);
        for (tr = 0; tr < SQ_TRACKS; tr++) {
            sq_off_all(tr, 0);
            sq_str_drop(tr);
        }
        sq_arm = -1;
        sq_rs = RS_OFF;
    }
    plat_unlock(f);
}
int seq_playing(void) { return sq_on; }
int seq_counting(void) { return sq_on && sq_pos < 0; }

float seq_playhead(uint32_t cycle)
{
    float fr, t;
    if (!sq_on || sq_pos < 0)
        return -1.0f;
    fr = (float)sq_frac / (float)sq_tick_len;       /* (the tick to come is sq_pos: this far past the one before) */
    if (fr > 1.0f)
        fr = 1.0f;
    t = (float)sq_mod(sq_pos - 1, (int32_t)cycle) + fr;
    return t >= (float)cycle ? t - (float)cycle : t;
}

void seq_restart(void)
{
    uint32_t f = plat_lock(), tr;
    if (sq_on && sq_pos >= 0) {
        for (tr = 0; tr < SQ_TRACKS; tr++) {
            sq_off_all(tr, 0);
            sq_str_drop(tr);
        }
        sq_rec_close(sq_pos);
        sq_pos = 0;
        sq_frac = sq_tick_len;
        if (sq_arm >= 0 && sq_mode == SQ_ONCE)
            sq_rs = RS_WAIT;
    }
    plat_unlock(f);
}

void seq_tempo(uint32_t bpm) { sq_tick_len = 3528000u / (bpm < 40u ? 40u : bpm > 240u ? 240u : bpm); }
void seq_shuffle(uint32_t pct) { sq_shuffle_pct = (uint8_t)(pct < 50u ? 50u : pct > 75u ? 75u : pct); }
void seq_swing(uint32_t pct) { sq_swing_pct = (uint8_t)(pct < 50u ? 50u : pct > 75u ? 75u : pct); }
void seq_click(int on) { sq_click_on = (uint8_t)(on != 0); }
void seq_countin(int on) { sq_cin_on = (uint8_t)(on != 0); }
void seq_recq(uint32_t pct) { sq_q = (uint8_t)(pct > 100u ? 100u : pct); }
void seq_rec_mode(uint32_t mode) { sq_mode = (uint8_t)(mode == SQ_ONCE ? SQ_ONCE : SQ_LOOP); }

void seq_arm(int32_t tr)
{
    uint32_t f = plat_lock();
    int start = 0;
    if (tr >= (int32_t)SQ_TRACKS)
        tr = -1;
    sq_rec_close(sq_pos);
    if (tr < 0) {
        sq_arm = -1;
        sq_rs = RS_OFF;
    } else {
        if (sq_arm < 0)
            sq_took = 0;                             /* (a new arming: its first take is one UNDO) */
        sq_arm = (int8_t)tr;
        if (!sq_on)
            start = 1;
        else
            sq_rs = sq_mode == SQ_ONCE ? RS_WAIT : RS_ON;
    }
    plat_unlock(f);
    if (start)
        seq_play(1);
}
int32_t seq_armed(void) { return sq_arm; }
int seq_recording(void) { return sq_arm >= 0 && sq_rs == RS_ON && sq_pos >= 0; }

static uint8_t sq_lent;                          /* UNDO's buffer lent (seq_undo_lend): no snapshot */
void seq_undo_lend(int on)
{
    sq_lent = (uint8_t)(on != 0);
    if (on)
        sq_undo_ok = 0;
}
static void sq_snapshot(void)
{
    if (sq_lent) {                               /* (the buffer holds the song's next section: nothing to undo) */
        sq_undo_ok = 0;
        return;
    }
    memcpy(sq_undo_pat, sq_pat, sizeof sq_pat);   /* (seq_scratch: the same size) */
    sq_undo_ok = 1;
}

uint32_t seq_rec_on(uint32_t tr, uint32_t kind, uint32_t val, uint32_t vel)
{
    uint32_t f = plat_lock(), i, h = 0;
    int32_t at = sq_pos;
    if ((int32_t)tr == sq_arm && sq_on && (sq_rs == RS_ON || (sq_rs == RS_WAIT && sq_mode == SQ_ONCE)) &&
        (at >= -2 * SQ_TPS)) {
        int32_t len = sq_len(tr);
        if (sq_rs == RS_WAIT) {                      /* ONCE, waiting: only the last eighth before step 1 counts */
            int32_t to1 = len - sq_mod(at, len);
            if (to1 > 2 * SQ_TPS)
                goto out;
            at += to1;
        } else if (at < 0) {
            at = 0;                                  /* (the count-in's last eighth: onto step 1) */
        }
        for (i = 0; i < SQ_NREC; i++)
            if (!sq_rec[i].used) {
                uint16_t g = (uint16_t)(sq_rec[i].gen + 1u);
                sq_rec[i] = (sq_rec_t){1, (uint8_t)tr, (uint8_t)kind, (uint8_t)vel, (uint16_t)val, g, at};
                h = (uint32_t)g << 8 | (i + 1u);         /* (a handle kept past its slot's reuse finds nothing) */
                break;
            }
        if (h && kind == SQ_CHORD) {                 /* a chord: the recorded ones quiet while it is held */
            sq_chord_held = 1;
            sq_off_all(tr, 1);
        }
    }
out:
    plat_unlock(f);
    return h;
}

/* an event's spice slot let go (all zero: a slot no event points at) */
static void sq_sp_drop(sq_pat_t *p, uint32_t kind)
{
    uint32_t j = SQ_SPI(kind);
    if (j && j <= SQ_NSP)
        memset(&p->sp[j - 1u], 0, sizeof p->sp[0]);
}

/* chord e (index ei) on track tr replaces the chords it covers: a chord starting inside it goes, one before it that
 * sounds on into it ends where it starts */
static void sq_chord_replace(sq_pat_t *p, uint32_t ei, int32_t len)
{
    sq_ev_t e = p->ev[ei];
    uint32_t i, n = 0;
    for (i = 0; i < p->n; i++) {
        sq_ev_t *o = &p->ev[i];
        int32_t d = sq_mod((int32_t)o->at - e.at, len), back = sq_mod((int32_t)e.at - o->at, len);
        if (i != ei && SQ_KIND(o->kind) == SQ_CHORD) {
            if (d < (int32_t)e.len && (d || i < ei)) {   /* (two at one place: the newer stays) */
                sq_sp_drop(p, o->kind);
                continue;
            }
            if (back && back < (int32_t)o->len)
                o->len = (uint16_t)back;
        }
        p->ev[n++] = *o;
    }
    p->n = (uint16_t)n;
}

/* the press in slot i let go at tick now: its event written */
static void sq_rec_write(uint32_t i, int32_t now)
{
    sq_rec_t *r = &sq_rec[i];
    sq_pat_t *p = &sq_pat[r->tr];
    int32_t len = sq_len(r->tr), raw = sq_mod(r->on, len), g = (raw + SQ_TPS / 2) / SQ_TPS * SQ_TPS;
    int32_t at = g + (raw - g) * (100 - (int32_t)sq_q) / 100, held = now - r->on, ahead;
    sq_ev_t e;
    r->used = 0;
    if (r->kind == SQ_CHORD)
        sq_chord_held = 0;
    if (held > len)
        held = len;
    if (sq_q >= 100u)
        held = (held + SQ_TPS / 2) / SQ_TPS * SQ_TPS;
    if (held < SQ_TPS / 4)
        held = sq_q >= 100u ? SQ_TPS : SQ_TPS / 4;
    at = sq_mod(at, len);
    ahead = sq_mod(at - sq_mod(sq_pos, len), len);   /* (on the playhead's step or the next: just played) */
    e = (sq_ev_t){(uint16_t)at, (uint16_t)held, r->val, (uint8_t)(r->kind | (sq_on && ahead > 0 && ahead <= SQ_TPS ? SQ_NEW : 0u)), r->vel};
    if (!sq_took) {
        sq_snapshot();
        sq_took = 1;
    }
    if (p->n >= SQ_NEV)
        return;
    p->ev[p->n++] = e;
    if (r->kind == SQ_CHORD)
        sq_chord_replace(p, p->n - 1u, len);
}

static void sq_rec_close(int32_t now)               /* (locked) every press still held written as let go now */
{
    uint32_t i;
    for (i = 0; i < SQ_NREC; i++)
        if (sq_rec[i].used)
            sq_rec_write(i, now);
    sq_chord_held = 0;
}

void seq_rec_off(uint32_t h)
{
    uint32_t f = plat_lock();
    uint32_t i = (h & 0xFFu) - 1u;
    if (i < SQ_NREC && sq_rec[i].used && sq_rec[i].gen == (uint16_t)(h >> 8))
        sq_rec_write(i, sq_pos);
    plat_unlock(f);
}

void seq_clear(uint32_t tr)
{
    uint32_t f = plat_lock();
    if (tr < SQ_TRACKS) {
        sq_snapshot();
        sq_off_all(tr, 0);
        sq_str_drop(tr);
        sq_pat[tr].n = 0;
        memset(sq_pat[tr].sp, 0, sizeof sq_pat[tr].sp);
    }
    plat_unlock(f);
}

void seq_clear_all(void)
{
    uint32_t f = plat_lock(), tr;
    sq_snapshot();
    for (tr = 0; tr < SQ_TRACKS; tr++) {
        sq_off_all(tr, 0);
        sq_str_drop(tr);
        sq_pat[tr].n = 0;
        memset(sq_pat[tr].sp, 0, sizeof sq_pat[tr].sp);
    }
    plat_unlock(f);
}

void seq_undo(void)
{
    uint32_t f = plat_lock(), tr, i;
    if (sq_undo_ok) {
        for (tr = 0; tr < SQ_TRACKS; tr++) {
            sq_off_all(tr, 0);
            sq_str_drop(tr);
        }
        for (tr = 0; tr < SQ_TRACKS; tr++) {         /* (swapped a track at a time: the stack stays small) */
            sq_pat_t *a = &sq_pat[tr], *b = &sq_undo_pat[tr];
            uint16_t n = a->n > b->n ? a->n : b->n;
            uint8_t s = a->steps;
            for (i = 0; i < n; i++) {
                sq_ev_t t = a->ev[i];
                a->ev[i] = b->ev[i];
                b->ev[i] = t;
            }
            for (i = 0; i < SQ_NSP; i++) {
                sq_sp_t t = a->sp[i];
                a->sp[i] = b->sp[i];
                b->sp[i] = t;
            }
            a->steps = b->steps;
            b->steps = s;
            n = a->n;
            a->n = b->n;
            b->n = n;
            for (i = 0; i < a->n; i++)
                a->ev[i].kind &= (uint8_t)~SQ_NEW;
        }
    }
    plat_unlock(f);
}

uint32_t seq_steps(uint32_t tr) { return tr < SQ_TRACKS ? sq_pat[tr].steps : SQ_NSTEP; }
void seq_set_steps(uint32_t tr, uint32_t steps)
{
    uint32_t f = plat_lock();
    if (tr < SQ_TRACKS)
        sq_pat[tr].steps = (uint8_t)(steps < 1u ? 1u : steps > SQ_NSTEP ? SQ_NSTEP : steps);
    plat_unlock(f);
}
uint32_t seq_count(uint32_t tr) { return tr < SQ_TRACKS ? sq_pat[tr].n : 0u; }
int32_t seq_pos(void)
{
    int32_t t = sq_pos;
    return sq_on && t >= 0 ? t : -1;
}
int32_t seq_step(uint32_t tr)
{
    int32_t t = sq_pos - 1;
    if (!sq_on || t < 0 || tr >= SQ_TRACKS)
        return -1;
    return sq_trk[tr].cur;                           /* (its own map: a JUMP, a REV) */
}
int32_t seq_bend(uint32_t tr) { return tr < SQ_TRACKS && sq_on ? sq_bend_c[tr] : 0; }
const sq_pat_t *seq_pat(uint32_t tr) { return &sq_pat[tr % SQ_TRACKS]; }

/* ------------------------------------------------------------------------------------- SEQ's pages --- */
void seq_undo_mark(void)
{
    uint32_t f = plat_lock();
    sq_snapshot();
    plat_unlock(f);
}
void seq_ev_put(uint32_t tr, uint32_t i, const sq_ev_t *e)
{
    uint32_t f = plat_lock();
    if (tr < SQ_TRACKS && i < sq_pat[tr].n) {
        sq_ev_t *o = &sq_pat[tr].ev[i];
        uint8_t k = o->kind;
        *o = *e;
        o->kind = (uint8_t)((e->kind & 1u) | (k & 0x7Eu));   /* (its spice kept; not new: the player plays it) */
    }
    plat_unlock(f);
}
int32_t seq_ev_add(uint32_t tr, const sq_ev_t *e)
{
    uint32_t f = plat_lock();
    int32_t i = -1;
    if (tr < SQ_TRACKS && sq_pat[tr].n < SQ_NEV) {
        i = (int32_t)sq_pat[tr].n++;
        sq_pat[tr].ev[i] = *e;
        sq_pat[tr].ev[i].kind = (uint8_t)(e->kind & 1u);
    }
    plat_unlock(f);
    return i;
}
void seq_ev_del(uint32_t tr, uint32_t i)
{
    uint32_t f = plat_lock(), j;
    if (tr < SQ_TRACKS && i < sq_pat[tr].n) {
        sq_pat_t *p = &sq_pat[tr];
        sq_sp_drop(p, p->ev[i].kind);
        for (j = i; j + 1u < p->n; j++)
            p->ev[j] = p->ev[j + 1u];
        p->n--;
    }
    plat_unlock(f);
}
const sq_sp_t *seq_sp(uint32_t tr, uint32_t i)
{
    static const sq_sp_t none;
    uint32_t j;
    if (tr >= SQ_TRACKS || i >= sq_pat[tr].n || !(j = SQ_SPI(sq_pat[tr].ev[i].kind)) || j > SQ_NSP)
        return &none;
    return &sq_pat[tr].sp[j - 1u];
}
int seq_sp_set(uint32_t tr, uint32_t i, const sq_sp_t *s)
{
    uint32_t f, j, used = 0, k;
    int r = 0, zero = !(s->fl | s->prob | s->comp | s->carg | s->comp2 | s->carg2);
    if (tr >= SQ_TRACKS)
        return -1;
    f = plat_lock();
    if (i < sq_pat[tr].n) {
        sq_pat_t *p = &sq_pat[tr];
        sq_ev_t *e = &p->ev[i];
        j = SQ_SPI(e->kind);
        if (zero) {                                  /* none: its slot let go */
            sq_sp_drop(p, e->kind);
            e->kind &= (uint8_t)~0x7Eu;
        } else {
            if (!j || j > SQ_NSP) {                  /* a slot no event points at */
                for (k = 0; k < p->n; k++)
                    if (SQ_SPI(p->ev[k].kind))
                        used |= 1u << (SQ_SPI(p->ev[k].kind) - 1u);
                for (j = 1; j <= SQ_NSP && (used >> (j - 1u) & 1u); j++)
                    ;
            }
            if (j > SQ_NSP) {
                r = -1;
            } else {
                p->sp[j - 1u] = *s;
                e->kind = (uint8_t)((e->kind & 0x81u) | j << 1);
            }
        }
    }
    plat_unlock(f);
    return r;
}

/* ------------------------------------------------------------------------------- the song's patterns --- */
uint32_t seq_pack(uint32_t tr, uint8_t *out, uint32_t *nsp)
{
    const sq_pat_t *p = &sq_pat[tr % SQ_TRACKS];
    uint32_t i, n = p->n > SQ_NEV ? SQ_NEV : p->n, m = 0, j;
    for (i = 0; i < n; i++, out += SQ_PACKED) {
        const sq_ev_t *e = &p->ev[i];
        uint64_t w = (uint64_t)(e->at & 0x1FFFu) | (uint64_t)(e->len > 0x1FFFu ? 0x1FFFu : e->len) << 13 |
                     (uint64_t)(e->val & 0xFFFu) << 26 | (uint64_t)(e->kind & 1u) << 38 | (uint64_t)(e->vel & 0x7Fu) << 39;
        uint32_t k;
        for (k = 0; k < SQ_PACKED; k++)
            out[k] = (uint8_t)(w >> (8u * k));
    }
    for (i = 0; i < n; i++)                          /* the spiced ones: the event's index, its spice */
        if ((j = SQ_SPI(p->ev[i].kind)) != 0u && j <= SQ_NSP && m < SQ_NSP) {
            const sq_sp_t *s = &p->sp[j - 1u];
            out[0] = (uint8_t)i;
            out[1] = s->fl;
            out[2] = s->prob;
            out[3] = s->comp;
            out[4] = s->carg;
            out[5] = s->comp2;
            out[6] = s->carg2;
            out += SQ_SPACKED;
            m++;
        }
    *nsp = m;
    return n;
}
static void sq_unpack(uint32_t tr, const uint8_t *in, uint32_t n, uint32_t nsp, uint32_t steps)
{
    sq_pat_t *p = &sq_pat[tr];
    uint32_t i;
    sq_off_all(tr, 0);
    sq_str_drop(tr);
    memset(p->sp, 0, sizeof p->sp);
    p->steps = (uint8_t)(steps < 1u ? 1u : steps > SQ_NSTEP ? SQ_NSTEP : steps);
    p->n = (uint16_t)(n > SQ_NEV ? SQ_NEV : n);
    for (i = 0; i < p->n; i++, in += SQ_PACKED) {
        uint64_t w = 0;
        sq_ev_t *e = &p->ev[i];
        uint32_t k;
        for (k = 0; k < SQ_PACKED; k++)
            w |= (uint64_t)in[k] << (8u * k);
        e->at = (uint16_t)(w & 0x1FFFu);
        e->len = (uint16_t)(w >> 13 & 0x1FFFu);
        e->val = (uint16_t)(w >> 26 & 0xFFFu);
        e->kind = (uint8_t)(w >> 38 & 1u);
        e->vel = (uint8_t)(w >> 39 & 0x7Fu);
    }
    in += (n - p->n) * SQ_PACKED;                    /* (more than a pattern holds: passed over) */
    for (i = 0; i < nsp && i < SQ_NSP; i++, in += SQ_SPACKED)
        if (in[0] < p->n) {
            p->sp[i] = (sq_sp_t){in[1], in[2], in[3], in[4], in[5], in[6]};
            p->ev[in[0]].kind = (uint8_t)((p->ev[in[0]].kind & 1u) | (i + 1u) << 1);
        }
}
void seq_unpack(uint32_t tr, const uint8_t *in, uint32_t n, uint32_t nsp, uint32_t steps)
{
    uint32_t f = plat_lock();
    if (tr < SQ_TRACKS)
        sq_unpack(tr, in, n, nsp, steps);
    plat_unlock(f);
}
void seq_isr_load(uint32_t tr, const uint8_t *in, uint32_t n, uint32_t nsp, uint32_t steps)
{
    if (tr < SQ_TRACKS)
        sq_unpack(tr, in, n, nsp, steps);
}
void seq_isr_off(uint32_t tr)
{
    if (tr < SQ_TRACKS) {
        sq_off_all(tr, 0);
        sq_str_drop(tr);
    }
}
