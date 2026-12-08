#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An in-order timing model of the FM-1's pi32v2 loops, from the disassembly (CPU-LEDGER.md, "Where the device's FM6
cycles go"). Each instruction issues a cycle after the one before, or later when an operand is not ready; latencies
from the device's FM6 devbench (2026-11-26): a load from SRAM 5, a 16-bit load from the flash 4, a 32-bit multiply 3,
a 64-bit one 4, a read-modify-write store 5, the loop's taken branch 6. And how long each kind holds the core (the
devbench's throughput rows, 2026-11-27: 64 independent instructions of a kind): a load or store in SRAM 2, a multiply
2, the rest 1 (a 16-bit flash load too, scattered or not: TLHX), whatever the encoding's size (the code's fetch is not
a limit: an earlier guess, P["fetch"], off by default). Fits the one-sample-a-loop C rows within ~2 cycles; dense
interleaved code (fm6_op_pi32.S's loops) reads ~2-6 a sample MORE than it says, for a cause four devbenches did not
pin down (CPU-LEDGER.md, "FM6's operator loop by hand"): treat a gain it predicts from interleaving as an upper bound. Paired instructions (objdump's indented second half) issue together. A loop is the function's first backward
branch: for fm6_op_run, its modulated added loop.
    tools/bench/pimodel.py app/build/chrysalith.dis fm6_op_run [FUNC...]   cycles an iteration, instructions
    tools/bench/pimodel.py --loops app/build/chrysalith.dis FUNC...  every innermost loop of each: its offset, instructions,
        forward branches inside (the model takes each, so it over-counts a body with any), calls, cycles, and waits
        (cycles beyond one an issue slot: what interleaving two iterations could hide)"""
import re, sys

P = dict(ld=5, ldh_flash=4, mul=3, mul64=4, rmw=5, br=6, alu=1, fetch=0, ahead=2,
         occ=dict(ld=2, ldh=1, st=2, mul=2, mul64=2))   # (occ: the cycles each kind holds the issue)
REG = re.compile(r"\br(\d+)\b")


def regs(s):
    out = set()
    for m in re.finditer(r"\br(\d+)_r(\d+)\b", s):
        out |= {int(m.group(1)), int(m.group(2))}
    s2 = re.sub(r"\br\d+_r\d+\b", "", s)
    out |= {int(x) for x in REG.findall(s2)}
    return out


def parse(text):
    """(dests, srcs, kind, paired)"""
    paired = text.startswith(" ")
    t = text.strip()
    if t.startswith("if (") and ") {" in t:                 # a predicated block's head: no branch
        return set(), regs(t[3:t.index(") {")]), "alu", paired
    if t.startswith("if ("):
        return set(), regs(t[3:t.index(") goto")]), "br", paired
    t = t.split("<")[0].split("#")[0].strip()
    if t.startswith("goto"):
        return set(), set(), "br", paired
    m = re.match(r"(.*?)\s*([+\-*&|^]|<<|>>>|>>)?=\s(.*)$", t)
    if not m:
        return set(), regs(t), "alu", paired
    lhs, op, rhs = m.group(1), m.group(2), m.group(3)
    srcs = regs(rhs)
    dests = set()
    kind = "alu"
    if "[" in lhs:                                         # a store (or read-modify-write)
        srcs |= regs(lhs)
        kind = "rmw" if op else "st"
    else:
        dests = regs(lhs)
        if op:
            srcs |= dests
        if re.search(r"(^|[\s=])[hbd]?\[", rhs) or rhs.startswith("[") or lhs.startswith("{"):
            kind = "ldh" if rhs.startswith("h[") else "ld"
            pm = re.search(r"\+\+r(\d+)=", rhs)
            if pm:
                dests.add(int(pm.group(1)))
        elif "*" in rhs or op == "*":
            kind = "mul64" if "_" in lhs else "mul"
    return dests, srcs, kind, paired


def lat(kind):
    return {"ld": P["ld"], "ldh": P["ldh_flash"], "mul": P["mul"], "mul64": P["mul64"]}.get(kind, 1)


def model(body, n=32):
    """cycles an iteration; body: parse()'s tuples, each with its bytes (none: no fetch limit)"""
    ready, t, fetch, issued = {}, 0, 0.0, []
    for it in range(n):
        for d, s, k, paired, *nb in body:
            if nb and nb[0] and P["fetch"]:                  # its bytes fetched, ~2 instructions ahead of issue
                fetch = max(fetch, issued[-P["ahead"]] if len(issued) >= P["ahead"] else 0) + nb[0] / P["fetch"]
            at = max([t + 1, -int(-fetch // 1)] + [ready.get(r, 0) for r in s])
            if paired:
                at = max([t, -int(-fetch // 1)] + [ready.get(r, 0) for r in s])
            if k == "rmw":
                t = at + P["rmw"] - 1
            elif k == "br":
                t = at + P["br"] - 1
                fetch = t                                    # (refetched from the target)
            else:
                t = at + P["occ"].get(k, 1) - 1
            for r in d:
                ready[r] = at + lat(k)
            issued.append(at)
    return t / n


def func_lines(dis, fn):
    lines, on = [], False
    for ln in dis.splitlines():
        if ln.strip() == fn + ":":
            on = True
            continue
        if on and re.match(r"^[A-Za-z_][\w.]*:$", ln.strip()):
            break
        if on:
            m = re.match(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(.*)$", ln)
            if m:
                lines.append((int(m.group(1), 16), m.group(3), len(m.group(2).split())))
    return lines


def loops(dis, fn):
    """[(offset, body text lines)] for each innermost loop (a backward branch with none inside it)."""
    lines = func_lines(dis, fn)
    if not lines:
        return []
    base, spans = lines[0][0], []
    for a, txt, _ in lines:
        m = re.search(r"goto -\d+ <[^:]*: ([0-9a-f]+) >", txt)
        if m:
            spans.append((int(m.group(1), 16), a))
    inner = [s for s in spans if not any(o != s and s[0] <= o[0] and o[1] <= s[1] for o in spans)]
    return [(t - base, [(x, nb) for b, x, nb in lines if t <= b <= a]) for t, a in inner]


def loop_report(dis, fn):
    out = []
    for off, txt in loops(dis, fn):
        body = [parse(x) + (nb,) for x, nb in txt]
        txt = [x for x, _ in txt]
        fwd = sum(1 for x in txt[:-1] if "goto" in x and "call" not in x)
        calls = sorted({m.group(1) for x in txt for m in [re.search(r"call -?\d+ <([^:+ ]+)", x)] if m})
        cyc = model(body)
        slots = sum(1 for b in body if not b[3])
        out.append((fn, off, len(body), fwd, calls, cyc, cyc - slots))
    return out


def loop_of(dis, fn):
    """the first backward branch's loop: parse()'s tuples with each one's bytes"""
    lines = func_lines(dis, fn)
    for a, txt, _ in lines:
        m = re.search(r"goto -\d+ <[^:]*: ([0-9a-f]+) >", txt)
        if m:
            tgt = int(m.group(1), 16)
            return [parse(x) + (nb,) for b, x, nb in lines if tgt <= b <= a]
    return []


if __name__ == "__main__":
    if sys.argv[1] == "--loops":
        dis = open(sys.argv[2]).read()
        print(f"{'function':16s} {'offset':>7s} {'insns':>5s} {'fwd':>3s} {'cycles':>6s} {'waits':>5s}  calls")
        for fn in sys.argv[3:]:
            for f, off, n, fwd, calls, cyc, w in loop_report(dis, fn):
                print(f"{f:16s} {off:#7x} {n:5d} {fwd:3d} {cyc:6.1f} {w:5.1f}  {' '.join(calls)}")
        sys.exit(0)
    dis = open(sys.argv[1]).read()
    for fn in sys.argv[2:]:
        body = loop_of(dis, fn)
        print(f"{fn:12s} {len(body):3d} insns  model {model(body):5.1f}")
