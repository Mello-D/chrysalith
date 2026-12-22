/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The user presets (docs/DESIGN.md §9.4.1): up to UP_MAX slots, each a track's sound as it is now (the instrument, the preset,
 * every EDIT / ENV / LFO / ASSIST change: the edit list as a section keeps it, the assist's layer moves in it, and the assist's
 * word positions) and its gem setup (gem, K2's pattern, AGE's and IMPURITY's effects and amounts). Not the mixer, the arp, the
 * role, the octave or the key mode. Only the non-zero values are stored. One store object: OBJ_SETTINGS holds the globals
 * (globals_t) then the bank (this file); a record from before (GLG2) is the globals alone: an empty bank. Part of app.c's
 * unity build (after globals_t, before settings_load). */

#define UP_MAX 64u
#define UP_BYTES (PLAT_STORE_MAX - (uint32_t)sizeof(globals_t) - 2u)   /* the bank's room: the object less the globals and the length */
#define UP_PL_MAX (2u + 4u + 1u + 4u * SYN_EDIT_LIST + 6u + SYN_NAW)  /* a slot's payload at most */
/* RAM is short (the device build keeps 8,192 B spare and had 9,044 B free before this): the bank is not kept in RAM. A small
 * index of it is (a slot's number, instrument, preset and edits: what the PRESETS page's rows show), and every read or write of
 * a slot or the bank borrows UNDO's buffer (seq_scratch, as a section going in does: UNDO is forgotten; a user preset is not
 * loaded while a song plays, the stage being then in use). The globals' autosave does the same when there are user presets, for
 * the record is written whole. (The user, 2026-12-08: "borrow UNDO's buffer".) */
typedef struct { globals_t g; uint16_t len; uint8_t bank[UP_BYTES]; } up_rec_t;
#define UPR ((up_rec_t *)seq_scratch)
#define up_len (UPR->len)                        /* (the record open in the stage) */
#define up_bank (UPR->bank)
_Static_assert(sizeof(up_rec_t) <= PLAT_STORE_MAX, "the record is one store object");
_Static_assert(sizeof(up_rec_t) <= sizeof(sq_pat_t) * SQ_TRACKS, "the record fits UNDO's buffer");
typedef struct { uint8_t slot, inst, preset, ned; } up_ix_t;
static up_ix_t up_ix[UP_MAX];                    /* the slots in use, by number */
static uint8_t up_nx;
static uint16_t up_used;                         /* the bank's bytes */
static int song_busy(void);
static uint32_t as_saved_glo;
static int up_rc;                                /* (the host's "up" command's result) */

/* the bank: entries one after another, each [slot 1..UP_MAX][payload length][payload], the slots ascending. A payload:
 * [instrument][preset][mask: 4 bytes, little-endian][edit list: n, then n x 4][one byte per set bit of the mask, in its order]
 * the mask's bits: 0 gem, 1 pattern, 2 AGE's effect, 3 IMPURITY's effect (its place in its own list), 4 AGE's amount,
 * 5 IMPURITY's amount, 6 + w the assist's word w's position (an int8). A clear bit loads as 0 (right for each) */
#define UPB_NF 6u
_Static_assert(UPB_NF + SYN_NAW <= 32u, "a slot's mask is 32 bits");
_Static_assert(CR_NK == 2u && CR_NCTL == 3u, "a slot keeps AGE and IMPURITY and the pattern");

static void up_move(uint8_t *d, const uint8_t *s, uint32_t n)   /* memmove (the device has none): the ranges may overlap */
{
    uint32_t i;
    if (d < s)
        for (i = 0; i < n; i++)
            d[i] = s[i];
    else
        for (i = n; i > 0u; i--)
            d[i - 1u] = s[i - 1u];
}
static int up_fits(uint32_t role, uint32_t eng, uint32_t pre)   /* the role takes the sound (the PRESETS page's rule) */
{
    return (role == CR_DRUMS) == (eng == SYN_DRUM) && (!CR_CHORDY(role) || !synth_preset_mono(eng, pre));
}
static uint32_t up_vals(const uint8_t *p, int8_t *v)   /* a payload's mask into its values (by bit): how many bits; -1 a bad value */
{
    uint32_t mask = p[2] | (uint32_t)p[3] << 8 | (uint32_t)p[4] << 16 | (uint32_t)p[5] << 24, at = 6u, b, n = 0;
    uint32_t nl = p[at] < SYN_EDIT_LIST ? p[at] : SYN_EDIT_LIST;
    at += 1u + 4u * nl;
    for (b = 0; b < UPB_NF + SYN_NAW; b++) {
        v[b] = 0;
        if (mask >> b & 1u)
            v[b] = (int8_t)p[at + n++];
    }
    return n;
}
static int up_ok_payload(const uint8_t *p, uint32_t len)        /* a payload whole and in range: 1 */
{
    uint32_t mask, nl, n = 0, b;
    int8_t v[UPB_NF + SYN_NAW];
    if (len < 7u || len > UP_PL_MAX || p[0] >= IN_N || p[1] >= synth_npresets(INSTS[p[0]]->engine))
        return 0;
    mask = p[2] | (uint32_t)p[3] << 8 | (uint32_t)p[4] << 16 | (uint32_t)p[5] << 24;
    nl = p[6];
    if (mask >> (UPB_NF + SYN_NAW) || nl > SYN_EDIT_LIST)
        return 0;
    for (b = 0; b < UPB_NF + SYN_NAW; b++)
        n += mask >> b & 1u;
    if (len != 7u + 4u * nl + n)
        return 0;
    up_vals(p, v);
    for (b = 0; b < SYN_NAW; b++)
        if (v[UPB_NF + b] < -10 || v[UPB_NF + b] > 10)
            return 0;
    return (uint8_t)v[0] < CR_NCRYSTALS && (uint8_t)v[1] <= CR_STEPS && (uint8_t)v[2] < CR_FX_NAGE &&
           (uint8_t)v[3] < CR_NFX - CR_FX_NAGE && (uint8_t)v[4] <= 127u && (uint8_t)v[5] <= 127u;
}
static int up_walk(void)                 /* the bank checked: 1 whole (the slots ascending, each entry exact, each payload in range) */
{
    uint32_t at = 0, last = 0;
    if (up_len > UP_BYTES)
        return 0;
    while (at < up_len) {
        const uint32_t slot = up_bank[at], l = at + 1u < up_len ? up_bank[at + 1u] : 0u;
        if (slot <= last || slot > UP_MAX || at + 2u + l > up_len || !up_ok_payload(up_bank + at + 2u, l))
            return 0;
        last = slot;
        at += 2u + l;
    }
    return at == up_len;
}
static uint32_t up_count(void)           /* the slots in the open bank */
{
    uint32_t at = 0, n = 0;
    while (at < up_len) {
        n++;
        at += 2u + up_bank[at + 1u];
    }
    return n;
}
static int32_t up_find(uint32_t slot)    /* the entry's offset, -1 none */
{
    uint32_t at = 0;
    while (at < up_len) {
        if (up_bank[at] == slot)
            return (int32_t)at;
        at += 2u + up_bank[at + 1u];
    }
    return -1;
}
static uint32_t up_pack(uint32_t tr, uint8_t *p)      /* the track's sound now into a payload: its length */
{
    uint8_t ed[SYN_EDIT_BYTES];
    int8_t v[UPB_NF + SYN_NAW], pos[SYN_NAW];
    uint32_t mask = 0, b, at = 7u, nl;
    tr %= NT;
    synth_edit_pack(tr, ed);
    nl = ed[0] < SYN_EDIT_LIST ? ed[0] : SYN_EDIT_LIST;
    synth_apos_get(tr, pos);
    v[0] = (int8_t)set.crystal[tr];
    v[1] = (int8_t)set.ctl[tr][CR_PATTERN];
    v[2] = (int8_t)set.fx[tr][0];
    v[3] = (int8_t)(set.fx[tr][1] - CR_FX_NAGE);
    v[4] = (int8_t)set.ctl[tr][CR_AGE];
    v[5] = (int8_t)set.ctl[tr][CR_IMPURITY];
    for (b = 0; b < SYN_NAW; b++)
        v[UPB_NF + b] = pos[b];
    p[0] = set.inst[tr];
    p[1] = set.preset[tr];
    p[6] = (uint8_t)nl;
    memcpy(p + 7, ed + 1, 4u * nl);
    at += 4u * nl;
    for (b = 0; b < UPB_NF + SYN_NAW; b++)
        if (v[b]) {
            mask |= 1u << b;
            p[at++] = (uint8_t)v[b];
        }
    p[2] = (uint8_t)mask;
    p[3] = (uint8_t)(mask >> 8);
    p[4] = (uint8_t)(mask >> 16);
    p[5] = (uint8_t)(mask >> 24);
    return at;
}
/* the track's sound into slot (0: the lowest free number): the slot's number, or 0 no room (*need the bytes it takes) */
static uint32_t up_put_in(uint32_t tr, uint32_t slot, uint32_t *need)
{
    uint8_t pl[UP_PL_MAX];
    uint32_t l = up_pack(tr, pl), at = 0, old = 0;
    int32_t o = slot ? up_find(slot) : -1;
    if (o >= 0)
        old = 2u + up_bank[o + 1];
    if (need)
        *need = 2u + l;
    if (2u + l > UP_BYTES - up_len + old)
        return 0;
    if (!slot) {
        uint32_t s = 1;
        while (s <= UP_MAX && up_find(s) >= 0)
            s++;
        if (s > UP_MAX)
            return 0;
        slot = s;
    }
    if (o >= 0) {                                                 /* (replace: the old entry out) */
        up_move(up_bank + o, up_bank + o + old, up_len - (uint32_t)o - old);
        up_len = (uint16_t)(up_len - old);
    }
    while (at < up_len && up_bank[at] < slot)                     /* (in slot order) */
        at += 2u + up_bank[at + 1u];
    up_move(up_bank + at + 2u + l, up_bank + at, up_len - at);
    up_bank[at] = (uint8_t)slot;
    up_bank[at + 1u] = (uint8_t)l;
    memcpy(up_bank + at + 2u, pl, l);
    up_len = (uint16_t)(up_len + 2u + l);
    return slot;
}
static void up_del_in(uint32_t slot)
{
    int32_t o = up_find(slot);
    uint32_t l;
    if (o < 0)
        return;
    l = 2u + up_bank[o + 1];
    up_move(up_bank + o, up_bank + o + l, up_len - (uint32_t)o - l);
    up_len = (uint16_t)(up_len - l);
}
static const uint8_t *up_payload(uint32_t slot)   /* the slot's payload, 0 none */
{
    int32_t o = up_find(slot);
    return o < 0 ? 0 : up_bank + o + 2;
}
/* the index (what the page shows) from the open bank */
static void up_index(void)
{
    uint32_t at = 0;
    up_nx = 0;
    while (at < up_len && up_nx < UP_MAX) {
        const uint8_t *p = up_bank + at + 2u;
        up_ix[up_nx].slot = up_bank[at];
        up_ix[up_nx].inst = p[0];
        up_ix[up_nx].preset = p[1];
        up_ix[up_nx].ned = p[6];
        up_nx++;
        at += 2u + up_bank[at + 1u];
    }
    up_used = up_len;
}
static void up_clear(void)
{
    up_nx = 0;
    up_used = 0;
}
static uint32_t up_n(void) { return up_nx; }
static uint32_t up_free(void) { return UP_BYTES - up_used; }
static uint32_t up_slot_nth(uint32_t i) { return i < up_nx ? up_ix[i].slot : 0u; }    /* the i-th slot's number (the list is in slot order), 0 past the end */
static const up_ix_t *up_row(uint32_t slot)
{
    uint32_t i;
    for (i = 0; i < up_nx; i++)
        if (up_ix[i].slot == slot)
            return &up_ix[i];
    return 0;
}
static uint32_t up_edits(uint32_t slot) { const up_ix_t *r = up_row(slot); return r ? r->ned : 0u; }
static uint32_t up_engine(uint32_t slot) { const up_ix_t *r = up_row(slot); return r ? INSTS[r->inst]->engine : 0u; }
static uint32_t up_preset(uint32_t slot) { const up_ix_t *r = up_row(slot); return r ? r->preset : 0u; }
/* the record's bank at power-on: the index (the stage holds the record as loaded); a record before it, or a bank not whole: none */
static void up_boot(int n)
{
    if (UPR->g.magic == GLO_MAGIC && n >= (int)sizeof UPR->g + 2 && n == (int)sizeof UPR->g + 2 + (int)up_len && up_walk())
        up_index();
    else
        up_clear();
}
/* the stage with the record from the store in it (UNDO forgotten): 1, or 0 the stage is in use (a song playing) */
static int up_open(void)
{
    int n;
    if (song_busy())
        return 0;
    seq_undo_forget();
    n = plat_store_load(OBJ_SETTINGS, UPR, sizeof *UPR);
    if (n < (int)sizeof UPR->g + 2 || UPR->g.magic != GLO_MAGIC || n != (int)sizeof UPR->g + 2 + (int)up_len || !up_walk())
        up_len = 0;
    return 1;
}
static uint32_t glo_sig(void);
static void arp_from_roll(uint32_t tr);
static int up_commit(void)                       /* the open record, with the globals as they are, into the store, and its index: 0 done */
{
    int rc;
    globals_get(&UPR->g);
    rc = plat_store_save(OBJ_SETTINGS, UPR, (uint32_t)sizeof UPR->g + 2u + up_len);
    if (!rc) {
        up_index();
        as_saved_glo = glo_sig();
    }
    return rc;
}
/* the globals' autosave (song.c): the record whole, with the bank it holds: 0 saved */
static int up_save_globals(void)
{
    if (!up_nx) {                                /* (no bank: the globals and a zero length, from a small record) */
        struct { globals_t g; uint16_t len; } r;
        globals_get(&r.g);
        r.len = 0;
        return plat_store_save(OBJ_SETTINGS, &r, sizeof r);
    }
    return up_open() ? up_commit() : -1;
}
/* the track's sound into slot (0: the lowest free number): the slot's number; 0 no room (*need the bytes it takes) or the stage in use */
static uint32_t up_put(uint32_t tr, uint32_t slot, uint32_t *need)
{
    uint32_t r;
    if (!up_open())
        return 0;
    r = up_put_in(tr, slot, need);
    if (r && up_commit())
        r = 0;
    return r;
}
static void up_del(uint32_t slot)
{
    if (up_open()) {
        up_del_in(slot);
        up_commit();
    }
}
/* the slot into the track: 0 done, 1 a slot not there, 2 the track's role can't take it (nothing changed), 3 a song is playing */
static int up_load(uint32_t tr, uint32_t slot)
{
    const uint8_t *p;
    int8_t v[UPB_NF + SYN_NAW];
    uint32_t nl;
    uint8_t ed[SYN_EDIT_BYTES];
    tr %= NT;
    if (!up_open())
        return 3;
    p = up_payload(slot);
    if (!p)
        return 1;
    if (!up_fits(ROLE(tr), INSTS[p[0]]->engine, p[1]))
        return 2;
    up_vals(p, v);
    nl = p[6];
    ed[0] = (uint8_t)nl;
    memcpy(ed + 1, p + 7, 4u * nl);
    set.inst[tr] = p[0];
    set.preset[tr] = p[1];
    set.crystal[tr] = (uint8_t)v[0];
    set.ctl[tr][CR_PATTERN] = (uint8_t)v[1];
    set.fx[tr][0] = (uint8_t)v[2];
    set.fx[tr][1] = (uint8_t)(v[3] + CR_FX_NAGE);
    set.ctl[tr][CR_AGE] = (uint8_t)v[4];
    set.ctl[tr][CR_IMPURITY] = (uint8_t)v[5];
    set.picked |= (uint8_t)(1u << tr);
    synth_edit_forget(tr, SYN_EDIT_NONE);
    track_sound(tr);
    synth_edit_unpack(tr, ed);
    synth_apos_set(tr, v + UPB_NF);
    arp_from_roll(tr);                              /* (a kept roll's arpeggiator: the seed just built it) */
    ctl_apply_all();
    set_dirty = 1;
    return 0;
}
