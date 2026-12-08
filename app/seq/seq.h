/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* CHRYSALITH's sequencer (docs/DESIGN.md §4): Yehnah's REC and PLAY, rewritten small (Yehnah's seq.c is woven with
 * pages this firmware leaves out). Four tracks, a pattern each of up to 64 steps (1/16), what was played kept as
 * events: a note, or a chord by its chord ID. REC Q keeps up to half a step of the played timing.
 *
 * Threads: seq_render runs in the audio interrupt (app_render, before the synth renders those frames) and plays the
 * patterns through the app's hooks below; every other call is the main loop's and takes plat_lock itself. */
#pragma once
#include <stdint.h>

#define SQ_TRACKS 4u
#define SQ_TPS 48                                /* ticks a step (REC Q's resolution: a 1/16 at 120 BPM, 2.6 ms) */
#define SQ_NSTEP 128u                            /* a pattern's steps at most (a track's length starts at 64) */
#define SQ_DSTEP 32u                             /* a new pattern's steps (2 bars of 1/16; the user, 2026-12-03) */
#define SQ_NEV 128u                              /* its events at most */
enum { SQ_NOTE, SQ_CHORD };                      /* sq_ev_t.kind (bit 7, SQ_NEW: recorded ahead of the playhead, not
                                                  * played the first time it is reached: the player just did) */
#define SQ_NEW 0x80u

typedef struct { uint16_t at, len, val; uint8_t kind, vel; } sq_ev_t;   /* ticks into the pattern; a note or a chord ID */
/* a chord event's val: its chord ID (set * 12 + chord: < 4096; the top 4 bits unused) */
#define SQ_ID(val) ((uint32_t)(val) & 0x0FFFu)
/* kind's bits 1..6: the event's spice (SEQ > NOTE's flags, SPICE's components: DESIGN.md §4.2), a slot of its
 * pattern's sp[] + 1 (0 none) */
#define SQ_KIND(k) ((uint32_t)(k) & 1u)
#define SQ_SPI(k) (((uint32_t)(k) >> 1) & 63u)
#define SQ_NSP 32u                               /* a pattern's spiced events at most */
/* fl: SQF_ACC (plays at 127), SQF_SLD (glides from the note before), the RATCH (hits - 1: x1..x4); prob: 0 always, else
 * 1..100 % (CHANCE); comp / comp2 a component (SQC_*, Yehnah's CP_* in order) and its value */
#define SQF_ACC 1u
#define SQF_SLD 2u
#define SQF_RATCH_SH 2u
#define SQF_RATCH (3u << SQF_RATCH_SH)
typedef struct { uint8_t fl, prob, comp, carg, comp2, carg2; } sq_sp_t;
typedef struct { uint16_t n; uint8_t steps, rsv; sq_ev_t ev[SQ_NEV]; sq_sp_t sp[SQ_NSP]; } sq_pat_t;
/* Yehnah's step components (core.h CP_*; seq.c plays them) */
enum { SQC_NONE, SQC_ARPN, SQC_ARPQ, SQC_ARPS, SQC_TRIG, SQC_RAND, SQC_OCT, SQC_TONAL, SQC_BEND, SQC_ECHO, SQC_PULSE,
       SQC_JUMP, SQC_REV, SQC_FILL, SQC_KILL, SQC_WALK, SQC_CLIMB, SQC_TOUCH, SQC_CHORD, SQC_HOLD, SQC_N };
/* SPICE's CHANCE and RATCH: a component slot showing the step's prob / its RATCH (NOTE's flags: one thing) */
#define SQC_CHANCE SQC_N
#define SQC_RATCH (SQC_N + 1u)
/* the values (carg), as Yehnah's core.h: ARP ORDER bits 0-1 (UP DOWN UP-DN RND), RATE 2-4 (SQ_ARATES), RANGE 5-6 (1..4
 * octaves; SCALE 3 5 8 15 degrees); TRIG 0..11 (SQ_TRIGS); RAND 1..7 degrees; OCT 0..5 (+1 -1, +1 / -1 every other
 * pass, by turns, at random); TONAL 0..14 (-7..+7 degrees); BEND 0..24 (-12..+12); ECHO 0..6 (x2..x8; bit 7 EVEN);
 * PULSE 0..3 (every 1..4 steps); JUMP to step 0..127; WALK / CLIMB RATE bits 0-3 (SQ_WRATES), MODE 4-5, RANGE 6-7 (3 5 7
 * 12 degrees / 1..4 octaves); TOUCH 0..2 (SHORT GHOST FLAM); CHORD a chord ID's chord 0..11 of the step's set; HOLD the
 * steps it rings (0: to the pattern's end) */
#define SQ_ARG(o, r, g) ((uint8_t)(((o) & 3u) | ((r) & 7u) << 2 | ((g) & 3u) << 5))
#define SQ_AORD(a) ((uint32_t)(a) & 3u)
#define SQ_ARATE(a) (((uint32_t)(a) >> 2) & 7u)
#define SQ_ARNG(a) (((uint32_t)(a) >> 5) & 3u)
#define SQ_WARG(r, m, g) ((uint8_t)(((r) & 15u) | ((m) & 3u) << 4 | ((g) & 3u) << 6))
#define SQ_WRATE(a) ((uint32_t)(a) & 15u)
#define SQ_WMODE(a) (((uint32_t)(a) >> 4) & 3u)
#define SQ_WRNG(a) (((uint32_t)(a) >> 6) & 3u)
#define SQ_ECHO_EVEN 0x80u

/* the app's (seq_render calls them, in the audio interrupt): sound an event, the notes it sounded into notes (6 at
 * most); let them go; a chord heard now (now 1) or a step ahead (now 0: the bass and lead keys follow it early) */
uint32_t seq_hook_on(uint32_t tr, uint32_t kind, uint32_t val, uint32_t vel, int32_t shift, uint8_t *notes);   /* (shift:
                                                 * semitones on every note it sounds: OCT, CLIMB; a kit none) */
/* (the spice's, audio interrupt) the notes an event would sound, unsounded (6 at most); a note moved d degrees of the
 * set's scale; FX held (FILL); track tr is a kit; a note event's CHORD: the set's chord c (0..11) on the note (6 at most) */
uint32_t seq_hook_notes(uint32_t tr, uint32_t kind, uint32_t val, uint8_t *notes);
int32_t seq_hook_deg(int32_t note, int32_t d);
int seq_hook_fill(void);
int seq_hook_kit(uint32_t tr);
uint32_t seq_hook_chord_on(uint32_t note, uint32_t c, uint8_t *notes);
void seq_hook_off(uint32_t tr, const uint8_t *notes, uint32_t n);
uint32_t seq_hook_repeat(uint32_t tr);           /* a chord on tr strums again every this many ticks while it sounds (GUITAR: its division; 0 none) */
void seq_hook_restrike(uint32_t tr, const uint8_t *notes, uint32_t n, uint32_t vel);   /* .. one more strum of it */
void seq_hook_chord(uint32_t chord_id, int now);
/* a bar starts (bars since step 1), before its events; it answers SQ_BAR_ON (play on), SQ_BAR_TOP (the song: the
 * patterns were replaced with seq_isr_load, every track from its step 1 now, the bars counted from 0 again; what
 * sounds let go, REC off) or SQ_BAR_STOP (the song ended: the transport stops) */
enum { SQ_BAR_ON, SQ_BAR_TOP, SQ_BAR_STOP };
uint32_t seq_hook_bar(uint32_t bar);

void seq_init(void);
void seq_render(uint32_t frames);                /* audio interrupt: the transport moves on, events play */

void seq_play(int on);                           /* start (from the top) / stop */
int seq_playing(void);                           /* 1 playing (the count-in too) */
int seq_counting(void);                          /* 1 in the count-in */
float seq_playhead(uint32_t cycle);              /* ticks since step 1 (with the fraction) modulo cycle ticks; -1
                                                 * stopped or counting in (audio interrupt: before seq_render) */
void seq_restart(void);                          /* from the top, playing on */
void seq_tempo(uint32_t bpm);                    /* 40 .. 240 */
void seq_shuffle(uint32_t pct);                  /* 50 (straight) .. 75: the off eighths late (66: a triplet shuffle) */
void seq_swing(uint32_t pct);                    /* 50 (straight) .. 75: the off 1/16s late */
void seq_click(int on);
void seq_countin(int on);                        /* a bar counted in before recording from stop */
void seq_recq(uint32_t pct);                     /* REC Q: 100 on the grid .. 0 as played (up to half a step off) */

enum { SQ_LOOP, SQ_ONCE };
void seq_rec_mode(uint32_t mode);                /* LOOP: records every pass till REC is let go; ONCE: one pass from step 1 */
void seq_arm(int32_t tr);                        /* REC on track tr (from stop: the transport starts); -1 off */
int32_t seq_armed(void);                         /* the armed track, -1 none */
int seq_recording(void);                         /* 1 recording now (armed and not waiting for step 1) */
uint32_t seq_passes(void);                       /* ONCE passes completed since boot (each disarms REC) */
/* a note or chord played on track tr: kept if it is recording (the handle, 0: not kept); its release */
uint32_t seq_rec_on(uint32_t tr, uint32_t kind, uint32_t val, uint32_t vel);
void seq_rec_off(uint32_t h);

void seq_clear(uint32_t tr);                     /* the track's events gone (UNDO brings them back) */
void seq_clear_all(void);
void seq_undo(void);                             /* the last take or clear undone; again: redone */
void seq_undo_forget(void);                      /* nothing to undo (seq_scratch lent and overwritten) */
void seq_undo_lend(int on);                      /* seq_scratch lent for a while (the song's stage): takes and clears
                                                 * meanwhile keep no UNDO */
extern uint8_t seq_scratch[];                    /* UNDO's buffer, lent (app.h APP_BACKUP_BUF) */
uint32_t seq_steps(uint32_t tr);
void seq_set_steps(uint32_t tr, uint32_t steps); /* 1 .. SQ_NSTEP */
uint32_t seq_count(uint32_t tr);                 /* its events */
int32_t seq_pos(void);                           /* the tick to come since step 1 (SQ_TPS a step), -1 stopped or
                                                 * counting in */
int32_t seq_step(uint32_t tr);                   /* the step playing (its own map: a JUMP, a REV), -1 stopped */
int32_t seq_bend(uint32_t tr);                   /* the pitch a BEND or SLD bends the track now, cents */
const sq_pat_t *seq_pat(uint32_t tr);

/* (SEQ's pages, the main loop's) the pattern's events edited: event i replaced (its spice kept), one added (its index,
 * -1 full), one taken out (its spice with it); an event's spice (all zero: none), set (0; -1 no slot free: SQ_NSP);
 * seq_undo_mark: UNDO's snapshot now (before a clear) */
void seq_ev_put(uint32_t tr, uint32_t i, const sq_ev_t *e);
int32_t seq_ev_add(uint32_t tr, const sq_ev_t *e);
void seq_ev_del(uint32_t tr, uint32_t i);
const sq_sp_t *seq_sp(uint32_t tr, uint32_t i);
int seq_sp_set(uint32_t tr, uint32_t i, const sq_sp_t *s);
void seq_undo_mark(void);

/* (the song, DESIGN.md §4.1) a pattern packed for the store: SQ_PACKED bytes an event, its start and length (13 bits
 * each: < 8192 ticks, 170 steps), its value (12: a chord ID or a drum key), its kind (1) and velocity (7), little-endian; the SQ_NEW mark dropped. Then
 * its spiced events, SQ_SPACKED bytes each: the event's index, then its sq_sp_t */
#define SQ_PACKED 6u
#define SQ_SPACKED 7u
#define SQ_PACKMAX (SQ_NEV * SQ_PACKED + SQ_NSP * SQ_SPACKED)
uint32_t seq_pack(uint32_t tr, uint8_t *out, uint32_t *nsp);   /* track tr's events into out: how many (*nsp: its
                                                                * spiced ones after them) */
/* track tr's pattern from n packed events, nsp spiced ones and its steps; what it sounded let go. seq_unpack: the main
 * loop's (no UNDO snapshot); seq_isr_load: the audio interrupt's, inside seq_hook_bar only */
void seq_unpack(uint32_t tr, const uint8_t *in, uint32_t n, uint32_t nsp, uint32_t steps);
void seq_isr_load(uint32_t tr, const uint8_t *in, uint32_t n, uint32_t nsp, uint32_t steps);
void seq_isr_off(uint32_t tr);                   /* (audio interrupt, seq_hook_bar) what track tr sounds let go */
