/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* What the files copied from Yehnah (the user's working copy ~/JIANT, yh/UPSTREAM.md) expect around them, so they
 * compile unchanged inside synth/synth.c: Yehnah's own core.h is copied (its types, parameters, engine table), and this
 * sets its build switches before it and supplies, after it, the few things Yehnah's other units (seq.c, fx.c, libc.c,
 * pfx.c) would: CHRYSALITH has its own sequencer, effects (synth/layers.c) and arp (app.c's NOTE REPEATS), so these
 * are inert. Never edit the copied files for what belongs here. */
#pragma once
#include <stdint.h>
#if defined(__has_include) && __has_include(<string.h>)
#include <string.h>                        /* (the host simulator, the browser) */
#else                                      /* (the FM-1: felucca-bsp's chip/libc.c has them, no headers) */
void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
/* (CHRYSALITH, 2026-11-28) far: B's per-block code calls them from RAM (YH_RAM), the libc's in XIP */
#define memset(d, c, n) YH_FAR(memset)(d, c, n)
#define memcpy(d, s, n) YH_FAR(memcpy)(d, s, n)
#endif

#include "tables/yehnah_tables.h"          /* FS, CTL, SINE, ENV_LIN .. (Yehnah's tools/gen_tables.py) */

/* --------------------------------------------------------------------------- B's per-block code in RAM --- */
/* (CHRYSALITH, 2026-11-28; CPU-LEDGER.md "the cache's size") YH_RAM: a function of the engines' per-block path that
 * runs from RAM (plat.h PLAT_RAM_CODE's section .app_ram), out of the XIP cache's way: both cores share its 32 KB,
 * and each KB of the per-block code it holds cost GLO's B ~13-15 points. flatten: the compiler inlines a helper only
 * within its own section, so every call it can inline is inlined into it (fastmath.h's fm_expf, clamp ..), the
 * noinline ones left (they are YH_RAM themselves). YH_FAR(fn): fn through a pointer the compiler cannot turn back
 * into a direct call (plat.h PLAT_FAR; plat.h itself clashes with dsp.c's clamp): XIP and RAM are farther apart than
 * a direct call reaches, so XIP calls the RAM code this way, and the RAM code calls XIP this way (fm1.toml
 * ram_code_allow names those). The host: plain. */
#ifdef PLAT_HOST
#define YH_RAM
#define YH_FAR(fn) (&(fn))
#else
#define YH_RAM __attribute__((section(".app_ram"), flatten))
static inline __attribute__((always_inline)) void *yh_far_ptr(void *fn)
{
    void *volatile held = fn;           /* read back from memory: the compiler no longer knows the target */
    return held;
}
#define YH_FAR(fn) ((__typeof__(&(fn)))yh_far_ptr((void *)&(fn)))
#endif

/* --------------------------------------------------------------------------------- 64-bit multiplies --- */
/* The FM-1's CPU now and then gets a register wrong when a 32x32->64-bit multiply is inlined beside a load
 * (base/bsp/docs/CPU.md; the build lists such functions). In a function of its own that uses the product at once
 * (the shift) it is clear of it. The copied files call these where the build found one (yh/UPSTREAM.md) */
/* (CHRYSALITH, 2026-11-28) the three in RAM (YH_RAM): FM6's render calls them a block a voice (fm6_core.c). yh_mulsh
 * is called from XIP too (voice.c's FM6 UNISON: fm6_note_logfreq inlined in both), so every call goes far (YH_FAR);
 * the other two only from RAM (a call from XIP: the link's "relocation truncated": through YH_FAR then) */
YH_RAM __attribute__((noinline)) static int32_t yh_mulsh_ram(int32_t a, int32_t b, uint32_t sh)
{
    return (int32_t)(((int64_t)a * b) >> sh);
}
#define yh_mulsh(a, b, sh) YH_FAR(yh_mulsh_ram)(a, b, sh)
YH_RAM __attribute__((noinline)) static uint32_t yh_umulsh(uint32_t a, uint32_t b, uint32_t sh)
{
    return (uint32_t)(((uint64_t)a * b) >> sh);
}
/* a 64-bit product, out of line: the C expression's own (a * b in 64 bits), so a swap for it changes nothing else */
/* (CHRYSALITH, 2026-11-28) yh_l in RAM: part_block's envelopes call it (voice.c), the XIP engines far as yh_mulsh */
YH_RAM __attribute__((noinline)) static int64_t yh_l_ram(int64_t a, int64_t b) { return a * b; }
#define yh_l(a, b) YH_FAR(yh_l_ram)(a, b)
__attribute__((noinline)) static uint64_t yh_ul(uint64_t a, uint64_t b) { return a * b; }
YH_RAM __attribute__((noinline)) static int32_t yh_usmulsh(uint32_t a, int32_t b, uint32_t sh)   /* unsigned x signed */
{
    return (int32_t)(((int64_t)a * b) >> sh);
}

/* ----------------------------------------------------------------------------- Yehnah's build switches --- */
#ifndef YH_PARTS
#define YH_PARTS 4
#endif
#define NPART YH_PARTS             /* (core.h: CHRYSALITH's four parts, Yehnah's six) */
#define NSTEP 1                    /* (core.h: track_t's 64 steps are Yehnah's sequencer's; CHRYSALITH has its own: 5 KB) */
#define COMB_LEN 4u                /* (voice.c: the part FILTER's COMB, 8 KB of pool: no preset of any engine picks it and
                                    * CHRYSALITH sets no FILTER of its own; it would ring at 2 samples at most) */
#define YH_NO_BOOTGUARD 1          /* (core.h: Yehnah's boot-loop guard is its main.c's; fm1-base has its own) */
#define YEHNAH_SMPL 1              /* DRUM's SMPL kits (Karoryfer CC0 samples) in, as JIANT builds them .. */
#define YH_SMPL_RES 1              /* .. their samples read from the resource region (app/res: drum_smpl.c) */
#define YEHNAH_HORT 0              /* .. Hortator's models out (they share the MACHINE ids) */
#define YEHNAH_HOTRAM 0            /* (no .hot_text in fm1-base's link) */
#define YEHNAH_DUAL_CORE 1         /* MC_CPU(): the core rendering (synth.c hands parts to the second) */
uint32_t plat_core(void);          /* (plat.h's; plat.h itself clashes with dsp.c's clamp) */
#define fm1_cnum() YH_FAR(plat_core)()   /* (CHRYSALITH, 2026-11-28: far, the RAM code calls it; the host: plain) */
#define FM6_POLY 6                 /* FM6: six voices a part (a HARP chord has up to six notes) */
#ifndef YH_PART_CAP
#define YH_PART_CAP(t, n) (n)      /* (voice.c trk_nvoice: a part's voices at most; synth.c: synth_voice_cap) */
#endif

#include "core.h"
#include "res/yh_res.h"                 /* (CHRYSALITH, 2026-11-25) Yehnah's tables in the resource region */

/* ----------------------------------------------------------------------- what Yehnah's other units give --- */
static uint32_t yh_rng_s = 0x9E3779B9u;
static uint32_t rng(void)                   /* (libc.c's: xorshift32) */
{
    uint32_t x = yh_rng_s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return yh_rng_s = x;
}
static void str_cpy(char *d, const char *s, uint32_t n)   /* (libc.c's) at most n - 1 characters and the 0 */
{
    uint32_t i = 0;
    while (n && i + 1u < n && s[i]) {
        d[i] = s[i];
        i++;
    }
    if (n)
        d[i] = 0;
}
static void fmt_int(char *d, int32_t v)     /* (libc.c's: a decimal, '-' when below 0) */
{
    char b[12];
    uint32_t n = 0, u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    do
        b[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < sizeof b);
    if (v < 0)
        *d++ = '-';
    while (n)
        *d++ = b[--n];
    *d = 0;
}
static void fmt_fix(char *d, int32_t v, uint32_t dec)   /* (libc.c's: v / 10^dec with dec decimals) */
{
    uint32_t p = 1, k, u = v < 0 ? (uint32_t)-v : (uint32_t)v;
    for (k = 0; k < dec; k++)
        p *= 10u;
    if (v < 0)
        *d++ = '-';
    fmt_int(d, (int32_t)(u / p));
    while (*d)
        d++;
    if (dec) {
        *d++ = '.';
        for (k = dec; k-- > 0;) {
            uint32_t q = 1, j;
            for (j = 0; j < k; j++)
                q *= 10u;
            *d++ = (char)('0' + u % p / q % 10u);
        }
        *d = 0;
    }
}
/* the tempo (fx.c's: Yehnah's LFO SYNC and the matrix's sequence read it): synth_echo_time sets a 1/16 */
static volatile uint32_t yh_six = 5512u;                  /* a 1/16 in samples (120 BPM) */
static uint32_t beat_samples(void) { return yh_six * 4u; }
static uint32_t div_samples(uint32_t div)                /* (fx.c's) a division of the beat */
{
    static const uint8_t DIV_DEN[6] = {1, 2, 4, 8, 3, 6};
    uint32_t quarter = beat_samples();
    return div < 6u ? quarter / DIV_DEN[div] : div == 10u ? quarter / 16u : div < 10u ? quarter << (div - 5u) : quarter / DIV_DEN[div % 6u];
}
static int pfx_note(track_t *t, uint32_t note, uint32_t vel) { (void)t; (void)note; (void)vel; return 0; }   /* (no punch-ins) */
static int harp_on(const track_t *t) { (void)t; return 0; }   /* (seq.c's HARP: CHRYSALITH plays its chords as notes) */
/* (seq.c's: a note of a HARP key's chord 1, its bass 2, else 0: OMNI's AUTO voices it by that. CHRYSALITH's notes come as
 * notes, as Yehnah's keys with HARP off: 0, the plate's string) */
static int harp_chord_note(const track_t *t, uint32_t note) { (void)t; (void)note; return 0; }
