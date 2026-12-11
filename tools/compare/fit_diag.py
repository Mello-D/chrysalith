#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where does a fit's remaining error sit? (2026-12-11) For each fitted preset in a fit_batch JSON: the score per time window (attack, body,
tail) and per frequency region (100-400 Hz, 400-1.6k, 1.6k-6k, 6k-16k), and the mean signed difference (ALLOY minus the engine, dB: positive =
ALLOY is brighter / louder there), plus each note's rms in dB for both.  usage: fit_diag.py FITS.json"""
import os, sys, json
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fit_alloy as F

REG = [(100, 400), (400, 1600), (1600, 6000), (6000, 16000)]
def diag(r):
    name = "diag_%d" % os.getpid()
    tgt, _ = F.target(r["engine"], r["preset"], name)
    L = ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300"] + F.lines_for(r["gene"], {int(k): v for k, v in r["base"].items()}) + ["wait 200"] + F.notes_lines(name)
    x, _ = F.run(L, name); got = F.feats(x)
    mid = np.sqrt(F.EDGES[:-1] * F.EDGES[1:])
    win = [[] for _ in F.WINS]; reg = [[] for _ in REG]; sg = [[] for _ in REG]; lv = [[] for _ in F.WINS]
    for ra, rb in zip(tgt, got):
        for w, (fa, fb) in enumerate(zip(ra, rb)):
            if fa is None or fb is None: continue
            ea = 10 * np.log10(np.sum(10 ** (fa / 10)) + 1e-9); eb = 10 * np.log10(np.sum(10 ** (fb / 10)) + 1e-9)
            lv[w].append(eb - ea)
            if ea < 20 and eb < 20: continue
            fb2 = fb - (eb - ea); m = (fa > fa.max() - 40) | (fb2 > fb2.max() - 40)
            win[w].append(float(np.sqrt(np.mean((fa[m] - fb2[m]) ** 2))))
            for k, (lo, hi) in enumerate(REG):
                mm = m & (mid >= lo) & (mid < hi)
                if mm.any():
                    reg[k].append(float(np.sqrt(np.mean((fa[mm] - fb2[mm]) ** 2)))); sg[k].append(float(np.mean(fb2[mm] - fa[mm])))
    f = lambda v: "%5.1f" % np.mean(v) if v else "  -  "
    print("%-8s %-16s %5.1f | win att/body/tail %s %s %s | region lo..hi rms %s %s %s %s | signed %s %s %s %s | level d %s %s %s" % (
        r["engine"], r["preset"][:16], r["score"], f(win[0]), f(win[1]), f(win[2]), *[f(v) for v in reg], *[f(v) for v in sg], *[f(v) for v in lv]), flush=True)

if __name__ == "__main__":
    for r in json.load(open(sys.argv[1])):
        if "gene" in r: diag(r)
