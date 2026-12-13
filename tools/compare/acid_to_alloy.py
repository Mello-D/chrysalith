#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ACID preset -> ALLOY, by hand from eng_acid.c (2026-12-12). ACID is a saw or a 45 % square into a four-pole ladder whose cutoff is moved by a decaying filter
envelope (ENV deep, DEC long), then a high-pass and DIST. ALLOY: SAW or PULSE (width 45 %), a LADDER (CUT, RES), a DRIVE, and the cutoff moved by ENV 2 (a decay, no sustain)
through the matrix. NOT translated (the bench plays velocity 100, below the accent's 120, so these are not even scored): ACC (the accent's louder, shorter, deeper
envelope), SWP (the accent sweep capacitor), the one-pole 14 Hz high-pass.  Knobs for the unit mapping: ACD (decay index offset), ACA (envelope depth factor).
usage: acid_to_alloy.py OUTDIR "PRESET" ...     (A/B WAVs, score)      acid_to_alloy.py --all      (every preset's score)"""
import os, sys, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
import an_to_alloy as A
SLOT, TUNE = F.SLOT, F.TUNE
ENGINE = "ACID"
CD = float(os.environ.get("CD", "0")); RF = float(os.environ.get("RF", "0.8")); ACD = float(os.environ.get("ACD", "-8")); ACA = float(os.environ.get("ACA", "0.5")); SF = float(os.environ.get("SF", "0"))


def _rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import alloy_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def translate(idx, name, row, cur):
    wave, cut, res, env, dec, acc, dist, swp = row[0:8]
    L = ["par 0 %d 1" % (4096 + 501)]
    for i in A.PART:
        if i in cur: L.append("par 0 %d %d" % (i, cur[i]))
    for nm_, x in zip(("DRIVE", "CHORUS", "DELAY", "REV"), [(x - 1 if x else 0) for x in row[14:18]]):
        if x: L.append("floor 0 %s %d" % (nm_, x))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            x = xp[j + 1]; x = x - 256 if x > 127 else x
            L.append("par 0 %d %d" % (xp[j] - 1, x))
    notes = ["not translated: ACC %d, SWP %d (accent notes only)" % (acc, swp)]
    s_ = 0
    if wave == 1:   # a 45 % square: ALLOY's PULSE, WIDTH 57 (0.02 + 0.96 x / 127 = 0.45)
        L += ["par 0 %d 14" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d 127" % (SLOT(s_) + 2), "par 0 %d 57" % (SLOT(s_) + 3), "par 0 %d 0" % (SLOT(s_) + 6)]
    else:
        L += ["par 0 %d 2" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d 127" % (SLOT(s_) + 2), "par 0 %d 0" % (SLOT(s_) + 3)]
    L += ["par 0 %d 0" % TUNE(s_), "par 0 %d 0" % (TUNE(s_) + 1), "par 0 %d 1" % (TUNE(s_) + 2)]
    s_ += 1
    L += ["par 0 %d 11" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, max(0, min(127, int(cut + CD)))), "par 0 %d %d" % (SLOT(s_) + 3, max(0, min(127, int(res * RF)))), "par 0 %d 0" % (SLOT(s_) + 4), "par 0 %d %d" % (SLOT(s_) + 5, max(0, min(127, int(SF))))]
    s_ += 1
    if dist:
        L += ["par 0 %d 9" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, dist)]
        s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    # the filter envelope: ENV 2 a decay (no sustain), the time from DEC (ACID's decay index 50 + DEC x 0.6), into the cutoff
    di = int(max(0, min(127, 50 + dec * 0.6 + ACD)))
    L += ["par 0 5 0", "par 0 %d 0" % (4096 + 160), "par 0 %d 0" % (4096 + 161), "par 0 %d 0" % (4096 + 162), "par 0 %d %d" % (4096 + 163, di), "par 0 %d 0" % (4096 + 164), "par 0 %d %d" % (4096 + 165, di)]
    free = [k for k in range(4) if cur.get(49 + 3 * k, 0) == 0 and cur.get(51 + 3 * k, 0) == 0]
    if free:
        k = free[0]; L += ["par 0 %d 18" % (49 + 3 * k), "par 0 %d 2" % (50 + 3 * k), "par 0 %d %d" % (51 + 3 * k, max(-64, min(63, int(env * ACA))))]
    else: notes.append("approx: no free matrix slot for the filter envelope")
    return L, notes


def one(idx, name, row, out=None):
    nm = "ac2al_%d" % os.getpid()
    tgt, cur = F.target(ENGINE, name, nm)
    L, notes = translate(idx, name, row, cur)
    xa, _ = F.run(["wait 600", "sound 0 %s %s" % (ENGINE, name), "wait 400"] + F.notes_lines(nm), nm)
    xb = A.render_alloy(L, nm)
    sc = F.dist(tgt, F.feats(xb))
    if out:
        import re
        ra, rb = np.sqrt(np.mean(xa ** 2)) + 1e-9, np.sqrt(np.mean(xb ** 2)) + 1e-9
        g = ra / rb; pk = max(np.abs(xa).max(), np.abs(xb).max() * g); k = 30000.0 / pk if pk > 30000 else 1.0
        A.save(os.path.join(out, "AB_%s_%03d_%s.wav" % (ENGINE, idx, re.sub(r"[^A-Za-z0-9]+", "_", name))), np.concatenate([xa * k, np.zeros(int(0.8 * 44100)), xb * g * k]))
    return sc, notes, 20 * math.log10((np.sqrt(np.mean(xa ** 2)) + 1e-9) / (np.sqrt(np.mean(xb ** 2)) + 1e-9))


if __name__ == "__main__":
    R = _rows()
    if sys.argv[1] == "--all":
        res = []
        for i, (n, r) in enumerate(R):
            try: sc, notes, d = one(i, n, r)
            except Exception as ex: sc, d = 99.0, 0.0
            res.append(sc); print("%3d %-18s %5.1f  (level %+.1f dB)" % (i, n, sc, d), flush=True)
        print("median %.1f" % np.median(res))
    else:
        out = sys.argv[1]; os.makedirs(out, exist_ok=True)
        for n in sys.argv[2:]:
            i = [r[0] for r in R].index(n)
            sc, notes, d = one(i, n, R[i][1], out)
            print("%3d %-18s score %5.1f dB (level old-ALLOY %+.1f)  %s" % (i, n, sc, d, "; ".join(notes)))
