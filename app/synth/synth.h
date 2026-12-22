/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's synth: the only door into the sound. synth.c is one -O2 unit (fm1.toml o2) that #includes the engines
 * ported from Yehnah (../yh/) and its own voice manager; nothing outside synth/ sees Yehnah's types. The generator
 * (../crystal/) and the UI talk to it through these calls only.
 *
 * Threads: the note and sound calls queue an event that the render takes at its next block. They may be called from
 * the main loop or from the audio interrupt (MIDI in, inside app_render), but never both at once: the main loop takes
 * plat_lock() around its calls. synth_render runs in the audio interrupt only. The name calls are main loop. */
#pragma once
#include <stdint.h>

#define SYN_PARTS 4u

/* CHRYSALITH's engines: every one of Yehnah's, A to Z as its PRESETS page shows them (MINI: FMINI, VOICE: formants) */
enum { SYN_ACID, SYN_ANALOG, SYN_DIGITAL, SYN_DRIFT, SYN_DRUM, SYN_FM6, SYN_GUITAR, SYN_JUNO,
       SYN_KALIMBA, SYN_LOFI, SYN_MINI, SYN_MODAL, SYN_NOISE, SYN_OMNI, SYN_PHASE, SYN_PLAITS, SYN_PROPHET, SYN_STRINGS,
       SYN_VOICE, SYN_VPS, SYN_WHEEL, SYN_WSEQ, SYN_ALLOY, SYN_NENGINES };
/* DRUM (at most one part): its presets are kits (DRUM-X, LCD-4's, the SMPL kits). A hit is a note on its part:
 * the lane (BD SD CP CH OH TM RS CB), + 8 its B side, + 16 x its TOUCH (0 as played, 1 SHORT, 2 GHOST, 3 FLAM) */
enum { SYN_BD, SYN_SD, SYN_CP, SYN_CH, SYN_OH, SYN_TM, SYN_RS, SYN_CB, SYN_NLANES };
enum { SYN_TOUCH_NONE, SYN_SHORT, SYN_GHOST, SYN_FLAM };
#define SYN_HIT(lane, b, touch) ((uint32_t)(lane) + 8u * (uint32_t)(b) + 16u * (uint32_t)(touch))
/* .. or a KEY hit (the key-mapped kit, docs/DRUM-KEYMAP-PLAN.md): 128 + the play key (0..26) + 32 x its TOUCH; it sounds the key's GM note
 * through the kit's key map (synth_drum_key_note), a slot of any number */
#define SYN_KEYHIT(key, touch) (128u + (uint32_t)(key) + 32u * (uint32_t)(touch))
#define SYN_NKEYS 27u
#define SYN_KEY_FLAG 512u                          /* a recorded / played hit value that is a key hit: key in bits 0..4, TOUCH in bits 10..11 */
#define SYN_NDROWS 18u                           /* the drum roll's rows: the kit's sounds, a pair of keys one row, low to high (KICK .. COWBL) */
uint32_t synth_drum_key_row(uint32_t key);       /* the row play key `key` plays on (0..SYN_NDROWS-1) */
uint32_t synth_drum_hit_row(uint32_t val);       /* .. a recorded hit value's row: a lane's hit (SYN_HIT) or a key hit (SYN_KEY_FLAG) */
const char *synth_drum_row_name(uint32_t row);
const char *synth_drum_key_name(uint32_t key);   /* the sound play key `key` plays ("KICK", "CRASH2", "TOM M" ..: 6 characters at most; a pair of keys one name) */
uint32_t synth_drum_key_note(uint32_t key);      /* the GM note play key `key` strikes (the DRUMS layout) */
uint32_t synth_drum_key_val(uint32_t key, uint32_t touch);   /* .. as a hit value: a lane's note is that lane's hit (the grid shows it), the others SYN_KEY_FLAG */

void synth_init(void);                           /* app_init: before the audio starts */
uint32_t synth_npresets(uint32_t engine);
const char *synth_preset_name(uint32_t engine, uint32_t preset);
const char *synth_engine_name(uint32_t engine);   /* "ACID" .. */
/* a preset's sound type (Yehnah's: 0 none) */
enum { SYN_T_NONE, SYN_T_BASS, SYN_T_LEAD, SYN_T_PAD, SYN_T_KEYS, SYN_T_PIANO, SYN_T_ORGAN, SYN_T_PLUCK, SYN_T_GUITAR,
       SYN_T_HARP, SYN_T_BELL, SYN_T_MALLET, SYN_T_STRINGS, SYN_T_BRASS, SYN_T_WIND, SYN_T_VOICE, SYN_T_ARP, SYN_T_DRUM,
       SYN_T_FX, SYN_T_INIT, SYN_T_ACOUSTIC, SYN_NTYPES };
uint32_t synth_preset_type(uint32_t engine, uint32_t preset);
/* the arp the part's preset sets (Yehnah's MODE RATE OCT GATE SWING PROB HOLD ORDER, as its parameters hold them),
 * after synth_sound; 1 when it sets one (MODE not OFF). NOTE REPEATS plays it (app.c) */
enum { SYN_ARP_MODE, SYN_ARP_RATE, SYN_ARP_OCT, SYN_ARP_GATE, SYN_ARP_SWING, SYN_ARP_PROB, SYN_ARP_HOLD, SYN_ARP_ORDER };
void synth_part_arp_set(uint32_t part, const int16_t *arp);   /* the part's arp (P_AMODE .. P_AORDER), as a roll sets it (taken once by synth_arp_take) */
int synth_arp_take(uint32_t part, int16_t *arp);   /* the arp a roll set since the last call: 1 and arp[8], or 0 */
int synth_part_arp(uint32_t part, int16_t *arp);   /* arp[8] */
void synth_sound(uint32_t part, uint32_t engine, uint32_t preset);   /* a preset of an engine on a part */
void synth_note_on(uint32_t part, uint32_t note, uint32_t vel);
void synth_chord_glide(uint32_t part, uint32_t from, uint32_t to, uint32_t first);   /* CHORD GLIDE: the held note from slides to to */
void synth_plate_on(uint32_t part, uint32_t note, uint32_t vel);   /* as synth_note_on: a plate note, which may use one voice beyond the part's cap */
void synth_note_off(uint32_t part, uint32_t note);
void synth_all_off(void);

/* chords by ID: set * 12 + chord, over Yehnah's sets (HARP 0..15, the J-6's, DARK, USER, GUITAR), on a root
 * (0 = C .. 11 = B); the same ID and root always give the same notes */
#define SYN_CHORDS_A_SET 12u
uint32_t synth_nchord_sets(void);
void synth_chord_on(uint32_t part, uint32_t chord_id, uint32_t root, uint32_t vel);
void synth_chord_off(uint32_t part, uint32_t chord_id, uint32_t root);
void synth_chord_name(uint32_t chord_id, uint32_t root, char *buf);   /* buf: 24 bytes */
uint32_t synth_chord_notes(uint32_t chord_id, uint32_t root, uint8_t *out);   /* out: 6 notes at most */

/* the chord's plate (Yehnah's HARP): its 9 notes, low to high, from the first tone above the chord's top note;
 * the chord's root as a pitch class; a set's name ("HARP MAJ1", "POP 3", "GT ROCK 2": buf 24 bytes) */
#define SYN_NPLATE 9u
void synth_chord_plate(uint32_t chord_id, uint32_t root, uint8_t *out);
uint32_t synth_chord_root(uint32_t chord_id, uint32_t root);
void synth_chord_set_name(uint32_t set, char *buf);
uint32_t synth_chord_family(const char *name, uint32_t *first);   /* a family of chord sets by name ("JAZZ", "GT ROCK", ..): its first set, how many (0 none) */
int synth_chord_set_user(uint32_t set);          /* 1: a USER set (empty until chords are written into it) */

/* ------------------------------------------------------------------------- the layers (main loop) --- */
/* what a track's controls ADD on top of its untouched instrument (DESIGN.md §1.4, layers.c): each 0 (not there) .. 1.
 * All at 0: the sound is the instrument's, exactly. */
enum { SYN_LY_WOBBLE, SYN_LY_SAT, SYN_LY_WEAR, SYN_LY_CRACKLE, SYN_LY_CRUSH, SYN_LY_LOWPASS, SYN_LY_CHORUS, SYN_LY_PAN,
       SYN_LY_DRIVE, SYN_LY_DELAY, SYN_LY_RES, SYN_LY_SHIMMER, SYN_LY_GRAINS, SYN_LY_FREEZE, SYN_LY_RING, SYN_LY_PHASER,
       SYN_LY_FOLD, SYN_LY_PATTERN, SYN_LY_RESLEN,
       SYN_LY_DOWNS, SYN_LY_AMP, SYN_LY_RADIO, SYN_LY_PHONE, SYN_LY_FORMANT, SYN_LY_SPUTTER, SYN_LY_GLITCH,
       SYN_LY_TAPESTOP, SYN_LY_WARP, SYN_LY_COLOUR, SYN_LY_SUBOCT, SYN_LY_OCTUP,
       SYN_LY_CHAOS,                            /* ENGINE CHAOS: the preset's own parameters wander (synth.c, not a layer) */
       SYN_NLAYERS };
void synth_layers(uint32_t part, const float *amount);   /* amount[SYN_NLAYERS] */
uint32_t synth_devbench(const char **name, uint32_t *tenths, uint32_t max);   /* (the device's cost table: only in
                                                         * tools/bench/devbench.sh's build, synth/bench_dev.c) */
/* the gem's shaping (DESIGN.md §1.5): the layers AGE and IMPURITY move, a knob's routes w (0..100 a layer) times its amount x
 * (0..1), shaped by the gem (crystal.h CRY_*) a block at a time from the part's notes, the playhead and the dice; added
 * to synth_layers' amounts */
#define SYN_NKNOB 2u                             /* the effect knobs: AGE, IMPURITY (crystal.h CR_NK) */
#define SYN_NCHR 9                               /* the character a knob gives its effect (crystal.h CH_*, §1.3c) */
void synth_layer_shape(uint32_t part, uint32_t gem, const uint8_t (*w)[SYN_NLAYERS], const float *x,
                       const float (*ch)[SYN_NCHR]);
float synth_gem_gain(uint32_t part, uint32_t knob);   /* the gem's shape on a knob now, 0..1 (the note effects' depth or chance) */
/* a part's layer modes (0: the default; 1..7 a choice): the delay's rhythm (1/16 .. dotted 1/4), the chop's pattern,
 * the resonator's notes, the shimmer's interval, the chorus's kind */
enum { SYN_LM_DELAY, SYN_LM_PAT, SYN_LM_RES, SYN_LM_SHIMMER, SYN_LM_CHORUS, SYN_NMODES };
#define SYN_PAT_RHY 3u                           /* PATTERN's mode: 0 none, then 10 patterns x 3 rhythms (crystal.h
                                                 * CR_NRHY the same) */
#define SYN_PAT_N (10u * SYN_PAT_RHY)
void synth_juno_chorus(uint32_t part, uint32_t m);   /* JUNO's CHOR (0 off, 1 I, 2 II, 3 I + II) on the part's chorus layer */
void synth_layer_modes(uint32_t part, const uint8_t *mode);   /* mode[SYN_NMODES] */
int synth_preset_mono(uint32_t engine, uint32_t preset);   /* the preset plays one note at a time (no chords) */
int synth_part_mono(uint32_t part);           /* the part's preset plays one note at a time (its added notes: the
                                              * octaver's, not voices) */
/* the heavy layers (RES, SHIMMER, GRAINS, FREEZE) share one ring a part: the strongest sounds (layers.c). The
 * resonator's combs follow this chord (a chord ID and the root, as synth_chord_on) */
void synth_chord_tune(uint32_t chord_id, uint32_t root);
void synth_echo_time(uint32_t samples);          /* a 1/16 of the tempo, samples (the delay's and the chop's step) */
void synth_bar_pos(float six);                   /* the playhead in 1/16s from step 1 modulo 12 bars (the chop starts
                                                 * on the bar), at the next render's start; < 0 stopped: free */
/* the part's reverb send, -127 .. 127 added to its preset's (0..127 in all) */
void synth_send(uint32_t part, int32_t send);
/* the part's pitch in cents (bends, drift): it glides there at SYN_TUNE_RATE cents a millisecond */
#define SYN_TUNE_RATE 30
void synth_tune(uint32_t part, int32_t cents);
void synth_bend_chord(uint32_t part, const uint8_t *nt, uint32_t n);   /* BEND: a chord starts: its lowest and highest note, */
void synth_bend_root(uint32_t pc);                                     /* .. the next chord's own root, for its third, fifth and colour */
void synth_bend_live(uint32_t part, uint32_t target, int32_t cents);   /* .. the bend keys: target 0 TOP 1 LOW 2 TOP+LOW 3 SPREAD 4 ALL (not here) 5 3RD 6 5TH 7 COLOUR 8 INNER */
uint32_t synth_bend_role(uint32_t part, uint32_t j);                   /* (host probe) */
#ifdef PLAT_HOST
uint32_t synth_part_mask(uint32_t part);
#endif
void synth_latched(uint32_t part, const uint8_t *notes, uint32_t n);      /* the part's latched chord (n 0 none): the last voices a new note takes */
uint32_t synth_part_voices(uint32_t part);                             /* the part's voices at most (its sound's, the cap) */
void synth_glide_time(uint32_t ms);                                   /* CHORD GLIDE: how long a slide takes */
void synth_part_pan(uint32_t part, int32_t pan);   /* MIXER's PAN: -64 left .. 0 .. +63 right (a balance) */
void synth_part_gain(uint32_t part, uint32_t q12);   /* the part's level, 4096 = as designed (max 16384) */
void synth_voice_cap(uint32_t part, uint32_t n);     /* at most n voices (a new note takes the quietest released one,
                                                      * else the oldest); 0: the engine's own */
uint32_t synth_voices_busy(uint32_t part);           /* its voices sounding, release tails included */
void synth_click(uint32_t accent);                   /* the metronome's tick (1: the bar's first) */

/* the space: the plate's tail over the dry sum, 0 (dry) .. 1 (SYN_WET in synth.c the default) */
void synth_reverb_mix(float wet);
/* the plate itself (main loop): length 0 (a short room) .. 1 (a long wash), brightness 0 (dark) .. 1 (bright) */
void synth_reverb_room(float length, float brightness);

/* the master colour after the mix: clean, tape (soft saturation, the highs rounded), drive */
enum { SYN_CLEAN, SYN_TAPE, SYN_DRIVE, SYN_NCOLOURS };
void synth_colour(uint32_t c);

/* The sound's own settings (main loop; DESIGN.md §9.1: the EDIT, ENV and LFO pages, synth/edit.c): a page's rows of
 * four, each cell a setting (an index, SYN_EDIT_NONE for none). An edit is kept over the preset: a new preset keeps it,
 * a new engine drops the engine's own; a section keeps them as a list of SYN_EDIT_BYTES a part (synth_edit_pack) */
enum { SYN_EP_SOUND, SYN_EP_ENV, SYN_EP_LFO, SYN_NEP };
#define SYN_EDIT_NONE 0xFFFFu
#define SYN_EDIT_MAX 36u                                 /* edits a part at most */
#define SYN_NLM 12u                                      /* (the assist's layer moves: below) */
#define SYN_EDIT_LIST (SYN_EDIT_MAX + SYN_NLM / 2u)    /* a list's entries at most: the edits, then the assist's layer moves, two to an entry (index 0xF100 + j, 2026-12-08) */
#define SYN_EDIT_BYTES (1u + 4u * SYN_EDIT_LIST)
#define SYN_EDIT_BYTES0 (1u + 4u * SYN_EDIT_MAX)         /* (a list's edits alone: what a full record is counted with, sec_save refuses TOO FULL) */
uint32_t synth_edit_rows(uint32_t part, uint32_t page);
uint32_t synth_edit_cell(uint32_t part, uint32_t page, uint32_t row, uint32_t k, const char **label);
void synth_edit_row_name(uint32_t part, uint32_t page, uint32_t row, char *buf);   /* buf: 24 bytes */
/* ALLOY's SLOTS grid (docs/ALLOY-SLOTS-PAGE-SPEC.md): setting c (0 MODULE, 1 ROUTE, 2 AMOUNT, 3..6 S1..S4, 7..10 SEMI FINE SYNC WAVE) of slot s as an index, its label; SYN_EDIT_NONE: not for this slot (an X) */
#define SYN_SLOT_COLS 14u
uint32_t synth_edit_slotcell(uint32_t part, uint32_t s, uint32_t c, const char **label);
int32_t synth_edit_left(uint32_t part);      /* ALLOY: what is left of the 24 units (the RANDOM page LEFT) */
uint32_t synth_edit_voices(uint32_t part);   /* ALLOY: the voices playing now (they follow the patch); 0 for another engine */
uint32_t synth_edit_slotinfo(uint32_t part, uint32_t s);   /* alloy_slot_info (core.h); 0 for another engine */
uint32_t synth_edit_four(uint32_t part, uint32_t sec);                             /* 1: the pages are rows of four, K1..K4 their cells, no scroll (ALLOY's sound pages) */
uint32_t synth_edit_pages(uint32_t part, uint32_t sec);                            /* the section's pages (SYN_EP_*) */
const char *synth_edit_page_name(uint32_t part, uint32_t sec, uint32_t pg);
uint32_t synth_edit_page_cols(uint32_t part, uint32_t sec, uint32_t pg);
void synth_edit_cols(uint32_t part, uint32_t sec, uint32_t pg, uint32_t first, uint32_t cnt, uint16_t *ix, const char **label);   /* cnt columns from first, one pass (cnt <= 16) */
uint32_t synth_edit_col(uint32_t part, uint32_t sec, uint32_t pg, uint32_t col, const char **label);   /* its index, SYN_EDIT_NONE past the last */
void synth_edit_text(uint32_t part, uint32_t ix, char *buf);                       /* buf: 16 bytes, "1/16T", "64 %" */
int32_t synth_edit_value(uint32_t part, uint32_t ix);
float synth_edit_norm(uint32_t part, uint32_t ix);   /* 0 .. 1 over its range */
typedef struct { uint32_t st; uint16_t sd, sh; uint8_t sz, v; } roll_snap_t;   /* RANDOM's settings and seeds, kept across a change of instrument */
uint32_t synth_roll_type(uint32_t part);   /* the TYPE card: 0 ANY .. 8 PERC */
uint32_t synth_roll_choice(uint32_t part);   /* the ENGINE card: 0 THIS, 1 ANY, 2.. an instrument by synth_roll_name */
const char *synth_roll_name(uint32_t v);
void synth_roll_mark(uint32_t part, uint32_t inst);   /* the seeds now: the roll before the next, with the instrument */
int32_t synth_roll_prev(uint32_t part, uint32_t *inst);   /* the roll before: its second seed (-1 none) and instrument */
void synth_roll_save(uint32_t part, roll_snap_t *s);
void synth_roll_load(uint32_t part, const roll_snap_t *s, int seeds);
uint32_t synth_roll_sh(uint32_t part);
void synth_edit_roll_text(uint32_t part, uint32_t line, char *b, uint32_t n);   /* the RANDOM page's summary: line 0 the sound, 1 the movement, 2 the arp and the keys */
int synth_edit_on_random(uint32_t part, uint32_t sec, uint32_t pg);   /* the lit page is the RANDOM group */
int synth_edit_unroll(uint32_t part);   /* the roll before the last one back: 1 done, 0 none to go back to */
int synth_edit_roll(uint32_t part);   /* a new random sound from anywhere (the HOME layer's ROLL): 1 rolled, 0 the engine has no roll */
int synth_edit_turn(uint32_t part, uint32_t ix, int32_t e, int fast);   /* 1 changed, 0 not, -1 full (SYN_EDIT_MAX) */
int synth_edit_touched(uint32_t part, uint32_t ix);
uint32_t synth_edit_count(uint32_t part);
void synth_edit_forget(uint32_t part, uint32_t ix);   /* the preset's again at the next synth_sound; SYN_EDIT_NONE: all */
void synth_edit_pack(uint32_t part, uint8_t *buf);
void synth_edit_unpack(uint32_t part, const uint8_t *buf);   /* (after synth_sound: the part's engine as saved) */
uint32_t synth_edit_sig(void);

/* the audio interrupt (app_render): n stereo frames into lr (24-bit), MASTER (0..4096) applied */
void synth_render(int32_t *lr, uint32_t n, uint32_t master_q12);
/* the load guard (the audio interrupt, app_render): a half of frames took ticks (plat_ticks24's) to render; the render
 * took over 90 % of its time (base's APP_OVERLOAD): a voice fades */
void synth_load(uint32_t ticks, uint32_t frames);
void synth_load_stats(uint32_t *peak, uint32_t *cut);    /* since the last reset: the worst half's %, voices the guard cut */
void synth_load_reset(void);
void synth_set_load(uint32_t m);                        /* GLO > PLAY's LOAD: 0 FULL, 1 LITE, 2 ECO (voice.c) */
uint32_t synth_get_load(void);
uint32_t synth_bass_split(uint32_t part);   /* DIST type BASS and the load FULL: layers.c's drive splits the bass (2026-12-05) */
void synth_overload(void);

/* the sound assistant (edit.c; the ASSIST page): axes, words, a preview of what a word changes, apply, undo */
int32_t synth_chord_extra(uint32_t part, uint32_t chord_id, uint32_t root, const uint8_t *nt, uint32_t n);
int32_t synth_chord_xpc(uint32_t chord_id, uint32_t root, int32_t *xo);   /* TEMPER DYN+TOP: the note over a chord's top, or -1 */
uint32_t synth_trim_get(uint32_t part);                     /* the part's level trim (Q12), the assistant's LEVEL move */
void synth_trim_set(uint32_t part, uint32_t q12);
uint32_t synth_assist_naxes(void);
const char *synth_assist_axis(uint32_t ax);
const char *synth_assist_adesc(uint32_t ax);
uint32_t synth_assist_nwords(uint32_t ax);
uint32_t synth_assist_word(uint32_t ax, uint32_t i);
const char *synth_assist_wname(uint32_t w);
const char *synth_assist_wdesc(uint32_t w);
const char *synth_assist_wcomp(uint32_t w);
const char *synth_assist_wodesc(uint32_t w);
int32_t synth_assist_q(uint32_t part, uint32_t w);          /* K3's position: the pending one, else the committed (-10..+10) */
uint32_t synth_assist_set(uint32_t part, uint32_t w, int32_t q);   /* live: the word at position q (returns the changes) */
void synth_assist_commit(uint32_t part);                    /* OCT+: keeps every pending word */
void synth_assist_revert(void);                             /* OCT-: the committed sound back */
uint32_t synth_assist_pending(void);
void synth_assist_settle(uint32_t part, uint32_t on_page);   /* each frame */
uint32_t synth_assist_changes(char (*lines)[16], uint32_t maxn);
void synth_assist_forget(uint32_t part);
/* the assist's layer moves (2026-12-08; DESIGN §9.4.1): what its non-parameter words did on a part against the sound as it
 * loaded (the part-effect floors DRIVE .. DOWNSMPL, the REVERB send, the VOLUME trim). d[SYN_NLM], signed, 0 = none: a floor
 * in 1/127 steps (ASL_* order, edit.c), the reverb send in steps, the volume in 1/32 octave. synth_lmoves_set puts them
 * over the sound just loaded (a new sound drops them: synth_sound). Saved with a section and a user preset. */
#define SYN_NAW 22u                                      /* the assist's words (edit.c: AS_NWORD) */
void synth_apos_get(uint32_t part, int8_t *p);          /* the assist's committed positions of the part, SYN_NAW of them (-10 .. +10) */
void synth_apos_set(uint32_t part, const int8_t *p);    /* .. put back as they were (a user preset: the sound's own standing ones are not worked out again) */
void synth_lmoves_get(uint32_t part, int8_t *d);
void synth_lmoves_set(uint32_t part, const int8_t *d);
