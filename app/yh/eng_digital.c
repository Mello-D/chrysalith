/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * From Clipper (isod89/clipper-fm1 fbd8434, firmware/src/eng_digital.c, GPL-3.0-only). Modifications (chord-harp
 * fork, 2026-10-30): Yehnah's engine_t (named fields), each preset's type and level trim (Clipper's
 * preset_trim_clipper.h), an INIT preset (the EDIT defaults, dry). */
/* DIGITAL: four-operator FM. */
/* Four sine operators, eight classic 4-operator algorithms (ALG = P_E0, EDIT 1 KNOB 1),
 * op 4 with feedback, one modulation INDEX shaped by a modulator envelope.
 * Phase modulation wraps naturally in the 32-bit phase. */
static const char *const N_FMALG[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
static const char *const N_RATIO[] = {".5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16"};
static const uint16_t RATIO_Q8[15] = {128, 256, 512, 768, 1024, 1280, 1536, 1792, 2048, 2304, 2560, 2816,
                                      3072, 3584, 4096};

static void digital_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->ph[0] = v->ph[1] = v->ph[2] = 0;
    v->s[7] = 0;                 /* op 4 phase */
    v->s[4] = 1 << 24;           /* modulator envelope, Q24 */
    v->s[5] = v->s[6] = 0;       /* feedback history */
    v->s[3] = -1;                /* the index of the block before (-1: none, a new note) */
}

/* operator increment = carrier * ratio (Q8) without 32-bit overflow; kept below Nyquist */
static inline uint32_t fm_ratio_inc(uint32_t inc, uint32_t r)
{
    uint32_t lim = 0x73000000u / r;                      /* (inc >> 8) * r must stay < 0x73000000 */
    return (inc >> 8) > lim ? 0x73000000u : (inc >> 8) * r;
}

static inline uint32_t digital_mod(int32_t x, int32_t idx) { return (uint32_t)(x * idx) * 2065u; }

/* (2026-11-11) SOUND rows OPS LEVEL / DETUNE: operators 2..4's level (all 100 % by default: x1 exactly) and detune in cents */
static uint32_t digital_pset(int16_t *p, uint32_t pi)
{
    uint32_t i;
    (void)pi;
    for (i = P_LN0; i <= P_LN6; i++)
        p[i] = 0;
    fmx_set(p, FX_D_L2, 127); fmx_set(p, FX_D_L3, 127); fmx_set(p, FX_D_L4, 127);
    fmx_set(p, FX_D_T2, 0); fmx_set(p, FX_D_T3, 0); fmx_set(p, FX_D_T4, 0);
    return 0;
}
/* (2026-12-02) the carriers' wave (EDIT 8, WAV): SINE, or an OPL2's (the TX81Z's): HALF (the negative half cut), ABS (both halves
 * positive), QRT (the first quarter of each half, the rest silent). Only the operators that reach the output take it, the modulators
 * stay sine (the user, 2026-12-02: with it on every operator, AFRO KEYS changed character). Its DC (dg_dc) comes off the output */
static const char *const N_DGWAVE[] = {"SINE", "HALF-", "HALF", "ABS-", "ABS", "QRT-", "QRT"};   /* "-": half the wave, half the sine */
static const int16_t dg_dc[4] = {0, 10430, 20860, 10430};
/* the level make-up (Q12) of each step: a carrier with the wave is ~5 (HALF, QRT) / ~7 dB (ABS) quieter than the sine (measured on the
 * presets, 2026-12-02); half-strength steps half of that */
static const uint16_t dg_mk[7] = {4096, 5448, 7289, 7360, 9175, 7700, 7289};
static inline int32_t dg_si(uint32_t wv, uint32_t ph)
{
    int32_t x = sine_i(ph);
    if (!wv)
        return x;
    if (wv == 1u)
        return x > 0 ? x : 0;
    if (wv == 3u && (ph & 0x40000000u))
        return 0;
    return x < 0 ? -x : x;
}
/* a carrier's value for WAVE step sel (0 SINE, 1 HALF-, 2 HALF, 3 ABS-, 4 ABS, 5 QRT-, 6 QRT): odd steps mix the wave half and half with the sine */
static inline int32_t dg_sw(uint32_t sel, uint32_t ph)
{
    if (!sel)
        return sine_i(ph);
    if (sel & 1u)
        return (sine_i(ph) + dg_si((sel + 1u) >> 1, ph)) >> 1;
    return dg_si(sel >> 1, ph);
}
static inline int32_t dg_lv(int32_t lv) { return lv >= 127 ? 32768 : lv * 258; }   /* Q15, 127 = 1.0 exactly */
static inline uint32_t dg_det(uint32_t inc, int32_t c) { return c ? inc + (uint32_t)(int32_t)(yh_l(yh_l(inc, c), 606) >> 20) : inc; } /* (CHRYSALITH: yh_l, CPU.md) */

static void digital_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t alg = (uint32_t)p[P_E0] & 7u, i;
    uint32_t i1 = m->inc;
    uint32_t i2 = fm_ratio_inc(m->inc, RATIO_Q8[p[P_E1] % 15]), i3 = fm_ratio_inc(m->inc, RATIO_Q8[p[P_E2] % 15]);
    uint32_t i4 = fm_ratio_inc(m->inc, RATIO_Q8[p[P_E3] % 15]);
    int32_t l2 = dg_lv(fmx_get(p, FX_D_L2)), l3 = dg_lv(fmx_get(p, FX_D_L3)), l4 = dg_lv(fmx_get(p, FX_D_L4));
    uint32_t sel = (uint32_t)p[P_E7] > 6u ? 6u : (uint32_t)p[P_E7], wv = (sel + 1u) >> 1;   /* the step and its wave */
    /* the wave belongs to the CARRIERS (the operators that reach the output); the modulators stay sine, so a preset keeps its
     * FM character and the wave only changes the surface (the TX81Z's habit). Carriers: op 1 always; alg 4 also op 3; alg 5 and 6
     * ops 2 and 3; alg 7 all four */
    static const uint8_t CARR[8] = {1, 1, 1, 1, 5, 7, 7, 15};
    uint32_t cm = CARR[alg], w2 = (cm & 2u) ? sel : 0u, w3 = (cm & 4u) ? sel : 0u, w4 = (cm & 8u) ? sel : 0u;   /* (the carriers' WAVE step)  */
    int32_t dcs = dg_dc[wv] >> (sel & 1u);                                   /* the carriers' DC as the algorithm mixes them */
    int32_t me, idx, fb = p[P_E6], fb1, fb2, didx, idq;      /* fb1, fb2: op 4 feedback history */
    uint32_t ph0, ph1, ph2, ph4;
    i2 = dg_det(i2, fmx_get(p, FX_D_T2));
    i3 = dg_det(i3, fmx_get(p, FX_D_T3));
    i4 = dg_det(i4, fmx_get(p, FX_D_T4));
    /* modulator envelope: decays (MODDEC) towards 25 %, per block */
    v->s[4] += mulq16((1 << 22) - v->s[4], ENV_EXP[p[P_E5] & 127]);
    me = v->s[4] >> 9;                                         /* Q15 */
    idx = (p[P_E4] * me) >> 15;                                 /* 0..127 */
    idx = clamp(idx + ((m->cutoff + m->shape - (64 << 8)) >> 8) + (v->vel - 96) / 4, 0, 127);
    {   /* (Clipper 0.9) anti-aliasing: the index held where the sidebands (Carson: (index + 1) x the modulator)
         * would pass ~16 kHz, from the fastest operator that modulates in this algorithm; a high note gets a
         * little less bright instead of folding back as noise */
        static const uint8_t MODS[8] = {14, 14, 14, 14, 10, 8, 8, 0};   /* bit 1: op 2, 2: op 3, 3: op 4 */
        uint32_t mk = MODS[alg], im = 0, fm;
        if (mk & 2u)
            im = i2;
        if ((mk & 4u) && i3 > im)
            im = i3;
        if ((mk & 8u) && i4 > im)
            im = i4;
        fm = ((im >> 16) * 44100u) >> 16;                      /* Hz */
        if (fm > 0u) {
            int32_t cap = (int32_t)(161760u / fm) - 10;        /* 16 kHz / fm - 1, in index steps (0.0989 rad) */
            idx = idx < cap ? idx : (cap > 0 ? cap : 0);
        }
    }
    {   /* (0.9) the index glides through the block from the last one: a new modulator envelope (a retriggered
         * mono bass) or a fast decay no longer steps the waveform at the block's edge */
        int32_t i0 = v->s[3] < 0 ? idx : v->s[3];
        v->s[3] = idx;
        idx = i0;
        didx = ((v->s[3] - i0) * 2048) / (int32_t)(n ? n : 1u);   /* Q11 per sample */
    }
    ph0 = v->ph[0];                                             /* state in locals: out[] may alias v->s[] */
    ph1 = v->ph[1];
    ph2 = v->ph[2];
    ph4 = (uint32_t)v->s[7];
    fb1 = v->s[5];
    fb2 = v->s[6];
    idq = idx << 11;
    if (wv) {
        int32_t dc = dg_dc[wv] >> (sel & 1u);
        switch (alg) {
        case 4: dcs = (dc + mulq15(dc, l3)) >> 1; break;
        case 5: case 6: dcs = mulq15(dc + mulq15(dc, l2) + mulq15(dc, l3), 10923); break;
        case 7: dcs = (dc + mulq15(dc, l2) + mulq15(dc, l3) + mulq15(dc, l4)) >> 2; break;
        default: dcs = dc; break;
        }
    }
    for (i = 0; i < n; i++) {
        int32_t o1, o2, o3, o4, s;
        idx = idq >> 11;
        idq += didx;
        o4 = dg_sw(w4, (ph4 + digital_mod((fb1 + fb2) >> 1, fb)));
        fb2 = fb1;
        fb1 = o4;
        o4 = mulq15(o4, l4);
        switch (alg) {
        case 0:
            o3 = mulq15(dg_sw(w3, (ph2 + digital_mod(o4, idx))), l3);
            o2 = mulq15(dg_sw(w2, (ph1 + digital_mod(o3, idx))), l2);
            s = dg_sw(sel, (ph0 + digital_mod(o2, idx)));
            break;
        case 1:
            o3 = mulq15(dg_sw(w3, ph2), l3);
            o2 = mulq15(dg_sw(w2, (ph1 + digital_mod((o3 + o4) >> 1, idx))), l2);
            s = dg_sw(sel, (ph0 + digital_mod(o2, idx)));
            break;
        case 2:
            o3 = mulq15(dg_sw(w3, ph2), l3);
            o2 = mulq15(dg_sw(w2, (ph1 + digital_mod(o3, idx))), l2);
            s = dg_sw(sel, (ph0 + digital_mod((o2 + o4) >> 1, idx)));
            break;
        case 3:
            o3 = mulq15(dg_sw(w3, (ph2 + digital_mod(o4, idx))), l3);
            o2 = mulq15(dg_sw(w2, ph1), l2);
            s = dg_sw(sel, (ph0 + digital_mod((o2 + o3) >> 1, idx)));
            break;
        case 4:
            o3 = mulq15(dg_sw(w3, (ph2 + digital_mod(o4, idx))), l3);
            o2 = mulq15(dg_sw(w2, ph1), l2);
            o1 = dg_sw(sel, (ph0 + digital_mod(o2, idx)));
            s = (o1 + o3) >> 1;
            break;
        case 5:
            o3 = mulq15(dg_sw(w3, (ph2 + digital_mod(o4, idx))), l3);
            o2 = mulq15(dg_sw(w2, (ph1 + digital_mod(o4, idx))), l2);
            o1 = dg_sw(sel, (ph0 + digital_mod(o4, idx)));
            s = mulq15(o1 + o2 + o3, 10923);           /* / 3 without a divide */
            break;
        case 6:
            o3 = mulq15(dg_sw(w3, (ph2 + digital_mod(o4, idx))), l3);
            o2 = mulq15(dg_sw(w2, ph1), l2);
            o1 = dg_sw(sel, ph0);
            s = mulq15(o1 + o2 + o3, 10923);           /* / 3 without a divide */
            break;
        default:
            o3 = mulq15(dg_sw(w3, ph2), l3);
            o2 = mulq15(dg_sw(w2, ph1), l2);
            o1 = dg_sw(sel, ph0);
            s = (o1 + o2 + o3 + o4) >> 2;
            break;
        }
        ph0 += i1;
        ph1 += i2;
        ph2 += i3;
        ph4 += i4;
        s -= dcs;
        if (sel)
            s = (s * (int32_t)dg_mk[sel]) >> 12;
        out[i] += mulq15(mulq15(s, amp_at(m, i)), VOICE_FS);   /* full-scale sines: 6 dB below the others */
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[7] = (int32_t)ph4;
    v->s[5] = fb1;
    v->s[6] = fb2;
}

#if YEHNAH_PACK_SRC   /* the plain table: the source of the packed one (preset_pack.h: tools/gen_presets.py via tests/pack_test.c; edit this, then repack) */
static const preset_src_t DIGITAL_PRESETS[] = {
    /* ALG R2 R3 R4 INDEX MODDEC FDBK - ; ALG 5 (4 here) = two stacks: 2 -> 1 and 4 -> 3 (the tine) */
    {"RHODES", {4, 1, 1, 14, 26, 35, 0, 3}, {0, 85, 35, 55}, 0, 0, FX(0, 30, 12, 26), XP(P_LD_AMP + 1, 26, P_LRATE + 1, 84)},
    {"DX RHODES", {4, 1, 1, 14, 85, 45, 0, 1}, {0, 82, 40, 55}, 0, 0, FX(0, 45, 20, 30)},
    {"WURLI", {4, 1, 2, 3, 62, 35, 8, 3}, {0, 75, 30, 45}, 0, 0, FX(10, 20, 10, 20), XP(P_LD_AMP + 1, 16, P_LRATE + 1, 89)},
    {"CLAV", {3, 1, 3, 5, 84, 25, 7, 5}, {0, 58, 34, 18}, 0, 0, FX(10, 10, 6, 10)},
    /* house piano: bright, fast hammer, the tine stack for the attack */
    {"PIANO", {4, 1, 2, 13, 74, 30, 12, 1}, {0, 86, 30, 48}, 0, 0, FX(0, 24, 14, 26)},
    /* afro house / amapiano: round keys with a bell on top */
    {"AFRO KEYS", {4, 1, 1, 7, 40, 50, 0, 1}, {0, 82, 40, 60}, 0, 0, FX(0, 30, 26, 36)},
    {"TRAP BELL", {4, 8, 1, 4, 80, 70, 0, 0}, {0, 92, 0, 70}, 0, 0, FX(0, 0, 30, 40)},
    {"MUSIC BOX", {4, 4, 3, 9, 45, 75, 0, 0}, {0, 90, 0, 75}, 0, 0, FX(0, 10, 32, 45)},
    {"MARIMBA", {4, 4, 1, 1, 60, 30, 0, 0}, {0, 80, 0, 60}, 0, 0, FX(0, 0, 22, 30)},
    {"KALIMBA", {4, 4, 1, 6, 52, 24, 0, 0}, {0, 78, 0, 58}, 0, 0, FX(0, 0, 26, 38)},
    /* pluggnb / cloud rap: a soft bell, lots of space */
    {"PLUGG BELL", {4, 3, 1, 4, 56, 60, 0, 0}, {0, 90, 0, 82}, 0, 0, FX(0, 22, 36, 56)},
    {"GLASS PAD", {4, 2, 1, 5, 34, 100, 0, 3}, {62, 92, 112, 92}, 0, 0, FX(0, 50, 26, 62), XP(P_LD_PIT + 1, 1, P_LRATE + 1, 40)},
    {"FM BASS", {0, 1, 1, 1, 34, 40, 8, 3}, {0, 60, 70, 25}, 0, 1, FX(0, 0, 0, 6), XP(P_GLIDE + 1, 36, P_TRANS + 1, -24)},
    /* SLOOP 2.5: mallets, steel drum, harp, a finger bass */
    {"STEEL DRUM", {4, 2, 2, 2, 45, 45, 0, 1}, {0, 88, 0, 66}, 0, 0, FX(0, 12, 18, 30)},
    {"GLOCKEN", {4, 5, 1, 8, 40, 60, 0, 0}, {0, 95, 0, 85}, 0, 0, FX(0, 0, 24, 40), XP(P_TRANS + 1, 12)},
    {"CELESTA", {4, 2, 1, 4, 30, 50, 0, 0}, {0, 84, 0, 70}, 0, 0, FX(0, 15, 20, 40), XP(P_TRANS + 1, 12)},
    {"XYLOPHONE", {4, 4, 3, 3, 70, 18, 0, 0}, {0, 77, 0, 58}, 0, 0, FX(0, 0, 14, 26), XP(P_TRANS + 1, 12)},
    {"HARP", {4, 1, 1, 2, 45, 30, 10, 0}, {0, 92, 0, 80}, 0, 0, FX(0, 15, 20, 50)},
    {"BASS GTR", {4, 1, 1, 2, 40, 30, 6, 1}, {0, 76, 40, 22}, 0, 1, FX(0, 0, 0, 6), XP(P_TRANS + 1, -24)},
    {"TUBE BELL", {4, 6, 1, 13, 50, 90, 0, 3}, {0, 100, 0, 90}, 0, 0, FX(0, 10, 25, 50)},
    {"FM PLUCK", {4, 2, 1, 3, 70, 15, 0, 1}, {0, 78, 0, 54}, 0, 0, FX(0, 10, 28, 30)},
    {"FM GRAND", {4, 1, 2, 12, 60, 40, 10, 1}, {0, 90, 20, 60}, 0, 0, FX(0, 20, 14, 30)},
    /* Clipper 0.3 */
    {"DX BASS", {0, 1, 1, 1, 46, 26, 10, 1}, {0, 60, 80, 20}, 0, 1, FX(0, 0, 0, 5), XP(P_TRANS + 1, -12, P_VELF + 1, 30)},
    {"SUITCASE", {4, 1, 1, 14, 30, 38, 0, 1}, {0, 85, 35, 60}, 0, 0, FX(0, 30, 10, 28), XP(P_LRATE + 1, 66, P_LD_AMP + 1, 14)},
    {"CHURCH BEL", {4, 6, 1, 9, 44, 95, 0, 5}, {0, 104, 0, 96}, 0, 0, FX(0, 10, 20, 60)},
    {"FM BRASS", {0, 1, 1, 1, 48, 70, 6, 1}, {20, 80, 110, 40}, 0, 0, FX(0, 20, 0, 30), XP(P_ED_SHP + 1, 20)},
    {"FM LEAD", {0, 1, 2, 1, 40, 60, 10, 1}, {2, 70, 110, 40}, 0, 1, FX(0, 10, 26, 24), XP(P_GLIDE + 1, 30, P_MWDST + 1, MWD_VIB)},
    {"TOY PIANO", {4, 7, 1, 11, 60, 25, 0, 0}, {0, 80, 0, 50}, 0, 0, FX(0, 0, 20, 30)},
    {"SYN VIBES", {4, 4, 1, 4, 40, 40, 0, 3}, {0, 92, 0, 74}, 0, 0, FX(0, 10, 20, 40), XP(P_LRATE + 1, 70, P_LD_AMP + 1, 20)},
    {"PERC ORGAN", {4, 2, 1, 3, 30, 20, 0, 3}, {0, 64, 120, 30}, 0, 0, FX(0, 30, 0, 24)},
    {"INIT", {0, 1, 1, 1, 60, 60, 0, 0}, {0, 64, 127, 30}, 0, 0, FX(0, 0, 0, 0)},   /* (chord-harp fork) the EDIT defaults, dry */
};
#endif
/* (chord-harp fork) each preset's sound type (ui.c PTYPE) and level trim (1/2 dB, P_TRIM: Clipper's
 * preset_trim_clipper.h, tools/level_presets.py over its whole mix) */
static const char DIGITAL_PT[] = "KKKKIKEEMUEPBMMEMHBEUIBIERLIMOBWON";
_Static_assert(sizeof DIGITAL_PT == DIGITAL_NP + 1u, "a type a preset");
static const int8_t DIGITAL_TRIM[] = {11, 16, 12, 8, 13, 12, 6, 7, 14, 10, 14, -17, 6, 13, 7, 5, 16, 7, 6, 1, 11, 9, 8, 11, 0, -9, -4, 12, 9, -18, 0, 0, -19, 0};
_Static_assert(sizeof DIGITAL_TRIM == DIGITAL_NP, "a trim a preset");
_Static_assert(DIGITAL_NP <= 128u, "DIGITAL's favourites");

/* (after Clipper 1.2) UNISON (voice.c unison_spread): the four operators moved together by r (Q32) of a turn of
 * the note, each by its ratio's share (phases 0 at each note: every voice in phase) */
static void digital_spread(track_t *t, voice_t *v, uint32_t r)
{
    const int16_t *p = t->p;
    v->ph[0] += r;
    v->ph[1] += (uint32_t)(yh_ul(r, RATIO_Q8[p[P_E1] % 15]) >> 8); /* (CHRYSALITH: yh_l, CPU.md) */
    v->ph[2] += (uint32_t)(yh_ul(r, RATIO_Q8[p[P_E2] % 15]) >> 8); /* (CHRYSALITH: yh_l, CPU.md) */
    v->s[7] = (int32_t)((uint32_t)v->s[7] + (uint32_t)(yh_ul(r, RATIO_Q8[p[P_E3] % 15]) >> 8)); /* (CHRYSALITH: yh_l, CPU.md) */
}

/* (2026-11-11) the SOUND page's rows (core.h sound_row_t): the engine's eight settings, then params.c's generic rows */
static const sound_row_t DIGITAL_ROWS[] = {
    {"ALGO", {P_E0, 0xFF, 0xFF}, {0, 0, 0}},
    {"RATIOS", {P_E1, P_E2, P_E3}, {0, 0, 0}},
    {"LEVELS", {VF(FX_D_L2), VF(FX_D_L3), VF(FX_D_L4)}, {"LVL 2", "LVL 3", "LVL 4"}},
    {"DETUNE", {VF(FX_D_T2), VF(FX_D_T3), VF(FX_D_T4)}, {"DET 2", "DET 3", "DET 4"}},
    {"MOD", {P_E4, P_E5, P_E6}, {0, 0, 0}},
    {"WAVE", {P_E7, 0xFF, 0xFF}, {0, 0, 0}},
};

static const engine_t ENG_DIGITAL = {
    .rows = DIGITAL_ROWS,
    .nrows = (uint8_t)(sizeof DIGITAL_ROWS / sizeof DIGITAL_ROWS[0]),
    .name = "DIGITAL",
    .pset = digital_pset,
    .page_title = {"OPS", "MOD"},
    .edit = {
        {"ALG", F_ENUM, 0, 0, 7, 0, N_FMALG},
        {"R2", F_ENUM, 0, 0, 14, 1, N_RATIO},
        {"R3", F_ENUM, 0, 0, 14, 1, N_RATIO},
        {"R4", F_ENUM, 0, 0, 14, 1, N_RATIO},
        {"IDX", F_PCT, 0, 0, 127, 60, 0},
        {"MDEC", F_TIME, 0, 0, 127, 60, 0},
        {"FB", F_PCT, 0, 0, 127, 0, 0},
        {"WAV", F_ENUM, 0, 0, 6, 0, N_DGWAVE},
    },
    .pk = DIGITAL_PK,
    .pool = PKP_RES,
    .npresets = DIGITAL_NP,
    .ptype = DIGITAL_PT,
    .trim = DIGITAL_TRIM,
    .note_on = digital_note_on,
    .render = digital_render,
    .knob = {P_E4, P_E5, P_E6, P_REL},
    .keep = 0xE8,            /* the index, the feedback history and op 4's phase (the modulator envelope restarts) */
};
