/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The scale, the tiers and the key maps (tiers.h; docs/DESIGN.md §2.2). Part of app.c's unity build. */
#include "tiers.h"

#define PCB(pc) (1u << ((uint32_t)(pc) % 12u))

/* the circle of fifths' distance between two pitch classes, 0..6 */
static uint32_t cr_fifths(uint32_t a, uint32_t b)
{
    uint32_t f = ((b + 12u - a % 12u) * 7u) % 12u;
    return f > 6u ? 12u - f : f;
}

uint16_t cr_scale(const cr_chord_t *set, uint32_t n)
{
    uint32_t cnt[12] = {0}, i, pc, k, r1 = n ? set[0].root : 0u;
    uint16_t sc = 0;
    for (i = 0; i < n; i++)
        for (pc = 0; pc < 12u; pc++)
            if (set[i].pcs >> pc & 1u)
                cnt[pc] += i == 0u ? 100u : 1u;           /* (chord 1's tones always in) */
    for (k = 0; k < 7u; k++) {                           /* the most used first; of equals the nearest chord 1's root
                                                          * by fifths, then the lowest */
        int32_t best = -1;
        for (pc = 0; pc < 12u; pc++) {
            if (sc >> pc & 1u || !cnt[pc])
                continue;
            if (best < 0 || cnt[pc] > cnt[best] ||
                (cnt[pc] == cnt[best] && cr_fifths(r1, pc) < cr_fifths(r1, (uint32_t)best)))
                best = (int32_t)pc;
        }
        if (best < 0)
            break;
        sc |= (uint16_t)PCB(best);
    }
    return sc;
}

void cr_tiers(uint32_t role, const cr_chord_t *c, uint16_t scale, uint8_t *tier)
{
    uint32_t pc, r = c->root % 12u, pcs = c->pcs;
    for (pc = 0; pc < 12u; pc++)
        tier[pc] = (pcs >> pc & 1u) ? CR_T2 : (scale >> pc & 1u) ? CR_T3 : CR_AVOID;
    if (role == CR_BASS) {                               /* 1: the bass note, the root, the fifth; 2: the chord's other
                                                          * tones */
        static const uint8_t FIFTH[3] = {7, 6, 8};       /* (the perfect fifth, else a dim / aug chord's) */
        uint32_t i;
        tier[c->bass % 12u] = CR_T1;
        tier[r] = CR_T1;
        for (i = 0; i < 3u; i++)
            if (pcs >> ((r + FIFTH[i]) % 12u) & 1u) {
                tier[(r + FIFTH[i]) % 12u] = CR_T1;
                break;
            }
        return;
    }
    for (pc = 0; pc < 12u; pc++)                         /* LEAD 1: the chord's tones */
        if (pcs >> pc & 1u)
            tier[pc] = CR_T1;
    {                                                    /* 2: the tensions that fit: the 9th, the 11th over a minor
                                                          * third, the 6th / 13th; in the scale, never a semitone above
                                                          * a chord tone */
        uint32_t minor3 = (pcs >> ((r + 3u) % 12u) & 1u) && !(pcs >> ((r + 4u) % 12u) & 1u);
        static const uint8_t TENS[3] = {2, 5, 9};
        uint32_t i;
        for (i = 0; i < 3u; i++) {
            uint32_t t = (r + TENS[i]) % 12u;
            if (TENS[i] == 5u && !minor3)
                continue;
            if (pcs >> t & 1u || !(scale >> t & 1u) || pcs >> ((t + 11u) % 12u) & 1u)
                continue;
            tier[t] = CR_T2;
        }
    }
}

/* the white keys and the black ones, left to right */
static const uint8_t CR_WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t CR_BK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

static uint8_t cr_lvl(uint8_t t) { return t == CR_T1 ? 3u : t == CR_T2 ? 2u : t == CR_T3 ? 1u : 0u; }

void cr_keymap(uint32_t mode, int32_t white_base, int32_t chrom_base, const uint8_t *tier, const uint8_t *tier_black,
               cr_keymap_t *m)
{
    uint32_t k;
    for (k = 0; k < CR_NKEYS; k++) {
        m->note[k] = -1;
        m->lvl[k] = 0;
    }
    if (mode == CR_WHITE) {                              /* (the user, 2026-11-24) the left 8 white keys tier 1, the
                                                          * right 8 tiers 1 and 2, the black keys tier 3 (LEAD: its tensions too, so they never run out), each rising
                                                          * from the base note (the black keys no more than three
                                                          * octaves over it: a lone passing note would spread wide) */
        static const uint8_t WANT[3] = {1u << CR_T1, 1u << CR_T1 | 1u << CR_T2, 1u << CR_T3};
        static const uint8_t N[3] = {8, 8, 11};
        static const uint8_t *const KEYS[3] = {CR_WK, CR_WK + 8, CR_BK};
        uint32_t part;
        int32_t x0 = white_base < 0 ? 0 : white_base;
        for (part = 0; part < 3u; part++) {
            int32_t x = x0, top = part == 2u ? x0 + 36 : 127;
            const uint8_t *pick = part == 2u ? tier_black : tier;   /* (the black keys choose by tier_black, light by tier) */
            for (k = 0; k < N[part] && x <= top && x <= 127; x++) {
                uint8_t t = pick[x % 12];
                if (t > CR_T3 || !(WANT[part] >> t & 1u))
                    continue;
                m->note[KEYS[part][k]] = (int8_t)x;
                m->lvl[KEYS[part][k]] = cr_lvl(tier[x % 12]);
                k++;
            }
            if (part == 2u && !k) {                          /* (the user, 2026-12-04) no tier 3 note at all: the black keys
                                                              * take tiers 1 and 2 instead, rising from the base */
                for (x = x0; k < N[part] && x <= top && x <= 127; x++) {
                    if (tier[x % 12] != CR_T1 && tier[x % 12] != CR_T2)
                        continue;
                    m->note[KEYS[part][k]] = (int8_t)x;
                    m->lvl[KEYS[part][k]] = cr_lvl(tier[x % 12]);
                    k++;
                }
            }
            if (part == 2u && k && k < N[part]) {            /* (the user, 2026-12-04) the notes ran out before the keys did:
                                                              * the top keys play the lowest ones again, none silent */
                uint32_t have = k, j;
                for (j = have; j < N[part]; j++) {
                    m->note[KEYS[part][j]] = m->note[KEYS[part][j % have]];
                    m->lvl[KEYS[part][j]] = m->lvl[KEYS[part][j % have]];
                }
            }
        }
        return;
    }
    for (k = 0; k < CR_NKEYS; k++) {                     /* LIGHT, GUIDE: chromatic */
        int32_t x = chrom_base + (int32_t)k, d;
        if (x < 0 || x > 127)
            continue;
        m->lvl[k] = cr_lvl(tier[x % 12]);
        m->note[k] = (int8_t)x;
        if (mode != CR_GUIDE || tier[x % 12] != CR_AVOID)
            continue;
        for (d = 1; d < 12; d++) {                       /* GUIDE: the nearest lit note (the better tier of two, then
                                                          * the lower) */
            int32_t lo = x - d, hi = x + d;
            uint8_t tl = lo >= 0 ? tier[lo % 12] : CR_AVOID, th = hi <= 127 ? tier[hi % 12] : CR_AVOID;
            if (tl == CR_AVOID && th == CR_AVOID)
                continue;
            m->note[k] = (int8_t)(th != CR_AVOID && (tl == CR_AVOID || th < tl) ? hi : lo);
            break;
        }
    }
}

void cr_keymap_run(const uint8_t *tier, const uint8_t *tier_black, uint32_t start_pc, int32_t base, cr_keymap_t *m)
{
    uint32_t k, n = 0, i;
    uint8_t pcs[12];
    int32_t x = base < 0 ? 0 : base, oct = 0, top = x + 36;
    for (k = 0; k < CR_NKEYS; k++) {
        m->note[k] = -1;
        m->lvl[k] = 0;
    }
    for (i = 0; i < 12u; i++) {                          /* tiers 1 and 2 from the start note up, round the octave */
        uint32_t pc = (start_pc + i) % 12u;
        if (tier[pc] == CR_T1 || tier[pc] == CR_T2)
            pcs[n++] = (uint8_t)pc;
    }
    if (n) {
        int32_t x0 = x;
        while ((uint32_t)x0 % 12u != start_pc % 12u)     /* (the first start note at or above the base) */
            x0++;
        for (k = 0; k < 16u; k++) {
            uint32_t p = k % n;
            int32_t note;
            if (k && !p)
                oct++;
            note = x0 + oct * 12 + (int32_t)((pcs[p] + 12u - start_pc % 12u) % 12u);
            if (note > 127)
                break;
            m->note[CR_WK[k]] = (int8_t)note;
            m->lvl[CR_WK[k]] = n == 1u || !p ? 3u : p + 1u == n ? 1u : 2u;
        }
    }
    for (k = 0; k < 11u && x <= top && x <= 127; x++) {  /* the black keys: tier 3, as WHITE's */
        if (tier_black[x % 12] != CR_T3)
            continue;
        m->note[CR_BK[k]] = (int8_t)x;
        m->lvl[CR_BK[k]] = cr_lvl(tier[x % 12]);
        k++;
    }
    if (!k) {                                            /* no tier 3 note at all: tiers 1 and 2 instead */
        for (x = base < 0 ? 0 : base; k < 11u && x <= top && x <= 127; x++) {
            if (tier[x % 12] != CR_T1 && tier[x % 12] != CR_T2)
                continue;
            m->note[CR_BK[k]] = (int8_t)x;
            m->lvl[CR_BK[k]] = cr_lvl(tier[x % 12]);
            k++;
        }
    }
    if (k && k < 11u) {                                  /* the notes ran out before the keys did: the top keys play the lowest again */
        uint32_t have = k, j;
        for (j = have; j < 11u; j++) {
            m->note[CR_BK[j]] = m->note[CR_BK[j % have]];
            m->lvl[CR_BK[j]] = m->lvl[CR_BK[j % have]];
        }
    }
}
