#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""VPS preset -> ALLOY's VPS module (2026-12-12). eng_vps.c's oscillator (a sine read through a phase bent at (D, V), floor(V) and floor(V)+1 crossed) is ALLOY module 21:
S1 D, S2 V, S3 V ENV, S4 OCT. OSC2 is a second VPS slot (D mirrored, tuned up by DTN), SUB a SINE an octave down, CUT / RES a FILTER after them.
usage: vps_to_alloy.py OUTDIR "PRESET" ...     (A/B WAVs, score)      vps_to_alloy.py --all      (every preset's score)"""
import os, sys, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
import an_to_alloy as A
SLOT, TUNE = F.SLOT, F.TUNE
ENGINE = "VPS"


def _rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import super_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def translate(idx, name, row, cur):
    d, v, venv, osc2, cut, res, dtn, sub = row[0:8]
    venv = venv - 256 if venv > 127 else venv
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
    srcs = [(21, 127, d, v, venv, 0, 0)]
    if osc2:
        cents = int(round(dtn * 0.79)); semi, fine = (0, cents) if cents <= 50 else (1, cents - 100)
        srcs.append((21, max(1, osc2), 127 - d, v, venv, semi, fine))
    if sub:
        srcs.append((5, max(1, sub), -1, 0, 0, 0, 0))
    s_ = 0
    for mod, amt, a, b, c, semi, fine in srcs:
        L += ["par 0 %d %d" % (SLOT(s_), mod), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, amt)]
        if mod == 21:
            L += ["par 0 %d %d" % (SLOT(s_) + 3, a), "par 0 %d %d" % (SLOT(s_) + 4, b), "par 0 %d %d" % (SLOT(s_) + 5, c), "par 0 %d 0" % (SLOT(s_) + 6)]
        else:
            L += ["par 0 %d %d" % (SLOT(s_) + 3, a), "par 0 %d 0" % (SLOT(s_) + 4), "par 0 %d 0" % (SLOT(s_) + 5), "par 0 %d 0" % (SLOT(s_) + 6)]
        L += ["par 0 %d %d" % (TUNE(s_), semi), "par 0 %d %d" % (TUNE(s_) + 1, fine), "par 0 %d 1" % (TUNE(s_) + 2)]
        s_ += 1
    L += ["par 0 %d 8" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, A.damping_to_res(res)),
          "par 0 %d 57" % (SLOT(s_) + 4), "par 0 %d 0" % (SLOT(s_) + 5), "par 0 %d 0" % (SLOT(s_) + 6)]
    s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    return L, []


def one(idx, name, row, out=None):
    nm = "v2al_%d" % os.getpid()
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
            print("%3d %-18s score %5.1f dB (level old-ALLOY %+.1f)" % (i, n, sc, d))
