/* SPDX-License-Identifier: GPL-3.0-only */
/* The GUITAR role (the user's design, 2026-12-01): a chord played as a guitar plays it. Pure functions, no state of
 * the app: included by app.c.
 *  - gt_voice: the chord's pitch classes on a six-string guitar in standard tuning (E2 A2 D3 G3 B3 E4): open strings or
 *    one hand position of four frets, every string from the lowest played to the top sounding, the lowest string the
 *    root (or the fifth), at least four strings, open strings and a low position preferred. Cached by (mask, root).
 *  - the strum as guitchordi's (github.com/stoogs/guitchordi, GPL-3.0, firmware/app.c rhythm_tick): the strings low to
 *    high (UP: reversed), string i at i * span / (n - 1); humanity jitters the timing and the velocity. */

#define GT_STR 6u
static const uint8_t GT_OPEN[GT_STR] = {40, 45, 50, 55, 59, 64};

typedef struct { uint16_t mask; uint8_t root, n, nt[GT_STR]; } gt_cache_t;
#define GT_NCACHE 12u
static gt_cache_t gt_cache[GT_NCACHE];
static uint32_t gt_cache_at;

/* the search (a depth-first walk over the strings, only frets whose note is in the chord) */
typedef struct {
    uint32_t mask, root, fifth, tones;
    int32_t best;
    uint8_t cur[GT_STR], bestf[GT_STR];      /* the fret a string, 0xFF muted */
    uint8_t pos, s0;
} gt_srch_t;

static uint32_t gt_pop(uint32_t m)
{
    uint32_t n = 0;
    for (; m; m &= m - 1u)
        n++;
    return n;
}

static void gt_eval(gt_srch_t *q)
{
    uint32_t i, j, got = 0, nstr = 0, open = 0, pcs, fr = 0, dup = 0;
    int32_t cost, lowpc;
    for (i = q->s0; i < GT_STR; i++) {
        got |= 1u << ((GT_OPEN[i] + q->cur[i]) % 12u);
        nstr++;
        open += q->cur[i] == 0;
        fr += q->cur[i];
        for (j = q->s0; j < i; j++)                   /* (the same note on two strings: a doubling, a little worse) */
            dup += GT_OPEN[i] + q->cur[i] == GT_OPEN[j] + q->cur[j];
    }
    pcs = gt_pop(got & q->mask);
    /* a chord tone missing 16; the frets (a low position, few stretched); doubled notes; strings muted below; an
     * open string a little better */
    cost = (int32_t)(q->tones - pcs) * 16 + (int32_t)fr / 2 + (int32_t)dup * 4 + (int32_t)q->s0 * 2 - (int32_t)open;
    if (nstr < 4u)
        cost += (int32_t)(4u - nstr) * 20;
    lowpc = (int32_t)((GT_OPEN[q->s0] + q->cur[q->s0]) % 12u);
    if (lowpc == (int32_t)q->root)
        ;
    else if (lowpc == (int32_t)q->fifth)
        cost += 6;
    else
        cost += 40;
    if (cost < q->best) {
        q->best = cost;
        for (i = 0; i < GT_STR; i++)
            q->bestf[i] = i < q->s0 ? 0xFFu : q->cur[i];
    }
}

static void gt_walk(gt_srch_t *q, uint32_t s)
{
    uint32_t f, lo = q->pos, hi = q->pos + 3u;
    if (s == GT_STR) {
        gt_eval(q);
        return;
    }
    if (q->mask >> (GT_OPEN[s] % 12u) & 1u) {          /* the open string */
        q->cur[s] = 0;
        gt_walk(q, s + 1u);
    }
    for (f = lo; f <= hi; f++)
        if (q->mask >> ((GT_OPEN[s] + f) % 12u) & 1u) {
            q->cur[s] = (uint8_t)f;
            gt_walk(q, s + 1u);
        }
}

/* the chord's notes (any octaves; nt0 .. its n notes) as a guitar's, ascending; returns the count (0: no shape found) */
static uint32_t gt_voice(const uint8_t *chord, uint32_t cn, uint8_t *out)
{
    gt_srch_t q;
    uint32_t i, n = 0, mask = 0;
    for (i = 0; i < cn; i++)
        mask |= 1u << (chord[i] % 12u);
    if (!cn)
        return 0;
    for (i = 0; i < GT_NCACHE; i++)
        if (gt_cache[i].n && gt_cache[i].mask == mask && gt_cache[i].root == chord[0] % 12u) {
            for (n = 0; n < gt_cache[i].n; n++)
                out[n] = gt_cache[i].nt[n];
            return n;
        }
    q.mask = mask;
    q.root = chord[0] % 12u;
    q.fifth = (q.root + 7u) % 12u;
    q.tones = gt_pop(mask > 0xFFFu ? 0xFFFu : mask);
    if (q.tones > 5u)                                 /* (a big chord: the fifth may go) */
        q.tones = 5u;
    q.best = 1000;
    for (q.s0 = 0; q.s0 <= 2u; q.s0++)
        for (q.pos = 1; q.pos <= 10u; q.pos++)
            gt_walk(&q, q.s0);                        /* (the strings below s0 muted: gt_eval starts at s0) */
    if (q.best >= 1000)
        return 0;
    for (i = 0; i < GT_STR; i++)
        if (q.bestf[i] != 0xFFu)
            out[n++] = (uint8_t)(GT_OPEN[i] + q.bestf[i]);
    {
        gt_cache_t *c = &gt_cache[gt_cache_at++ % GT_NCACHE];
        c->mask = (uint16_t)mask;
        c->root = (uint8_t)q.root;
        c->n = (uint8_t)n;
        for (i = 0; i < n; i++)
            c->nt[i] = out[i];
    }
    return n;
}

/* the track's guitar settings (set.gtr[tr]): the strum mode, the repeat division, the humanity (guitchordi's: default 20 %) */
enum { GM_DOWN, GM_UP, GM_ALT, GM_BLOCK, GM_BASSCH, GM_UDU, GM_N };
enum { GS_MODE, GS_DIV, GS_HUM, GS_N };
#define GT_DIVS 6u
static const char *const GT_MODE_N[GM_N] = {"DOWN", "UP", "ALT", "BLOCK", "BASS+CH", "UP-DN-UP"};
static const char *const GT_DIV_N[GT_DIVS] = {"OFF", "1/4", "1/8T", "1/8", "1/16T", "1/16"};
static const uint8_t GT_DIV_U[GT_DIVS] = {0, 12, 8, 6, 4, 3};   /* in twelfths of a beat: the repeat's step (ms = 5000 x u / BPM) */
static const uint8_t GT_SET0[GS_N] = {GM_ALT, 3, 20};          /* (ALT, 1/8, 20 %) */
#define GT_HUM_MAX 100u

/* a timing jitter in samples at 44.1 kHz and a velocity factor, both scaled by the humanity h (%) */
static uint32_t gt_rng = 0x2545F491u;
static uint32_t gt_rand(void)
{
    gt_rng ^= gt_rng << 13;
    gt_rng ^= gt_rng >> 17;
    gt_rng ^= gt_rng << 5;
    return gt_rng;
}
static int32_t gt_jit_frames(uint32_t h) { return ((int32_t)(gt_rand() % 177u) - 88) * (int32_t)h / 10; }
static int32_t gt_jit_vel(uint32_t vel, uint32_t h)   /* vel x (1 + (rand % 201 - 100) x 0.0001 x h) */
{
    int32_t d = ((int32_t)(gt_rand() % 201u) - 100) * (int32_t)h;   /* 1/10000 */
    return (int32_t)vel + (int32_t)vel * d / 10000;
}

#define GT_DAMP_MS 150u                       /* a new chord: the old chord's other strings are damped after this
 */
#define GT_RING_MS 12000u                     /* a released GUITAR string rings this long, then its note-off */
