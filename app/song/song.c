/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The song (docs/DESIGN.md §4.1): Yehnah's projects, sections and arrangement (~/fm1/yehnah firmware/src/song_chain.c,
 * song_main.c, song_play.c: after SLOOP 2.4.1's arranger, isod89/sloop-fm1, GPL-3.0), rewritten small for this
 * firmware's sequencer and store. Part of app.c's unity build (included at its end, before the UI).
 *
 *   project     APP_NPROJ (4), each APP_NSECT (4) sections A..D and an arrangement
 *   section     a store object (OBJ_SEC0 + project * 4 + section): the music as it was saved, its settings (every
 *               track's role, sound, crystal, controls, arp, key, level, mute, seed; the set and ROOT, tempo, swing, the
 *               space) and its four patterns, packed (seq_pack). Not the instrument's own settings (globals_from):
 *               the music is not kept over a power-off (it starts from the defaults, as Yehnah's with RESTORE LAST
 *               OFF): a section loaded brings it back
 *   arrangement up to SONG_ROWS rows, each a section and its bars (1..64), and per track the bars it sits out from the
 *               row's start and from its end (TRIM); an END: STOP, x2 .. x8, LOOP
 *   playing     a section goes in on the bar, every track from its step 1: the main loop loads it from the store into
 *               the stage (sg) as soon as it is the next, applies its settings in the last moments before the bar
 *               (SONG_EARLY_MS: its sounds ready for the downbeat) and the audio interrupt swaps its patterns in on the
 *               bar (song_bar, from seq_hook_bar). Not ready in time: the row plays another bar (as Yehnah's)
 *   the music kept   PLAY on a song (or a section's preview) keeps the music as it was in OBJ_LIVE; it comes back when
 *               the song ends or is stopped
 *   live        (REC layer) a section in on the next bar (stopped: at once); two or more in one hold: a quick chain,
 *               each its longest pattern's bars, round and round; LOOP / SONG (what PLAY plays); SONG REC writes the
 *               sections played and their bars into the project's rows
 * The flash is written only while stopped (a write stops the sound for a moment: plat.h). */

#define SONG_ROWS 16u
#define SONG_BARS 64u
#define SONG_FOREVER 255u                        /* END: LOOP */
#define SONG_MAGIC 0x33474E53u                   /* "SNG3" (2026-12-15: four sections a project; SNG2 2026-11-25: the pool moved): the index */
#define SEC_MAGIC 0x41434553u                    /* "SECA" (2026-12-15: four sections a project, the ids moved); "SEC9" (2026-12-03: the edits as a list as long as they are, after the head; SEC8, 2026-12-03: an event's at / len 13 bits, its val 12; SEC7, 2026-12-02: the edits' index 16 bits; SEC6, 2026-11-29: the spiced events, SEQ's pages): a section, or the
                                                    * music kept */
#define SEC_LIVE 0xFEu                           /* sg.row: a live jump, not a row */
#define SONG_EARLY_MS 60u                        /* a section's settings go in this long before its bar, at most */
#define AUTOSAVE_MS 1500u                        /* stopped and left alone this long: the instrument's own settings
                                                 * and the arrangements saved */

typedef struct { uint8_t sec, bars, cut[NT][2]; } song_row_t;   /* cut: the bars sat out from the start, from the end */
typedef struct { uint8_t n, end, rsv[2]; song_row_t row[SONG_ROWS]; } song_t;
typedef struct { uint32_t magic; uint8_t cur, rsv[3]; song_t song[APP_NPROJ]; } song_idx_t;

/* a section in the store: its head, then its events packed, stored up to the last. The music kept is the head alone
 * (OBJ_LIVE: cur too), its tracks' events each an object of their own (OBJ_LIVE0 + track: packed through live_buf,
 * not the stage, so UNDO stays) */
typedef struct { uint32_t magic; uint8_t steps[NT], n[NT]; } sec_head_t;   /* (a head's start) */
typedef struct {
    uint32_t magic;
    uint8_t steps[NT], n[NT];                    /* each pattern's steps and events (sec_head_t) */
    uint8_t cur, rsv;                            /* (OBJ_LIVE) the section it was (+1, 0 none) */
    uint16_t edlen;                              /* the edits' bytes after the head (SEC9: just what the edits take, not 4 x 85) */
    uint8_t nsp[NT];                             /* each pattern's spiced events (after its events: seq_pack) */
    settings_t s;
} sec_hd_t;
/* a record: the head, the edits (each track's synth_edit_pack list, 1 + 4 per edit), then its events packed */
#define SEC_BODY (NT * SYN_EDIT_BYTES + NT * SQ_PACKMAX)
typedef struct {
    sec_hd_t h;
    uint8_t body[SEC_BODY];
} sec_rec_t;
typedef struct {                                 /* the music kept's head object (OBJ_LIVE): the head and the edits */
    sec_hd_t h;
    uint8_t ed[NT * SYN_EDIT_BYTES];
} sec_hdb_t;
#define SEC_HEAD ((uint32_t)sizeof(sec_hd_t))
/* the stage (the next section, and the buffer a section is packed into) is UNDO's buffer, seq_scratch: a section going
 * in replaces the music UNDO knew (sg_rec forgets it) */
#define SGR ((sec_rec_t *)seq_scratch)
static uint8_t *rec_ev(const sec_rec_t *r) { return (uint8_t *)r->body + r->h.edlen; }   /* the events, after the edits */
_Static_assert(sizeof(sec_rec_t) <= sizeof(sq_pat_t) * SQ_TRACKS, "a section fits UNDO's buffer");
static uint8_t live_buf[SQ_PACKMAX] __attribute__((section(".pool")));   /* a track of the music kept, packed */
/* a store object's payload: a sector less its 256 B header. (Not 3584 as before 2026-12-03: the update loader looks for its
 * records outside the data area 0x97000..0xE0000, which holds the pool: base/bsp/loader/ldr_core.c LDR_DATA_LO / HI) */
#define ST_PAYLOAD_MAX_APP 3840u
#define SEC_MAX ST_PAYLOAD_MAX_APP                   /* a record at most (its head, edits, events and spiced ones: sec_save refuses more) */
#define SEC_LEN(n, nsp) ((n) * SQ_PACKED + (nsp) * SQ_SPACKED)
_Static_assert(SEC_HEAD + NT * SYN_EDIT_BYTES0 + NT * SQ_NEV * SQ_PACKED <= SEC_MAX, "a section's head, edits and events fit a store object (the assist's layer moves ride on top: sec_save refuses TOO FULL)");
_Static_assert(sizeof(song_idx_t) <= SEC_MAX, "the index fits a store object");

static song_idx_t sidx;
static uint8_t sidx_dirty;
static uint8_t sec_used[APP_NPROJ];              /* a bit a section: saved */
static uint8_t sec_nbars[APP_NPROJ][APP_NSECT];  /* .. its longest pattern's bars */

static struct {                                  /* what plays: a song, a quick chain or a preview */
    song_t cfg;                                  /* (a copy: the project's rows, or the chain's) */
    volatile uint8_t running, loop, kept, row, remaining, pass, armed_bar, ended;
    volatile uint8_t cut;                        /* the tracks sitting this bar out (TRIM): a bit each */
    volatile uint32_t taken;                     /* sections gone in (the screen) */
    uint8_t keep_cur;                            /* the section the kept music was (+1) */
} ch;
static struct {
    volatile int8_t req;                         /* a section asked for, in on the next bar; -1 none */
    volatile int8_t cur;                         /* the section playing (the current project's), -1 none */
    volatile uint8_t srec;                       /* SONG REC: 0 off, 1 armed (from the next bar), 2 recording */
    volatile uint8_t nrec, rec_done;             /* .. its rows; done: rows written (0xFF none played) */
    song_row_t rec[SONG_ROWS];
    uint8_t mode;                                /* 1 SONG: PLAY plays the arrangement */
} live = {.req = -1, .cur = -1};
static struct {                                  /* the stage (SGR) */
    volatile uint8_t ready;                      /* main: its settings in, the ISR may take it; ISR: taken (0) */
    uint8_t loaded, row, sec;                    /* SGR holds section sec for row (SEC_LIVE: a live jump) */
} sg;
static sec_rec_t *sg_rec(void)                   /* (main loop) the stage, to fill: UNDO forgotten */
{
    seq_undo_forget();
    return SGR;
}

static uint32_t sec_obj(uint32_t p, uint32_t s) { return OBJ_SEC0 + (p % APP_NPROJ) * APP_NSECT + s % APP_NSECT; }
static int sec_is_used(uint32_t s) { return s < APP_NSECT && (sec_used[sidx.cur] >> s & 1u); }
static song_t *song_cur(void) { return &sidx.song[sidx.cur % APP_NPROJ]; }
static int song_busy(void) { return ch.running || ch.armed_bar || live.req >= 0 || sg.loaded; }
static uint32_t song_cut(void) { return ch.cut; }

/* ------------------------------------------------------------------------------------ the audio side --- */
static void song_gate(void)                      /* (audio interrupt) the tracks this bar sits out */
{
    uint32_t tr, m = 0, was = ch.cut;
    if (ch.running && ch.row < ch.cfg.n) {
        const song_row_t *r = &ch.cfg.row[ch.row];
        uint32_t bars = r->bars, at = ch.remaining <= bars ? bars - ch.remaining : 0u;
        for (tr = 0; tr < NT; tr++) {
            uint32_t a = r->cut[tr][0] > bars ? bars : r->cut[tr][0], b = r->cut[tr][1];
            if (b > bars - a)
                b = bars - a;
            if (at < a || at >= bars - b)
                m |= 1u << tr;
        }
    }
    ch.cut = (uint8_t)m;
    for (tr = 0; tr < NT; tr++)                  /* (a track going out lets go of what it holds) */
        if ((m & ~was) >> tr & 1u)
            seq_isr_off(tr);
}
static void sg_take(void)                        /* (audio interrupt) the stage's patterns in */
{
    uint32_t tr, at = 0;
    for (tr = 0; tr < NT; tr++) {
        seq_isr_load(tr, rec_ev(SGR) + at, SGR->h.n[tr], SGR->h.nsp[tr], SGR->h.steps[tr]);
        at += SEC_LEN(SGR->h.n[tr], SGR->h.nsp[tr]);
    }
    if (sg.row != SEC_LIVE) {
        ch.row = sg.row;
        ch.remaining = ch.cfg.row[sg.row].bars;
    }
    live.cur = (int8_t)sg.sec;
    sg.ready = 0;
    sg.loaded = 0;
    ch.taken++;
    song_gate();
}
static void srec_add(uint32_t s)                 /* SONG REC: a row for section s, its bars counted from 0 */
{
    if (live.nrec >= SONG_ROWS) {
        live.srec = 0;                           /* (full: what was played so far is the song) */
        live.rec_done = live.nrec;
        return;
    }
    memset(&live.rec[live.nrec], 0, sizeof live.rec[0]);
    live.rec[live.nrec].sec = (uint8_t)(s % APP_NSECT);
    live.nrec++;
}
static void srec_bar(void)                       /* a bar ended */
{
    if (live.srec == 2u && live.nrec) {
        song_row_t *e = &live.rec[live.nrec - 1u];
        if (e->bars < SONG_BARS)
            e->bars++;
        else {                                   /* (64 bars of one section: on in a new row) */
            srec_add(e->sec);
            if (live.srec == 2u)
                live.rec[live.nrec - 1u].bars = 1;
        }
    } else if (live.srec == 1u && live.cur >= 0) {   /* armed: from this bar */
        live.srec = 2;
        live.nrec = 0;
        srec_add((uint32_t)live.cur);
    }
}
/* (audio interrupt, seq_hook_bar) a bar starts: SQ_BAR_TOP a section went in, SQ_BAR_STOP the song ended */
static uint32_t song_bar(void)
{
    srec_bar();
    if (ch.running) {
        uint32_t next = ch.row + 1u, e = ch.cfg.end;
        if (ch.remaining > 1u) {
            ch.remaining--;
            song_gate();
            return SQ_BAR_ON;
        }
        if (next >= ch.cfg.n) {
            if (!ch.loop && !(e == SONG_FOREVER || (e >= 2u && ch.pass + 1u < e))) {   /* the song's end */
                ch.running = 0;
                ch.cut = 0;
                ch.ended = 1;
                return SQ_BAR_STOP;
            }
            next = 0;
        }
        if (sg.ready && sg.row == next) {
            if (!next && !ch.loop && ch.pass < 254u)
                ch.pass++;
            sg_take();
            if (live.srec == 2u)
                srec_add(sg.sec);
            return SQ_BAR_TOP;
        }
        song_gate();                             /* (not staged in time: this row one bar more) */
        return SQ_BAR_ON;
    }
    if (ch.armed_bar && sg.ready && sg.row == 0u) {   /* a quick chain from this bar */
        ch.armed_bar = 0;
        ch.running = 1;
        sg_take();
        if (live.srec == 2u)
            srec_add(sg.sec);
        return SQ_BAR_TOP;
    }
    if (live.req >= 0 && sg.ready && sg.row == SEC_LIVE) {   /* a live jump */
        live.req = -1;
        sg_take();
        if (live.srec == 2u)
            srec_add(sg.sec);
        return SQ_BAR_TOP;
    }
    return SQ_BAR_ON;
}
uint32_t seq_hook_bar(uint32_t bar)              /* (audio interrupt) a bar starts: the song's sections */
{
    (void)bar;
    return song_bar();
}

/* -------------------------------------------------------------------------------- the music, packed --- */
static void hd_pack(sec_hd_t *h)                 /* the music's head now (the patterns' steps; counts: the caller's) */
{
    uint32_t tr;
    memset(h, 0, sizeof *h);
    h->magic = SEC_MAGIC;
    h->s = set;
    for (tr = 0; tr < NT; tr++) {
        h->steps[tr] = (uint8_t)seq_steps(tr);
    }
}
static uint32_t ed_pack_all(uint8_t *out)        /* each track's edits, one list after another: their bytes */
{
    uint32_t tr, at = 0;
    uint8_t one[SYN_EDIT_BYTES];
    for (tr = 0; tr < NT; tr++) {
        uint32_t l;
        synth_edit_pack(tr, one);
        l = 1u + 4u * (one[0] < SYN_EDIT_LIST ? one[0] : SYN_EDIT_LIST);
        memcpy(out + at, one, l);
        at += l;
    }
    return at;
}
static int ed_ok(const uint8_t *ed, uint32_t len)   /* NT lists exactly filling len bytes */
{
    uint32_t tr, at = 0;
    for (tr = 0; tr < NT; tr++) {
        if (at >= len || ed[at] > SYN_EDIT_LIST)
            return 0;
        at += 1u + 4u * ed[at];
    }
    return at == len;
}
static uint32_t rec_pack(sec_rec_t *r)           /* the music now into r, a section: its length */
{
    uint32_t tr, at = 0;
    hd_pack(&r->h);
    r->h.edlen = (uint16_t)ed_pack_all(r->body);
    for (tr = 0; tr < NT; tr++) {
        uint32_t nsp;
        r->h.n[tr] = (uint8_t)seq_pack(tr, rec_ev(r) + at, &nsp);
        r->h.nsp[tr] = (uint8_t)nsp;
        at += SEC_LEN(r->h.n[tr], nsp);
    }
    return SEC_HEAD + r->h.edlen + at;
}
static int rec_ok(const sec_rec_t *r, int len)   /* a whole record */
{
    uint32_t tr, n = 0;
    if (len < (int)SEC_HEAD || r->h.magic != SEC_MAGIC || r->h.edlen > NT * SYN_EDIT_BYTES || !ed_ok(r->body, r->h.edlen))
        return 0;
    for (tr = 0; tr < NT; tr++) {
        if (r->h.n[tr] > SQ_NEV || r->h.nsp[tr] > SQ_NSP || !r->h.steps[tr] || r->h.steps[tr] > SQ_NSTEP)
            return 0;
        n += SEC_LEN(r->h.n[tr], r->h.nsp[tr]);
    }
    return len == (int)(SEC_HEAD + r->h.edlen + n);
}
/* the record's settings in (the instrument's own kept), checked; 0 refused (nothing changed) */
static int rec_settings(const sec_hd_t *h)
{
    settings_t g = set;
    set = h->s;
    globals_from(&g);
    if (!settings_ok()) {
        set = g;
        return 0;
    }
    seq_undo_forget();                           /* (UNDO's patterns were the music before) */
    return 1;
}
static void rec_apply(const sec_hd_t *h, const uint8_t *ed)          /* (after rec_settings) a section's settings into the synth, its
                                                 * edits over the presets */
{
    uint32_t tr;
    (void)h;
    for (tr = 0; tr < NT; tr++)
        synth_edit_forget(tr, SYN_EDIT_NONE);
    settings_apply();
    for (tr = 0; tr < NT; tr++)
    {
        synth_edit_unpack(tr, ed);
        ed += 1u + 4u * ed[0];
    }
}
static void rec_patterns(const sec_rec_t *r)     /* (main loop) its patterns in at once */
{
    uint32_t tr, at = 0;
    for (tr = 0; tr < NT; tr++) {
        seq_unpack(tr, rec_ev(r) + at, r->h.n[tr], r->h.nsp[tr], r->h.steps[tr]);
        at += SEC_LEN(r->h.n[tr], r->h.nsp[tr]);
    }
}
static uint32_t rec_bars(const uint8_t *steps)   /* the longest pattern's bars */
{
    uint32_t tr, b = 1;
    for (tr = 0; tr < NT; tr++)
        if ((steps[tr] + 15u) / 16u > b)
            b = (steps[tr] + 15u) / 16u;
    return b;
}
static int rec_load(uint32_t obj)                /* section object obj into the stage: 1 whole */
{
    sec_rec_t *r = sg_rec();
    return rec_ok(r, plat_store_load(obj, r, sizeof *r));
}
/* hashes: of some bytes; of the instrument's own settings (globals_t); of the music (the settings and the patterns):
 * saved, unchanged? */
static uint32_t bytes_sig(const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}
static uint32_t glo_sig(void)
{
    globals_t g;
    globals_get(&g);
    return bytes_sig(&g, sizeof g);
}
static uint32_t set_sig(void) { return bytes_sig(&set, sizeof set); }
static uint32_t music_sig(void)
{
    uint32_t h = set_sig() ^ synth_edit_sig(), i;
    for (i = 0; i < NT; i++)
        h = (h ^ pat_sig(seq_pat(i))) * 16777619u;
    return h;
}

/* ---------------------------------------------------------------------------------------- the store --- */
static uint32_t as_saved_live, as_seen, as_quiet_at;      /* (as_saved_glo: userpre.c) */   /* the autosave's: what was saved, last seen;
                                                 * the music kept's */
static uint8_t as_init;                          /* (the first frame: what was loaded counts as saved) */
static void song_index_save(void)
{
    if (!plat_store_save(OBJ_SONGS, &sidx, sizeof sidx))
        sidx_dirty = 0;
}
static void song_autosave(void)                  /* (stopped, the stage free) what changed, saved now */
{
    uint32_t sig = glo_sig();
    if (sig != as_saved_glo && !up_save_globals())
        as_saved_glo = sig;
    if (sidx_dirty)
        song_index_save();
    set_dirty = (uint8_t)(glo_sig() != as_saved_glo || sidx_dirty);
}
static int live_save(void)                       /* the music now kept: OBJ_LIVE0.. its tracks, OBJ_LIVE its head */
{
    sec_hdb_t hb;
    sec_hd_t *const h = &hb.h;
    uint8_t *b = live_buf;
    uint32_t tr, sig = music_sig();
    if (sig == as_saved_live)
        return 1;
    hd_pack(h);
    h->edlen = (uint16_t)ed_pack_all(hb.ed);
    h->cur = (uint8_t)(live.cur + 1);
    for (tr = 0; tr < NT; tr++) {
        uint32_t nsp;
        h->n[tr] = (uint8_t)seq_pack(tr, b, &nsp);
        h->nsp[tr] = (uint8_t)nsp;
        if (plat_store_save(OBJ_LIVE0 + tr, b, SEC_LEN(h->n[tr], nsp)))   /* (none: the object emptied) */
            return 0;
    }
    if (plat_store_save(OBJ_LIVE, &hb, SEC_HEAD + h->edlen))
        return 0;
    as_saved_live = sig;
    return 1;
}
static int live_load(sec_hdb_t *hb)              /* the music kept, in (its settings and patterns): 1 done */
{
    sec_hd_t *const hp = &hb->h;
    uint8_t *b = live_buf;
    uint32_t tr;
    int hl = plat_store_load(OBJ_LIVE, hb, sizeof *hb);
    if (hl < (int)SEC_HEAD || hp->magic != SEC_MAGIC || hp->edlen > sizeof hb->ed || hl != (int)(SEC_HEAD + hp->edlen) ||
        !ed_ok(hb->ed, hp->edlen))
        return 0;
    for (tr = 0; tr < NT; tr++) {                /* (every track whole first: a save cut short is no music) */
        int len = plat_store_size(OBJ_LIVE0 + tr);
        if (hp->n[tr] > SQ_NEV || hp->nsp[tr] > SQ_NSP || !hp->steps[tr] || hp->steps[tr] > SQ_NSTEP ||
            (len < 0 ? 0 : len) != (int)SEC_LEN(hp->n[tr], hp->nsp[tr]))
            return 0;
    }
    if (!rec_settings(hp))
        return 0;
    for (tr = 0; tr < NT; tr++) {
        uint32_t l = SEC_LEN(hp->n[tr], hp->nsp[tr]);
        if (l && plat_store_load(OBJ_LIVE0 + tr, b, l) != (int)l)
            hp->n[tr] = hp->nsp[tr] = 0;
        seq_unpack(tr, b, hp->n[tr], hp->nsp[tr], hp->steps[tr]);
    }
    live.cur = (int8_t)((int32_t)hp->cur - 1);
    return 1;
}
static int live_restore(void)                    /* the music kept back in (stopped) */
{
    sec_hdb_t h;
    if (!live_load(&h))
        return 0;
    rec_apply(&h.h, h.ed);
    as_saved_live = music_sig();
    return 1;
}
static void sec_scan(uint32_t p)                 /* project p's sections: which are saved, their bars */
{
    uint32_t s;
    sec_used[p] = 0;
    for (s = 0; s < APP_NSECT; s++) {
        sec_head_t h;
        sec_nbars[p][s] = 1;
        if (plat_store_size(sec_obj(p, s)) >= (int)SEC_HEAD && plat_store_head(sec_obj(p, s), &h, sizeof h) > 0 &&
            h.magic == SEC_MAGIC) {
            sec_used[p] |= (uint8_t)(1u << s);
            sec_nbars[p][s] = (uint8_t)rec_bars(h.steps);
        }
    }
}
static int song_ok(const song_t *g)
{
    uint32_t i;
    if (g->n > SONG_ROWS || (g->end > 8u && g->end != SONG_FOREVER) || g->end == 1u)
        return 0;
    for (i = 0; i < g->n; i++)
        if (g->row[i].sec >= APP_NSECT || !g->row[i].bars || g->row[i].bars > SONG_BARS)
            return 0;
    return 1;
}
static void song_boot(void)                      /* (app_init, before the settings) */
{
    uint32_t p;
    memset(&ch, 0, sizeof ch);
    memset(&live, 0, sizeof live);
    live.req = live.cur = -1;
    sg.ready = sg.loaded = 0;
    if (plat_store_load(OBJ_SONGS, &sidx, sizeof sidx) != (int)sizeof sidx || sidx.magic != SONG_MAGIC ||
        sidx.cur >= APP_NPROJ)
        memset(&sidx, 0, sizeof sidx);
    sidx.magic = SONG_MAGIC;
    for (p = 0; p < APP_NPROJ; p++) {
        if (!song_ok(&sidx.song[p]))
            memset(&sidx.song[p], 0, sizeof sidx.song[p]);
        sec_scan(p);
    }
}
/* ------------------------------------------------------------------------------------- the main loop --- */
/* the music now as section s of the current project (stopped): 0 saved */
static int sec_save(uint32_t s)
{
    uint32_t p = sidx.cur;
    if (seq_playing())
        return app_say("SAVE", "STOP FIRST"), 1;
    if (song_busy())
        return app_say("SAVE", "BUSY"), 1;
    {
        uint32_t len = rec_pack(sg_rec());
        if (len > SEC_MAX)                       /* (full patterns and many spiced events: no room in a record) */
            return app_say("SAVE", "TOO FULL"), 1;
        if (plat_store_save(sec_obj(p, s), SGR, len))
            return app_say("SAVE", "FAILED"), 1;
    }
    sec_used[p] |= (uint8_t)(1u << s);
    sec_nbars[p][s] = (uint8_t)rec_bars(SGR->h.steps);
    live.cur = (int8_t)s;
    return 0;
}
static int sec_clear(uint32_t p, uint32_t s)     /* section s of project p emptied (its rows kept) */
{
    if (seq_playing())
        return app_say("CLEAR", "STOP FIRST"), 1;
    if (plat_store_save(sec_obj(p, s), SGR, 0))
        return app_say("CLEAR", "FAILED"), 1;
    sec_used[p] &= (uint8_t)~(1u << s);
    sec_nbars[p][s] = 1;
    if (p == sidx.cur && live.cur == (int8_t)s)
        live.cur = -1;
    return 0;
}
static int proj_erase(uint32_t p)                /* every section and the rows */
{
    uint32_t s;
    for (s = 0; s < APP_NSECT; s++)
        if ((sec_used[p] >> s & 1u) && sec_clear(p, s))
            return 1;
    memset(&sidx.song[p], 0, sizeof sidx.song[p]);
    song_index_save();
    return 0;
}
/* section s of the current project as the music (stopped: at once; playing: on the next bar). 0 done */
static int song_jump(uint32_t s)
{
    char b[2] = {(char)('A' + s % APP_NSECT), 0};
    uint32_t f;
    if (ch.running && !ch.loop)
        return app_say("STOP THE SONG", "FIRST"), 1;
    if (!sec_is_used(s))
        return app_say(b, "IS EMPTY"), 1;
    f = plat_lock();
    ch.running = 0;                              /* (a single section ends a quick chain) */
    ch.armed_bar = 0;
    ch.cut = 0;
    live.req = -1;
    sg.ready = 0;
    plat_unlock(f);
    sg.loaded = 0;
    if (!rec_load(sec_obj(sidx.cur, s)))
        return app_say(b, "UNREADABLE"), 1;
    if (!seq_playing()) {
        if (!rec_settings(&SGR->h))
            return app_say(b, "UNREADABLE"), 1;
        rec_patterns(SGR);
        rec_apply(&SGR->h, SGR->body);
        live.cur = (int8_t)s;
        app_say("SECTION", b);
        return 0;
    }
    sg.loaded = 1;
    seq_undo_lend(1);
    sg.row = SEC_LIVE;
    sg.sec = (uint8_t)s;
    live.req = (int8_t)s;
    app_say(b, "NEXT BAR");
    return 0;
}
/* rows into what plays (ch.cfg), row 0 staged; stopped: row 0 in now and the transport started. 0 armed */
static int chain_begin(const song_t *g, int loop, int kept)
{
    uint32_t f, s = g->row[0].sec;
    if (!rec_load(sec_obj(sidx.cur, s)))
        return app_say("SECTION", "UNREADABLE"), 1;
    f = plat_lock();
    ch.running = 0;
    ch.armed_bar = 0;
    ch.cut = 0;
    live.req = -1;
    sg.ready = 0;
    plat_unlock(f);
    ch.cfg = *g;
    ch.loop = (uint8_t)loop;
    ch.kept = (uint8_t)kept;
    ch.pass = 0;
    ch.ended = 0;
    if (seq_playing()) {                         /* (a quick chain while playing: from the next bar) */
        sg.loaded = 1;
        seq_undo_lend(1);
    seq_undo_lend(1);
        sg.row = 0;
        sg.sec = (uint8_t)s;
        ch.armed_bar = 1;
        return 0;
    }
    sg.loaded = 0;
    if (!rec_settings(&SGR->h))
        return app_say("SECTION", "UNREADABLE"), 1;
    rec_patterns(SGR);
    rec_apply(&SGR->h, SGR->body);
    seq_arm(-1);                                 /* (a song plays, it does not record) */
    f = plat_lock();
    live.cur = (int8_t)s;
    ch.row = 0;
    ch.remaining = (uint8_t)(ch.cfg.row[0].bars + 1u);   /* (the first bar's hook counts one off) */
    ch.running = 1;
    plat_unlock(f);
    seq_play(1);
    return 0;
}
static int song_keep_now(void)                   /* the music as it is, kept for when the song ends */
{
    ch.keep_cur = (uint8_t)(live.cur + 1);
    if (!live_save())
        return app_say("SONG", "CANNOT KEEP"), 1;
    return 0;
}
/* PLAY on a song: the current project's rows from the top (stopped). 0 playing */
static int song_start(void)
{
    const song_t *g = song_cur();
    uint32_t i;
    if (song_busy() || seq_playing())
        return 1;
    if (!g->n)
        return app_say("SONG", "NO ROWS"), 1;
    for (i = 0; i < g->n; i++)
        if (!sec_is_used(g->row[i].sec)) {
            char b[2] = {(char)('A' + g->row[i].sec), 0};
            return app_say(b, "IS EMPTY"), 1;
        }
    if (song_keep_now())
        return 1;
    if (chain_begin(g, 0, 1))
        return 1;
    app_say("SONG", "PLAY");
    return 0;
}
/* PLAY on PROJECT: section s alone, round and round, the music kept (stopped). 0 playing */
static int song_preview(uint32_t s)
{
    song_t g;
    if (song_busy() || seq_playing() || !sec_is_used(s))
        return 1;
    memset(&g, 0, sizeof g);
    g.n = 1;
    g.row[0].sec = (uint8_t)s;
    g.row[0].bars = sec_nbars[sidx.cur][s];
    if (song_keep_now() || chain_begin(&g, 1, 1))
        return 1;
    return 0;
}
/* a quick chain: sections s[0..n-1] (n >= 2) in turn, each its longest pattern's bars, round and round */
static void song_chain(const uint8_t *s, uint32_t n)
{
    song_t g;
    uint32_t i;
    if (ch.running && !ch.loop) {
        app_say("STOP THE SONG", "FIRST");
        return;
    }
    memset(&g, 0, sizeof g);
    for (i = 0; i < n && i < SONG_ROWS; i++) {
        char b[2] = {(char)('A' + s[i] % APP_NSECT), 0};
        if (!sec_is_used(s[i])) {
            app_say(b, "IS EMPTY");
            return;
        }
        g.row[i].sec = (uint8_t)(s[i] % APP_NSECT);
        g.row[i].bars = sec_nbars[sidx.cur][s[i] % APP_NSECT];
    }
    g.n = (uint8_t)i;
    if (!chain_begin(&g, 1, 0))
        app_say("QUICK CHAIN", "");
}
static void song_rec_toggle(void)
{
    uint32_t f;
    if (ch.running && !ch.loop) {
        app_say("STOP THE SONG", "FIRST");
        return;
    }
    f = plat_lock();
    if (live.srec == 2u)
        live.rec_done = live.nrec ? live.nrec : 0xFFu;
    live.srec = live.srec ? 0u : 1u;
    plat_unlock(f);
    if (live.srec)
        app_say("SONG REC", seq_playing() ? "NEXT BAR" : "PLAY");
    else
        app_say("SONG REC", "OFF");
}
/* the transport stopped (PLAY, or the song's end): what played ends; the music kept back */
static void song_stopped(void)
{
    uint32_t f = plat_lock(), kept = ch.kept && (ch.running || ch.armed_bar || ch.ended);
    if (live.srec == 2u && live.nrec) {          /* (a begun bar counts) */
        if (live.rec[live.nrec - 1u].bars < SONG_BARS)
            live.rec[live.nrec - 1u].bars++;
        live.rec_done = live.nrec;
    }
    live.srec = 0;
    ch.running = 0;
    ch.armed_bar = 0;
    ch.ended = 0;
    ch.cut = 0;
    ch.kept = 0;
    live.req = -1;
    sg.ready = 0;
    plat_unlock(f);
    sg.loaded = 0;
    if (kept && !live_restore())
        app_say("SONG", "MUSIC NOT BACK");
}
/* each frame: the stage filled and its settings in before the bar; a song's end; SONG REC's rows; the autosave */
static void song_tick(void)
{
    int32_t pos = seq_pos();
    uint32_t now = plat_ms(), sig;
    seq_undo_lend(sg.loaded);                    /* (a section waiting in UNDO's buffer: takes keep no UNDO) */
    if (ch.ended || (!seq_playing() && (ch.running || ch.armed_bar || live.req >= 0 || sg.loaded)))
        song_stopped();
    if (live.rec_done) {                         /* SONG REC done: the rows written */
        song_t *g = song_cur();
        uint32_t i, n = live.rec_done == 0xFFu ? 0u : live.rec_done, m = 0;
        live.rec_done = 0;
        for (i = 0; i < n; i++)
            if (live.rec[i].bars)
                g->row[m++] = live.rec[i];
        if (m) {
            g->n = (uint8_t)m;
            sidx_dirty = 1;
            app_say("SONG REC", "ROWS WRITTEN");
        } else {
            app_say("SONG REC", "NOTHING PLAYED");
        }
    }
    if (seq_playing() && pos >= 0) {
        int32_t target = -1, trow = 0;
        uint32_t last = 0;
        if (live.req >= 0) {
            target = live.req;
            trow = SEC_LIVE;
            last = 1;
        } else if (ch.armed_bar) {
            target = ch.cfg.row[0].sec;
            last = 1;
        } else if (ch.running) {
            uint32_t next = ch.row + 1u, e = ch.cfg.end;
            if (next >= ch.cfg.n)
                next = ch.loop || e == SONG_FOREVER || (e >= 2u && ch.pass + 1u < e) ? 0u : 0xFFu;
            if (next != 0xFFu) {
                target = ch.cfg.row[next].sec;
                trow = (int32_t)next;
            }
            last = ch.remaining <= 1u;
        }
        if (target >= 0 && !sg.ready && (!sg.loaded || sg.row != (uint32_t)trow || sg.sec != (uint32_t)target)) {
            sg.loaded = (uint8_t)rec_load(sec_obj(sidx.cur, (uint32_t)target));
            seq_undo_lend(sg.loaded);
            sg.row = (uint8_t)trow;
            sg.sec = (uint8_t)target;
        }
        if (target >= 0 && sg.loaded && !sg.ready && last) {   /* (the last moments before the bar: its settings) */
            uint32_t left = SQ_BAR - (uint32_t)pos % SQ_BAR;
            if (left * 625u <= SONG_EARLY_MS * 2u * set.tempo) {   /* (a tick: 312.5 / BPM ms) */
                if (rec_settings(&SGR->h)) {
                    rec_apply(&SGR->h, SGR->body);
                    sg.ready = 1;
                } else {
                    sg.loaded = 0;
                    app_say("SECTION", "UNREADABLE");
                }
            }
        }
        return;
    }
    if (backup_held || song_busy())
        return;
    sig = glo_sig() ^ (uint32_t)sidx_dirty;      /* stopped: the instrument's own settings saved once quiet */
    if (!as_init) {
        as_init = 1;
        as_saved_glo = as_seen = glo_sig();
    }
    if (sig != as_seen) {
        as_seen = sig;
        as_quiet_at = now;
    }
    set_dirty = (uint8_t)(glo_sig() != as_saved_glo || sidx_dirty);
    if (set_dirty && now - as_quiet_at >= AUTOSAVE_MS)
        song_autosave();
}
