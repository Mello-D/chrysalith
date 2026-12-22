/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The panel, the key lights and the screen (docs/DESIGN.md §9.1): a section's button shows its page, pressed again the next one;
 * SELECT scrolls a page's settings; ALGO picks the track, PRESET its sound, everywhere; K1..K4 are the four settings shown. Part of app.c's unity build.
 *
 *   keys            the selected track: CHORDS Yehnah's HARP (F3..E4 the set's 12 chords; F4..G5's white keys the
 *                   plate; G#4 / A#4 an octave down / up and C#5 / D#5 a tone down / up while held; F#5 LATCH);
 *                   BASS and LEAD the current chord's notes (WHITE, LIGHT, GUIDE on SCALE); DRUMS chromatic (stand-in,
 *                   till the drum engine, step 4). A track's ROLE sets its keys
 *   SELECT          along the page's settings (EDIT ENV LFO GLO ARP ASSIST);      ALGO  the track (an armed REC switches off; REC layer FOLLOW: it
 *                   elsewhere the pages, round; ASSIST's words are
 *                   passed through on the way
 *   PRESET          the track's sound                      moves along)
 *   HOME            CRYSTAL  the lattice page: K1 GEM (nine; its two effects loaded)  K2 PATTERN (OFF, then ten x 3
 *                            rhythms)  K3 AGE  K4 IMPURITY (0: the preset; DESIGN.md §1.5)
 *                   PRESETS  K1 TYPE  K2 ENGINE  K3 LETTER  K4 SORT (DESIGN.md §9.4)
 *                   MIXER    the selected track's K1 LEVEL  K2 PAN  K3 MUTE (OFF, SOLO, MUTE)  K4 SPACE (its send)
 *                   TRACKS   the four patterns; K1 ROLE (a second DRUMS refused; a recorded track asks, then clears)
 *                            K2 MUTE  K3 LENGTH  K4 TEMPO (the project's)   (Yehnah's; TRACK gone, 2026-11-29)
 *   SEL (SCL)       SCALE    K1 SET  K2 ROOT  K3 KEYS  K4 BASE (the track's: BASS and LEAD)
 *   GLO             GLO      K1 TEMPO  K2 SWING  K3 CLICK  K4 COUNT-IN
 *                   SPACE    K1 SIZE  K2 TONE  K3 COLOUR (clean, tape, drive)  K4 MASTER
 *                   (a section's button again: its next page; the HOME button leaves; HOME again: HOME's next page)
 *   SAVE held       the track's sound into a new user preset (a RANDOM roll kept), from any page
 *   PLAY            start / stop             REC   arm / disarm the selected track; held, the REC layer:
 *                   F3 MODE  G3 TAP  A3 UNDO  B3 RESTART  C4 FOLLOW  D4 BLUETOOTH  E4 DEVICE; F4 G4
 *                   A4 B4 C5 the project's sections A..E (on the next bar; two or more in one hold: a quick chain), D5
 *                   LOOP / SONG (what PLAY plays), E5 SONG REC (the clears are SEQ held's). Every layer's keys are the
 *                   white keys from F3 up, in the order of its screen grid
 *   OCT- OCT+       the track's octave (both: 0); YES / NO when asked
 *   ARP             ARP      K1 MODE  K2 RATE  K3 OCTAVES  K4 GATE (the track's arp: the preset's, then yours)
 *                   FEEL     K1 SWING  K2 CHANCE  K3 HOLD  K4 ORDER
 *   SAVE            PROJECT  K1 PROJECT (1..4)  K2 SECT (A..E)  K3 LOAD / CLEAR / ERASE  K4 SAVE: turned to an
 *                            action, OCT+ does it (PLAY: the section alone, round and round)
 *                   ARRANGE  K1 PROJECT  K2 SECT  K3 TIMES (bars; below x1 on a row: delete it?)  K4 ROW (then END: K2
 *                            STOP x2 .. x8 LOOP); OCT+ inserts SECT x TIMES after the row; PLAY plays the song
 *                   TRIM     K1 TRACK  K2 PART  K3 CUT START  K4 CUT END (the bars the track sits out of the row)
 *                   (the music is a section's: power-on starts from the defaults; GLO MENU's settings save
 *                   themselves once stopped and left alone: song/song.c; DESIGN.md §4.1)
 *   FX held         K3 AGE's effect  K4 IMPURITY's, each from its own list (crystal.h CR_FX), on the CRYSTAL page only (the
 *                   other pages keep their own K3 K4); the cards show them while held; a tap nothing (DESIGN.md §1.5.4). SEQ's FILL plays while it is held
 *   EDIT ENV LFO    SOUND / ENV / LFO: the sound's own settings (synth.h synth_edit_*; DESIGN.md §9.1), a page a group (ALLOY's EDIT:
 *                   a page a slot first); SELECT scrolls the page's settings, K1..K4 the four shown; an edit (marked) is kept over the
 *                   preset (PRESET keeps it; another engine drops the engine's own), saved with the section
 *   HOME held       the HOME layer: F3 G3 A3 B3 reset K1..K4, C4 the page, D4 ALL (the track's edits and its
 *                   CRYSTAL knobs); on EDIT ENV LFO back to the preset's, on CRYSTAL to 0 (K1: the gem's own two
 *                   effects again). HOME acts on release
 *   SEQ             STEP     K1 STEP  K2 NOTE  K3 LENGTH  K4 MOVE (DRUMS: K2 LANE  K3 HIT  K4 ACCENT)
 *                   NOTE     K1 NOTE  K2 FLAG 1  K3 FLAG 2  K4 VELOCITY
 *                   SPICE    K1 NOTE  K2 TYPE  K3 its value  K4 which component (seqpg.c; DESIGN.md §4.2)
 *                   held, the clears: F3 CLR STEP  G3 CLR LANE  A3 CLR TRACK  B3 CLR ALL (asked) */

#define HOLD_MS 400u                     /* a button held this long: its layer */
static const uint8_t PLATE_K[SYN_NPLATE] = {12, 14, 16, 18, 19, 21, 23, 24, 26};   /* F4 .. G5's white keys */
#define K_OCTDN 13u                      /* F#4: the bend down (its range: CHORD, K2) */
#define K_OCTUP 15u                      /* G#4: the bend up */
#define K_VIB 17u                        /* A#4: VIBRATO while held (by the pressure, with PRESS BEND) */
#define K_TREM 20u                       /* C#5: TREMOLO while held */
#define K_DBL 22u                        /* D#5: the chord's notes an octave up as well, while held */
#define K_LATCH 25u                      /* F#5 */
static const uint16_t TR_RGB[NT] = {RGB(242, 120, 72), RGB(90, 160, 255), RGB(120, 230, 150), RGB(230, 200, 90)};
#define C_REC RGB(255, 70, 60)
#define C_GO RGB(90, 230, 120)

/* the REC layer's keys */
/* (the grid's cells in order on the white keys from the lowest: F3 G3 A3 B3 C4 D4 E4 F4 G4 A4 B4 C5 D5 E5 F5 G5) */
enum { L_MODE = 0, L_TAP = 2, L_UNDO = 4, L_RESTART = 6, L_FOLLOW = 7, L_BLE = 9, L_DEVICE = 11,
       L_SECA = 12, L_SECB = 14, L_SECC = 16, L_SECD = 18, L_SECE = 19, L_SONG = 21, L_SREC = 23 };
#define NLAYER 14u
static const uint8_t LAYER_K[NLAYER] = {L_MODE, L_TAP, L_UNDO, L_RESTART, L_FOLLOW, L_BLE, L_DEVICE,
                                        L_SECA, L_SECB, L_SECC, L_SECD, L_SECE, L_SONG, L_SREC};
static const char *const LAYER_N[NLAYER] = {"MODE", "TAP", "UNDO", "RESTART", "FOLLOW", "BLUETOOTH", "DEVICE",
                                            "PLAY A", "PLAY B", "PLAY C", "PLAY D", "PLAY E", "LOOP/SONG", "SONG REC"};
static const char *const LAYER_KEY[NLAYER] = {"F3", "G3", "A3", "B3", "C4", "D4", "E4", "F4", "G4", "A4",
                                              "B4", "C5", "D5", "E5"};
static const uint8_t SEC_K[APP_NSECT] = {L_SECA, L_SECB, L_SECC, L_SECD};   /* (the E key is no section: the pool gave the fifth up, 2026-12-15) */
#define LAYER_SEC0 7u                    /* (LAYER_K's first section key) */

/* the sections and their pages (SELECT walks them) */
enum { S_HOME, S_SCL, S_GLO, S_ARP, S_SONG, S_EDIT, S_ENV, S_LFO, S_SEQ, NSEC };
enum { ASK_CLEARALL = 1, ASK_ROLE, ASK_DELROW, ASK_ERASE, ASK_CLEARSEC, ASK_UREPLACE, ASK_UDELETE };
enum { P_CRYSTAL, P_PRESETS, P_TRACKS, P_MIXER, P_ASSIST, NHOME };   /* (the user, 2026-11-29: TRACK gone; this order; 2026-12-05 ASSIST) */
enum { P_PROJECT, P_ARRANGE, P_TRIM, NSONGP };
enum { P_STEP, P_NOTE, P_SPICE, P_IDEA, NSEQP };
static const uint8_t SEC_NP[NSEC] = {NHOME, 2, 1, 1, NSONGP, 1, 1, 1, NSEQP};   /* (ARP one page of rows, 2026-11-29) */
static const uint8_t SEC_BTN[NSEC] = {B_HOME, B_SEL, B_GLO, B_ARP, B_SAVE, B_EDIT, B_ENV, B_LFO, B_SEQ};
static const char *const PAGE_N[NSEC][NHOME] = {{"CRYSTAL", "PRESETS", "TRACKS", "MIXER", "ASSIST"}, {"SCALE", "CHORD"}, {"GLO"},
                                                 {"ARP"}, {"PROJECT", "ARRANGE", "TRIM"}, {"SOUND"}, {"ENV"},
                                                 {"LFO"}, {"STEP", "NOTE", "SPICE", "IDEA"}};
#define ED_SEC(s) ((s) >= S_EDIT && (s) <= S_LFO)        /* the sound's own pages (synth.h SYN_EP_*: S_EDIT + page) */
/* PROJECT's K3 and K4: the action OCT+ does */
enum { SA_OFF, SA_LOAD, SA_CLEAR, SA_ERASE, NSA3 };
enum { SA_SAVE = 1, NSA4 };
static const char *const PC_N[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

static struct {
    uint32_t keys, btn;                  /* held at the last input */
    uint8_t ktr[NKEYS], kn[NKEYS], knotes[NKEYS][6];   /* each key down: its track and the notes it sounded */
    uint32_t krec[NKEYS];                /* .. its recording handle */
    uint32_t layer_keys;                 /* keys pressed in the REC layer (silent; their release nothing) */
    int8_t latch_k;                      /* CHORDS: the latched chord's key, -1 none */
    uint8_t latch_on, latch_n, latch_notes[6];
    uint32_t latch_rec;
    uint32_t bends;                      /* the bend keys held */
    uint8_t pbend;                       /* GLO > PLAY: PRESS BEND on (the octave keys bend by how hard they are pressed; not saved) */
    uint8_t gl_n, gl_tr, gl_k, gl_notes[6];   /* CHORD GLIDE (HOLD): the chord left sounding for the next one to slide from (its track, its key, its notes) */
    uint8_t bsel, brng, gmode, gtime;     /* CHORD page: the notes the bend keys bend, their range, the glide (OFF LEGATO HOLD) and its time (not saved) */
    uint8_t kdn[NKEYS];                   /* the octave key: the notes added to the chord a key holds */
    int8_t lastck;                       /* .. the chord key struck last */
    uint32_t rec_t;                      /* REC went down (0: up) */
    uint8_t layer;                       /* REC held: its layer */
    uint32_t home_t;                     /* HOME went down (0: up): a tap on release, held the HOME layer */
    uint8_t hlayer;                      /* HOME held: its layer (the resets) */
    uint8_t as_c;                        /* ASSIST: the first lit word (SELECT scrolls it; the amounts live in edit.c: synth_assist_q) */
    uint8_t epg[SYN_NEP];                /* EDIT ENV LFO: the page (SELECT turns it) */
    int8_t eoff[SYN_NEP];                /* .. the first lit setting, from the start of the page on (SELECT scrolls) */
    uint8_t gl_c0, arp_c0;               /* GLO, ARP: the first lit setting of the section's one row */
    uint8_t gr_t[SYN_NEP + 2];           /* the page names: the first on screen (EDIT ENV LFO GLO ARP) */
    uint8_t sl_on, sl_r;                 /* ALLOY's EDIT: a slot's page shown, which */
    uint32_t save_t;                     /* SAVE went down (0: up): a tap on release, held the sound kept */
    uint8_t sec, page[NSEC];             /* the section (S_HOME ..) and each one's page */
    uint8_t touched;                     /* CRYSTAL: the knob last turned (its card lit a moment) */
    uint32_t touched_at;
    uint8_t ask;                         /* ASK_CLEARALL, ASK_ROLE asked: OCT+ yes, OCT- no */
    uint8_t pick;                        /* ASK_ROLE: the role asked for */
    uint8_t latch_tr;                    /* the latched chord's track */
    uint32_t taps[4], ntaps;             /* TAP: the last taps */
    uint32_t seen_now, seen_map, seen_pass;
    int32_t steps_seen[NT];
    uint8_t playing_seen, rec_seen, mode_seen;
    uint32_t cnt_seen[NT];
    uint8_t redraw;
    uint8_t sg_sect, sg_act3, sg_act4;   /* PROJECT: the section picked, K3's and K4's actions */
    uint8_t arr_sect, arr_bars, arr_row; /* ARRANGE: the next row's section and bars, the row on (n: END) */
    uint8_t trim_tr, trim_row;           /* TRIM: the track, the part (row) */
    uint8_t qc[8], nqc;                  /* the REC layer's sections tapped in this hold (a quick chain) */
} ui = {.latch_k = -1, .arr_bars = 4, .sl_on = 1};
/* the lattice page (view.c, included further down): shown; a part of it to redraw */
static int view_shown(void);
static void view_mark_head(void);

static void say_chord(uint32_t id)
{
    char n[24];
    synth_chord_name(id, set.root, n);
    app_say("CHORD", n);
}

static void say_set(void)
{
    char n[24];
    synth_chord_set_name(set.chord_set, n);
    app_say("SET", n);
}

static void say_track(void)
{
    app_say(ROLE_NAME[ROLE(set.sel)], synth_preset_name(INST(set.sel)->engine, set.preset[set.sel]));
}

/* ------------------------------------------------------------------------------------------ the keys --- */
static const char *const BSEL_N[9] = {"TOP", "LOW", "TOP+LOW", "SPREAD", "ALL", "3RD", "5TH", "COLOUR", "INNER"};
static const char *const BRNG_N[4] = {"2 ST", "FIFTH", "OCTAVE", "2 OCT"};
static const int16_t BRNG_C[4] = {200, 700, 1200, 2400};
static const char *const GMODE_N[3] = {"OFF", "LEGATO", "HOLD"};
static const char *const GTIME_N[4] = {"0.1 S", "0.3 S", "1 S", "3 S"};
static const uint16_t GTIME_MS[4] = {100, 300, 1000, 3000};
static int32_t bend_amt(uint32_t k, int32_t full)   /* a bend key's bend: PRESS BEND: by its pressure where the key has a sensor (F3 to C5; checked on the
                                                     * device 2026-12-21: C#5 and up read none) */
{
    if (!ui.pbend || !touch_sensed(k))
        return full;
    {                                                    /* squared, so the small bends have room (half the pressure, a quarter of the bend) */
        float x = (float)touch_pressure_firm(k) * (1.0f / 3900.0f);   /* (full from 3900 of 4095: a hard press peaked at 4042 and a squared 98.7% was short) */
        x = x > 1.0f ? 1.0f : x;
        return (int32_t)((float)full * x * x + 0.5f);
    }
}
static float wob(uint32_t hz_x10)                  /* a smooth wobble -1..1 at hz_x10 / 10 Hz */
{
    const uint32_t per = 10000u / hz_x10, t = plat_ms() % per;
    const float ph = (float)t / (float)per, tri = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
    return tri * (1.5f - 0.5f * tri * tri);
}
/* the bend keys, the vibrato and the tremolo into the sound, from the keys held now */
static void bend_apply(void)
{
    int32_t c = 0;
    float b, vib = 0.0f;
    const int32_t rng = BRNG_C[ui.brng & 3u];
    if (ui.bends >> K_OCTDN & 1u)
        c -= bend_amt(K_OCTDN, rng);
    if (ui.bends >> K_OCTUP & 1u)
        c += bend_amt(K_OCTUP, rng);
    if (ui.pbend) {                                   /* smoothed, and the output holds still until the pressure has moved 12 cents (a small wobble
                                                       * goes nowhere) */
        static float ps, hold;
        if (!(ui.bends & (1u << K_OCTDN | 1u << K_OCTUP))) {
            ps = hold = 0.0f;
        } else {
            const float f = (float)c;
            hold = f > hold + 12.0f ? f - 12.0f : f < hold - 12.0f ? f + 12.0f : hold;
            ps += (hold - ps) * 0.35f;
        }
        b = ps;
    } else {
        b = (float)c;
    }
    if (ui.bends >> K_VIB & 1u) {                     /* VIBRATO: about 5.5 Hz, up to 60 cents by the pressure (without PRESS BEND: 30) */
        float x = 0.5f;
        if (ui.pbend && touch_sensed(K_VIB)) {
            x = (float)touch_pressure_firm(K_VIB) * (1.0f / 3900.0f);
            x = 0.12f + 0.88f * (x > 1.0f ? 1.0f : x);
        }
        vib = 60.0f * x * wob(55u);
    }
    tune_bend[set.sel] = (ui.bsel == 4u ? b : 0.0f) + vib;   /* (ALL: the whole part; crystal_tick sends it, with the drift) */
    synth_bend_live(set.sel, ui.bsel, (int32_t)(b + (b < 0.0f ? -0.5f : 0.5f)));
    {                                                 /* TREMOLO: about 6 Hz, the level down by up to 60% */
        const float g = ui.bends >> K_TREM & 1u ? 1.0f - 0.3f * (1.0f + wob(60u)) : 1.0f;
        if (g != trem_g || trem_tr != set.sel) {
            const uint32_t was = trem_tr;
            trem_g = g;
            trem_tr = set.sel;
            if (was != set.sel)
                mix_apply(was);
            mix_apply(set.sel);
        }
    }
}
static uint32_t gl_at, gl_vel;                    /* GUITAR LATCH: the latched chord's next repeat (0 none), its velocity */
static void latch_release(void)
{
    gl_at = 0;
    if (ui.latch_k >= 0) {
        notes_off(ui.latch_tr, ui.latch_notes, ui.latch_n);
        seq_rec_off(ui.latch_rec);
    }
    ui.latch_k = -1;
    ui.latch_n = 0;
    synth_latched(ui.latch_tr, ui.latch_notes, 0);
    ui.latch_rec = 0;
}

static void chord_struck(uint32_t id)    /* the current chord, live: the bass and lead follow at once */
{
    cur_chord = map_chord = id;
    h_dirty = 1;
    ctl_apply_all();                              /* (the chord's tension: strain) */
    if (view_shown())                             /* (the lattice page: the chord's rows only) */
        view_mark_head();
    else
        ui.redraw = 1;
}

/* GUITAR: a chord key held strums again at the tempo, at the track's division (default 1/8; OFF: no repeat), in its mode
 * (ALT: up and down in turn); let go, it stops (a started strum finishes). gr_at: when the next is due (0: none) */
static uint32_t gr_at[NKEYS], gr_vel[NKEYS];
static uint32_t gr_iv(uint32_t tr)                  /* the repeat's step in ms, 0 none */
{
    return 5000u * GT_DIV_U[set.gtr[tr][GS_DIV] % GT_DIVS] / (set.tempo ? set.tempo : 90u);
}
static void guitar_repeat(uint32_t now)
{
    uint32_t k;
    if (gl_at) {                                      /* (the latched chord: as a held key) */
        uint32_t iv = ui.latch_k >= 0 && ROLE(ui.latch_tr) == CR_GUITAR ? gr_iv(ui.latch_tr) : 0;
        if (!iv)
            gl_at = 0;
        else if ((int32_t)(now - gl_at) >= 0) {
            guitar_strum(ui.latch_tr, ui.latch_notes, ui.latch_n, gl_vel, gt_step[ui.latch_tr]++);
            gl_at += iv;
            if ((int32_t)(now - gl_at) >= 0)
                gl_at = now + iv;
        }
    }
    for (k = 0; k < NKEYS; k++) {
        uint32_t iv;
        if (!gr_at[k])
            continue;
        if (!(ui.keys >> k & 1u) || !ui.kn[k] || ROLE(ui.ktr[k]) != CR_GUITAR || !(iv = gr_iv(ui.ktr[k]))) {
            gr_at[k] = 0;
            continue;
        }
        if ((int32_t)(now - gr_at[k]) < 0)
            continue;
        guitar_strum(ui.ktr[k], ui.knotes[k], ui.kn[k], gr_vel[k], gt_step[ui.ktr[k]]++);
        gr_at[k] += iv;
        if ((int32_t)(now - gr_at[k]) >= 0)               /* (far behind: not a burst) */
            gr_at[k] = now + iv;
    }
}

/* CHORD GLIDE (CHORD page, K3). HOLD: the chord let go stays sounding; the next chord key slides its notes (lowest to lowest, by rank) to the new
 * chord's, the ones left over let go or struck; the same key again lets it go. LEGATO: a chord key struck while another is held slides that
 * one's notes to its own (the one held then lets go of nothing). */
static void glide_stop(void)
{
    if (ui.gl_n)
        notes_off(ui.gl_tr, ui.gl_notes, ui.gl_n);
    ui.gl_n = 0;
}
static int glide_ok(uint32_t tr) { return ui.gmode && ROLE(tr) != CR_GUITAR && !ui.latch_on; }
static void glide_take(uint32_t k)                /* chord key k's notes, kept sounding */
{
    memcpy(ui.gl_notes, ui.knotes[k], 6);
    ui.gl_n = ui.kn[k];
    ui.gl_tr = ui.ktr[k];
    ui.gl_k = (uint8_t)k;
    ui.kn[k] = 0;
}
static int glide_from_held(uint32_t tr, uint32_t not_k)   /* LEGATO: another chord key held: its notes taken */
{
    uint32_t k, c;
    for (c = 0; c < SYN_CHORDS_A_SET; c++) {
        k = ((uint32_t)ui.lastck + c) % SYN_CHORDS_A_SET;
        if (k != not_k && (ui.keys >> k & 1u) && ui.kn[k] && ui.kn[k] <= 6u && ui.ktr[k] == tr) {
            glide_take(k);
            return 1;
        }
    }
    return 0;
}
static void glide_sort(uint8_t *a, uint32_t n)
{
    uint32_t i, j;
    for (i = 1; i < n; i++)
        for (j = i; j && a[j] < a[j - 1u]; j--) {
            const uint8_t x = a[j];
            a[j] = a[j - 1u];
            a[j - 1u] = x;
        }
}
static void glide_chord(uint32_t tr, uint32_t k, uint32_t id, uint32_t vel, uint32_t own)
{
    uint8_t nn[6], on[6];
    uint32_t n = chord_notes(tr, id, nn), m = ui.gl_n, i, c;
    memcpy(on, ui.gl_notes, 6);
    n = n > 6u ? 6u : n;
    glide_sort(nn, n);
    glide_sort(on, m);
    c = n < m ? n : m;
    for (i = 0; i < c; i++)
        synth_chord_glide(tr, on[i], nn[i], i == 0u);
    for (i = c; i < m; i++)
        notes_off(tr, &on[i], 1);
    for (i = c; i < n; i++)
        notes_on(tr, &nn[i], 1, vel);
    synth_bend_chord(tr, nn, n);
    if (own) {                                        /* (LEGATO: the key holds them now) */
        memcpy(ui.knotes[k], nn, 6);
        ui.kn[k] = (uint8_t)n;
        ui.ktr[k] = (uint8_t)tr;
        ui.lastck = (int8_t)k;
        ui.gl_n = 0;
    } else {
        memcpy(ui.gl_notes, nn, 6);
        ui.gl_n = (uint8_t)n;
        ui.gl_k = (uint8_t)k;
    }
    ui.krec[k] = seq_rec_on(tr, SQ_CHORD, id, vel);
}

/* the octave key (D#5): a chord's notes an octave up as well (as many as fit its six), the key's held ones now and the ones struck while it is */
static uint32_t dbl_add(uint32_t tr, uint8_t *nt, uint32_t n)   /* (as many as the part has voices for: past that a new note takes a chord note) */
{
    uint32_t i, j, m = n, cap = synth_part_voices(tr);
    cap = cap > 6u ? 6u : cap;
    for (i = 0; i < n && m < cap; i++) {
        const uint32_t up = (uint32_t)nt[i] + 12u;
        int dup = up > 127u;
        for (j = 0; j < m && !dup; j++)
            dup = nt[j] == up;
        if (!dup)
            nt[m++] = (uint8_t)up;
    }
    return m;
}
static void dbl_on(uint32_t tr)
{
    uint32_t k;
    for (k = 0; k < SYN_CHORDS_A_SET; k++)
        if ((ui.keys >> k & 1u) && ui.kn[k] && ui.ktr[k] == tr && !ui.kdn[k] && ROLE(tr) != CR_GUITAR) {
            const uint32_t n = ui.kn[k], m = dbl_add(tr, ui.knotes[k], n);
            if (m > n) {
                notes_on(tr, &ui.knotes[k][n], m - n, 100u);
                ui.kdn[k] = (uint8_t)(m - n);
                ui.kn[k] = (uint8_t)m;
            }
        }
}
static void dbl_off(void)
{
    uint32_t k;
    for (k = 0; k < SYN_CHORDS_A_SET; k++)
        if (ui.kdn[k] && ui.kn[k] >= ui.kdn[k]) {
            ui.kn[k] = (uint8_t)(ui.kn[k] - ui.kdn[k]);
            notes_off(ui.ktr[k], &ui.knotes[k][ui.kn[k]], ui.kdn[k]);
            ui.kdn[k] = 0;
        }
}
static void chords_down(uint32_t tr, uint32_t k, uint32_t vel)
{
    uint8_t nt[6];
    uint32_t n, i, id;
    if (k < SYN_CHORDS_A_SET) {                       /* a chord */
        id = chord_id(k);
        if (ui.latch_on && ui.gmode && ROLE(tr) != CR_GUITAR && ui.latch_k >= 0 && ui.latch_k != (int8_t)k && ui.latch_tr == tr && ui.latch_n &&
            ui.latch_n <= 6u && !ui.gl_n) {           /* LATCH with a glide set: the latched chord slides to the new one (a key struck again: afresh) */
            memcpy(ui.gl_notes, ui.latch_notes, 6);
            ui.gl_n = ui.latch_n;
            seq_rec_off(ui.latch_rec);
            glide_chord(tr, k, id, vel, 0);
            memcpy(ui.latch_notes, ui.gl_notes, 6);
            ui.latch_n = ui.gl_n;
            synth_latched(tr, ui.latch_notes, ui.latch_n);
            ui.latch_k = (int8_t)k;
            ui.latch_rec = ui.krec[k];
            ui.krec[k] = 0;
            ui.gl_n = 0;
        } else if (ui.latch_on) {                     /* LATCH: it sounds till the next chord */
            latch_release();                          /* (the same key again strikes it afresh) */
            n = chord_notes(tr, id, ui.latch_notes);
            gt_step[tr] = 0;
            chord_sound(tr, ui.latch_notes, n, vel);
            if (ROLE(tr) == CR_GUITAR && gr_iv(tr)) {
                gl_at = plat_ms() + gr_iv(tr);
                gl_vel = vel;
            }
            ui.latch_n = (uint8_t)n;
            synth_latched(tr, ui.latch_notes, n);
            ui.latch_k = (int8_t)k;
            ui.latch_tr = (uint8_t)tr;
            ui.latch_rec = seq_rec_on(tr, SQ_CHORD, id, vel);
        } else if (glide_ok(tr) && ui.gl_n && ui.gl_tr != tr) {   /* (a held chord of another part: let go) */
            glide_stop();
            goto strike;
        } else if (glide_ok(tr) && ui.gl_n && ui.gl_k == k) {     /* HOLD: its own key again lets it go */
            glide_stop();
        } else if (glide_ok(tr) && ui.gl_n) {                     /* HOLD: slide to the new chord */
            glide_chord(tr, k, id, vel, 0);
        } else if (glide_ok(tr) && ui.gmode == 1u && glide_from_held(tr, k)) {   /* LEGATO: slide from the chord held */
            glide_chord(tr, k, id, vel, 1);
        } else {
strike:
            ui.lastck = (int8_t)k;
            n = chord_notes(tr, id, ui.knotes[k]);
            ui.kdn[k] = 0;
            if ((ui.bends >> K_DBL & 1u) && ROLE(tr) != CR_GUITAR) {
                const uint32_t m = dbl_add(tr, ui.knotes[k], n);
                ui.kdn[k] = (uint8_t)(m - n);
                n = m;
            }
            gt_step[tr] = 0;                          /* (GUITAR: a new key starts a down) */
            chord_sound(tr, ui.knotes[k], n, vel);
            ui.kn[k] = (uint8_t)n;
            ui.krec[k] = seq_rec_on(tr, SQ_CHORD, id, vel);
            if (ROLE(tr) == CR_GUITAR && gr_iv(tr)) {
                gr_at[k] = plat_ms() + gr_iv(tr);
                gr_vel[k] = vel;
            }
        }
        chord_struck(id);
        say_chord(id);
        return;
    }
    for (i = 0; i < SYN_NPLATE; i++)                  /* the plate: the current chord's notes, one a key */
        if (PLATE_K[i] == k) {
            if (ROLE(tr) == CR_GUITAR) {              /* GUITAR: the shape's strings low to high, then again an octave up */
                uint8_t g[6];
                const uint32_t gn = chord_notes(tr, cur_chord, g);
                if (!gn)
                    return;
                ui.knotes[k][0] = (uint8_t)clamp((int32_t)g[i % gn] + 12 * (int32_t)(i / gn), 0, 127);
            } else {
                synth_chord_plate(cur_chord, set.root, nt);
                if (!nt[i])
                    return;
                ui.knotes[k][0] = (uint8_t)clamp((int32_t)nt[i] + 12 * set.oct[tr], 0, 127);
            }
            ui.kn[k] = 1;
            note_plate = 1;
            notes_on(tr, ui.knotes[k], 1, vel);
            note_plate = 0;
            ui.krec[k] = seq_rec_on(tr, SQ_NOTE, ui.knotes[k][0], vel);
            last_note = ui.knotes[k][0];
            return;
        }
    if (k == K_OCTDN || k == K_OCTUP || k == K_VIB || k == K_TREM) {
        ui.bends |= 1u << k;
        bend_apply();
    } else if (k == K_DBL) {
        ui.bends |= 1u << k;
        dbl_on(tr);
    } else if (k == K_LATCH) {
        ui.latch_on = (uint8_t)!ui.latch_on;
        if (!ui.latch_on)
            latch_release();
        app_say("LATCH", ui.latch_on ? "ON" : "OFF");
    }
}

/* the note key k plays on track tr, -1 none (DRUMS: the hit's value, drums_down) */
static int32_t key_note(uint32_t tr, uint32_t k);

/* DRUMS (§2.3): all 27 keys are drums, one sound a key (synth.c DRUM_KEYNOTE: kicks, snares, rim, clap, closed hats, open hat, rides,
 * crashes, toms, cowbell, low to high; a pair of keys on one sound for rolls). A key plays its GM note through the kit's key map; a lane's
 * note is that lane's hit (the grid, as ever), any other a key hit. OCT is the style: 0 plain, -1 SHORT, -2 GHOST, -3 FLAM,
 * +1 ratchet x2, +2 x4, +3 x8 (the held modifier keys, ACCENT and FILL are gone: the user, 2026-12-02) */
_Static_assert(NKEYS == SYN_NKEYS, "one DRUMS sound a play key");
static int32_t drum_key_val(uint32_t k)                /* the hit key k plays, -1 none */
{
    int32_t o = set.oct[set.sel];
    uint32_t touch = o < 0 ? (o == -1 ? SYN_SHORT : o == -2 ? SYN_GHOST : SYN_FLAM) : SYN_TOUCH_NONE;
    uint32_t rat = o > 0 ? (uint32_t)o : 0u;
    return (int32_t)(synth_drum_key_val(k % NKEYS, touch) | rat << 6);
}
static void drums_down(uint32_t tr, uint32_t k, uint32_t vel)
{
    int32_t v = drum_key_val(k);
    drum_play(tr, (uint32_t)v, vel, 0);
    ui.krec[k] = seq_rec_on(tr, SQ_NOTE, (uint32_t)v, vel);
    last_note = v;
}

static int32_t key_note(uint32_t tr, uint32_t k)
{
    if (plain_keys(tr)) {                             /* KEYS: chromatic from F (BASS F1, the rest F3), by OCT, BASE */
        int32_t n = (ROLE(tr) == CR_BASSR ? 29 : 53) + 12 * set.oct[tr] + (follows(tr) ? set.base[tr] : 0) + (int32_t)k;
        return n >= 0 && n < 128 ? n : -1;
    }
    if (follows(tr))
        return h_map[tr].note[k];
    if (ROLE(tr) == CR_DRUMS)
        return drum_key_val(k);
    return -1;
}

static void key_down(uint32_t k, uint32_t vel)
{
    uint32_t tr = set.sel;
    int32_t note;
    ui.ktr[k] = (uint8_t)tr;
    ui.kn[k] = 0;
    ui.krec[k] = 0;
    if (CR_CHORDY(ROLE(tr)) && !plain_keys(tr)) {
        chords_down(tr, k, vel);
        return;
    }
    if (ROLE(tr) == CR_DRUMS) {
        drums_down(tr, k, vel);
        return;
    }
    if (h_dirty)
        harmony_maps();
    note = key_note(tr, k);
    if (note < 0)
        return;
    ui.kn[k] = (uint8_t)note_sound(tr, (uint32_t)note, vel, ui.knotes[k]);   /* (LEAD's twin, the echoes) */
    ui.krec[k] = seq_rec_on(tr, SQ_NOTE, (uint32_t)note, vel);
    last_note = note;
}

static void key_up(uint32_t k)
{
    gr_at[k] = 0;
    if (k == K_DBL)
        dbl_off();
    if (k < SYN_CHORDS_A_SET && ui.gmode == 2u && ui.kn[k] && ui.kn[k] <= 6u && !ui.gl_n && glide_ok(ui.ktr[k]) && CR_CHORDY(ROLE(ui.ktr[k])))
        glide_take(k);                                /* HOLD: the chord let go stays */
    if (ui.kn[k]) {
        notes_off(ui.ktr[k], ui.knotes[k], ui.kn[k]);
        if (last_note == ui.knotes[k][0])
            last_note = -1;
    }
    seq_rec_off(ui.krec[k]);
    ui.kn[k] = 0;
    ui.kdn[k] = 0;
    ui.krec[k] = 0;
    if (CR_CHORDY(ROLE(ui.ktr[k])) && (ui.bends >> k & 1u)) {   /* (KEYS: no bends held) */
        ui.bends &= ~(1u << k);
        bend_apply();
    }
}

static void all_keys_up(void)                     /* (PLAY MODE changed: what the keys hold let go) */
{
    uint32_t k;
    for (k = 0; k < NKEYS; k++)
        if (ui.keys >> k & 1u)
            key_up(k);
    glide_stop();
}

/* -------------------------------------------------------------------------------------- the controls --- */
static void octave_step(int32_t d)
{
    char t[4];
    int32_t lim = ROLE(set.sel) == CR_DRUMS ? 3 : 2, o = d ? clamp(set.oct[set.sel] + d, -lim, lim) : 0;
    set.oct[set.sel] = (int8_t)o;
    set_dirty = 1;
    h_dirty = 1;
    t[0] = o < 0 ? '-' : '+';
    t[1] = (char)('0' + (o < 0 ? -o : o));
    t[2] = 0;
    if (ROLE(set.sel) == CR_DRUMS) {                  /* DRUMS: what the octave does (Yehnah's) */
        static const char *const N[7] = {"FLAM", "GHOST", "SHORT", "PLAIN", "RATCHET x2", "RATCHET x4", "RATCHET x8"};
        app_say("DRUM STYLE", N[o + 3]);
        return;
    }
    app_say("OCTAVE", t);
}

static void track_select(uint32_t tr)
{
    set.sel = (uint8_t)tr;
    set_dirty = 1;
    if (seq_armed() >= 0 && seq_armed() != (int32_t)tr) {   /* an armed REC: off (REC arms the new track), or
                                                              * with FOLLOW on it moves along */
        seq_arm(set.rec_follow ? (int32_t)tr : -1);
        if (!set.rec_follow) {
            app_say(ROLE_NAME[ROLE(tr)], "REC OFF");
            return;
        }
    }
    say_track();
}

static void tap_tempo(void)
{
    uint32_t now = plat_ms(), i, sum = 0, n = 0;
    if (ui.ntaps && now - ui.taps[(ui.ntaps - 1u) % 4u] > 2000u)
        ui.ntaps = 0;                                 /* (a pause: a new count) */
    ui.taps[ui.ntaps % 4u] = now;
    ui.ntaps++;
    for (i = 1; i < ui.ntaps && i < 4u; i++) {
        sum += ui.taps[(ui.ntaps - i) % 4u] - ui.taps[(ui.ntaps - i - 1u) % 4u];
        n++;
    }
    if (n) {
        char t[12];
        set.tempo = (uint8_t)clamp((int32_t)((60000u * n + sum / 2u) / sum), 40, 240);
        seq_tempo(set.tempo);
        set_dirty = 1;
        int_text(set.tempo, t);
        app_say("TEMPO", t);
    } else {
        app_say("TAP", "");
    }
}

static void layer_key(uint32_t k)
{
    if (k == L_MODE) {
        set.recmode = set.recmode == SQ_ONCE ? SQ_LOOP : SQ_ONCE;
        seq_rec_mode(set.recmode);
        set_dirty = 1;
        app_say("MODE", set.recmode == SQ_ONCE ? "ONE PASS" : "LOOP");
    } else if (k == L_TAP) {
        tap_tempo();
    } else if (k == L_UNDO) {
        seq_undo();
        app_say("UNDO", "");
    } else if (k == L_RESTART) {
        seq_restart();
        app_say("RESTART", "");
    } else if (k == L_BLE && FM1B_BLE) {
        ble_toggle();
    } else if (k == L_DEVICE && FM1B_BLE_CENTRAL && !set.ble_off) {
        ble_device_button();
    } else if (k == L_FOLLOW) {
        set.rec_follow = (uint8_t)!set.rec_follow;
        set_dirty = 1;
        app_say("REC FOLLOW", set.rec_follow ? "ON" : "OFF");
    } else if (k == L_SONG) {
        live.mode ^= 1u;
        app_say("PLAY", live.mode ? "THE SONG" : "THE LOOP");
    } else if (k == L_SREC) {
        song_rec_toggle();
    } else {
        uint32_t s;
        for (s = 0; s < APP_NSECT && SEC_K[s] != k; s++)
            ;
        if (s < APP_NSECT) {                          /* a section: the first at once, more in this hold a chain */
            if (ui.nqc < sizeof ui.qc)
                ui.qc[ui.nqc++] = (uint8_t)s;
            if (ui.nqc == 1u)
                (void)song_jump(s);
            else
                app_say("CHAIN", "LET GO OF REC");
        }
    }
}

/* ------------------------------------------------------------------------------------ the pages' values --- */
static void level_text(uint32_t tr, char *t)     /* "+3 dB", "OFF", "MUTE" */
{
    int32_t db = set.level[tr];
    t[0] = 0;
    if (set.mute >> tr & 1u) {
        text_cat(t, "MUTE");
    } else if (db <= LVL_OFF) {
        text_cat(t, "OFF");
    } else {
        char d[8];
        text_cat(t, db < 0 ? "-" : "+");
        int_text(db < 0 ? -db : db, d);
        text_cat(t, d);
        text_cat(t, " dB");
    }
}

static void level_step(uint32_t tr, int32_t e)
{
    char t[16];
    set.level[tr] = (int8_t)clamp(set.level[tr] + e, LVL_OFF, LVL_MAX);
    mix_apply(tr);
    set_dirty = 1;
    level_text(tr, t);
    app_say(ROLE_NAME[ROLE(tr)], t);
}

/* a choice among n, a step a detent, round (the user, 2026-11-30: every setting of choices goes round, as the gems) */
static uint32_t wrapn(uint32_t v, int32_t d, uint32_t n) { return (uint32_t)(((int32_t)v + d) % (int32_t)n + (int32_t)n) % n; }

/* MUTE (MIXER's K3, TRACKS' K2; Yehnah's): OFF, SOLO, MUTE, a step a detent. A solo silences the tracks not soloed */
static const char *const MUTE_N[3] = {"OFF", "SOLO", "MUTE"};
/* ASSIST (2026-12-05, a list 2026-12-06; edit.c synth_assist_*, assist_tab.h from tools/assistant): "MAKE THE SOUND" as a list of the
 * words under their axes, each with what it does and its amount -10..+10 (the user's design). SELECT scrolls the words (across the axes),
 * K1..K4 set the four lit words' amounts, heard live (+10 / -10: the parameters at their limits), OCT+ keeps every word
 * that was moved (the kept amounts stay per word and part), as does leaving the page or the part; OCT- puts the kept sound back */
#define AS_LIT 4u
static uint8_t as_ord[24], as_nord;                       /* the words in one row, by axis (the user, 2026-12-08: no pages) */
static uint32_t as_n(void)
{
    uint32_t ax, i, na;
    if (as_nord)
        return as_nord;
    for (ax = 0, na = synth_assist_naxes(); ax < na; ax++)
        for (i = 0; i < synth_assist_nwords(ax); i++)
            as_ord[as_nord++] = (uint8_t)synth_assist_word(ax, i);
    return as_nord;
}
static uint32_t as_c0(void) { const uint32_t n = as_n(); return ui.as_c > n - AS_LIT ? n - AS_LIT : ui.as_c; }   /* the first lit column */
static uint32_t as_wd(uint32_t col) { return as_ord[col % as_n()]; }   /* the word in a column */
static uint32_t as_word(void) { return as_wd(as_c0()); }
static int32_t as_q(uint32_t tr) { return synth_assist_q(tr, as_word()); }
static void ge_forget(uint32_t tr, uint32_t ix);
static void sound_again(uint32_t tr);
static void as_select(int32_t e)                  /* SELECT scrolls the words, one a detent (turned fast: three), stopping at the ends */
{
    static uint32_t last_at;
    const uint32_t now = plat_ms(), n = as_n();
    char w[16], x[8];
    const int32_t st = now - last_at < 70u ? e * 3 : e;
    last_at = now;
    ui.as_c = (uint8_t)clamp((int32_t)as_c0() + st, 0, (int32_t)(n - AS_LIT));
    w[0] = 0;
    int_text((int32_t)as_c0() + 1, w);
    text_cat(w, "-");
    int_text((int32_t)(as_c0() + AS_LIT), x);
    text_cat(w, x);
    app_say("ASSIST", w);
    ui.redraw = 1;
}
static void as_knob(uint32_t tr, uint32_t i, int32_t e)   /* K1..K4: the four lit words' amounts, heard live */
{
    const uint32_t wd = as_wd(as_c0() + i);
    synth_assist_set(tr, wd, synth_assist_q(tr, wd) + (e > 0 ? 1 : -1));
    set_dirty = 1;
    ui.redraw = 1;
}
static void as_do(uint32_t tr, int undo)          /* OCT+ keeps the position, OCT- puts the kept sound back */
{
    if (undo) {
        app_say("ASSIST", synth_assist_pending() ? "BACK TO THE KEPT SOUND" : "NOTHING TO UNDO");
        synth_assist_revert();
    } else {
        app_say("ASSIST", synth_assist_pending() ? "KEPT" : "ALREADY KEPT");
        synth_assist_commit(tr);
    }
    set_dirty = 1;
    ui.redraw = 1;
}

static uint32_t mute_of(uint32_t tr) { return set.mute >> tr & 1u ? 2u : set.solo >> tr & 1u ? 1u : 0u; }
static void mute_step(uint32_t tr, int32_t e)
{
    uint32_t m = wrapn(mute_of(tr), e > 0 ? 1 : -1, 3u), k;
    set.mute = (uint8_t)(m == 2u ? set.mute | 1u << tr : set.mute & ~(1u << tr));
    set.solo = (uint8_t)(m == 1u ? set.solo | 1u << tr : set.solo & ~(1u << tr));
    for (k = 0; k < NT; k++)
        mix_apply(k);
    set_dirty = 1;
    app_say(ROLE_NAME[ROLE(tr)], MUTE_N[m]);
}

static void pan_text(uint32_t tr, char *t)        /* "C", "L 32", "R 63" */
{
    int32_t v = set.pan[tr];
    t[0] = 0;
    if (!v) {
        text_cat(t, "C");
        return;
    }
    text_cat(t, v < 0 ? "L " : "R ");
    int_text(v < 0 ? -v : v, t + 2);
}

static void pan_step(uint32_t tr, int32_t e)
{
    char t[8];
    set.pan[tr] = (int8_t)clamp(set.pan[tr] + 4 * e, -64, 63);
    mix_apply(tr);
    set_dirty = 1;
    pan_text(tr, t);
    app_say("PAN", t);
}

static void tempo_step(int32_t e)
{
    char t[12];
    set.tempo = (uint8_t)clamp(set.tempo + e, 40, 240);
    seq_tempo(set.tempo);
    set_dirty = 1;
    int_text(set.tempo, t);
    app_say("TEMPO", t);
}

static void length_step(uint32_t tr, int32_t e)
{
    char t[24];
    int32_t s = (int32_t)seq_steps(tr);
    /* a detent at a time: by 4 up to 64, by 8 past it (32 detents to 128 are long to turn) */
    s = (s + 3) / 4 * 4;
    for (; e > 0; e--)
        s += s >= 64 ? 8 : 4;
    for (; e < 0; e++)
        s -= s > 64 ? 8 : 4;
    s = clamp(s, 4, (int32_t)SQ_NSTEP);
    seq_set_steps(tr, (uint32_t)s);
    int_text(s, t);
    text_cat(t, " STEPS");
    app_say("LENGTH", t);
}

static void set_step(int32_t e)                   /* the chord set (USER's left out: empty here) */
{
    int32_t n = (int32_t)synth_nchord_sets(), s = set.chord_set, i;
    for (i = 0; i < n; i++) {
        s = ((s + (e < 0 ? -1 : 1)) % n + n) % n;
        if (!synth_chord_set_user((uint32_t)s) && (e += e < 0 ? 1 : -1) == 0)
            break;
    }
    set.chord_set = (uint8_t)s;
    set_dirty = 1;
    harmony_set();
    say_set();
}

static void root_step(int32_t e)                  /* ROOT: the current chord stays (its ID is ROOT's free) */
{
    uint32_t c = cur_chord, m = map_chord;
    set.root = (uint8_t)(((int32_t)set.root + e % 12 + 12) % 12);
    set_dirty = 1;
    harmony_set();
    cur_chord = c;
    map_chord = m;
    app_say("ROOT", PC_N[set.root]);
}

static void kmode_step(uint32_t tr, int32_t e)
{
    if (!follows(tr)) {
        app_say("KEYS", "BASS AND LEAD");
        return;
    }
    set.kmode[tr] = (uint8_t)wrapn(set.kmode[tr], e, CR_NKMODES);
    set_dirty = 1;
    h_dirty = 1;
    app_say("KEYS", KM_NAME[set.kmode[tr]]);
}

static void base_text(uint32_t tr, char *t)       /* the track's base note: "E1", "C4" */
{
    int32_t n = ROLE(tr) == CR_BASSR || ROLE(tr) == CR_LEADR ? white_base(tr) : -1;
    char d[4];
    t[0] = 0;
    if (n < 0) {
        text_cat(t, "-");
        return;
    }
    text_cat(t, PC_N[n % 12]);
    int_text(n / 12 - 1, d);
    text_cat(t, d);
}

static void base_step(uint32_t tr, int32_t e)
{
    char t[8];
    if (!follows(tr)) {
        app_say("BASE", "BASS AND LEAD");
        return;
    }
    set.base[tr] = (int8_t)clamp(set.base[tr] + e, -12, 12);
    set_dirty = 1;
    h_dirty = 1;
    base_text(tr, t);
    app_say("BASE", t);
}

/* ------------------------------------------------------------------------- TRACK: role, instrument, crystal --- */
static void role_set(uint32_t tr, uint32_t r)     /* (asked first if recorded: the track cleared) */
{
    if (ui.latch_k >= 0 && ui.latch_tr == tr)
        latch_release();
    set.role[tr] = (uint8_t)r;                        /* (track_sound: the part's voices let go) */
    set.oct[tr] = (int8_t)clamp(set.oct[tr], r == CR_DRUMS ? -3 : -2, r == CR_DRUMS ? 3 : 2);
    if (!inst_fits(r, set.inst[tr])) {                /* into DRUMS: DRUM's kit; out of it: FM6 */
        set.inst[tr] = (uint8_t)(r == CR_DRUMS ? IN_DRUM : IN_FM6);
        set.preset[tr] = (uint8_t)(r == CR_DRUMS ? preset_by_name(IN_DRUM, DRUM_KIT0) : 0u);
    }
    if (!pst_fits(r, set.inst[tr], set.preset[tr])) {  /* into CHORDS / GUITAR from a one-note preset: the next that plays chords */
        uint32_t q = set.preset[tr], g = 0;
        while (!pst_fits(r, set.inst[tr], q) && g++ < synth_npresets(INST(tr)->engine))
            q = (q + 1u) % synth_npresets(INST(tr)->engine);
        if (pst_fits(r, set.inst[tr], q))
            set.preset[tr] = (uint8_t)q;
        else {
            set.inst[tr] = IN_FM6;
            set.preset[tr] = 0;
        }
    }
    set_dirty = 1;
    h_dirty = 1;
    track_sound(tr);
    ctl_apply_all();
    app_say("ROLE", ROLE_NAME[r]);
}

static void role_step(uint32_t tr, int32_t e)
{
    char t[24];
    uint32_t r = (uint32_t)(((int32_t)set.role[tr] + e % (int32_t)CR_NROLES + (int32_t)CR_NROLES) % (int32_t)CR_NROLES);
    int32_t d = drums_track((int32_t)tr);
    if (r == CR_DRUMS && d >= 0) {                    /* at most one DRUMS: skipped over, said */
        r = (uint32_t)(((int32_t)r + (e < 0 ? -1 : 1) + (int32_t)CR_NROLES) % (int32_t)CR_NROLES);
        t[0] = 0;
        text_cat(t, "TRACK ");
        int_text(d + 1, t + 6);
        app_say("DRUMS IS", t);
        if (r == set.role[tr])
            return;
    }
    if (seq_count(tr)) {                              /* a recorded track: asked, then cleared */
        ui.ask = ASK_ROLE;
        ui.pick = (uint8_t)r;
        app_say("CLEAR TRACK?", "OCT+ YES");
        return;
    }
    role_set(tr, r);
}

/* K1: the next gem. Alone: its own two effects on K3 K4, their amounts back to 0. With FX held (keep): the gem only,
 * K2..K4 (pattern, effects, amounts) as they are, to hear what each gem makes of them */
static void crystal_step(uint32_t tr, int32_t e, int keep)
{
    uint8_t fx[CR_NK];
    memcpy(fx, set.fx[tr], sizeof fx);
    gem_set(tr, (uint32_t)((((int32_t)set.crystal[tr] + e) % (int32_t)CR_NCRYSTALS + (int32_t)CR_NCRYSTALS) %
                           (int32_t)CR_NCRYSTALS));
    if (keep)
        memcpy(set.fx[tr], fx, sizeof fx);
    else
        set.ctl[tr][1] = set.ctl[tr][2] = 0;
    set.picked |= (uint8_t)(1u << tr);
    set_dirty = 1;
    ctl_apply_all();
    app_say("GEM", CRYSTAL(tr)->name);
}

static void send_text(uint32_t tr, char *t)
{
    int32_t v = set.send[tr];
    t[0] = 0;
    text_cat(t, v < 0 ? "-" : v > 0 ? "+" : "");
    int_text(v < 0 ? -v : v, t + (v != 0));
}

static void send_step(uint32_t tr, int32_t e)
{
    char t[8];
    set.send[tr] = (int8_t)clamp(set.send[tr] + 2 * e, -64, 63);
    set_dirty = 1;
    ctl_apply_all();
    send_text(tr, t);
    app_say("SPACE", t);
}

/* ------------------------------------------------------------------------------------------ SPACE --- */
static void master_text(char *t)
{
    t[0] = 0;
    text_cat(t, set.master < 0 ? "-" : "");
    int_text(set.master < 0 ? -set.master : set.master, t + (set.master < 0));
    text_cat(t, " dB");
}

static void space_knob(uint32_t i, int32_t e)
{
    char t[16];
    if (i == 0u) {
        set.size = (uint8_t)clamp(set.size + 2 * e, 0, 127);
        int_text(set.size, t);
        app_say("SIZE", t);
    } else if (i == 1u) {
        set.tone = (uint8_t)clamp(set.tone + 2 * e, 0, 127);
        int_text(set.tone, t);
        app_say("TONE", t);
    } else if (i == 2u) {
        set.colour = (uint8_t)wrapn(set.colour, e, SYN_NCOLOURS);
        app_say("COLOUR", COLOUR_NAME[set.colour]);
    } else {
        set.master = (int8_t)clamp(set.master + e, MASTER_MIN, 0);
        master_text(t);
        app_say("MASTER", t);
    }
    set_dirty = 1;
    space_apply();
}

/* the CRYSTAL page's cards (§1.5): K1 GEM, K2 PATTERN, K3 AGE, K4 IMPURITY; K2..K4 are ctl[0..2] */
static const char *const CTL_NAME[4] = {"GEM", "PATTERN", "AGE", "IMPURITY"};
static uint32_t card_v(uint32_t tr, uint32_t k) { return k ? set.ctl[tr][(k - 1u) % CR_NCTL] : set.crystal[tr]; }

/* a card's value as the screen says it: K1 the gem's place (3/9), K2 its pattern and rhythm (OFF), the others a per
 * cent (OFF at 0: the preset) */
static void ctl_text(uint32_t tr, uint32_t k, char *t)
{
    uint32_t v = card_v(tr, k);
    t[0] = 0;
    if (k == 0u) {
        char n[4];
        int_text((int32_t)v + 1, t);
        text_cat(t, "/");
        int_text((int32_t)CR_NCRYSTALS, n);
        text_cat(t, n);
    } else if (!v) {
        text_cat(t, "OFF");
    } else if (k == 1u) {                         /* its pattern and rhythm: CHOP 1 .. SCRATCH 3 */
        char d[2] = {(char)('1' + (v - 1u) % CR_NRHY), 0};
        text_cat(t, CR_PATTERN_NAME[(v - 1u) / CR_NRHY % CR_NPAT]);
        text_cat(t, " ");
        text_cat(t, d);
    } else {
        int_text((int32_t)((v * 100u + 63u) / 127u), t);
        text_cat(t, "%");
    }
}

/* what a card does: K1 the gem's name, K2 PATTERN, K3 K4 their effects' (§1.5) */
static const char *ctl_word(uint32_t tr, uint32_t k)
{
    return k == 0u ? CRYSTAL(tr)->name : k == 1u ? CR_K1_NAME : CR_FX[set.fx[tr][(k - 2u) % CR_NK] % CR_NFX].name;
}

#include "presets.c"                                  /* the PRESETS page's list and knobs */
#include "seqpg.c"                                    /* SEQ's pages: STEP, NOTE, SPICE; SEQ held, the clears */
#include "idea.c"                                     /* SEQ's IDEA page: a pattern thrown from a genre */

/* FX held (DESIGN.md §1.5.4): K3 K4 go round AGE's / IMPURITY's own list, a detent an effect, on the CRYSTAL page only (the user, 2026-12-08); K1 the gem,
 * K2 nothing. Not under another layer (REC, HOME, SEQ held) or a question. (SEQ's FILL reads FX itself: app.c) */
static int fx_held(void)
{
    return (plat_buttons() >> B_FX & 1u) && ui.sec == S_HOME && ui.page[S_HOME] == P_CRYSTAL && !ui.layer && !ui.hlayer && !sq_ui.layer && !ui.ask;
}

static void fx_knob(uint32_t tr, uint32_t i, int32_t e)
{
    static const char *const N[CR_NK] = {"AGE", "IMPURITY"};
    uint32_t s, f, n;
    if (i == 0u) {                                   /* K1: the gem, effects and amounts kept */
        crystal_step(tr, e, 1);
        ui.redraw = 1;
        return;
    }
    if (i < 2u)
        return;
    s = (i - 2u) % CR_NK;
    f = cr_fx_first(s);
    n = cr_fx_count(s);
    set.fx[tr][s] = (uint8_t)(f + (set.fx[tr][s] - f + (e > 0 ? 1u : n - 1u)) % n);   /* (round its own list) */
    set.picked |= (uint8_t)(1u << tr);               /* (a preset chosen no longer changes the gem) */
    set_dirty = 1;
    ui.redraw = 1;
    ctl_apply_all();
    app_say(N[s], CR_FX[set.fx[tr][s] % CR_NFX].name);
}

/* a card's value as the screen says it (page 0 ARP, 1 FEEL; k the knob); its bar (0..127, -1 none) */
/* ------------------------------------------------- EDIT ENV LFO: the sound's own settings (synth.h synth_edit_*) --- */
/* (DESIGN.md §9.1, the user's, 2026-11-25) rows of four, SELECT the row lit, K1..K4 its four settings; an edit is
 * kept over the preset (a new preset keeps it), saved with the section; HOME held resets them */
/* GUITAR's own row, the last of its SOUND page: STRUM (the mode), REPEAT (the division), HUMAN (the humanity). The cells
 * are pseudo-settings GE_IX + k; the rest is the synth's */
#define GE_IX 0xF000u
static int ge_on(uint32_t tr, uint32_t pg) { return pg == SYN_EP_SOUND && ROLE(tr) == CR_GUITAR; }
static uint32_t ge_pages(uint32_t tr, uint32_t pg) { return synth_edit_pages(tr, pg) + (uint32_t)ge_on(tr, pg); }
static int ge_pg_own(uint32_t tr, uint32_t pg, uint32_t p) { return ge_on(tr, pg) && p == synth_edit_pages(tr, pg); }   /* (GUITAR's own page, the last) */
static const char *ge_page_name(uint32_t tr, uint32_t pg, uint32_t p)
{
    return ge_pg_own(tr, pg, p) ? "PLAY" : synth_edit_page_name(tr, pg, p);
}
static uint32_t ge_cols(uint32_t tr, uint32_t pg, uint32_t p)
{
    return ge_pg_own(tr, pg, p) ? (uint32_t)GS_N : synth_edit_page_cols(tr, pg, p);
}
static void ge_cols_at(uint32_t tr, uint32_t pg, uint32_t p, uint32_t first, uint32_t cnt, uint16_t *ix, const char **l)   /* a run of columns, one pass */
{
    uint32_t j;
    if (ge_pg_own(tr, pg, p)) {
        static const char *const LAB[GS_N] = {"STRUM", "REPEAT", "HUMAN"};
        for (j = 0; j < cnt; j++)
            ix[j] = first + j < GS_N ? (uint16_t)(GE_IX + first + j) : (uint16_t)SYN_EDIT_NONE, l[j] = first + j < GS_N ? LAB[first + j] : 0;
        return;
    }
    synth_edit_cols(tr, pg, p, first, cnt, ix, l);
}
static uint32_t ge_col(uint32_t tr, uint32_t pg, uint32_t p, uint32_t c, const char **l)
{
    static const char *const LAB[GS_N] = {"STRUM", "REPEAT", "HUMAN"};
    if (ge_pg_own(tr, pg, p)) {
        *l = c < GS_N ? LAB[c] : 0;
        return c < GS_N ? GE_IX + c : SYN_EDIT_NONE;
    }
    return synth_edit_col(tr, pg, p, c, l);
}
static void ge_text(uint32_t tr, uint32_t ix, char *t)
{
    if (ix < GE_IX) {
        synth_edit_text(tr, ix, t);
        return;
    }
    switch (ix - GE_IX) {
    case GS_MODE: t[0] = 0; text_cat(t, GT_MODE_N[set.gtr[tr][GS_MODE] % GM_N]); break;
    case GS_DIV: t[0] = 0; text_cat(t, GT_DIV_N[set.gtr[tr][GS_DIV] % GT_DIVS]); break;
    default: t[0] = 0; int_text((int32_t)set.gtr[tr][GS_HUM], t); text_cat(t, "%"); break;
    }
}
static int ge_touched(uint32_t tr, uint32_t ix)
{
    return ix < GE_IX ? synth_edit_touched(tr, ix) : set.gtr[tr][ix - GE_IX] != GT_SET0[ix - GE_IX];
}
static void ge_forget(uint32_t tr, uint32_t ix)
{
    if (ix == SYN_EDIT_NONE) {
        uint32_t j;
        for (j = 0; j < GS_N; j++)
            set.gtr[tr][j] = GT_SET0[j];
        set_dirty = 1;
        synth_edit_forget(tr, ix);
    } else if (ix < GE_IX) {
        synth_edit_forget(tr, ix);
    } else {
        set.gtr[tr][ix - GE_IX] = GT_SET0[ix - GE_IX];
        set_dirty = 1;
    }
}
/* RANDOM's OCT+ and OCT- (2026-12-16): ENGINE THIS rolls the track as it is; ANY (the default) or an instrument by name takes the track to one (a drums track stays DRUM) with the preset
 * its second seed picks, so the seed brings the same sound back; OCT- goes back to the roll before, its instrument too */
static void roll_inst(uint32_t tr, uint32_t in, uint32_t sh)
{
    const uint32_t np = synth_npresets(INSTS[in]->engine);
    set.inst[tr] = (uint8_t)in;
    set.preset[tr] = (uint8_t)(np ? sh % np : 0u);
    track_sound(tr);
    ctl_apply_all();
    {                                                     /* (the new engine's pages: the screen stays on its RANDOM page, the first row) */
        uint32_t pg = ge_pages(tr, 0);
        while (pg > 0u && synth_edit_on_random(tr, 0, pg - 1u))
            pg--;
        ui.epg[0] = (uint8_t)pg;
        ui.sl_on = 0;
        view_mark_head();
    }
}
/* (2026-12-22) after a roll: the sound built again exactly as a saved one loads (song/userpre.c up_load: the edits packed, the preset in, the edits
 * over it). A roll kept some of what the one before had made, so what SAVE kept was not always what was heard */
static void roll_settle(uint32_t tr)
{
    uint8_t ed[SYN_EDIT_BYTES];
    int8_t pos[SYN_NAW];
    synth_edit_pack(tr, ed);
    synth_apos_get(tr, pos);
    synth_edit_forget(tr, SYN_EDIT_NONE);
    track_sound(tr);
    synth_edit_unpack(tr, ed);
    synth_apos_set(tr, pos);
    arp_from_roll(tr);
    ctl_apply_all();
}
static void roll_new(uint32_t tr)
{
    const uint32_t ch = synth_roll_choice(tr), cur = set.inst[tr];
    uint32_t in = cur, i, n = 0, cand[IN_N];
    roll_snap_t st;
    for (i = 0; i < IN_N; i++)
        if (inst_fits(ROLE(tr), i) && (ch == 0u && (synth_roll_type(tr) != 8u || i == IN_ALLOY || i == IN_MODAL || i == IN_KALIMBA || i == IN_ACID || i == IN_GUITAR || i == IN_DIGITAL || i == IN_OMNI || i == IN_WHEEL || i == IN_VPS) || (ch >= 2u && in_name_eq(INSTS[i]->name, synth_roll_name(ch)))))
            cand[n++] = i;
    if (ch != 1u && n)
        in = cand[ch == 0u ? ia_rng() % n : 0u];
    synth_roll_mark(tr, cur);
    synth_roll_save(tr, &st);
    if (in != cur) {
        roll_inst(tr, in, 0);
        synth_roll_load(tr, &st, 0);
    }
    if (!synth_edit_roll(tr)) {
        app_say("ROLL", "NO ROLL HERE");
        return;
    }
    if (in != cur || INSTS[in]->engine == SYN_DRUM) {      /* (the preset the new second seed picks: a DRUM roll is a kit too) */
        const uint32_t sh = synth_roll_sh(tr);
        synth_roll_save(tr, &st);
        roll_inst(tr, in, sh);
        synth_roll_load(tr, &st, 1);
    }
    arp_from_roll(tr);
    roll_settle(tr);
    app_say("ROLL", INSTS[set.inst[tr]]->name);
}
static void roll_back(uint32_t tr)
{
    uint32_t pin;
    const int32_t sh = synth_roll_prev(tr, &pin);
    roll_snap_t st;
    if (sh < 0 || pin >= IN_N || !inst_fits(ROLE(tr), pin)) {
        app_say("ROLL BACK", "NOTHING BEFORE");
        return;
    }
    synth_roll_save(tr, &st);
    if (pin != set.inst[tr] || INSTS[pin]->engine == SYN_DRUM) {
        roll_inst(tr, pin, (uint32_t)sh);
        synth_roll_load(tr, &st, 0);
    }
    if (synth_edit_unroll(tr)) {
        arp_from_roll(tr);
        roll_settle(tr);
        app_say("ROLL BACK", INSTS[set.inst[tr]]->name);
    }
}
static int32_t ge_turn(uint32_t tr, uint32_t ix, int32_t e, int fast)
{
    uint32_t f;
    int32_t v, mx;
    if (ix < GE_IX) {
        const int32_t r = synth_edit_turn(tr, ix, e, fast);
        arp_from_roll(tr);                                            /* (a roll or a seed turn may have set the arp) */
        return r;
    }
    f = ix - GE_IX;
    mx = f == GS_MODE ? (int32_t)GM_N - 1 : f == GS_DIV ? (int32_t)GT_DIVS - 1 : (int32_t)GT_HUM_MAX;
    v = clamp((int32_t)set.gtr[tr][f] + (f == GS_HUM && fast ? e * 5 : e), 0, mx);
    if (v == (int32_t)set.gtr[tr][f])
        return 0;
    set.gtr[tr][f] = (uint8_t)v;
    set_dirty = 1;
    return 1;
}
static int32_t ge_value(uint32_t tr, uint32_t ix)
{
    return ix < GE_IX ? synth_edit_value(tr, ix) : (int32_t)set.gtr[tr][ix - GE_IX];
}

static uint32_t ed_page(uint32_t tr, uint32_t pg)   /* the page shown, inside the list (another engine: fewer pages) */
{
    uint32_t n = ge_pages(tr, pg);
    if (ui.epg[pg] >= n)
        ui.epg[pg] = (uint8_t)(n ? n - 1u : 0u);
    return ui.epg[pg];
}
/* ALLOY's slots: a page each on EDIT (docs/ALLOY-SLOTS-PAGE-SPEC.md) */
static int sl_alloy(uint32_t tr)
{
    const char *l;
    return synth_edit_slotcell(tr, 0, 0, &l) != SYN_EDIT_NONE;
}
static int sl_on(uint32_t tr) { return ui.sec == S_EDIT && ui.sl_on && sl_alloy(tr); }
static void ed_voices_say(uint32_t tr)              /* ALLOY: the patch now affords this many voices */
{
    char w[12], n[4];
    w[0] = 0;
    text_cat(w, "NOW ");
    int_text((int32_t)synth_edit_voices(tr), n);
    text_cat(w, n);
    app_say("VOICES", w);
}
static int sl_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}
static void gd_range(uint32_t tr, uint32_t pg, uint32_t *r0, uint32_t *r1)
{
    const uint32_t n = ge_pages(tr, pg), p = ed_page(tr, pg);
    const char *cur = ge_page_name(tr, pg, p);       /* (the rows of the group on, the same name: the section's button again cycles the groups) */
    for (*r0 = p; *r0 > 0u && sl_same(ge_page_name(tr, pg, *r0 - 1u), cur); (*r0)--)
        ;
    for (*r1 = p + 1u; *r1 < n && sl_same(ge_page_name(tr, pg, *r1), cur); (*r1)++)
        ;
}
/* the page RAIL (2026-12-15): a section's page GROUPS (runs of one name; ALLOY's EDIT has SLOTS before them), four names on the rail at a time, SELECT moves between them.
 * gr_scan: the groups' first pages (0xFFFF: SLOTS), at most GR_MAX */
#define GR_MAX 32u
#define GR_SLOTS 0xFFFFu
static uint32_t gr_scan(uint32_t tr, uint32_t pg, uint16_t *first)
{
    const uint32_t n = ge_pages(tr, pg);
    uint32_t p, g = 0;
    if (pg == SYN_EP_SOUND && sl_alloy(tr))
        first[g++] = GR_SLOTS;
    for (p = 0; p < n && g < GR_MAX; p++)
        if (p == 0u || !sl_same(ge_page_name(tr, pg, p - 1u), ge_page_name(tr, pg, p)))
            first[g++] = (uint16_t)p;
    return g;
}
static const char *gr_name(uint32_t tr, uint32_t pg, uint16_t first)
{
    return first == GR_SLOTS ? "SLOTS" : ge_page_name(tr, pg, first);
}
static uint32_t gr_cur(uint32_t tr, const uint16_t *first, uint32_t n, uint32_t p)   /* the group on (the one with the last first page at or before the page; SLOTS when it is shown) */
{
    uint32_t g, cur = 0;
    if (sl_on(tr))
        return 0;
    for (g = 0; g < n; g++)
        if (first[g] != GR_SLOTS && first[g] <= p)
            cur = g;
    return cur;
}
static uint32_t gr_win(uint32_t pg, uint32_t cur, uint32_t n)   /* the rail's first name on screen: the lit one stays inside, the window moves at its edge */
{
    uint8_t *t = &ui.gr_t[pg];
    if (*t > cur)
        *t = (uint8_t)cur;
    if (cur > (uint32_t)*t + 3u)
        *t = (uint8_t)(cur - 3u);
    if (n <= 4u || *t + 4u > n)
        *t = (uint8_t)(n <= 4u ? 0u : n - 4u);
    return *t;
}

/* the HOME layer (HOME held): resets. K1..K4 and the page: on EDIT ENV LFO the lit row's settings (the page's) back to
 * the preset's; on CRYSTAL the knobs to 0. ALL: the track's edits and its four knobs */
enum { H_K1 = 0, H_K2 = 2, H_K3 = 4, H_K4 = 6, H_PAGE = 7, H_ALL = 9, H_PMC = 11, H_PMK = 12 };   /* F3 G3 A3 B3, C4, D4; E4 F4: the play mode */
#define NHLAYER 8u
static const uint8_t HLAYER_K[NHLAYER] = {H_K1, H_K2, H_K3, H_K4, H_PAGE, H_ALL, H_PMC, H_PMK};
static const char *const HLAYER_N[NHLAYER] = {"RESET K1", "RESET K2", "RESET K3", "RESET K4", "RESET PAGE", "RESET ALL", "PLAY CHORDS", "PLAY KEYS"};
static const char *const HLAYER_KEY[NHLAYER] = {"F3", "G3", "A3", "B3", "C4", "D4", "E4", "F4"};
static void sound_again(uint32_t tr)                /* the preset again under the edits left */
{
    track_sound(tr);
    ctl_apply_all();
}
static int st_on(void);
static void st_reset(uint32_t tr, int32_t kk);
static void home_key(uint32_t k)
{
    uint32_t tr = set.sel, i;
    int32_t kk = k == H_K1 ? 0 : k == H_K2 ? 1 : k == H_K3 ? 2 : k == H_K4 ? 3 : -1;
    if (k == H_PMC || k == H_PMK) {                   /* the play mode, from anywhere (HOME held) */
        set.playmode = (uint8_t)(k == H_PMK ? PM_KEYS : PM_CHORD);
        set_dirty = 1;
        all_keys_up();
        h_dirty = 1;
        app_say("PLAY MODE", k == H_PMK ? "KEYS" : "CHORDS");
        return;
    }
    if (k == H_ALL) {
        ge_forget(tr, SYN_EDIT_NONE);
        for (i = 0; i < CR_NCTL; i++)
            set.ctl[tr][i] = 0;
        set_dirty = 1;
        sound_again(tr);
        app_say("RESET ALL", ROLE_NAME[ROLE(tr)]);
    } else if (kk < 0 && k != H_PAGE) {
        return;
    } else if (ED_SEC(ui.sec)) {
        st_reset(tr, kk);
    } else if (ui.sec == S_HOME && ui.page[S_HOME] == P_CRYSTAL) {
        for (i = 0; i < CR_NCTL; i++)                 /* (K2..K4: ctl[0..2]) */
            if (kk < 0 || i + 1u == (uint32_t)kk)
                set.ctl[tr][i] = 0;
        if (kk <= 0)                                  /* (K1: the gem's own two effects again) */
            gem_set(tr, set.crystal[tr]);
        set_dirty = 1;
        ctl_apply_all();
        app_say(kk > 0 ? ctl_word(tr, (uint32_t)kk) : kk == 0 ? CRYSTAL(tr)->name : "CRYSTAL", kk == 0 ? "AS THE GEM" : "OFF");
    } else {
        app_say("RESET", "ON CRYSTAL EDIT ENV LFO");
    }
}

static void arp_text(uint32_t tr, uint32_t pg, uint32_t k, char *w, int32_t *bar)
{
    const uint8_t *a = set.arp[tr % NT];
    w[0] = 0;
    *bar = -1;
    if (pg == 2u) {                                   /* GROOVE (arp.c AX_*) */
        static const char *const RN[4] = {"OFF", "x2", "x3", "x4"};
        if (k == 0u) {
            uint32_t v = AX_GET(a[SYN_ARP_ORDER], 1, 15u);
            if (!v)
                text_cat(w, "OFF");
            else {
                int_text((int32_t)(v * 100u / 15u), w);
                text_cat(w, "%");
                *bar = (int32_t)(v * 127u / 15u);
            }
        } else if (k == 1u) {
            int_text(ARP_EVERY[AX_GET(a[SYN_ARP_ORDER], 5, 3u)], w);
        } else if (k == 2u)
            text_cat(w, RN[AX_GET(a[SYN_ARP_HOLD], 1, 3u)]);
        else {
            uint32_t v = 8u - AX_GET(a[SYN_ARP_HOLD], 3, 7u);
            int_text((int32_t)(v * 100u / 8u), w);
            text_cat(w, "%");
            *bar = (int32_t)(v * 127u / 8u);
        }
    } else if (pg == 0u) {
        if (k == 0u)
            text_cat(w, ROLE(tr) == CR_DRUMS ? "- (DRUMS)" : ARP_MODE_N[arp_mode_at(a[SYN_ARP_MODE])]);
        else if (k == 1u)
            text_cat(w, ARP_RATE_N[a[SYN_ARP_RATE] % ARP_NRATE]);
        else if (k == 2u) {
            int_text(a[SYN_ARP_OCT], w);              /* (the card's name says OCTAVES; "2 OCTAVES" was clipped) */
        } else {
            int_text((int32_t)((a[SYN_ARP_GATE] * 100u + 63u) / 127u), w);
            text_cat(w, "%");
            *bar = a[SYN_ARP_GATE];
        }
    } else {
        if (k == 0u) {
            int_text(a[SYN_ARP_SWING], w);
            text_cat(w, "%");
            *bar = a[SYN_ARP_SWING] * 127 / 100;
        } else if (k == 1u) {
            int_text((int32_t)((a[SYN_ARP_PROB] * 100u + 63u) / 127u), w);
            text_cat(w, "%");
            *bar = a[SYN_ARP_PROB];
        } else if (k == 2u)
            text_cat(w, a[SYN_ARP_HOLD] & 1u ? "ON" : "OFF");
        else
            text_cat(w, a[SYN_ARP_ORDER] & 1u ? "PLAYED" : "PITCH");
    }
}
static const char *const ARP_KNOB_N[3][4] = {{"MODE", "RATE", "OCTAVES", "GATE"}, {"SWING", "CHANCE", "HOLD", "ORDER"},
                                             {"ACCENT", "EVERY", "RATCHET", "RATCH %"}};
static const char *const AROW_N[3] = {"ARP", "FEEL", "GROOVE"};   /* ARP's rows (the user, 2026-11-29: a section of settings is one
                                                         * page of rows, as GLO; SELECT the row lit) */
#define NAROW 3u

/* K1..K4 on an ARP page: a choice a detent; GATE, CHANCE 4 a detent, SWING 2 */
static void arp_knob(uint32_t tr, uint32_t pg, uint32_t k, int32_t e)
{
    uint8_t *a = set.arp[tr % NT];
    char w[24];
    int32_t bar, d = e > 0 ? 1 : -1;
    if (pg == 2u) {
        if (k == 0u)
            AX_PUT(a[SYN_ARP_ORDER], 1, 15u, clamp((int32_t)AX_GET(a[SYN_ARP_ORDER], 1, 15u) + e, 0, 15));
        else if (k == 1u)
            AX_PUT(a[SYN_ARP_ORDER], 5, 3u, wrapn(AX_GET(a[SYN_ARP_ORDER], 5, 3u), d, 4u));
        else if (k == 2u)
            AX_PUT(a[SYN_ARP_HOLD], 1, 3u, wrapn(AX_GET(a[SYN_ARP_HOLD], 1, 3u), d, 4u));
        else
            AX_PUT(a[SYN_ARP_HOLD], 3, 7u, clamp((int32_t)AX_GET(a[SYN_ARP_HOLD], 3, 7u) - e, 0, 7));
    } else if (pg == 0u) {
        if (k == 0u)
            a[SYN_ARP_MODE] = ARP_MODES[wrapn(arp_mode_at(a[SYN_ARP_MODE]), d, ARP_NMODES)];
        else if (k == 1u)
            a[SYN_ARP_RATE] = ARP_RATES[wrapn(arp_rate_at(a[SYN_ARP_RATE]), d, ARP_NRATE)];
        else if (k == 2u)
            a[SYN_ARP_OCT] = (uint8_t)(1u + wrapn(a[SYN_ARP_OCT] - 1u, d, 4u));
        else
            a[SYN_ARP_GATE] = (uint8_t)clamp(a[SYN_ARP_GATE] + 4 * e, 1, 127);
    } else {
        if (k == 0u)
            a[SYN_ARP_SWING] = (uint8_t)clamp(a[SYN_ARP_SWING] + 2 * e, 0, 100);
        else if (k == 1u)
            a[SYN_ARP_PROB] = (uint8_t)clamp(a[SYN_ARP_PROB] + 4 * e, 0, 127);
        else if (k == 2u)
            a[SYN_ARP_HOLD] ^= 1u;
        else
            a[SYN_ARP_ORDER] ^= 1u;
    }
    set_dirty = 1;
    arp_set(tr, a, snd[tr % NT].arp_pat, snd[tr % NT].arp_more);
    arp_text(tr, pg, k, w, &bar);
    app_say(ARP_KNOB_N[pg % NAROW][k & 3u], w);
}

/* GLO (the user, 2026-11-29: one page, was GLO SPACE MENU): rows of four as EDIT's, SELECT the row lit, K1..K4 its
 * four. TIME; SPACE; KEYS (the keys' velocity as played or fixed, its curve, the fixed level; LEDS, Yehnah's MENU >
 * LEDS); CPU (the audio's CPU now, the worst half, the dropouts, the voices cut: any knob resets them) */
static uint32_t leds_level(void) { return 5u - (set.leds_dn > 5u ? 0u : set.leds_dn); }
enum { GR_TIME, GR_SPACE, GR_KEYS, GR_PLAY, GR_CPU, GR_LOOK, NGROW };
#define GLO_CELLS (NGROW * 4u - 3u)               /* (LOOK, the last page, has THEME alone) */
static const char *const GROW_N[NGROW] = {"TIME", "SPACE", "KEYS", "PLAY", "CPU", "LOOK"};
static const char *const PM_NAME[PM_N] = {"CHORD", "KEYS"};
static const char *const LOAD_NAME[3] = {"FULL", "LITE", "ECO"};   /* (voice.c sys_load: how much of the CPU the heavy parts may take) */
static const char *const GLO_N[NGROW][4] = {{"TEMPO", "SWING", "CLICK", "COUNT-IN"}, {"SIZE", "TONE", "COLOUR", "MASTER"},
                                            {"VELOCITY", "CURVE", "FIXED AT", "LEDS"}, {"MODE", "SHUFFLE", "LOAD", "PRESS BEND"},
                                            {"CPU", "PEAK", "DROPOUTS", "VOICES CUT"}, {"THEME", "", "", ""}};
static uint32_t cpu_xr0;                          /* (CPU: the dropouts' count at the reset) */
static uint32_t key_vel(uint32_t k) { return set.vel_fixed ? set.vel_level : touch_vel(k); }   /* a key's velocity */
static void glo_cell(uint32_t row, uint32_t k, char *w, int32_t *bar)   /* GLO's setting: its word, a 0..127 bar */
{
    uint32_t pk, cut;
    w[0] = 0;
    *bar = -1;
    switch (row * 4u + (k & 3u)) {
    case GR_TIME * 4u + 0u: int_text(set.tempo, w); break;
    case GR_TIME * 4u + 1u: int_text(set.swing, w); text_cat(w, " %"); break;
    case GR_TIME * 4u + 2u: text_cat(w, set.click ? "ON" : "OFF"); break;
    case GR_TIME * 4u + 3u: text_cat(w, set.countin ? "ON" : "OFF"); break;
    case GR_SPACE * 4u + 0u: int_text(set.size, w); *bar = set.size; break;
    case GR_SPACE * 4u + 1u: int_text(set.tone, w); *bar = set.tone; break;
    case GR_SPACE * 4u + 2u: text_cat(w, COLOUR_NAME[set.colour]); break;
    case GR_SPACE * 4u + 3u: master_text(w); break;
    case GR_KEYS * 4u + 0u: text_cat(w, set.vel_fixed ? "FIXED" : "PLAYED"); break;
    case GR_KEYS * 4u + 1u:
        if (set.vel_curve > 0)
            text_cat(w, "+");
        int_text(set.vel_curve, w + (set.vel_curve > 0));
        break;
    case GR_KEYS * 4u + 2u: int_text(set.vel_level, w); *bar = set.vel_level; break;
    case GR_KEYS * 4u + 3u: int_text((int32_t)leds_level(), w); break;
    case GR_PLAY * 4u + 0u: text_cat(w, PM_NAME[set.playmode % PM_N]); break;
    case GR_PLAY * 4u + 1u: int_text(set.shuffle, w); text_cat(w, " %"); break;
    case GR_PLAY * 4u + 2u: text_cat(w, LOAD_NAME[synth_get_load() % 3u]); break;
    case GR_PLAY * 4u + 3u: text_cat(w, ui.pbend ? "ON" : "OFF"); break;
    case GR_CPU * 4u + 0u: int_text((int32_t)plat_cpu_pct(), w); text_cat(w, "%"); break;
    case GR_LOOK * 4u + 0u: text_cat(w, th_light ? "LIGHT" : "DARK"); break;
    default:
        synth_load_stats(&pk, &cut);
        int_text((int32_t)(k == 1u ? pk : k == 2u ? plat_xruns() - cpu_xr0 : cut), w);
        if (k == 1u)
            text_cat(w, "%");
        break;
    }
}
static void glo_turn(uint32_t row, uint32_t k, int32_t e)   /* K1..K4 on GLO's lit row */
{
    char t[24];
    k &= 3u;
    switch (row) {
    case GR_TIME:
        if (k == 0u) {
            tempo_step(e);
            return;
        }
        if (k == 1u) {
            set.swing = (uint8_t)clamp(set.swing + e, 50, 75);
            seq_swing(set.swing);
        } else if (k == 2u) {
            set.click = (uint8_t)!set.click;
            seq_click(set.click);
        } else {
            set.countin = (uint8_t)!set.countin;
            seq_countin(set.countin);
        }
        break;
    case GR_SPACE: space_knob(k, e); return;
    case GR_PLAY:                                 /* MODE: CHORD, KEYS (the held notes let go, the maps again); SHUFFLE: the off eighths late */
        if (k == 1u) {
            set.shuffle = (uint8_t)clamp(set.shuffle + e, 50, 75);
            seq_shuffle(set.shuffle);
            set_dirty = 1;
            break;
        }
        if (k == 3u) {                            /* PRESS BEND: the octave keys by pressure (not saved; on at power-on) */
            ui.pbend = (uint8_t)(e > 0);
            break;
        }
        if (k == 2u) {                            /* LOAD: FULL, LITE, ECO (the heavy parts lighten while they sound) */
            synth_set_load((uint32_t)clamp((int32_t)synth_get_load() + (e > 0 ? 1 : -1), 0, 2));
            set_dirty = 1;
            break;
        }
        if (k)
            return;
        set.playmode = (uint8_t)wrapn(set.playmode, e > 0 ? 1 : -1, PM_N);
        all_keys_up();
        h_dirty = 1;
        break;
    case GR_KEYS:
        if (k == 0u)
            set.vel_fixed = (uint8_t)!set.vel_fixed;
        else if (k == 1u) {
            set.vel_curve = (int8_t)clamp(set.vel_curve + e, -5, 5);
            touch_curve(set.vel_curve);
        } else if (k == 2u)
            set.vel_level = (uint8_t)clamp(set.vel_level + e, 1, 127);
        else
            set.leds_dn = (uint8_t)(5 - clamp((int32_t)leds_level() + e, 0, 5));
        break;
    case GR_LOOK:
        th_light = (uint8_t)(e > 0);
        break;
    default:                                      /* CPU: the peak, dropouts and voices cut from now */
        cpu_xr0 = plat_xruns();
        synth_load_reset();
        app_say("CPU", "RESET");
        return;
    }
    set_dirty = 1;
    glo_cell(row, k, t, &(int32_t){0});
    app_say(GLO_N[row][k], t);
}

/* THE STRIP (the user's new menu, 2026-12-22; after ASSIST's): EDIT ENV LFO, GLO, ARP. A section has PAGES (its button again:
 * the next, round). All a section's pages are one row of settings: SELECT scrolls it, across the pages too, K1..K4 are the four
 * lit ones, the tab lit is the page they are on; the button jumps a page (the user, 2026-12-22: every page the same). EDIT ENV LFO's
 * pages are the page groups, ALLOY's EDIT a page for each slot first (to the last used one, and one free). */
#define ST_PAGES 32u
static struct { uint32_t n, key, tag; uint8_t cnt[ST_PAGES], first[ST_PAGES], np, ns, fresh; } st_it;   /* EDIT ENV LFO's row: its length and each page's (no list is kept: SRAM; st_walk finds one) */
static uint32_t st_np(uint32_t tr);
static uint32_t st_pcur(uint32_t tr);
static int st_on(void) { return ED_SEC(ui.sec) || ui.sec == S_GLO || ui.sec == S_ARP; }
static void st_dirty(void) { st_it.fresh = 0; }
static uint32_t st_sx(void) { return ED_SEC(ui.sec) ? (uint32_t)(ui.sec - S_EDIT) : ui.sec == S_GLO ? SYN_NEP : SYN_NEP + 1u; }
static uint32_t ed_nslots(uint32_t tr)               /* ALLOY's EDIT: the slot pages */
{
    uint32_t s, n = 1;
    const char *l;
    if (ui.sec != S_EDIT || !sl_alloy(tr))
        return 0;
    for (s = 0; s < 8u; s++) {
        const uint32_t ix = synth_edit_slotcell(tr, s, 0, &l);
        if (ix != SYN_EDIT_NONE && synth_edit_value(tr, ix))
            n = s + 2u;
    }
    if (ui.sl_on && ui.sl_r + 1u > n)                /* (the slot just turned OFF stays while it is shown) */
        n = ui.sl_r + 1u;
    return n > 8u ? 8u : n;
}
static void st_build(uint32_t tr);
static uint32_t st_np(uint32_t tr)                    /* the section's pages */
{
    if (ui.sec == S_GLO)
        return NGROW;
    if (ui.sec == S_ARP)
        return NAROW;
    st_build(tr);
    return st_it.np;
}
static uint32_t st_pcur(uint32_t tr)                  /* the page on */
{
    uint32_t k, cur;
    if (ui.sec == S_GLO)
        return ui.gl_c0 + 4u >= GLO_CELLS ? NGROW - 1u : (ui.gl_c0 + 1u) / 4u;
    if (ui.sec == S_ARP)
        return (ui.arp_c0 + 1u) / 4u;
    st_build(tr);
    if (sl_on(tr))
        return ui.sl_r;
    for (cur = k = st_it.ns; k < st_it.np; k++)
        if (st_it.first[k] <= ui.epg[ui.sec - S_EDIT])
            cur = k;
    return cur;
}
static void st_pname(uint32_t tr, uint32_t k, char *t)
{
    t[0] = 0;
    if (ui.sec == S_GLO) {
        text_cat(t, GROW_N[k % NGROW]);
    } else if (ui.sec == S_ARP) {
        text_cat(t, AROW_N[k % NAROW]);
    } else {
        st_build(tr);
        if (k < st_it.ns) {                           /* a slot: its number and module */
            const char *l;
            char m[16];
            const uint32_t ix = synth_edit_slotcell(tr, k, 0, &l);
            t[0] = (char)('1' + k);
            t[1] = ' ';
            t[2] = 0;
            if (ix != SYN_EDIT_NONE) {
                ge_text(tr, ix, m);
                text_cat(t, m);
            }
        } else if (k < st_it.np) {
            text_cat(t, ge_page_name(tr, ui.sec - S_EDIT, st_it.first[k]));
        }
    }
}
/* EDIT ENV LFO, page k's settings in order (ns: the slot pages before the groups). Setting `want` of the page: its index, label
 * and column (a slot's: slot << 8 | column; else 0xFF) given, `want` returned; past the last, the number there are */
static uint32_t st_page_walk(uint32_t tr, uint32_t k, uint32_t ns, uint32_t want, uint32_t *ix, const char **l, uint32_t *col)
{
    const uint32_t pg = ui.sec - S_EDIT;
    uint32_t c, n = 0;
    *ix = SYN_EDIT_NONE;
    *l = 0;
    *col = 0xFFu;
    if (k < ns) {
        for (c = 0; c < SYN_SLOT_COLS; c++) {
            const char *sl = 0;
            const uint32_t x = synth_edit_slotcell(tr, k, c, &sl);
            if (x == SYN_EDIT_NONE)
                continue;
            if (n == want) {
                *ix = x, *l = sl, *col = k << 8 | c;
                return n;
            }
            n++;
        }
    } else {
        const uint32_t rows = ge_pages(tr, pg), from = st_it.first[k];
        uint32_t p;
        for (p = from; p < rows && (p == from || sl_same(ge_page_name(tr, pg, p - 1u), ge_page_name(tr, pg, p))); p++) {
            const uint32_t cn = ge_cols(tr, pg, p) > 16u ? 16u : ge_cols(tr, pg, p);
            uint16_t x[16];
            const char *ls[16];
            ge_cols_at(tr, pg, p, 0, cn, x, ls);
            for (c = 0; c < cn; c++) {
                if (x[c] == SYN_EDIT_NONE)
                    continue;
                if (n == want) {
                    *ix = x[c], *l = ls[c];
                    return n;
                }
                n++;
            }
        }
    }
    return n;
}
/* The pages and their counts. Asked for many times a frame (every box and card), so kept: st_it.fresh until the loop comes
 * round again or a knob changes something (st_dirty), and only then is anything looked at */
static void st_build(uint32_t tr)
{
    uint16_t f[GR_MAX];
    uint32_t pg, key, tag, ns, ng, k, np, ix, col, n = 0;
    const char *l;
    if (!ED_SEC(ui.sec))
        return;
    pg = ui.sec - S_EDIT;
    tag = tr | (uint32_t)ui.sec << 4 | (uint32_t)set.inst[tr] << 8 | (uint32_t)set.preset[tr] << 16;
    if (st_it.fresh && tag == st_it.tag)
        return;
    st_it.fresh = 1;
    st_it.tag = tag;
    ns = ed_nslots(tr);
    key = (tr * 0x9E3779B1u ^ pg << 8 ^ ns << 12 ^ (uint32_t)set.inst[tr] << 20 ^ (uint32_t)set.preset[tr] << 26) * 0x01000193u;
    key = ((key ^ synth_edit_sig()) * 0x01000193u ^ (uint32_t)ROLE(tr) << 5) | 1u;   /* (bit 0: never 0) */
    if (key == st_it.key)
        return;
    st_it.key = key;
    ng = gr_scan(tr, pg, f);
    np = ns + ng - (ns ? 1u : 0u);                    /* (gr_scan's SLOTS entry is the slots' pages) */
    if (np > ST_PAGES)
        np = ST_PAGES;
    st_it.ns = (uint8_t)ns;
    st_it.np = (uint8_t)np;
    for (k = 0; k < np; k++) {
        st_it.first[k] = k < ns ? 0u : (uint8_t)f[k - ns + (ns ? 1u : 0u)];
        st_it.cnt[k] = (uint8_t)st_page_walk(tr, k, ns, 0xFFFFFFFFu, &ix, &l, &col);
        n += st_it.cnt[k];
    }
    st_it.n = n;
}
static uint32_t st_start(uint32_t tr, uint32_t k)     /* page k's first setting in the row */
{
    uint32_t i, at = 0;
    if (!ED_SEC(ui.sec))
        return k * 4u;
    st_build(tr);
    for (i = 0; i < k && i < st_it.np; i++)
        at += st_it.cnt[i];
    return at;
}
static uint32_t st_pageof(uint32_t tr, uint32_t i)    /* the page setting i is on */
{
    uint32_t k = 0;
    if (!ED_SEC(ui.sec))
        return i / 4u;
    st_build(tr);
    while (k + 1u < st_it.np && i >= st_it.cnt[k])
        i -= st_it.cnt[k++];
    return k;
}
static uint32_t st_walk(uint32_t tr, uint32_t i, uint32_t *ix, const char **l, uint32_t *col)   /* the row's setting i */
{
    const uint32_t k = st_pageof(tr, i);
    return st_page_walk(tr, k, st_it.ns, i - st_start(tr, k), ix, l, col);
}
static uint32_t st_n(uint32_t tr)
{
    if (ui.sec == S_GLO)
        return GLO_CELLS;
    if (ui.sec == S_ARP)
        return NAROW * 4u;
    st_build(tr);
    return st_it.n;
}
static uint32_t st_c0(uint32_t tr)                    /* the first lit setting */
{
    const uint32_t n = st_n(tr), top = n > 4u ? n - 4u : 0u;
    if (ED_SEC(ui.sec))
        return (uint32_t)clamp((int32_t)st_start(tr, st_pcur(tr)) + ui.eoff[ui.sec - S_EDIT], 0, (int32_t)top);
    {
        uint8_t *c = ui.sec == S_GLO ? &ui.gl_c0 : &ui.arp_c0;
        if (*c > top)
            *c = (uint8_t)top;
        return *c;
    }
}
static void st_show(uint32_t tr, uint32_t k)          /* EDIT ENV LFO: page k is the one on (the tab, RANDOM's keys, ALLOY's slot) */
{
    const uint32_t pg = ui.sec - S_EDIT, ns = ed_nslots(tr);
    uint16_t f[GR_MAX];
    if (k == st_pcur(tr))
        return;
    if (k < ns) {
        ui.sl_on = 1;
        ui.sl_r = (uint8_t)k;
    } else {
        if (pg == SYN_EP_SOUND)
            ui.sl_on = 0;
        gr_scan(tr, pg, f);
        ui.epg[pg] = (uint8_t)f[k - ns + (ns ? 1u : 0u)];
    }
    st_dirty();
    ui.redraw = 1;
    view_mark_head();
}
static void st_pgo(uint32_t tr, uint32_t k)           /* jump to page k */
{
    char t[24];
    st_dirty();
    if (ui.sec == S_GLO) {
        ui.gl_c0 = (uint8_t)(k * 4u);
    } else if (ui.sec == S_ARP) {
        ui.arp_c0 = (uint8_t)(k * 4u);
    } else {
        st_show(tr, k);
        ui.eoff[ui.sec - S_EDIT] = 0;
    }
    ui.redraw = 1;
    view_mark_head();
    st_pname(tr, k, t);
    app_say(t, "");
}
static void st_next(uint32_t tr)                      /* the section's button again: the next page, round */
{
    st_dirty();
    const uint32_t n = st_np(tr);
    if (n)
        st_pgo(tr, (st_pcur(tr) + 1u) % n);
}
static void st_select(uint32_t tr, int32_t e)         /* SELECT: along the row, stopping at the ends (turned fast: three a detent) */
{
    static uint32_t last_at;
    const uint32_t now = plat_ms(), n = (st_dirty(), st_n(tr));
    const int32_t top = n > 4u ? (int32_t)n - 4 : 0, v = clamp((int32_t)st_c0(tr) + (now - last_at < 70u ? e * 3 : e), 0, top);
    char t[24], w[24], a[8];
    last_at = now;
    if (ED_SEC(ui.sec)) {                             /* (the tab: the first lit's page at the start, the last lit's at the end) */
        const uint32_t k = st_pageof(tr, (uint32_t)(v + (top ? (v * 3 + top / 2) / top : 0)));
        const int32_t off = v - (int32_t)st_start(tr, k);
        st_show(tr, k);
        ui.eoff[ui.sec - S_EDIT] = (int8_t)clamp(off, -127, 127);
    } else if (ui.sec == S_GLO) {
        ui.gl_c0 = (uint8_t)v;
    } else {
        ui.arp_c0 = (uint8_t)v;
    }
    w[0] = 0;
    int_text(v + 1, w);
    text_cat(w, "-");
    int_text(v + 4 < (int32_t)n ? v + 4 : (int32_t)n, a);
    text_cat(w, a);
    st_pname(tr, st_pcur(tr), t);
    app_say(t, w);
}
/* setting i: its label, its word, a 0..127 bar (-1 none); EDIT ENV LFO's the setting's index, else SYN_EDIT_NONE */
static uint32_t st_item(uint32_t tr, uint32_t i, const char **l, char *w, int32_t *bar)
{
    w[0] = 0;
    *bar = -1;
    if (ui.sec == S_GLO) {
        *l = GLO_N[i / 4u % NGROW][i & 3u];
        glo_cell(i / 4u % NGROW, i & 3u, w, bar);
        return SYN_EDIT_NONE;
    }
    if (ui.sec == S_ARP) {
        *l = ARP_KNOB_N[i / 4u % NAROW][i & 3u];
        arp_text(tr, i / 4u % NAROW, i & 3u, w, bar);
        return SYN_EDIT_NONE;
    }
    {
        uint32_t ix, col;
        st_walk(tr, i, &ix, l, &col);
        if (ix != SYN_EDIT_NONE)
            ge_text(tr, ix, w);
        return ix;
    }
}
static void st_knob(uint32_t tr, uint32_t k, int32_t e)   /* K1..K4: the four lit settings */
{
    static uint32_t last_at[4];
    const uint32_t now = plat_ms(), n = (st_dirty(), st_n(tr)), i = st_c0(tr) + k;
    const int fast = now - last_at[k & 3u] < 40u;
    uint32_t vb, ix, col;
    const char *l;
    char t[24];
    last_at[k & 3u] = now;
    if (i >= n)
        return;
    if (ui.sec == S_GLO) {
        glo_turn(i / 4u, i & 3u, e);
        return;
    }
    if (ui.sec == S_ARP) {
        arp_knob(tr, i / 4u, i & 3u, e);
        return;
    }
    st_walk(tr, i, &ix, &l, &col);
    {                                                 /* (the page turned is the one on: its settings may come and go, the lit four stay) */
        const uint32_t pk = st_pageof(tr, i), c0 = i - k;
        const int32_t off = (int32_t)c0 - (int32_t)st_start(tr, pk);
        st_show(tr, pk);
        ui.eoff[ui.sec - S_EDIT] = (int8_t)clamp(off, -127, 127);
    }
    vb = synth_edit_voices(tr);
    if (ge_turn(tr, ix, e, fast) < 0) {
        app_say("EDITS FULL", "HOLD HOME TO RESET");
        return;
    }
    if (synth_edit_voices(tr) != vb) {                /* (ALLOY: the voices follow the patch) */
        ed_voices_say(tr);
        return;
    }
    ge_text(tr, ix, t);
    app_say(l ? l : "", t);
}
static void st_reset(uint32_t tr, int32_t kk)         /* HOME held, EDIT ENV LFO: K1..K4 the card's setting, PAGE (kk -1) the page's */
{
    const uint32_t n = (st_dirty(), st_n(tr)), c0 = st_c0(tr);
    uint32_t i, m = 0, done = 0, ix, col;
    const char *l;
    uint16_t was[48];                                     /* (the page as it was: a reset TYPE changes what follows it) */
    const uint32_t cur = st_pcur(tr), from = st_start(tr, cur), to = from + st_it.cnt[cur];
    for (i = 0; i < n && m < 48u; i++)
        if (kk < 0 ? i >= from && i < to : i == c0 + (uint32_t)kk) {
            st_walk(tr, i, &ix, &l, &col);
            was[m++] = (uint16_t)ix;
        }
    for (i = 0; i < m; i++)
        if (was[i] != SYN_EDIT_NONE && ge_touched(tr, was[i])) {
            ge_forget(tr, was[i]);
            done++;
        }
    if (done)
        sound_again(tr);
    app_say(kk < 0 ? "RESET PAGE" : "RESET", done ? "AS THE PRESET" : "NOT EDITED");
}


/* ------------------------------------------------------------------- the SAVE pages (song/song.c) --- */
static const char *const SA3_N[NSA3] = {"-", "LOAD", "CLEAR", "ERASE"};
static const char *const SA4_N[NSA4] = {"-", "SAVE"};
static void sec_letter(uint32_t s, char *t) { t[0] = (char)('A' + s % APP_NSECT); t[1] = 0; }
static void end_text(uint32_t e, char *t)         /* a song's END */
{
    t[0] = 0;
    if (e == SONG_FOREVER)
        text_cat(t, "LOOP");
    else if (e >= 2u) {
        t[0] = 'x';
        int_text((int32_t)e, t + 1);
    } else
        text_cat(t, "STOP");
}
static uint32_t end_step(uint32_t v, int32_t d)   /* STOP x2 .. x8 LOOP */
{
    uint32_t i = v == SONG_FOREVER ? 8u : v >= 2u && v <= 8u ? v - 1u : 0u;
    i = wrapn(i, d, 9u);
    return i == 8u ? SONG_FOREVER : i ? i + 1u : 0u;
}
static int song_editing_refused(void)             /* a song playing: its rows stay */
{
    if (ch.running && !ch.loop) {
        app_say("STOP TO EDIT", "");
        return 1;
    }
    return 0;
}
static void proj_step(int32_t e)                  /* the project (PROJECT's and ARRANGE's K1) */
{
    char t[4] = {'P', 0, 0, 0};
    if (song_busy()) {
        app_say("PROJECT", "STOP FIRST");
        return;
    }
    sidx.cur = (uint8_t)((sidx.cur + (e > 0 ? 1u : APP_NPROJ - 1u)) % APP_NPROJ);
    sidx_dirty = 1;
    live.cur = -1;                                    /* (the music is the last project's) */
    ui.arr_row = song_cur()->n;
    ui.trim_row = 0;
    t[1] = (char)('1' + sidx.cur);
    app_say("PROJECT", t);
}
static void song_card(uint32_t pg, uint32_t k, char *w)   /* the SAVE pages' cards' words */
{
    const song_t *g = song_cur();
    char t[8];
    w[0] = 0;
    if (k == 0u && pg != P_TRIM) {
        text_cat(w, "PROJECT ");
        w[8] = (char)('1' + sidx.cur);
        w[9] = 0;
    } else if (pg == P_PROJECT) {
        if (k == 1u) {
            sec_letter(ui.sg_sect, w);
            text_cat(w, live.cur == (int8_t)ui.sg_sect ? " NOW" : sec_is_used(ui.sg_sect) ? " USED" : " EMPTY");
        } else if (k == 2u) {
            text_cat(w, SA3_N[ui.sg_act3 % NSA3]);
            if (ui.sg_act3)
                text_cat(w, " OCT+");
        } else {
            text_cat(w, SA4_N[ui.sg_act4 % NSA4]);
            if (ui.sg_act4)
                text_cat(w, " OCT+");
        }
    } else if (pg == P_ARRANGE) {
        if (k == 3u) {
            if (ui.arr_row >= g->n)
                text_cat(w, "END");
            else {
                text_cat(w, "ROW ");
                int_text(ui.arr_row + 1, t);
                text_cat(w, t);
            }
        } else if (ui.arr_row >= g->n && g->n) {
            if (k == 1u)
                end_text(g->end, w);
        } else if (k == 1u) {
            sec_letter(ui.arr_sect, w);
        } else {
            w[0] = 'x';
            int_text(ui.arr_bars, w + 1);
        }
    } else if (k == 0u) {
        text_cat(w, ROLE_NAME[ROLE(ui.trim_tr)]);
        t[0] = ' ';
        t[1] = (char)('1' + ui.trim_tr % NT);
        t[2] = 0;
        text_cat(w, t);
    } else if (!g->n) {
        if (k == 1u)
            text_cat(w, "NO ROWS");
    } else {
        const song_row_t *r = &g->row[ui.trim_row % g->n];
        if (k == 1u) {
            sec_letter(r->sec, w);
            text_cat(w, " ");
            int_text(ui.trim_row % g->n + 1, t);
            text_cat(w, t);
            text_cat(w, "/");
            int_text(g->n, t);
            text_cat(w, t);
        } else {
            int_text(r->cut[ui.trim_tr % NT][k - 2u], w);
            text_cat(w, " BARS");
        }
    }
}
static const char *const SONG_KNOB_N[NSONGP][4] = {{"PROJECT", "SECT", "LOAD", "SAVE"}, {"PROJECT", "SECT", "TIMES", "ROW"},
                                                   {"TRACK", "PART", "CUT START", "CUT END"}};
static void song_knob(uint32_t pg, uint32_t k, int32_t e)
{
    song_t *g = song_cur();
    char w[24];
    pg %= NSONGP;
    k &= 3u;
    if (k == 0u && pg != P_TRIM) {
        proj_step(e);
        return;
    }
    if (pg == P_PROJECT) {
        if (k == 1u)
            ui.sg_sect = (uint8_t)((ui.sg_sect + (e > 0 ? 1u : APP_NSECT - 1u)) % APP_NSECT);
        else if (k == 2u) {
            ui.sg_act3 = (uint8_t)wrapn(ui.sg_act3, e > 0 ? 1 : -1, NSA3);
            ui.sg_act4 = 0;
        } else {
            ui.sg_act4 = (uint8_t)wrapn(ui.sg_act4, e > 0 ? 1 : -1, NSA4);
            ui.sg_act3 = 0;
        }
    } else if (pg == P_ARRANGE) {
        if (k == 3u)
            ui.arr_row = (uint8_t)wrapn(ui.arr_row, e, g->n + 1u);
        else if (ui.arr_row >= g->n && g->n) {    /* END: K2 */
            if (k != 1u || song_editing_refused())
                return;
            g->end = (uint8_t)end_step(g->end, e > 0 ? 1 : -1);
            sidx_dirty = 1;
        } else if (k == 1u)
            ui.arr_sect = (uint8_t)((ui.arr_sect + (e > 0 ? 1u : APP_NSECT - 1u)) % APP_NSECT);
        else if (e < 0 && ui.arr_bars <= 1u && ui.arr_row < g->n) {   /* TIMES below x1: delete the row? */
            if (!song_editing_refused()) {
                ui.ask = ASK_DELROW;
                app_say("DELETE ROW?", "OCT+ YES");
            }
            return;
        } else
            ui.arr_bars = (uint8_t)clamp((int32_t)ui.arr_bars + e, 1, SONG_BARS);
    } else {
        if (k == 0u) {
            ui.trim_tr = (uint8_t)((ui.trim_tr + (e > 0 ? 1u : NT - 1u)) % NT);
        } else if (!g->n) {
            app_say("TRIM", "NO ROWS");
            return;
        } else if (k == 1u) {
            ui.trim_row = (uint8_t)clamp((int32_t)(ui.trim_row % g->n) + e, 0, g->n - 1);
        } else {                                  /* the cuts: from the next bar, while it plays too */
            song_row_t *r = &g->row[ui.trim_row % g->n];
            uint32_t f, a = r->cut[ui.trim_tr % NT][0], b = r->cut[ui.trim_tr % NT][1];
            if (k == 2u)
                a = (uint32_t)clamp((int32_t)a + e, 0, (int32_t)r->bars - (int32_t)b);
            else
                b = (uint32_t)clamp((int32_t)b + e, 0, (int32_t)r->bars - (int32_t)a);
            r->cut[ui.trim_tr % NT][0] = (uint8_t)a;
            r->cut[ui.trim_tr % NT][1] = (uint8_t)b;
            sidx_dirty = 1;
            f = plat_lock();
            if (ch.running && !ch.loop && ch.cfg.n == g->n)
                ch.cfg.row[ui.trim_row % g->n] = *r;
            plat_unlock(f);
            if (a + b >= r->bars) {
                app_say(SONG_KNOB_N[pg][k], "MUTED");
                return;
            }
        }
    }
    song_card(pg, k, w);
    app_say(SONG_KNOB_N[pg][k], w);
}
static void song_oct_up(void)                     /* OCT+ on the SAVE pages */
{
    song_t *g = song_cur();
    char b[2];
    sec_letter(ui.sg_sect, b);
    if (ui.page[S_SONG] == P_ARRANGE) {           /* SECT x TIMES as a row after the one on (on END: at the end) */
        uint32_t n = g->n, at, i;
        if (song_editing_refused())
            return;
        if (n >= SONG_ROWS) {
            app_say("16 ROWS", "");
            return;
        }
        at = ui.arr_row < n ? ui.arr_row + 1u : n;
        for (i = n; i > at; i--)
            g->row[i] = g->row[i - 1u];
        memset(&g->row[at], 0, sizeof g->row[at]);
        g->row[at].sec = (uint8_t)(ui.arr_sect % APP_NSECT);
        g->row[at].bars = (uint8_t)ui.arr_bars;
        g->n++;
        ui.arr_row = (uint8_t)at;
        sidx_dirty = 1;
        app_say("INSERTED", "");
        return;
    }
    if (ui.page[S_SONG] != P_PROJECT) {
        octave_step(1);
        return;
    }
    if (ui.sg_act4 == SA_SAVE) {
        if (!sec_save(ui.sg_sect))
            app_say("SAVED", b);
    } else if (ui.sg_act3 == SA_LOAD) {
        (void)song_jump(ui.sg_sect);
    } else if (ui.sg_act3 == SA_CLEAR) {
        if (!sec_is_used(ui.sg_sect)) {
            app_say(b, "IS EMPTY");
        } else {
            ui.ask = ASK_CLEARSEC;
            app_say("CLEAR SECTION?", "OCT+ YES");
        }
        return;
    } else if (ui.sg_act3 == SA_ERASE) {
        ui.ask = ASK_ERASE;
        app_say("ERASE PROJECT?", "OCT+ YES");
        return;
    } else {
        app_say("TURN K3 OR K4", "");
        return;
    }
    ui.sg_act3 = ui.sg_act4 = 0;
}
static const char *ask_text(void)                 /* the question asked */
{
    switch (ui.ask) {
    case ASK_ROLE: return "CLEAR THE TRACK?";
    case ASK_DELROW: return "DELETE THE ROW?";
    case ASK_ERASE: return "ERASE THE PROJECT?";
    case ASK_CLEARSEC: return "CLEAR THE SECTION?";
    case ASK_UREPLACE:
    case ASK_UDELETE: {                           /* (the slot asked about: "REPLACE U4 WITH THIS SOUND?", "DELETE U4?") */
        static char q[32];
        char n[8];
        int_text((int32_t)ui.pick, n);
        q[0] = 0;
        text_cat(q, ui.ask == ASK_UREPLACE ? "REPLACE U" : "DELETE U");
        text_cat(q, n);
        text_cat(q, ui.ask == ASK_UREPLACE ? " WITH THIS SOUND?" : "?");
        return q;
    }
    default: return "CLEAR ALL TRACKS?";
    }
}
static void ask_answer(uint32_t a, int yes)       /* OCT+ yes, OCT- no */
{
    song_t *g = song_cur();
    char b[2];
    sec_letter(ui.sg_sect, b);
    if (a == ASK_ROLE) {                          /* a role over a recorded track: cleared? */
        if (yes) {
            seq_clear(set.sel);
            role_set(set.sel, ui.pick);
        } else {
            app_say("ROLE", "KEPT");
        }
    } else if (a == ASK_DELROW) {
        if (yes && ui.arr_row < g->n && !song_editing_refused()) {
            uint32_t i;
            for (i = ui.arr_row; i + 1u < g->n; i++)
                g->row[i] = g->row[i + 1u];
            g->n--;
            sidx_dirty = 1;
            app_say("ROW", "DELETED");
        } else {
            app_say("ROW", "KEPT");
        }
    } else if (a == ASK_ERASE) {
        if (yes && !proj_erase(sidx.cur))
            app_say("ERASED", "");
        else if (!yes)
            app_say("ERASE", "NO");
        ui.sg_act3 = 0;
    } else if (a == ASK_UREPLACE || a == ASK_UDELETE) {
        pr_ask_answer(set.sel, a, yes);
    } else if (a == ASK_CLEARSEC) {
        if (yes && !sec_clear(sidx.cur, ui.sg_sect))
            app_say("CLEARED", b);
        else if (!yes)
            app_say("CLEAR", "NO");
        ui.sg_act3 = 0;
    } else if (yes) {
        seq_clear_all();
        app_say("CLEARED", "ALL");
    } else {
        app_say("CLEAR ALL", "NO");
    }
}
static void play_pressed(void)                    /* PLAY: stop; or the song, a section's preview, the loop */
{
    char b[2];
    if (seq_playing()) {
        seq_play(0);
        song_stopped();
        app_say("STOP", "");
        return;
    }
    sec_letter(ui.sg_sect, b);
    if (ui.sec == S_SONG && ui.page[S_SONG] == P_PROJECT && sec_is_used(ui.sg_sect)) {
        if (!song_preview(ui.sg_sect))
            app_say("PLAY", b);
    } else if ((ui.sec == S_SONG && ui.page[S_SONG] != P_PROJECT) || live.mode) {
        (void)song_start();
    } else {
        seq_play(1);
        app_say("PLAY", "");
    }
}

static void knob(uint32_t i, int32_t e)           /* K1..K4 on the page shown */
{
    char t[24];
    uint32_t tr = set.sel;
    if (fx_held()) {
        fx_knob(tr, i, e);
    } else if (st_on()) {
        st_knob(tr, i, e);
    } else if (ui.sec == S_SEQ) {
        sp_knob(tr, ui.page[S_SEQ], i, e);
    } else if (ui.sec == S_SONG) {
        song_knob(ui.page[S_SONG], i, e);
    } else if (ui.sec == S_SCL && ui.page[S_SCL] >= 1u) {   /* CHORD: K1 the notes the bend keys bend, K2 their range, K3 the glide, K4 its time */
        if (i == 0u) {
            ui.bsel = (uint8_t)clamp((int32_t)ui.bsel + e, 0, 8);
            app_say("BEND", BSEL_N[ui.bsel]);
        } else if (i == 1u) {
            ui.brng = (uint8_t)clamp((int32_t)ui.brng + e, 0, 3);
            app_say("RANGE", BRNG_N[ui.brng]);
        } else if (i == 2u) {
            ui.gmode = (uint8_t)clamp((int32_t)ui.gmode + e, 0, 2);
            glide_stop();
            app_say("GLIDE", GMODE_N[ui.gmode]);
        } else {
            ui.gtime = (uint8_t)clamp((int32_t)ui.gtime + e, 0, 3);
            synth_glide_time(GTIME_MS[ui.gtime]);
            app_say("GLIDE TIME", GTIME_N[ui.gtime]);
        }
        if (ui.bends)
            bend_apply();
    } else if (ui.sec == S_SCL) {
        if (i == 0u)
            set_step(e);
        else if (i == 1u)
            root_step(e);
        else if (i == 2u)
            kmode_step(tr, e);
        else
            base_step(tr, e);
    } else if (ui.page[S_HOME] == P_PRESETS) {
        pr_knob(tr, i, e);
    } else if (ui.page[S_HOME] == P_TRACKS) {         /* TRACKS (Yehnah's): ROLE, MUTE, LENGTH, the tempo */
        if (i == 0u)
            role_step(tr, e);
        else if (i == 1u)
            mute_step(tr, e);
        else if (i == 2u)
            length_step(tr, e);
        else
            tempo_step(e);
    } else if (ui.page[S_HOME] == P_ASSIST) {         /* ASSIST: the axis, its word, the amount, MORE / LESS */
        as_knob(tr, i, e);
    } else if (ui.page[S_HOME] == P_MIXER) {          /* MIXER (Yehnah's, SPACE for her DJ FILT): the track's LEVEL,
                                                       * PAN, MUTE, SPACE (its send) */
        if (i == 0u)
            level_step(tr, e);
        else if (i == 1u)
            pan_step(tr, e);
        else if (i == 2u)
            mute_step(tr, e);
        else
            send_step(tr, e);
    } else if (i == 0u) {                             /* CRYSTAL: K1 the gem, a step a detent */
        crystal_step(tr, e, 0);
        ui.touched = 0;
        ui.touched_at = plat_ms();
    } else {                                          /* .. K2..K4: ctl[0..2] */
        static uint32_t last_at[4];
        uint8_t *v = &set.ctl[tr][i - 1u];
        uint32_t now = plat_ms(), dt = now - last_at[i];
        last_at[i] = now;
        if (i == 1u)                                  /* PATTERN: a choice a detent, OFF then ten x 3 */
            *v = (uint8_t)wrapn(*v, e > 0 ? 1 : -1, CR_STEPS + 1u);
        else                                          /* the amounts: 4 a detent (0 .. 127 in 32), 8 turned fast
                                                       * (detents under 40 ms apart: 16 of them) */
            *v = (uint8_t)clamp(*v + (dt < 40u ? 8 : 4) * e, 0, 127);
        set_dirty = 1;
        ctl_apply_all();
        ui.touched = (uint8_t)i;
        ui.touched_at = plat_ms();
        ctl_text(tr, i, t);
        app_say(ctl_word(tr, i), t);
    }
}

/* SELECT off the strip: the section's pages, round. ASSIST is a row inside that walk (the user, 2026-12-22): SELECT scrolls
 * its words, and turned past either end goes on to the next page. Walked into forwards it starts at its first word,
 * backwards at its last */
static void page_select(int32_t e)
{
    const int32_t np = SEC_NP[ui.sec], top = (int32_t)(as_n() - AS_LIT);
    int32_t p = ui.page[ui.sec];
    if (ui.sec == S_HOME && p == P_ASSIST) {
        if (e > 0 ? (int32_t)as_c0() < top : as_c0() > 0u) {
            as_select(e);
            return;
        }
        e = e > 0 ? 1 : -1;
    }
    if (np < 2)
        return;
    p = ((p + e) % np + np) % np;
    ui.page[ui.sec] = (uint8_t)p;
    if (ui.sec == S_HOME && p == P_ASSIST)
        ui.as_c = (uint8_t)(e > 0 ? 0 : top);
    ui.redraw = 1;
    app_say(PAGE_N[ui.sec][p], "");
}

static void section_go(uint32_t s)                /* a section's button: its page; again, its next one, round */
{
    if (ui.sec == s && st_on()) {
        st_next(set.sel);
        return;
    }
    if (ui.sec == s)
        ui.page[s] = (uint8_t)((ui.page[s] + 1u) % SEC_NP[s]);
    ui.sec = (uint8_t)s;
    ui.redraw = 1;
    if (st_on()) {
        char t[24];
        st_pname(set.sel, st_pcur(set.sel), t);
        app_say(t, "");
    } else {
        app_say(PAGE_N[s][ui.page[s]], "");
    }
}

static void lights(void);

static void input(void)
{
    pr_flush(0);                                      /* (PRESETS: a sound walked to loads when the knob rests) */
    if (ui.sec == S_HOME && ui.page[S_HOME] == P_PRESETS)
        pr_build_step(400);                           /* (.. and a sort goes on a step a frame, here, between the draws) */
    uint32_t keys, btn = plat_buttons(), k, now = plat_ms();
    int32_t e;
    touch_poll();                                     /* the sensed keys' presses, velocities and pressure */
    if ((ui.pbend && (ui.bends & (1u << K_OCTDN | 1u << K_OCTUP))) || (ui.bends & (1u << K_VIB | 1u << K_TREM)))
        bend_apply();                                 /* (PRESS BEND: the pressure moves; the vibrato and the tremolo wobble) */
    keys = touch_keys();
    if (ui.rec_t && !ui.layer && now - ui.rec_t >= HOLD_MS) {   /* REC held: its layer */
        ui.layer = 1;
        ui.redraw = 1;
    }
    if (ui.home_t && !ui.hlayer && !ui.layer && now - ui.home_t >= HOLD_MS) {   /* HOME held: its layer */
        ui.hlayer = 1;
        ui.redraw = 1;
    }
    if (sq_ui.t && !sq_ui.layer && !ui.layer && !ui.hlayer && now - sq_ui.t >= HOLD_MS) {   /* SEQ held: the clears */
        sq_ui.layer = 1;
        ui.redraw = 1;
    }
    sp_poll();
    for (k = 0; k < NKEYS; k++) {                     /* key 0 is F3 */
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) {
            if (ui.layer || ui.hlayer || sq_ui.layer) {
                ui.layer_keys |= bit;
                if (ui.layer)
                    layer_key(k);
                else if (ui.hlayer)
                    home_key(k);
                else
                    sp_layer_key(k);
            } else {
                key_down(k, key_vel(k));
            }
        } else if (!(keys & bit) && (ui.keys & bit)) {
            if (ui.layer_keys & bit)
                ui.layer_keys &= ~bit;
            else
                key_up(k);
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (ui.ask && k != B_OCTUP && k != B_OCTDN)
            continue;
        if (k == B_HOME)
            ui.home_t = now ? now : 1u;               /* a tap on release; held, the HOME layer */
        else if (k == B_SEL)
            section_go(S_SCL);
        else if (k == B_GLO)
            section_go(S_GLO);
        else if (k == B_FX)
            ui.redraw = 1;                            /* (held: K3 K4 the effects, the cards show them; a tap nothing) */
        else if (k == B_EDIT)
            section_go(S_EDIT);
        else if (k == B_ENV)
            section_go(S_ENV);
        else if (k == B_LFO)
            section_go(S_LFO);
        else if (k == B_SEQ)
            sq_ui.t = now ? now : 1u;                 /* a tap on release (its pages); held, the clears */
        else if (k == B_PLAY) {
            play_pressed();
        } else if (k == B_REC)
            ui.rec_t = now ? now : 1u;                /* a tap on release; held, the layer */
        else if (k == B_OCTUP || k == B_OCTDN) {
            if (ui.ask) {
                uint32_t a = ui.ask;
                ui.ask = 0;
                ask_answer(a, k == B_OCTUP);
            } else if (ED_SEC(ui.sec) && synth_edit_on_random(set.sel, ui.sec - S_EDIT, ed_page(set.sel, ui.sec - S_EDIT)) && !((btn >> B_OCTUP & 1u) && (btn >> B_OCTDN & 1u))) {
                if (k == B_OCTUP)                     /* (the RANDOM page: OCT+ rolls, OCT- goes back to the roll before, as IDEA's throw and back) */
                    roll_new(set.sel);
                else
                    roll_back(set.sel);
            } else if (ui.sec == S_SEQ && ui.page[S_SEQ] == P_IDEA && !((btn >> B_OCTUP & 1u) && (btn >> B_OCTDN & 1u))) {
                if (k == B_OCTUP)
                    ia_throw();
                else
                    ia_back();
            } else if (ui.sec == S_HOME && ui.page[S_HOME] == P_ASSIST && !((btn >> B_OCTUP & 1u) && (btn >> B_OCTDN & 1u))) {
                as_do(set.sel, k == B_OCTDN);
            } else if (ui.sec == S_HOME && ui.page[S_HOME] == P_PRESETS && pr_type == PR_USER && pr_act && k == B_OCTUP &&
                       !(btn >> B_OCTDN & 1u)) {
                pr_act_do(set.sel);                   /* (PRESETS, USER: OCT+ does the ACTION) */
            } else if ((btn >> B_OCTUP & 1u) && (btn >> B_OCTDN & 1u)) {
                octave_step(0);
            } else if (k == B_OCTUP && ui.sec == S_SONG) {
                song_oct_up();
            } else {
                octave_step(k == B_OCTUP ? 1 : -1);
            }
        } else if (k == B_ARP) {
            section_go(S_ARP);
        } else if (k == B_SAVE) {
            ui.save_t = now ? now : 1u;           /* a tap on release (its pages); held, the sound kept */
        }
    }
    if ((ui.btn & ~btn) >> B_FX & 1u)                  /* FX let go: the cards back to the page's own */
        ui.redraw = 1;
    if (ui.rec_t && !(btn >> B_REC & 1u)) {           /* REC let go: a tap arms or disarms; after the layer nothing */
        if (!ui.layer) {
            if (seq_armed() >= 0) {
                seq_arm(-1);
                app_say("REC", "OFF");
            } else {
                seq_arm(set.sel);
                app_say("REC", ROLE_NAME[ROLE(set.sel)]);
            }
        }
        if (ui.layer && ui.nqc >= 2u)                 /* two or more sections in the hold: a quick chain */
            song_chain(ui.qc, ui.nqc);
        ui.nqc = 0;
        ui.rec_t = 0;
        ui.layer = 0;
        ui.redraw = 1;
    }
    if (ui.home_t && !(btn >> B_HOME & 1u)) {         /* HOME let go: a tap its page; after the layer nothing */
        if (!ui.hlayer && !ui.ask)
            section_go(S_HOME);
        ui.home_t = 0;
        if (ui.hlayer) {
            ui.hlayer = 0;
            ui.redraw = 1;
        }
    }
    if (ui.save_t && now - ui.save_t >= HOLD_MS) {    /* SAVE held: the track's sound into a new user preset (a roll kept) */
        ui.save_t = 0;
        if (!ui.ask && !ui.layer && !ui.hlayer) {
            pr_flush(1);
            pr_save_new(set.sel);
            ui.redraw = 1;
        }
    }
    if (ui.save_t && !(btn >> B_SAVE & 1u)) {         /* SAVE let go: a tap its pages */
        if (!ui.ask)
            section_go(S_SONG);
        ui.save_t = 0;
    }
    if (sq_ui.t && !(btn >> B_SEQ & 1u)) {            /* SEQ let go: a tap its pages; after the layer nothing */
        if (!sq_ui.layer && !ui.ask)
            section_go(S_SEQ);
        sq_ui.t = 0;
        if (sq_ui.layer) {
            sq_ui.layer = 0;
            ui.redraw = 1;
        }
    }
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0)
            continue;
        ui.redraw = 1;
        if (k == EN_ALGO && FM1B_BLE_CENTRAL && sh.looking) {
            btdev_choose(btdev_pick() + e);
            ble_device_say();
        } else if (k == EN_PRESET && ui.sec == S_HOME && ui.page[S_HOME] == P_PRESETS && !ui.ask && !ui.layer) {
            pr_walk(set.sel, e);                      /* (PRESETS: down its list, as filtered and sorted) */
        } else if (k == EN_PRESET) {                  /* the track's sound, on any page */
            uint32_t tr = set.sel;                    /* (its instrument's presets, then on into the next one's) */
            int32_t p = (int32_t)set.preset[tr], st = e < 0 ? -1 : 1, n;
            uint32_t guard = 0;
            for (n = e < 0 ? -e : e; n > 0; n--)
                do {                                  /* (a step: past the presets that don't fit the role) */
                    p += st;
                    if (p < 0) {
                        set.inst[tr] = (uint8_t)inst_next(tr, set.inst[tr], -1);
                        p += (int32_t)synth_npresets(INST(tr)->engine);
                    } else if (p >= (int32_t)synth_npresets(INST(tr)->engine)) {
                        set.inst[tr] = (uint8_t)inst_next(tr, set.inst[tr], 1);
                        p = 0;
                    }
                } while (!pst_fits(ROLE(tr), set.inst[tr], (uint32_t)p) && ++guard < 4096u);
            set.preset[tr] = (uint8_t)p;
            track_sound(tr);
            ctl_apply_all();
            set_dirty = 1;
            app_say("PRESET", synth_preset_name(INST(tr)->engine, set.preset[tr]));
        } else if (k == EN_ALGO) {                    /* the track, round */
            track_select((uint32_t)((((int32_t)set.sel + e) % NT + NT) % NT));
        } else if (k == EN_SELECT) {                  /* along the page's settings; else the section's pages */
            if (!ui.ask && !ui.layer) {
                if (st_on())
                    st_select(set.sel, e);
                else
                    page_select(e);
            }
        } else if (!ui.ask) {
            knob(k - EN_K1, e);
        }
    }
    if (hk_now_n != ui.seen_now) {                    /* the chords played back */
        ui.seen_now = hk_now_n;
        if (cur_chord != hk_now_id) {
            cur_chord = hk_now_id;
            ctl_apply_all();                          /* (the chord's tension: strain) */
        }
        if (view_shown())                             /* (the lattice page: the chord's rows only) */
            view_mark_head();
        else
            ui.redraw = 1;
    }
    if (hk_map_n != ui.seen_map) {
        ui.seen_map = hk_map_n;
        if (map_chord != hk_map_id) {
            map_chord = hk_map_id;
            h_dirty = 1;
        }
    }
    if (seq_passes() != ui.seen_pass) {
        ui.seen_pass = seq_passes();
        app_say("REC", "PASS DONE");
    }
    if (h_dirty) {
        harmony_maps();
        if (!view_shown())                            /* (the lattice page shows no key maps) */
            ui.redraw = 1;
    }
    if ((keys != ui.keys || btn != ui.btn) && !view_shown())   /* (the lattice page: the keys' readings move all the
                                                                * time on the device; its own changes ask for themselves) */
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    lights();
}

void app_input_only(void) { input(); }

/* ---------------------------------------------------------------------------------------- the lights --- */
/* The lights, as Yehnah's (ui_input.c ui_leds and harp_leds, the user's, 2026-11-24): a key is lit, at the mid level,
 * in the glow, breathing, or dark; the unlit buttons in the idle glow. GLO MENU's LEDS 0 .. 5 is Yehnah's MENU > LEDS:
 * 0 no idle glow (the keys' own maps still show), 1 the faint pulse alone, 2 .. 5 the idle glow at the mid level,
 * brighter each, the mid keys a level above it (base: plat_glow_level, plat_lights_hi) */
enum { KL_DARK, KL_GLOW, KL_MID, KL_LIT, KL_BREATH };
/* key k's light for the selected track, held keys turned round (lit: the glow, else lit) */
static uint32_t key_role_light(uint32_t k)
{
    uint32_t l, held = ui.keys >> k & 1u;
    if (plain_keys(set.sel)) {                        /* KEYS: every key the glow (the system LED level), a held
                                                       * key lit */
        return held ? KL_LIT : KL_GLOW;
    }
    switch (ROLE(set.sel)) {
    case CR_BASSR:
    case CR_LEADR:                                    /* tier 1 lit, tier 2 the mid level, tier 3 the glow */
        l = h_map[set.sel].lvl[k];
        if (held)
            return l == 3u ? KL_GLOW : h_map[set.sel].note[k] >= 0 ? KL_LIT : KL_DARK;
        return l == 3u ? KL_LIT : l == 2u ? KL_MID : l == 1u ? KL_GLOW : KL_DARK;
    case CR_DRUMS:                                    /* every key a drum: lit */
        return held ? KL_GLOW : KL_LIT;
    default:
        return KL_DARK;
    }
}
/* CHORDS: Yehnah's HARP map. The chord keys lit (each the glow while down), the plate dark with a wave running up its
 * keys from the lowest to the top in 0.75 s and back (a bright head, a tail of two behind it: mid, then the glow; it
 * stops while a plate key is down and starts up again from the last one hit); LATCH lit while on, the glow while off;
 * the bend keys in the glow, lit while held; the chord the sequencer plays on this track as if held, its plate notes
 * lit */
static void harp_lights(uint32_t *lit, uint32_t *glow, uint32_t *mid)
{
    static uint32_t t0, prev, held, last_i;
    uint32_t k, i, plate = 0, chords = 0, bends = 0, down = ui.keys, latch = 1u << K_LATCH, wave = 0, pc = 0, pp = 0;
    uint8_t nt[SYN_NPLATE];
    synth_chord_plate(cur_chord, set.root, nt);
    for (k = 0; k < SYN_CHORDS_A_SET; k++)
        chords |= 1u << k;
    for (i = 0; i < SYN_NPLATE; i++)
        if (nt[i])
            plate |= 1u << PLATE_K[i];
    bends = 1u << K_OCTDN | 1u << K_OCTUP | 1u << K_VIB | 1u << K_TREM | 1u << K_DBL;
    *glow = chords | latch | (bends & ~(1u << K_OCTDN | 1u << K_OCTUP));   /* (the two bend keys breathe, below) */
    *mid = 0;
    if (plate) {
        uint32_t n = (uint32_t)__builtin_popcount(plate), ph, j = 0, nw = down & plate, add = nw & ~prev;
        int32_t pos, d;
        prev = nw;
        if (add) {                                    /* the newest hit: its place among the plate's keys */
            for (k = 31u; !(add >> k & 1u); k--) {}
            last_i = (uint32_t)__builtin_popcount(plate & ((1u << k) - 1u));
        }
        if (nw) {
            held = 1;
        } else {
            if (held) {                               /* let go: up again from that note */
                held = 0;
                t0 = plat_ms() - (n > 1u ? last_i * 750u / (n - 1u) : 0u);
            }
            ph = (plat_ms() - t0) % 1500u;
            pos = (int32_t)((ph < 750u ? ph : 1500u - ph) * (n - 1u) * 256u / 750u);
            for (k = 0; k < NKEYS; k++) {
                if (!(plate >> k & 1u))
                    continue;
                d = pos - (int32_t)(j++ * 256u);
                if (ph >= 750u)                       /* going down: the tail is the keys above the head */
                    d = -d;
                if (d >= -128 && d < 128)
                    wave |= 1u << k;
                else if (d >= 128 && d < 384)
                    *mid |= 1u << k;
                else if (d >= 384 && d < 640)
                    *glow |= 1u << k;
            }
        }
    }
    if (seq_playing() && hk_trk_id[set.sel]) {        /* (the sequencer's chord: as held; its plate notes lit) */
        uint32_t id = hk_trk_id[set.sel] - 1u, nn = hk_trk_n[set.sel];
        for (k = 0; k < SYN_CHORDS_A_SET; k++)
            if (chord_id(k) == id)
                pc |= 1u << k;
        for (i = 0; i < SYN_NPLATE; i++) {
            uint32_t x = (uint32_t)clamp((int32_t)nt[i] + 12 * set.oct[set.sel], 0, 127), q;
            for (q = 0; nt[i] && q < nn; q++)
                if (hk_trk_nt[set.sel][q] == x)
                    pp |= 1u << PLATE_K[i];
        }
    }
    chords &= ~pc;
    wave |= pp;
    *lit = (chords & ~down) | wave | (ui.latch_on ? latch : 0u) | (bends & down);
    {                                                 /* the bend keys breathe against each other: one at its brightest as the other is at its dimmest */
        const uint32_t ph = plat_ms() % 3000u, lv = (ph < 1500u ? ph : 3000u - ph) * 4u / 1501u;   /* 0..3 */
        const uint32_t bk[2] = {K_OCTDN, K_OCTUP};
        for (i = 0; i < 2u; i++) {
            const uint32_t l = i ? 3u - lv : lv, bit = 1u << bk[i];
            if (down & bit)
                continue;
            if (l == 3u)
                *lit |= bit;
            else if (l == 2u)
                *mid |= bit;
            else if (l == 1u)
                *glow |= bit;
        }
    }
}

static uint32_t key_light(uint32_t k)              /* (the host's klK) key k's light now: KL_DARK .. KL_BREATH */
{
    uint32_t lit, glow, mid;
    if (ui.layer || !CR_CHORDY(ROLE(set.sel)) || plain_keys(set.sel))
        return ui.layer ? KL_DARK : key_role_light(k);
    harp_lights(&lit, &glow, &mid);
    return lit >> k & 1u ? KL_LIT : mid >> k & 1u ? KL_MID : glow >> k & 1u ? KL_GLOW : KL_DARK;
}

static void lights(void)
{
    static const uint8_t HAL[6] = {0, 1, 0, 3, 4, 2};   /* (Yehnah's leds_hal: LEDS 0 .. 5 as the driver's levels) */
    static int32_t hal_was = -1;
    uint32_t k, i, lit = 0, mid = 0, glow = 0, br = 0, b = ui.btn, bbr = 0, lvl = leds_level(), idle, hal, nm, nd;
    if (ui.layer) {                                   /* REC held: its keys breathe, those switched on lit; REC
                                                       * breathes */
        for (i = 0; i < NLAYER; i++) {
            k = LAYER_K[i];
            int sec = i >= LAYER_SEC0 && i < LAYER_SEC0 + APP_NSECT;
            if ((k == L_MODE && set.recmode == SQ_ONCE) || (k == L_BLE && !set.ble_off) || (k == L_FOLLOW && set.rec_follow) ||
                (k == L_SONG && live.mode) || (k == L_SREC && live.srec) || (sec && live.cur == (int8_t)(i - LAYER_SEC0)))
                lit |= 1u << k;                       /* (a section: playing lit, saved breathing, empty dark) */
            else if (!sec || sec_is_used(i - LAYER_SEC0))
                br |= 1u << k;
        }
        bbr = 1u << B_REC;
    } else if (sq_ui.layer) {                         /* SEQ held: the clears' keys breathe, SEQ too */
        for (i = 0; i < NSLAYER; i++)
            br |= 1u << SLAYER_K[i];
        bbr = 1u << B_SEQ;
    } else if (CR_CHORDY(ROLE(set.sel)) && !plain_keys(set.sel)) {
        harp_lights(&lit, &glow, &mid);
    } else {
        for (k = 0; k < NKEYS; k++) {
            uint32_t l = key_role_light(k);
            lit |= (uint32_t)(l == KL_LIT) << k;
            mid |= (uint32_t)(l == KL_MID) << k;
            glow |= (uint32_t)(l == KL_GLOW) << k;
        }
    }
    b |= 1u << SEC_BTN[ui.sec];                       /* the section shown */
    if (fx_held())
        b |= 1u << B_FX;
    if (seq_armed() >= 0)
        b |= 1u << B_REC;
    if (set_dirty)
        b |= 1u << B_SAVE;
    if (seq_recording())
        b |= 1u << B_PLAY;                            /* (PLAY red while recording, green while playing) */
    else if (seq_playing())
        b |= LED_PLAY_GREEN;
    b &= ~bbr;
    idle = lvl ? ((1u << NB) - 1u) & ~bbr : 0u;       /* (LEDS 0: no idle glow) */
    if (seq_playing() || seq_recording())
        idle &= ~(1u << B_PLAY);
    hal = ui.layer || sq_ui.layer ? (lvl == 1u ? 5u : 2u) : HAL[lvl];   /* (a held layer's: the top glow, Yehnah's leds_hal_now) */
    if ((int32_t)hal != hal_was) {
        plat_glow_level(hal);
        hal_was = (int32_t)hal;
    }
    nd = glow & ~(br | lit);
    nm = mid & ~(br | lit);
    plat_lights(b, lit & ~br, idle, nd, 2);
    plat_lights_mid(lvl >= 2u ? idle & ~b : 0u, lvl >= 2u ? nd | nm : nm);
    plat_lights_hi(0, lvl >= 2u ? nm : 0u);
    plat_lights_breath(bbr, br);
}

/* ---------------------------------------------------------------------------------------- the screen --- */
#include "view.c"                                     /* the crystal view and the CRYSTAL page over it, PRESETS too */
#include "splash.c"                                   /* the power-on film over the lattice */

#if CHRYS_DEVBENCH
/* the device's cost table (CPU-AUDIT.md Phase 0; synth/bench_dev.c): timed at power-on, shown until a key or a
 * button, then the splash. Only in tools/bench/devbench.sh's build */
static uint8_t bn_show;
static void bn_draw(void)
{
    static const char *nm[60];
    static uint32_t tv[60];
    uint32_t n = synth_devbench(nm, tv, 60), y, q, h = VW_BAND;
    char t[24], w[12];
    for (q = 0; q < NT; q++)                          /* (the parts' own sounds again: the table played on them) */
        track_sound(q);
    for (y = 0; y < 240u; y += h) {
        cv_begin(240, h, C_BLACK);
        cv_oy = -(int32_t)y;
        cv_text(8, 4, &FONT_T, CHRYS_DEVBENCH == 2 ? "CYCLES; FM6: % (A KEY: ON)" : CHRYS_DEVBENCH == 3 ? "ALLOY MODULES, 4 NOTES: %" : CHRYS_DEVBENCH == 4 ? "ALLOY ROLLS L M H: X MAX A MEAN C UNITS"  : "% OF A CORE  (A KEY: ON)",
                C_WHITE);
        for (q = 0; q < n; q++) {
            int32_t x = 4 + (int32_t)(q / 15u) * 59, yy = 20 + (int32_t)(q % 15u) * 14;
            if (yy + 16 < (int32_t)y || yy > (int32_t)(y + h))
                continue;
            t[0] = 0;
            text_cat(t, nm[q]);
            text_cat(t, " ");
            int_text((int32_t)(tv[q] / 10u), w);
            text_cat(t, w);
            text_cat(t, ".");
            int_text((int32_t)(tv[q] % 10u), w);
            text_cat(t, w);
            cv_text(x, yy, &FONT_T, t, q < 31u ? RGB(255, 200, 90) : q < 33u ? C_WHITE : RGB(140, 230, 170));
        }
        cv_blit(0, y);
    }
}
#endif

/* every page is drawn over the selected track's lattice (view.c; the user, 2026-11-23) */
static int view_shown(void) { return 1; }

static void draw(void) { view_draw(); }

/* a screen reader that has just started listening (or asks) hears the page */
static void speak(void)
{
    char t[96], n[24];
    if (ann_on() && ann_where()) {
        t[0] = 0;
        text_cat(t, APP_NAME ". ");
        text_cat(t, CRYSTAL(set.sel)->name);
        text_cat(t, ". ");
        text_cat(t, ROLE_NAME[ROLE(set.sel)]);
        text_cat(t, ", ");
        text_cat(t, synth_preset_name(INST(set.sel)->engine, set.preset[set.sel]));
        text_cat(t, ". CHORD ");
        synth_chord_name(cur_chord, set.root, n);
        text_cat(t, n);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

void app_ui_init(void)
{
    ui.brng = 2;                                      /* (the bend keys: an octave; the glide 0.3 s, off) */
    ui.gtime = 1;
    ui.pbend = 1;                                     /* (PRESS BEND on) */
    ui.sl_on = 1;                                     /* (ALLOY's EDIT opens on its first slot) */
    static uint8_t booted;
    touch_on(1);                                      /* velocity and pressure: the keys' readings on */
    seq_undo_forget();                                /* (a restore or a resource transfer may have used UNDO's buffer) */
    if (!booted) {                                    /* the first time: the splash's film (later: a restore's
                                                       * screen again, the page at once) */
        booted = 1;
#if CHRYS_DEVBENCH
        bn_draw();
        bn_show = 1;
        return;
#endif
        spl_start();
        if (spl_on)
            return;
    }
    lcd_fill(0, 0, 240, 240, th_col(C_BLACK));
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t cpu_at, last_cpu, last_xr, last_pk, last_cut;
    uint32_t pk, cut;
    uint32_t now = plat_ms(), tr, cpu = plat_cpu_pct(), xr = plat_xruns();
    input();
    guitar_repeat(now);
    crystal_tick();
    speak();
    ble_dev_poll();
#if CHRYS_DEVBENCH
    if (bn_show) {                                    /* the cost table: a key or a button, then the splash */
        if (!(ui.keys || ui.btn))
            return;
        bn_show = 0;
        spl_start();
        if (!spl_on) {
            lcd_fill(0, 0, 240, 240, th_col(C_BLACK));
            ui.redraw = 1;
        }
    }
#endif
    if (spl_on) {                                     /* the splash's film; touched, over (and the page drawn) */
        int touched = ui.keys || ui.btn || ui.redraw || sh_redraw;
        if (spl_tick(touched))
            return;
        lcd_fill(0, 0, 240, 240, th_col(C_BLACK));
    }
    synth_assist_settle(set.sel, ui.sec == S_HOME && ui.page[S_HOME] == P_ASSIST);   /* (a preview not of this part on this page goes) */
    for (tr = 0; tr < NT; tr++) {                     /* the playhead moved, a pattern changed */
        int32_t st = seq_step(tr);
        if (st != ui.steps_seen[tr] || seq_count(tr) != ui.cnt_seen[tr]) {
            ui.steps_seen[tr] = st;
            ui.cnt_seen[tr] = seq_count(tr);
            if (vw_page() == PG_TRACKS)               /* (TRACKS: the patterns' rows) */
                vw_mark(PG_PAT, VW_CARDS - 2 - PG_PAT);
            else if (vw_seq_page(vw_page()) && tr == set.sel)   /* (SEQ's pages: the roll) */
                vw_mark(PG_PAT, VW_CARDS - 2 - PG_PAT);
        }
    }
    if ((uint8_t)seq_playing() != ui.playing_seen || (uint8_t)(seq_recording() | (seq_armed() >= 0) << 1 |
                                                                 seq_counting() << 2) != ui.rec_seen) {
        ui.playing_seen = (uint8_t)seq_playing();
        ui.rec_seen = (uint8_t)(seq_recording() | (seq_armed() >= 0) << 1 | seq_counting() << 2);
        if (view_shown())                             /* (the lattice page: the tempo's colour, its row) */
            view_mark_bar();
        else
            ui.redraw = 1;
    }
    synth_load_stats(&pk, &cut);
    if (now - cpu_at >= 500u &&
        (cpu + 2u <= last_cpu || cpu >= last_cpu + 2u || xr != last_xr || pk != last_pk || cut != last_cut)) {
        cpu_at = now;
        last_cpu = cpu;
        last_xr = xr;
        last_pk = pk;
        last_cut = cut;
        vw_mark(PG_INFO - 2, 17);                     /* (the CPU, on the pages of four values; GLO's CPU row: its
                                                       * signature) */
    }
    if (sh.msg_until && now >= sh.msg_until) {
        sh.msg_until = 0;
        if (view_shown())                             /* (the lattice page: the message sat in the head) */
            view_mark_head();
        else
            ui.redraw = 1;
    }
    if (sh_redraw && !ui.redraw && view_shown()) {    /* (a message on the lattice page: the head only) */
        sh_redraw = 0;
        view_mark_head();
    }
    if (ui.redraw || sh_redraw) {
        ui.redraw = 0;
        sh_redraw = 0;
        draw();
    } else if (view_shown()) {                        /* the lattice page moves: a strip a frame */
        view_anim();
    }
}

#ifdef PLAT_HOST
/* the host simulator's checks (the tests' "expect WHAT N") */
static uint32_t app_epg[3];                       /* (the host's "epg SEC PAGE COL": what expect epgn / epgcols / epgix ask about) */
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "track"))
        *got = set.sel;
    else if (!strcmp(what, "chord"))                  /* the current chord: its place in its set (1..12) */
        *got = (int)(cur_chord % SYN_CHORDS_A_SET) + 1;
    else if (!strcmp(what, "mapchord"))
        *got = (int)(map_chord % SYN_CHORDS_A_SET) + 1;
    else if (!strcmp(what, "set"))
        *got = set.chord_set;
    else if (!strncmp(what, "brole", 5))              /* broleJ: the selected track's bend role J (0 lowest 1 highest 2 third 3 fifth 4 colour): its note + 1, 0 none */
        *got = (int)synth_bend_role(set.sel, (uint32_t)atoi(what + 5));
    else if (!strcmp(what, "pmask"))                  /* part 0's held notes, a bit a note from 40 */
        *got = (int)synth_part_mask(0);
    else if (!strcmp(what, "pvoices"))                /* the selected track's voice cap */
        *got = (int)synth_part_voices(set.sel);
    else if (!strncmp(what, "keynote", 7))             /* keynoteK / keylvlK: the selected BASS / LEAD track's key K: its note (-1 none), its tier level (3 lit .. 0) */
        *got = follows(set.sel) ? h_map[set.sel].note[atoi(what + 7) % CR_NKEYS] : -2;
    else if (!strncmp(what, "keylvl", 6))
        *got = follows(set.sel) ? h_map[set.sel].lvl[atoi(what + 6) % CR_NKEYS] : -2;
    else if (!strcmp(what, "stepcur"))                /* SEQ's cursor step (0 based) */
        *got = sq_ui.cur;
    else if (!strcmp(what, "root"))
        *got = set.root;
    else if (!strcmp(what, "note"))
        *got = last_note;
    else if (!strcmp(what, "octave"))
        *got = set.oct[set.sel];
    else if (!strcmp(what, "preset"))
        *got = set.preset[set.sel];
    else if (!strcmp(what, "kmode"))
        *got = set.kmode[set.sel];
    else if (!strcmp(what, "latch"))
        *got = ui.latch_on;
    else if (!strcmp(what, "scale"))                  /* the set's scale, pitch class bits */
        *got = h_scale;
    else if (!strncmp(what, "tier", 4))               /* tierN: the selected track's tier of pitch class N */
        *got = h_tier[tier_role(set.sel)][atoi(what + 4) % 12];
    else if (!strncmp(what, "kn", 2))                 /* knK: the note key K plays (BASS, LEAD, DRUMS), -1 none */
        *got = (int)key_note(set.sel, (uint32_t)atoi(what + 2) % NKEYS);
    else if (!strncmp(what, "kl", 2))                 /* klK: key K's light, 0 dark, 1 the glow, 2 mid, 3 lit */
        *got = (int)key_light((uint32_t)atoi(what + 2) % NKEYS);
    else if (!strcmp(what, "leds"))                   /* GLO's LEDS, 0 .. 5 */
        *got = (int)leds_level();
    else if (!strcmp(what, "velfixed"))               /* GLO's KEYS: the velocity fixed, its level, the curve */
        *got = set.vel_fixed;
    else if (!strcmp(what, "vellevel"))
        *got = set.vel_level;
    else if (!strcmp(what, "velcurve"))
        *got = set.vel_curve;
    else if (!strcmp(what, "keyvel"))                 /* .. key 0's velocity as a press would play it */
        *got = (int)key_vel(0);
    else if (!strcmp(what, "playing"))
        *got = seq_playing();
    else if (!strcmp(what, "armed"))
        *got = seq_armed();
    else if (!strcmp(what, "rec"))
        *got = seq_recording();
    else if (!strncmp(what, "nev", 3))                /* nevT: track T's events */
        *got = (int)seq_count((uint32_t)atoi(what + 3) % NT);
    else if (!strncmp(what, "evat", 4))               /* evatT: track T's latest event's start tick */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 4) % NT);
        uint32_t i, m = 0;
        for (i = 0; i < p->n; i++)
            m = p->ev[i].at > m ? p->ev[i].at : m;
        *got = (int)m;
    }
    else if (!strncmp(what, "evhash", 6))             /* evhashT: a hash of track T's events (a throw's groove: two differ) */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 6) % NT);
        uint32_t i, h = 2166136261u;
        for (i = 0; i < p->n; i++)
            h = (h ^ (p->ev[i].at * 31u + p->ev[i].val)) * 16777619u;
        *got = (int)(h & 0x7FFFFFFu);
    }
    else if (!strncmp(what, "kicklock", 8))          /* kicklockT: the % of track T's events that start on a step track 3 has a kick (lane BD or kick keys) on; -1 none */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 8) % NT), *d = seq_pat(3);
        uint32_t i, j, on = 0;
        for (i = 0; i < p->n; i++)
            for (j = 0; j < d->n; j++) {
                uint32_t v = d->ev[j].val, kick = v & SYN_KEY_FLAG ? (v & 31u) < 4u : (v & 7u) == SYN_BD;
                if (kick && d->ev[j].at / SQ_TPS % seq_steps(3) == p->ev[i].at / SQ_TPS % seq_steps(3)) {
                    on++;
                    break;
                }
            }
        *got = p->n ? (int)(on * 100u / p->n) : -1;
    }
    else if (!strncmp(what, "ncrash", 6))             /* ncrashT: track T's crash key hits (key 17), and ntomT: its tom keys (20 .. 25) */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 6) % NT);
        uint32_t i, c = 0;
        for (i = 0; i < p->n; i++)
            c += (p->ev[i].val & SYN_KEY_FLAG) && (p->ev[i].val & 31u) == 17u;
        *got = (int)c;
    }
    else if (!strncmp(what, "ntom", 4))
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 4) % NT);
        uint32_t i, c = 0;
        for (i = 0; i < p->n; i++)
            c += (p->ev[i].val & SYN_KEY_FLAG) && (p->ev[i].val & 31u) >= 20u && (p->ev[i].val & 31u) <= 25u;
        *got = (int)c;
    }
    else if (!strncmp(what, "nkey", 4))               /* nkeyT: track T's events that are key hits (SYN_KEY_FLAG), not lanes' */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 4) % NT);
        uint32_t i, c = 0;
        for (i = 0; i < p->n; i++)
            c += (p->ev[i].val & SYN_KEY_FLAG) != 0u;
        *got = (int)c;
    }
    else if (!strncmp(what, "evdump", 6))             /* evdumpT: prints track T's events to stdout (track, role, tick, len, note, in the sounding chord of the first CHORDS track, the chord's name); test only */
    {
        uint32_t t = (uint32_t)atoi(what + 6) % NT, i, c, ct = NT;
        const sq_pat_t *p = seq_pat(t);
        for (c = 0; c < NT; c++)
            if (ROLE(c) == CR_CHORDS || ROLE(c) == CR_GUITAR) {
                ct = c;
                break;
            }
        for (i = 0; i < p->n; i++) {
            const sq_ev_t *e = &p->ev[i];
            int in = -1;
            char nm[16] = "-";
            if (ct < NT && !(e->kind & 0x7Fu) && !(e->val & SYN_KEY_FLAG)) {
                const sq_pat_t *q = seq_pat(ct);
                uint32_t k, best = 0xFFFFu, id = 0, nn;
                uint8_t nt[6];
                for (k = 0; k < q->n; k++)
                    if (q->ev[k].at <= e->at && (best == 0xFFFFu || q->ev[k].at >= q->ev[best].at))
                        best = k;
                if (best != 0xFFFFu) {
                    id = q->ev[best].val;
                    nn = synth_chord_notes(SQ_ID(id), set.root, nt);
                    in = 0;
                    for (k = 0; k < nn; k++)
                        in |= nt[k] % 12u == e->val % 12u;
                    synth_chord_name(SQ_ID(id), set.root, nm);
                }
            }
            printf("EV t%u role%u at%u len%u val%u in%d %s\n", t, ROLE(t), e->at, e->len, e->val, in, nm);
        }
        *got = (int)p->n;
    }
    else if (!strncmp(what, "evlen", 5))              /* evlenT: track T's latest-starting event's length in ticks */
    {
        const sq_pat_t *p = seq_pat((uint32_t)atoi(what + 5) % NT);
        uint32_t i, m = 0, l = 0;
        for (i = 0; i < p->n; i++)
            if (p->ev[i].at >= m) {
                m = p->ev[i].at;
                l = p->ev[i].len;
            }
        *got = (int)l;
    }
    else if (!strcmp(what, "seqclr"))                 /* all four tracks' events gone (UNDO forgotten): 1 */
    {
        seq_clear_all();
        seq_undo_forget();
        *got = 1;
    }
    else if (!strcmp(what, "seqfill") || !strncmp(what, "seqcheck", 8) || !strncmp(what, "seqspice", 8))
    {   /* seqfill: every track 128 steps, 128 events (up to tick 6143); seqspiceN: the first N of each track's events spiced (0: all took);
         * seqcheckN: how many of that differ now, N spiced (0: intact) */
        uint32_t tr, i, bad = 0, fill = what[3] == 'f', spice = what[3] == 's', check = what[3] == 'c';
        uint32_t ns = (uint32_t)atoi(what + 8);
        for (tr = 0; tr < 4u; tr++) {
            if (fill) {
                seq_clear(tr);
                seq_set_steps(tr, 128);
            } else if (check && (seq_steps(tr) != 128u || seq_count(tr) != 128u)) {
                bad += 1000u;
            }
            for (i = 0; i < 128u; i++) {
                sq_ev_t e = {(uint16_t)((i * 48u + tr * 5u) % 6140u), (uint16_t)(1u + i * 13u % 300u), (uint16_t)((i * 37u + tr) & 0xFFFu),
                             (uint8_t)(i & 1u), (uint8_t)(1u + i % 127u)};
                sq_sp_t sp = {(uint8_t)(i & 3u), (uint8_t)(10u + i), SQC_JUMP, (uint8_t)(100u + tr), SQC_HOLD, (uint8_t)(120u + i)};
                if (fill) {
                    seq_ev_add(tr, &e);
                } else if (spice && i < ns) {
                    bad += (uint32_t)seq_sp_set(tr, i, &sp) != 0u;
                } else if (check && i < seq_count(tr)) {
                    const sq_ev_t *g = &seq_pat(tr)->ev[i];
                    const sq_sp_t *q = seq_sp(tr, i);
                    bad += !(g->at == e.at && g->len == e.len && g->val == e.val && SQ_KIND(g->kind) == e.kind && g->vel == e.vel);
                    if (i < ns)
                        bad += !(q->fl == sp.fl && q->prob == sp.prob && q->comp == sp.comp && q->carg == sp.carg &&
                                 q->comp2 == sp.comp2 && q->carg2 == sp.carg2);
                    else
                        bad += q->comp != 0u;
                }
            }
        }
        *got = (int)bad;
    }
    else if (!strcmp(what, "seqrt"))                  /* a pack / unpack round trip of events up to tick 8191 on track 3: 1 = intact */
    {
        static const uint16_t at[4] = {0, 3000, 6000, 8000}, len[4] = {48, 4095, 2100, 8191}, val[4] = {60, 4095, 512 + 31, 1};
        uint8_t buf[4 * SQ_PACKED + SQ_SPACKED];
        uint32_t i, nsp = 0, n, ok = 1;
        seq_clear(3);
        for (i = 0; i < 4; i++) {
            sq_ev_t e = {at[i], len[i], val[i], (uint8_t)(i & 1u), (uint8_t)(127 - i)};
            seq_ev_add(3, &e);
        }
        n = seq_pack(3, buf, &nsp);
        seq_clear(3);
        seq_unpack(3, buf, n, nsp, 128);
        ok = n == 4 && seq_count(3) == 4 && seq_steps(3) == 128;
        for (i = 0; ok && i < 4; i++) {
            const sq_ev_t *e = &seq_pat(3)->ev[i];
            ok = e->at == at[i] && e->len == len[i] && e->val == val[i] && e->kind == (i & 1u) && e->vel == 127 - i;
        }
        seq_clear(3);
        *got = (int)ok;
    }
    else if (!strncmp(what, "steps", 5))
        *got = (int)seq_steps((uint32_t)atoi(what + 5) % NT);
    else if (!strncmp(what, "busy", 4))               /* busyT: track T's voices sounding */
        *got = (int)synth_voices_busy((uint32_t)atoi(what + 4) % NT);
    else if (!strcmp(what, "tempo"))
        *got = set.tempo;
    else if (!strcmp(what, "recmode"))
        *got = set.recmode;
    else if (!strcmp(what, "follow"))
        *got = set.rec_follow;
    else if (!strcmp(what, "layer"))
        *got = ui.layer;
    else if (!strcmp(what, "tseed"))                  /* the selected track's seed */
        *got = set.seed[set.sel];
    else if (!strcmp(what, "preset"))                 /* the selected track's preset */
        *got = set.preset[set.sel];
    else if (!strcmp(what, "asq"))                    /* ASSIST: K3's position of the selected word on the selected track */
        *got = (int)synth_assist_q(set.sel, as_word());
    else if (!strcmp(what, "asq3") || !strcmp(what, "asq4"))   /* .. K3's and K4's word */
        *got = (int)synth_assist_q(set.sel, as_wd(as_c0() + (uint32_t)(what[3] - '2')));
    else if (!strcmp(what, "asc"))                    /* .. the first lit column */
        *got = (int)as_c0();
    else if (!strncmp(what, "lm", 2)) {               /* lmN: the selected track's assist layer move N (ASL_*: synth_lmoves_get) */
        int8_t d[SYN_NLM];
        synth_lmoves_get(set.sel, d);
        *got = d[(uint32_t)atoi(what + 2) % SYN_NLM];
    }
    else if (!strcmp(what, "upn"))                    /* the user presets: the slots in use .. */
        *got = (int)up_n();
    else if (!strcmp(what, "upfree"))                 /* .. the bank's bytes left */
        *got = (int)up_free();
    else if (!strcmp(what, "uprc"))                   /* .. the last host "up" command's result (a save: the slot, 0 no room) */
        *got = up_rc;
    else if (!strncmp(what, "upeng", 5))              /* upengN: slot N's engine, .. */
        *got = (int)up_engine((uint32_t)atoi(what + 5));
    else if (!strncmp(what, "uppre", 5))              /* .. uppreN its base preset */
        *got = (int)up_preset((uint32_t)atoi(what + 5));
    else if (!strncmp(what, "upedits", 7))            /* upeditsN: slot N's edit count */
        *got = (int)up_edits((uint32_t)atoi(what + 7));
    else if (!strcmp(what, "aspend"))                 /* .. a preview waiting for OCT+ */
        *got = (int)synth_assist_pending();
    else if (!strcmp(what, "page"))                   /* section * 10 + page: 0 CRYSTAL 1 PRESETS 2 MIXER 3 TRACKS 10 SCALE 20 GLO 30 ARP 31 FEEL
                                                       * 40 PROJECT 41 ARRANGE 42 TRIM 50 SOUND 60 ENV 70 LFO 80 STEP 81 NOTE
                                                       * 82 SPICE */
        *got = ui.sec * 10 + ui.page[ui.sec];
    else if (!strncmp(what, "xp", 2)) {               /* xpID: part 0's parameter p[ID] (tests/presetxt.txt: what a preset's extra table set) */
        extern int32_t synth_host_getp(uint32_t id);
        *got = (int)synth_host_getp((uint32_t)atoi(what + 2));
    }
    else if (!strcmp(what, "modparams")) {            /* the modulation-depth ids: defaults, edits, the section list (0 = pass) */
        extern uint32_t synth_host_modparams(void);
        *got = (int)synth_host_modparams();
    }
    else if (!strncmp(what, "curve", 5)) {            /* (MOD-PLAN Phase 3) a drawn curve's table entry (synth_host_curve) */
        extern uint32_t synth_host_curve(uint32_t n);
        *got = (int)synth_host_curve((uint32_t)atoi(what + 5));
    }
    else if (!strcmp(what, "msv") || !strcmp(what, "msclk")) {   /* the step sequence's level now / the transport's clock in 1/16s (synth_host_msv) */
        extern uint32_t synth_host_msv(void), synth_host_msclk(void);
        *got = (int)(what[2] == 'v' ? synth_host_msv() : synth_host_msclk());
    }
    else if (!strcmp(what, "modsrc")) {               /* (MOD-PLAN Phase 2) which sources ran (synth_host_modsrc) */
        extern uint32_t synth_host_modsrc(void);
        *got = (int)synth_host_modsrc();
    }
    else if (!strcmp(what, "epgn") || !strcmp(what, "epgcols") || !strcmp(what, "epgix")) {   /* the pages (epg SEC PAGE COL) */
        const char *l;
        uint32_t ix;
        *got = what[3] == 'n' ? (int)synth_edit_pages(0, app_epg[0]) : what[3] == 'c' ? (int)synth_edit_page_cols(0, app_epg[0], app_epg[1]) : -1;
        if (what[3] == 'i') {
            ix = synth_edit_col(0, app_epg[0], app_epg[1], app_epg[2], &l);
            *got = ix == SYN_EDIT_NONE ? -1 : (int)ix;
        }
    }
    else if (!strcmp(what, "gridix") || !strcmp(what, "gridlab") || !strcmp(what, "gridinfo")) {   /* ALLOY's SLOTS grid (epg 0 SLOT COL): the setting's index (-1 an X), its label's first letter, the slot's info */
        const char *l;
        const uint32_t ix = synth_edit_slotcell(0, app_epg[1], app_epg[2], &l);
        *got = what[5] == 'x' ? (ix == SYN_EDIT_NONE ? -1 : (int)ix) : what[5] == 'a' ? (l ? l[0] : -1) : (int)synth_edit_slotinfo(0, app_epg[1]);
    }
    else if (!strcmp(what, "stn"))                    /* the strip: its settings, the first lit, the page on, the pages */
        *got = !st_on() ? -1 : ED_SEC(ui.sec) ? (st_build(set.sel), (int)st_it.cnt[st_pcur(set.sel)]) : (int)st_n(set.sel);   /* (EDIT ENV LFO: the page on's) */
    else if (!strcmp(what, "stc"))
        *got = !st_on() ? -1 : (int)st_c0(set.sel) - (ED_SEC(ui.sec) ? (int)st_start(set.sel, st_pcur(set.sel)) : 0);
    else if (!strcmp(what, "stp"))
        *got = st_on() ? (int)st_pcur(set.sel) : -1;
    else if (!strcmp(what, "stnp"))
        *got = st_on() ? (int)st_np(set.sel) : -1;
    else if (!strcmp(what, "slleft"))                 /* the LEFT shown in the SLOTS head */
        *got = synth_edit_left(set.sel);
    else if (!strcmp(what, "slon"))                   /* ALLOY's SLOTS grid: shown, the slot lit, the setting lit, the first setting and slot on screen */
        *got = sl_on(set.sel);
    else if (!strcmp(what, "slr"))
        *got = ui.sl_r;
    else if (!strcmp(what, "edits"))                  /* the selected track's edits (EDIT ENV LFO) */
        *got = (int)synth_edit_count(set.sel);
    else if (!strcmp(what, "erow"))                   /* .. the row lit on the page shown (GLO, ARP) */
        *got = ui.sec == S_GLO ? ui.gl_c0 / 4 : ui.sec == S_ARP ? ui.arp_c0 / 4 : -1;
    else if (!strcmp(what, "epage"))                  /* EDIT ENV LFO: the page shown, its first lit column, the pages, its columns */
        *got = ED_SEC(ui.sec) ? (int)ed_page(set.sel, ui.sec - S_EDIT) : -1;
    else if (!strcmp(what, "ecol"))
        *got = ED_SEC(ui.sec) ? (int)st_c0(set.sel) - (int)st_start(set.sel, st_pcur(set.sel)) : -1;
    else if (!strcmp(what, "epages"))
        *got = ED_SEC(ui.sec) ? (int)ge_pages(set.sel, ui.sec - S_EDIT) : -1;
    else if (!strcmp(what, "ecols"))
        *got = ED_SEC(ui.sec) ? (int)ge_cols(set.sel, ui.sec - S_EDIT, ed_page(set.sel, ui.sec - S_EDIT)) : -1;
    else if (!strncmp(what, "edk", 3)) {              /* edkK: the setting in cell K of the row, its value (-999: none) */
        const uint32_t k = (uint32_t)atoi(what + 3) - 1u, i = ED_SEC(ui.sec) ? st_c0(set.sel) + k : 0u;
        uint32_t x = SYN_EDIT_NONE, sc;
        const char *sl;
        if (ED_SEC(ui.sec) && k < 4u && i < st_n(set.sel))
            st_walk(set.sel, i, &x, &sl, &sc);
        *got = x != SYN_EDIT_NONE ? (int)ge_value(set.sel, x) : -999;
    } else if (!strcmp(what, "sgsect"))               /* PROJECT: the section K2 picked */
        *got = ui.sg_sect;
    else if (!strcmp(what, "hlayer"))
        *got = ui.hlayer;
    else if (!strncmp(what, "level", 5))              /* levelT: track T's level in dB */
        *got = set.level[atoi(what + 5) % NT];
    else if (!strcmp(what, "mute"))
        *got = set.mute;
    else if (!strcmp(what, "load"))                   /* GLO > PLAY's LOAD: 0 FULL, 1 LITE, 2 ECO */
        *got = (int)synth_get_load();
    else if (!strcmp(what, "playmode"))               /* GLO's PLAY MODE: 0 CHORD, 1 KEYS */
        *got = set.playmode;
    else if (!strcmp(what, "solo"))
        *got = set.solo;
    else if (!strncmp(what, "silent", 6))             /* silentT: track T silent (muted, a solo elsewhere, OFF) */
        *got = track_silent((uint32_t)atoi(what + 6) % NT);
    else if (!strncmp(what, "pan", 3) && what[3] >= '0' && what[3] <= '3')   /* panT: MIXER's PAN */
        *got = set.pan[what[3] - '0'];
    else if (!strncmp(what, "send", 4) && what[4] >= '0' && what[4] <= '3')   /* sendT: MIXER's SPACE */
        *got = set.send[atoi(what + 4) % NT];
    else if (!strcmp(what, "shuffle"))
        *got = set.shuffle;
    else if (!strcmp(what, "swing"))
        *got = set.swing;
    else if (!strncmp(what, "arp", 3) && what[3] >= '0' && what[3] <= '7')   /* arpN: the selected track's arp, its
                                                                              * Nth (synth_part_arp's order) */
        *got = set.arp[set.sel][what[3] - '0'];
    else if (!strcmp(what, "arpon"))                  /* the selected track's arp plays */
        *got = arp_on(set.sel);
    else if (!strcmp(what, "role"))                   /* the selected track's */
        *got = ROLE(set.sel);
    else if (!strcmp(what, "crystal"))
        *got = set.crystal[set.sel];
    else if (!strncmp(what, "fx", 2) && what[2] >= '3' && what[2] <= '4')   /* fxK: the selected track's knob K's
                                                                            * effect (CR_FX): K3 AGE, K4 IMPURITY */
        *got = set.fx[set.sel][what[2] - '3'];
    else if (!strcmp(what, "prtype"))                 /* PRESETS: the TYPE shown (synth.h SYN_T_*, 0 ALL) .. */
        *got = pr_type;
    else if (!strcmp(what, "pract"))                  /* .. USER's K4 ACTION (0 OFF, 1 SAVE NEW, 2 REPLACE, 3 DELETE) */
        *got = pr_act;
    else if (!strcmp(what, "prn"))                    /* .. the list's length (the presets, then the user ones) */
        *got = (int)pr_n;
    else if (!strcmp(what, "prslot"))                 /* .. USER: the slot at the cursor, 0 none */
        *got = (int)pr_cur_slot(set.sel);
    else if (!strcmp(what, "upfrom"))                 /* .. the slot the selected track's sound is from */
        *got = (int)pr_slot(set.sel);
    else if (!strcmp(what, "ask"))                    /* a question waiting for OCT+ / OCT- (the ASK_ number) */
        *got = ui.ask;
    else if (!strcmp(what, "prsort"))                 /* .. its sort (0 ENGINE, 1 TYPE, 2 A-Z) */
        *got = pr_sort;
    else if (!strcmp(what, "prtyp"))                  /* .. the track's preset's type */
        *got = (int)synth_preset_type(INST(set.sel)->engine, set.preset[set.sel]);
    else if (!strcmp(what, "arp"))                    /* the selected track's NOTE REPEATS is its preset's arp */
        *got = arp_on(set.sel);
    else if (!strcmp(what, "arpnote"))                /* .. the note it sounds, 0 none */
        *got = arp[set.sel % NT].note;
    else if (!strcmp(what, "arpheld"))                /* .. the notes it holds */
        *got = arp[set.sel % NT].nheld;
    else if (!strcmp(what, "inst"))
        *got = set.inst[set.sel];
    else if (!strcmp(what, "base"))
        *got = set.base[set.sel];
    else if (!strcmp(what, "colour"))
        *got = set.colour;
    else if (!strncmp(what, "verb", 4))               /* verbV: the selected track's verb V, x 100 */
        *got = (int)(vec[set.sel][atoi(what + 4) % CR_NVERBS] * 100.0f + (vec[set.sel][atoi(what + 4) % CR_NVERBS] < 0.0f ? -0.5f : 0.5f));
    else if (!strncmp(what, "ctl", 3) && what[3] != 'o')   /* ctlI: the selected track's control I */
        *got = set.ctl[set.sel][atoi(what + 3) % CR_NCTL];   /* (0 the pattern, 1 AGE, 2 IMPURITY) */
    else if (!strcmp(what, "layers")) {               /* every layer of the selected track, x 100, summed (0: the
                                                       * instrument as designed) */
        int i, a = 0;
        for (i = 0; i < SYN_NLAYERS; i++)
            a += (int)(snd[set.sel].lay[i] * 100.0f + 0.5f);
        *got = a;
    } else if (!strncmp(what, "layer", 5))              /* layerN: the selected track's layer N (L_WOW ..), x 100 */
        *got = (int)(snd[set.sel].lay[atoi(what + 5) % SYN_NLAYERS] * 100.0f + 0.5f);
    else if (!strcmp(what, "echoes"))
        *got = snd[set.sel].echoes;
    else if (!strcmp(what, "vlohi"))                  /* the selected track's voice_lo + 2 x voice_hi (CHORDS) */
        *got = snd[set.sel].voice_lo + 2 * snd[set.sel].voice_hi;
    else if (!strcmp(what, "twiniv"))
        *got = snd[set.sel].twin_iv;
    else if (!strcmp(what, "echochance"))
        *got = snd[set.sel].echo_chance;
    else if (!strcmp(what, "echoticks"))
        *got = snd[set.sel].echo_ticks;
    else if (!strcmp(what, "twin"))
        *got = snd[set.sel].twin;
    else if (!strcmp(what, "voicing"))
        *got = snd[set.sel].voicing;
    else if (!strcmp(what, "strum"))
        *got = snd[set.sel].strum_ms;
    else if (!strcmp(what, "pend"))                   /* notes waiting: echoes, strums */
        *got = (int)pend_n;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "proj"))                   /* the song (song/song.c): the project (0 ..) */
        *got = sidx.cur;
    else if (!strcmp(what, "sused"))                  /* .. its sections saved, a bit each (A: 1) */
        *got = sec_used[sidx.cur];
    else if (!strcmp(what, "srows"))                  /* .. its rows */
        *got = song_cur()->n;
    else if (!strcmp(what, "send"))                   /* .. its END (0 STOP, 2 .. 8, 255 LOOP) */
        *got = song_cur()->end;
    else if (!strncmp(what, "srow", 4) && what[4])    /* srowN: row N, section * 100 + bars */
        *got = song_cur()->row[atoi(what + 4) % SONG_ROWS].sec * 100 + song_cur()->row[atoi(what + 4) % SONG_ROWS].bars;
    else if (!strncmp(what, "scut", 4))               /* scutN: row N's cuts of TRIM's track, start * 100 + end */
        *got = song_cur()->row[atoi(what + 4) % SONG_ROWS].cut[ui.trim_tr % NT][0] * 100 +
               song_cur()->row[atoi(what + 4) % SONG_ROWS].cut[ui.trim_tr % NT][1];
    else if (!strcmp(what, "srow"))                   /* the row playing (-1: no song) */
        *got = ch.running && !ch.loop ? ch.row : -1;
    else if (!strcmp(what, "schain"))                 /* a quick chain (or a preview) plays: its row */
        *got = ch.running && ch.loop ? ch.row : -1;
    else if (!strcmp(what, "scur"))                   /* the section playing (-1 none) */
        *got = live.cur;
    else if (!strcmp(what, "sreq"))                   /* a section asked for (-1 none) */
        *got = live.req;
    else if (!strcmp(what, "smute"))                  /* the tracks the row sits out */
        *got = ch.cut;
    else if (!strcmp(what, "srec"))                   /* SONG REC: 0 off, 1 armed, 2 recording */
        *got = live.srec;
    else if (!strcmp(what, "smode"))                  /* 1: PLAY plays the song */
        *got = live.mode;
    else if (!strncmp(what, "evs", 3))                /* evsT: track T's events */
        *got = (int)seq_count((uint32_t)atoi(what + 3) % NT);
    else if (!strncmp(what, "played", 6))             /* playedT: the notes track T has started (a hit, a note) */
        *got = (int)vw_ev_n[atoi(what + 6) % NT];
    else if (!strncmp(what, "lastnt", 6))             /* lastntT: the last of them */
        *got = vw_ev_note[atoi(what + 6) % NT][(vw_ev_n[atoi(what + 6) % NT] - 1u) & 7u];
    else if (!strncmp(what, "bend", 4))               /* bendT: SEQ's bend of track T now, cents */
        *got = (int)seq_bend((uint32_t)atoi(what + 4) % NT);
    else if (!strcmp(what, "sqlayer"))                /* SEQ held: the clears */
        *got = sq_ui.layer;
    else if (!strcmp(what, "sqcur"))                  /* SEQ's cursor (step 1: 0) */
        *got = (int)sp_cur(set.sel);
    else if (!strcmp(what, "sqlane"))
        *got = sq_ui.lane;
    else if (!strcmp(what, "sqn")) {                  /* the events at the cursor's step */
        uint8_t ix[SQ_MAXAT];
        *got = (int)sp_at(set.sel, sp_cur(set.sel), ix);
    } else if (!strncmp(what, "sq", 2) && (what[2] == 'v' || what[2] == 'l' || what[2] == 'a' || what[2] == 'e' ||
                                          what[2] == 'f' || what[2] == 'p' || what[2] == 'c' || what[2] == 'g') &&
               !what[3]) {                            /* the event in focus: sqv its value, sql its length (steps), sqa
                                                       * its step, sqe velocity, sqf the spice's fl, sqp prob, sqc
                                                       * the shown component, sqg its value; -1 none */
        int32_t ei = sp_focus(set.sel);
        const sq_ev_t *e = ei < 0 ? 0 : &seq_pat(set.sel)->ev[ei];
        const sq_sp_t *sp = ei < 0 ? 0 : seq_sp(set.sel, (uint32_t)ei);
        if (!e)
            *got = -1;
        else if (what[2] == 'v')
            *got = SQ_KIND(e->kind) == SQ_CHORD ? (int)SQ_ID(e->val) : e->val;
        else if (what[2] == 'l')
            *got = (e->len + SQ_TPS / 2) / SQ_TPS;
        else if (what[2] == 'a')
            *got = (int)sp_step_of(e, sp_steps(set.sel));
        else if (what[2] == 'e')
            *got = e->vel;
        else if (what[2] == 'f')
            *got = sp->fl;
        else if (what[2] == 'p')
            *got = sp->prob;
        else if (what[2] == 'c')
            *got = sq_ui.cp ? sp->comp2 : sp->comp;
        else
            *got = sq_ui.cp ? sp->carg2 : sp->carg;
    } else
        return 0;
    return 1;
}
#endif
