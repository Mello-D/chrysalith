#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reads sens.py's sens.json: for a measure, which sound parameters move it, how steadily across the engines, and each engine's best few.
usage: tools/assistant/sens_report.py SENS.json MEASURE [MIN_SCORE (2)]"""
import json, re, sys
d = json.load(open(sys.argv[1])); m = sys.argv[2]; th = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0
SOUND = re.compile(r"^P_(LEVEL|ATK|DEC|SUS|REL|ED_|LD_|DETUNE|FTYPE|FCUT|FRES|FSLP|FDRV|VELF|E[0-7]$|FM\d_|OX_|EQ_|CP_|FL_|UPHASE|UBLEND|EN\d_|LF\d_(RATE|DEP|RTG|WAVE)|LRATE|LWAVE|SLDEPTH|SLRATE|PHRATE|PHFB|VINT|DRIFT)")
agg = {}
for eng, rows in d.items():
    for r in rows:
        if not SOUND.match(r["sym"]) or r["silent"]: continue
        s = r["score"][m]
        if abs(s) >= th: agg.setdefault(r["sym"], []).append((eng, s))
print("%s: parameters that move it (|score| >= %g), by engines where they do; + = more of the measure as the parameter goes up" % (m, th))
for sym, v in sorted(agg.items(), key=lambda kv: -len(kv[1]))[:16]:
    up = sum(1 for _, s in v if s > 0); print("  %-12s %2d engines (%d up, %d down)  %s" % (sym, len(v), up, len(v) - up, " ".join("%s%+.0f" % (e[:4], s) for e, s in v[:8])))
print("each engine's strongest three:")
for eng, rows in d.items():
    rs = sorted((r for r in rows if SOUND.match(r["sym"]) and not r["silent"]), key=lambda r: -abs(r["score"][m]))[:3]
    print("  %-8s %s" % (eng, "  ".join("%s %+.0f" % (r["sym"][2:], r["score"][m]) for r in rs)))
