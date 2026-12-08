/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Mello-D */
/* The CPU bench's timers (CPU-AUDIT.md Phase 0; tools/bench/bench.py). Off in every normal build: each macro is
 * nothing. tools/bench builds a copy of the app with a bench_cfg.h beside it (CHRYS_BENCH 1: the stages, 2: inside
 * them too), and only the host: the timers read the x86 time-stamp counter (bn_tsc, in bench_cfg.h), so a row is TSC ticks (~ the host's
 * cycles). Each row sums its time and count for the core that ran it (plat_core: the host runs the second core's job
 * inline, in order). BN_LAP adds the time since the last lap or mark on this core to a row: a stage's end is the
 * next's start. The rows: bench_rows.h. Nothing here touches the sound. */
#pragma once
#if defined(__has_include)
#if __has_include("bench_cfg.h")
#include "bench_cfg.h"
#endif
#endif
#ifndef CHRYS_BENCH
#define CHRYS_BENCH 0
#endif
#ifndef CHRYS_DEVBENCH
#define CHRYS_DEVBENCH 0                             /* (1: the device's cost table at power-on: synth/bench_dev.c,
                                                      * tools/bench/devbench.sh) */
#endif

#if CHRYS_BENCH
#include <stdint.h>
enum {
#define BN_ROW(id, name, lvl) id,
#include "bench_rows.h"
#undef BN_ROW
    BN_NROWS
};
extern uint64_t bn_cyc[2][BN_NROWS], bn_last[2], bn_samp;
extern uint32_t bn_cnt[2][BN_NROWS];
uint32_t plat_core(void);
/* bn_tsc(): the time-stamp counter, from bench_cfg.h (tools/bench/bench.py writes it: the firmware's checks allow no
 * assembly in the app's sources) */
static inline void bn_add(uint32_t id, uint64_t d)
{
    const uint32_t c = plat_core() & 1u;
    bn_cyc[c][id] += d;
    bn_cnt[c][id]++;
}
static inline void bn_lap(uint32_t id)
{
    const uint32_t c = plat_core() & 1u;
    const uint64_t t = bn_tsc();
    bn_cyc[c][id] += t - bn_last[c];
    bn_cnt[c][id]++;
    bn_last[c] = t;
}
#define BN1_BEGIN(v) const uint64_t v = bn_tsc()
#define BN1_END(id, v) bn_add((id), bn_tsc() - (v))
#define BN1_SAMPLES(n) (bn_samp += (n))   /* the frames the synth rendered (the rows' per-sample divisor) */
int synth_bench_cmd(const char *line);
#if CHRYS_BENCH >= 2
#define BN2_BEGIN(v) BN1_BEGIN(v)
#define BN2_END(id, v) BN1_END(id, v)
#define BN2_MARK() (bn_last[plat_core() & 1u] = bn_tsc())
#define BN2_LAP(id) bn_lap(id)
#endif
#endif

#ifndef BN1_BEGIN
#define BN1_BEGIN(v) ((void)0)
#define BN1_END(id, v) ((void)0)
#define BN1_SAMPLES(n) ((void)0)
#endif
#ifndef BN2_BEGIN
#define BN2_BEGIN(v) ((void)0)
#define BN2_END(id, v) ((void)0)
#define BN2_MARK() ((void)0)
#define BN2_LAP(id) ((void)0)
#endif
