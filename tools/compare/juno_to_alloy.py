#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""JUNO preset -> ALLOY, translated by hand from eng_juno.c (2026-12-12), the way an_to_alloy.py does ANALOG's: each JUNO setting goes to the ALLOY setting
that does the same job, the part-level settings (envelope, LFO, matrix, sends, TRANS, glide, voice mode, XP pairs) are copied as they are.
usage: juno_to_alloy.py OUTDIR "PRESET" ...     (A/B WAVs, score)      juno_to_alloy.py --all      (every preset's score)
What it cannot translate (marked 'approx'): the CHORUS (the 106's I, II, I+II are the part's chorus layer's modes, set only when the engine is JUNO: ALLOY
has no way to ask for them), the HPF's bass boost (position 0), the ladder's soft clip above 16000, and the PW's LFO sign (JUNO's shape narrows the pulse, ALLOY's
widens it past half: the depths on SHAPE are negated)."""
import os, sys, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
import an_to_alloy as A
SLOT, TUNE = F.SLOT, F.TUNE
ENGINE = os.environ.get("ENGINE", "JUNO")


def rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import alloy_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def translate(idx, name, row, cur):
    e = row[0:8]; wave, pw, sub, nois, hpf, cut, res, chor = e
    notes = []
    L = ["par 0 %d 1" % (4096 + 502)]
    pulse_used = wave in (1, 2)
    for i in A.PART:
        if i in cur:
            v = cur[i]
            if pulse_used and i in (7, 15): v = -v            # ENV > SHAPE and LFO > SHAPE: JUNO's narrows the pulse, ALLOY's widens it
            if pulse_used and i in (51, 54, 57, 60) and cur.get(i - 1) == 3: v = -v      # (a matrix route to SHAPE)
            L.append("par 0 %d %d" % (i, v))
    for nm_, v in zip(("DRIVE", "CHORUS", "DELAY", "REV"), [(v - 1 if v else 0) for v in row[14:18]]):
        if v: L.append("floor 0 %s %d" % (nm_, v))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            v = xp[j + 1]; v = v - 256 if v > 127 else v
            ix = xp[j] - 1
            if pulse_used and ix in (7, 15): v = -v
            L.append("par 0 %d %d" % (ix, v))
    if chor: notes.append("approx: CHORUS %s not available outside JUNO" % ("I II I+II".split()[chor - 1] if chor < 3 else "I+II"))
    if hpf == 0: notes.append("approx: HPF 0 (bass boost) left out")
    duty = 0.5 - pw * 0.003517                                  # JUNO's pulse: saw less the saw a width on, halved: levels -d and 1-d, rms sqrt(d (1-d))
    k = 5 / 8.0 if wave == 2 else 1.0
    src = []
    if wave in (0, 2): src.append(dict(w=0.577 * k, mod=2, name="osc"))
    if wave in (1, 2): src.append(dict(w=math.sqrt(duty * (1 - duty)) * k, mod=14, name="osc", wd=duty))
    if sub: src.append(dict(w=0.5 * sub * 200 / 32768.0, mod=3, name="sub", T=-12.0))
    if nois: src.append(dict(w=0.00141 * nois, mod=13, name="noise"))
    import prophet_to_alloy as PA
    src, _mn = PA.merge_multi(src)
    wmax = max(s["w"] for s in src) or 1.0
    s_ = 0
    for s in src:
        amt = max(1, int(round(127 * s["w"] / wmax)))
        if s["mod"] == 13:
            L += ["par 0 %d 13" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, amt), "par 0 %d 0" % (SLOT(s_) + 3)]
        else:
            T = s.get("T", 0.0); o, sm, fi = A.split_semis(T)
            L += ["par 0 %d %d" % (SLOT(s_), s["mod"]), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, amt)]
            if s["mod"] == 20:
                L += ["par 0 %d %d" % (SLOT(s_) + 3, max(0, min(127, int(round((s["wd"] - 0.02) / 0.96 * 127))))), "par 0 %d %d" % (SLOT(s_) + 4, s["waves"]), "par 0 %d %d" % (SLOT(s_) + 5, s["bal"]), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            elif s["mod"] == 14:
                wd = max(s["wd"], 1 - s["wd"]) if False else s["wd"]
                L += ["par 0 %d %d" % (SLOT(s_) + 3, max(0, min(127, int(round((wd - 0.02) / 0.96 * 127))))), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            else: L += ["par 0 %d %d" % (SLOT(s_) + 3, o)]
            L += ["par 0 %d %d" % (TUNE(s_), sm), "par 0 %d %d" % (TUNE(s_) + 1, fi), "par 0 %d 1" % (TUNE(s_) + 2)]
        s_ += 1
    if hpf in (2, 3):                                           # a one-pole high-pass at 240 / 720 Hz: ALLOY's SVF high-pass at the same Hz (27 x 1.0516^i), no key following
        L += ["par 0 %d 8" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, 43 if hpf == 2 else 65), "par 0 %d 0" % (SLOT(s_) + 3),
              "par 0 %d 0" % (SLOT(s_) + 4), "par 0 %d 2" % (SLOT(s_) + 5)]
        s_ += 1
    # the 24 dB ladder: JUNO's feedback k = RES x 4.13 / 127 (ALLOY's: 3.9), keyboard tracking 8 cutoff steps a semitone (ALLOY: (KEY x 9) >> 6)
    L += ["par 0 %d 11" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, min(127, int(round(res * 4.13 / 3.9)))),
          "par 0 %d 57" % (SLOT(s_) + 4)]
    s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    return L, notes


DR_RATIO = [[1, 2, 3, 4, 5, 6], [0.5, 1, 2, 4, 8, 16], [1, 1.5, 2, 3, 4, 6], [1, 2.756, 5.404, 8.933, 13.34, 0.5], [1, 2.32, 4.25, 6.63, 9.38, 2]]


def translate_drift(idx, name, row, cur):
    """DRIFT: six sine partials (ratios by PARTS), levels r^-tilt, a fixed detune spread; the random wanders of pitch and level, BLOOM and BREATH are not translated"""
    parts, tilt, dr, spd, flick, det, bloom, breath = row[0:8]
    notes = ["approx: the wanders (DRIFT, SPEED), BLOOM and BREATH not translated (a fixed spread only)"]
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
    R = DR_RATIO[max(0, min(4, parts))]; tl = 2.6 - 2.4 * tilt / 127.0
    ws = [min(r ** -tl, 1.0) * (1 - flick / 127.0 * 0.5) for r in R]
    wmax = max(ws)
    reach = False
    for j, r in enumerate(R):
        T = 12 * math.log2(r) + (det * 20 / 127.0 * (1 if j & 1 else -1) * (j + 1) * 0.5) / 100.0
        if T > 24: T = 24.0; reach = True
        o, sm, fi = A.split_semis(T)
        amt = max(1, int(round(127 * ws[j] / wmax)))
        L += ["par 0 %d 5" % SLOT(j), "par 0 %d 0" % (SLOT(j) + 1), "par 0 %d %d" % (SLOT(j) + 2, amt), "par 0 %d %d" % (SLOT(j) + 3, o),
              "par 0 %d %d" % (TUNE(j), sm), "par 0 %d %d" % (TUNE(j) + 1, fi), "par 0 %d 0" % (TUNE(j) + 2)]
    if reach: notes.append("approx: a partial above +24 semitones (ALLOY's source reach) held at +24")
    for q in range(6, 8): L.append("par 0 %d 0" % SLOT(q))
    return L, notes


def one(idx, name, row, out=None):
    nm = "j2al_%d" % os.getpid()
    tgt, cur = F.target(ENGINE, name, nm)
    L, notes = (translate_drift if ENGINE == "DRIFT" else translate)(idx, name, row, cur)
    xa, _ = F.run(["wait 600", "sound 0 %s %s" % (ENGINE, name), "wait 400"] + F.notes_lines(nm), nm)
    xb = A.render_alloy(L, nm)
    sc = F.dist(tgt, F.feats(xb))
    if out:
        ra, rb = np.sqrt(np.mean(xa ** 2)) + 1e-9, np.sqrt(np.mean(xb ** 2)) + 1e-9
        g = ra / rb; pk = max(np.abs(xa).max(), np.abs(xb).max() * g); k = 30000.0 / pk if pk > 30000 else 1.0
        import re
        A.save(os.path.join(out, "AB_%s_%03d_%s.wav" % (ENGINE, idx, re.sub(r"[^A-Za-z0-9]+", "_", name))), np.concatenate([xa * k, np.zeros(int(0.8 * 44100)), xb * g * k]))
    return sc, notes, 20 * math.log10((np.sqrt(np.mean(xa ** 2)) + 1e-9) / (np.sqrt(np.mean(xb ** 2)) + 1e-9))


if __name__ == "__main__":
    R = rows()
    if sys.argv[1] == "--all":
        res = []
        for i, (n, r) in enumerate(R):
            try: sc = one(i, n, r)[0]
            except Exception as ex: sc = 99.0
            res.append((i, n, sc)); print("%3d %-18s %5.1f" % (i, n, sc), flush=True)
        print("median %.1f" % np.median([s for _, _, s in res]))
    else:
        out = sys.argv[1]; os.makedirs(out, exist_ok=True)
        for n in sys.argv[2:]:
            i = [r[0] for r in R].index(n)
            sc, notes, d = one(i, n, R[i][1], out)
            print("%3d %-18s score %5.1f dB (level old-ALLOY %+.1f)  %s" % (i, n, sc, d, "; ".join(notes)))
