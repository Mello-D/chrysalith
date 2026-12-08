/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* Where the device's FM6 cycles go (CPU-AUDIT area 1; only in tools/bench/devbench.sh --fm6's build: CHRYS_DEVBENCH 2,
 * included by bench_dev.c). Each row is the least of 8 runs, in tenths of a CYCLE at 360 MHz (plat_ticks24 * 15):
 *   the clock and the latencies, a chain of 64 dependent steps an iteration (the loop's own 2 instructions over 64
 *   left in). The arithmetic ones each with y ^= x after it (a step 2 instructions; else the compiler folds the chain):
 *     CADD  an add and the xor (2 cycles if one instruction a cycle)   CMUL  a 32-bit multiply and the xor
 *     CM64  a 32x32->64 multiply, its shift and the xor
 *     CLDR  a 16-bit load from SRAM     CLDF  from the flash (SINE)     CLDW  a 32-bit load from SRAM
 *   fm6_op_run's loops, a cycle count an operator-sample (32 samples a call, 32 calls a run; the device's are the
 *   hand-scheduled ones, app/synth/fm6_op_pi32.S, 2026-11-27):
 *     RIA   modulated, added (the most common)   RIS  modulated, set   RA  added   RS  set   FB  fm6_op_fb
 *     RIC   RIA's C (fm6_op_c: the loop as it was)
 *     MIA MIS MA MS  RIA .. RS's hand loops running from SRAM (fm6_opr_*: the code's fetch from RAM, against the flash
 *           cache's ~2 bytes a cycle)
 *     PIA PIS PA PS  the hand loops on a packed table in SRAM (fm6_opt_*: one 32-bit load a sample, SINE[i] << 16 |
 *           the step to SINE[i + 1], in place of two 16-bit loads from the flash)
 *     VCPY  the loop's skeleton: out += in + phase        VNOS  no sine: out += (phase + in) * g, 64-bit
 *     VNOM  no product: out += sine          VM32  the product 32-bit
 *     VU2   RIA's samples two at a time (the same bits; the compiler regroups them lane by lane. Four at a time
 *           and memory-barrier staging were tried in the model only: their loads sit beside 64-bit multiplies,
 *           the CPU erratum's check)
 *     SAME  how many of the four hand-scheduled loops, VU2, VRAM, the four in SRAM and the four packed write the C's
 *           bits (14: all)
 *     VRAM  RIA's loop running from SRAM (plat.h PLAT_RAM_CODE's section)
 *   FM6  the engine's chord as bench_dev.c's (tenths of % of a core)
 *   the throughput (the device only; fm6_op_pi32.S bf_thr_*): 64 independent instructions of one kind a loop, cycles
 *   an instruction (1.0: one a cycle):
 *     TADD  rX += r3 (2 bytes)    TA4  rX = rX >>> 1 on r8.. (4 bytes)    TUX  uextra    TMUL  a 32-bit multiply
 *     TLW   a 32-bit load (SRAM)   TLHF  a signed 16-bit load, the flash (SINE)   TLHR  the same from SRAM
 *     TST   a store    TSL  a store and a load in turn (an instruction each)    TLA  a load and an add in turn
 *     TLHX  a signed 16-bit load from the flash, 7 addresses lines apart in turn (SINE read as the loop does) */
#ifdef PLAT_HOST                                            /* (plat.h's PLAT_RAM_CODE: synth.c leaves plat.h out) */
#define BF_RAM
#else
#define BF_RAM __attribute__((section(".app_ram")))
#endif
#define BF_RUNS 8u
#define BF_CALLS 32u
static int32_t bf_in[FM6_N], bf_out[FM6_N];
static uint16_t bf_tab16[64];
static uint32_t bf_tab32[64];
static volatile int32_t bf_sink;                             /* (0 when first read) */

#define BF_R4(X) X X X X
#define BF_R64(X) BF_R4(BF_R4(BF_R4(X)))

static __attribute__((noinline)) int32_t bf_cal(uint32_t k, int32_t x, int32_t y, uint32_t n)
{
    uint32_t i;
    switch (k) {
    case 0:
        for (i = 0; i < n; i++) { BF_R64(x += y; y ^= x;) }
        break;
    case 1:
        for (i = 0; i < n; i++) { BF_R64(x *= y; y ^= x;) }
        break;
    case 2:
        for (i = 0; i < n; i++) { BF_R64(x = (int32_t)(((int64_t)x * y) >> 15); y ^= x;) }
        break;
    case 3:
        for (i = 0; i < n; i++) { BF_R64(x = bf_tab16[x];) }
        break;
    case 4:
        for (i = 0; i < n; i++) { BF_R64(x = SINE[x];) }   /* (SINE[0] is 0: the chain stays there) */
        break;
    default:
        for (i = 0; i < n; i++) { BF_R64(x = (int32_t)bf_tab32[x];) }
        break;
    }
    return x;
}

/* the variants: fm6_op_run's modulated, added loop with one thing changed */
#define BF_VLOOP(EXPR)                                                          \
    int32_t dg = (g2 - g1 + (FM6_N >> 1)) >> FM6_LG_N, g = g1;                  \
    uint32_t i;                                                                 \
    for (i = 0; i < FM6_N; i++) {                                               \
        g += dg;                                                                \
        out[i] += (EXPR);                                                       \
        phase = (int32_t)((uint32_t)phase + (uint32_t)freq);                    \
    }
typedef void bf_var_fn(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t);
static __attribute__((noinline)) void bf_vcpy(int32_t *out, const int32_t *in, int32_t phase, int32_t freq,
                                              int32_t g1, int32_t g2)
{
    BF_VLOOP(phase + in[i] + g)
}
static __attribute__((noinline)) void bf_vnos(int32_t *out, const int32_t *in, int32_t phase, int32_t freq,
                                              int32_t g1, int32_t g2)
{
    BF_VLOOP((int32_t)(((int64_t)((phase + in[i]) >> 9) * g) >> 15))
}
static __attribute__((noinline)) void bf_vnom(int32_t *out, const int32_t *in, int32_t phase, int32_t freq,
                                              int32_t g1, int32_t g2)
{
    BF_VLOOP(fm6_sin(phase + in[i]) + g)
}
static __attribute__((noinline)) void bf_vm32(int32_t *out, const int32_t *in, int32_t phase, int32_t freq,
                                              int32_t g1, int32_t g2)
{
    BF_VLOOP(fm6_sin(phase + in[i]) * (g >> 15))
}
static inline __attribute__((always_inline)) int32_t bf_sin(int32_t ph)
{
    const int16_t *s = &SINE[((uint32_t)ph >> 14) & 1023u];
    return s[0] + (((s[1] - s[0]) * (int32_t)(ph & 0x3FFF)) >> 14);
}
/* RIA two samples at a time (the device's reading, 2026-11-26: each sample one serial chain, the in-order core
 * waiting at each link; two side by side could fill each other's waits). The same bits as fm6_op_run */
#define BF_SIN_AT(p) (&SINE[((uint32_t)(p) >> 14) & 1023u])
static __attribute__((noinline)) void bf_vu2(int32_t *out, const int32_t *in, int32_t phase, int32_t freq,
                                             int32_t g1, int32_t g2)
{
    int32_t dg = (g2 - g1 + (FM6_N >> 1)) >> FM6_LG_N, g = g1;
    uint32_t i;
    for (i = 0; i < FM6_N; i += 2u) {
        int32_t pa = phase + in[i], pb = (int32_t)((uint32_t)phase + (uint32_t)freq) + in[i + 1u];
        const int16_t *sa = BF_SIN_AT(pa), *sb = BF_SIN_AT(pb);
        int32_t a0 = sa[0], b0 = sb[0], a1 = sa[1], b1 = sb[1];
        int32_t oa = out[i], ob = out[i + 1u];
        int32_t va = a0 + (((a1 - a0) * (pa & 0x3FFF)) >> 14), vb = b0 + (((b1 - b0) * (pb & 0x3FFF)) >> 14);
        int32_t ga = g + dg, gb = g + 2 * dg;
        out[i] = oa + (int32_t)(((int64_t)va * ga) >> 15);
        out[i + 1u] = ob + (int32_t)(((int64_t)vb * gb) >> 15);
        g = gb;
        phase = (int32_t)((uint32_t)phase + 2u * (uint32_t)freq);
    }
}
#ifdef __PI32V2__
void fm6_opr_ma(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opr_ms(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opr_na(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opr_ns(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
typedef void bf_opr_fn(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
static bf_opr_fn *const BF_OPR[4] = {fm6_opr_ma, fm6_opr_ms, fm6_opr_na, fm6_opr_ns};
void fm6_opt_ma(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opt_ms(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opt_na(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
void fm6_opt_ns(int32_t *, const int32_t *, int32_t, int32_t, int32_t, int32_t, const int16_t *);
static bf_opr_fn *const BF_OPT[4] = {fm6_opt_ma, fm6_opt_ms, fm6_opt_na, fm6_opt_ns};
#endif
static int32_t bf_sine2[1024];                               /* the packed table: SINE[i] << 16 | (SINE[i + 1] - SINE[i]) */
/* the hand loops on the packed table (k: ma ms na ns), as fm6_op_run's (the C on the host) */
static void bf_opt(uint32_t k, int32_t *out, const int32_t *in, int32_t phase, int32_t freq, int32_t g1, int32_t g2)
{
#ifdef __PI32V2__
    BF_OPT[k](out, k < 2u ? in : 0, phase, freq, g1, (g2 - g1 + (FM6_N >> 1)) >> FM6_LG_N, (const int16_t *)bf_sine2);
#else
    fm6_op_c(out, k < 2u ? in : 0, phase, freq, g1, g2, !(k & 1u));
#endif
}
static void bf_pia(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opt(0, o, in, p, f, a, b); }
static void bf_pis(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opt(1, o, in, p, f, a, b); }
static void bf_pa(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opt(2, o, in, p, f, a, b); }
static void bf_ps(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opt(3, o, in, p, f, a, b); }
/* the hand loops in SRAM (k: ma ms na ns), as fm6_op_run's (the C on the host) */
static void bf_opr(uint32_t k, int32_t *out, const int32_t *in, int32_t phase, int32_t freq, int32_t g1, int32_t g2)
{
#ifdef __PI32V2__
    bf_opr_fn *volatile far = BF_OPR[k];                     /* (XIP calls RAM code through a pointer) */
    far(out, k < 2u ? in : 0, phase, freq, g1, (g2 - g1 + (FM6_N >> 1)) >> FM6_LG_N, SINE);
#else
    fm6_op_c(out, k < 2u ? in : 0, phase, freq, g1, g2, !(k & 1u));
#endif
}
static void bf_mia(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opr(0, o, in, p, f, a, b); }
static void bf_mis(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opr(1, o, in, p, f, a, b); }
static void bf_ma(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opr(2, o, in, p, f, a, b); }
static void bf_ms(int32_t *o, const int32_t *in, int32_t p, int32_t f, int32_t a, int32_t b) { bf_opr(3, o, in, p, f, a, b); }
static void bf_ric(int32_t *out, const int32_t *in, int32_t phase, int32_t freq, int32_t g1, int32_t g2)
{
    fm6_op_c(out, in, phase, freq, g1, g2, 1);
}
static BF_RAM __attribute__((noinline)) void bf_vram(int32_t *out, const int32_t *in, int32_t phase,
                                                            int32_t freq, int32_t g1, int32_t g2)
{
    BF_VLOOP((int32_t)(((int64_t)bf_sin(phase + in[i]) * g) >> 15))   /* (fm6_sin is kept out of line here:
                                                                        * its copy, forced in) */
}

static uint32_t bf_ticks_best(uint32_t row, bf_var_fn *fn)   /* the least run's ticks */
{
    uint32_t best = ~0u, r, c, t0, d;
    for (r = 0; r < BF_RUNS; r++) {
        t0 = plat_ticks24();
        for (c = 0; c < BF_CALLS; c++) {
            int32_t ph = (int32_t)(c * 0x123457u), fr = 0x2A5F3 + (int32_t)c;
            switch (row) {
            case 0: fm6_op_run(bf_out, bf_in, ph, fr, 1 << 22, 1 << 23, 1); break;
            case 1: fm6_op_run(bf_out, bf_in, ph, fr, 1 << 22, 1 << 23, 0); break;
            case 2: fm6_op_run(bf_out, 0, ph, fr, 1 << 22, 1 << 23, 1); break;
            case 3: fm6_op_run(bf_out, 0, ph, fr, 1 << 22, 1 << 23, 0); break;
            case 4: {
                static int32_t fb[2];
                fm6_op_fb(bf_out, ph, fr, 1 << 22, 1 << 23, fb, 3, 1);
                break;
            }
            default: fn(bf_out, bf_in, ph, fr, 1 << 22, 1 << 23); break;
            }
        }
        d = plat_ticks24() - t0;
        best = d < best ? d : best;
    }
    return best;
}

static uint32_t bf_tenths_cyc(uint32_t ticks, uint32_t ops)  /* ticks over ops, in tenths of a 360 MHz cycle */
{
    return (uint32_t)((float)ticks * 150.0f / (float)ops + 0.5f);
}

static uint32_t synth_devbench_fm6(const char **name, uint32_t *tenths, uint32_t max)
{
    static const char *const CN[6] = {"CADD", "CMUL", "CM64", "CLDR", "CLDF", "CLDW"};
    static const char *const RN[5] = {"RIA", "RIS", "RA", "RS", "FB"};
    static const struct { const char *n; bf_var_fn *fn; } V[15] = {
        {"RIC", bf_ric}, {"MIA", bf_mia}, {"MIS", bf_mis}, {"MA", bf_ma}, {"MS", bf_ms},
        {"PIA", bf_pia}, {"PIS", bf_pis}, {"PA", bf_pa}, {"PS", bf_ps}, {"VCPY", bf_vcpy}, {"VNOS", bf_vnos}, {"VNOM", bf_vnom}, {"VM32", bf_vm32}, {"VU2", bf_vu2},
        {"VRAM", 0}};
    const uint32_t n = 16u;                                   /* 16 iterations of 64: 1024 operations a run */
    uint32_t i, m = 0, r, t0, d, best;
    for (i = 0; i < FM6_N; i++)
        bf_in[i] = (int32_t)((i * 0x9E3779B1u) >> 9);         /* (a modulation of up to half a cycle) */
    for (i = 0; i < 64u; i++) {                               /* (zeros the compiler cannot see: the chains stay
                                                              * loads) */
        bf_tab16[i] = (uint16_t)bf_sink;
        bf_tab32[i] = (uint32_t)bf_sink;
    }
    syn_bench_hold = 1;
    for (i = 0; i < 6u && m < max; i++) {
        best = ~0u;
        for (r = 0; r < BF_RUNS; r++) {
            t0 = plat_ticks24();
            bf_sink = bf_cal(i, i == 2u ? 74565 : 0, i == 2u ? 32768 : 1, n);
            d = plat_ticks24() - t0;
            best = d < best ? d : best;
        }
        name[m] = CN[i];
        tenths[m++] = bf_tenths_cyc(best, n * 64u);
    }
    for (i = 0; i < 5u && m < max; i++) {
        name[m] = RN[i];
        tenths[m++] = bf_tenths_cyc(bf_ticks_best(i, 0), BF_CALLS * FM6_N);
    }
    for (i = 0; i < 1024u; i++)
        bf_sine2[i] = (int32_t)((uint32_t)SINE[i] << 16 | ((uint32_t)(SINE[i + 1u] - SINE[i]) & 0xFFFFu));
    for (i = 0; i < 15u && m < max; i++) {
        bf_var_fn *volatile far = bf_vram;                     /* (read back: XIP calls RAM code through a pointer) */
        bf_var_fn *fn = V[i].fn ? V[i].fn : far;
        name[m] = V[i].n;
        tenths[m++] = bf_tenths_cyc(bf_ticks_best(5u, fn), BF_CALLS * FM6_N);
    }
    if (m < max) {                                            /* SAME: the other loops' bits, against the C's */
        static int32_t ref[FM6_N], got[FM6_N];
        static bf_var_fn *const CHK[1] = {bf_vu2};
        bf_var_fn *volatile far = bf_vram;
        uint32_t same = 0, c, k;
        for (i = 0; i < 14u; i++) {
            uint32_t ok = 1;
            for (k = 0; k < 4u; k++) {                         /* (gains rising, falling, past 2^24, and negative
                                                              * products: the two 32-bit halves' edges) */
                static const int32_t G1[4] = {1 << 22, 1 << 25, 3, 0x1FFFFFF}, G2[4] = {1 << 23, 1 << 12, 1 << 26, 7};
                const uint32_t v = i < 6u ? i : (i - 6u) & 3u;     /* (6..9: the SRAM loops, 10..13: the packed, as
                                                              * 0..3) */
                const int32_t *in = v == 2u || v == 3u ? 0 : bf_in;
                const int add = v != 1u && v != 3u;
                for (c = 0; c < FM6_N; c++)
                    ref[c] = got[c] = (int32_t)(c * 7919u);
                fm6_op_c(ref, v < 4u ? in : bf_in, 0x345678 + (int32_t)k * 0x5A5A5A, 0x2A5F3, G1[k], G2[k],
                         v < 4u ? add : 1);
                if (i < 4u)
                    fm6_op_run(got, in, 0x345678 + (int32_t)k * 0x5A5A5A, 0x2A5F3, G1[k], G2[k], add);
                else if (i >= 10u)
                    bf_opt(v, got, bf_in, 0x345678 + (int32_t)k * 0x5A5A5A, 0x2A5F3, G1[k], G2[k]);
                else if (i >= 6u)
                    bf_opr(v, got, bf_in, 0x345678 + (int32_t)k * 0x5A5A5A, 0x2A5F3, G1[k], G2[k]);
                else
                    (i < 5u ? CHK[0] : far)(got, bf_in, 0x345678 + (int32_t)k * 0x5A5A5A, 0x2A5F3, G1[k], G2[k]);
                ok &= memcmp(ref, got, sizeof ref) == 0;
            }
            same += ok;
        }
        name[m] = "SAME";
        tenths[m++] = same * 10u;
    }
#ifdef __PI32V2__
    {
        typedef void bf_thr_fn(int32_t *, const int16_t *, uint32_t);
        extern bf_thr_fn bf_thr_tadd, bf_thr_ta4, bf_thr_tux, bf_thr_tmul, bf_thr_tlw, bf_thr_tlhf, bf_thr_tlhr,
            bf_thr_tst, bf_thr_tsl, bf_thr_tla, bf_thr_tlhx;
        static const struct { const char *n; bf_thr_fn *fn; } T[11] = {
            {"TADD", bf_thr_tadd}, {"TA4", bf_thr_ta4}, {"TUX", bf_thr_tux}, {"TMUL", bf_thr_tmul},
            {"TLW", bf_thr_tlw}, {"TLHF", bf_thr_tlhf}, {"TLHR", bf_thr_tlhr}, {"TST", bf_thr_tst},
            {"TSL", bf_thr_tsl}, {"TLA", bf_thr_tla}, {"TLHX", bf_thr_tlhx}};
        for (i = 0; i < 11u && m < max; i++) {
            best = ~0u;
            for (r = 0; r < BF_RUNS; r++) {
                t0 = plat_ticks24();
                T[i].fn(bf_out, SINE, n);
                d = plat_ticks24() - t0;
                best = d < best ? d : best;
            }
            name[m] = T[i].n;
            tenths[m++] = bf_tenths_cyc(best, n * 64u);
        }
    }
#endif
    if (m < max) {
        name[m] = "FM6";
        tenths[m++] = syn_bench_engine(SYN_FM6);
    }
    syn_bench_hold = 0;
    return m;
}
