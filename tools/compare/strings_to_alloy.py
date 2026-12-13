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
ENGINE = "STRINGS"
NSAWS = int(os.environ.get("NSAWS", "5"))
ENS_MODULE = int(os.environ.get("ENS", "1"))   # 1: the ENS module (ALLOY module 22), 0: static spread and drift on SAWS


def rows():
    return A.rows_of("SUPER") if hasattr(A, "rows_of") else _rows()


def _rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import alloy_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def translate(idx, name, row, cur):
    g16, g8, g4, ens, cut, rate, shp, res = row[0:8]
    notes = ["approx: the ensemble's LFO-moved taps as a static spread and drift"]
    if shp: notes.append("approx: SHP %d (towards a square) not translated" % shp)
    L = ["par 0 %d 1" % (4096 + 502)]
    for i in A.PART:
        if i in cur: L.append("par 0 %d %d" % (i, cur[i]))
    for nm_, v in zip(("DRIVE", "CHORUS", "DELAY", "REV"), [(v - 1 if v else 0) for v in row[14:18]]):
        if v: L.append("floor 0 %s %d" % (nm_, v))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            v = xp[j + 1]; v = v - 256 if v > 127 else v
            L.append("par 0 %d %d" % (xp[j] - 1, v))
    regs = [(g16, -12), (g8, 0), (g4, 12)]
    gm = max(g for g, _ in regs) or 1
    s_ = 0
    spread = int(round(ens * 0.7)); drift = int(round(ens * 0.5))
    for g, semi in regs:
        if not g: continue
        if ENS_MODULE:   # ALLOY's ENS (module 22): three saws, two LFOs 120 degrees apart; S1 DEPTH, S2 RATE, S3 COLOR (the square blend), S4 OCT
            L += ["par 0 %d 22" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, max(1, int(round(127.0 * g / gm)))), "par 0 %d %d" % (SLOT(s_) + 3, ens),
                  "par 0 %d %d" % (SLOT(s_) + 4, rate), "par 0 %d %d" % (SLOT(s_) + 5, shp), "par 0 %d 0" % (SLOT(s_) + 6),
                  "par 0 %d %d" % (TUNE(s_), semi), "par 0 %d 0" % (TUNE(s_) + 1), "par 0 %d 1" % (TUNE(s_) + 2)]
            s_ += 1
            continue
        L += ["par 0 %d 1" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, max(1, int(round(127.0 * g / gm)))), "par 0 %d 3" % (SLOT(s_) + 3),
              "par 0 %d %d" % (SLOT(s_) + 4, spread), "par 0 %d 64" % (SLOT(s_) + 5), "par 0 %d %d" % (SLOT(s_) + 6, drift),
              "par 0 %d %d" % (TUNE(s_), semi), "par 0 %d 0" % (TUNE(s_) + 1), "par 0 %d 1" % (TUNE(s_) + 2)]
        s_ += 1
    L += ["par 0 %d 8" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, A.damping_to_res(res)),
          "par 0 %d 57" % (SLOT(s_) + 4), "par 0 %d 0" % (SLOT(s_) + 5), "par 0 %d 0" % (SLOT(s_) + 6)]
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
