#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: reads OUTDIR/coverage.jsonl (coverage.py). Per word: the share of presets where +10 / -10 is audible (tier 2 clear, 1 marginal, 0 none),
where the level moves more than 6 dB, where the note's body vanishes; then per engine the words that do least; and the worst presets.
usage: tools/assistant/coverage_report.py OUTDIR [WORD|ENGINE]"""
import json, os, sys, collections
out = sys.argv[1]; R = [json.loads(l) for l in open(os.path.join(out, "coverage.jsonl"))]; sel = sys.argv[2] if len(sys.argv) > 2 else None
n = len(R); words = list(R[0]["w"])
print("%d presets" % n)
print("%-8s  +10 clear marg none | -10 clear marg none | loud>6dB  vanish" % "word")
stat = {}
for w in words:
    c = {q: [0, 0, 0] for q in ("10", "-10")}; loud = van = 0
    for r in R:
        for q in ("10", "-10"):
            v = r["w"][w][q]; c[q][2 - v[0]] += 1; loud += abs(v[3]) > 6; van += v[4]
    stat[w] = (c, loud, van)
    print("%-8s  %5d %4d %4d | %5d %4d %4d | %6d %6d" % (w, *c["10"], *c["-10"], loud, van))
print("\nper engine: share of (word, +-10) pairs that are NOT audible (tier 0), the three weakest words")
E = collections.defaultdict(list)
for r in R: E[r["sym"]].append(r)
for sym, rows in sorted(E.items()):
    miss = {w: sum((r["w"][w]["10"][0] == 0) + (r["w"][w]["-10"][0] == 0) for r in rows) / (2 * len(rows)) for w in words}
    tot = sum(miss.values()) / len(words); worst = sorted(miss.items(), key=lambda x: -x[1])[:3]
    print("%-8s %4d presets  %3.0f%% silent   worst: %s" % (sym, len(rows), 100 * tot, ", ".join("%s %.0f%%" % (w, 100 * m) for w, m in worst)))
if sel and sel in words:
    print("\n%s: presets where +10 is inaudible" % sel)
    for r in R:
        if r["w"][sel]["10"][0] == 0: print("  %-8s %-20s %-8s D=%s" % (r["sym"], r["name"], r["type"], r["w"][sel]["10"][1:3]))
print("\nlevel / vanish outliers (|level| > 12 dB or body gone), most first")
bad = []
for r in R:
    for w in words:
        for q in ("10", "-10"):
            v = r["w"][w][q]
            if abs(v[3]) > 12 or v[4]: bad.append((abs(v[3]), r["sym"], r["name"], w, q, v[3], v[4]))
bad.sort(reverse=True); print(len(bad), "cases")
for b in bad[:25]: print("  %-8s %-20s %-8s %4s  %+.0f dB  vanish=%d" % b[1:4] + ("" if True else ""), "" ) if False else print("  %-8s %-20s %-8s %4s  %+.0f dB  vanish=%d" % (b[1], b[2], b[3], b[4], b[5], b[6]))
