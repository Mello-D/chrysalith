#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes app/synth/fm6_op_pi32.S: FM6's operator loop scheduled by hand (CPU-LEDGER.md, "FM6's operator loop by
hand"). The order of each pair of samples (lanes A and B) is here; the .S is its output (edit this, then run it).
    tools/bench/fm6_asm.py            write the .S (two pairs a loop)
    tools/bench/fm6_asm.py --unroll N N pairs a loop (the model: 1 26.0, 2 23.8, 4 22.6 a sample, modulated added)
Check with tools/bench/pimodel.py over the build's disassembly (fm6_op_ma ..)."""
import argparse, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "app/synth/fm6_op_pi32.S")

HEAD = """/* SPDX-License-Identifier: GPL-3.0-only
 * FM6's operator loop (app/yh/fm6_core.c fm6_op_run) scheduled by hand for the FM-1's in-order pi32v2 core
 * (CPU-LEDGER.md, "FM6's operator loop by hand"). The C is one serial chain a sample, ~44 cycles an operator-sample
 * for ~20 instructions, the core waiting on each load and multiply. Here two samples side by side (lanes A and B),
 * each filling the other's waits, %d pairs a loop: the device read 35 a sample (the first numbering; the code's fetch,
 * ~2 bytes a cycle, the limit), the model ~31 with this one (tools/bench/pimodel.py). The
 * same bits as the C:
 *   p = phase + in[i];  s = SINE[p>>14 & 1023] + (((SINE[..+1] - SINE[..]) * (p & 0x3FFF)) >> 14);  g += dg;
 *   out[i] (+)= (int32_t)(((int64_t)s * g) >> 15);  phase += freq
 * the product as two 32-bit multiplies, s * (g >> 15) + ((s * (g & 0x7FFF)) >> 15): exact (the first term is a
 * multiple of 2^15 in the 64-bit product; |s| <= 2^15, so the second is under 2^30), and so no 64-bit multiply
 * anywhere near a load (the CPU erratum, base/bsp/docs/CPU.md). The index and the fraction by uextra (bit fields: no
 * mask constants), SINE and SINE + 2 two bases; out[] loaded early and stored (a read-modify-write store holds the
 * core ~5 cycles); the loop's end on the stack (a register more).
 *
 * void fm6_op_<v>(int32_t *out, const int32_t *in, int32_t phase, int32_t freq, int32_t g1, int32_t dg,
 *                 const int16_t *sine)
 *   v: ma (in, out +=), ms (in, out =), na (no in, +=), ns (no in, =); 32 samples (FM6_N), g1 the gain before the
 *   first (each sample adds dg first, as the C). The device's only: the host and the emulator build the C.
 * Registers: fm6_asm.py's pair() names them (r0 out, r1 in, r2 phase, r3 freq, r4 g, r5 dg, r12 SINE, r15 SINE + 2,
 * lane A r6..r9 and r13, lane B r10 r11 r14), renamed by its REG_MAP so the busiest get the 2-byte encodings: the
 * core fetches ~2 bytes of code a cycle (the devbench, 2026-11-27), so here a 4-byte instruction costs 2 cycles.
 * Written by tools/bench/fm6_asm.py (the lanes' order is there: edit that, not this). */
"""


def pair(o, mod, add, packed=False):
    """one pair of samples at byte offset o (lane A o, lane B o + 4)"""
    L = []
    if mod:
        L += [f"r6 = [r1+{o}]", f"r10 = [r1+{o + 4}]"]          # the inputs: A's, B's
    if add:
        L += [f"r13 = [r0+{o}]"]                                # A's out, early
    L += ["r11 = r2 + r3",                                      # B's phase
          "r6 += r2" if mod else "r6 = r2 + 0",
          "r10 += r11" if mod else "r10 = r11 + 0",
          "r2 = r11 + r3",                                      # the next pair's
          "r7 = uextra(r6, p:14, l:10)", "r11 = uextra(r10, p:14, l:10)",       # the table's index
          ] + ([                                                # packed: one word, s0 << 16 | the step (s1 - s0)
          "r9 = [r12+r7<<2]", "r7 = uextra(r6, p:0, l:14)",
          "r6 = [r12+r11<<2]", "r11 = uextra(r10, p:0, l:14)",
          "r8 = r9 >>> 16", "r9 = sextra(r9, p:0, l:16)", "r9 *= r7",
          "r14 = r6 >>> 16", "r6 = sextra(r6, p:0, l:16)", "r6 *= r11",
          ] if packed else [
          "r8 = h[r12+r7<<1] (s)", "r9 = h[r15+r7<<1] (s)", "r7 = uextra(r6, p:0, l:14)",   # A: s0 s1, its fraction
          "r14 = h[r12+r11<<1] (s)", "r6 = h[r15+r11<<1] (s)", "r11 = uextra(r10, p:0, l:14)",
          "r9 = r9 - r8", "r9 *= r7", "r6 = r6 - r14", "r6 *= r11"]) + [
          "r4 += r5", "r7 = r4 >>> 15", "r9 = r9 >>> 14", "r9 += r8", "r8 = uextra(r4, p:0, l:15)",   # A: s; g's halves
          "r7 *= r9", "r8 *= r9", "r6 = r6 >>> 14", "r6 += r14"]
    if add:
        L += [f"r14 = [r0+{o + 4}]"]                            # B's out
    L += ["r4 += r5", "r10 = r4 >>> 15", "r11 = uextra(r4, p:0, l:15)", "r10 *= r6", "r11 *= r6",
          "r8 = r8 >>> 15", "r7 += r8"]
    if add:
        L += ["r7 += r13"]
    L += [f"[r0+{o}] = r7", "r11 = r11 >>> 15", "r10 += r11"]
    if add:
        L += ["r10 += r14"]
    L += [f"[r0+{o + 4}] = r10"]
    return L


# The registers renamed (pair()'s names -> the .S's): the short, 2-byte encodings take r0..r7 in most forms (loads,
# stores, a shift into another register), so the busiest names go there; found by --search (assembled, each candidate's
# bytes into pimodel's fetch).
REG_MAP = {0: 0, 1: 3, 2: 9, 3: 11, 4: 14, 5: 8, 6: 6, 7: 10, 8: 1, 9: 2, 10: 7, 11: 5, 12: 12, 13: 13, 14: 4,
           15: 15}                                           # (--search 2500, FM6_SEED=3: RIA 34.2 -> 31.2)


def rename(lines, m):
    return [re.sub(r"\br(\d+)\b", lambda x: "r%d" % m[int(x.group(1))], ln) for ln in lines]


def func(name, mod, add, unroll, m=None, section=None, packed=False):
    m = m or REG_MAP
    body = []
    for u in range(unroll):
        body += pair(8 * u, mod, add, packed)
    i = max(k for k, x in enumerate(body) if x == "r11 *= r6")  # the loop's end into r6, free from here
    body.insert(i + 1, "r6 = [sp+16]")
    body += [f"r0 += {8 * unroll}"] + ([f"r1 += {8 * unroll}"] if mod else [])
    body = rename(body, m)
    head = [f'.section {section or ".text." + name},"ax",@progbits', ".p2align 1", f".globl {name}",
            f".type {name},@function"]
    # the arguments out, in, phase, freq (r0..r3) through the stack into their registers; g1, dg, sine above
    pro = ["[--sp] = {rets, r15-r4}", "sp += -20"] + ["[sp+%d] = r%d" % (4 * k, k) for k in range(4)]
    pro += ["r%d = [sp+%d]" % (m[k], 4 * k) for k in range(4)]
    pro += ["r%d = [sp+%d]" % (m[r], off) for r, off in ((4, 72), (5, 76), (12, 80))]
    pro += ["r%d = r%d + 128" % (m[6], m[0]), "[sp+16] = r%d" % m[6], "r%d = r%d + 2" % (m[15], m[12])]
    epi = ["if (r%d != r%d) goto 1b" % (m[0], m[6]), "sp += 20", "{pc, r15-r4} = [sp++]",
           f".size {name}, .-{name}"]
    t = lambda xs: "".join("\t" + x + "\n" for x in xs)
    return t(head) + f"{name}:\n" + t(pro) + "1:\n" + t(body) + t(epi)


VARIANTS = (("ma", 1, 1), ("ms", 1, 0), ("na", 0, 1), ("ns", 0, 0))


# The devbench's throughput rows (2026-11-27: the hand loop read 35 where the latency model said 24, and neither the
# code's bytes nor SRAM explained it): 64 independent instructions of one kind a loop of 16, round-robin over r4..r11
# (r8..r11, r13..r15 for the 4-byte ALU form), so only how often one can issue shows. bf_thr(buf, sine, iterations):
# r0 a buffer in SRAM (64 words), r1 SINE, r2 the count; r3 = 5.
def _thr_ops(kind):
    d = lambda k: 4 + k % 8
    return {"TADD": ["r%d += r3" % d(k) for k in range(64)],
            "TA4": ["r%d = r%d >>> 1" % (((8, 9, 10, 11, 13, 14, 15)[k % 7],) * 2) for k in range(64)],
            "TUX": ["r%d = uextra(r3, p:1, l:10)" % d(k) for k in range(64)],
            "TMUL": ["r%d *= r3" % d(k) for k in range(64)],
            "TLW": ["r%d = [r0+%d]" % (d(k), 4 * (k % 16)) for k in range(64)],
            "TLHF": ["r%d = h[r1+r3<<1] (s)" % d(k) for k in range(64)],
            "TLHR": ["r%d = h[r0+r3<<1] (s)" % d(k) for k in range(64)],
            "TLHX": ["r%d = h[r1+r%d<<1] (s)" % (4 + k % 4, (8, 9, 10, 11, 13, 14, 15)[k % 7]) for k in range(64)],
            "TST": ["[r0+%d] = r%d" % (4 * (k % 16), d(k)) for k in range(64)],
            "TSL": [x for k in range(32) for x in ("[r0+%d] = r%d" % (4 * (k % 8), d(k)),
                                                   "r%d = [r0+%d]" % (d(k + 4), 32 + 4 * (k % 8)))],
            "TLA": [x for k in range(32) for x in ("r%d = [r0+%d]" % (d(2 * k), 4 * (k % 16)), "r%d += r3" % d(2 * k + 1))],
            }[kind]


THR = ("TADD", "TA4", "TUX", "TMUL", "TLW", "TLHF", "TLHR", "TST", "TSL", "TLA", "TLHX")


def thr_func(kind):
    name = "bf_thr_" + kind.lower()
    head = [f'.section .text.{name},"ax",@progbits', ".p2align 1", f".globl {name}", f".type {name},@function"]
    pro = ["[--sp] = {rets, r15-r4}", "r3 = 5"] + ["r%d = r3" % r for r in (4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15)]
    if kind == "TLHX":                                       # (the indices 7 lines of the flash apart)
        pro += ["r%d = %d" % (r, 137 * (k + 1)) for k, r in enumerate((8, 9, 10, 11, 13, 14, 15))]
    epi = ["r2 += -1", "if (r2 != 0) goto 1b", "{pc, r15-r4} = [sp++]", f".size {name}, .-{name}"]
    t = lambda xs: "".join("\t" + x + "\n" for x in xs)
    return t(head) + f"{name}:\n" + t(pro) + "1:\n" + t(_thr_ops(kind)) + t(epi)


def text(unroll, m=None):
    # (2026-11-28) in RAM, out of the XIP cache's way (CPU-LEDGER.md "the cache's size"): section .app_ram.*
    out = HEAD % unroll + "".join("\n" + func("fm6_op_" + v, mo, ad, unroll, m, ".app_ram.fm6_op_" + v)
                                  for v, mo, ad in VARIANTS)
    # the devbench's copies of the same loops in SRAM (fetch from RAM against the flash cache's)
    out += "\n#if __has_include(\"../bench_cfg.h\")\n#include \"../bench_cfg.h\"\n#endif\n#if CHRYS_DEVBENCH == 2\n"
    out += "".join("\n" + func("fm6_opr_" + v, mo, ad, unroll, m, ".app_ram") for v, mo, ad in VARIANTS)
    # the packed table's loops (sine: 1024 words in SRAM, SINE[i] << 16 | (SINE[i + 1] - SINE[i]) & 0xFFFF)
    out += "".join("\n" + func("fm6_opt_" + v, mo, ad, unroll, m, None, True) for v, mo, ad in VARIANTS)
    out += "".join("\n" + thr_func(k) for k in THR)
    return out + "#endif\n"


def cost(unroll, m):
    """the model's cycles a sample of each variant, this map, assembled"""
    import subprocess, tempfile
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import pimodel
    tc = os.path.expanduser("~/.jieli/toolchain")
    with tempfile.TemporaryDirectory() as d:
        src = os.path.join(d, "t.S")
        open(src, "w").write("".join(func("fm6_op_" + v, mo, ad, unroll, m) for v, mo, ad in VARIANTS))
        subprocess.run([tc + "/pi32v2/bin/clang", "-target", "pi32v2", "-mcpu=r3", "-c", src, "-o", d + "/t.o"],
                       check=True)
        dis = subprocess.run([tc + "/common/bin/objdump", "-d", "-mcpu=r3", d + "/t.o"], capture_output=True,
                             text=True, check=True).stdout
    return [pimodel.model(pimodel.loop_of(dis, "fm6_op_" + v)) / (2 * unroll) for v, _, _ in VARIANTS]


def search(unroll, tries):
    """hill-climb over swaps of two registers (sp's r? excluded: r0..r15), from REG_MAP"""
    import random
    random.seed(int(os.environ.get('FM6_SEED', '1')))
    m = dict(REG_MAP)
    best = cost(unroll, m)
    for k in range(tries):
        a, b = random.sample(range(16), 2)
        n = dict(m)
        n[a], n[b] = m[b], m[a]
        try:
            c = cost(unroll, n)
        except Exception:                                    # (a form this numbering cannot encode)
            continue
        if sum(c) < sum(best):
            m, best = n, c
            print(k, [round(x, 1) for x in best], m, flush=True)
    return m, best


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--unroll", type=int, default=2)
    ap.add_argument("--search", type=int, default=0, help="try N swaps of two registers; print the best map")
    a = ap.parse_args()
    if a.search:
        print("from", [round(x, 1) for x in cost(a.unroll, REG_MAP)])
        search(a.unroll, a.search)
        sys.exit(0)
    open(OUT, "w").write(text(a.unroll))
    print("wrote", os.path.relpath(OUT, ROOT))
