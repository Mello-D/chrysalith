/* SPDX-License-Identifier: MIT
 * Copyright 2014 Emilie Gillet (Mutable Instruments: rings/dsp/fx/reverb.h, fx_engine.h)
 * C port for CHRYSALITH, 2026, Mello-D (MIT, as the original).
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
 * persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright notice
 * and this permission notice shall be included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Mutable Instruments' reverb as Rings has it (48 kHz lengths, 16-bit 32 Ki buffer: 64 KB): the Griesinger topology of
 * Dattorro's paper, 4 allpass diffusers on the input, then a loop of 2 x (2 allpasses + 1 delay), the long delays
 * modulated by two slow LFOs. Run here at half rate (2026-11-26, the CPU: the user's one FM6 chord track, the plate
 * ~a quarter of this core's time): every two samples in averaged into one, the loop on 22.05 kHz with Rings' lengths
 * halved (the room as long as at 44.1 kHz with Rings' own: a slightly longer room than Rings'), its damping and LFOs
 * for the half rate, the output back up by straight lines between its samples. Wet only out.
 * CHRYSALITH's synth (synth/synth.c) feeds it the parts' reverb sends; chosen by ear over FRASIL's CLOUD
 * (tools/shootout). Float only: no 64-bit multiplies (the FM-1's erratum, base/bsp/docs/CPU.md). */
#include <stdint.h>
#include "fastmath.h"                      /* (fm1-base's: fm_cosf; the FM-1 has no libm) */
#include "mi_reverb.h"
#include "plat.h"                         /* (PLAT_RAM_CODE: the plate runs from RAM, out of the XIP cache's way) */
#if defined(__has_include) && __has_include(<string.h>)
#include <string.h>
#else
void *memset(void *d, int c, unsigned n);
#endif
#ifdef __PI32V2__
#define MI_POOL __attribute__((section(".pool")))   /* (the FM-1: big zeroed buffers in the pool) */
#else
#define MI_POOL
#endif

#define MI_SIZE 16384                      /* (half rate: half the lengths, 32 KB) */
#define MI_MASK (MI_SIZE - 1)


static uint16_t buf[MI_SIZE] MI_POOL;   /* 32 KB */
static int32_t wp;
static float lfo_v[2], lfo_ph[2], lfo_inc[2], lp1, lp2;
static float hx, hl, hr;                   /* the half rate: the first of a pair's input; the last outputs, L R */
static uint32_t hph;                       /* (1: hx holds a pair's first) */
static mi_reverb_params_t P;

/* the delay lines in the one buffer, each a sample apart, their lengths half Rings' (rounded): AP1..AP4 75, 107, 160,
 * 264 (Rings' 150, 214, 319, 527); the loop's allpasses 1091, 1345 (left), 1263, 1099 (right) (2182, 2690, 2525,
 * 2197); its delays DEL1 2251, DEL2 3156 (4501, 6312).
 * (2026-11-24, the CPU: the loop below keeps acc and prev in registers and each line's base a constant; the same
 * output, sample for sample, as the helpers it replaced) */
#define B_AP1 0
#define B_AP2 (B_AP1 + 76)
#define B_AP3 (B_AP2 + 108)
#define B_AP4 (B_AP3 + 161)
#define B_DAP1A (B_AP4 + 265)
#define B_DAP1B (B_DAP1A + 1092)
#define B_DEL1 (B_DAP1B + 1346)
#define B_DAP2A (B_DEL1 + 2252)
#define B_DAP2B (B_DAP2A + 1264)
#define B_DEL2 (B_DAP2B + 1100)
typedef char mi_fits[B_DEL2 + 3157 <= MI_SIZE ? 1 : -1];

static inline float dec(uint16_t v) { return (float)(int16_t)v * (1.0f / 32768.0f); }
static inline uint16_t enc(float x)
{
    int32_t v = (int32_t)(x * 32768.0f);
    v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
    return (uint16_t)(int16_t)v;
}

void mi_reverb_init(void)
{
    memset(buf, 0, sizeof buf);
    wp = 0;
    lp1 = lp2 = 0.0f;
    lfo_ph[0] = lfo_ph[1] = 0.0f;
    lfo_inc[0] = 0.5f / 22050.0f * 32.0f;   /* (the LFOs advance every 32 of the loop's samples, as Rings') */
    lfo_inc[1] = 0.3f / 22050.0f * 32.0f;
    hx = hl = hr = 0.0f;
    hph = 0;
}

void mi_reverb_set(const mi_reverb_params_t *p) { P = *p; }

/* the ops on a line d (B_d its base, its length L): its far end read into prev and added; acc written at its start */
#define RD(B, L, k) (prev = dec(b[(w + (B) + (L) - 1) & MI_MASK]), acc += prev * (k))
#define WR(B, k) (b[(w + (B)) & MI_MASK] = enc(acc), acc *= (k))
#define AP(B, L, k) (RD(B, L, k), WR(B, -(k)), acc += prev)   /* an allpass: read (k), write (-k) */
#define AN(B, L, k) (RD(B, L, -(k)), WR(B, k), acc += prev)   /* .. its sign the other way */

/* (from RAM: PLAT_RAM_CODE; flatten: its helpers, fastmath.h's, inlined into it, the compiler inlining only within a
 * section; synth.c calls it far, YH_FAR) */
#ifdef PLAT_HOST
#define MI_RAM
#else
#define MI_RAM PLAT_RAM_CODE __attribute__((flatten))
#endif
MI_RAM void mi_reverb_process(const float *in_l, const float *in_r, float *out_l, float *out_r, uint32_t n)
{
    const float kap = P.diffusion, klp = P.lp * (2.0f - P.lp), krt = P.time, gain = P.input_gain;
                                           /* (the damping's pole squared: the same at half rate) */
    uint16_t *const b = buf;
    int32_t w = wp;
    float s1 = lp1, s2 = lp2, acc, prev, x = hx, yl = hl, yr = hr;
    uint32_t i, ph = hph;
    for (i = 0; i < n; i++) {
        float apout, o, of, x0, x1;
        int32_t oi;
        if (!ph) {                             /* a pair's first: its input kept, the last outputs out */
            x = in_l[i] + in_r[i];
            out_l[i] = yl;
            out_r[i] = yr;
            ph = 1;
            continue;
        }
        ph = 0;
        if (--w < 0)
            w += MI_SIZE;
        if ((w & 31) == 0) {
            int k;
            for (k = 0; k < 2; k++) {
                lfo_ph[k] += lfo_inc[k];
                if (lfo_ph[k] >= 1.0f)
                    lfo_ph[k] -= 1.0f;
                lfo_v[k] = fm_cosf(6.2831853f * lfo_ph[k]);
            }
        }
        acc = (x + in_l[i] + in_r[i]) * (0.5f * gain);   /* (the pair's mean) */
        prev = 0.0f;
        AP(B_AP1, 75, kap);                    /* diffuse through 4 allpasses */
        AP(B_AP2, 107, kap);
        AP(B_AP3, 160, kap);
        AP(B_AP4, 264, kap);
        apout = acc;
        o = 3130.5f + 25.0f * lfo_v[1];        /* the loop, left: DEL2 read, modulated */
        oi = (int32_t)o;
        of = o - (float)oi;
        x0 = dec(b[(w + oi + B_DEL2) & MI_MASK]);
        x1 = dec(b[(w + oi + B_DEL2 + 1) & MI_MASK]);
        prev = x0 + (x1 - x0) * of;
        acc += prev * krt;
        s1 += klp * (acc - s1);
        acc = s1;
        AN(B_DAP1A, 1091, kap);
        AP(B_DAP1B, 1345, kap);
        WR(B_DEL1, 2.0f);
        out_l[i] = (yl + acc) * 0.5f;          /* (between the last output and this one) */
        yl = acc;
        acc = apout;                           /* the loop, right */
        o = 2230.0f + 20.0f * lfo_v[0];
        oi = (int32_t)o;
        of = o - (float)oi;
        x0 = dec(b[(w + oi + B_DEL1) & MI_MASK]);
        x1 = dec(b[(w + oi + B_DEL1 + 1) & MI_MASK]);
        prev = x0 + (x1 - x0) * of;
        acc += prev * krt;
        s2 += klp * (acc - s2);
        acc = s2;
        AP(B_DAP2A, 1263, kap);
        AN(B_DAP2B, 1099, kap);
        WR(B_DEL2, 2.0f);
        out_r[i] = (yr + acc) * 0.5f;
        yr = acc;
    }
    wp = w;
    hx = x;
    hl = yl;
    hr = yr;
    hph = ph;
    lp1 = s1;
    lp2 = s2;
}
