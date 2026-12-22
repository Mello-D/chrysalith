/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The sound's own settings (synth.h synth_edit_*; DESIGN.md §9.1, the EDIT, ENV and LFO pages, 2026-11-25): Yehnah's
 * SOUND, ENV and LFO lists (params.c sound_row, LST_ENV, LST_LFO) as rows of FOUR, one row a time on K1..K4.
 *
 *   SOUND  the engine's own settings (its rows, sound_row, flattened in Yehnah's order and packed four to a row); FM6
 *          its operators (OPERATOR, OPERATOR 2, OP ENV: Yehnah's ui_fm6op.c), DRUM the kit's sounds (SOUND 1..4, LEVELS,
 *          LEVELS 2: Yehnah's ui_dx.c); then FILTER, VOICE, GLIDE, DRIFT (Yehnah's
 *          shared rows; a kit FILTER only; ANALOG keeps its own filter)
 *   ENV    ATK DEC SUS REL; LOOP and the targets
 *   LFO    RATE WAVE PHASE FADE; the targets; the four MOD slots; the MSEQ and its 16 steps
 *
 * Left out (CHRYSALITH's own, no doubling up): the part effects (DIST CHORUS DELAY REVERB PHASER AUTO PAN: the FX page,
 * SPACE), the arp (the ARP page), the level trim, the mod wheel's target; MOD's targets and sources nothing feeds here
 * (PAN, the effects, the buses; MODW AT EXPR, the macros); FM6's SLOT (a patch load: PRESET does that here).
 *
 * An edit is kept over the preset: a bit a parameter (touched), its value in the part's own p[]. A new preset keeps them
 * (synth_sound puts them back), a new engine drops the engine's own (E1..E8, MINI's patch settings: they mean another
 * thing there; FM6's operator bytes are its own too, put back over the new preset's patch). A section keeps them as a
 * list (synth_edit_pack, song/song.c). Included by synth.c. */

/* an edit's index: a parameter, MINI's setting k at P_COUNT + k, FM6's operator byte at ED_OP0 + operator * 14 + field
 * (the fields: the envelope's R1..R4 L1..L4, then VEL LEVEL MODE RATIO FINE DETUNE: the 21-byte operator's 0..7, 15..20) */
#define ED_OP0 (P_COUNT + NFMX)
#define ED_NOPF 14u
#define ED_NID (ED_OP0 + 6u * ED_NOPF)
#define ED_W ((ED_NID + 31u) / 32u)
#define ED_SELOP 0xE000u                                       /* the operator rows' OP and STAGE: a choice, not an edit */
#define ED_SELSTG 0xE001u
#define ED_SELLANE 0xE002u                                     /* the kit rows' SOUND (the lane): a choice too */
#define ED_SEL(ix) ((ix) >= ED_SELOP && (ix) <= ED_SELLANE)
/* (the SOURCE ids: KICKS SNARES TOMS HATS PERC, ED_KITSH + group) */
/* a DRUM track's kit (drumx_voice.c dx_kit, dx_lay, dx_snd: the section's): a sound's setting at ED_KIT0 + lane * 11 +
 * field, in the engine's own range as MINI's settings and FM6's operators are (an index past P_COUNT means what the
 * track's engine says). The fields: PITCH PMOD DECAY NOISE COLOR (the patch, A and B alike: the kit is flat, no MORPH),
 * MODE's wave, PM.TYPE, DRIVE (the mode byte's bits), LAYER, FEEDBK (dx_lay's), SEND */
#define ED_KIT0 P_COUNT
#define ED_NKF 11u
#define ED_KITX0 (ED_KIT0 + DV_NLANE * ED_NKF)               /* .. then the SEND of each slot past the 8 lanes (SMPL kits: slots 8..12), an id each */
#define ED_NXS 5u
#define ED_KITSH (ED_KITX0 + ED_NXS)                          /* .. then the kit's SOURCE of the hats (DRUM-X / LCD-4 kits): SYNTH or SAMPLE (dx_smp) */
#define ED_KITN (ED_KITSH + DXS_NG)
enum { KF_PITCH, KF_PMOD, KF_DECAY, KF_NOISE, KF_COLOR, KF_WAVE, KF_PMT, KF_DRV, KF_LAY, KF_LFB, KF_SEND };
_Static_assert(ED_NID <= 0xE000u, "an edit's index (16 bits in a section's list: synth_edit_pack) stays short of the choices'");
_Static_assert(ED_KITN <= ED_NID, "the kit's bytes fit the engine's own range");
_Static_assert(P_LF1_END < 0xA0u, "ENV 1 / LFO 1 ids (core.h) stay below the patch settings VF: the page rows name them");
_Static_assert(P_E7 < 0xA0u, "the ids a page row can hold stop short of the patch settings' ids (VF); the ids past P_E7 are only ever an ix here");
static uint32_t ed_touch[NTRK][ED_W];

static uint32_t ed_len(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }
static int ed_same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
/* An index is the editor's id of everything here (a P_* id, P_COUNT + k a patch setting: track_desc's motion id): an index
 * past P_E7 is a P_NEW0.. id, which a uint8 page row cannot hold, so VF's 0xA0.. (rows' ids) are converted only at a row
 * (ed_ix), never from an index. */
static uint32_t ed_id(uint32_t ix) { return ix; }
/* (MOD-PLAN Phase 2) a page row's id is 16 bits: X(id) names a P_NEW0.. id (>= 0xA0, where VF lives) in a row; ed_ix gives its index */
#define X(id) (0x100u + (id))
static uint32_t ed_ix(uint32_t id) { return IS_VF(id) ? P_COUNT + VFK(id) : id >= 0x100u ? id - 0x100u : id; }
/* (2026-12-09) ALLOY's slot fields: seven to a slot, but they are packed in three words (P_AL0 + 3 slot + w) and the amount is P_E0 + slot. An edit of any one of a word's fields is ONE
 * entry of the list (the word, its value whole): the index of a bank field in the editor is the word's, so eight slots fit the list of SYN_EDIT_MAX */
__attribute__((minsize)) static uint32_t ed_cx(uint32_t ix)
{
    if (ix >= P_COUNT + FX_ALUS && ix <= P_COUNT + FX_ALUSEND)
        return ix - P_COUNT - FX_ALUS < 4u ? P_LN5 : P_LN4;
    if (ix >= P_COUNT + FX_ALUN && ix <= P_COUNT + FX_ALUNEND)
        return P_LN6;
    if (ix >= P_COUNT + FX_ALCV && ix <= P_COUNT + FX_ALCVEND)
        return P_LN7;
    if (ix >= P_COUNT + FX_ALX5 && ix < P_COUNT + NFMX)
        return P_AL0 + 3u * (ix - P_COUNT - FX_ALX5);
    if (ix >= P_COUNT + FX_ALV && ix < P_COUNT + NFMX)
        return P_AL24;
    if (ix >= P_COUNT + FX_ALX && ix <= P_COUNT + FX_ALXEND)
        return P_AL24 + (ix - P_COUNT - FX_ALX) / 2u;
    if (ix >= P_COUNT + FX_ALT && ix <= P_COUNT + FX_ALTEND)
        return P_ALT0 + (ix - P_COUNT - FX_ALT) / 4u;
    if (ix >= P_COUNT + FX_ALB && ix <= P_COUNT + FX_ALEND) {
        const uint32_t n = ix - P_COUNT - FX_ALB, s = n / 7u, f = n % 7u;
        return f == ALF_AMT ? P_E0 + s : P_AL0 + 3u * s + (f < 2u ? 0u : f < 5u ? 1u : 2u);
    }
    return ix;
}
__attribute__((minsize)) static int ed_own(uint32_t ix)                                /* the engine's own (DRUM's LEVELS too: MINI's patch there) */
{
    return ix >= P_COUNT || (ix >= P_AL0 && ix < P_AL0 + 36u) || (ix >= P_E0 && ix <= P_E7) || (ix >= P_LN0 && ix <= P_LN7) || (ix >= P_LN8 && ix <= P_LN12);
}
__attribute__((minsize)) static uint32_t ed_opb(uint32_t ix)                           /* an operator edit's byte in the 155-byte voice */
{
    uint32_t n = ix - ED_OP0, f = n % ED_NOPF;
    return (5u - n / ED_NOPF) * FP_OP + (f < 8u ? f : f + 7u);   /* (the patch holds OP 6 first) */
}
static int ed_is(uint32_t k, uint32_t ix) { return ix < ED_NID && (ed_touch[k][ix >> 5] >> (ix & 31u) & 1u); }
__attribute__((minsize)) static void ed_mark(uint32_t k, uint32_t ix, int on)
{
    if (on)
        ed_touch[k][ix >> 5] |= 1u << (ix & 31u);
    else
        ed_touch[k][ix >> 5] &= ~(1u << (ix & 31u));
}

/* not on these pages: CHRYSALITH's own (the header) */
__attribute__((minsize)) static int ed_hidden(uint32_t id)
{
    if (IS_VF(id))
        return 0;
    switch (id) {
    case P_DIST: case P_CHOR: case P_DLY: case P_REV: case P_PHAMT: case P_APDEP: case P_TRIM: case P_MWDST: case P_PAN:
    case P_DTYPE: case P_DTONE:
        return 1;
    default:
        return id >= P_AMODE && id < P_AMODE + 8u;
    }
}
/* MOD's targets and sources that do something here (mod.c MS_*, params.c N_MDST): PITCH CUT SHP AMP, RATE VIB, E1..E8
 * (a kit: not SHP nor E1, its MORPH: the kit is flat) */
__attribute__((minsize)) static int ed_skip(const track_t *t, uint32_t id, int32_t v)
{
    uint32_t k = 0;
    for (; k < 8u; k++)                                           /* (the slots' ids: 1..4 below P_E0, 5..8 past P_E7) */
        if (id == (k < 4u ? P_M1SRC + 3u * k : P_M5SRC + 3u * (k - 4u)))
            return v == MS_MODW || v == MS_AT || v == MS_EXPR || (v >= MS_M1 && v < MS_STEP);
    for (k = 0; k < 8u; k++)
        if (id == (k < 4u ? P_M1DST + 3u * k : P_M5DST + 3u * (k - 4u)))
            break;
    if (k < 8u)
        return v == 5 || (v >= 6 && v <= 9) || (v >= 24 && v < 34) || (v >= 34 && !ENGINES[eng_idx(t->eng_req)]->modx) || (v >= 20 && !ENGINES[eng_idx(t->eng_req)]->modx) || (syn_is_drum(t) && (v == 3 || v == 12));
    return 0;
}

/* the pages' fixed rows (four ids each, 0xFF none) */
typedef struct { const char *name; uint16_t id[4]; } ed_row_t;
static const ed_row_t ED_SHARED[] = {
    {"FILTER", {P_FTYPE, P_FCUT, P_FRES, P_VELF}},
    {"VOICE", {P_VOICE, P_PRIO, P_ALLOC, P_DETUNE}},
    {"GLIDE", {P_GLIDE, P_GLMODE, P_KTRK, 0xFF}},
    {"DRIFT", {P_DRIFT, P_VINT, 0xFF, 0xFF}},
    {"OSC +", {X(P_OX_LVL), X(P_OX_WAVE), X(P_OX_OCT), X(P_OX_FINE)}},      /* (the shared oscillator section) */
    {"OSC + 2", {X(P_OX_PW), X(P_OX_SYNC), 0xFF, 0xFF}},
    {"EQ", {X(P_EQ_LO), X(P_EQ_MID), X(P_EQ_HI), X(P_EQ_MF)}},      /* (the effects gap) the part's insert effects, on its sum */
    {"COMP", {X(P_CP_RAT), X(P_CP_THR), X(P_CP_ATK), X(P_CP_REL)}},
    {"COMP 2", {X(P_CP_MK), 0xFF, 0xFF, 0xFF}},
    {"FLANGER", {X(P_FL_AMT), X(P_FL_RATE), X(P_FL_DEP), X(P_FL_MAN)}},
    {"FLANGER 2", {X(P_FL_FB), 0xFF, 0xFF, 0xFF}},
    {"UNISON", {X(P_UPHASE), X(P_UBLEND), 0xFF, 0xFF}},              /* (the unison gap) start phases, outer-voice level */
    {"TUNING", {X(P_TEMPER), 0xFF, 0xFF, 0xFF}},                    /* (the microtuning gap) temperament, tonic = SCL ROOT */
    {"FX ORDER", {X(P_FXS0), X(P_FXS1), X(P_FXS2), X(P_FXS3)}},      /* (reorderable: PHASER EQ COMP FLANGER, each once) */
    {"FILTER +", {X(P_FSLP), X(P_FDRV), 0xFF, 0xFF}},      /* (the filter gap) the part's filter: hidden where the engine filters itself */
    {"RANDOM", {VF(FX_ALEG), VF(FX_ALY), VF(FX_ALMV), VF(FX_ALMA)}},   /* (2026-12-16: the roll of the engines that have one, alloy_roll_ok: ENGINE TYPE MOVE AMOUNT; OCT+ rolls) */
    {"RANDOM 2", {X(P_ALSD), X(P_ALSH), 0xFF, 0xFF}},
};
#define ENV_ROWS(n, e) \
    {"ENV " #n " TIME", {X(P_EN##e##_DLY), X(P_EN##e##_ATK), X(P_EN##e##_HLD), X(P_EN##e##_DEC)}}, \
    {"ENV " #n " LEVEL", {X(P_EN##e##_SUS), X(P_EN##e##_REL), X(P_EN##e##_VEL), X(P_EN##e##_LOOP)}}, \
    {"ENV " #n " CURVES", {X(P_EN##e##_ACV), X(P_EN##e##_DCV), 0xFF, 0xFF}}
#define CV_ROWS(nm, s, last) \
    {nm " N1-4", {X(P_CV(s, 0)), X(P_CV(s, 1)), X(P_CV(s, 2)), X(P_CV(s, 3))}}, \
    {nm " N5-8", {X(P_CV(s, 4)), X(P_CV(s, 5)), X(P_CV(s, 6)), X(P_CV(s, 7))}}, \
    {nm " CURVE", {X(P_CV(s, 8)), last, 0xFF, 0xFF}}                 /* (MOD-PLAN Phase 3) the drawn curve: 8 nodes, its interpolation */
static const ed_row_t ED_ENV[] = {
    {"ENV", {P_ATK, P_DEC, P_SUS, P_REL}},
    {"ENV +", {P_EN1_DLY, P_EN1_HLD, P_EN1_VEL, 0xFF}},      /* (MOD-PLAN Phase 1) */
    {"CURVES", {P_EN1_ACV, P_EN1_DCV, 0xFF, 0xFF}},
    {"TARGETS", {P_ELOOP, P_ED_FLT, P_ED_PIT, P_ED_SHP}},
    ENV_ROWS(2, 2),                                       /* (Phase 2) */
    ENV_ROWS(3, 3),
    CV_ROWS("ENV 1", 4, X(P_EN1_CRV)), CV_ROWS("ENV 2", 5, X(P_EN2_CRV)), CV_ROWS("ENV 3", 6, X(P_EN3_CRV)),
};
#define LFO_ROWS(n) \
    {"LFO " #n, {X(P_LF##n##_RATE), X(P_LF##n##_WAVE), X(P_LF##n##_PHASE), X(P_LF##n##_FADE)}}, \
    {"LFO " #n " SHAPE", {X(P_LF##n##_SKW), X(P_LF##n##_POL), X(P_LF##n##_SMO), X(P_LF##n##_RTG)}}, \
    {"LFO " #n " MODE", {X(P_LF##n##_MOD), X(P_LF##n##_STA), X(P_LF##n##_END), 0xFF}}, \
    {"LFO " #n " RANDOM", {X(P_LF##n##_RND), X(P_LF##n##_DEP), 0xFF, 0xFF}}
#define MOD_ROW(n) {"MOD " #n, {X(P_M##n##SRC), X(P_M##n##DST), X(P_M##n##AMT), 0xFF}}
static const ed_row_t ED_LFO[] = {
    {"LFO", {P_LRATE, P_LWAVE, P_LPHASE, P_LFADE}},
    {"LFO SHAPE", {P_LF1_SKW, P_LF1_POL, P_LF1_SMO, P_LF1_RTG}},   /* (MOD-PLAN Phase 1) */
    {"LFO MODE", {P_LF1_MOD, P_LF1_STA, P_LF1_END, 0xFF}},
    {"LFO RANDOM", {P_LF1_RND, P_LF1_DEP, 0xFF, 0xFF}},
    {"TARGETS", {P_LD_AMP, P_LD_PIT, P_LD_FLT, P_LD_SHP}},
    LFO_ROWS(2), LFO_ROWS(3), LFO_ROWS(4),                /* (Phase 2) */
    CV_ROWS("LFO 1", 0, 0xFF), CV_ROWS("LFO 2", 1, 0xFF), CV_ROWS("LFO 3", 2, 0xFF), CV_ROWS("LFO 4", 3, 0xFF),
    {"MOD 1", {P_M1SRC, P_M1DST, P_M1AMT, 0xFF}},
    {"MOD 2", {P_M2SRC, P_M2DST, P_M2AMT, 0xFF}},
    {"MOD 3", {P_M3SRC, P_M3DST, P_M3AMT, 0xFF}},
    {"MOD 4", {P_M4SRC, P_M4DST, P_M4AMT, 0xFF}},
    MOD_ROW(5), MOD_ROW(6), MOD_ROW(7), MOD_ROW(8),
    {"MSEQ", {P_MSLEN, P_MSDIV, P_MSSLW, 0xFF}},
    {"STEPS 1-4", {P_MS0, P_MS0 + 1, P_MS0 + 2, P_MS0 + 3}},
    {"STEPS 5-8", {P_MS0 + 4, P_MS0 + 5, P_MS0 + 6, P_MS0 + 7}},
    {"STEPS 9-12", {P_MS0 + 8, P_MS0 + 9, P_MS0 + 10, P_MS0 + 11}},
    {"STEPS 13-16", {P_MS0 + 12, P_MS0 + 13, P_MS0 + 14, P_MS0 + 15}},
};
static const char *const ED_STEP_N[16] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                          "15", "16"};
#define ED_NROWS(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))

/* FM6's ENV page: ENV 1's controls the engine ignores (its operators have their own envelopes: ATK DEC REL still reach it; the part-level
 * audit, tools/assistant/audit_part.py, 2026-12-08). id is an ED_ENV cell's: below 0x100 a plain id, else X(id) */
__attribute__((minsize)) static int ed_fm6_env1_dead(uint32_t id)
{
    uint32_t i = ed_ix(id);
    return i == P_SUS || i == P_ED_FLT || i == P_ED_PIT || i == P_ED_SHP || i == P_ELOOP ||
           (i >= P_EN1_DLY && i <= P_EN1_VEL) || (i >= P_CV(4, 0) && i <= P_CV(4, 8)) || i == P_EN1_CRV;
}
/* is this id left out of the engine's flat list? (nothing on these pages, FM6's SLOT, a kit's MORPH) */
__attribute__((minsize)) static int ed_eng_skip(const track_t *t, uint32_t id)
{
    return id == 0xFFu || ed_hidden(id) ||
           (eng_idx(t->eng_req) == ENGI_ALLOY && alloy_hidden(t, id)) ||
           (eng_idx(t->eng_req) == ENGI_FM6 && id == P_E7) ||   /* (FM6's SLOT loads a patch: PRESET does here;
                                                         * CHRYSALITH runs no fm6_poll) */
           (syn_is_drum(t) && id == P_E0);                /* (DRUM's MORPH: the kit is flat, syn_kit_flat) */
}
/* the engine's own settings, flattened: the n-th (id, its label from the row, the row's name); 0 past the last */
__attribute__((minsize)) static int ed_eng_nth(const track_t *t, uint32_t n, uint32_t *id, const char **lab, const char **grp)
{
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t en = e->rows ? e->nrows : SR_GEN, i, k;
    for (i = 0; i < en; i++) {
        const sound_row_t *r = sound_row(t, i);
        for (k = 0; k < 3u; k++) {
            if (ed_eng_skip(t, r->id[k]))
                continue;
            if (n--)
                continue;
            *id = r->id[k];
            *lab = r->s[k];
            *grp = r->name;
            return 1;
        }
    }
    return 0;
}
/* how many: counted once for each part and kept (it was counted by ed_eng_nth from the top for every one of them, a
 * pass for each, and asked for by every cell drawn); the count changes only with the engine, or a kit */
__attribute__((minsize)) static uint32_t ed_eng_n(const track_t *t)
{
    static uint32_t key[NTRK];
    static uint8_t cnt[NTRK];
    uint32_t pt = (uint32_t)(t - trk) % NTRK, kk = (uint32_t)eng_idx(t->eng_req) * 2u + (uint32_t)(syn_is_drum(t) != 0) + 1u;
    if (eng_idx(t->eng_req) == ENGI_ALLOY)
        kk += alloy_sig(t) << 8;                                 /* (the empty slots' rows are left out: the count follows the modules) */
    if (key[pt] != kk) {
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        uint32_t en = e->rows ? e->nrows : SR_GEN, i, k, n = 0;
        for (i = 0; i < en; i++) {
            const sound_row_t *r = sound_row(t, i);
            for (k = 0; k < 3u; k++)
                n += !ed_eng_skip(t, r->id[k]);
        }
        cnt[pt] = (uint8_t)n;
        key[pt] = kk;
    }
    return cnt[pt];
}
__attribute__((minsize)) static int ed_in_eng(const track_t *t, uint32_t id)            /* (the shared rows leave out what the engine shows) */
{
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t en = e->rows ? e->nrows : SR_GEN, i, k;
    for (i = 0; i < en; i++) {
        const sound_row_t *r = sound_row(t, i);
        for (k = 0; k < 3u; k++)
            if (!ed_eng_skip(t, r->id[k]) && r->id[k] == id)
                return 1;
    }
    return 0;
}
__attribute__((minsize)) static uint32_t ed_shared_n(const track_t *t)
{
    uint32_t e = eng_idx(t->eng_req);
    return syn_is_drum(t) ? 1u : alloy_roll_ok(e) && e != ENGI_ALLOY ? ED_NROWS(ED_SHARED) : ED_NROWS(ED_SHARED) - 2u;   /* (the RANDOM rows: the engines that roll) */
}

/* FM6's operators (Yehnah's ui_fm6op.c: three rows after the engine's own, OP on K1 the operator for all three, kept
 * while one goes round them; OP ENV's STAGE the envelope's stage K3 / K4 edit). A turn writes one byte of the track's
 * patch (fm6_set_patch, its trim kept: an edit is not a new patch); EDIT's macros (ALG FB MLVL ..) still apply over it */
enum { FO_SEL = 0xFE, FO_STG = 0xFD };                        /* (the other cells: the field, 0..13) */
static const struct { const char *name; uint8_t f[4]; } ED_FM6OP[3] = {
    {"OPERATOR", {FO_SEL, 11, 12, 9}},                        /* OP RATIO FINE LEVEL */
    {"OPERATOR 2", {FO_SEL, 10, 13, 8}},                      /* OP MODE DETUNE VEL */
    {"OP ENV", {FO_SEL, FO_STG, 0, 4}},                       /* OP STAGE RATE LEVEL (of the stage) */
};
static uint8_t ed_op, ed_stg;                                 /* OP 1..6 as 0..5; the stage 0..3 (ATK DEC SUS REL) */
static int ed_fm6(const track_t *t) { return eng_idx(t->eng_req) == ENGI_FM6; }
/* what an index is on part k: a parameter (or MINI's setting), FM6's operator byte, the kit's byte, nothing */
enum { EK_PAR, EK_OP, EK_KIT, EK_NONE };
__attribute__((minsize)) static uint32_t ed_kind(uint32_t k, uint32_t ix)
{
    const track_t *t = &trk[k];
    if (ix >= ED_NID)
        return EK_NONE;
    if (ix < P_COUNT)
        return EK_PAR;
    if (syn_is_drum(t))
        return ix < ED_KITN ? EK_KIT : EK_NONE;
    if (ix >= ED_OP0)
        return ed_fm6(t) ? EK_OP : EK_NONE;
    return EK_PAR;
}
__attribute__((minsize)) static int32_t ed_oprow(const track_t *t, uint32_t page, uint32_t row)   /* 0..2, else -1 */
{
    uint32_t er = (ed_eng_n(t) + 3u) / 4u;
    return page == SYN_EP_SOUND && ed_fm6(t) && row >= er && row < er + 3u ? (int32_t)(row - er) : -1;
}
__attribute__((minsize)) static uint32_t ed_opcell(uint32_t r, uint32_t k, const char **lab)
{
    static const char *const LAB[ED_NOPF] = {"RATE", "RATE", "RATE", "RATE", "LEVEL", "LEVEL", "LEVEL", "LEVEL",
                                             "VEL", "LEVEL", "MODE", "RATIO", "FINE", "DETUNE"};
    uint32_t f = ED_FM6OP[r].f[k & 3u];
    if (f == FO_SEL) {
        *lab = "OP";
        return ED_SELOP;
    }
    if (f == FO_STG) {
        *lab = "STAGE";
        return ED_SELSTG;
    }
    *lab = LAB[f];
    return ED_OP0 + ed_op * ED_NOPF + (f < 8u ? f + ed_stg : f);
}

/* the kit's sounds (Yehnah's ui_dx.c, DRUM only): SOUND 1..4 after the engine's own, SOUND on K1 the lane for all four,
 * kept while one goes round them; then LEVELS .. LEVELS 4 (the lanes', then the slots past them). No SIDE: the kit is flat (synth.c syn_kit_flat), what was
 * DRUM-X's own (MORPH, the patch B) is gone (the user, 2026-11-25). An LCD-4 / SMPL / HORTATOR kit (a MACHINE: no
 * DRUM-X patch) SOUND 4's SEND only (Yehnah's ui.c page_visible; LAYER, FEEDBK: DRUM-X's) */
static const char *const ED_LANE_N[8u + ED_NXS] = {"BD", "SD", "CP", "CH", "OH", "TM", "RS", "CB", "CR", "RD", "BD2", "SD2", "CH2"};   /* (.. the slots past the lanes: crash ride kick 2 snare 2 closed hat 2) */
static uint32_t ed_maxlane(void) { return dx_mach_req >= DXK_HORT ? 7u + ED_NXS : 7u; }   /* (the SMPL kits have the slots past the lanes) */
static const char *const ED_KITROW_N[10] = {"SOUND 1", "SOUND 2", "SOUND 3", "SOUND 4", "LEVELS", "LEVELS 2", "LEVELS 3", "LEVELS 4", "SOURCE", "SOURCE 2"};
static uint8_t ed_lane;
static uint32_t ed_mode_ix(uint32_t m) { return (m & 3u) * 6u + ((m >> 2) & 3u) * 2u + ((m >> 4) & 1u); }   /* (ui_dx.c) */
static uint32_t ed_mode_of(uint32_t ix) { return ix / 6u | (ix % 6u / 2u) << 2 | (ix & 1u) << 4; }
__attribute__((minsize)) static int32_t ed_send_ix(uint32_t sn)                        /* 0 OFF, then CHORUS DELAY REVERB 16 amounts each */
{
    int32_t a = (DXS_AMT(sn) + 1) / 4;
    return DXS_BUS(sn) ? (int32_t)(DXS_BUS(sn) - 1u) * 16 + (a < 1 ? 1 : a > 16 ? 16 : a) : 0;
}
__attribute__((minsize)) static uint32_t ed_send_of(int32_t ix)
{
    return ix <= 0 ? 0u : (uint32_t)((ix - 1) / 16 + 1) << 6 | (uint32_t)(((ix - 1) % 16 + 1) * 4 - 1);
}
static uint32_t ed_kit_first(void) { return dx_mach_req ? 3u : 0u; }   /* the first kit row shown */
/* LEVELS 3 and 4 (the slots past the lanes) only where the kit has such slots: the SMPL machines (the others play the lanes' sounds on those keys) */
static uint32_t ed_kit_n(const track_t *t) { return syn_is_drum(t) ? (dx_mach_req >= DXK_HORT ? 8u : 8u) - ed_kit_first() : 0u; }   /* (a DRUM-X / LCD-4 kit: .. and SOURCE, row 8) */
__attribute__((minsize)) static int32_t ed_kitrow(const track_t *t, uint32_t page, uint32_t row)   /* 0..7 (SOUND 1 .. LEVELS 4), else -1 */
{
    uint32_t er = (ed_eng_n(t) + 3u) / 4u;
    if (page == SYN_EP_SOUND && row >= er && row < er + ed_kit_n(t)) {
        uint32_t r = row - er + ed_kit_first();
        return (int32_t)(r >= 6u && dx_mach_req < DXK_HORT ? r + 2u : r);
    }
    return -1;
}
__attribute__((minsize)) static uint32_t ed_kitcell(uint32_t r, uint32_t k, const char **lab, const track_t *t)
{
    static const uint8_t F[4][3] = {{KF_PITCH, KF_PMOD, KF_PMT}, {KF_DECAY, KF_NOISE, KF_COLOR}, {KF_WAVE, KF_DRV, 0xFF},
                                    {KF_LAY, KF_LFB, KF_SEND}};
    static const char *const LAB[ED_NKF] = {"PITCH", "PMOD", "DECAY", "NOISE", "COLOR", "MODE", "PM.TYPE", "DRIVE",
                                            "LAYER", "FEEDBK", "SEND"};
    uint32_t f;
    k &= 3u;
    *lab = 0;
    if (r >= 8u) {                                            /* SOURCE: SYNTH or SAMPLE for each group of sounds (DRUM-X / LCD-4 kits) */
        static const char *const SN[DXS_NG] = {"KICKS", "SNARES", "TOMS", "HATS", "PERC"};
        const uint32_t g = (r - 8u) * 4u + k;
        if (g >= DXS_NG)
            return SYN_EDIT_NONE;
        *lab = SN[g];
        return ED_KITSH + g;
    }
    if (r >= 4u) {                                            /* LEVELS: the track's P_LN0..7, then the slots past the lanes' (P_LN8..12) */
        const uint32_t n = (r - 4u) * 4u + k, id = n < 8u ? P_LN0 + n : P_LN8 + n - 8u;
        if (n >= 8u + 5u)
            return SYN_EDIT_NONE;
        *lab = track_desc(t, id)->label;
        return id;
    }
    if (k == 0u) {
        *lab = "SOUND";
        return ED_SELLANE;
    }
    f = F[r][k - 1u];
    if (f == 0xFFu || (dx_mach_req && f != KF_SEND))         /* (a MACHINE: its SEND only) */
        return SYN_EDIT_NONE;
    *lab = LAB[f];
    if (ed_lane > 7u && f == KF_SEND)                         /* (a slot past the lanes: its SEND only) */
        return ED_KITX0 + (ed_lane > ed_maxlane() ? ed_maxlane() : ed_lane) - DV_NLANE;
    return ED_KIT0 + (ed_lane > 7u ? 7u : ed_lane) * ED_NKF + f;
}
__attribute__((minsize)) static int32_t ed_kf_max(uint32_t ix)
{
    static const uint8_t M[ED_NKF] = {127, 127, 127, 127, 127, 23, 3, 1, 15, 15, 48};
    return ix >= ED_KITSH ? 1 : ix >= ED_KITX0 ? M[KF_SEND] : M[(ix - ED_KIT0) % ED_NKF];
}
/* a kit index's slot and field: lane * 11 + field for the 8 lanes, then each slot past them's SEND */
static uint32_t ed_kf_slot(uint32_t ix) { return ix >= ED_KITX0 ? DV_NLANE + (ix - ED_KITX0) : (ix - ED_KIT0) / ED_NKF % DV_NLANE; }
static uint32_t ed_kf_field(uint32_t ix) { return ix >= ED_KITX0 ? (uint32_t)KF_SEND : (ix - ED_KIT0) % ED_NKF; }
__attribute__((minsize)) static int32_t ed_kf_get(uint32_t ix)                         /* a kit setting's value */
{
    if (ix >= ED_KITSH)
        return (dx_smp & DXS_GROUP[ix - ED_KITSH]) != 0u;
    uint32_t l = ed_kf_slot(ix), f = ed_kf_field(ix), m = dx_kit[l].mode;
    switch (f) {
    case KF_WAVE: return (int32_t)ed_mode_ix(m);
    case KF_PMT: return (int32_t)(m >> 5 & 3u);
    case KF_DRV: return (int32_t)(m >> 7 & 1u);
    case KF_LAY: return (int32_t)DX_LAY_L(dx_lay[l]);
    case KF_LFB: return (int32_t)DX_LAY_FB(dx_lay[l]);
    case KF_SEND: return ed_send_ix(dx_snd[l]);
    default: return dx_kit[l].a[f];
    }
}
__attribute__((minsize)) static void ed_kf_put1(uint32_t ix, int32_t v)
{
    if (ix >= ED_KITSH) {
        dx_smp = v > 0 ? dx_smp | DXS_GROUP[ix - ED_KITSH] : dx_smp & ~DXS_GROUP[ix - ED_KITSH];
        return;
    }
    uint32_t l = ed_kf_slot(ix), f = ed_kf_field(ix), m = dx_kit[l].mode;
    v = clamp(v, 0, ed_kf_max(ix));
    switch (f) {
    case KF_WAVE: m = (m & 0xE0u) | (ed_mode_of((uint32_t)v) & 0x1Fu); break;
    case KF_PMT: m = (m & ~0x60u) | (uint32_t)v << 5; break;
    case KF_DRV: m = (m & 0x7Fu) | (uint32_t)v << 7; break;
    case KF_LAY: dx_lay[l] = (uint8_t)((dx_lay[l] & 0xF0u) | (uint32_t)v); return;
    case KF_LFB: dx_lay[l] = (uint8_t)((dx_lay[l] & 0x0Fu) | (uint32_t)v << 4); return;
    case KF_SEND: dx_snd[l] = (uint8_t)ed_send_of(v); return;
    default: dx_kit[l].a[f] = dx_kit[l].b[f] = (uint8_t)v; return;   /* (A and B alike: flat) */
    }
    dx_kit[l].mode = (uint8_t)m;
}
__attribute__((minsize)) static void ed_kf_put(uint32_t ix, int32_t v)
{
    ed_kf_put1(ix, v);
    if (ix >= ED_KITX0 && ix < ED_KITSH)
        dx_own |= 1u << ed_kf_slot(ix);                       /* (that slot's SEND is its own from then on) */
    dx_slots_fill();
}   /* (the slots past the lanes follow them) */
__attribute__((minsize)) static void ed_kf_text(uint32_t ix, char *buf)
{
    if (ix >= ED_KITSH) {
        str_cpy(buf, (dx_smp & DXS_GROUP[ix - ED_KITSH]) ? "SAMPLE" : "SYNTH", 16);
        return;
    }
    static const char *const W[4] = {"SIN", "FM", "MTL", "BEL"}, *const F[3] = {"LP", "BP", "HP"};
    static const char *const PM[4] = {"DECAY", "LONG", "NOISE", "SINE"}, *const BUS[4] = {"OFF", "CHO", "DLY", "REV"};
    uint32_t l = ed_kf_slot(ix), f = ed_kf_field(ix), m = dx_kit[l].mode;
    int32_t v = ed_kf_get(ix);
    switch (f) {
    case KF_WAVE:
        str_cpy(buf, W[m & 3u], 16);
        str_cpy(buf + ed_len(buf), " ", 16 - ed_len(buf));
        str_cpy(buf + ed_len(buf), F[((m >> 2) & 3u) % 3u], 16 - ed_len(buf));
        if ((m >> 4) & 1u)
            str_cpy(buf + ed_len(buf), "+", 16 - ed_len(buf));
        return;
    case KF_PMT: str_cpy(buf, PM[v & 3], 16); return;
    case KF_DRV: str_cpy(buf, v ? "ON" : "OFF", 16); return;
    case KF_LAY: case KF_LFB:
        if (v)
            fmt_int(buf, v);
        else
            str_cpy(buf, "OFF", 16);
        return;
    case KF_SEND:
        str_cpy(buf, BUS[DXS_BUS(dx_snd[l])], 16);
        if (v) {
            str_cpy(buf + ed_len(buf), " ", 4);
            fmt_int(buf + ed_len(buf), ((v - 1) % 16 + 1) * 100 / 16);
            str_cpy(buf + ed_len(buf), "%", 2);
        }
        return;
    default: fmt_int(buf, v); return;
    }
}

__attribute__((minsize)) uint32_t synth_edit_rows(uint32_t part, uint32_t page)
{
    const track_t *t = &trk[part % NTRK];
    if (page == SYN_EP_ENV)
        return ED_NROWS(ED_ENV);
    if (page == SYN_EP_LFO)
        return ED_NROWS(ED_LFO);
    return (ed_eng_n(t) + 3u) / 4u + (ed_fm6(t) ? 3u : 0u) + ed_kit_n(t) + ed_shared_n(t);
}

/* cell k of a row: its parameter id (0xFF none), label and row name */
__attribute__((minsize)) static uint32_t ed_cell(const track_t *t, uint32_t page, uint32_t row, uint32_t k, const char **lab, const char **grp)
{
    const ed_row_t *r;
    uint32_t id, er;
    *lab = 0;
    *grp = "";
    if (page == SYN_EP_ENV || page == SYN_EP_LFO) {
        const ed_row_t *tab = page == SYN_EP_ENV ? ED_ENV : ED_LFO;
        uint32_t n = page == SYN_EP_ENV ? ED_NROWS(ED_ENV) : ED_NROWS(ED_LFO);
        if (row >= n)
            return 0xFFu;
        r = &tab[row];
        *grp = r->name;
        id = r->id[k & 3u];
        if (syn_is_drum(t) && (id == P_ED_SHP || id == P_LD_SHP))   /* (a kit's SHAPE: its MORPH, gone) */
            return 0xFFu;
        if (page == SYN_EP_ENV && eng_idx(t->eng_req) == ENGI_FM6 && ed_fm6_env1_dead(id))
            return 0xFFu;
        if (id >= P_MS0 && id <= P_MS15)
            *lab = ED_STEP_N[id - P_MS0];
        return id;
    }
    er = (ed_eng_n(t) + 3u) / 4u;
    if (row < er) {
        if (!ed_eng_nth(t, row * 4u + (k & 3u), &id, lab, grp)) {
            const char *l;
            (void)ed_eng_nth(t, row * 4u, &id, &l, grp);          /* (an empty cell: the row's name still) */
            *lab = 0;
            return 0xFFu;
        }
        return id;
    }
    row -= er + (ed_fm6(t) ? 3u : 0u) + ed_kit_n(t);
    if (row >= ed_shared_n(t) && !(syn_is_drum(t) && row >= 15u && row < ED_NROWS(ED_SHARED)))   /* (a kit: its filter, and the RANDOM rows) */
        return 0xFFu;
    r = &ED_SHARED[row];
    *grp = r->name;
    id = r->id[k & 3u];
    if (id == 0xFFu || ed_in_eng(t, id) || (row == 14u && (eng_idx(t->eng_req) == ENGI_ANALOG || eng_idx(t->eng_req) == ENGI_PROPHET)) ||
        (row == 0u && (eng_idx(t->eng_req) == ENGI_ANALOG || eng_idx(t->eng_req) == ENGI_PROPHET) && id != P_VELF))   /* (ANALOG: its own filter's MODL CUT RES) */
        return 0xFFu;
    return id;
}

__attribute__((minsize)) uint32_t synth_edit_cell(uint32_t part, uint32_t page, uint32_t row, uint32_t k, const char **label)
{
    const track_t *t = &trk[part % NTRK];
    const char *g;
    int32_t r = ed_oprow(t, page, row), kr = ed_kitrow(t, page, row);
    uint32_t id;
    if (r >= 0)
        return ed_opcell((uint32_t)r, k, label);
    if (kr >= 0)
        return ed_kitcell((uint32_t)kr, k, label, t);
    id = ed_cell(t, page, row, k, label, &g);
    if (id == 0xFFu)
        return SYN_EDIT_NONE;
    if (!*label)
        *label = track_desc_ix(t, ed_ix(id))->label;
    return ed_ix(id);
}

__attribute__((minsize)) void synth_edit_row_name(uint32_t part, uint32_t page, uint32_t row, char *buf)
{
    const track_t *t = &trk[part % NTRK];
    const char *l, *g;
    uint32_t k;
    int32_t r = ed_oprow(t, page, row), kr = ed_kitrow(t, page, row);
    buf[0] = 0;
    if (r >= 0) {
        str_cpy(buf, ED_FM6OP[r].name, 24);
        return;
    }
    if (kr >= 0) {
        str_cpy(buf, ED_KITROW_N[kr], 24);
        return;
    }
    for (k = 0; k < 4u; k++) {                                   /* (two of the engine's rows in one: "OSC / OSC 2") */
        uint32_t id = ed_cell(t, page, row, k, &l, &g);
        if (k == 0u) {
            str_cpy(buf, g, 24);
        } else if (id != 0xFFu && g[0] && !ed_same(g, buf)) {
            uint32_t n = ed_len(buf);
            if (n + 3u + ed_len(g) < 24u) {
                str_cpy(buf + n, " / ", 4);
                str_cpy(buf + n + 3u, g, 24 - n - 3u);
            }
            break;
        }
    }
}

/* PAGES (2026-12-08, the user's redesign: EDIT ENV LFO each a set of pages, SELECT the page, K1 scrolls the page's columns).
 * A page is a name and a list of columns, each a setting (an index as a cell's, its label). Built from what the rows give: the
 * engine's own settings in the groups its rows name (a few engines' rows joined by ED_EPG; a group of one or two joined to the
 * one before it, the first to the one after), FM6's operators, the kit's sounds and levels, the shared rows in pages
 * (ED_SHPG), the ENV and LFO rows in pages (ED_ENVPG, ED_LFOPG). The table is built for one part and section at a time and
 * kept until the engine, the part or the section changes. */
#define ED_MAXPG 26u                                            /* (the most any engine has is 26 pages, MINI s; was 36: 108 B of the SRAM the TEMPER DYNAMIC needed) */
typedef struct { const char *name; uint8_t a, b, r0, rn, rx, n; } ed_pg_t;   /* engine settings [a, b), then rows r0 .. r0 + rn - 1 and the row rx (0xFF: none); n columns */
static ed_pg_t ed_pg[ED_MAXPG];
static uint8_t ed_pg_n;
static uint32_t ed_pg_key, ed_pg_sig;
typedef struct { const char *eng, *row, *page; } ed_epg_t;
static const ed_epg_t ED_EPG[] = {                                   /* (an engine's rows that are one page) */
    {"ANALOG", "NOISE", "OSC 2"}, {"ANALOG", "PW", "OSC 2"}, {"ANALOG", "POLY MOD", "OSC 2"}, {"ANALOG", "RING PW", "OSC 2"},
    {"ANALOG", "FLT KEY", "FILTER"},
    {"PROPHET", "B MODE", "OSC B"}, {"PROPHET", "PM DEST", "POLY MOD"}, {"PROPHET", "FLT KEY", "FILTER"}, {"PROPHET", "FLT REL", "FLT ENV"},
    {"FMINI", "OSC 2", "OSC 1"}, {"FMINI", "OSC 3", "OSC 1"}, {"FMINI", "SUSTAIN", "CONTOUR"}, {"FMINI", "MOD TO", "MOD"},
    {"JUNO", "NOISE", "DCO"}, {"JUNO", "CHORUS", "VCF"}, {"PHASE", "WAVE 2", "WAVE"}, {"DIGITAL", "DETUNE", "LEVELS"},
};
typedef struct { const char *name; uint8_t r0, rn, rx; } ed_spg_t;   /* rows r0 .. r0 + rn - 1 (and the row rx) of the table */
static const ed_spg_t ED_SHPG[] = {                                  /* ED_SHARED's rows */
    {"FILTER", 0, 1, 14}, {"VOICE", 1, 3, 0xFF}, {"OSC +", 4, 2, 0xFF}, {"EQ", 6, 1, 0xFF}, {"COMP", 7, 2, 0xFF},
    {"FLANGER", 9, 2, 0xFF}, {"UNISON", 11, 2, 0xFF}, {"FX ORDER", 13, 1, 0xFF}, {"RANDOM", 15, 2, 0xFF},
};
static const ed_spg_t ED_ENVPG[] = {                                 /* ED_ENV's rows */
    {"ENV 1", 0, 4, 0xFF}, {"ENV 2", 4, 3, 0xFF}, {"ENV 3", 7, 3, 0xFF},
    {"CURVE 1", 10, 3, 0xFF}, {"CURVE 2", 13, 3, 0xFF}, {"CURVE 3", 16, 3, 0xFF},
};
static const ed_spg_t ED_LFOPG[] = {                                 /* ED_LFO's rows */
    {"LFO 1", 0, 4, 0xFF}, {"TARGETS", 4, 1, 0xFF}, {"LFO 2", 5, 4, 0xFF}, {"LFO 3", 9, 4, 0xFF}, {"LFO 4", 13, 4, 0xFF},
    {"CURVE 1", 17, 3, 0xFF}, {"CURVE 2", 20, 3, 0xFF}, {"CURVE 3", 23, 3, 0xFF}, {"CURVE 4", 26, 3, 0xFF},
    {"MOD 1-2", 29, 2, 0xFF}, {"MOD 3-4", 31, 2, 0xFF}, {"MOD 5-6", 33, 2, 0xFF}, {"MOD 7-8", 35, 2, 0xFF},
    {"MSEQ", 37, 1, 0xFF}, {"STEPS 1-8", 38, 2, 0xFF}, {"STEPS 9-16", 40, 2, 0xFF},
};
__attribute__((minsize)) static const char *ed_epname(const char *eng, const char *row)
{
    uint32_t i;
    for (i = 0; i < sizeof ED_EPG / sizeof ED_EPG[0]; i++)
        if (ed_same(ED_EPG[i].eng, eng) && ed_same(ED_EPG[i].row, row))
            return ED_EPG[i].page;
    return row;
}
/* the columns first .. first + cnt - 1 of a page (cnt at most 16): their indices (SYN_EDIT_NONE past the last) and labels, in one
 * pass over the page; *total the columns it has */
__attribute__((minsize)) static void ed_pg_walk(uint32_t part, uint32_t sec, const ed_pg_t *p, uint32_t first, uint32_t cnt, uint16_t *ixo, const char **labo, uint32_t *total)
{
    const track_t *t = &trk[part % NTRK];
    uint32_t n = 0, r, k, seen = 0, ix, j;
    const char *l = 0;
    for (j = 0; j < cnt; j++)
        ixo[j] = SYN_EDIT_NONE, labo[j] = 0;
    if (p->b > p->a) {
        for (j = 0; j < cnt; j++)
            if (first + j < (uint32_t)(p->b - p->a)) {
                uint32_t id;
                const char *g;
                if (ed_eng_nth(t, p->a + first + j, &id, &l, &g)) {
                    ixo[j] = (uint16_t)ed_ix(id);
                    labo[j] = l ? l : track_desc_ix(t, ed_ix(id))->label;
                }
            }
        n += (uint32_t)(p->b - p->a);
    }
    for (r = 0; r < (uint32_t)p->rn + (p->rx != 0xFFu); r++) {
        uint32_t row = r < p->rn ? (uint32_t)p->r0 + r : p->rx;
        for (k = 0; k < 4u; k++) {
            ix = synth_edit_cell(part, sec, row, k, &l);
            if (ix == SYN_EDIT_NONE)
                continue;
            if (ED_SEL(ix)) {                                   /* (OP, SOUND, STAGE: in each of a page's rows, once) */
                if (seen >> (ix - ED_SELOP) & 1u)
                    continue;
                seen |= 1u << (ix - ED_SELOP);
            }
            if (n >= first && n - first < cnt) {
                ixo[n - first] = (uint16_t)ix;
                labo[n - first] = l;
            }
            n++;
        }
    }
    *total = n;
}
__attribute__((minsize)) static void ed_pg_add(uint32_t part, uint32_t sec, const char *name, uint32_t a, uint32_t b, uint32_t r0, uint32_t rn, uint32_t rx)
{
    ed_pg_t *p, q;
    const char *l;
    uint16_t ix1;
    uint32_t tot, i;
    q.name = name;
    q.a = (uint8_t)a;
    q.b = (uint8_t)b;
    q.r0 = (uint8_t)r0;
    q.rn = (uint8_t)rn;
    q.rx = (uint8_t)rx;
    q.n = 0;
    for (i = 0; i < ed_pg_n && a == b; i++)                         /* (the shared rows of a page the engine's own settings made: FILTER) */
        if (ed_pg[i].rn == 0 && ed_same(ed_pg[i].name, name))
            break;
    p = i < ed_pg_n && a == b ? &ed_pg[i] : 0;
    if (p) {
        p->r0 = q.r0, p->rn = q.rn, p->rx = q.rx;
        ed_pg_walk(part, sec, p, 0, 0, &ix1, &l, &tot);
        p->n = (uint8_t)tot;
        return;
    }
    ed_pg_walk(part, sec, &q, 0, 0, &ix1, &l, &tot);
    if (!tot || ed_pg_n >= ED_MAXPG)
        return;
    q.n = (uint8_t)tot;
    ed_pg[ed_pg_n++] = q;
}
__attribute__((minsize)) static void ed_pg_build(uint32_t part, uint32_t sec)
{
    const track_t *t = &trk[part % NTRK];
    uint32_t i;
    ed_pg_n = 0;
    if (sec == SYN_EP_SOUND) {
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        const char *rn[ED_MAXPG], *prev = 0;
        uint8_t ra[ED_MAXPG], rl[ED_MAXPG];
        const int al = eng_idx(t->eng_req) == ENGI_ALLOY;
        int fm = 0;      /* (ALLOY's pages are rows of four: no K1 scroll, no joining of small groups) */
        uint32_t en = e->rows ? e->nrows : SR_GEN, k, nr = 0, idx = 0, er = (ed_eng_n(t) + 3u) / 4u, base, j, gc = 0, pid = 0;
        for (i = 0; i < en; i++) {                              /* the engine's groups: runs of its rows' own settings */
            const sound_row_t *r = sound_row(t, i);
            const char *nm = ed_epname(e->name, r->name);
            for (k = 0; k < 3u; k++) {
                if (ed_eng_skip(t, r->id[k]))
                    continue;
                if (!prev || !ed_same(prev, nm) || (al && (gc >= 4u || (gc == 3u && fm) || (gc && IS_VF(r->id[k]) && VFK(r->id[k]) >= FX_ALT && VFK(r->id[k]) <= FX_ALTEND && !(IS_VF(pid) && VFK(pid) >= FX_ALT && VFK(pid) <= FX_ALTEND))))) {
                    gc = 0;
                    fm = IS_VF(r->id[k]) && VFK(r->id[k]) < FX_ALB + 56u && (VFK(r->id[k]) - FX_ALB) % 7u == 0u;   /* (a slot's first row: its MODULE, ROUTE, AMOUNT) */
                    if (nr >= ED_MAXPG)
                        nr--;                                   /* (never: no engine has so many; the last takes the rest) */
                    rn[nr] = nm;
                    ra[nr] = (uint8_t)idx;
                    rl[nr++] = 0;
                    prev = nm;
                }
                rl[nr - 1u]++;
                idx++;
                gc++;
                pid = r->id[k];
            }
        }
        for (;;) {                                              /* a group of one or two joins its smaller neighbour (the earlier one's name, the larger's if it differs) */
            uint32_t to;
            for (j = 0; j < nr && nr > 1u; j++)
                if (rl[j] <= 2u)
                    break;
            if (al || j >= nr || nr < 2u)
                break;
            to = j == 0u ? 1u : j + 1u >= nr ? j - 1u : rl[j - 1u] <= rl[j + 1u] ? j - 1u : j + 1u;
            if (to > j)
                ra[to] = ra[j];
            if (rl[j] > rl[to])
                rn[to] = rn[j];
            else if (to > j && rl[j] == rl[to])
                rn[to] = rn[j];
            rl[to] = (uint8_t)(rl[to] + rl[j]);
            for (k = j; k + 1u < nr; k++)
                rn[k] = rn[k + 1u], ra[k] = ra[k + 1u], rl[k] = rl[k + 1u];
            nr--;
        }
        for (j = 0; j < nr; j++)
            ed_pg_add(part, sec, rn[j], ra[j], (uint32_t)ra[j] + rl[j], 0, 0, 0xFFu);
        base = er;
        if (ed_fm6(t)) {
            ed_pg_add(part, sec, "OPERATOR", 0, 0, base, 2, 0xFFu);
            ed_pg_add(part, sec, "OP ENV", 0, 0, base + 2u, 1, 0xFFu);
            base += 3u;
        }
        if (syn_is_drum(t)) {
            uint32_t ns = 4u - ed_kit_first(), nk = ed_kit_n(t);
            ed_pg_add(part, sec, "SOUND", 0, 0, base, ns, 0xFFu);
            ed_pg_add(part, sec, "LEVELS", 0, 0, base + ns, nk - ns, 0xFFu);
            base += nk;
        }
        for (i = 0; i < sizeof ED_SHPG / sizeof ED_SHPG[0]; i++)
            ed_pg_add(part, sec, al ? "PART" : ED_SHPG[i].name, 0, 0, base + ED_SHPG[i].r0, ED_SHPG[i].rn,   /* (ALLOY: the shared settings are one group, PART) */
                      ED_SHPG[i].rx == 0xFFu ? 0xFFu : base + ED_SHPG[i].rx);
        if (al) {                                               /* (ALLOY: RANDOM is the last group: SLOTS, MOD TO, PART, RANDOM) */
            uint32_t moved;
            do {                                                /* (RANDOM's groups, in their order, to the end: a swap with each group after them) */
                moved = 0;
                for (i = 0; i + 1u < ed_pg_n; i++)
                    if (ed_same(ed_pg[i].name, "RANDOM") && !ed_same(ed_pg[i + 1u].name, "RANDOM")) {
                        const ed_pg_t q = ed_pg[i];
                        ed_pg[i] = ed_pg[i + 1u];
                        ed_pg[i + 1u] = q;
                        moved = 1;
                    }
            } while (moved);
        }
    } else {
        const ed_spg_t *tab = sec == SYN_EP_ENV ? ED_ENVPG : ED_LFOPG;
        uint32_t n = sec == SYN_EP_ENV ? sizeof ED_ENVPG / sizeof ED_ENVPG[0] : sizeof ED_LFOPG / sizeof ED_LFOPG[0];
        for (i = 0; i < n; i++)
            ed_pg_add(part, sec, tab[i].name, 0, 0, tab[i].r0, tab[i].rn, tab[i].rx);
    }
}
__attribute__((minsize)) static void ed_pg_need(uint32_t part, uint32_t sec)
{
    const track_t *t = &trk[part % NTRK];
    uint32_t key = 1u << 31 | (part % NTRK) | sec << 4 | (uint32_t)eng_idx(t->eng_req) << 8 | (uint32_t)(syn_is_drum(t) != 0) << 16 |
                   (uint32_t)(dx_mach_req & 7u) << 17;
    const uint32_t sg = eng_idx(t->eng_req) == ENGI_ALLOY ? alloy_sig(t) : 0u;   /* (ALLOY's pages follow its modules: a slot's settings come and go) */
    if (key != ed_pg_key || sg != ed_pg_sig) {
        ed_pg_key = key;
        ed_pg_sig = sg;
        ed_pg_build(part, sec);
    }
}
__attribute__((minsize)) uint32_t synth_edit_slotcell(uint32_t part, uint32_t s, uint32_t c, const char **label)
{
    const track_t *t = &trk[part % NTRK];
    const uint32_t id = c == 2u ? (uint32_t)P_E0 + s : c < 7u ? (uint32_t)VF(FX_ALB + 7u * s + c) : c < 11u ? (uint32_t)VF(FX_ALT + 4u * s + c - 7u) : c == 11u ? (uint32_t)VF(FX_ALCV + s) : c == 12u ? (uint32_t)VF(FX_ALUN + s) : (uint32_t)VF(FX_ALUS + s);
    *label = 0;
    if (eng_idx(t->eng_req) != ENGI_ALLOY || s >= 8u || c >= SYN_SLOT_COLS || ed_eng_skip(t, id))
        return SYN_EDIT_NONE;
    *label = track_desc_ix(t, ed_ix(id))->label;
    return ed_ix(id);
}
__attribute__((minsize)) uint32_t synth_edit_voices(uint32_t part)
{
    const track_t *t = &trk[part % NTRK];
    return eng_idx(t->eng_req) == ENGI_ALLOY ? alloy_vnow(t->p) : 0u;
}
__attribute__((minsize)) uint32_t synth_edit_slotinfo(uint32_t part, uint32_t s)
{
    const track_t *t = &trk[part % NTRK];
    return eng_idx(t->eng_req) == ENGI_ALLOY ? alloy_slot_info(t, s) : 0u;
}
__attribute__((minsize)) uint32_t synth_edit_four(uint32_t part, uint32_t sec) { (void)part, (void)sec; return 1; }
/* a group of more than four columns is shown as rows of four, shared out evenly (5: 3 + 2, 9: 3 + 3 + 3, 13: 4 + 3 + 3 + 3); the page numbers count the rows */
__attribute__((minsize)) static int ed_row(uint32_t pg, uint32_t *c0, uint32_t *n)
{
    uint32_t g, r = 0;
    for (g = 0; g < ed_pg_n; g++) {
        const uint32_t tot = ed_pg[g].n, rows = (tot + 3u) / 4u ? (tot + 3u) / 4u : 1u;
        if (pg < r + rows) {
            const uint32_t i = pg - r, base = tot / rows, extra = tot % rows;
            *c0 = i * base + (i < extra ? i : extra);
            *n = base + (i < extra ? 1u : 0u);
            return (int)g;
        }
        r += rows;
    }
    return -1;
}
__attribute__((minsize)) uint32_t synth_edit_pages(uint32_t part, uint32_t sec)
{
    uint32_t c0, n, r = 0;
    ed_pg_need(part, sec % SYN_NEP);
    while (ed_row(r, &c0, &n) >= 0)
        r++;
    return r;
}
__attribute__((minsize)) const char *synth_edit_page_name(uint32_t part, uint32_t sec, uint32_t pg)
{
    uint32_t c0, n;
    int g;
    ed_pg_need(part, sec % SYN_NEP);
    g = ed_row(pg, &c0, &n);
    return g >= 0 ? ed_pg[g].name : ed_pg_n ? ed_pg[ed_pg_n - 1u].name : "";
}
__attribute__((minsize)) uint32_t synth_edit_page_cols(uint32_t part, uint32_t sec, uint32_t pg)
{
    uint32_t c0, n;
    ed_pg_need(part, sec % SYN_NEP);
    return ed_row(pg, &c0, &n) >= 0 ? n : 0u;
}
__attribute__((minsize)) uint32_t synth_edit_col(uint32_t part, uint32_t sec, uint32_t pg, uint32_t col, const char **label)
{
    uint16_t ix;
    uint32_t tot, c0, n;
    int g;
    *label = 0;
    ed_pg_need(part, sec % SYN_NEP);
    g = ed_row(pg, &c0, &n);
    if (g < 0 || col >= n)
        return SYN_EDIT_NONE;
    ed_pg_walk(part, sec % SYN_NEP, &ed_pg[g], col + c0, 1, &ix, label, &tot);
    return ix;
}
__attribute__((minsize)) void synth_edit_cols(uint32_t part, uint32_t sec, uint32_t pg, uint32_t first, uint32_t cnt, uint16_t *ix, const char **label)   /* cnt <= 16 */
{
    uint32_t tot, j, c0, n;
    int g;
    ed_pg_need(part, sec % SYN_NEP);
    g = ed_row(pg, &c0, &n);
    if (g < 0) {
        for (j = 0; j < cnt; j++)
            ix[j] = SYN_EDIT_NONE, label[j] = 0;
        return;
    }
    ed_pg_walk(part, sec % SYN_NEP, &ed_pg[g], first + c0, cnt, ix, label, &tot);
}

/* an engine other than ALLOY rolled: its knobs and movement (alloy_gen_other), then its packed settings (the rows' VF ids: FMINI's oscillators, DIGITAL's operators,
 * FORMANT's, PROPHET's; ANALOG's are in gen_analog) drawn over their ranges: an enum anywhere, a detune in cents a tenth of its range, a level or a tune left alone */
/* (2026-12-16) FM6's operators: the roll loads the factory patch its SLOT knob drew, then draws the six operators over it: the ratios (the carriers mostly 1 or 2, the modulators from a
 * harmonic set), fine and detune, the modulators' levels and envelopes, the carriers' attack, sustain and release by TYPE; the carriers' levels stay high (which operators carry:
 * the algorithm the ALG knob drew, else the patch's). The patch is then the track's own (SLOT OWN) */
__attribute__((minsize)) static void ed_gen_fm6(track_t *t)
{
    static const uint8_t HAR[12] = {0, 1, 1, 2, 2, 3, 4, 5, 6, 7, 8, 12};
    const uint32_t k = (uint32_t)(t - trk), ty = (uint32_t)fmx_get(t->p, FX_ALY) & 15u, plk = ty == 4u || ty == 5u, pad = ty == 3u;
    uint8_t v[FP_SIZE + 1u];
    uint32_t car, n, f, alg;
    int32_t sl = t->p[P_E7];
    if (k >= NTRK || sl < 0 || sl >= (int32_t)FM6_NFACTORY || fm6_load_slot(k, (uint32_t)sl))
        return;
    memcpy(v, fm6_patch[k], FP_SIZE + 1u);
    alg = t->p[P_E0] >= 1 && t->p[P_E0] <= 32 ? (uint32_t)t->p[P_E0] - 1u : v[FP_ALG] & 31u;
    car = fm6_carriers(alg);
    for (n = 0; n < 6u; n++) {
        uint8_t *o = v + (5u - n) * FP_OP;
        const uint32_t c = car >> n & 1u;
        o[18] = (uint8_t)(c ? (alloy_rnd(3) ? (uint32_t)o[18] : 1u + alloy_rnd(2)) : HAR[alloy_rnd(12)]);
        o[17] = 0;                                                    /* (ratio, not fixed) */
        o[19] = (uint8_t)(alloy_rnd(4) == 0u ? alloy_rnd(c ? 8u : 40u) : 0u);
        o[20] = (uint8_t)(alloy_rnd(3) == 0u ? 7u + alloy_rnd(5) - 2u : 7u);
        if (c) {
            o[16] = (uint8_t)(85u + alloy_rnd(15));
            o[0] = (uint8_t)(pad ? 35u + alloy_rnd(30) : 85u + alloy_rnd(15));
            o[1] = (uint8_t)(50u + alloy_rnd(35));
            o[2] = (uint8_t)(plk ? 40u + alloy_rnd(25) : alloy_rnd(30));
            o[3] = (uint8_t)(pad ? 30u + alloy_rnd(30) : 50u + alloy_rnd(35));
            o[4] = 99;
            o[6] = (uint8_t)(plk ? 10u + alloy_rnd(30) : 80u + alloy_rnd(20));
            o[5] = (uint8_t)(plk ? o[6] + 20u : o[6] + (99u - o[6]) / 2u);
            o[7] = 0;
        } else {
            o[16] = (uint8_t)(alloy_rnd(5) == 0u ? alloy_rnd(30) : 40u + alloy_rnd(60));
            o[0] = (uint8_t)(70u + alloy_rnd(30));
            o[1] = (uint8_t)(30u + alloy_rnd(60));
            o[2] = (uint8_t)(20u + alloy_rnd(60));
            o[3] = (uint8_t)(30u + alloy_rnd(60));
            o[4] = 99;
            o[5] = (uint8_t)(40u + alloy_rnd(60));
            o[6] = (uint8_t)(alloy_rnd(3) ? alloy_rnd(80) : 60u + alloy_rnd(40));
            o[7] = 0;
        }
        for (f = 0; f < 8u; f++)
            if (o[f] > 99u)
                o[f] = 99;
    }
    fm6_trim_keep[k] = 0;
    fm6_set_patch(k, v);
    fm6_slot[k] = FM6_OWN;                                            /* (the poll then leaves it alone) */
    fm6_own_ok &= (uint8_t)~(1u << k);
    t->p[P_E7] = FM6_OWN;
}
/* (2026-12-16) a DRUM roll's sounds: each of the eight lanes of the kit the seed loaded moved from where it is (so a kick stays a kick): PITCH, PMOD, DECAY, NOISE and COLOR by a few
 * steps, one in six its PM.TYPE, one in four its DRIVE. A MACHINE kit (its own sounds) is left as it is. The seed turned by hand moves the kit again from where it then is */
__attribute__((minsize)) static void ed_gen_drum(const track_t *t)
{
    static const uint8_t F[5] = {KF_PITCH, KF_PMOD, KF_DECAY, KF_NOISE, KF_COLOR};
    static const uint8_t W[5] = {14, 24, 28, 30, 36};
    uint32_t l, i;
    if (!t->p[P_ALSD] || dx_mach_req)
        return;
    for (l = 0; l < DV_NLANE; l++) {
        for (i = 0; i < 5u; i++) {
            const uint32_t ix = ED_KIT0 + l * ED_NKF + F[i];
            const int32_t v = ed_kf_get(ix) + (int32_t)alloy_rnd(2u * W[i] + 1u) - (int32_t)W[i];
            ed_kf_put1(ix, clamp(v, 0, 127));
        }
        if (alloy_rnd(6) == 0u)
            ed_kf_put1(ED_KIT0 + l * ED_NKF + KF_PMT, (int32_t)alloy_rnd(4));
        if (alloy_rnd(4) == 0u)
            ed_kf_put1(ED_KIT0 + l * ED_NKF + KF_DRV, (int32_t)alloy_rnd(2));
    }
    dx_slots_fill();
}
__attribute__((minsize)) static void ed_gen_other(track_t *t)
{
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t i, c;
    alloy_gen_other(t, e);
    if (t->p[P_ALSD] && eng_idx(t->eng_req) == ENGI_FM6)
        ed_gen_fm6(t);
    if (eng_idx(t->eng_req) == ENGI_DRUM)
        ed_gen_drum(t);
    if (!t->p[P_ALSD] || eng_idx(t->eng_req) == ENGI_ANALOG || !e->rows)
        return;
    for (i = 0; i < e->nrows; i++)
        for (c = 0; c < 3u; c++) {
            const uint32_t id = e->rows[i].id[c];
            const param_desc_t *d;
            const char *l;
            int32_t lo, hi, v;
            if (!IS_VF(id) || VFK(id) >= FX_ALB)
                continue;
            d = track_desc_ix(t, ed_ix(id));
            l = d->label;
            if (ed_same(l, "LEVEL") || ed_same(l, "LVL") || ed_same(l, "TUNE") || ed_same(l, "NOISE"))
                continue;
            lo = d->min, hi = d->max;
            if (d->unit == U_CT)
                lo /= 10, hi /= 10;
            v = lo + (int32_t)alloy_rnd((uint32_t)(hi - lo + 1));
            if (d->fmt != F_ENUM && alloy_rnd(4) == 0u)
                v = fmx_geta(t->p, VFK(id));                          /* (one in four stays the preset's) */
            fmx_seta(t->p, VFK(id), v);
        }
}
/* the roll's arpeggiator (2026-12-16: a roll reaches every sound-changing setting, the arp included): TYPE ARP sets one; TYPE ANY now and then (one in five),
 * and otherwise turns it off; any other type leaves the part's own. From the seed, so a seed brings its arp back */
__attribute__((minsize)) static void ed_roll_arp(uint32_t k)
{
    const track_t *t = &trk[k];
    uint32_t r = ((uint32_t)t->p[P_ALSD] * 2654435761u) ^ ((uint32_t)t->p[P_ALSH] * 40503u);
    const uint32_t ty = (uint32_t)fmx_get(t->p, FX_ALY) & 15u;
    int16_t a[8];
    if (!t->p[P_ALSD] || (ty != 0u && ty != 7u))
        return;
    r ^= r >> 13;
    r *= 2246822519u;
    r ^= r >> 15;
    synth_part_arp(k, a);
    if (ty == 7u || (r >> 8) % 5u == 0u) {
        a[0] = (int16_t)(1u + (r >> 4) % 4u);                       /* UP DN UPDN RND */
        a[1] = (int16_t)(1u + (r >> 12) % 3u);                      /* 1/8 1/16 1/32 */
        a[2] = (int16_t)(1u + (r >> 16) % 3u);                      /* 1..3 octaves */
        a[3] = (int16_t)(40u + (r >> 20) % 50u);                    /* the gate */
    } else {
        a[0] = 0;
    }
    synth_part_arp_set(k, a);
}
static struct { uint16_t sd, sh; uint8_t szv, inst; } roll_prev[NTRK];   /* the seeds, size, VOICES (size + 16 * voices) and instrument a part had before its last roll (SEED 0: none) */
/* a parameter's value: MINI's packed settings; ENGINE CHAOS wandering: the value it wanders round */
__attribute__((minsize)) static int32_t ed_get(uint32_t k, uint32_t id)
{
    const track_t *t = &trk[k];
    uint32_t i;
    if (id == P_COUNT + FX_ALC)
        return (int32_t)alloy_vcost(t->p);                                  /* (ALLOY: a voice's weight, and what is left of the part's allowance) */
    if (id == P_COUNT + FX_ALR)
        return 50;                                                          /* (ROLL: always in the middle, so a turn either way rolls) */
    if (id == P_COUNT + FX_ALL)
        return ALLOY_ALLOW - (int32_t)(alloy_vcost(t->p) * alloy_vnow(t->p));
    if (id >= P_COUNT)
        return fmx_geta(t->p, id - P_COUNT);
    if (syn_ch_on[k])
        for (i = 0; i < 4u; i++)
            if (SYN_CHP[t->eng_req % NENGINES][i] == id)
                return syn_ch_base[k][i];
    return t->p[id];
}
__attribute__((minsize)) int32_t synth_edit_left(uint32_t part)
{
    return ed_get(part % NTRK, P_COUNT + FX_ALL);
}
__attribute__((minsize)) static void ed_trim_apply(uint32_t k)   /* the roll's loudness offset (alloy_roll_off) on the part's trim gain, in place of the one before (P_TRIM holds it) */
{
    track_t *t = &trk[k];
    const int32_t off = alloy_roll_off(t), d = off - t->p[P_TRIM];
    syn_trim[k] = (uint32_t)clamp((int32_t)((float)syn_trim[k] * fm_exp2f((float)d * (0.5f / 6.0206f)) + 0.5f), 0, (int32_t)SYN_TRIM_MAX);
    t->p[P_TRIM] = (int16_t)off;
}
__attribute__((minsize)) static void ed_put(uint32_t k, uint32_t id, int32_t v)
{
    track_t *t = &trk[k];
    uint32_t i;
    if (id == P_COUNT + FX_ALC || id == P_COUNT + FX_ALL)
        return;                                                       /* (read-only) */
    if (id == P_COUNT + FX_ALR) {
        alloy_roll(t);                                                /* (ROLL) */
        if (eng_idx(t->eng_req) != ENGI_ALLOY)
            ed_gen_other(t);
        ed_roll_arp(k);
        ed_mark(k, P_ALSD, 1);                                        /* (the seed, the size and the VOICES word are the edits that bring the sound back from a saved section or user preset) */
        ed_mark(k, P_ALSZ, 1);
        ed_mark(k, P_ALSH, 1);
        ed_mark(k, P_AL24, 1);
        ed_mark(k, P_AL25, 1);                                        /* (the TYPE word) */
        syn_mono[k] = t->p[P_VOICE] == V_POLY ? 0xFFu : (uint8_t)t->p[P_VOICE];   /* (a TYPE sets the part's voice mode) */
        ed_trim_apply(k);
        return;
    }
    if (id >= P_COUNT) {
        const uint32_t fk = id - P_COUNT, f = (fk - FX_ALB) % 7u;
        if (eng_idx(t->eng_req) == ENGI_ALLOY && (fk == FX_ALV || (fk >= FX_ALB && fk <= FX_ALEND && (f == ALF_MOD || f == ALF_S1 || f == ALF_S1 + 2u)))) {
            const uint32_t before = alloy_vcost(t->p);   /* (ALLOY: the voices follow the patch, alloy_vnow; an edit is refused only when ONE voice of the patch would pass the allowance, and not if it lowers the cost) */
            const int32_t old = fmx_geta(t->p, fk);
            fmx_seta(t->p, fk, v);
            const uint32_t after = alloy_vcost(t->p);
            if (after > ALLOY_ALLOW && after > before)
                fmx_seta(t->p, fk, old);
            return;
        }
        fmx_seta(t->p, fk, v);
        return;
    }
    if (syn_ch_on[k])
        for (i = 0; i < 4u; i++)
            if (SYN_CHP[t->eng_req % NENGINES][i] == id)
                syn_ch_base[k][i] = (int16_t)v;
    t->p[id] = (int16_t)v;
    if (id >= P_ALSD && ENGINES[eng_idx(t->eng_req)]->onput) {      /* (ALLOY's RANDOM) */
        ENGINES[eng_idx(t->eng_req)]->onput(t, id);
        if (id == P_ALSD || id == P_ALSZ || id == P_ALSH)
            ed_roll_arp(k);
        if (id == P_ALSD || id == P_ALSZ || id == P_ALSH)
            syn_mono[k] = t->p[P_VOICE] == V_POLY ? 0xFFu : (uint8_t)t->p[P_VOICE], ed_trim_apply(k);
    }
    if ((id == P_ALSD || id == P_ALSZ || id == P_ALSH) && !ENGINES[eng_idx(t->eng_req)]->onput && alloy_roll_ok(eng_idx(t->eng_req))) {   /* (a seed on an engine with a roll but no hook of its own) */
        ed_gen_other(t);
        ed_roll_arp(k);
        syn_mono[k] = t->p[P_VOICE] == V_POLY ? 0xFFu : (uint8_t)t->p[P_VOICE];
        ed_trim_apply(k);
    }
    if (id == P_E7 && eng_idx(t->eng_req) == ENGI_JUNO)           /* (JUNO's CHOR: the 106's chorus, on the chorus layer) */
        synth_juno_chorus(k, (uint32_t)clamp(v, 0, 3));
    if (id == P_VOICE)                                            /* (the keys' mono rule: synth_part_mono) */
        syn_mono[k] = v == V_POLY ? 0xFFu : (uint8_t)v;
}

/* the host's script "edit T K V": the engine's EDIT value K (0..7) of part T set to V (renders of an engine's new settings) */
void synth_host_edit(uint32_t part, uint32_t k, int32_t v) { ed_put(part % NTRK, P_E0 + (k & 7u), v); }
/* the host's script "par T ID V": any parameter id (an FX id is 0xA0 + its number) of part T set to V (preset-review renders) */
/* (id: a P_* id below P_NEW0, an engine's patch setting as 0xA0 + k; 0x1000 + an id for the ones past P_E7) */
__attribute__((minsize)) void synth_host_par(uint32_t part, uint32_t id, int32_t v)
{
    ed_put(part % NTRK, id >= 0x1000u ? id - 0x1000u : IS_VF(id) ? ed_ix(id) : id, v);
}

/* the host's script "floor T NAME D": the part effect NAME (DRIVE CHORUS DELAY PHASER PAN: a layer's floor; REV: the reverb send) of part T moved by D
 * (0..127 units, either sign, kept in range): what the sound assistant would do on the device (tools/assistant) */
__attribute__((minsize)) void synth_host_floor(uint32_t part, const char *name, int32_t d)
{
    uint32_t k = part % NTRK, i;
    float f[SYN_NLAYERS];
    static const struct { const char *n; uint8_t id; } L[] = {{"DRIVE", SYN_LY_DRIVE}, {"CHORUS", SYN_LY_CHORUS}, {"DELAY", SYN_LY_DELAY},
                                                             {"PHASER", SYN_LY_PHASER}, {"PAN", SYN_LY_PAN}, {"WEAR", SYN_LY_WEAR}, {"CRUSH", SYN_LY_CRUSH},
                                                             {"CRACKLE", SYN_LY_CRACKLE}, {"WOBBLE", SYN_LY_WOBBLE}, {"DOWNS", SYN_LY_DOWNS}};
    if (!strcmp(name, "REV")) {
        syn_send_pre[k] = (int16_t)clamp(syn_send_pre[k] + d, 0, 127);
        syn_send[k] = (uint8_t)clamp(syn_send_pre[k] + syn_send_add[k], 0, 127);
        return;
    }
    for (i = 0; i < SYN_NLAYERS; i++)
        f[i] = ly_floor[k][i];
    for (i = 0; i < sizeof L / sizeof L[0]; i++)
        if (!strcmp(name, L[i].n))
            f[L[i].id] = f[L[i].id] + (float)d * (1.0f / 127.0f) < 0.0f ? 0.0f : f[L[i].id] + (float)d * (1.0f / 127.0f) > 1.0f ? 1.0f : f[L[i].id] + (float)d * (1.0f / 127.0f);
    lay_floor(k, f);
}

/* ------------------------------------------------------------ the sound assistant (ASSIST page, 2026-12-05) ---
 * A word ("BRIGHT", "FAT", ..) is a mix of axes; each axis has, for an engine, a list of moves (assist_tab.h, from tools/assistant:
 * tools/gen_assist.py). A move adds to a parameter (kept in lo..hi), sets an enum, or moves a layer's floor / the reverb send. A word has
 * a POSITION -10..+10 on a part (as_pos, kept per part and word; 0 = as the preset was): a step moves each parameter a tenth of its
 * range (times the word's weight for that axis, its sign from the move, flipped for a negative step), so +10 / -10 are where the
 * parameters stop. K3 sets a position LIVE: the steps from the committed position are applied (and logged: as_log), and turning K3 again
 * puts the logged values back first, so a preview never piles up. OCT+, another part or leaving the page commits (the position is
 * kept, the log dropped); OCT- puts the committed sound back. A new sound on the part (synth_edit_forget) resets its
 * positions. A parameter move is an edit (kept over the preset, saved with the section); a layer move is live (the next sound drops it). */
#include "assist_tab.h"
#define AS_MAXLOG 96u
static uint8_t as_gated;                                  /* the last as_run stopped at a primary move's limit (the preset already has as much of the word as it can) */
static struct { uint8_t n, part, on, rdy; uint16_t id[AS_MAXLOG]; int32_t old[AS_MAXLOG]; } as_log;   /* the preview: on = pending on this part */
static int8_t as_tq[AS_NWORD];                           /* while pending: the position each word is heard at (the list: several words at once) */
static int8_t as_pos[NTRK][AS_NWORD];                    /* the committed position of each word on each part */
#define ASLOG_LAYER 0x8000u              /* a log id: a layer (ASL_* in the low bits), else a parameter */
#define ASLOG_WAS 0x4000u                /* .. a parameter that was an edit already */
static const uint8_t AS_LY[ASL_N] = {SYN_LY_DRIVE, SYN_LY_CHORUS, SYN_LY_DELAY, SYN_LY_PHASER, SYN_LY_PAN, 0, SYN_LY_WEAR, SYN_LY_CRUSH,
                                      SYN_LY_CRACKLE, SYN_LY_WOBBLE, SYN_LY_DOWNS, 0};
static const char *const AS_LN[ASL_N] = {"DRIVE", "CHORUS", "DELAY", "PHASER", "PAN", "REVERB", "WEAR", "CRUSH", "CRACKLE", "WOBBLE", "DOWNSMPL", "VOLUME"};

__attribute__((minsize)) uint32_t synth_assist_nwords(uint32_t ax)
{
    uint32_t i, n = 0;
    for (i = 0; i < AS_NWORD; i++)
        n += AS_WORDS[i].ax == ax;
    return n;
}
const char *synth_assist_axis(uint32_t ax) { return AS_AXN[ax % AS_NAX]; }
const char *synth_assist_adesc(uint32_t ax) { return AS_AXD[ax % AS_NAX]; }
uint32_t synth_assist_naxes(void) { return AS_NAX; }
__attribute__((minsize)) uint32_t synth_assist_word(uint32_t ax, uint32_t i)       /* the i-th word of axis ax: its index */
{
    uint32_t j, n = 0;
    for (j = 0; j < AS_NWORD; j++)
        if (AS_WORDS[j].ax == ax && n++ == i)
            return j;
    return 0;
}
const char *synth_assist_wname(uint32_t w) { return AS_WORDS[w % AS_NWORD].name; }
const char *synth_assist_wdesc(uint32_t w) { return AS_WORDS[w % AS_NWORD].desc; }
const char *synth_assist_wodesc(uint32_t w) { return AS_WORDS[w % AS_NWORD].odesc; }   /* what LESS of it does */
const char *synth_assist_wcomp(uint32_t w) { return AS_WORDS[w % AS_NWORD].comp; }   /* "FATTER", "MORE OPEN" */

__attribute__((minsize)) static void as_num(char *t, int32_t v)                    /* append " +12" */
{
    char d[8];
    uint32_t n = 0, u = (uint32_t)(v < 0 ? -v : v);
    while (*t)
        t++;
    *t++ = ' ';
    *t++ = v < 0 ? '-' : '+';
    do
        d[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) != 0u && n < 7u);
    while (n)
        *t++ = d[--n];
    *t = 0;
}
__attribute__((minsize)) static void as_cat(char *t, const char *s, uint32_t max)
{
    uint32_t n = 0;
    while (t[n])
        n++;
    while (*s && n + 1u < max)
        t[n++] = *s++;
    t[n] = 0;
}

/* a position as steps: curved (x^1.25), so +5 is under half of +10's effect (the user, 2026-12-06: 5 and 10 sounded alike) */
__attribute__((minsize)) static float as_curve(int32_t q)
{
    const float x = (float)(q < 0 ? -q : q) * 0.1f, v = 10.0f * x * fm_sqrtf(fm_sqrtf(x));
    return q < 0 ? -v : v;
}
/* word w on track k moved n steps (signed): apply (1) or a dry run (0: lines, up to maxn of 16 characters). Returns the number of changes */
__attribute__((minsize)) static uint32_t as_run(uint32_t k, uint32_t w, float n_steps, uint32_t apply, char (*lines)[16], uint32_t maxn)
{
    const as_word_t *wd = &AS_WORDS[w % AS_NWORD];
    const uint32_t ei = eng_idx(trk[k].eng_req);          /* (eng_req is the engine's own number, ENGI_*) */
    float f[SYN_NLAYERS];
    uint32_t i, j, n = 0, fdirty = 0;
    as_gated = 0;
    for (i = 0; i < SYN_NLAYERS; i++)
        f[i] = ly_floor[k][i];
    for (i = 0; i < wd->nmix; i++) {
        uint32_t np = 0, nl = 0;                      /* the axis's primary moves met in this direction, and how many are at their limit */
        const as_move_t *m = &AS_MOVES[AS_GEN[wd->mx[i]][0]];
        uint32_t nm = AS_GEN[wd->mx[i]][1];
        const float sgn = (float)wd->mw[i] * n_steps;      /* the step count, signed by the word's weight (tenths) */
        for (j = 0; j < AS_NENG; j++)
            if (AS_ENG[j].ax == wd->mx[i] && AS_ENG[j].eng == ei) {
                m = &AS_MOVES[AS_ENG[j].at];
                nm = AS_ENG[j].n;
            }
        for (j = 0; j < nm; j++, m++) {
            int32_t was, now;
            uint32_t lim = 0, mid = m->id;            /* this move wanted to go further and its limit stopped it; mid: the parameter (a slot-aware move's found one) */
            const char *label;
            if (((m->fl & ASF_POSONLY) && sgn < 0.0f) || ((m->fl & ASF_NEGONLY) && sgn > 0.0f))
                continue;
            if (!(m->fl & ASF_PRIMARY) && np && nl == np) {   /* every primary of the axis is at its limit: the preset already has as much of the word as it can; nothing else is pushed */
                as_gated = 1;
                break;
            }
            if ((m->fl & ASF_SLOT) && ((mid = alloy_target(&trk[k], m->id)) == 0xFFFFu))
                continue;                             /* (ALLOY: what the move names is not in the patch) */
            np += (m->fl & ASF_PRIMARY) != 0;
            if (m->fl & ASF_LAYER) {
                const float d = (float)m->d * (1.0f / 1600.0f) * sgn;     /* a step: a tenth of the floor's range, times the weight and the move's scale (d = 16 k) */
                if (m->id == ASL_GAIN) {                  /* the part's volume: a move of 1.0 is 6 dB (the weights make +10 reach it) */
                    was = (int32_t)synth_trim_get(k);
                    now = clamp((int32_t)((float)was * fm_exp2f(d) + 0.5f), 512, was > 16384 ? (int32_t)was * 4 : 16384);   /* (a quiet preset's trim past 16384 may rise a little: the same steps) */
                    if (apply && now != was && as_log.n < AS_MAXLOG) {
                        as_log.id[as_log.n] = ASLOG_LAYER | ASL_GAIN;
                        as_log.old[as_log.n++] = was;                  /* (the trim is up to 2^20: not int16) */
                        synth_trim_set(k, (uint32_t)now);
                    }
                    if (now != was) {                      /* (shown in dB) */
                        const int32_t db = (int32_t)((now > was ? 1.0f : -1.0f) * 6.0206f * (d < 0.0f ? -d : d) + (now > was ? 0.5f : -0.5f));
                        was = 0;
                        now = db;
                    }
                } else if (m->id == ASL_REV) {
                    was = syn_send_pre[k];
                    now = clamp(was + (int32_t)(d * 127.0f + (d < 0.0f ? -0.5f : 0.5f)), 0, 127);
                    if (apply && now != was && as_log.n < AS_MAXLOG) {
                        as_log.id[as_log.n] = ASLOG_LAYER | ASL_REV;
                        as_log.old[as_log.n++] = (int16_t)was;
                        syn_send_pre[k] = (int16_t)now;
                        syn_send[k] = (uint8_t)clamp(now + syn_send_add[k], 0, 127);
                    }
                } else {
                    const uint32_t l = AS_LY[m->id % ASL_N];
                    float g = f[l] + d;
                    g = g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g;
                    lim = g == f[l] && (d < 0.0f ? -d : d) * 127.0f >= 0.5f;
                    was = (int32_t)(f[l] * 127.0f + 0.5f);
                    now = (int32_t)(g * 127.0f + 0.5f);
                    if (apply && g != f[l] && as_log.n < AS_MAXLOG) {
                        as_log.id[as_log.n] = (uint16_t)(ASLOG_LAYER | m->id);
                        as_log.old[as_log.n++] = (int16_t)(f[l] * 1000.0f);
                    }
                    f[l] = g;
                    fdirty |= g != ly_floor[k][l];
                }
                label = AS_LN[m->id % ASL_N];
            } else {
                const param_desc_t *d = track_desc_ix(&trk[k], mid);
                float v;
                was = ed_get(k, mid);
                if (m->fl & ASF_FILT) {                  /* the part's filter turned to HP / BP (lo: the type for a negative direction, hi: positive) */
                    const float an = sgn < 0.0f ? -sgn : sgn;      /* only a filter not in use: LP and open (a preset's own filter stays as it is) */
                    const int32_t cut0 = ed_get(k, P_FCUT), ty8 = (int32_t)(sgn > 0.0f ? m->hi : m->lo), ty = ty8 & 3;   /* (the type in the low 2 bits, the cutoff's ramp in the rest: 0.05 a step, 0 = 0.4) */
                    if (an < (m->engage ? (float)m->engage : 30.0f) || ed_get(k, P_FTYPE) != FT_LP || cut0 < 120 || ty == FT_LP)
                        continue;
                    {   /* the cutoff starts at d and rises 0.4 a weighted step past the engage point (a low cut that climbs / a band that narrows) */
                        const int32_t c = clamp((int32_t)((float)m->d + (an - (m->engage ? (float)m->engage : 30.0f)) * ((ty8 >> 2) ? (float)(ty8 >> 2) * 0.05f : 0.4f)), 0, 127);
                        if (apply && as_log.n + 2u <= AS_MAXLOG) {
                            as_log.id[as_log.n] = (uint16_t)(P_FCUT | ((ed_touch[k][P_FCUT >> 5] >> (P_FCUT & 31u) & 1u) ? ASLOG_WAS : 0u));
                            as_log.old[as_log.n++] = (int16_t)cut0;
                            as_log.id[as_log.n] = (uint16_t)(P_FTYPE | ((ed_touch[k][P_FTYPE >> 5] >> (P_FTYPE & 31u) & 1u) ? ASLOG_WAS : 0u));
                            as_log.old[as_log.n++] = (int16_t)FT_LP;
                            ed_put(k, P_FCUT, c);
                            ed_mark(k, P_FCUT, 1);
                            ed_put(k, P_FTYPE, ty);
                            ed_mark(k, P_FTYPE, 1);
                        }
                    }
                    was = (int32_t)FT_LP;
                    now = ty;
                    label = d->label;
                    if (!apply && lines && n < maxn) {
                        lines[n][0] = 0;
                        as_cat(lines[n], label, 10u);
                        as_num(lines[n], now - was);
                    }
                    n++;
                    continue;
                }
                if (m->fl & ASF_ENUM) {
                    if ((sgn < 0.0f ? -sgn : sgn) < (m->engage ? (float)m->engage : 30.0f))   /* (engage: the weighted step count it switches at, 30 if 0) */
                        continue;
                    v = (float)(sgn > 0.0f ? m->hi : m->lo);
                } else {
                    v = (float)was + (float)m->d * (1.0f / 1600.0f) * (float)(m->hi - m->lo) * sgn;   /* a step: a tenth of the range, times the move's scale (d = 16 k) */
                    {   /* the limits are where the move stops; a value already past one stays put (a limit never pushes it back) */
                        const float lo = (float)m->lo < (float)was ? (float)m->lo : (float)was, hi = (float)m->hi > (float)was ? (float)m->hi : (float)was;
                        lim = (v < lo || v > hi) && (float)was == (v < lo ? lo : hi);   /* (a value already at the limit it was heading for) */
                        v = v < lo ? lo : v > hi ? hi : v;
                    }
                    if ((m->fl & ASF_TOZERO) && (was * (int32_t)v < 0 || (was == 0 && sgn < 0.0f)))
                        v = 0.0f;
                    if (m->engage && sgn > 0.0f && v > (float)m->engage)
                        v = (float)m->engage;
                }
                now = (int32_t)(v < 0.0f ? v - 0.5f : v + 0.5f);
                label = d->label;
                if (apply && now != was && as_log.n < AS_MAXLOG) {
                    as_log.id[as_log.n] = (uint16_t)(mid | ((ed_touch[k][mid >> 5] >> (mid & 31u) & 1u) ? ASLOG_WAS : 0u));
                    as_log.old[as_log.n++] = (int16_t)was;
                    ed_put(k, mid, now);
                    ed_mark(k, mid, 1);
                }
            }
            if (lim && (m->fl & ASF_PRIMARY) && now == was)
                nl++;
            if (now == was)
                continue;
            if (!apply && lines && n < maxn) {
                lines[n][0] = 0;
                as_cat(lines[n], label, 10u);
                as_num(lines[n], now - was);
            }
            n++;
        }
    }
    if (apply && fdirty)
        lay_floor(k, f);
    return n;
}
__attribute__((minsize)) static void as_unlog(void)                                /* the logged values put back (the preview gone) */
{
    const uint32_t k = as_log.part % NTRK;
    float f[SYN_NLAYERS];
    uint32_t i, fdirty = 0;
    for (i = 0; i < SYN_NLAYERS; i++)
        f[i] = ly_floor[k][i];
    while (as_log.n) {
        const uint32_t id = as_log.id[--as_log.n];
        const int32_t old = as_log.old[as_log.n];
        if (id & ASLOG_LAYER) {
            if ((id & 0xFFu) == ASL_GAIN) {
                synth_trim_set(k, (uint32_t)old);
            } else if ((id & 0xFFu) == ASL_REV) {
                syn_send_pre[k] = (int16_t)old;
                syn_send[k] = (uint8_t)clamp(old + syn_send_add[k], 0, 127);
            } else {
                f[AS_LY[(id & 0xFFu) % ASL_N]] = (float)old * 0.001f;
                fdirty = 1;
            }
        } else {
            ed_put(k, id & 0x3FFFu, old);
            if (!(id & ASLOG_WAS))
                ed_mark(k, id & 0x3FFFu, 0);
        }
    }
    as_log.on = 0;
    if (fdirty)
        lay_floor(k, f);
}
uint32_t synth_assist_pending(void) { return as_log.on; }
__attribute__((minsize)) void synth_assist_revert(void)                            /* OCT-: the committed sound back */
{
    if (as_log.on)
        as_unlog();
}
/* how many curve steps word w can still move on part k in direction dir (+1 / -1) before every primary of every axis is at its limit
 * (the steps as_run counts: the knob's scale is 10 steps at +10). An axis with no primary that way has no end (AS_FAR) */
#define AS_FAR 1000.0f
__attribute__((minsize)) static float as_room(uint32_t k, uint32_t w, float dir)
{
    const as_word_t *wd = &AS_WORDS[w % AS_NWORD];
    const uint32_t ei = eng_idx(trk[k].eng_req);
    float word = 0.0f;
    uint32_t i, j;
    for (i = 0; i < wd->nmix; i++) {
        const as_move_t *m = &AS_MOVES[AS_GEN[wd->mx[i]][0]];
        uint32_t nm = AS_GEN[wd->mx[i]][1];
        const float sg = (float)wd->mw[i] * dir;               /* the axis's direction for this word's direction */
        float axis = -1.0f;
        for (j = 0; j < AS_NENG; j++)
            if (AS_ENG[j].ax == wd->mx[i] && AS_ENG[j].eng == ei) {
                m = &AS_MOVES[AS_ENG[j].at];
                nm = AS_ENG[j].n;
            }
        for (j = 0; j < nm; j++, m++) {
            float per, rem, steps;
            uint32_t mid = m->id;
            if (!(m->fl & ASF_PRIMARY) || ((m->fl & ASF_POSONLY) && sg < 0.0f) || ((m->fl & ASF_NEGONLY) && sg > 0.0f))
                continue;
            if ((m->fl & ASF_SLOT) && (mid = alloy_target(&trk[k], m->id)) == 0xFFFFu)
                continue;
            if (m->fl & ASF_LAYER) {
                const float f = ly_floor[k][AS_LY[m->id % ASL_N]];
                per = (float)m->d * (1.0f / 1600.0f) * sg;
                rem = per > 0.0f ? 1.0f - f : f;
            } else {
                const float was = (float)ed_get(k, mid), lo = (float)m->lo < was ? (float)m->lo : was, hi = (float)m->hi > was ? (float)m->hi : was;
                per = (float)m->d * (1.0f / 1600.0f) * (float)(m->hi - m->lo) * sg;
                rem = per > 0.0f ? hi - was : was - lo;
            }
            per = per < 0.0f ? -per : per;
            steps = per > 0.0f ? rem / per : AS_FAR;
            axis = steps > axis ? steps : axis;
        }
        axis = axis < 0.0f ? AS_FAR : axis;                    /* (no primary: not bounded) */
        word = axis > word ? axis : word;
    }
    return word;
}
/* each word rests where the preset really is on its scale: the knob's top is as many steps above the rest as the primaries can still
 * move up (and the bottom as many below), so a drive at 70 % of its range rests near +8, not at 0 with +10 to go; a word with room for
 * a full knob both ways rests at 0. Read once per sound, from the preset's own values (no preview pending on the part) */
__attribute__((minsize)) static void as_standing(uint32_t k)
{
    uint32_t w;
    if ((as_log.rdy >> k & 1u) || (as_log.on && as_log.part == k))
        return;
    as_log.rdy |= (uint8_t)(1u << k);
    for (w = 0; w < AS_NWORD; w++) {
        const float up = as_room(k, w, 1.0f), dn = as_room(k, w, -1.0f), top = as_curve(10);
        float x = 0.0f, best = 1e9f;
        int32_t q, r = 0;
        if (up < top)
            x = top - up;
        else if (dn < top)
            x = dn - top;
        for (q = -10; q <= 10; q++) {                          /* (the nearest whole position on the knob's curve) */
            const float e = as_curve(q) - x, a = e < 0.0f ? -e : e;
            if (a < best)
                best = a, r = q;
        }
        as_pos[k][w] = (int8_t)r;
    }
}
__attribute__((minsize)) int32_t synth_assist_q(uint32_t part, uint32_t w)         /* the position K3 shows: the pending one, else the committed */
{
    part %= NTRK;
    w %= AS_NWORD;
    as_standing(part);
    return as_log.on && as_log.part == part ? as_tq[w] : as_pos[part][w];
}
/* word w on part to position q (-10..+10), live: the committed positions are the base and every pending word is applied on it again
 * (each from its committed step), so turning again never piles up and several words can be pending at once. Returns the changes */
__attribute__((minsize)) uint32_t synth_assist_set(uint32_t part, uint32_t w, int32_t q)
{
    uint32_t i, n = 0, any = 0;
    part %= NTRK;
    w %= AS_NWORD;
    q = clamp(q, -10, 10);
    if (as_log.on && as_log.part != part)
        synth_assist_commit(as_log.part);
    as_standing(part);
    if (as_log.on)
        as_unlog();
    else
        memcpy(as_tq, as_pos[part], sizeof as_tq);
    as_tq[w] = (int8_t)q;
    as_log.part = (uint8_t)part;
    for (i = 0; i < AS_NWORD; i++)
        if (as_tq[i] != as_pos[part][i]) {
            n += as_run(part, i, as_curve(as_tq[i]) - as_curve(as_pos[part][i]), 1, 0, 0);
            any = 1;
        }
    as_log.on = (uint8_t)any;
    return n;
}
__attribute__((minsize)) void synth_assist_commit(uint32_t part)                   /* OCT+: every pending word's position is kept */
{
    part %= NTRK;
    if (as_log.on && as_log.part == part) {
        memcpy(as_pos[part], as_tq, sizeof as_tq);
        as_log.n = 0;
        as_log.on = 0;
    }
}
__attribute__((minsize)) void synth_assist_settle(uint32_t part, uint32_t on_page)   /* each frame: a preview not of this part on this page is kept (the user, 2026-12-22) */
{
    if (as_log.on && (!on_page || as_log.part != part % NTRK))
        synth_assist_commit(as_log.part);
}
/* the pending preview's changes as "CONTROL +N" (what the preview did, from the log; up to maxn lines of 16 characters) */
__attribute__((minsize)) uint32_t synth_assist_changes(char (*lines)[16], uint32_t maxn)
{
    const uint32_t k = as_log.part % NTRK;
    uint32_t i, n = 0;
    for (i = 0; as_log.on && i < as_log.n; i++) {
        const uint32_t id = as_log.id[i];
        const char *label;
        int32_t was = as_log.old[i], now;
        if (id & ASLOG_LAYER) {
            if ((id & 0xFFu) == ASL_GAIN) {
                int32_t g = (int32_t)synth_trim_get(k);
                now = 0;
                if (g != was) {                           /* the volume change in dB: 1 dB steps of 0.891 */
                    uint32_t c;
                    int32_t x = was, up = g > was;
                    for (c = 0; c < 24u && (up ? x < g : x > g); c++)
                        x = up ? (int32_t)((float)x * 1.1220f + 0.5f) : (int32_t)((float)x * 0.8913f);
                    now = up ? (int32_t)c : -(int32_t)c;
                }
                was = 0;
            } else if ((id & 0xFFu) == ASL_REV) {
                now = syn_send_pre[k];
            } else {
                was = (int32_t)((float)was * 0.127f + 0.5f);
                now = (int32_t)(ly_floor[k][AS_LY[(id & 0xFFu) % ASL_N]] * 127.0f + 0.5f);
            }
            label = AS_LN[(id & 0xFFu) % ASL_N];
        } else {
            now = ed_get(k, id & 0x3FFFu);
            label = track_desc_ix(&trk[k], id & 0x3FFFu)->label;
        }
        if (now != was && n < maxn) {
            lines[n][0] = 0;
            as_cat(lines[n], label, 10u);
            as_num(lines[n], now - was);
            n++;
        }
    }
    return n;
}
/* ---- the assist's layer moves, as a part's difference from the sound as it loaded (2026-12-08) ---- */
#define ED_LM0 0xF100u                                    /* a list entry's index for an assist layer move (ED_NID stays below 0xE000) */
_Static_assert(ASL_N == SYN_NLM, "SYN_NLM is the assist's layer words");
static float lm_fl0[NTRK][SYN_NLAYERS];                   /* the sound as it loaded: the floors, */
static uint32_t lm_trim0[NTRK];                           /* .. the volume trim, */
static int16_t lm_send0[NTRK];                            /* .. the reverb send (the preset's) */
__attribute__((minsize)) static void lm_base(uint32_t k)                           /* (synth_sound, after the preset's own are in) */
{
    uint32_t i;
    for (i = 0; i < SYN_NLAYERS; i++)
        lm_fl0[k][i] = ly_floor[k][i];
    lm_trim0[k] = syn_trim[k];
    lm_send0[k] = syn_send_pre[k];
}
__attribute__((minsize)) static float lm_log2(float x)                             /* x > 0, to about 1e-4 */
{
    union { float f; uint32_t u; } v;
    float m;
    int32_t e;
    v.f = x;
    e = (int32_t)(v.u >> 23 & 255u) - 127;
    v.u = (v.u & 0x7FFFFFu) | 0x3F800000u;
    m = v.f;
    return (float)e + (-1.7417939f + (2.8212026f + (-1.4699568f + (0.44717955f - 0.056570851f * m) * m) * m) * m);
}
static int8_t lm_i8(float x) { return (int8_t)clamp((int32_t)(x < 0.0f ? x - 0.5f : x + 0.5f), -127, 127); }
__attribute__((minsize)) void synth_lmoves_get(uint32_t part, int8_t *d)
{
    const uint32_t k = part % NTRK;
    uint32_t i;
    for (i = 0; i < ASL_N; i++) {
        if (i == ASL_GAIN)
            d[i] = lm_trim0[k] && syn_trim[k] ? lm_i8(32.0f * lm_log2((float)syn_trim[k] / (float)lm_trim0[k])) : 0;
        else if (i == ASL_REV)
            d[i] = (int8_t)clamp((int32_t)syn_send_pre[k] - lm_send0[k], -127, 127);
        else
            d[i] = lm_i8((ly_floor[k][AS_LY[i]] - lm_fl0[k][AS_LY[i]]) * 127.0f);
    }
}
__attribute__((minsize)) void synth_lmoves_set(uint32_t part, const int8_t *d)
{
    const uint32_t k = part % NTRK;
    float f[SYN_NLAYERS];
    uint32_t i;
    for (i = 0; i < SYN_NLAYERS; i++)
        f[i] = ly_floor[k][i];
    for (i = 0; i < ASL_N; i++) {
        if (i == ASL_GAIN) {
            const int32_t t = (int32_t)((float)lm_trim0[k] * fm_exp2f((float)d[i] * (1.0f / 32.0f)) + 0.5f);
            synth_trim_set(k, (uint32_t)clamp(t, d[i] ? 512 : 0, 1 << 20));
        } else if (i == ASL_REV) {
            syn_send_pre[k] = (int16_t)clamp((int32_t)lm_send0[k] + d[i], 0, 127);
            syn_send[k] = (uint8_t)clamp(syn_send_pre[k] + syn_send_add[k], 0, 127);
        } else {
            f[AS_LY[i]] = lm_fl0[k][AS_LY[i]] + (float)d[i] * (1.0f / 127.0f);
        }
    }
    lay_floor(k, f);
}

_Static_assert(AS_NWORD == SYN_NAW, "synth.h's SYN_NAW is the assist's word count");
__attribute__((minsize)) void synth_apos_get(uint32_t part, int8_t *p)
{
    part %= NTRK;
    as_standing(part);
    memcpy(p, as_pos[part], SYN_NAW);
}
__attribute__((minsize)) void synth_apos_set(uint32_t part, const int8_t *p)
{
    uint32_t i;
    part %= NTRK;
    if (as_log.on)
        as_unlog();
    as_log.rdy |= (uint8_t)(1u << part);                      /* (these are the standing ones now) */
    for (i = 0; i < SYN_NAW; i++)
        as_pos[part][i] = (int8_t)clamp(p[i], -10, 10);
}
__attribute__((minsize)) void synth_assist_forget(uint32_t part)                   /* a new sound on the part: its positions are zero, a preview of it is moot */
{
    part %= NTRK;
    memset(as_pos[part], 0, sizeof as_pos[part]);
    as_log.rdy &= (uint8_t)~(1u << part);
    if (as_log.on && as_log.part == part) {
        as_log.n = 0;
        as_log.on = 0;
    }
}

/* the host's script "pdump T": every settable parameter of part T (its index, label, min, max, value, and 1 for an enum): the sensitivity scan's list */
__attribute__((minsize)) uint32_t synth_host_pinfo(uint32_t part, uint32_t ix, const char **label, int32_t *mn, int32_t *mx, int32_t *cur, uint32_t *fmt)
{
    const uint32_t k = part % NTRK;
    const param_desc_t *d;
    if (ix >= MOT_NID || ed_hidden(ix))             /* (past P_COUNT: an engine's patch settings, FX_*) */
        return 0;
    d = track_desc_ix(&trk[k], ix);
    if (!d || !d->label || d->max <= d->min)
        return 0;
    *label = d->label;
    *mn = d->min;
    *mx = d->max;
    *cur = ed_get(k, ix);
    *fmt = d->fmt;
    return 1;
}

/* the host's script "epar T ID V": as "par", and the value is an edit too, so a section saved from the script keeps it (the test projects) */
__attribute__((minsize)) void synth_host_epar(uint32_t part, uint32_t id, int32_t v)
{
    uint32_t ix = id >= 0x1000u ? id - 0x1000u : IS_VF(id) ? ed_ix(id) : id;
    ed_put(part % NTRK, ix, v);
    ed_mark(part % NTRK, ed_cx(ix), 1);
}

/* the host's expect "modparams": MOD-PLAN Phase 0's check of the ids past P_E7 (P_NEW0..P_COUNT - 1) on part 0: a default is the
 * descriptor's (and the new settings reach a track by synth_init), each is an edit (a section list: pack, clear, unpack, SYN_EDIT_MAX
 * a go) that comes back as set, and the label is there. Returns the number of failures (0 = pass) */
int32_t synth_host_getp(uint32_t id) { return id < P_COUNT ? trk[0].p[id] : -1; }
__attribute__((minsize)) uint32_t synth_host_modparams(void)
{
    uint8_t buf[SYN_EDIT_BYTES];
    uint32_t bad = 0, ix, j, n;
    int16_t want[SYN_EDIT_MAX];
    for (ix = P_NEW0; ix < P_COUNT; ix++) {
        const param_desc_t *d = track_desc_ix(&trk[0], ed_id(ix));
        bad += !d->label || d->max <= d->min || trk[0].p[ix] != d->def || ed_kind(0, ix) != EK_PAR || ed_hidden(ix);
    }
    for (ix = P_NEW0; ix < P_COUNT; ix += SYN_EDIT_MAX) {
        n = P_COUNT - ix < SYN_EDIT_MAX ? P_COUNT - ix : SYN_EDIT_MAX;
        synth_edit_unpack(0, (const uint8_t[SYN_EDIT_BYTES]){0});
        for (j = 0; j < n; j++) {
            const param_desc_t *d = track_desc_ix(&trk[0], ed_id(ix + j));
            want[j] = d->max != d->def ? d->max : d->min;
            ed_put(0, ix + j, want[j]);
            ed_mark(0, ix + j, 1);
        }
        synth_edit_pack(0, buf);
        for (j = 0; j < n; j++) {                                 /* back to the defaults, no edits, then the list */
            trk[0].p[ix + j] = track_desc_ix(&trk[0], ix + j)->def;
            ed_mark(0, ix + j, 0);
        }
        synth_edit_unpack(0, buf);
        for (j = 0; j < n; j++)
            bad += trk[0].p[ix + j] != want[j] || !ed_is(0, ix + j);
        for (j = 0; j < n; j++) {                                 /* leave the part as it was */
            trk[0].p[ix + j] = track_desc_ix(&trk[0], ix + j)->def;
            ed_mark(0, ix + j, 0);
        }
    }
    return bad;
}

/* the host's expect "modsrc": MOD-PLAN Phase 2: what part 0's sources did since a script set slots 5 / 6 / 8 on LFO 2, ENV 2 and LFO 4
 * (bit 0 LFO 2 ran, 1 ENV 2 ran on a voice, 2 LFO 4 ran, 3 LFO 3 did not (no slot reads it), 4 ENV 3 did not) */
__attribute__((minsize)) uint32_t synth_host_modsrc(void)
{
    const track_t *t = &trk[0];
    uint32_t i, r = 0, e2 = 0, e3 = 0;
    for (i = 0; i < NVOICE; i++) {
        e2 |= t->v[i].ex[0].env != 0;
        e3 |= t->v[i].ex[1].env != 0;
    }
    return (t->lx[0].ph != 0) | e2 << 1 | (t->lx[2].ph != 0) << 2 | (t->lx[1].ph == 0) << 3 | (!e3) << 4 | r;
}

/* the host's expect "msv": part 0's step-sequence level now (0..127; the matrix source STEP) and "msclk": the transport's clock in 1/16s */
uint32_t synth_host_msv(void) { return (uint32_t)trk[0].ms_v >> 8; }
uint32_t synth_host_msclk(void) { return yh_six ? ms_clock / yh_six : 0u; }

/* the host's expect "curveN": MOD-PLAN Phase 3: part 0's drawn curve read at entry N & 63 of 64, N = shape * 64 + entry (0..255) */
uint32_t synth_host_curve(uint32_t n) { return (uint32_t)cv_at(&trk[0].p[P_CV((n >> 6) % 7u, 0)], (n & 63u) * 65535u / 63u) >> 7; }

/* the host's script "kit LANE FIELD V": the kit's lane LANE, field FIELD (PITCH PMOD DECAY NOISE COLOR WAVE PM.TYPE DRIVE LAYER FEEDBK SEND = 0..10) set to V
 * (the same edit the SOUND page makes; cymbal studies) */
__attribute__((minsize)) void synth_host_kit(uint32_t lane, uint32_t field, int32_t v)   /* (LANE 8..12: a slot past the lanes, its SEND (field 10) only) */
{
    if (lane == DV_NLANE + ED_NXS)                            /* (LANE 13: FIELD 0..4 the SOURCE of KICKS SNARES TOMS HATS PERC, 0 SYNTH 1 SAMPLE) */
        ed_kf_put(ED_KITSH + field % DXS_NG, v);
    else if (lane >= DV_NLANE && lane < DV_NLANE + ED_NXS)
        ed_kf_put(ED_KITX0 + lane - DV_NLANE, v);
    else
        ed_kf_put(ED_KIT0 + (lane % DV_NLANE) * ED_NKF + field % ED_NKF, v);
}

/* by an edit's index (an operator's byte: the track's patch) */
__attribute__((minsize)) static int32_t ed_vget(uint32_t k, uint32_t ix)
{
    switch (ed_kind(k, ix)) {
    case EK_OP: return fm6_patch[k][ed_opb(ix)];
    case EK_KIT: return ed_kf_get(ix);
    case EK_PAR: return ed_get(k, ed_id(ix));
    default: return 0;
    }
}
__attribute__((minsize)) static void ed_vput(uint32_t k, uint32_t ix, int32_t v)
{
    uint8_t p[FP_SIZE + 1u];
    uint32_t b, kd = ed_kind(k, ix);
    if (kd == EK_KIT) {
        ed_kf_put(ix, v);
        return;
    }
    if (kd == EK_PAR)
        ed_put(k, ed_id(ix), v);
    if (kd != EK_OP)
        return;
    b = ed_opb(ix);
    v = clamp(v, 0, (int32_t)fm6_max(b));
    if (fm6_patch[k][b] == (uint8_t)v)
        return;
    memcpy(p, fm6_patch[k], FP_SIZE);
    p[b] = (uint8_t)v;
    fm6_trim_keep[k] = 1;                                         /* (Yehnah's fop_write: an edit keeps the trim) */
    fm6_set_patch(k, p);
}
static int ed_live(uint32_t k, uint32_t ix) { return ed_kind(k, ix) != EK_NONE; }
__attribute__((minsize)) static uint32_t ed_sel(uint32_t ix)                           /* a choice's value */
{
    return ix == ED_SELOP ? ed_op : ix == ED_SELSTG ? ed_stg : ed_lane;
}

__attribute__((minsize)) int32_t synth_edit_value(uint32_t part, uint32_t ix)
{
    if (ED_SEL(ix))
        return (int32_t)ed_sel(ix);
    if (ed_kind(part % NTRK, ix) == EK_KIT)
        return ed_kf_get(ix);
    return ed_live(part % NTRK, ix) ? ed_vget(part % NTRK, ix) : 0;
}
__attribute__((minsize)) float synth_edit_norm(uint32_t part, uint32_t ix)
{
    const param_desc_t *d;
    if (ED_SEL(ix))
        return (float)ed_sel(ix) / (ix == ED_SELOP ? 5.0f : ix == ED_SELLANE ? (float)ed_maxlane() : 3.0f);
    if (!ed_live(part % NTRK, ix))
        return 0.0f;
    if (ed_kind(part % NTRK, ix) == EK_KIT)
        return (float)ed_kf_get(ix) / (float)ed_kf_max(ix);
    if (ed_kind(part % NTRK, ix) == EK_OP)
        return (float)ed_vget(part % NTRK, ix) / (float)fm6_max(ed_opb(ix));
    d = track_desc_ix(&trk[part % NTRK], ed_id(ix));
    return d->max > d->min ? (float)(ed_get(part % NTRK, ed_id(ix)) - d->min) / (float)(d->max - d->min) : 0.0f;
}

__attribute__((minsize)) void synth_edit_text(uint32_t part, uint32_t ix, char *buf)
{
    static const char *const STG[4] = {"ATK", "DEC", "SUS", "REL"};
    const char *unit;
    if (ED_SEL(ix)) {
        if (ix == ED_SELOP) {
            fmt_int(buf, ed_op + 1);
            str_cpy(buf + 1, "/6", 4);
        } else if (ix == ED_SELSTG) {
            str_cpy(buf, STG[ed_stg & 3u], 8);
        } else {
            str_cpy(buf, ED_LANE_N[(ed_lane > ed_maxlane() ? ed_maxlane() : ed_lane) % (8u + ED_NXS)], 8);
        }
        return;
    }
    if (!ed_live(part % NTRK, ix)) {
        buf[0] = 0;
        return;
    }
    if (ed_kind(part % NTRK, ix) == EK_KIT) {
        ed_kf_text(ix, buf);
        return;
    }
    if (ed_kind(part % NTRK, ix) == EK_OP) {                                            /* (Yehnah's fop_card) */
        static const char *const HZ[4] = {"1 HZ", "10 HZ", "100 HZ", "1000 HZ"};
        uint32_t f = (ix - ED_OP0) % ED_NOPF, b = ed_opb(ix), v = fm6_patch[part % NTRK][b];
        if (f == 11u && fm6_patch[part % NTRK][b - 1u])             /* RATIO, the operator FIXED (MODE: the byte before) */
            str_cpy(buf, HZ[v & 3u], 16);
        else if (f == 11u && !v)
            str_cpy(buf, "0.50", 16);
        else if (f == 10u)
            str_cpy(buf, v ? "FIXED" : "RATIO", 16);
        else if (f == 13u) {
            buf[0] = v > 7u ? '+' : 0;
            fmt_int(buf + (v > 7u), (int32_t)v - 7);
        } else
            fmt_int(buf, (int32_t)v);
        return;
    }
    param_format(track_desc_ix(&trk[part % NTRK], ed_id(ix)), ed_get(part % NTRK, ed_id(ix)), buf, &unit);
    if (unit && unit[0] && ed_len(buf) + ed_len(unit) < 15u)
        str_cpy(buf + ed_len(buf), unit, 8);
}

int synth_edit_touched(uint32_t part, uint32_t ix) { return ed_is(part % NTRK, ed_cx(ix)); }
__attribute__((minsize)) uint32_t synth_edit_count(uint32_t part)
{
    uint32_t i, n = 0, k = part % NTRK;
    for (i = 0; i < ED_W; i++)
        n += (uint32_t)__builtin_popcount(ed_touch[k][i]);
    return n;
}

/* the RANDOM page's summary under its cards (2026-12-16, the user): line 0 what the roll made (ALLOY: its chain; the others: their first knobs), line 1 its movement
 * (the matrix routes: source > destination amount), line 2 the arp and the keys' use (OCT+ a new roll, OCT- the one before) */
static void ed_cat(char *b, uint32_t n, const char *s)
{
    const uint32_t l = ed_len(b);
    if (l + 1u < n)
        str_cpy(b + l, s, n - l);
}
static void ed_catn(char *b, uint32_t n, int32_t v)
{
    char t[8];
    uint32_t i = 0, j;
    if (v < 0)
        ed_cat(b, n, "-"), v = -v;
    do
        t[i++] = (char)('0' + v % 10);
    while ((v /= 10) && i < 7u);
    for (j = 0; j < i; j++) {
        char c[2];
        c[0] = t[i - 1u - j], c[1] = 0;
        ed_cat(b, n, c);
    }
}
__attribute__((minsize)) void synth_edit_roll_text(uint32_t part, uint32_t line, char *b, uint32_t n)
{
    const track_t *t = &trk[part % NTRK];
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    const int al = eng_idx(t->eng_req) == ENGI_ALLOY;
    uint32_t i;
    b[0] = 0;
    if (line == 0u) {
        ed_cat(b, n, "ENGINE ");
        ed_cat(b, n, e->name);
        ed_cat(b, n, "  TYPE ");
        ed_cat(b, n, track_desc_ix(t, ed_ix(VF(FX_ALY)))->names[fmx_get(t->p, FX_ALY) % 9]);
        ed_cat(b, n, "  MOVE ");
        ed_cat(b, n, track_desc_ix(t, ed_ix(VF(FX_ALMV)))->names[fmx_get(t->p, FX_ALMV) % 10]);
    } else if (line == 1u) {
        if (!t->p[P_ALSD]) {
            ed_cat(b, n, "NO ROLL YET");
        } else if (al) {
            for (i = 0; i < 8u; i++) {
                const uint32_t m = (uint32_t)fmx_geta(t->p, FX_ALB + 7u * i + ALF_MOD);
                const char *const *nm = track_desc_ix(t, ed_ix(VF(FX_ALB + 7u * i + ALF_MOD)))->names;
                if (m && nm) {
                    if (b[0])
                        ed_cat(b, n, ">");
                    ed_cat(b, n, nm[m]);
                }
            }
        } else {
            if (eng_idx(t->eng_req) == ENGI_DRUM) {                    /* (a kit: its name, then the macros) */
                ed_cat(b, n, "KIT ");
                ed_cat(b, n, eng_pname(e, t->preset));
                return;
            }
            for (i = 0; i < 4u; i++) {
                const param_desc_t *d = &e->edit[i];
                const int32_t v = t->p[P_E0 + i];
                if (!d->label || !d->label[0])
                    continue;
                if (b[0])
                    ed_cat(b, n, " ");
                ed_cat(b, n, d->label);
                ed_cat(b, n, " ");
                if (d->fmt == F_ENUM && d->names)
                    ed_cat(b, n, d->names[v]);
                else
                    ed_catn(b, n, v);
            }
        }
    } else if (line == 2u) {
        const param_desc_t *ds = track_desc_ix(t, P_M1SRC), *dd = track_desc_ix(t, P_M1DST);
        uint32_t k, shown = 0;
        for (k = 0; k < 8u && shown < 3u; k++) {
            const uint32_t o = k < 4u ? P_M1SRC + 3u * k : P_M5SRC + 3u * (k - 4u);
            const int32_t s = t->p[o], d = t->p[o + 1u], a = t->p[o + 2u];
            if (!s || !d || !ds->names || !dd->names)
                continue;
            if (shown)
                ed_cat(b, n, "  ");
            ed_cat(b, n, ds->names[s]);
            ed_cat(b, n, ">");
            ed_cat(b, n, !al && d >= 12 && d < 20 && e->edit[d - 12].label ? e->edit[d - 12].label : dd->names[d]);
            ed_cat(b, n, " ");
            ed_catn(b, n, a);
            shown++;
        }
        if (!shown && eng_idx(t->eng_req) == ENGI_DRUM) {
            for (i = 0; i < 4u; i++) {
                ed_cat(b, n, i ? " " : "");
                ed_cat(b, n, e->edit[i].label);
                ed_cat(b, n, " ");
                ed_catn(b, n, t->p[P_E0 + i]);
            }
        } else if (!shown) {
            ed_cat(b, n, "NO MOVEMENT");
        }
    } else {
        int16_t a[8];
        const param_desc_t *dm = track_desc_ix(t, P_AMODE);
        synth_part_arp(part % NTRK, a);
        ed_cat(b, n, "ARP ");
        ed_cat(b, n, a[0] > 0 && dm->names ? dm->names[a[0]] : "OFF");
        ed_cat(b, n, "   OCT+ NEW   OCT- BACK");
    }
}
__attribute__((minsize)) int synth_edit_on_random(uint32_t part, uint32_t sec, uint32_t pg)
{
    return ed_same(synth_edit_page_name(part, sec, pg), "RANDOM");
}
/* RANDOM's ENGINE (play.c roll_new / roll_back): the card's value, the roll's settings and seeds kept across a change of instrument, the roll before */
__attribute__((minsize)) uint32_t synth_roll_type(uint32_t part)
{
    return (uint32_t)fmx_get(trk[part % NTRK].p, FX_ALY);
}
__attribute__((minsize)) uint32_t synth_roll_choice(uint32_t part)
{
    return (uint32_t)fmx_get(trk[part % NTRK].p, FX_ALEG);
}
__attribute__((minsize)) const char *synth_roll_name(uint32_t v)   /* an ENGINE card value's name: ANY THIS ALLOY .. */
{
    const param_desc_t *d = track_desc_ix(&trk[0], ed_ix(VF(FX_ALEG)));
    return d->names && v <= (uint32_t)d->max ? d->names[v] : "";
}
__attribute__((minsize)) void synth_roll_mark(uint32_t part, uint32_t inst)   /* the seeds now are the roll before the next one (of this instrument) */
{
    const uint32_t k = part % NTRK;
    const int16_t *p = trk[k].p;
    roll_prev[k].sd = (uint16_t)p[P_ALSD], roll_prev[k].sh = (uint16_t)p[P_ALSH];
    roll_prev[k].szv = (uint8_t)((uint32_t)p[P_ALSZ] & 15u | (uint32_t)fmx_get(p, FX_ALV) << 4);
    roll_prev[k].inst = (uint8_t)inst;
}
__attribute__((minsize)) int32_t synth_roll_prev(uint32_t part, uint32_t *inst)   /* the roll before: its second seed (-1: none), the instrument */
{
    const uint32_t k = part % NTRK;
    *inst = roll_prev[k].inst;
    return roll_prev[k].sd ? (int32_t)roll_prev[k].sh : -1;
}
__attribute__((minsize)) void synth_roll_save(uint32_t part, roll_snap_t *s)
{
    const int16_t *p = trk[part % NTRK].p;
    s->st = (uint32_t)fmx_get(p, FX_ALY) & 15u | (uint32_t)fmx_get(p, FX_ALMV) << 4 | (uint32_t)fmx_get(p, FX_ALMA) << 8 | (uint32_t)fmx_get(p, FX_ALEG) << 13 |
            (uint32_t)fmx_get(p, FX_ALMD) << 18 | (uint32_t)fmx_get(p, FX_ALWT) << 20;
    s->sd = (uint16_t)p[P_ALSD], s->sh = (uint16_t)p[P_ALSH], s->sz = (uint8_t)p[P_ALSZ], s->v = (uint8_t)fmx_get(p, FX_ALV);
}
__attribute__((minsize)) void synth_roll_load(uint32_t part, const roll_snap_t *s, int seeds)   /* the settings back (a new instrument took them to their defaults); the seeds too, and what they build */
{
    const uint32_t k = part % NTRK;
    int16_t *p = trk[k].p;
    fmx_set(p, FX_ALY, (int32_t)(s->st & 15u)), fmx_set(p, FX_ALMV, (int32_t)(s->st >> 4 & 15u)), fmx_set(p, FX_ALMA, (int32_t)(s->st >> 8 & 31u));
    fmx_set(p, FX_ALEG, (int32_t)(s->st >> 13 & 31u)), fmx_set(p, FX_ALMD, (int32_t)(s->st >> 18 & 3u)), fmx_set(p, FX_ALWT, (int32_t)(s->st >> 20 & 3u));
    if (!seeds)
        return;
    p[P_ALSZ] = s->sz;
    p[P_ALSH] = (int16_t)s->sh;
    fmx_set(p, FX_ALV, s->v);
    ed_put(k, P_ALSD, (int32_t)s->sd);                                /* (the seed put again: the sound and its arp built) */
    ed_mark(k, P_ALSD, 1);
    ed_mark(k, P_ALSZ, 1);
    ed_mark(k, P_ALSH, 1);
    ed_mark(k, P_AL24, 1);
    ed_mark(k, P_AL25, 1);
}
__attribute__((minsize)) uint32_t synth_roll_sh(uint32_t part)
{
    return (uint32_t)trk[part % NTRK].p[P_ALSH];
}
__attribute__((minsize)) int synth_edit_unroll(uint32_t part)   /* the roll before this one back (1), or nothing to go back to (0) */
{
    const uint32_t k = part % NTRK;
    track_t *t = &trk[k];
    if (!alloy_roll_ok(eng_idx(t->eng_req)) || !roll_prev[k].sd)
        return 0;
    t->p[P_ALSD] = (int16_t)roll_prev[k].sd;
    t->p[P_ALSH] = (int16_t)roll_prev[k].sh;
    t->p[P_ALSZ] = (int16_t)(roll_prev[k].szv & 15u);
    fmx_set(t->p, FX_ALV, roll_prev[k].szv >> 4);
    roll_prev[k].sd = 0;
    ed_put(k, P_ALSD, t->p[P_ALSD]);                                  /* (the seed put again: the sound and its arp built) */
    ed_mark(k, P_ALSD, 1);                                            /* (edits, as a roll's: they bring it back from a save; a change of instrument had dropped them) */
    ed_mark(k, P_ALSZ, 1);
    ed_mark(k, P_ALSH, 1);
    ed_mark(k, P_AL24, 1);
    ed_mark(k, P_AL25, 1);
    return 1;
}
__attribute__((minsize)) int synth_edit_roll(uint32_t part)
{
    const uint32_t k = part % NTRK;
    if (!alloy_roll_ok(eng_idx(trk[k].eng_req)))
        return 0;
    ed_put(k, P_COUNT + FX_ALR, 0);
    return 1;
}
__attribute__((minsize)) int synth_edit_turn(uint32_t part, uint32_t ix, int32_t e, int fast)
{
    const uint32_t k = part % NTRK;
    const param_desc_t *d;
    uint32_t id, guard;
    int32_t was, v;
    if (ED_SEL(ix)) {
        uint8_t *c = ix == ED_SELOP ? &ed_op : ix == ED_SELSTG ? &ed_stg : &ed_lane;
        v = clamp((int32_t)*c + (e > 0 ? 1 : -1), 0, ix == ED_SELOP ? 5 : ix == ED_SELLANE ? (int32_t)ed_maxlane() : 3);
        if (v == *c)
            return 0;
        *c = (uint8_t)v;
        return 1;
    }
    if (!ed_live(k, ix) || !e)
        return 0;
    if (ed_kind(k, ix) == EK_KIT) {                               /* (Yehnah's dx_knob: a view of the kit's byte) */
        int32_t max = ed_kf_max(ix);
        if (!ed_is(k, ix) && synth_edit_count(k) >= SYN_EDIT_MAX)
            return -1;
        was = ed_kf_get(ix);
        v = clamp(was + (fast && max > 40 ? e * 4 : e), 0, max);
        if (v == was)
            return 0;
        ed_kf_put(ix, v);
        ed_mark(k, ix, 1);
        return 1;
    }
    if (ed_kind(k, ix) == EK_OP) {
        int32_t max = (int32_t)fm6_max(ed_opb(ix));
        if (!ed_is(k, ix) && synth_edit_count(k) >= SYN_EDIT_MAX)
            return -1;
        was = ed_vget(k, ix);
        v = clamp(was + (fast && max > 40 ? e * (max / 32) : e), 0, max);
        if (v == was)
            return 0;
        ed_vput(k, ix, v);
        ed_mark(k, ix, 1);
        return 1;
    }
    id = ed_id(ix);
    d = track_desc_ix(&trk[k], id);
    if (d->max <= d->min)
        return 0;
    if (!ed_is(k, ed_cx(ix)) && synth_edit_count(k) >= SYN_EDIT_MAX)
        return -1;
    was = ed_get(k, id);
    if (fast && !param_pick(d) && d->max - d->min > 40)           /* (turned fast: a wide range in bigger steps) */
        e *= (d->max - d->min) / 32;
    v = param_turn(d, was, e);
    for (guard = 0; ed_skip(&trk[k], id, v) && guard < 40u; guard++)        /* (past the targets and sources nothing feeds) */
        v = param_turn(d, v, e > 0 ? 1 : -1);
    if (v == was)
        return 0;
    ed_put(k, id, v);
    ed_mark(k, ed_cx(ix), 1);
    return 1;
}

__attribute__((minsize)) void synth_edit_forget(uint32_t part, uint32_t ix)
{
    const uint32_t k = part % NTRK;
    if (ix == SYN_EDIT_NONE) {
        memset(ed_touch[k], 0, sizeof ed_touch[k]);
        synth_assist_forget(k);
    } else if (ix < ED_NID)
        ed_mark(k, ed_cx(ix), 0);
}

/* (synth_sound) the edits taken before a preset goes in, then put back over it; a new engine: its own ones dropped */
__attribute__((minsize)) static uint32_t ed_keep(uint32_t k, uint16_t *ix, int16_t *v, int new_engine)
{
    uint32_t i, n = 0;
    for (i = 0; i < ED_NID && n < SYN_EDIT_MAX; i++) {
        if (!ed_is(k, i))
            continue;
        if (new_engine && ed_own(i)) {
            ed_mark(k, i, 0);
            continue;
        }
        ix[n] = (uint16_t)i;
        v[n++] = (int16_t)ed_vget(k, i);
    }
    return n;
}
/* ops 0: the parameters (before the preset's patch goes in), 1: the operators' and the kit's bytes (after the patch
 * and the kit went in: fm6_track_loaded, dx_kit_load) */
__attribute__((minsize)) static void ed_restore(uint32_t k, const uint16_t *ix, const int16_t *v, uint32_t n, int ops)
{
    uint32_t i;
    for (i = 0; i < n && !ops; i++)                               /* (the VOICES and TYPE words go in before the seed that builds inside them) */
        if (ix[i] == P_AL24 || ix[i] == P_AL25)
            ed_put(k, ix[i], v[i]);
    for (i = 0; i < n && !ops; i++)                               /* (ALLOY's RANDOM first: it fills the slots, the edits made after it go over them) */
        if (ix[i] == P_ALSD || ix[i] == P_ALSZ || ix[i] == P_ALSH)
            ed_put(k, ix[i], v[i]);
    for (i = 0; i < n; i++) {
        uint32_t kd = ed_kind(k, ix[i]);
        if (ix[i] == P_ALSD || ix[i] == P_ALSZ || ix[i] == P_ALSH)
            continue;
        if (kd == EK_NONE || (kd != EK_PAR) != !!ops)
            continue;
        if (ops)
            ed_vput(k, ix[i], v[i]);
        else
            ed_put(k, ed_id(ix[i]), param_fit(track_desc_ix(&trk[k], ed_id(ix[i])), v[i]));
    }
}

/* a section's list: [n] then n x (index low, index high, value low, value high) (2026-12-02: the index 16 bits) */
__attribute__((minsize)) void synth_edit_pack(uint32_t part, uint8_t *buf)
{
    const uint32_t k = part % NTRK;
    uint32_t i, n = 0;
    for (i = 0; i < ED_NID && n < SYN_EDIT_MAX; i++) {
        int32_t v;
        if (!ed_is(k, i))
            continue;
        v = ed_vget(k, i);
        buf[1u + 4u * n] = (uint8_t)(i & 255u);
        buf[2u + 4u * n] = (uint8_t)(i >> 8);
        buf[3u + 4u * n] = (uint8_t)(v & 255);
        buf[4u + 4u * n] = (uint8_t)((uint32_t)v >> 8);
        n++;
    }
    {                                                             /* (the assist's layer moves: an entry each, the ones not 0) */
        int8_t d[SYN_NLM];
        synth_lmoves_get(k, d);
        for (i = 0; i < SYN_NLM; i += 2u) {                       /* (two to an entry) */
            const uint32_t v = (uint32_t)(uint8_t)d[i] | (uint32_t)(uint8_t)d[i + 1u] << 8;
            if (!v)
                continue;
            buf[1u + 4u * n] = (uint8_t)((ED_LM0 + i / 2u) & 255u);
            buf[2u + 4u * n] = (uint8_t)((ED_LM0 + i / 2u) >> 8);
            buf[3u + 4u * n] = (uint8_t)(v & 255u);
            buf[4u + 4u * n] = (uint8_t)(v >> 8);
            n++;
        }
    }
    buf[0] = (uint8_t)n;
    for (i = 1u + 4u * n; i < SYN_EDIT_BYTES; i++)
        buf[i] = 0;
}
__attribute__((minsize)) void synth_edit_unpack(uint32_t part, const uint8_t *buf)
{
    const uint32_t k = part % NTRK;
    uint32_t i, n = buf[0] < SYN_EDIT_LIST ? buf[0] : SYN_EDIT_LIST;
    int8_t lm[SYN_NLM] = {0};
    memset(ed_touch[k], 0, sizeof ed_touch[k]);
    synth_assist_forget(k);
    for (i = 0; i < n; i++) {                                     /* (the VOICES and TYPE words before the seed, as ed_restore: without them a roll came back as another sound) */
        const uint32_t ix = buf[1u + 4u * i] | (uint32_t)buf[2u + 4u * i] << 8;
        if (ix == P_AL24 || ix == P_AL25)
            ed_put(k, ix, (int16_t)(buf[3u + 4u * i] | buf[4u + 4u * i] << 8));
    }
    for (i = 0; i < n; i++) {                                     /* (ALLOY's RANDOM first, as ed_restore) */
        const uint32_t ix = buf[1u + 4u * i] | (uint32_t)buf[2u + 4u * i] << 8;
        if (ix == P_ALSD || ix == P_ALSZ || ix == P_ALSH) {
            ed_put(k, ix, (int16_t)(buf[3u + 4u * i] | buf[4u + 4u * i] << 8));
            ed_mark(k, ix, 1);
        }
    }
    for (i = 0; i < n; i++) {
        uint32_t ix = buf[1u + 4u * i] | (uint32_t)buf[2u + 4u * i] << 8, id;
        if (ix == P_ALSD || ix == P_ALSZ || ix == P_ALSH)
            continue;
        int16_t v = (int16_t)(buf[3u + 4u * i] | buf[4u + 4u * i] << 8);
        if (ix >= ED_LM0 && ix < ED_LM0 + SYN_NLM / 2u) {         /* (two assist layer moves) */
            lm[2u * (ix - ED_LM0)] = (int8_t)(uint8_t)((uint16_t)v & 255u);
            lm[2u * (ix - ED_LM0) + 1u] = (int8_t)(uint8_t)((uint16_t)v >> 8);
            continue;
        }
        if (ed_kind(k, ix) == EK_NONE)
            continue;
        if (ed_kind(k, ix) != EK_PAR) {                           /* (FM6's operator, the kit's byte: after the patch) */
            ed_vput(k, ix, v);
            ed_mark(k, ix, 1);
            continue;
        }
        id = ed_id(ix);
        if (ed_hidden(id))
            continue;
        ed_put(k, id, param_fit(track_desc_ix(&trk[k], id), v));
        ed_mark(k, ix, 1);
    }
    synth_lmoves_set(k, lm);
}
__attribute__((minsize)) uint32_t synth_edit_sig(void)
{
    uint32_t h = 2166136261u, k, i;
    for (k = 0; k < NTRK; k++)
        for (i = 0; i < ED_NID; i++)
            if (ed_is(k, i))
                h = ((h ^ i) * 16777619u ^ (uint32_t)(uint16_t)ed_vget(k, i)) * 16777619u;
    return (h ^ ed_op ^ (uint32_t)ed_stg << 4 ^ (uint32_t)ed_lane << 8) * 16777619u;   /* (the
                                                         * choices: OP, STAGE, the kit's SOUND: what they show) */
}
