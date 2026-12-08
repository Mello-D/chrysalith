#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each feature's cost alone (2026-12-04): the S2D scene (the four power-on tracks, 16ths on each, release 100 on the pitched
three), one feature set on the three pitched tracks (or the drums, part 3) at a time, level 1, the least of the runs; ticks a sample.
    tools/bench/featcost.py [RUNS]       needs bench.py's level 1 build (run bench.py once, or without --no-build here)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench as B
import testsong3 as T

P = 4096
CUT = [(113, 100)]                                   # P_FCUT 100: the filter on (127 = open: the filter returns early)
CFG = [("BASE", []), ("CUT100", CUT), ("CUT+24dB", CUT + T.F24), ("CUT+DRIVE", CUT + [(298, 60)]), ("CUT+24+DRIVE", CUT + T.F24D), ("EQ", T.EQ_ALL), ("COMP", T.COMP_ALL), ("FLANGER", T.FLANGE_ALL), ("SLOPE24", T.F24), ("SLOPE24+DRIVE", T.F24D),
       ("OSC+", T.OSC_SAW), ("UNI4", T.UNI4), ("MOD5", T.ALLM)]
runs = int(sys.argv[1]) if len(sys.argv) > 1 else 3
exe = os.path.join(B.OUT, "app1", "build/host/chrysalith_host")
if not os.path.exists(exe):
    exe = B.build(1)
os.makedirs(os.path.join(B.OUT, "scenes"), exist_ok=True)
rows = []
for where, tracks in (("pitched x3", (0, 1, 2)), ("drums", (3,))):
    for name, items in CFG:
        if where == "drums" and name not in ("BASE", "EQ", "COMP", "FLANGER", "CUT100"):
            continue
        s = ["# featcost %s %s" % (where, name)] + B.dense_tracks()
        s += ["epar %d %d 100" % (t, P + 4) for t in (0, 1, 2)]
        s += ["epar %d %d %d" % (t, P + i, v) for t in tracks for i, v in items]
        s += ["wait 100", "tap PLAY", "wait 1500", "bench start", "wait %d" % (8 * B.BAR), "bench stop FC"]
        path = os.path.join(B.OUT, "scenes", "featcost.txt")
        open(path, "w").write("\n".join(s) + "\n")
        best = None
        for _ in range(runs):
            r = B.corrected(B.run(exe, path, 2)[0])
            t = (r["wall"][0], r["core"][0] + r["core"][1])
            best = t if best is None else (min(best[0], t[0]), min(best[1], t[1]))
        rows.append((where, name, best))
base = {}
for where, name, (w, a) in rows:
    if name == "BASE":
        base[where] = (w, a)
    print("%-11s %-14s WALL %6.1f  (%+6.1f)   both cores %6.1f  (%+6.1f)" % (where, name, w, w - base[where][0], a, a - base[where][1]))
