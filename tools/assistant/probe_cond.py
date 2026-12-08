#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the CONDITIONAL probe (2026-12-06). Some parameters work only when another is set (a pulse width needs a pulse wave, SYNC a second oscillator in the mix, a
poly-mod destination an amount ...), so probe_engine.py's average hides them. Each SCENARIO sets its conditions (par id value ...) on every preset of a sample, then sweeps one parameter
over its values and measures each against the first value: the mean change in the bands, level, sustain, and the share of presets where it is audible (assist.dist tier >= 1) / clear.
usage: probe_cond.py ENG ABS_OUTDIR [NPRESETS=12] [SCENARIO ...]"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
import review_wide as W
import probe_engine as P
# (name, [(ix, value) conditions], sweep ix, [values]); ix >= 326 is a patch setting (par id 4096 + ix)
SC = {"PROPHET": [
 ("PW A (A WAV pulse)", [(138, 4), (139, 0)], 370, [-60, -30, 0, 30, 60]),
 ("PW B (B pulse, mixed)", [(360, 4), (139, 64)], 347, [-60, -30, 0, 30, 60]),
 ("SYNC (B 12 st up, mixed)", [(139, 64), (372, 36), (359, 0)], 348, [0, 1]),
 ("SYNC (B 24 st up, mixed)", [(139, 64), (372, 48), (359, 0)], 348, [0, 1]),
 ("B FRQ (mixed, no sync)", [(139, 64), (348, 0)], 372, [12, 24, 36, 48]),
 ("PM>FREQ A (B AMT 80)", [(139, 64), (366, 80), (368, 0)], 367, [0, 1, 3]),
 ("PM>PW A (B AMT 80, A pulse)", [(138, 4), (139, 64), (366, 80), (367, 0)], 368, [0, 1, 3]),
 ("PM>FILT (FE AMT 80)", [(365, 80)], 369, [0, 1]),
 ("B AMT (PM>FREQ A)", [(139, 64), (367, 1)], 366, [0, 40, 80, 127]),
 ("FE AMT (PM>FILT)", [(369, 1)], 365, [-100, -40, 0, 40, 100]),
 ("FILT REL (amp REL 100, FE AMT 100)", [(4, 100), (365, 100), (369, 1)], 364, [0, 40, 80, 127]),
 ("DRV (E7)", [], 145, [0, 40, 80, 127])],
 "JUNO": [
 ("WAVE (saw / pulse / saw+pulse)", [], 138, [0, 1, 2]),
 ("PW (pulse wave)", [(138, 1)], 139, [0, 40, 80, 127]),
 ("SUB", [], 140, [0, 40, 80, 127]),
 ("NOISE", [], 141, [0, 40, 80, 127]),
 ("HPF (0 boost, 1 off, 2, 3)", [], 142, [1, 0, 2, 3]),
 ("RES (cut 70)", [(143, 70)], 144, [0, 40, 80, 120]),
 ("CUT", [], 143, [30, 60, 90, 127]),
 ("CHOR", [], 145, [0, 1, 2, 3]),
 ("SUS (amp)", [], 3, [0, 40, 80, 127]),
 ("DEC (amp, SUS 0)", [(3, 0)], 2, [30, 60, 90, 127])],
 "ANALOG": [
 ("PW (wave PWM, osc2 mixed)", [(138, 4), (140, 64)], 347, [-60, -30, 0, 30, 60]),
 ("SYNC (osc2 mixed, up 12)", [(140, 64), (345, 2)], 348, [0, 1]),
 ("OSC2 RANGE (mixed)", [(140, 64), (348, 0)], 345, [0, 1, 2, 3, 4]),
 ("OSC2>PW (PWM, mixed)", [(138, 4), (140, 64)], 358, [-60, -20, 0, 30, 60]),
 ("RING (mixed)", [(140, 64)], 357, [0, 40, 80, 127]),
 ("DTN (mixed)", [(140, 64)], 139, [0, 20, 60, 127]),
 ("MIX (DTN 40)", [(139, 40)], 140, [0, 40, 80, 127]),
 ("DRV (E6)", [], 144, [0, 40, 80, 127]),
 ("KTR (E7, cut 60)", [(142, 60)], 145, [0, 40, 80, 127]),
 ("OSC2>F1 (FM, mixed)", [(140, 64)], 339, [0, 30, 60, 127]),
 ("ENV>F1 (TU)", [], 338, [-60, -20, 0, 20, 60])]}
def run1(job):
    eng, row, sc, rg = job; name = row["name"]; note = 48 if row["type"] == "BASS" else 60; tag = "%s_c%d" % (eng, row["i"]); res = []
    base = None
    for n, v in enumerate(sc[3]):
        s = ["wait 600", "sound 0 %s %s" % (eng, name), "wait 300"]
        for ix, val in sc[1] + [(sc[2], v)]:
            s.append("par 0 %d %d" % (0 if ix is None else ix if ix < 326 else 4096 + ix, val))
        s += ["wait 100", "wav %s.wav" % tag, "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""]
        f = os.path.join(P.OUT, tag + ".txt"); open(f, "w").write("\n".join(s)); subprocess.run([A.HOST, f, P.OUT], check=True, stdout=subprocess.DEVNULL, cwd=P.OUT); os.remove(f)
        fn = os.path.join(P.OUT, tag + ".wav"); sh = A.shape(A.load(fn)); os.remove(fn)
        if base is None: base = sh; bd = np.array(P.desc(sh)); res.append([0.0] * 7 + [0, 0.0, 0.0]); continue
        d = np.array(P.desc(sh)) - bd; dd = A.dist(base, sh); res.append([round(float(x), 1) for x in d] + [A.tier(dd), round(dd[0], 1), round(dd[1], 1)])
    return res
def main():
    eng = sys.argv[1]; P.OUT = os.path.abspath(sys.argv[2]); os.makedirs(P.OUT, exist_ok=True); n = int(sys.argv[3]) if len(sys.argv) > 3 else 12; only = sys.argv[4:]
    rows = [r for r in W.dataset() if r["sym"] == eng and r["type"] != "INIT"]; rows = rows[::max(1, len(rows) // n)][:n]
    for sc in SC[eng]:
        if only and not any(o in sc[0] for o in only): continue
        with ThreadPoolExecutor(12) as ex: out = list(ex.map(run1, [(eng, r, sc, None) for r in rows]))
        print("\n%s  [%s]  presets %d" % (sc[0], ", ".join("%d=%d" % c for c in sc[1]), len(rows)))
        for k, v in enumerate(sc[3][1:], 1):
            a = np.array([o[k] for o in out]); m = a.mean(0)
            print("  %5d vs %5d: low%+5.1f mid%+5.1f hi%+5.1f lvl%+5.1f sus%+5.1f | audible %3d%% clear %3d%%" % (sc[3][k], sc[3][0], m[0], m[1], m[2], m[3], m[5], 100 * (a[:, 7] >= 1).mean(), 100 * (a[:, 7] >= 2).mean()), flush=True)
if __name__ == "__main__":
    main()
