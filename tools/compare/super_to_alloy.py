#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SUPER preset -> ALLOY, by hand from eng_super.c (2026-12-12). ALLOY's SAWS and HIPASS are SUPER's own oscillator and high-pass (the same maths), so the
translation is nearly one to one: SUPER's SPREAD / SIDES / DRIFT go to SAWS's SPREAD / SIDES / DRIFT, HPF to a HIPASS at the same multiple of the note, CUT / RES
to the FILTER (the same damping law, KEY 64 = SUPER's half-semitone key follow).  The one real difference: ALLOY's SAWS holds five saws (the user's cap), SUPER seven.
usage: super_to_alloy.py OUTDIR "PRESET" ...     (A/B WAVs, score)      super_to_alloy.py --all      (every preset's score)"""
import os, sys, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
import an_to_alloy as A
SLOT, TUNE = F.SLOT, F.TUNE
ENGINE = "SUPER"
NSAWS = int(os.environ.get("NSAWS", "5"))


def rows():
    return A.rows_of("SUPER") if hasattr(A, "rows_of") else _rows()


def _rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import super_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def translate(idx, name, row, cur):
    spread, sides, hpf, drift, cut, res, form, drive = row[0:8]
    notes = ["approx: seven saws held at %d" % NSAWS]
    L = ["par 0 %d 1" % (4096 + 501)]
    for i in A.PART:
        if i in cur: L.append("par 0 %d %d" % (i, cur[i]))
    for nm_, v in zip(("DRIVE", "CHORUS", "DELAY", "REV"), [(v - 1 if v else 0) for v in row[14:18]]):
        if v: L.append("floor 0 %s %d" % (nm_, v))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            v = xp[j + 1]; v = v - 256 if v > 127 else v
            L.append("par 0 %d %d" % (xp[j] - 1, v))
    s_ = 0
    L += ["par 0 %d 1" % SLOT(0), "par 0 %d 0" % (SLOT(0) + 1), "par 0 %d 127" % (SLOT(0) + 2), "par 0 %d %d" % (SLOT(0) + 3, NSAWS), "par 0 %d %d" % (SLOT(0) + 4, spread),
          "par 0 %d %d" % (SLOT(0) + 5, sides), "par 0 %d %d" % (SLOT(0) + 6, drift), "par 0 %d 0" % TUNE(0), "par 0 %d 0" % (TUNE(0) + 1), "par 0 %d 1" % (TUNE(0) + 2)]
    s_ = 1
    if hpf:
        L += ["par 0 %d 12" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, hpf)] + ["par 0 %d 0" % (SLOT(s_) + k) for k in (3, 4, 5, 6)]
        s_ += 1
    if form == 2 and drive:
        L += ["par 0 %d 9" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, min(127, drive))]
        notes.append("approx: SUPER's soft clip in front of the filter as ALLOY's DRIVE")
        s_ += 1
    if form:
        L += ["par 0 %d 8" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, res),
              "par 0 %d 64" % (SLOT(s_) + 4), "par 0 %d 0" % (SLOT(s_) + 5), "par 0 %d 0" % (SLOT(s_) + 6)]
        s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    return L, notes


def one(idx, name, row, out=None):
    nm = "s2al_%d" % os.getpid()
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
