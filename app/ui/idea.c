/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* SEQ's IDEA page (docs/DESIGN.md §4.3; the user, 2026-11-30): a new pattern for the selected track, thrown from a
 * GENRE, a RHYTHM and a PROGRESSION, heard at once. After Yehnah's IDEAS > TRACK (JIANT firmware/src/ideas.c,
 * song_dice.c: the genres' progressions and drum bars, the twelve rhythm cells, copied with credit, LICENSING.md),
 * rewritten over this firmware's events. Part of play.c, after seqpg.c.
 *
 *   IDEA   K1 GENRE (RANDOM, the genres)  K2 RHYTHM (RANDOM, GENRE, GEM, the cells)  K3 PROG (RANDOM, 1 .. 3)
 *          K4 what OCT+ throws: TRACK, ALL (every track, each its role), TRK+SOUND, ALL+SOUND (+ the genre's instruments,
 *          kits, reverb sends and tempo)
 *
 * The track's ROLE decides what is thrown: CHORDS chord events (the genre's progression mapped onto the chord set by
 * the chords' roots, so it never leaves the set), BASS the chord's root, fifth and octave, LEAD a motif of the set's
 * scale degrees, DRUMS a new groove mutated from the genre's bar (RHYTHM does not apply) and written first: the bass, chords and
 * lead follow the kick, the backbeat and the gaps of the drums on the sequencer (RHYTHM RANDOM or GENRE; a cell or GEM keeps its own timing). The gem does not change a note: it only leans
 * RANDOM (the genres that suit it, RHYTHM GEM's cells). OCT+ keeps the idea, OCT- puts back what was there before the
 * page's first throw (a throw on another track keeps the one before: UNDO). */

/* ---- the rhythm cells: one bar, 'x' a hit; gx 16: sixteenths (48 ticks); gx 12: eighth triplets (64 ticks) */
#define IA_NCELL 19u
static const char *const IA_CELL[IA_NCELL] = {
    "x..x..x...x.....", "x.x.x...x.x.....", "x...x.x.x.......", "..x...x...x...x.", "x..x.x..x..x.x..", "x.......x.x.x...",
    "x...x...x...x...", "x.x...x.x...x...", "..x.x...x.x.....", "x..x..x..x..x...", "x.....x...x.x...", "x...x.x.......x.",   /* (Yehnah's 12) */
    "x.x.x.x.x.x.x.x.", "x.xxx.xxx.xxx.xx", "x.......x.......", "x..x..x..x..x.x.", "x..x..x...x..x..",              /* (ours) */
    "x.xx.xx.xx.x", "xxxxxxxxxxxx"};
static const char *const IA_CELLN[IA_NCELL] = {"TRESILLO", "PAIRS", "LONG SHORT", "OFFBEAT", "SKIP", "HOLD RUN", "QUARTERS",
                                               "PUSH", "ANSWER", "THREES", "CALL", "PICKUP", "EIGHTHS", "RUN", "HALVES",
                                               "DOTTED", "DOTTED 2", "SHUFFLE", "TRIPLETS"};
#define IA_TRIPLET(c) ((c) >= 17u)
/* a gem's cells (its own timing, DESIGN.md §1.5.2), by CRY_*: DIAMOND BISMUTH OBSIDIAN STIBNITE TOURMALINE OPAL PYRITE
 * AMETHYST CALCITE. OBSIDIAN's are not on the grid: each hit moved a little */
static const uint8_t IA_GEMCELL[CR_NCRYSTALS][3] = {{12, 13, 7}, {15, 16, 9}, {0, 3, 10}, {13, 4, 11}, {6, 6, 0},
                                                     {17, 18, 17}, {12, 12, 7}, {14, 14, 5}, {12, 2, 12}};
enum { IA_RANDOM, IA_GENRE, IA_GEM, IA_C0 };       /* RHYTHM: 0 RANDOM, 1 the genre's own, 2 the gem's, 3 .. the cells */

/* ---- the drum families (Yehnah's song_dice.c DRUM_BAR: a bar a lane, 'x' a hit, 'a' accented, 'g' a ghost) */
enum { DF_IDM, DF_MINIMAL, DF_DEEP, DF_ELECTRO, DF_POST, DF_BREAK, DF_BROKEN, DF_SPARSE, DF_HARD, DF_NEW, DF_KLING,
       DF_HOUSE, DF_TRANCE, DF_DNB, DF_LOFI, DF_DUB, DF_FUNK, DF_INDIE, DF_SHOE, DF_FOLK, DF_JAZZ,
       DF_ROCK, DF_METAL, DF_PUNK, DF_DISCO, DF_BLUES, DF_COUNTRY, DF_SOUL, DF_POP, DF_HIPHOP, DF_REGGAE, DF_BOSSA, DF_NONE };
static const char *const IA_DRUM[DF_NONE][8] = {   /* BD SD CP CH OH TM RS CB (SYN_*'s order) */
    [DF_IDM] = {0},
    [DF_MINIMAL] = {"a...x...a...x...", "", "....g.......g...", "g.x...xgg.x...x.", "..x...x...x...x.", "", "...x..g...x..x..", "......g........."},
    [DF_DEEP] = {"a...x...a...x...", "", "............g...", "..x...x...x...x.", "..g...x...g...x.", "", ".g.....x.g....x.", ""},
    [DF_ELECTRO] = {"a......x..x.....", "....a.......a...", "....x.......x..x", "xgxgxgxgxgxgxgxg", "", "..............x.", "", "......x........."},
    [DF_POST] = {"a...x...a...x...", "....a.......a...", "", "x.a.x.a.x.a.x.a.", "", "", "", ""},
    [DF_BREAK] = {"a.........x.....", "....a..g.g..a..g", "", "x.x.x.x.x.x.x.x.", "......x.......x.", "", "", ""},
    [DF_BROKEN] = {"x..x....x.x.....", "....a..g.g..a...", "", "x.xgx.x.x.xgx.x.", ".......x........", "", "", ""},
    [DF_SPARSE] = {"x...............", "", "", "", "", "", "......g.....x...", "..........g....."},
    [DF_HARD] = {"a...a...a...a...", "", "....x.......x...", "xgxgxgxgxgxgxgxg", "..x...x...x...x.", "", "..g..g....g..g..", "......g.......g."},
    [DF_NEW] = {"a...a...a...a...", "", "....a.......a...", "xgxgxgxgxgxgxgxg", "..x.......x.....", "", "", ""},
    [DF_KLING] = {"x.....x.x.......", "....x.......x...", "", "x.x.x.x.x.x.x.x.", "", "", "..........x...x.", "x..x..x...x.x..."},
    /* (ours, 2026-11-30, from what the sources agree on: DESIGN.md §4.3) four on the floor, the clap on 2 and 4, the offbeat
     * open hat (house; trance's hat in sixteenths); drum and bass's two-step (the second kick pushed late, ghost snares);
     * lo-fi's dusty boom bap; reggae's one drop (beat 1 open, kick and rim on 3); funk's sixteenth hat, ghosts and the one;
     * Yehnah's indie bar; shoegaze's backbeat with a crash; folk's soft kick, rim on 2 and 4; jazz's swung ride (quarters and
     * the skip), the hat on 2 and 4 (OH), a feathered kick and comping snare (ghosts) */
    [DF_HOUSE] = {"x...x...x...x...", "", "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", "", "", ""},
    [DF_TRANCE] = {"x...x...x...x...", "", "....x.......x...", "xgxgxgxgxgxgxgxg", "..x...x...x...x.", "", "", ""},
    [DF_DNB] = {"x.........x.....", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "......g.......g.", ""},
    [DF_LOFI] = {"x..x......x.....", "....x.......x...", "", "x.g.x.g.x.g.x.g.", "", "", "", ""},
    [DF_DUB] = {"........a.......", "", "", "x.x.x.x.x.x.x.x.", "", "", "........x.......", ""},
    [DF_FUNK] = {"a.....x..x.x....", "....x..g.g..x..g", "", "xgxgxgxgxgxgxgxg", "..............x.", "", "", ""},
    [DF_INDIE] = {"a......xa.x.....", "....a.......a..g", "", "x.xgx.xgx.xgx.xg", "..............x.", "", "", ""},
    [DF_SHOE] = {"a.......x.x.....", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "x...............", "", "", ""},
    [DF_FOLK] = {"g.......g.......", "", "", "x.x.x.x.x.x.x.x.", "", "", "....x.......x...", ""},
    [DF_JAZZ] = {"g...g...g...g...", "...g.......g....", "", "x...x..xx...x..x", "....g.......g...", "", "", ""},
    /* (ours, 2026-12-04: the band and dance genres) rock: kick on 1 and 3 with the push, snare on 2 and 4, eighth hats; metal's
     * double kick and ride; punk's fast quarters; disco's four on the floor with the open hat on the offbeat; the blues, country
     * and soul backbeats; pop's clap and open hat; boom bap; reggae's one drop (kick and rim on 3); bossa nova's clave on the rim */
    [DF_ROCK] = {"a.....x.a.x.....", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_METAL] = {"a.x.x.x.a.x.x.x.", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_PUNK] = {"a.x.a.x.a.x.a.x.", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_DISCO] = {"a...a...a...a...", "", "....a.......a...", "x.g.x.g.x.g.x.g.", "..x...x...x...x.", "", "", ""},
    [DF_BLUES] = {"a.......a.x.....", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_COUNTRY] = {"a.......a.......", "....a..g....a..g", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_SOUL] = {"a.....xxa.x.....", "....a.......a...", "", "x.x.x.x.x.x.x.x.", "", "", "", ""},
    [DF_POP] = {"a.....x...x.....", "....a.......a...", "....x.......x...", "x.x.x.x.x.x.x.x.", "..............x.", "", "", ""},
    [DF_HIPHOP] = {"a..x......x.x...", "....a.......a...", "", "x.xgx.xgx.xgx.xg", "", "", "", ""},
    [DF_REGGAE] = {"........a.......", "", "", "..x...x...x...x.", "", "", "........a.......", ""},
    [DF_BOSSA] = {"a..x....a..x....", "", "", "x.x.x.x.x.x.x.x.", "", "", "x..x..x...x..x..", ""}};

/* ---- the genres: progressions in scale degrees (127 ends one), how many bars a chord lasts, the drum family, the
 * genre's own figure for the chords, the bass and the lead (cells), the gem that suits it. The 13 of Yehnah's 21 that
 * stay (the others are merged into them: DARK IDM into IDM, HYPNOTIC into DUB TECHNO, DARK MINIMAL and ACID NIGHT into
 * MINIMAL, DARK ELECTRO and EBM into ELECTRO, GOTHIC and DARKWAVE into POST PUNK, DEEP BREAKS into BREAKBEAT, MINIMAL
 * SYNTH into SYNTH POP) */
#define IA_X 127
enum { IA_PC_ROCK, IA_PC_POP, IA_PC_MINOR, IA_PC_JAZZ, IA_PC_BLUES, IA_PC_MODAL, IA_PC_DANCE, IA_PC_CLASSIC, IA_PC_N };
enum { IA_BS_GROOVE, IA_BS_WALK, IA_BS_OCT, IA_BS_ROOT5, IA_BS_DRIVE, IA_BS_PEDAL };   /* the bass: follows the groove (root, fifth, octave), walks the quarters, octaves in eighths, root and fifth, root eighths, one note held */
#define IA_NPROG 6u                                  /* PROG: the genre's three, then its class's three */
typedef struct {
    const char *name;
    int8_t prog[3][4];
    uint8_t bars, drums, gem;
    uint8_t bpm_lo, bpm_hi;                           /* its typical tempo (shown, not set) */
    const char *chord, *bass, *lead;
    uint8_t snd, minor;                               /* its row of IA_SND; its key is minor (chord sets MIN1 .. MIN8) else major */
    uint8_t cls, bst, gm, gdiv, sw16, sh8;           /* its extra progressions (IA_PC_), its bass style (IA_BS_), a GUITAR track's strum mode (guitar.c GM_)
                                                       * and repeat division, the swing of the 16ths and the shuffle of the eighths (%, 50 straight) */
    const char *fam, *gcell;                          /* the family of chord sets its song takes (the J-6's and GUITAR's, harp.c), a strummed figure (0: its chord figure) */
} ia_genre_t;
static const ia_genre_t IA_GENRES[] = {   /* ALPHABETICAL (the K1 knob walks it in this order; IA_SND is in the order the rows were added) */
    {"AMBIENT", {{0, 5, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 4, 5, IA_X}}, 2, DF_NONE, CRY_OBSIDIAN, 50, 90, "x...............",
     "x...............", "x.......x.......", 13, 0, IA_PC_MODAL, IA_BS_PEDAL, GM_ALT, 0, 50, 50, "CINEMA", 0},
    {"BAROQUE", {{0, 3, 4, 0}, {0, 5, 1, 4}, {0, 4, 5, 3}}, 1, DF_NONE, CRY_AMETHYST, 80, 132, "x...x...x...x...", "x.x.x.x.x.x.x.x.", "x.xxx.xxx.xxx.xx", 24, 0, IA_PC_CLASSIC, IA_BS_WALK, GM_ALT, 0, 50, 50, "CLASSIC", 0},
    {"BLUES", {{0, 3, 0, 4}, {0, 0, 3, 0}, {0, 3, 4, 3}}, 1, DF_BLUES, CRY_PYRITE, 70, 115, "x...x...x...x...", "x..x..x.x..x..x.", "x.x...x.x.....x.", 25, 0, IA_PC_BLUES, IA_BS_WALK, GM_ALT, 0, 50, 66, "GT BLUES", "x.x.x.x.x.x.x.x."},
    {"BOSSA NOVA", {{0, 5, 1, 4}, {1, 4, 0, 5}, {0, 2, 5, 4}}, 1, DF_BOSSA, CRY_OPAL, 100, 140, "x..x..x...x..x..", "x..x....x..x....", "x.x...x.x...x...", 26, 0, IA_PC_JAZZ, IA_BS_ROOT5, GM_ALT, 0, 50, 50, "BOSSA", "x..x..x...x..x.."},
    {"BREAKBEAT", {{0, 5, IA_X, IA_X}, {0, 6, 5, IA_X}, {0, 3, 1, IA_X}}, 1, DF_BREAK, CRY_STIBNITE, 126, 140, "x.....x...x.....",
     "x..x..x..x.x....", "x.x...x.x...x...", 5, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_ALT, 0, 54, 50, "MODERN", 0},
    {"BROKEN", {{0, 3, IA_X, IA_X}, {0, IA_X, IA_X, IA_X}, {0, 6, 3, IA_X}}, 2, DF_BROKEN, CRY_OPAL, 110, 130, "x.....x.....x...",
     "x..x....x.x.....", "x...x.x...x.....", 9, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_ALT, 0, 56, 50, "NEOSOUL", 0},
    {"COUNTRY", {{0, 3, 4, 0}, {0, 0, 3, 4}, {0, 5, 3, 4}}, 1, DF_COUNTRY, CRY_TOURMALINE, 90, 135, "x...x...x...x...", "x.......x.......", "x.x.x...x.x.x...", 27, 0, IA_PC_ROCK, IA_BS_ROOT5, GM_BASSCH, 0, 50, 54, "GT FOLK", "x...x...x...x..."},
    {"DISCO", {{0, 3, 4, 0}, {5, 1, 4, 0}, {0, 5, 3, 4}}, 1, DF_DISCO, CRY_OPAL, 110, 126, "x.xx.xx.x.xx.xx.", "x.xxx.xxx.xxx.xx", "x..x..x...x.x...", 28, 1, IA_PC_POP, IA_BS_OCT, GM_BLOCK, 0, 52, 50, "FUNK", 0},
    {"DRUM & BASS", {{0, 2, 4, 0}, {0, 3, 5, 4}, {0, 3, IA_X, IA_X}}, 2, DF_DNB, CRY_STIBNITE, 170, 176, "x.......x.......",
     "x.........x.....", "x...x.x...x.x...", 17, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "MODERN", 0},
    {"DUB", {{0, 3, IA_X, IA_X}, {0, 6, IA_X, IA_X}, {0, 4, 3, IA_X}}, 1, DF_DUB, CRY_BISMUTH, 65, 90, "..x...x...x...x.",
     "x..x....x.x.....", "x.......x.x.....", 19, 1, IA_PC_MODAL, IA_BS_GROOVE, GM_UP, 0, 50, 50, "NEOSOUL", "..x...x...x...x."},
    {"DUB TECHNO", {{0, IA_X, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 5, 3, IA_X}}, 2, DF_DEEP, CRY_BISMUTH, 118, 130, "..x.....x..x....",
     "x.......x.......", "x.........x.....", 1, 1, IA_PC_MODAL, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "SYNTH", 0},
    {"ELECTRO", {{0, 0, 1, 0}, {0, 5, 1, IA_X}, {0, 3, IA_X, IA_X}}, 1, DF_ELECTRO, CRY_DIAMOND, 120, 135, "x.......x.......",
     "x.x.xx..x.x.xx..", "x.x.x.x.........", 3, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "SYNTH", 0},
    {"FOLK", {{0, 3, 4, 0}, {0, 4, 5, 3}, {0, 3, 0, 4}}, 1, DF_FOLK, CRY_TOURMALINE, 70, 100, "x...x.x...x.x...",
     "x.......x.......", "x.x...x.x.....x.", 22, 0, IA_PC_POP, IA_BS_ROOT5, GM_ALT, 0, 50, 50, "GT FOLK", 0},
    {"FUNK", {{0, IA_X, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 0, 0, 4}}, 2, DF_FUNK, CRY_OPAL, 90, 115, "x.xx.xx.x.xx.xx.",
     "x..x.xx...x.x.x.", "x...x.x.x...x.x.", 20, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_BLOCK, 0, 56, 50, "FUNK", 0},
    {"HARD TECHNO", {{0, IA_X, IA_X, IA_X}, {0, 1, IA_X, IA_X}, {0, IA_X, IA_X, IA_X}}, 2, DF_HARD, CRY_DIAMOND, 140, 160,
     "x.....x...x.....", ".x.x.x.x.x.x.x.x", "x.x.x.x.........", 8, 1, IA_PC_DANCE, IA_BS_DRIVE, GM_ALT, 0, 50, 50, "MODERN", 0},
    {"HIP HOP", {{0, 5, 3, 4}, {0, 3, 0, 4}, {0, 0, 3, 3}}, 1, DF_HIPHOP, CRY_CALCITE, 80, 100, "x.......x.......", "x..x......x.x...", "x.x...x.....x...", 29, 1, IA_PC_MINOR, IA_BS_GROOVE, GM_ALT, 0, 58, 50, "NEOSOUL", 0},
    {"HOUSE", {{0, 3, 4, IA_X}, {5, 3, 0, 4}, {2, 5, 1, 4}}, 1, DF_HOUSE, CRY_TOURMALINE, 118, 130, "x..x..x...x.x...",
     "..x...x...x...x.", "x.x..x..x.x..x..", 15, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_BLOCK, 0, 52, 50, "HOUSE", 0},
    {"IDM", {{0, 5, 1, IA_X}, {0, 3, 1, 5}, {0, 1, 5, 4}}, 1, DF_IDM, CRY_STIBNITE, 86, 140, "x.......x.......", "x..x..x...x.....", "x.x..x..x.x...x.", 0, 1, IA_PC_MODAL, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "MODERN", 0},
    {"IMPRESSION", {{0, 1, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 5, 1, IA_X}}, 2, DF_SPARSE, CRY_AMETHYST, 60, 92,
     "x...............", "x.......x.......", "x...x.....x....", 11, 0, IA_PC_MODAL, IA_BS_PEDAL, GM_ALT, 0, 50, 50, "CINEMA", 0},
    {"INDIE ROCK", {{0, 3, 1, 4}, {0, 4, 5, 3}, {0, 5, 3, 4}}, 1, DF_INDIE, CRY_PYRITE, 110, 150, "x...x.x.x.x.x...",
     "x.x.x.x.x.x.x.x.", "x..x..x...x.x...", 21, 0, IA_PC_ROCK, IA_BS_DRIVE, GM_ALT, 0, 50, 50, "GT POP", "x.x.x.x.x.x.x.x."},
    {"JAZZ", {{1, 4, 0, IA_X}, {0, 5, 1, 4}, {2, 5, 1, 4}}, 1, DF_JAZZ, CRY_OPAL, 120, 180, "x..x......x.....",
     "x...x...x...x...", "x.x...x.x...x...", 23, 0, IA_PC_JAZZ, IA_BS_WALK, GM_BLOCK, 0, 50, 64, "JAZZ", 0},
    {"LO-FI HIP HOP", {{1, 4, 0, IA_X}, {0, 5, 1, 4}, {2, 5, 1, 4}}, 1, DF_LOFI, CRY_CALCITE, 70, 85, "x.......x.......",
     "x.......x.....x.", "x.x...x.....x...", 18, 1, IA_PC_MINOR, IA_BS_GROOVE, GM_ALT, 0, 60, 50, "GT LOFI", 0},
    {"MAN MACHINE", {{0, IA_X, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 3, 0, 4}}, 2, DF_KLING, CRY_DIAMOND, 100, 132,
     "x...............", "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x.", 7, 1, IA_PC_DANCE, IA_BS_DRIVE, GM_ALT, 0, 50, 50, "SYNTH", 0},
    {"METAL", {{0, 1, 0, 5}, {0, 5, 3, 4}, {0, 3, 0, 4}}, 1, DF_METAL, CRY_DIAMOND, 120, 180, "x.x.x.x.x.x.x.x.", "x.x.x.x.x.x.x.x.", "x...x.x...x.x...", 30, 1, IA_PC_MINOR, IA_BS_DRIVE, GM_BLOCK, 0, 50, 50, "GT ROCK", "x.xx.xx.xx.xx.xx"},
    {"MINIMAL", {{0, IA_X, IA_X, IA_X}, {0, 5, IA_X, IA_X}, {0, 1, IA_X, IA_X}}, 2, DF_MINIMAL, CRY_TOURMALINE, 125, 130,
     "x.....x.........", "x.x.x.x.x.x.x.x.", "..x...x...x.x...", 2, 1, IA_PC_MODAL, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "MODERN", 0},
    {"NEO CLASSICAL", {{0, 5, 3, 4}, {0, 3, 4, 0}, {0, 2, 5, 4}}, 2, DF_NONE, CRY_AMETHYST, 70, 112, "x...............",
     "x.......x.......", "x.x.x.x.x.x.x.x.", 12, 0, IA_PC_CLASSIC, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "CLASSIC", 0},
    {"ORCHESTRAL", {{0, 3, 4, 0}, {0, 5, 1, 4}, {0, 4, 5, 3}}, 2, DF_NONE, CRY_AMETHYST, 60, 120, "x...............", "x.......x.......", "x...x.....x.x...", 31, 0, IA_PC_CLASSIC, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "CLASSIC", 0},
    {"POP", {{0, 4, 5, 3}, {5, 3, 0, 4}, {0, 5, 3, 4}}, 1, DF_POP, CRY_PYRITE, 100, 125, "x...x...x...x...", "x..x..x...x.x...", "x..x..x...x.x...", 32, 0, IA_PC_POP, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "POP", 0},
    {"POST PUNK", {{0, IA_X, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {0, 5, IA_X, IA_X}}, 4, DF_POST, CRY_BISMUTH, 118, 150,
     "x...............", "x.x.x.x.x.x.x.x.", "x...x...x.x.....", 4, 1, IA_PC_MINOR, IA_BS_DRIVE, GM_ALT, 0, 50, 50, "GT ROCK", "x.x.x.x.x.x.x.x."},
    {"PUNK", {{0, 3, 4, 3}, {0, 4, 3, 0}, {0, 5, 3, 4}}, 1, DF_PUNK, CRY_PYRITE, 150, 190, "x...x...x...x...", "x.x.x.x.x.x.x.x.", "x...x...x.x.x...", 33, 0, IA_PC_ROCK, IA_BS_DRIVE, GM_ALT, 0, 50, 50, "GT ROCK", "x.x.x.x.x.x.x.x."},
    {"REGGAE", {{0, 3, IA_X, IA_X}, {0, 4, 3, 0}, {0, 5, 3, 4}}, 1, DF_REGGAE, CRY_TOURMALINE, 65, 92, "..x...x...x...x.", "x..x....x.x.....", "x.......x.x.....", 34, 0, IA_PC_POP, IA_BS_ROOT5, GM_UP, 0, 50, 50, "GT SOUL", "..x...x...x...x."},
    {"ROCK", {{0, 3, 4, 3}, {0, 4, 5, 3}, {0, 3, 0, 4}}, 1, DF_ROCK, CRY_PYRITE, 100, 140, "x...x...x...x...", "x.x.x.x.x.x.x.x.", "x..x..x...x.x...", 35, 0, IA_PC_ROCK, IA_BS_DRIVE, GM_DOWN, 0, 50, 50, "GT ROCK", "x.x.x.x.x.x.x.x."},
    {"SHOEGAZE", {{0, 3, IA_X, IA_X}, {5, 3, IA_X, IA_X}, {0, 4, 3, IA_X}}, 2, DF_SHOE, CRY_CALCITE, 90, 130,
     "x...............", "x.......x.......", "x.....x.....x...", 14, 0, IA_PC_MODAL, IA_BS_DRIVE, GM_ALT, 1, 50, 50, "GT AMB", 0},
    {"SOUL", {{0, 5, 3, 4}, {0, 3, 4, 3}, {1, 4, 0, 5}}, 1, DF_SOUL, CRY_OPAL, 90, 120, "x...x...x...x...", "x..x..x.x..x.x..", "x.x...x.x...x...", 36, 0, IA_PC_POP, IA_BS_GROOVE, GM_ALT, 0, 50, 52, "R&B", 0},
    {"SOUNDTRACK", {{0, 5, 3, 6}, {0, 3, IA_X, IA_X}, {0, 5, 2, 6}}, 2, DF_SPARSE, CRY_OBSIDIAN, 64, 92, "x...............",
     "x...............", "x.......x.......", 10, 1, IA_PC_MODAL, IA_BS_PEDAL, GM_ALT, 0, 50, 50, "CINEMA", 0},
    {"SYNTH POP", {{0, 6, IA_X, IA_X}, {0, 3, IA_X, IA_X}, {3, 6, 0, 0}}, 1, DF_NEW, CRY_PYRITE, 100, 130, "x...x...x...x...",
     "x.x.x.x.x.x.x.x.", "x..x..x...x.x...", 6, 0, IA_PC_POP, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "SYNTH", 0},
    {"TRANCE", {{5, 3, 0, 4}, {0, 4, 5, 3}, {1, 4, 0, IA_X}}, 1, DF_TRANCE, CRY_DIAMOND, 130, 140, "x...............",
     ".xxx.xxx.xxx.xxx", "x..x..x..x..x..x", 16, 1, IA_PC_DANCE, IA_BS_GROOVE, GM_ALT, 0, 50, 50, "EDM", 0}
};
#define IA_NGEN (sizeof IA_GENRES / sizeof IA_GENRES[0])

/* ---- the sound a genre brings (the user, 2026-11-30: K4 TRK+SOUND / ALL+SOUND): per role a short list of presets that
 * suit the genre, picked by name (a first run: docs/PRESET-DUMP.md lists every preset; the user marks what is wrong).
 * A name not found falls to the next in the list; of those found, one whose gem (in_suits) is the genre's is preferred. The kit is one of the genre's two; the reverb send follows the
 * genre's wet; the tempo is a value inside the genre's range. */
typedef struct { uint8_t in; const char *nm; } ia_pk_t;
typedef struct { const ia_pk_t *p; uint8_t n; } ia_set_t;
#define PK(i, n) {IN_##i, n}
#define IA_SET(name, ...) static const ia_pk_t name##_P[] = {__VA_ARGS__}; static const ia_set_t name = {name##_P, sizeof name##_P / sizeof name##_P[0]}
/* basses */
IA_SET(B_SUB, PK(ANALOG, "SUB BASS"), PK(ANALOG, "808 BOOM"), PK(MINI, "SUB SINE"), PK(MINI, "ROUND 808"), PK(HYBRID, "808 SUB"));
IA_SET(B_ACID, PK(ACID, "ACID LINE"), PK(ACID, "DEEP 303"), PK(ACID, "ACID HOUSE"), PK(ANALOG, "ACID 303"), PK(HYBRID, "ACID"));
IA_SET(B_REESE, PK(ANALOG, "REESE"), PK(MINI, "REESE"), PK(HYBRID, "REESE"), PK(HYBRID, "DEEP BASS"), PK(ANALOG, "DYN BASS"));
IA_SET(B_PUNCH, PK(ANALOG, "MINI BASS"), PK(MINI, "MOOG BASS"), PK(HYBRID, "MOOG BASS"), PK(MINI, "OCTAVE PUMP"), PK(ANALOG, "MONO BASS"));
IA_SET(B_FUNK, PK(ANALOG, "FUNK BASS"), PK(MINI, "FUNK BASS 2"), PK(MINI, "SLAP BASS"), PK(DIGITAL, "BASS GTR"), PK(PHASE, "CZ SLAP BASS"));
IA_SET(B_WOOD, PK(GUITAR, "UPRIGHT BASS"), PK(GUITAR, "FINGER BASS"), PK(GUITAR, "PIZZ CELLO"), PK(OMNI, "SOFT BASS"), PK(DIGITAL, "BASS GTR"));
IA_SET(B_ROCK, PK(GUITAR, "PICK BASS"), PK(GUITAR, "PICKED BASS"), PK(GUITAR, "MUTED BASS"), PK(GUITAR, "DRIVEN BASS"), PK(DIGITAL, "BASS GTR"));
IA_SET(B_DARK, PK(MINI, "TAURUS PEDAL"), PK(ANALOG, "TAURUS"), PK(HYBRID, "DEEP BASS"), PK(PHASE, "CZ BASS"), PK(GUITAR, "THUMB BASS"));
IA_SET(B_SYNTH, PK(MINI, "SEQ BASS"), PK(JUNO, "JUNO BASS"), PK(JUNO, "SYN BASS I"), PK(PHASE, "CZ SYNBASS"), PK(FM6, "SOLID BASS"), PK(VECTOR, "VS BASS"));
IA_SET(B_SOFT, PK(OMNI, "SOFT BASS"), PK(FM6, "ROUND BASS"), PK(MINI, "SUB SINE"), PK(DIGITAL, "DX BASS"), PK(ANALOG, "MONO BASS"));
IA_SET(B_HARD, PK(ANALOG, "808 DIRTY"), PK(MINI, "FUZZ BASS"), PK(HYBRID, "ACID HARD"), PK(PLAITS, "FOLD BASS"), PK(MINI, "DOUBLE SAW"));
/* chords */
IA_SET(C_SOFT, PK(DRIFT, "DRIFT PAD"), PK(DRIFT, "SLOW BLOOM"), PK(DRIFT, "WARM HUM"), PK(STRINGS, "DREAM STR"), PK(MINI, "AURA ATMOS"), PK(MINI, "AIR PAD"), PK(JUNO, "DREAM PAD"));
IA_SET(C_GAZE, PK(ANALOG, "GAZE FUZZ"), PK(DRIFT, "GAZE DRIFT"), PK(JUNO, "GAZE WALL"), PK(JUNO, "GAZE SWELL"), PK(GUITAR, "SHOEGAZE GTR"), PK(GUITAR, "CHORUS CLEAN"));
IA_SET(C_DARK, PK(ANALOG, "DARK STR"), PK(STRINGS, "DARK ENS"), PK(MINI, "DARK DRONE"), PK(HYBRID, "DARK PAD"), PK(STRINGS, "SLOW STR"), PK(MINI, "VELVET PAD"));
IA_SET(C_STAB, PK(ANALOG, "UNI STAB"), PK(HYBRID, "STAB CHORD"), PK(JUNO, "80S HITS"), PK(MINI, "SOUL KEYS"), PK(WHEEL, "HOUSE ORGN"), PK(PHASE, "CZ CLAV"));
IA_SET(C_TRANCE, PK(HYBRID, "DUAL SAWS"), PK(JUNO, "OUTRUN PAD"), PK(ANALOG, "JUNO PAD"), PK(HYBRID, "POLY PAD"), PK(HYBRID, "NEON PAD"), PK(ANALOG, "WARM PAD"));
IA_SET(C_DUB, PK(HYBRID, "VINT PAD"), PK(ANALOG, "WARM PAD"), PK(JUNO, "LOW DARK"), PK(MINI, "MIST STR"), PK(STRINGS, "TAPE STR"), PK(HYBRID, "TAPE KEYS"));
IA_SET(C_EP, PK(DIGITAL, "RHODES"), PK(MODAL, "RHODES"), PK(MODAL, "SOFT EP"), PK(FM6, "TINE EP"), PK(MINI, "VELVET EP"), PK(DIGITAL, "WURLI"), PK(HYBRID, "TAPE KEYS"));
IA_SET(C_JAZZ, PK(MODAL, "SUITCASE"), PK(MODAL, "RHODES"), PK(DIGITAL, "DX RHODES"), PK(GUITAR, "JAZZ BOX"), PK(WHEEL, "JAZZ ORGAN"), PK(MODAL, "SOFT PIANO"));
IA_SET(C_FUNK, PK(DIGITAL, "CLAV"), PK(FM6, "CLAVINET"), PK(MINI, "CLAVINET"), PK(JUNO, "FUNKY I"), PK(GUITAR, "FUNK CLEAN"), PK(WHEEL, "SOUL ORGAN"), PK(DIGITAL, "WURLI"));
IA_SET(C_FOLK, PK(GUITAR, "STEEL"), PK(GUITAR, "FOLK STRUM"), PK(GUITAR, "NYLON"), PK(GUITAR, "12 STRING"), PK(GUITAR, "LUTE"), PK(DIGITAL, "HARP"));
IA_SET(C_INDIE, PK(GUITAR, "CLEAN ELEC"), PK(GUITAR, "CHORUS CLEAN"), PK(GUITAR, "CRUNCH"), PK(GUITAR, "TWANG"), PK(GUITAR, "12 STRING"), PK(WHEEL, "ROCK ORGAN"));
IA_SET(C_POP, PK(JUNO, "JUNO 106 PAD"), PK(JUNO, "80S HITS"), PK(HYBRID, "POLY PAD"), PK(PHASE, "CZ PAD"), PK(JUNO, "POLY KEYS"), PK(STRINGS, "STR MACHINE"));
IA_SET(C_MACH, PK(PHASE, "CZ ORGAN"), PK(VECTOR, "ORGAN DRIFT"), PK(STRINGS, "STR MACHINE"), PK(PHASE, "CZ PAD"), PK(MINI, "FARFISA"));
IA_SET(C_IDM, PK(PLAITS, "SPECTRA"), PK(TERRAIN, "TERRAIN"), PK(FM6, "GLASS PAD"), PK(DRIFT, "FIFTHS"), PK(PHASE, "CZ GLASS"), PK(VECTOR, "VECTOR SWEEP"));
IA_SET(C_ORCH, PK(STRINGS, "VIOLINS"), PK(STRINGS, "CELLOS"), PK(STRINGS, "ENSEMBLE"), PK(MODAL, "GRAND PIANO"), PK(MODAL, "FELT PIANO"), PK(MODAL, "SOFT PIANO"));
IA_SET(C_HARD, PK(ANALOG, "UNI STAB"), PK(HYBRID, "STAB CHORD"), PK(ANALOG, "SYN BRASS"), PK(HYBRID, "BRASS STAB"));
IA_SET(C_LOFI, PK(DIGITAL, "RHODES"), PK(MODAL, "FELT PIANO"), PK(MODAL, "SOFT EP"), PK(HYBRID, "TAPE KEYS"), PK(DIGITAL, "WURLI"), PK(MODAL, "SUITCASE"));
/* leads */
IA_SET(L_BELL, PK(MODAL, "CELESTA"), PK(MODAL, "MUSIC BOX"), PK(KALIMBA, "GLASS HARP"), PK(MODAL, "SOFT VIBES"), PK(DIGITAL, "HARP"), PK(OMNI, "DREAM HARP"));
IA_SET(L_SAW, PK(HYBRID, "TRANCE"), PK(HYBRID, "MOOG LEAD"), PK(ANALOG, "PWM LEAD"), PK(JUNO, "SAW LEAD 106"), PK(ANALOG, "NEON SAW"), PK(HYBRID, "UNISON LEAD"));
IA_SET(L_ACID, PK(ACID, "ACID LEAD"), PK(ACID, "SQR LEAD"), PK(MINI, "ACID LEAD"), PK(HYBRID, "SQUARE LD"), PK(PHASE, "CZ RESO"));
IA_SET(L_FM, PK(FM6, "SYNC LEAD"), PK(FM6, "GLASS BELL"), PK(PLAITS, "TIDES LEAD"), PK(VECTOR, "WAVE LOOP"), PK(PHASE, "CZ SOLO"), PK(TERRAIN, "SADDLE LEAD"), PK(DIGITAL, "FM LEAD"));
IA_SET(L_JAZZ, PK(MINI, "MUTE TRP"), PK(MINI, "SAX LEAD"), PK(DIGITAL, "SYN VIBES"), PK(MODAL, "VIBES"), PK(PHASE, "CZ SAX"), PK(MINI, "FLUGEL"));
IA_SET(L_FOLK, PK(GUITAR, "NYLON"), PK(GUITAR, "LUTE"), PK(MINI, "TIN WHISTLE"), PK(JUNO, "RECORDER"), PK(KALIMBA, "KALIMBA"), PK(FM6, "FLUTE"), PK(MINI, "BANJO"));
IA_SET(L_GTR, PK(GUITAR, "CLEAN ELEC"), PK(GUITAR, "TWANG"), PK(GUITAR, "CHORUS CLEAN"), PK(GUITAR, "TAPE ECHO GTR"), PK(GUITAR, "AMBIENT GTR"));
IA_SET(L_FUNK, PK(ANALOG, "G-FUNK LD"), PK(ANALOG, "WAH LEAD"), PK(MINI, "G-FUNK"), PK(FM6, "BRASS SECT"), PK(JUNO, "BRASS"), PK(DIGITAL, "AFRO KEYS"));
IA_SET(L_DUB, PK(MINI, "WHISTLE"), PK(MINI, "MOOG FLUTE"), PK(KALIMBA, "MBIRA"), PK(DIGITAL, "STEEL DRUM"));
IA_SET(L_ELEC, PK(PHASE, "CZ LEAD"), PK(HYBRID, "SQUARE LD"), PK(LOFI, "WAVE LEAD"), PK(MINI, "NUMAN"), PK(MINI, "PULSE HERO"), PK(VECTOR, "VS LEAD"));
IA_SET(L_HARD, PK(HYBRID, "SCREAM LD"), PK(HYBRID, "HOOVER"), PK(JUNO, "HOOVER JUNO"), PK(MINI, "MEGA LEAD"), PK(HYBRID, "SYNC LEAD"));
IA_SET(L_DARK, PK(MINI, "SOLO VIOLIN"), PK(MINI, "OBOE"), PK(PHASE, "CZ VIOLIN"), PK(JUNO, "CELLO"), PK(VOICE, "GHOST VOX"), PK(MINI, "FRENCH HORN"));
IA_SET(L_LOFI, PK(MODAL, "SOFT VIBES"), PK(MODAL, "RHODES"), PK(DIGITAL, "MUSIC BOX"), PK(KALIMBA, "SOFT THUMB"), PK(GUITAR, "JAZZ BOX"), PK(MINI, "MELLOW MAN"));
IA_SET(L_MACH, PK(PHASE, "CZ SOLO"), PK(VOICE, "VOCODER"), PK(VOICE, "TALK BOX"), PK(MINI, "EMERSON"), PK(VECTOR, "VS LEAD"));
IA_SET(L_PLUCK, PK(KALIMBA, "MUTED TINE"), PK(DIGITAL, "FM PLUCK"), PK(PHASE, "CZ PLUCK"), PK(MINI, "PLUCK ARP"), PK(MODAL, "MARIMBA"));

/* ---- the band and dance genres' sounds (2026-12-04) */
IA_SET(B_METAL, PK(GUITAR, "DRIVEN BASS"), PK(GUITAR, "FUZZ BASS GTR"), PK(GUITAR, "PICKED BASS"), PK(GUITAR, "MUTED BASS"), PK(MINI, "FUZZ BASS"));
IA_SET(C_ROCK, PK(GUITAR, "CRUNCH"), PK(GUITAR, "OVERDRIVE"), PK(GUITAR, "BLUES DRIVE"), PK(GUITAR, "CLEAN ELEC"), PK(WHEEL, "ROCK ORGAN"));
IA_SET(C_METAL, PK(GUITAR, "HIGH GAIN"), PK(GUITAR, "CHUG"), PK(GUITAR, "OVERDRIVE"), PK(GUITAR, "PALM MUTE"), PK(GUITAR, "CRUNCH"));
IA_SET(C_PUNK, PK(GUITAR, "CRUNCH"), PK(GUITAR, "OVERDRIVE"), PK(GUITAR, "CHUG"), PK(GUITAR, "PALM MUTE"));
IA_SET(C_BLUES, PK(GUITAR, "BLUES DRIVE"), PK(GUITAR, "CLEAN ELEC"), PK(GUITAR, "TWANG"), PK(WHEEL, "BLUES ORGN"), PK(MODAL, "SUITCASE"));
IA_SET(C_COUNTRY, PK(GUITAR, "STEEL"), PK(GUITAR, "TWANG"), PK(GUITAR, "FOLK STRUM"), PK(GUITAR, "12 STRING"), PK(MODAL, "UPRIGHT"));
IA_SET(C_DISCO, PK(JUNO, "CHORUS FUNK"), PK(DIGITAL, "CLAV"), PK(GUITAR, "FUNK CLEAN"), PK(STRINGS, "STR MACHINE"), PK(DIGITAL, "RHODES"));
IA_SET(C_SOUL, PK(DIGITAL, "WURLI"), PK(MODAL, "RHODES"), PK(WHEEL, "SOUL ORGAN"), PK(FM6, "TINE EP"), PK(STRINGS, "VIOLINS"));
IA_SET(C_BOSSA, PK(GUITAR, "NYLON"), PK(GUITAR, "JAZZ BOX"), PK(MODAL, "RHODES"), PK(MODAL, "SOFT EP"), PK(DIGITAL, "WURLI"));
IA_SET(C_BAROQUE, PK(HYBRID, "HARPSICHORD"), PK(MINI, "HARPSICHORD"), PK(JUNO, "HARPSICHORD"), PK(MINI, "PIPE ORGAN"), PK(DIGITAL, "PERC ORGAN"));
IA_SET(L_ROCK, PK(GUITAR, "BLUES DRIVE"), PK(GUITAR, "FUZZ LEAD"), PK(GUITAR, "CRUNCH"), PK(GUITAR, "OVERDRIVE"), PK(MINI, "OVERDRIVE"));
IA_SET(L_METAL, PK(GUITAR, "HIGH GAIN"), PK(GUITAR, "FUZZ LEAD"), PK(MINI, "MEGA LEAD"), PK(GUITAR, "OVERDRIVE"));
IA_SET(L_BLUES, PK(GUITAR, "BLUES DRIVE"), PK(GUITAR, "FUZZ LEAD"), PK(GUITAR, "TWANG"), PK(GUITAR, "CLEAN ELEC"), PK(MINI, "SAX LEAD"));
IA_SET(L_COUNTRY, PK(MINI, "BANJO"), PK(GUITAR, "TWANG"), PK(GUITAR, "STEEL"), PK(GUITAR, "SURF TWANG"), PK(MINI, "TIN WHISTLE"));
IA_SET(L_BRASS, PK(MINI, "HORN SECT"), PK(HYBRID, "HORN SECT"), PK(FM6, "BRASS SECT"), PK(JUNO, "BRASS ENS"), PK(MINI, "TRUMPET"), PK(MINI, "SAX BRASS"));
IA_SET(L_BOSSA, PK(FM6, "FLUTE"), PK(MINI, "MOOG FLUTE"), PK(MODAL, "VIBES"), PK(GUITAR, "NYLON"), PK(MINI, "FLUGEL"));
IA_SET(L_BAROQUE, PK(MINI, "SOLO VIOLIN"), PK(FM6, "FLUTE"), PK(MINI, "OBOE"), PK(JUNO, "FLUTES"), PK(DIGITAL, "HARP"));
IA_SET(L_ORCH, PK(MINI, "SOLO VIOLIN"), PK(MINI, "OBOE"), PK(MINI, "FRENCH HORN"), PK(FM6, "FLUTE"), PK(MINI, "FLUGEL"), PK(JUNO, "CLARINET"));
IA_SET(L_POP, PK(HYBRID, "SOLO LEAD"), PK(JUNO, "SYNTHWAVE LD"), PK(HYBRID, "PWM LEAD"), PK(PHASE, "CZ LEAD"), PK(MODAL, "BRIGHT PIANO"));
IA_SET(L_HIPHOP, PK(DIGITAL, "FM PLUCK"), PK(KALIMBA, "MUTED TINE"), PK(MODAL, "SOFT VIBES"), PK(MINI, "MELLOW MAN"), PK(DIGITAL, "MUSIC BOX"));

typedef struct { const ia_set_t *bass, *chord, *lead; const char *kit[2]; uint8_t wet; } ia_snd_t;
/* a genre's row is its `snd` field (the first 24 in the order they were added, then the band and dance genres) */
static const ia_snd_t IA_SND[] = {
    {&B_SYNTH, &C_IDM, &L_FM, {"SPARK GAP", "TIGHT"}, 60},              /* IDM */
    {&B_SUB, &C_DUB, &L_PLUCK, {"SUB DEEP", "DUB ROOTS"}, 85},          /* DUB TECHNO */
    {&B_ACID, &C_STAB, &L_PLUCK, {"TECHNO RAW", "808 CIRCUIT"}, 50},    /* MINIMAL */
    {&B_PUNCH, &C_STAB, &L_ELEC, {"808 CIRCUIT", "909 SWEEP"}, 35},     /* ELECTRO */
    {&B_ROCK, &C_INDIE, &L_GTR, {"TIGHT KIT", "DARK KIT"}, 40},         /* POST PUNK */
    {&B_PUNCH, &C_EP, &L_ELEC, {"FAT BEAT", "PUNCHY"}, 40},             /* BREAKBEAT */
    {&B_SYNTH, &C_POP, &L_SAW, {"RHYTHM BOX", "808 CIRCUIT"}, 55},      /* SYNTH POP */
    {&B_SYNTH, &C_MACH, &L_MACH, {"RHYTHM BOX", "ARCADE CHIP"}, 30},    /* MAN MACHINE */
    {&B_HARD, &C_HARD, &L_HARD, {"TECHNO RAW", "INDUSTRIAL"}, 30},      /* HARD TECHNO */
    {&B_FUNK, &C_EP, &L_FUNK, {"FAT BEAT", "BODY"}, 45},                /* BROKEN */
    {&B_DARK, &C_DARK, &L_DARK, {"DEEP KIT", "THUMP KIT"}, 85},         /* SOUNDTRACK */
    {&B_SOFT, &C_ORCH, &L_BELL, {"PAD KIT", "TAPE KIT"}, 75},           /* IMPRESSION */
    {&B_SOFT, &C_ORCH, &L_BELL, {"MARCH KIT", "TAPE KIT"}, 70},         /* NEO CLASSICAL */
    {&B_SOFT, &C_SOFT, &L_BELL, {"PAD KIT", "UNDERWATER"}, 95},         /* AMBIENT */
    {&B_ROCK, &C_GAZE, &L_GTR, {"TAPE KIT", "BIG ROOM"}, 85},           /* SHOEGAZE */
    {&B_PUNCH, &C_STAB, &L_SAW, {"909 SWEEP", "808 CIRCUIT"}, 40},      /* HOUSE */
    {&B_PUNCH, &C_TRANCE, &L_SAW, {"909 SWEEP", "TECHNO RAW"}, 55},     /* TRANCE */
    {&B_REESE, &C_DARK, &L_HARD, {"TIGHT", "SNAPPY"}, 40},              /* DRUM & BASS */
    {&B_SOFT, &C_LOFI, &L_LOFI, {"LOFI DUST", "TAPE KIT"}, 55},         /* LO-FI HIP HOP */
    {&B_SUB, &C_DUB, &L_DUB, {"DUB ROOTS", "RAGGA CUT"}, 80},           /* DUB */
    {&B_FUNK, &C_FUNK, &L_FUNK, {"FUNK KIT", "TIGHT KIT"}, 25},         /* FUNK */
    {&B_ROCK, &C_INDIE, &L_GTR, {"ROCK KIT", "BIG ROCK"}, 40},          /* INDIE ROCK */
    {&B_WOOD, &C_FOLK, &L_FOLK, {"ROOTS KIT", "BLUES KIT"}, 45},        /* FOLK */
    {&B_WOOD, &C_JAZZ, &L_JAZZ, {"SMALL JAZZ", "JAZZ KIT"}, 45},        /* JAZZ */
    {&B_WOOD, &C_BAROQUE, &L_BAROQUE, {"MARCH KIT", "TAPE KIT"}, 70},    /* BAROQUE */
    {&B_WOOD, &C_BLUES, &L_BLUES, {"BLUES KIT", "ROOTS KIT"}, 40},      /* BLUES */
    {&B_WOOD, &C_BOSSA, &L_BOSSA, {"SMALL JAZZ", "JAZZ KIT"}, 45},      /* BOSSA NOVA */
    {&B_WOOD, &C_COUNTRY, &L_COUNTRY, {"ROOTS KIT", "BLUES KIT"}, 35},  /* COUNTRY */
    {&B_FUNK, &C_DISCO, &L_BRASS, {"FUNK KIT", "RNB KIT"}, 35},         /* DISCO */
    {&B_SUB, &C_LOFI, &L_HIPHOP, {"FAT BEAT", "PUNCHY"}, 40},           /* HIP HOP */
    {&B_METAL, &C_METAL, &L_METAL, {"HEAVY KIT", "BIG ROCK"}, 35},      /* METAL */
    {&B_WOOD, &C_ORCH, &L_ORCH, {"MARCH KIT", "BIG BAND"}, 80},         /* ORCHESTRAL */
    {&B_PUNCH, &C_POP, &L_POP, {"STUDIO KIT", "RHYTHM BOX"}, 40},       /* POP */
    {&B_ROCK, &C_PUNK, &L_ROCK, {"TIGHT KIT", "ROCK KIT"}, 30},         /* PUNK */
    {&B_SUB, &C_DUB, &L_DUB, {"DUB ROOTS", "RAGGA CUT"}, 75},           /* REGGAE */
    {&B_ROCK, &C_ROCK, &L_ROCK, {"ROCK KIT", "BIG ROCK"}, 40},          /* ROCK */
    {&B_FUNK, &C_SOUL, &L_BRASS, {"RNB KIT", "FUNK KIT"}, 40},          /* SOUL */
};
_Static_assert(sizeof IA_SND / sizeof IA_SND[0] == 37, "a sound a genre");

static struct {
    uint8_t genre, rhythm, prog;                      /* K1 K2 K3: 0 RANDOM first (the genre: 1 .. IA_NGEN) */
    uint8_t scope;                                    /* K4: 0 TRACK, 1 ALL, 2 TRACK + SOUND, 3 ALL + SOUND (bit 0 all, bit 1 sound) */
    uint8_t pend, tr;                                 /* a throw not put back yet: on this track (0xFF: all of them) */
    uint8_t feel;                                     /* K2 on a DRUMS track: 0 the genre's own, 1 TIGHT, 2 LOOSE, 3 WILD (how far the groove strays from the genre's bar) */
    uint8_t snd;                                      /* the sound was changed by the throw(s) since the snapshot */
    struct { uint8_t inst[NT], preset[NT], role[NT], gtr[NT][3]; int8_t send[NT]; uint8_t tempo, swing, shuffle, chord_set, root; } sv; /* (the roles too: a genre's guitar chords are a GUITAR track) */   /* the sound before the first throw */
    uint32_t rng;
    const ia_genre_t *last;                           /* the genre thrown last (the toast) */
} ia_ui = {.rng = 0x9E3779B9u};

static uint32_t ia_rng(void)
{
    uint32_t x = ia_ui.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return ia_ui.rng = x;
}
static int32_t ia_rr(int32_t lo, int32_t hi) { return lo + (int32_t)(ia_rng() % (uint32_t)(hi - lo + 1)); }
static int ia_chance(uint32_t pct) { return ia_rng() % 100u < pct; }

/* ---- the harmony: the set's scale from ROOT, its chords by their roots */
static struct {
    uint8_t sc[12], n;                                /* the scale's pitch classes from the tonic upward, how many */
    uint8_t croot[SYN_CHORDS_A_SET];                  /* each chord of the set: its root's pitch class */
    uint32_t id0;                                     /* chord 0's ID */
    int32_t prog[4];                                  /* the progression, in degrees (-1 ends) */
    uint32_t np, per;                                 /* its chords, steps a chord */
} ia_h;

/* a genre's three progressions, then three of its class (rock, pop, minor, jazz, blues, modal, dance, classical), in scale degrees */
static const int8_t IA_PCPOOL[IA_PC_N][3][4] = {
    [IA_PC_ROCK] = {{0, 3, 0, 4}, {0, 4, 5, 3}, {0, 2, 3, 0}},
    [IA_PC_POP] = {{0, 4, 5, 3}, {5, 3, 0, 4}, {0, 5, 3, 4}},
    [IA_PC_MINOR] = {{0, 5, 2, 6}, {0, 6, 5, 6}, {0, 3, 6, 2}},
    [IA_PC_JAZZ] = {{1, 4, 0, 5}, {2, 5, 1, 4}, {0, 5, 1, 4}},
    [IA_PC_BLUES] = {{0, 3, 0, 0}, {0, 3, 0, 4}, {0, 3, 4, 3}},
    [IA_PC_MODAL] = {{0, 6, IA_X, IA_X}, {0, 2, IA_X, IA_X}, {0, 3, 5, IA_X}},
    [IA_PC_DANCE] = {{5, 3, 0, 4}, {0, 5, 3, 4}, {0, 3, 5, 4}},
    [IA_PC_CLASSIC] = {{0, 4, 5, 2}, {0, 5, 3, 4}, {0, 3, 1, 4}},
};
static const int8_t *ia_prog(const ia_genre_t *g, uint32_t pr)
{
    return pr < 3u ? g->prog[pr] : IA_PCPOOL[g->cls % IA_PC_N][(pr - 3u) % 3u];
}
static void ia_harmony(const ia_genre_t *g, uint32_t pr, uint32_t len)
{
    uint32_t i, m = h_scale ? h_scale : 0xAB5u, per;
    cr_chord_t c;
    ia_h.n = 0;
    for (i = 0; i < 12u; i++) {
        uint32_t pc = (set.root + i) % 12u;
        if (m >> pc & 1u)
            ia_h.sc[ia_h.n++] = (uint8_t)pc;
    }
    if (!ia_h.n)
        ia_h.sc[ia_h.n++] = set.root;
    ia_h.id0 = chord_id(0);
    for (i = 0; i < SYN_CHORDS_A_SET; i++) {
        chord_info(chord_id(i), &c);
        ia_h.croot[i] = c.root;
    }
    for (ia_h.np = 0; ia_h.np < 4u && ia_prog(g, pr)[ia_h.np] != IA_X; ia_h.np++)
        ia_h.prog[ia_h.np] = ia_prog(g, pr)[ia_h.np];
    if (!ia_h.np) {
        ia_h.prog[0] = 0;
        ia_h.np = 1;
    }
    per = 16u * g->bars;
    while (per * ia_h.np > len && per > 8u)           /* a short pattern: each chord lasts less (not under half a bar) .. */
        per /= 2u;
    if (per * ia_h.np > len) {                        /* .. then the first chords that fit */
        if (per > len)
            per = len;
        ia_h.np = len / per ? len / per : 1u;
    }
    ia_h.per = per;
}
static int32_t ia_deg_at(uint32_t step) { return ia_h.prog[(step / ia_h.per) % ia_h.np]; }
static uint32_t ia_deg_pc(int32_t d) { return ia_h.sc[(uint32_t)(((d % (int32_t)ia_h.n) + (int32_t)ia_h.n) % (int32_t)ia_h.n)]; }
/* degree d's note at or above lo, octaves by the degrees beyond the scale */
static int32_t ia_deg_note(int32_t lo, int32_t d)
{
    int32_t n = (int32_t)ia_h.n, oct = d >= 0 ? d / n : -((n - 1 - d) / n);
    int32_t pc = (int32_t)ia_h.sc[d - oct * n], tonic = lo + (((int32_t)set.root - lo) % 12 + 12) % 12;
    return tonic + 12 * oct + (pc - (int32_t)set.root + 12) % 12;
}
/* the chord of the set for degree d: the one whose root is the degree's note (the first), else the nearest root */
static uint32_t ia_chord_for(int32_t d)
{
    uint32_t pc = ia_deg_pc(d), i, best = 0, bd = 99;
    for (i = 0; i < SYN_CHORDS_A_SET; i++) {
        uint32_t x = (ia_h.croot[i] + 12u - pc) % 12u, dd = x < 12u - x ? x : 12u - x;
        if (dd < bd) {
            bd = dd;
            best = i;
        }
    }
    return ia_h.id0 + best;
}

/* ---- writing events */
static int ia_add(uint32_t tr, uint32_t at, uint32_t len, uint32_t val, uint32_t kind, uint32_t vel)
{
    sq_ev_t e = {(uint16_t)at, (uint16_t)(len ? len : 1u), (uint16_t)val, (uint8_t)kind, (uint8_t)clamp((int32_t)vel, 1, 127)};
    return seq_ev_add(tr, &e) >= 0;
}
/* a cell's hits over the pattern (len steps): at[] the ticks, up to max; OBSIDIAN's off the grid */
static uint32_t ia_hits(const char *cell, uint32_t cn, uint32_t len, uint32_t jitter, uint32_t *at, uint32_t max)
{
    uint32_t n = 0, bar, i, ticks = len * SQ_TPS, bt = 16u * SQ_TPS, unit = bt / cn, pb = 0, x = 0, thin;
    for (i = 0; i < cn; i++)
        pb += cell[i] == 'x';
    thin = pb * ((len + 15u) / 16u) > max;            /* (a dense cell over a long pattern: every second hit, or the end is silent) */
    for (bar = 0; bar * bt < ticks; bar++)
        for (i = 0; i < cn && n < max; i++) {
            uint32_t t = bar * bt + i * unit;
            if (cell[i] != 'x' || t >= ticks)
                continue;
            if (thin && (x++ & 1u))
                continue;
            if (jitter && t)
                t = (uint32_t)((int32_t)t + ia_rr(-14, 14));
            at[n++] = t;
        }
    return n;
}

/* the key-mapped kit (synth.h, docs/DRUM-KEYMAP-PLAN.md): the sounds the 8 lanes cannot name are the play keys' (crash, ride, the toms) */
enum { IA_K_RIDE = 15, IA_K_CRASH = 17, IA_K_TOML = 20, IA_K_TOMM = 22, IA_K_TOMH = 24 };
static uint32_t ia_lane_hit(uint32_t fam, uint32_t l, uint32_t touch)   /* a lane's hit, or its key where the family plays another sound there */
{
    if (fam == DF_JAZZ && l == SYN_CH)
        return synth_drum_key_val(IA_K_RIDE, touch);      /* (the swung ride) */
    if (fam == DF_SHOE && l == SYN_OH)
        return synth_drum_key_val(IA_K_CRASH, touch);     /* (the backbeat's crash) */
    return SYN_HIT(l, 0, touch);
}
static uint32_t ia_ride_pct(uint32_t fam)             /* the chance a throw keeps its time on the ride, not the hat */
{
    switch (fam) {
    case DF_JAZZ: return 100;
    case DF_METAL: return 50;
    case DF_ROCK: case DF_INDIE: case DF_BLUES: return 40;
    case DF_SOUL: return 30;
    case DF_POP: case DF_COUNTRY: case DF_BREAK: case DF_DNB: return 25;
    case DF_POST: case DF_BROKEN: return 20;
    case DF_PUNK: case DF_NEW: case DF_HIPHOP: return 15;
    case DF_ELECTRO: case DF_LOFI: case DF_SHOE: return 10;
    default: return 0;
    }
}
static int ia_crash_at(uint32_t fam)                  /* the families that crash: on the downbeat after a fill, and in the middle of eight bars */
{
    return fam == DF_BLUES || fam == DF_COUNTRY || fam == DF_DNB || fam == DF_HOUSE || fam == DF_DISCO || fam == DF_SOUL || fam == DF_BROKEN || fam == DF_HARD || fam == DF_NEW || fam == DF_POST || fam == DF_INDIE || fam == DF_TRANCE || fam == DF_ELECTRO ||
           fam == DF_BREAK || fam == DF_FUNK || fam == DF_ROCK || fam == DF_METAL || fam == DF_PUNK || fam == DF_POP;
}

/* ---- the groove (the user, 2026-12-04: drums are the foundation of the rhythm, each throw a new groove in its genre). The
 * genre's bar is the backbone: every throw mutates it (hits nudged a step, dropped, ghosts and pickups added, the hat's accents
 * moved), a second bar a little further, a third for the end of each four bars, now and then in half time; the kick and snare
 * on the beats the genre needs stay. The bass, chords and lead then follow what the drum track holds (ia_groove_read) */
typedef struct { char c[8][16]; } ia_bar_t;
static uint32_t ia_loose(uint32_t fam)                /* how far a family's bar may wander, 0 .. 100 */
{
    switch (fam) {
    case DF_HOUSE: case DF_TRANCE: case DF_HARD: case DF_DEEP: case DF_DISCO: case DF_PUNK: case DF_MINIMAL:
        return 10;
    case DF_FUNK: case DF_BREAK: case DF_BROKEN: case DF_DNB: case DF_LOFI: case DF_HIPHOP: case DF_JAZZ: case DF_BOSSA:
        return 40;
    default:
        return 24;
    }
}
static void ia_mut(ia_bar_t *b, uint32_t lo)
{
    ia_bar_t o;
    static const uint8_t SYN[7] = {3, 6, 7, 10, 11, 14, 15}, GH[8] = {1, 3, 6, 7, 9, 11, 14, 15}, OFF[4] = {2, 6, 10, 14};
    uint32_t l, p, k, hats = 0, ohs = 0, sn = 0;
    memset(&o, '.', sizeof o);
    for (l = 0; l < 8u; l++)
        for (p = 0; p < 16u; p++) {
            char c = b->c[l][p];
            uint32_t q = p, anchor = (l == SYN_BD && p % 8u == 0u) || (l == SYN_SD && p % 8u == 4u), r = ia_rng() % 100u;
            if (c == '.')
                continue;
            if (anchor ? r < lo / 6u : r < lo / 2u + (c == 'g' ? 10u : 0u))
                continue;                             /* dropped (an anchor: seldom) */
            if (!anchor && l != SYN_CH && l != SYN_OH && r < lo * 3u / 2u) {   /* nudged a step (a ghost: two) */
                uint32_t d = c == 'g' && ia_chance(50) ? 2u : 1u;
                q = ia_chance(50) ? p + d : p - d;
                if (q > 15u || o.c[l][q] != '.')
                    q = p;
            }
            if (o.c[l][q] == '.')
                o.c[l][q] = c;
        }
    for (p = 0; p < 16u; p++) {
        hats += o.c[SYN_CH][p] != '.';
        ohs += o.c[SYN_OH][p] != '.';
        sn += o.c[SYN_SD][p] != '.';
    }
    if (o.c[SYN_BD][0] != '.')                        /* a kick pickup (a tight genre: only the last two steps) */
        for (k = 0; k < 1u + lo / 30u; k++)
            if (ia_chance(lo + 15u)) {
                p = lo <= 10u ? 14u + ia_rng() % 2u : SYN[ia_rng() % 7u];
                if (o.c[SYN_BD][p] == '.' && o.c[SYN_SD][p] == '.')
                    o.c[SYN_BD][p] = 'x';
            }
    if (sn && lo >= 24u)                              /* snare ghosts */
        for (k = 0; k < 2u; k++)
            if (ia_chance(lo)) {
                p = GH[ia_rng() % 8u];
                if (o.c[SYN_SD][p] == '.' && o.c[SYN_BD][p] == '.')
                    o.c[SYN_SD][p] = 'g';
            }
    if (hats >= 8u) {                                 /* hat ghosts between the eighths, the accents moved */
        for (k = 0; k < 2u; k++)
            if (ia_chance(lo / 2u + 10u)) {
                p = 1u + 2u * (ia_rng() % 8u);
                if (o.c[SYN_CH][p] == '.')
                    o.c[SYN_CH][p] = 'g';
            }
        if (ia_chance(35)) {
            uint32_t ph = ia_rng() % 4u;
            for (p = 0; p < 16u; p++)
                if (o.c[SYN_CH][p] == 'a')
                    o.c[SYN_CH][p] = 'x';
            for (p = ph; p < 16u; p += 4u)
                if (o.c[SYN_CH][p] == 'x')
                    o.c[SYN_CH][p] = 'a';
        }
    }
    if (ohs >= 2u && ia_chance(lo / 2u + 10u)) {      /* the open hat on another offbeat */
        p = OFF[ia_rng() % 4u];
        if (o.c[SYN_OH][p] == '.' && o.c[SYN_CH][p] == '.')
            o.c[SYN_OH][p] = 'x';
    }
    for (l = SYN_RS; l <= SYN_CB; l++) {
        for (p = 0, hats = 0; p < 16u; p++)
            hats += o.c[l][p] != '.';
        if (hats && ia_chance(lo / 3u)) {
            p = ia_rng() % 16u;
            if (o.c[l][p] == '.' && o.c[SYN_BD][p] == '.')
                o.c[l][p] = 'g';
        }
    }
    *b = o;
}
static void ia_halftime(ia_bar_t *b)                  /* the snare on 3 alone, the kick's second hit a little later */
{
    uint32_t p;
    for (p = 0; p < 16u; p++)
        if (b->c[SYN_SD][p] != '.' && p != 8u)
            b->c[SYN_SD][p] = '.';
    b->c[SYN_SD][8] = 'a';
    b->c[SYN_BD][8] = '.';
    if (b->c[SYN_BD][10] == '.')
        b->c[SYN_BD][10] = 'x';
}
static int ia_half_ok(uint32_t fam)
{
    return fam == DF_ROCK || fam == DF_POP || fam == DF_HIPHOP || fam == DF_METAL || fam == DF_INDIE || fam == DF_BREAK ||
           fam == DF_PUNK || fam == DF_BLUES || fam == DF_COUNTRY || fam == DF_SOUL;
}
static void ia_drums(uint32_t tr, const ia_genre_t *g, uint32_t len)
{
    uint32_t i, l, p, fam = g->drums == DF_NONE ? DF_SPARSE : g->drums, lo = ia_loose(fam), cnt = 0, thin, fs = ia_rng() % 3u, nb, fillok, endfill, midfill, crashok, fw, ridebar;
    lo = ia_ui.feel == 1u ? lo / 3u : ia_ui.feel == 2u ? lo * 2u + 10u : ia_ui.feel == 3u ? lo * 3u + 30u : lo;   /* K2: TIGHT, LOOSE, WILD */
    lo = lo > 90u ? 90u : lo;
    ia_bar_t var[3];
    if (g->drums == DF_IDM) {                         /* euclids against each other (Yehnah's) */
        uint32_t kb = (uint32_t)ia_rr(3, 6), ks = (uint32_t)ia_rr(2, 4), kh = (uint32_t)ia_rr(7, 13), rot = (uint32_t)ia_rr(0, 7);
        for (i = 0; i < len; i++) {
            uint32_t b = i / 16u % 4u, h = 0;   /* (the bar's variations repeat every 4 bars) */
            if ((((i + rot + (b == 3u ? 2u : 0u)) % 16u) * kb) % 16u < kb)
                h |= 1u << SYN_BD;
            if (!(h & 1u) && (((i + rot + 4u) % 16u) * ks) % 16u < ks)
                h |= 1u << (ia_chance(50) ? SYN_SD : SYN_RS);
            if ((((i + b) % 16u) * (kh + (b & 1u) * 2u - (b == 2u ? 3u : 0u))) % 16u < kh + (b & 1u) * 2u - (b == 2u ? 3u : 0u))
                h |= 1u << (ia_chance(20) ? SYN_OH : SYN_CH);
            for (l = 0; l < 8u; l++)
                if (h >> l & 1u && !ia_add(tr, i * SQ_TPS, SQ_TPS, SYN_HIT(l, 0, SYN_TOUCH_NONE), SQ_NOTE, l == SYN_BD ? 104u : (uint32_t)ia_rr(70, 100)))
                    return;
        }
        return;
    }
    for (l = 0; l < 8u; l++)
        for (p = 0; p < 16u; p++)
            var[0].c[l][p] = IA_DRUM[fam][l] && IA_DRUM[fam][l][0] ? IA_DRUM[fam][l][p] : '.';
    if (ia_half_ok(fam) && ia_chance(ia_ui.feel >= 2u ? 30u : 12u))
        ia_halftime(&var[0]);
    ia_mut(&var[0], lo);
    var[1] = var[0];
    ia_mut(&var[1], lo / 2u);
    var[2] = var[0];
    ia_mut(&var[2], lo + 12u);
    for (l = 0; l < 8u; l++)
        for (p = 0; p < 16u; p++)
            cnt += var[0].c[l][p] != '.';
    thin = cnt * ((len + 15u) / 16u) + 8u > SQ_NEV;     /* (then no ghosts, every second hat) */
    /* the phrasing (the user, 2026-12-04): the pattern, whatever its length, is a phrase: it starts with a crash (the families that crash) and ends with a
     * fill (the families that fill), the fill a quarter of an eighth of the pattern, 2 to 8 steps, the hats stopping for it; in 8 bars a short fill also
     * closes the first four, and a crash opens the second. The time is kept on the hat or, now and then, the ride, picked per throw (and, in a long
     * pattern, sometimes changed over half way) */
    nb = (len + 15u) / 16u;
    fillok = fam != DF_DEEP && fam != DF_SPARSE && fam != DF_KLING && fam != DF_REGGAE && fam != DF_BOSSA && fam != DF_DUB &&
             fam != DF_MINIMAL && fam != DF_FOLK;
    fw = len / 8u < 2u ? 2u : len / 8u > 8u ? 8u : len / 8u;
    endfill = fillok && len >= 16u && ia_chance(92);
    midfill = fillok && nb >= 8u && ia_chance(55);
    crashok = ia_crash_at(fam);
    ridebar = ia_chance(ia_ride_pct(fam)) ? (nb >= 4u && ia_chance(35) ? nb / 2u : 0u) : 99u;   /* the first bar kept on the ride (99: none) */
    for (i = 0; i < len; i++) {
        uint32_t bar = i / 16u, vv = bar % 4u == 3u ? 2u : bar & 1u, sd_here = 0, zone = 0, fpos = 0, crash = 0, ride = bar >= ridebar;
        if (endfill && i >= len - fw) {                                        /* the phrase's end */
            zone = 1;
            fpos = i - (len - fw);
        } else if (midfill && bar == 3u && i % 16u >= 12u) {                   /* the first four bars' end */
            zone = 1;
            fpos = i % 16u - 12u;
        }
        if (crashok && i % 16u == 0u)
            crash = bar == 0u ? ia_chance(92) : bar % 4u == 0u && ia_chance(70);
        for (l = 0; l < 8u; l++) {
            char c = var[vv].c[l][i % 16u];
            uint32_t touch = SYN_TOUCH_NONE, vel = (uint32_t)ia_rr(96, 110);
            if (zone && (l == SYN_CH || l == SYN_OH || l == SYN_RS || l == SYN_CB))   /* (the hats stop for the fill) */
                continue;
            if (ride && l == SYN_CH && c == 'g')                                    /* (a ride has no ghosts) */
                continue;
            if (thin && (c == 'g' || (l == SYN_CH && (i & 1u))))
                continue;
            if (c == 'g') {
                if (!(ia_rng() % 4u))
                    continue;
                touch = SYN_GHOST;
                vel = (uint32_t)ia_rr(62, 82);
            } else if (c == 'a') {
                vel = 127;
            } else if (c != 'x') {
                continue;
            }
            sd_here |= l == SYN_SD;
            if (!ia_add(tr, i * SQ_TPS, SQ_TPS, ride && l == SYN_CH ? synth_drum_key_val(IA_K_RIDE, touch) : ia_lane_hit(fam, l, touch), SQ_NOTE, vel))
                return;
        }
        if (crash && !ia_add(tr, i * SQ_TPS, SQ_TPS, synth_drum_key_val(IA_K_CRASH, SYN_TOUCH_NONE), SQ_NOTE, 112))
            return;
        if (zone && (fs == 1u || fs == 2u || ia_chance(60))) {   /* the fill: snare and toms mixed (0), a snare roll that swells (1), the toms coming down (2) */
            static const uint8_t TOMS[8] = {IA_K_TOMH, IA_K_TOMH, IA_K_TOMM, IA_K_TOMM, IA_K_TOMM, IA_K_TOML, IA_K_TOML, IA_K_TOML};
            uint32_t ti = fpos * 8u / fw;
            uint32_t v = fs == 1u ? SYN_HIT(SYN_SD, 0, SYN_TOUCH_NONE) :
                         fs == 2u || ia_chance(50) ? synth_drum_key_val(TOMS[ti], SYN_TOUCH_NONE) : SYN_HIT(SYN_SD, 0, SYN_TOUCH_NONE);
            if (!(sd_here && v == SYN_HIT(SYN_SD, 0, SYN_TOUCH_NONE)) &&
                !ia_add(tr, i * SQ_TPS, SQ_TPS, v, SQ_NOTE, fs == 1u ? 66u + fpos * 52u / fw : 96u))
                return;
        }
    }
}

/* the groove the other tracks follow: where the first drum track (not this one) has its kick, its snare or clap and its hats
 * (ghosts left out), by step; a throw of the drums comes first, so ALL is written on top of the new groove, and a single track
 * follows whatever drums are on the sequencer now. IA_GVN: the longest pattern */
#define IA_GVN 128u
static struct { uint8_t on; uint32_t n; uint8_t k[IA_GVN], s[IA_GVN], h[IA_GVN]; } ia_gv;
static void ia_groove_read(uint32_t self)
{
    uint32_t tr, i;
    memset(&ia_gv, 0, sizeof ia_gv);
    for (tr = 0; tr < NT; tr++) {
        const sq_pat_t *p;
        uint32_t n;
        if (tr == self || ROLE(tr) != CR_DRUMS || !seq_count(tr))
            continue;
        p = seq_pat(tr);
        n = sp_steps(tr);
        ia_gv.n = n > IA_GVN ? IA_GVN : n;
        for (i = 0; i < p->n; i++) {
            uint32_t v = p->ev[i].val, st = p->ev[i].at / SQ_TPS, key, lane, touch, kc, sc, hc;
            if (SQ_KIND(p->ev[i].kind) != SQ_NOTE || st >= ia_gv.n)
                continue;
            if (v & SYN_KEY_FLAG) {
                key = v & 31u;
                touch = v >> 10 & 3u;
                kc = key < 4u;
                sc = (key >= 4u && key < 8u) || key == 9u;
                hc = key >= 10u && key <= 16u;
            } else {
                lane = v & 7u;
                touch = v >> 4 & 3u;
                kc = lane == SYN_BD;
                sc = lane == SYN_SD || lane == SYN_CP;
                hc = lane == SYN_CH || lane == SYN_OH;
            }
            if (touch == SYN_GHOST)
                continue;
            ia_gv.k[st] |= (uint8_t)kc;
            ia_gv.s[st] |= (uint8_t)sc;
            ia_gv.h[st] |= (uint8_t)hc;
        }
        ia_gv.on = ia_gv.n != 0u;
        return;
    }
}
/* a track's hits locked to the groove; the genre's own figure (cell) leans it. BASS: the kick's steps (92 %), the cell's
 * pickups off the snare. CHORDS: the backbeat (a pad: seldom) and the odd kick. LEAD: the gaps between the kick and the snare.
 * 0 hits: no groove (the caller falls back to the cell) */
static uint32_t ia_gv_hits(uint32_t role, const char *cell, uint32_t len, uint32_t *at, uint32_t max)
{
    uint32_t n = 0, st, dens = 0, kn = 0, p;
    if (!ia_gv.on)
        return 0;
    for (p = 0; p < 16u; p++)
        dens += cell[p] == 'x';
    for (st = 0; st < ia_gv.n; st++)
        kn += ia_gv.k[st];
    for (st = 0; st < len && n < max; st++) {
        uint32_t d = st % ia_gv.n, k = ia_gv.k[d], s = ia_gv.s[d], cx = cell[st % 16u] == 'x', hit;
        if (role == CR_BASSR)
            hit = kn ? (k ? (uint32_t)ia_chance(92) : s ? 0u : cx ? (uint32_t)ia_chance(45) : (uint32_t)ia_chance(3)) : cx;
        else if (CR_CHORDY(role))
            hit = s ? ia_chance(dens <= 2u ? 25 : 85) : k ? dens >= 4u && ia_chance(30) : cx && ia_chance(20);
        else
            hit = k || s ? ia_chance(12) : cx ? ia_chance(70) : ia_chance(10);
        if (hit)
            at[n++] = st * SQ_TPS;
    }
    return n;
}

static void ia_chords(uint32_t tr, uint32_t *at, uint32_t n, uint32_t len)
{
    uint32_t i, end = len * SQ_TPS, c;
    for (c = 0; c * ia_h.per < len; c++) {            /* (a hit on every chord's first step) */
        uint32_t t = c * ia_h.per * SQ_TPS, k, has = 0;
        for (k = 0; k < n; k++)
            has |= at[k] / SQ_TPS == c * ia_h.per;
        if (!has && n < SQ_NEV) {
            for (k = n++; k > 0 && at[k - 1] > t; k--)
                at[k] = at[k - 1];
            at[k] = t;
        }
    }
    for (i = 0; i < n; i++) {
        uint32_t t = at[i], nx = i + 1u < n ? at[i + 1u] : end, step = t / SQ_TPS;
        uint32_t chg = (step / ia_h.per + 1u) * ia_h.per * SQ_TPS;   /* the next chord's start: never held past it */
        if (nx > chg)
            nx = chg;
        if (!ia_add(tr, t, nx - t, ia_chord_for(ia_deg_at(step)), SQ_CHORD, step % 4u ? 88u : 100u))
            return;
    }
}
static void ia_bass(uint32_t tr, const uint32_t *at, uint32_t n, uint32_t len, uint32_t bst)
{
    uint32_t i, end = len * SQ_TPS, j = 0, cs0 = 0xFFFFu;
    for (i = 0; i < n; i++) {
        uint32_t step = at[i] / SQ_TPS, nx = i + 1u < n ? at[i + 1u] : end, gap = nx - at[i], r = ia_rng() % 100u;
        uint32_t cs = step / ia_h.per * ia_h.per, hold;
        int32_t d = ia_deg_at(step), note, off = 0;
        if (cs != cs0) {                              /* (the hit's place in its chord) */
            cs0 = cs;
            j = 0;
        }
        hold = ia_chance(55) ? gap : gap / 2u;
        if (bst == IA_BS_WALK) {                      /* walking: root, third, fifth, third; the last of the chord steps up or down to the next */
            static const int8_t W[4] = {0, 2, 4, 2};
            uint32_t per_hits = ia_h.per / 4u;
            if (per_hits >= 3u && j + 1u == per_hits)
                off = ia_deg_at(cs + ia_h.per) - d + (ia_chance(50) ? 1 : -1);
            else
                off = W[j % 4u];
            hold = gap * 9u / 10u;
        } else if (bst == IA_BS_OCT) {                /* octaves in eighths: root, root up, .. */
            off = 0;
            hold = gap * 3u / 4u;
        } else if (bst == IA_BS_ROOT5) {              /* root and fifth in turn (a boom-chick) */
            off = j & 1u ? 4 : 0;
        } else if (bst == IA_BS_DRIVE) {              /* the root, eighth after eighth (a fifth at the end of the chord) */
            off = j && j + 1u == ia_h.per / 2u && ia_chance(35) ? 4 : 0;
            hold = gap * 3u / 4u;
        } else if (bst == IA_BS_PEDAL) {              /* the key's note held, whatever the chord */
            off = -d;
        } else {
            off = r < 60u ? 0 : r < 80u ? 4 : r < 90u ? 0 : 2;
        }
        note = ia_deg_note(28, d + off);
        if (bst == IA_BS_OCT && (j & 1u))
            note += 12;
        else if (bst == IA_BS_GROOVE && r >= 80u && r < 90u)
            note += 12;
        if (note > 55)
            note -= 12;
        j++;
        if (!ia_add(tr, at[i], hold ? hold : 1u, (uint32_t)note, SQ_NOTE, step % 4u ? 90u : 105u))
            return;
    }
}
static void ia_lead(uint32_t tr, const uint32_t *at, uint32_t n, uint32_t len)
{
    uint32_t i, end = len * SQ_TPS, h = 0, bt = 16u * SQ_TPS;
    int32_t deg[32], d = 0;
    uint32_t perbar = 0;
    static const int8_t CT[4] = {0, 2, 4, 7};         /* the chord's tones: root, third, fifth, the octave */
    for (i = 0; i < n && at[i] < bt; i++)             /* (the motif: a degree a hit of the first bar, over the chord) */
        perbar++;
    for (i = 0; i < perbar && i < 32u; i++) {
        uint32_t strong = !(at[i] / SQ_TPS % 4u) || !i, k, best = 0, bd = 99;
        if (!i) {
            d = CT[ia_rng() % 3u];
        } else if (strong || i + 1u == perbar) {      /* on the beat, and at the end: a chord tone near the last note */
            for (k = 0; k < 4u; k++) {
                uint32_t dd = (uint32_t)(CT[k] > d ? CT[k] - d : d - CT[k]) * 4u + (ia_rng() % 5u);
                if (dd < bd) {
                    bd = dd;
                    best = k;
                }
            }
            d = CT[best];
        } else {                                      /* between: a passing step, a repeat, now and then a leap */
            uint32_t r = ia_rng() % 100u;
            d = clamp(d + (r < 60u ? (ia_chance(50) ? 1 : -1) : r < 80u ? 0 : ia_rr(-3, 3)), -2, 9);
        }
        deg[i] = d;
    }
    for (i = 0; i < n; i++, h++) {
        uint32_t step = at[i] / SQ_TPS, nx = i + 1u < n ? at[i + 1u] : end, gap = nx - at[i];
        uint32_t bar = at[i] / bt, last = i + 1u == n || at[i + 1u] / bt != bar;
        int32_t dd = ia_deg_at(step) + (perbar ? deg[h % perbar] : 0);
        if (bar & 1u && last)                         /* (the answer: the second bar of a phrase comes home to the chord's root) */
            dd = ia_deg_at(step);
        else if (i >= perbar && ia_chance(15))
            dd += ia_rr(-1, 1);
        if (!ia_add(tr, at[i], ia_chance(50) ? gap : ia_chance(60) ? SQ_TPS : gap / 2u, (uint32_t)clamp(ia_deg_note(60, dd), 1, 127),
                    SQ_NOTE, step % 4u ? 90u : 105u))
            return;
    }
}

/* " 118-130 BPM": the genre's usual tempo (the throw does not set the tempo) */
static void ia_bpm_text(const ia_genre_t *g, char *t)
{
    char b[8];
    text_cat(t, " ");
    int_text(g->bpm_lo, b);
    text_cat(t, b);
    text_cat(t, "-");
    int_text(g->bpm_hi, b);
    text_cat(t, b);
}

/* ---- the throw */
static const char *ia_gem_name(uint32_t g) { return CR_CRYSTALS[g % CR_NCRYSTALS].name; }
static const ia_genre_t *ia_pick_genre(uint32_t tr)
{
    uint32_t i, w = 0, tot = 0, r, gem = set.crystal[tr] % CR_NCRYSTALS;
    if (ia_ui.genre)
        return &IA_GENRES[(ia_ui.genre - 1u) % IA_NGEN];
    for (i = 0; i < IA_NGEN; i++)                     /* RANDOM leans to the genres that suit the track's gem (3 to 1) */
        tot += IA_GENRES[i].gem == gem ? 3u : 1u;
    r = ia_rng() % tot;
    for (i = 0; i < IA_NGEN; i++) {
        w += IA_GENRES[i].gem == gem ? 3u : 1u;
        if (r < w)
            return &IA_GENRES[i];
    }
    return &IA_GENRES[0];
}
/* one track's pattern from the genre and the progression */
static void ia_write(uint32_t tr, const ia_genre_t *g, uint32_t pr)
{
    uint32_t len = sp_steps(tr), rh = ia_ui.rhythm, cn = 16u, jit = 0, role = ROLE(tr), gem = set.crystal[tr] % CR_NCRYSTALS;
    uint32_t at[SQ_NEV], n = 0, follow = 0;
    const char *cell, *own;
    ia_harmony(g, pr, len);
    if (role == CR_DRUMS) {                           /* (RHYTHM does not apply: the genre's bar, mutated, is the groove) */
        ia_drums(tr, g, len);
        return;
    }
    own = CR_CHORDY(role) ? (role == CR_GUITAR && g->gcell ? g->gcell : g->chord) : role == CR_BASSR ? g->bass : g->lead;   /* (a GUITAR strums its own figure) */
    ia_groove_read(tr);
    if (rh == IA_RANDOM)                              /* RANDOM and GENRE follow the drums (when there are any); a cell or GEM keeps its own timing */
        rh = ia_gv.on || ia_chance(40) ? (uint32_t)IA_GENRE : IA_C0 + ia_rng() % IA_NCELL;
    if (rh == IA_GEM) {
        uint32_t c = IA_GEMCELL[gem][ia_rng() % 3u];
        rh = IA_C0 + c;
        jit = gem == CRY_OBSIDIAN;
    }
    if (rh == IA_GENRE) {
        cell = own;
        follow = ia_gv.on;
    } else {
        uint32_t c = (rh - IA_C0) % IA_NCELL;
        cell = IA_CELL[c];
        if (IA_TRIPLET(c))
            cn = 12u;
    }
    if (role == CR_BASSR && rh == IA_GENRE && (g->bst == IA_BS_WALK || g->bst == IA_BS_OCT || g->bst == IA_BS_DRIVE)) {
        uint32_t st, stp = g->bst == IA_BS_WALK ? 4u : 2u;   /* a walking line, octaves, driving eighths: their own hits, the groove's tempo and feel */
        for (st = 0; st < len && n < SQ_NEV; st += stp)
            if (g->bst != IA_BS_DRIVE || !ia_chance(8))
                at[n++] = st * SQ_TPS;
    }
    if (!n && follow)
        n = ia_gv_hits(role, cell, len, at, SQ_NEV);
    if (!n)
        n = ia_hits(cell, cn, len, jit, at, SQ_NEV);
    if (CR_CHORDY(role))
        ia_chords(tr, at, n, len);
    else if (role == CR_BASSR)
        ia_bass(tr, at, n, len, rh == IA_GENRE ? g->bst : (uint32_t)IA_BS_GROOVE);
    else
        ia_lead(tr, at, n, len);
}
/* a track's instrument and preset from the genre's list for its role (a name not found: the next), the drums' kit one
 * of the genre's two, the reverb send by the genre's wet */
static void ia_sound(uint32_t tr, const ia_snd_t *s, const ia_genre_t *g)
{
    uint32_t role = ROLE(tr), gem = g->gem;
    if (role == CR_DRUMS) {
        set.inst[tr] = IN_DRUM;
        set.preset[tr] = (uint8_t)preset_by_name(IN_DRUM, s->kit[ia_rng() % 2u]);
    } else {
        const ia_set_t *l = CR_CHORDY(role) ? s->chord : role == CR_BASSR ? s->bass : s->lead;
        uint32_t i, at = ia_rng() % l->n, bi = 0, bp = 0, got = 0;
        for (i = 0; i < l->n; i++) {                  /* from a random start: the first that suits the genre's gem, else the first found */
            const ia_pk_t *k = &l->p[(at + i) % l->n];
            uint32_t p = preset_by_name(k->in, k->nm);
            if (!name_eq(synth_preset_name(INSTS[k->in]->engine, p), k->nm))
                continue;
            if (!got) {
                bi = k->in;
                bp = p;
                got = 1;
            }
            if (in_suits(k->in, p) == gem) {
                bi = k->in;
                bp = p;
                break;
            }
        }
        if (got) {                                    /* (the gem itself is never set here: track_sound re-suits it unless picked) */
            set.inst[tr] = (uint8_t)bi;
            set.preset[tr] = (uint8_t)bp;
            if (CR_CHORDY(role)) {                    /* a guitar preset: the track plays as a GUITAR (a strummed chord), any other as CHORDS */
                uint32_t want = bi == IN_GUITAR ? CR_GUITAR : CR_CHORDS;
                if (want != role && pst_fits(want, bi, bp))
                    role_set(tr, want);
                if (ROLE(tr) == CR_GUITAR) {
                    set.gtr[tr][GS_MODE] = g->gm;
                    set.gtr[tr][GS_DIV] = g->gdiv;
                }
            }
        }
    }
    set.send[tr] = (int8_t)clamp(((int32_t)s->wet - 50) * 64 / 50, -64, 63);
    track_sound(tr);
}
/* OCT+: throws (the selected track, or every track: K4), kept until the next throw; the first throw takes UNDO's
 * snapshot (the patterns, and the sound if K4 says SOUND), OCT- puts back what was there before it */
static void ia_throw(void)
{
    uint32_t sel = set.sel, all = ia_ui.scope & 1u, snd = ia_ui.scope >> 1, key = all ? 0xFFu : sel, tr, pr, pass;
    const ia_genre_t *g;
    char t[24] = "";
    if (sp_editing_refused())
        return;
    if (!ia_ui.pend || ia_ui.tr != key) {             /* the first throw: the one snapshot of every pattern and every sound */
        seq_undo_mark();
        for (tr = 0; tr < NT; tr++) {
            ia_ui.sv.inst[tr] = set.inst[tr];
            ia_ui.sv.preset[tr] = set.preset[tr];
            ia_ui.sv.send[tr] = set.send[tr];
            ia_ui.sv.role[tr] = set.role[tr];
            memcpy(ia_ui.sv.gtr[tr], set.gtr[tr], 3);
        }
        ia_ui.sv.tempo = set.tempo;
        ia_ui.sv.swing = set.swing;
        ia_ui.sv.shuffle = set.shuffle;
        ia_ui.sv.chord_set = set.chord_set;
        ia_ui.sv.root = set.root;
        ia_ui.pend = 1;
        ia_ui.tr = (uint8_t)key;
        ia_ui.snd = 0;
    }
    for (tr = 0; tr < NT; tr++)
        if (all || tr == sel)
            while (seq_count(tr))
                seq_ev_del(tr, seq_count(tr) - 1u);
    ia_ui.rng ^= plat_ms() * 2654435761u;
    if (!ia_ui.rng)
        ia_ui.rng = 0x9E3779B9u;
    g = ia_pick_genre(sel);
    pr = ia_ui.prog ? (ia_ui.prog - 1u) % IA_NPROG : ia_rng() % IA_NPROG;
    if (ia_prog(g, pr)[0] == IA_X)
        pr = 0;
    if (all && snd) {                                 /* the whole song's key: a chord set of the genre's mode, a root (one track keeps the song's) */
        uint32_t first = 0, nf = g->fam ? synth_chord_family(g->fam, &first) : 0u;   /* (the genre's own family of chord sets: its 7ths, sus and guitar shapes) */
        set.chord_set = (uint8_t)(nf ? first + ia_rng() % nf : (g->minor ? 8u : 0u) + ia_rng() % 8u);
        set.root = (uint8_t)(ia_rng() % 12u);
        harmony_set();
    }
    if (snd) {                                        /* the sounds first: a guitar chord preset makes the track a GUITAR (it strums), then the patterns */
        const ia_snd_t *s = &IA_SND[g->snd];
        for (tr = 0; tr < NT; tr++)
            if (all || tr == sel)
                ia_sound(tr, s, g);
        set.tempo = (uint8_t)clamp(g->bpm_lo + (int32_t)(ia_rng() % (uint32_t)(g->bpm_hi - g->bpm_lo + 1u)), 40, 240);
        seq_tempo(set.tempo);
        set.swing = g->sw16;                              /* the genre's feel: the 16ths swung, the eighths shuffled */
        seq_swing(set.swing);
        set.shuffle = g->sh8;
        seq_shuffle(set.shuffle);
        ctl_apply_all();
        set_dirty = 1;
        ia_ui.snd = 1;
    }
    for (pass = 0; pass < 2u; pass++)                 /* the drums first: the other tracks follow the groove they have just thrown */
        for (tr = 0; tr < NT; tr++)
            if ((all || tr == sel) && (ROLE(tr) == CR_DRUMS) == (pass == 0u))
                ia_write(tr, g, pr);
    ia_ui.last = g;
    text_cat(t, g->name);
    if (snd) {
        char b[8];
        text_cat(t, " ");
        int_text(set.tempo, b);
        text_cat(t, b);
    } else {
        ia_bpm_text(g, t);
    }
    app_say(all ? "IDEA ALL" : "IDEA", t);
}
/* OCT- puts back what was there before the first throw: the patterns (UNDO), the sound and the tempo */
static void ia_back(void)
{
    uint32_t tr;
    if (!ia_ui.pend) {
        app_say("IDEA", "NOTHING TO PUT BACK");
        return;
    }
    if (ch.running) {
        app_say("SEQ", "STOP THE SONG");
        return;
    }
    seq_undo();
    if (ia_ui.snd) {
        for (tr = 0; tr < NT; tr++) {
            set.inst[tr] = ia_ui.sv.inst[tr];
            set.preset[tr] = ia_ui.sv.preset[tr];
            set.send[tr] = ia_ui.sv.send[tr];
            if (set.role[tr] != ia_ui.sv.role[tr])
                role_set(tr, ia_ui.sv.role[tr]);
            memcpy(set.gtr[tr], ia_ui.sv.gtr[tr], 3);
            set.inst[tr] = ia_ui.sv.inst[tr];
            set.preset[tr] = ia_ui.sv.preset[tr];
            track_sound(tr);
        }
        set.tempo = ia_ui.sv.tempo;
        seq_tempo(set.tempo);
        set.swing = ia_ui.sv.swing;
        seq_swing(set.swing);
        set.shuffle = ia_ui.sv.shuffle;
        seq_shuffle(set.shuffle);
        if (set.chord_set != ia_ui.sv.chord_set || set.root != ia_ui.sv.root) {
            set.chord_set = ia_ui.sv.chord_set;
            set.root = ia_ui.sv.root;
            harmony_set();
        }
        ctl_apply_all();
        set_dirty = 1;
    }
    ia_ui.pend = 0;
    ia_ui.snd = 0;
    app_say("IDEA", "BACK");
}

#define IA_NRH (IA_C0 + IA_NCELL)
static const char *const IA_SCOPE[4] = {"TRACK", "ALL", "TRK+SOUND", "ALL+SOUND"};
static void ia_knob(uint32_t tr, uint32_t k, int32_t e)
{
    char w[48] = "";
    if (k == 0u) {
        ia_ui.genre = (uint8_t)wrapn(ia_ui.genre, e > 0 ? 1 : -1, IA_NGEN + 1u);
        text_cat(w, ia_ui.genre ? IA_GENRES[ia_ui.genre - 1u].name : "RANDOM");
        if (ia_ui.genre) {
            ia_bpm_text(&IA_GENRES[ia_ui.genre - 1u], w);
            text_cat(w, " ");
            text_cat(w, ia_gem_name(IA_GENRES[ia_ui.genre - 1u].gem));
        }
        app_say("GENRE", w);
    } else if (k == 1u && sp_drums(tr)) {             /* (DRUMS: K2 is how far the groove strays from the genre's bar) */
        static const char *const FEEL[4] = {"GENRE", "TIGHT", "LOOSE", "WILD"};
        ia_ui.feel = (uint8_t)wrapn(ia_ui.feel, e > 0 ? 1 : -1, 4u);
        app_say("FEEL", FEEL[ia_ui.feel]);
    } else if (k == 1u) {
        ia_ui.rhythm = (uint8_t)wrapn(ia_ui.rhythm, e > 0 ? 1 : -1, IA_NRH);
        text_cat(w, ia_ui.rhythm == IA_RANDOM ? "RANDOM" : ia_ui.rhythm == IA_GENRE ? "GENRE" : ia_ui.rhythm == IA_GEM ? "GEM" :
                    IA_CELLN[ia_ui.rhythm - IA_C0]);
        app_say("RHYTHM", w);
    } else if (k == 2u) {
        ia_ui.prog = (uint8_t)wrapn(ia_ui.prog, e > 0 ? 1 : -1, IA_NPROG + 1u);
        if (ia_ui.prog)
            int_text(ia_ui.prog, w);
        else
            text_cat(w, "RANDOM");
        app_say("PROG", w);
    } else {
        ia_ui.scope = (uint8_t)wrapn(ia_ui.scope, e > 0 ? 1 : -1, 4u);
        app_say("THROW", IA_SCOPE[ia_ui.scope]);
    }
}
static void ia_card(uint32_t tr, uint32_t k, const char **name, char *w)
{
    static const char *const N[4] = {"GENRE", "RHYTHM", "PROG", "THROW"};
    *name = k == 1u && sp_drums(tr) ? "FEEL" : N[k & 3u];
    if (k == 0u)
        text_cat(w, ia_ui.genre ? IA_GENRES[ia_ui.genre - 1u].name : "RANDOM");
    else if (k == 1u)
        text_cat(w, sp_drums(tr) ? (ia_ui.feel == 1u ? "TIGHT" : ia_ui.feel == 2u ? "LOOSE" : ia_ui.feel == 3u ? "WILD" : "GENRE") : ia_ui.rhythm == IA_RANDOM ? "RANDOM" : ia_ui.rhythm == IA_GENRE ? "GENRE" :
                    ia_ui.rhythm == IA_GEM ? "GEM" : IA_CELLN[ia_ui.rhythm - IA_C0]);
    else if (k == 2u) {
        if (ia_ui.prog)
            int_text(ia_ui.prog, w);
        else
            text_cat(w, "RANDOM");
    } else
        text_cat(w, IA_SCOPE[ia_ui.scope & 3u]);
}
