/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The PRESETS page's list (docs/DESIGN.md §9.4; after Yehnah's PRESETS page): one list over every instrument's presets,
 * NAME, TYPE and ENGINE a row, filtered by TYPE, jumped through by ENGINE and LETTER, sorted ENGINE (the engines A to Z,
 * each its INIT first, then A to Z), TYPE (the types A to Z, each A to Z) or A-Z. The list is built in the main loop when
 * the sort changes; the page (view.c) draws a window of it round the track's own preset. TYPE's USER (second last, before
 * INIT: DESIGN §9.4.1, song/userpre.c) lists the user presets, in slot order, after the others in the one list (an entry
 * with PR_UBIT: the slot in its low byte); there K4 is ACTION, not SORT. No favourites yet. Part of app.c's unity build
 * (play.c includes it). */

enum { PS_ENGINE, PS_TYPE, PS_AZ, PS_NSORT };
static const char *const PS_SORT_N[PS_NSORT] = {"ENGINE", "TYPE", "A-Z"};
/* the types (synth.h SYN_T_*): their names, a row's short one */
static const char *const PT_NAME[SYN_NTYPES] = {"-", "BASS", "LEAD", "PAD", "KEYS", "PIANO", "ORGAN", "PLUCK", "GUITAR",
                                                "HARP", "BELL", "MALLET", "STRINGS", "BRASS", "WIND", "VOICE", "ARP",
                                                "DRUM", "FX", "INIT", "ACOUSTIC"};
static const char *const PT_ABBR[SYN_NTYPES] = {"", "BASS", "LEAD", "PAD", "KEYS", "PNO", "ORGN", "PLCK", "GTR", "HARP",
                                                "BELL", "MLLT", "STR", "BRAS", "WIND", "VOX", "ARP", "DRUM", "FX", "INIT",
                                                "ACST"};

#define PR_MAX 1280u
static uint16_t pr_list[PR_MAX];   /* engine << 8 | preset, in the sort's order */
static uint16_t pr_n;
static uint8_t pr_sort, pr_type, pr_built = 0xFFu;   /* the sort, the TYPE shown (0: ALL), the sort the list has */

#define PR_USER 0xF0u                              /* pr_type: TYPE's USER */
#define PR_UBIT 0x8000u                            /* a list entry that is a user preset: its slot in the low byte */
static uint32_t pr_gen;                            /* (counts the list's builds: what pr_count's answer kept depends on) */
#define PR_NONE 0xFFFFu
static uint16_t pr_want = PR_NONE;                 /* a sound walked to and not loaded yet: loaded once the knob rests (a fast turn loaded every
                                                    * one it passed: a sound's load is slow, and the page lagged) */
static uint32_t pr_want_ms, pr_want_tr;
static uint8_t pr_act;                             /* USER's K4: 0 OFF, 1 SAVE NEW, 2 REPLACE Un, 3 DELETE */
static uint8_t up_from[NT];                        /* the slot a track's sound was loaded from or saved to (0 none; valid while the slot is
                                                    * there and holds the track's instrument and preset) */
static uint8_t up_cur;                             /* USER's cursor, a slot (0: the track's sound's): its own, so it passes a user
                                                    * preset the track's role refuses (it had stayed on the sound, and stuck) */
static uint32_t pr_eng(uint16_t e) { return e & PR_UBIT ? up_engine(e & 0xFFu) : e >> 8; }
static uint32_t pr_pre(uint16_t e) { return e & PR_UBIT ? up_preset(e & 0xFFu) : e & 0xFFu; }
static const char *pr_tname(uint32_t t) { return t == PR_USER ? "USER" : PT_NAME[t % SYN_NTYPES]; }
static const char *pr_name(uint16_t e) { return synth_preset_name(pr_eng(e), pr_pre(e)); }
static uint32_t pr_ty(uint16_t e) { return synth_preset_type(pr_eng(e), pr_pre(e)); }

static int pr_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

static int pr_before(uint16_t a, uint16_t b)       /* a comes before b in the sort */
{
    int d;
    if (pr_sort == PS_ENGINE) {
        if (pr_eng(a) != pr_eng(b))
            return pr_eng(a) < pr_eng(b);
        {
            const int ia = pr_ty(a) == SYN_T_INIT, ib = pr_ty(b) == SYN_T_INIT;
            if (ia != ib)
                return ia;
        }
    } else if (pr_sort == PS_TYPE) {
        const uint32_t ta = pr_ty(a), tb = pr_ty(b);
        if (ta != tb)
            return pr_strcmp(PT_NAME[ta % SYN_NTYPES], PT_NAME[tb % SYN_NTYPES]) < 0;
    }
    d = pr_strcmp(pr_name(a), pr_name(b));
    return d ? d < 0 : a < b;
}

/* The list is built in steps (the user, 2026-12-08: a sort in one go froze the whole device, the LEDs too: each compare reads two
 * names out of flash). pr_build_step(budget) goes on with a shell sort (the order is total, so any sort gives the same list) for
 * `budget` compares and says when it is done; the page asks a step each frame and shows SORTING until then; a handler that needs
 * the list at once (pr_build) runs it through. A sort asked for while one runs starts again. */
static void view_mark_head(void);                  /* (view.c: the head's rows drawn again) */
static struct { uint32_t i, j, base; uint16_t v; uint8_t gi, inner, sort, on; } pr_srt;
static const uint16_t PR_GAP[] = {701, 301, 132, 57, 23, 10, 4, 1};
#define PR_NGAP (sizeof PR_GAP / sizeof PR_GAP[0])
static void pr_build_begin(void)
{
    uint32_t e, p;
    pr_n = 0;
    for (e = 0; e < SYN_NENGINES; e++)
        for (p = 0; p < synth_npresets(e) && pr_n < PR_MAX; p++)
            pr_list[pr_n++] = (uint16_t)(e << 8 | p);
    pr_srt.base = pr_n;
    pr_srt.gi = 0;
    pr_srt.i = PR_GAP[0];
    pr_srt.inner = 0;
    pr_srt.sort = pr_sort;
    pr_srt.on = 1;
    pr_built = 0xFFu;
    view_mark_head();
}
static int pr_build_step(uint32_t budget)          /* 1: the list is built and sorted */
{
    uint32_t i;
    if (pr_built == pr_sort)
        return 1;
    if (!pr_srt.on || pr_srt.sort != pr_sort)
        pr_build_begin();
    while (pr_srt.gi < PR_NGAP) {
        const uint32_t g = PR_GAP[pr_srt.gi];
        while (pr_srt.i < pr_srt.base) {
            if (!pr_srt.inner) {
                pr_srt.v = pr_list[pr_srt.i];
                pr_srt.j = pr_srt.i;
                pr_srt.inner = 1;
            }
            while (pr_srt.j >= g && pr_before(pr_srt.v, pr_list[pr_srt.j - g])) {
                pr_list[pr_srt.j] = pr_list[pr_srt.j - g];
                pr_srt.j -= g;
                if (!--budget)
                    return 0;
            }
            pr_list[pr_srt.j] = pr_srt.v;
            pr_srt.inner = 0;
            pr_srt.i++;
        }
        if (++pr_srt.gi < PR_NGAP)
            pr_srt.i = PR_GAP[pr_srt.gi];
    }
    for (i = 0; i < up_n() && pr_n < PR_MAX; i++)       /* (the user presets last, in slot order: what USER shows) */
        pr_list[pr_n++] = (uint16_t)(PR_UBIT | up_slot_nth(i));
    pr_gen++;
    pr_srt.on = 0;
    pr_built = pr_sort;
    view_mark_head();                                  /* (the count and place were 0 while it sorted) */
    return 1;
}
static void pr_build(void) { while (!pr_build_step(0x7FFFFFFFu)) ; }

static int pr_fits(uint32_t tr, uint16_t e);
static int pr_on(uint32_t tr, uint16_t e);
static int pr_shows(uint16_t e)
{
    if (pr_type == PR_USER)
        return (e & PR_UBIT) != 0;
    return !(e & PR_UBIT) && pr_fits(set.sel, e) && (!pr_type || pr_ty(e) == pr_type);
}
static uint32_t pr_slot(uint32_t tr)               /* the slot the track's sound is from, 0 none */
{
    const up_ix_t *r = up_row(up_from[tr % NT]);
    return r && r->inst == set.inst[tr % NT] && r->preset == set.preset[tr % NT] ? r->slot : 0u;
}

/* a TYPE filter the track's sound is not of (the sound changed elsewhere: another page, a role, a section, a user preset) is let
 * go: ALL, so the list's cursor is the sound (it had shown the sound among rows of another type, and the count and K4 went
 * wrong with it). USER stays (the sound need not be one) */
static void pr_sync(uint32_t tr)
{
    if (pr_built != pr_sort)                           /* (a sort going on: pr_build_step, once a frame by the page's signature, not by each band's draw) */
        return;
    if (pr_want == PR_NONE && pr_type && pr_type != PR_USER && !pr_on(tr, (uint16_t)(INST(tr)->engine << 8 | set.preset[tr]))) {
        pr_type = 0;
        pr_act = 0;
    }
}

/* the place of the track's own preset in the whole list; the count the filter shows, and the cursor's place among them */
static uint32_t pr_at(uint32_t tr)
{
    uint32_t i;
    uint16_t me = (uint16_t)(INST(tr)->engine << 8 | set.preset[tr]);
    if (pr_built != pr_sort)
        pr_build();
    if (pr_want != PR_NONE && tr == pr_want_tr) {      /* (the cursor is where the knob went, the sound follows) */
        for (i = 0; i < pr_n && pr_list[i] != pr_want; i++)
            ;
        if (i < pr_n)
            return i;
    }
    if (pr_type == PR_USER) {                          /* USER: its cursor, else the slot the sound came from, else the first */
        const uint32_t s = up_cur && up_row(up_cur) ? up_cur : pr_slot(tr);
        uint32_t first;
        for (i = 0; i < pr_n && !(pr_list[i] & PR_UBIT); i++)
            ;
        first = i;
        for (; s && i < pr_n && pr_list[i] != (uint16_t)(PR_UBIT | s); i++)
            ;
        return i < pr_n ? i : first < pr_n ? first : 0u;
    }
    for (i = 0; i < pr_n && pr_list[i] != me; i++)
        ;
    return i < pr_n ? i : 0u;
}
static uint32_t pr_count(uint32_t at, uint32_t *rank)
{
    /* the shown entries and the cursor's place among them. The count is found once while nothing it depends on moves (set.sel and its
     * role decide what fits, the sort and the type what shows, pr_gen the list); the place moves with the cursor by counting only the
     * shown entries between where it was and where it is (a walk is a detent or two: a count of the whole list each time, two names'
     * flash reads an entry, froze the page when turned fast) */
    static uint32_t key_n, key_role, key_sel, key_cnt, key_gen = 0xFFFFFFFFu, key_at, key_rank;
    static uint8_t key_sort, key_type;
    uint32_t i;
    if (key_gen != pr_gen || key_n != pr_n || key_role != ROLE(set.sel) || key_sel != set.sel || key_sort != pr_sort ||
        key_type != pr_type) {
        uint32_t n = 0;
        for (i = 0; i < pr_n; i++)
            n += pr_shows(pr_list[i]);
        key_cnt = n;
        key_gen = pr_gen;
        key_n = pr_n;
        key_role = ROLE(set.sel);
        key_sel = set.sel;
        key_sort = pr_sort;
        key_type = pr_type;
        key_at = 0;                                    /* (the place counted from the top) */
        key_rank = 0;
    }
    if (at > key_at)
        for (i = key_at; i < at && i < pr_n; i++)
            key_rank += pr_shows(pr_list[i]);
    else
        for (i = at; i < key_at && i < pr_n; i++)
            key_rank -= pr_shows(pr_list[i]);
    key_at = at;
    *rank = key_rank;
    return key_cnt;
}/* the page's rows: the shown entry at the cursor and the PR_WIN - 1 shown after it (the cursor the top row, the user, 2026-12-08),
 * -1 past the list's end. The draw asks for them many times a frame (a band run each) and a filter can leave hundreds of entries
 * between two shown ones, so they are found once and kept while nothing they depend on moves */
#define PR_WIN 7u
static int32_t pr_row(uint32_t at, uint32_t r)
{
    static int32_t win[PR_WIN];
    static uint32_t key_at = 0xFFFFFFFFu, key_n, key_gen, key_sel, key_role;
    static uint8_t key_sort, key_type;
    if (key_at != at || key_n != pr_n || key_gen != pr_gen || key_sel != set.sel || key_role != ROLE(set.sel) ||
        key_sort != pr_sort || key_type != pr_type) {
        int32_t i = (int32_t)at;
        uint32_t k;
        win[0] = (int32_t)at;
        for (k = 1; k < PR_WIN; k++) {
            while (i >= 0 && ++i < (int32_t)pr_n && !pr_shows(pr_list[i]))
                ;
            if (i >= (int32_t)pr_n && pr_type == PR_USER)  /* (USER is short: its rows go round, all of them in sight) */
                for (i = 0; i < (int32_t)at && !pr_shows(pr_list[i]); i++)
                    ;
            if (i >= (int32_t)pr_n || (i == (int32_t)at && k))
                i = -1;
            win[k] = i;
        }
        key_at = at;
        key_n = pr_n;
        key_gen = pr_gen;
        key_sel = set.sel;
        key_role = ROLE(set.sel);
        key_sort = pr_sort;
        key_type = pr_type;
    }
    return win[r % PR_WIN];
}

/* ------------------------------------------------------------------------------------------- the knobs --- */
/* (the track's role decides what it may hold: the DRUMS track DRUM's kits only, the others never a kit) */
static int pr_fits(uint32_t tr, uint16_t e)
{
    if (e & PR_UBIT)                                   /* (a user preset: the role refuses it when loaded, with a word) */
        return 1;
    return (ROLE(tr) == CR_DRUMS) == (pr_eng(e) == SYN_DRUM) && (!CR_CHORDY(ROLE(tr)) || !synth_preset_mono(pr_eng(e), pr_pre(e)));
}
static int pr_on(uint32_t tr, uint16_t e)
{
    if (pr_type == PR_USER)
        return (e & PR_UBIT) != 0;
    return !(e & PR_UBIT) && pr_fits(tr, e) && (!pr_type || pr_ty(e) == pr_type);
}

static void pr_load_now(uint32_t tr, uint32_t i)  /* the list's entry i into the track */
{
    uint16_t e = pr_list[i % pr_n];
    if (e & PR_UBIT) {                                 /* a user preset: all of it (the gem setup too) */
        char u[8];
        int rc;
        u[0] = 'U';
        u[1] = 0;
        int_text((int32_t)(e & 0xFFu), u + 1);
        rc = up_load(tr, e & 0xFFu);
        if (!rc) {
            up_from[tr] = (uint8_t)(e & 0xFFu);
            app_say(u, pr_name(e));
        } else {
            app_say(u, rc == 2 ? "NOT FOR THIS ROLE" : rc == 3 ? "STOP THE SONG FIRST" : "GONE");
        }
        return;
    }
    set.inst[tr] = (uint8_t)pr_eng(e);
    set.preset[tr] = (uint8_t)pr_pre(e);
    track_sound(tr);
    ctl_apply_all();
    set_dirty = 1;
    app_say("PRESET", pr_name(e));
}
static void pr_load(uint32_t tr, uint32_t i)     /* the cursor to list entry i; the sound loads when the knob rests (pr_flush) */
{
    pr_want = pr_list[i % pr_n];
    if (pr_want & PR_UBIT)
        up_cur = (uint8_t)(pr_want & 0xFFu);
    pr_want_tr = tr;
    pr_want_ms = plat_ms();
}
static void pr_flush(uint32_t force)             /* (each frame) a sound waiting, the knob still for 120 ms (or at once: force) */
{
    uint32_t i;
    if (pr_want == PR_NONE || (!force && plat_ms() - pr_want_ms < 120u))
        return;
    for (i = 0; i < pr_n && pr_list[i] != pr_want; i++)
        ;
    pr_want = PR_NONE;
    if (i < pr_n)
        pr_load_now(pr_want_tr, i);
}

/* the first entry on, from at round the list in direction d (+-1, at itself not counted), that ok takes; -1 none */
static int32_t pr_seek(uint32_t tr, uint32_t at, int32_t d, int (*ok)(uint32_t, uint16_t, uint16_t))
{
    uint32_t k;
    for (k = 1; k <= pr_n; k++) {
        uint32_t i = (uint32_t)(((int32_t)at + d * (int32_t)k) % (int32_t)pr_n + (int32_t)pr_n) % pr_n;
        if (pr_on(tr, pr_list[i]) && ok(tr, pr_list[at], pr_list[i]))
            return (int32_t)i;
    }
    return -1;
}
static int pr_any(uint32_t tr, uint16_t a, uint16_t b) { (void)tr; (void)a; (void)b; return 1; }
static uint8_t pr_seek_key;                      /* (the engine or letter a jump looks for) */
static int pr_eng_is(uint32_t tr, uint16_t a, uint16_t b) { (void)tr; (void)a; return pr_eng(b) == pr_seek_key; }
static int pr_let_is(uint32_t tr, uint16_t a, uint16_t b) { (void)tr; (void)a; return (uint8_t)pr_name(b)[0] == pr_seek_key; }

/* the first shown entry (in the list's order) whose key is k: engine or letter */
static int32_t pr_first(uint32_t tr, int (*ok)(uint32_t, uint16_t, uint16_t), uint32_t k)
{
    pr_seek_key = (uint8_t)k;
    return pr_seek(tr, pr_n - 1u, 1, ok);
}

/* PRESET on the PRESETS page: the next shown entry (round the list) */
static void pr_walk(uint32_t tr, int32_t e)
{
    pr_sync(tr);
    uint32_t at = pr_at(tr);
    int32_t i = (int32_t)at;
    while (e) {
        int32_t j = pr_seek(tr, (uint32_t)i, e > 0 ? 1 : -1, pr_any);
        if (j < 0)
            return;
        i = j;
        e += e > 0 ? -1 : 1;
    }
    pr_load(tr, (uint32_t)i);
}

/* K1 TYPE: ALL, then the types A to Z that this track has, INIT last (Yehnah's walk); the track's sound stays if it
 * is of the type, else the type's first */
static void pr_type_step(uint32_t tr, int32_t e)
{
    uint8_t order[SYN_NTYPES + 1u];
    uint32_t n = 1, i, j, cur = 0, at, have = 0;
    order[0] = 0;
    {                                                  /* (the types this track has: one pass over the list, kept while the list and the role stay) */
        static uint32_t k_have, k_gen = 0xFFFFFFFFu, k_role, k_n;
        if (k_gen != pr_gen || k_role != ROLE(tr) || k_n != pr_n) {
            k_have = 0;
            for (j = 0; j < pr_n; j++)
                if (!(pr_list[j] & PR_UBIT) && pr_fits(tr, pr_list[j]))
                    k_have |= 1u << pr_ty(pr_list[j]);
            k_gen = pr_gen;
            k_role = ROLE(tr);
            k_n = pr_n;
        }
        have = k_have;
    }
    for (i = 1; i < SYN_NTYPES; i++) {                 /* the types A to Z, INIT last, those the track has */
        uint32_t has = have >> i & 1u, t = i;
        if (!has)
            continue;
        for (j = n; j > 1u && t != SYN_T_INIT && (order[j - 1u] == SYN_T_INIT || pr_strcmp(PT_NAME[order[j - 1u]], PT_NAME[t]) > 0); j--)
            order[j] = order[j - 1u];
        order[j] = (uint8_t)t;
        n++;
    }
    if (n > 1u && order[n - 1u] == SYN_T_INIT) {       /* USER second last, before INIT (shown empty too: SAVE is there) */
        order[n] = SYN_T_INIT;
        order[n - 1u] = PR_USER;
    } else {
        order[n] = PR_USER;
    }
    n++;
    for (i = 0; i < n; i++)
        if (order[i] == pr_type)
            cur = i;
    pr_type = order[(uint32_t)(((int32_t)cur + e) % (int32_t)n + (int32_t)n) % n];
    pr_act = 0;
    app_say("TYPE", pr_type ? pr_tname(pr_type) : "ALL");
    if (pr_type == PR_USER) {                          /* (nothing loaded by arriving: SAVE NEW needs the sound as it is) */
        up_cur = 0;
        return;
    }
    at = pr_at(tr);
    if (!pr_on(tr, pr_list[at])) {
        int32_t f = pr_seek(tr, pr_n - 1u, 1, pr_any);
        if (f >= 0)
            pr_load(tr, (uint32_t)f);
    }
}

/* K2 ENGINE / K3 LETTER: on to the next (or back to the previous) engine or first letter the shown list has, its
 * first sound loaded */
static void pr_jump(uint32_t tr, int32_t e, int letter)
{
    /* the engines and first letters the shown list has: found in one pass and kept while nothing they depend on moves. (Each wanted
     * letter was looked for with a pass of its own, and past the last one up to 100 passes found nothing: the page froze at the loop
     * round from Z to A) */
    static uint32_t k_eng, k_let[4], k_gen = 0xFFFFFFFFu, k_n, k_role, k_sel;
    static uint8_t k_type;
    uint32_t at = pr_at(tr), k = letter ? (uint8_t)pr_name(pr_list[at])[0] : pr_eng(pr_list[at]), span = letter ? 128u : SYN_NENGINES, s, i;
    if (k_gen != pr_gen || k_n != pr_n || k_role != ROLE(tr) || k_sel != tr || k_type != pr_type) {
        k_eng = k_let[0] = k_let[1] = k_let[2] = k_let[3] = 0;
        for (i = 0; i < pr_n; i++)
            if (pr_on(tr, pr_list[i])) {
                const uint32_t c = (uint8_t)pr_name(pr_list[i])[0] & 127u;
                k_eng |= 1u << pr_eng(pr_list[i]);
                k_let[c >> 5] |= 1u << (c & 31u);
            }
        k_gen = pr_gen;
        k_n = pr_n;
        k_role = ROLE(tr);
        k_sel = tr;
        k_type = pr_type;
    }
    for (s = 1; s < span; s++) {
        uint32_t q = (uint32_t)(((int32_t)k + (e > 0 ? 1 : -1) * (int32_t)s) % (int32_t)span + (int32_t)span) % span;
        int32_t f;
        if (!(letter ? k_let[q >> 5] >> (q & 31u) & 1u : k_eng >> q & 1u))
            continue;
        f = pr_first(tr, letter ? pr_let_is : pr_eng_is, q);
        if (f >= 0) {
            pr_load(tr, (uint32_t)f);
            return;
        }
    }
}

static void pr_knob(uint32_t tr, uint32_t k, int32_t e)
{
    if (k != 3u && pr_built != pr_sort)
        pr_build();
    if (k)
        pr_sync(tr);
    if (k == 0u)
        pr_type_step(tr, e);
    else if (k == 1u)
        pr_jump(tr, e, 0);
    else if (k == 2u)
        pr_jump(tr, e, 1);
    else if (pr_type == PR_USER) {                     /* K4 ACTION: OFF, SAVE NEW, REPLACE Un, DELETE (the last two with a user preset to act on) */
        uint32_t a = pr_act, tries;
        for (tries = 0; tries < 4u; tries++) {
            a = (a + (e > 0 ? 1u : 3u)) % 4u;
            if (a < 2u || up_n())
                break;
        }
        pr_act = (uint8_t)a;
        app_say("ACTION", a == 0u ? "OFF" : a == 1u ? "SAVE NEW" : a == 2u ? "REPLACE" : "DELETE");
    } else {
        pr_sort = (uint8_t)((pr_sort + (e > 0 ? 1u : PS_NSORT - 1u)) % PS_NSORT);   /* (the list is rebuilt once a frame, not a detent) */
        app_say("SORT", PS_SORT_N[pr_sort]);
    }
}

/* OCT+ on USER with an ACTION set (play.c): SAVE NEW at once; REPLACE and DELETE ask first (the slot at the cursor) */
static uint32_t pr_cur_slot(uint32_t tr)
{
    uint16_t e;
    if (pr_built != pr_sort)
        pr_build();
    e = pr_list[pr_at(tr)];
    return e & PR_UBIT ? e & 0xFFu : 0u;
}
static void pr_say_slot(const char *a, uint32_t slot, const char *b)
{
    char u[8];
    u[0] = 'U';
    int_text((int32_t)slot, u + 1);
    app_say(a, b[0] ? b : u);
}
static void pr_save_new(uint32_t tr)              /* the track's sound into a new user preset (USER's SAVE NEW; SAVE held) */
{
    uint32_t need = 0;
    uint32_t r;
    synth_assist_commit(tr);                          /* (ASSIST pending: kept, so its positions are saved with its values) */
    r = up_put(tr, 0u, &need);
    if (r) {
        up_from[tr] = (uint8_t)r;
        up_cur = (uint8_t)r;
        pr_built = 0xFFu;
        pr_say_slot("SAVED", r, "");
    } else if (song_busy()) {
        app_say("STOP THE SONG", "FIRST");
    } else if (up_n() >= UP_MAX) {
        app_say("BANK FULL", "64 SOUNDS");
    } else {
        char b[40], n1[12], n2[12];
        int_text((int32_t)need, n1);
        int_text((int32_t)up_free(), n2);
        b[0] = 0;
        text_cat(b, "NEEDS ");
        text_cat(b, n1);
        text_cat(b, " B, ");
        text_cat(b, n2);
        text_cat(b, " LEFT");
        app_say("BANK FULL", b);
    }
}
static void pr_act_do(uint32_t tr)
{
    pr_flush(1);                                       /* (the sound at the cursor, not the one before) */
    if (pr_act == 1u) {
        pr_save_new(tr);
        pr_act = 0;
    } else if (pr_act >= 2u) {
        const uint32_t slot = pr_cur_slot(tr);
        if (!slot) {
            app_say("NO USER SOUND", "TO ACT ON");
            pr_act = 0;
        } else {
            ui.pick = (uint8_t)slot;
            ui.ask = pr_act == 2u ? ASK_UREPLACE : ASK_UDELETE;
            pr_say_slot(pr_act == 2u ? "REPLACE?" : "DELETE?", slot, "OCT+ YES");
        }
    }
}
static void pr_ask_answer(uint32_t tr, uint32_t a, int yes)
{
    const uint32_t slot = ui.pick;
    uint32_t need;
    pr_act = 0;
    if (!yes) {
        app_say(a == ASK_UREPLACE ? "REPLACE" : "DELETE", "NO");
    } else if (a == ASK_UREPLACE) {
        if (up_put(tr, slot, &need)) {
            up_from[tr] = (uint8_t)slot;
            pr_built = 0xFFu;
            pr_say_slot("REPLACED", slot, "");
        } else {
            app_say(song_busy() ? "STOP THE SONG" : "BANK FULL", song_busy() ? "FIRST" : "NOT REPLACED");
        }
    } else {
        up_del(slot);
        pr_built = 0xFFu;
        pr_say_slot("DELETED", slot, "");
    }
}
