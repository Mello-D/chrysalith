#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the engine probe's report (probe_engine.py). Per parameter, at 15% / 85% of its range: the mean change in dB of the low / mid / high bands, the level, the
sustain (late envelope vs the peak), the attack time in ms, the share of presets where it is audible (tier >= 1) and clear (tier 2), and the share that vanish.
usage: probe_report.py OUTDIR ENG"""
import json, sys, numpy as np
out, eng = sys.argv[1:3]
rows = [json.loads(l) for l in open("%s/probe_%s.jsonl" % (out, eng))]
NAME = {}
for r in rows: pass
print("%s: %d presets   (columns: low mid high lvl | sustain | attack ms | audible clear vanish)" % (eng, len(rows)))
ids = sorted({int(k) for r in rows for k in r["r"]})
for ix in ids:
    for fr in ("15", "85"):
        v = np.array([r["r"][str(ix)][fr] for r in rows if str(ix) in r["r"]])
        if not len(v): continue
        m = v.mean(0); print("%4d @%s  low%+5.1f mid%+5.1f hi%+5.1f lvl%+5.1f | sus%+5.1f | att%+6.0f | aud %3d%% clr %3d%% van %2d%%" % (
            ix, fr, m[0], m[1], m[2], m[3], m[5], m[6], 100 * (v[:, 7] >= 1).mean(), 100 * (v[:, 7] >= 2).mean(), 100 * v[:, 10].mean()))
