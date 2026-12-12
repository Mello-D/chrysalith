#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PROPHET preset -> ALLOY, translated by hand from eng_prophet.c (2026-12-12), the way an_to_alloy.py and juno_to_alloy.py do ANALOG and JUNO: each PROPHET setting
goes to the ALLOY setting that does the same job, the part-level settings (envelope, LFO, matrix, sends, TRANS, glide, voice mode, XP pairs) are copied as they are.
usage: prophet_to_alloy.py OUTDIR "PRESET" ...     (A/B WAVs, score)      prophet_to_alloy.py --all      (every preset's score)
Settings: OSC A and B are each the mean of up to three waves (SAW, TRI, PULSE) = one ALLOY source a wave, weighted by the wave's rms; MIX, NOISE, DRV, CUT, RES (the ladder's
feedback by the FMINI law), KTR (the key tracking and the cutoff the Prophet has at note 60), the filter's own envelope (ENV 2 > cutoff) and the poly mod's filter
envelope > pitch (the matrix's pitch route) are carried over.
What it cannot translate (marked 'approx'): hard SYNC with the slave below the master (ALLOY's SYNC is a ratio 1 .. 8 above the note), the sync sweep (set at half the
peak), B's FIXED and LOW modes, the poly mod's PW and cutoff from OSC B, the poly mod's pitch on one oscillator only (the matrix's pitch moves every source), a pitch
sweep over 11.8 semitones (the matrix's reach), the ladder's passband gain, the soft knee above 16000."""
import os, sys, math, re
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
import an_to_alloy as A
SLOT, TUNE = F.SLOT, F.TUNE
ENGINE = "PROPHET"
RMS = {1: 0.577, 2: 0.577}                               # saw, triangle: the plain rms; the pulse's is sqrt(d (1 - d))


def rows():
    sys.path.insert(0, os.path.join(F.ROOT, "tools"))
    import super_presets as S
    for s, rs in S.decode(os.path.join(F.ROOT, "app/yh/preset_pack.h")):
        if s == ENGINE: return [(r[0].decode(), list(r[1])) for r in rs]


def xtable():
    src = open(os.path.join(F.ROOT, "app/yh/prophet_data.h")).read()
    out = []
    for m in re.finditer(r"\{([-\d, ]+)\},\s*/\* (.*?) \*/", src):
        out.append(([int(v) for v in m.group(1).split(",")], m.group(2)))
    return out


def fmini_k():
    src = open(os.path.join(F.ROOT, "app/yh/eng_fmini_filter.h")).read()
    body = re.search(r"FMINI_K\[128\] = \{(.*?)\};", src, re.S).group(1)
    return [int(v) for v in re.findall(r"\d+", re.sub(r"/\*.*?\*/", "", body))]


def merge_multi(src, enable=None):
    """fold the saw / triangle / pulse sources that share a pitch (same name and T) into one MULTI (module 20): the level is the separate sources' summed power, the width the pulse's"""
    import numpy as np
    if enable is None: enable = os.environ.get("MULTI", "1") != "0"
    if not enable: return src, []
    out, groups, notes = [], {}, []
    for s in src:
        if s["mod"] in (2, 4, 14): groups.setdefault((s.get("name"), s.get("T", 0.0)), []).append(s)
    done = set()
    u = np.arange(2048) / 2048.0
    for s in src:
        k = (s.get("name"), s.get("T", 0.0))
        if s["mod"] not in (2, 4, 14) or len(groups[k]) < 2: out.append(s); continue
        if k in done: continue
        done.add(k); g = groups[k]
        x = np.zeros_like(u); m = 0; wd = 0.5
        for q in g:
            if q["mod"] == 2: x += q["w"] * (2 * u - 1); m |= 1
            elif q["mod"] == 4: x += q["w"] * np.where(u < .5, 4 * u - 1, 3 - 4 * u); m |= 2
            else:
                d = q["wd"]; wd = d; m |= 4
                x += q["w"] * np.where(u < 1 - d, -d, 1 - d) * (1.0 / max(d, 1 - d))
        w = float(np.sqrt(np.mean(x * x))) / 0.57735
        wv = {q["mod"]: q["w"] for q in g}                                       # S3 BALANCE: the second wave (the pulse, else the triangle) against the first (the saw, else the triangle)
        if 2 in wv and 14 in wv: w1, w2 = wv[2], wv[14]
        elif 2 in wv: w1, w2 = wv[2], wv[4]
        else: w1, w2 = wv[4], wv[14]
        r = w2 / w1 if w1 > 0 else 1.0
        bal = int(round(63 * (1 - r))) if r < 1 else -int(round(63 * (1 - 1 / r)))
        out.append(dict(w=w, mod=20, T=k[1], name=k[0], wd=wd, waves=m - 1, bal=max(-63, min(63, bal))))
        notes.append("MULTI %s" % "+".join(n for b, n in ((1, "saw"), (2, "tri"), (4, "pulse")) if m & b))
    return out, notes


KT = None


def translate(idx, name, row, cur, X):
    global KT
    if KT is None: KT = fmini_k()
    af, bf, bw, bm, sync, pdf, pdp, pdc, fa, fd, fs, fr, pmb, pwb, pwa, pmf = X[0:16]
    wa, mix, nois, cut, res, ktr, det, drv = row[0:8]
    fenv = row[12] if row[12] < 128 else row[12] - 256
    model = cur.get(122, 2)
    notes = []
    L = ["par 0 %d 1" % (4096 + 501)]
    for i in A.PART:
        if i in cur: L.append("par 0 %d %d" % (i, cur[i]))
    for nm_, v in zip(("DRIVE", "CHORUS", "DELAY", "REV"), [(v - 1 if v else 0) for v in row[14:18]]):
        if v: L.append("floor 0 %s %d" % (nm_, v))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            v = xp[j + 1]; v = v - 256 if v > 127 else v
            if xp[j] - 1 != 122: L.append("par 0 %d %d" % (xp[j] - 1, v))
    m2 = mix / 127.0
    wb = bw & 7 if bw & 7 else 2                         # B's wave 0 is the triangle

    def waves(w, pwv, wt):                                # -> source dicts, each the wave's weight in the mean
        bits = [b for b in (1, 2, 4) if w & b]
        n = len(bits); out = []
        for b in bits:
            d = max(0.02, min(0.98, 0.5 + pwv / 128.0))
            rms = math.sqrt(d * (1 - d)) if b == 4 else 0.577
            out.append(dict(w=wt * rms / n, mod={1: 2, 2: 4, 4: 14}[b], wd=d))
        return out

    tA = float(af - 24)
    tB = float(bf - 24) + det / 100.0 if bm == 0 else (float(bf - 24) + det / 100.0 if bm == 1 else -24.0)
    if bm == 1: notes.append("approx: OSC B FIXED played at the key")
    if bm == 2: notes.append("approx: OSC B LOW played two octaves down")
    src = []
    synced = bool(sync) and bm != 2 and wa != 0
    A_src = waves(wa, pwa, 1.0 - m2)
    if synced:
        rt = 2.0 ** ((af - bf) / 12.0)
        if pdf & 1 and pmf: rt *= 2.0 ** (pmf * 0.47 * 0.5 / 12.0); notes.append("approx: sync sweep set at half the peak")
        if rt < 1: notes.append("approx: SYNC with the slave below the master (ratio %.2f held at 1)" % rt)
        if rt > 8: notes.append("approx: SYNC ratio %.1f held at 8" % rt)
        rt = max(1.0, min(8.0, rt))
        wsum = sum(s["w"] for s in A_src)
        if wa != 1: notes.append("approx: the synced oscillator A is a saw")
        src.append(dict(w=wsum, mod=15, T=tB, S1=int(round((rt - 1) / 7.0 * 127)), name="sync"))
    else:
        for s in A_src: s.update(T=tA, name="A")
        src += A_src
    mod_src = None
    if m2 > 0 or pmb:
        B_src = waves(wb, pwb, m2)
        for s in B_src: s.update(T=tB, name="B")
        if pmb and pdf & 1 and not synced:
            mod_src = dict(B_src[0]); mod_src.update(w=0, name="Bmod", fm=True)
            notes.append("approx: OSC B > FREQ A as ALLOY's FM join (its depth by hand)")
        if m2 > 0: src += B_src
        elif pmb and not (pdf & 1): notes.append("approx: OSC B poly mod to PW / cutoff only not translated")
    if pmb and (pdp or pdc): notes.append("approx: OSC B > PW / cutoff not translated")
    if pdp & 3 and pmf: notes.append("approx: filter envelope > PW not translated")
    if nois: src.append(dict(w=0.00176 * nois, mod=13, name="noise", T=0.0))
    # the budget: eight slots; a modulator, the sources, the drive, the filter
    fixed = (1 if drv else 0) + 1 + (1 if mod_src else 0)
    if len(src) + fixed > 8:
        src.sort(key=lambda s: -s["w"]); drop = src[8 - fixed:]; src = src[:8 - fixed]
        notes.append("approx: %d weak source(s) dropped for the slot budget" % len(drop))
    src, _mn = merge_multi(src)
    if not src and not mod_src: src.append(dict(w=1.0, mod=2, name="A", T=0.0, wd=0.5))
    wmax = max([s["w"] for s in src] or [1.0]) or 1.0
    s_ = 0
    seq = ([mod_src] if mod_src else []) + src
    for s in seq:
        if s.get("fm"):
            amt = max(1, min(127, int(round(pmb * float(os.environ.get("PMK", "0.8"))))))
        else: amt = max(1, int(round(127 * s["w"] / wmax)))
        rt_ = 4 if s.get("fm") else 0
        if s["mod"] == 13:
            L += ["par 0 %d 13" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, amt), "par 0 %d 0" % (SLOT(s_) + 3)]
        else:
            o, sm, fi = A.split_semis(s["T"])
            L += ["par 0 %d %d" % (SLOT(s_), s["mod"]), "par 0 %d %d" % (SLOT(s_) + 1, rt_), "par 0 %d %d" % (SLOT(s_) + 2, amt)]
            if s["mod"] == 14:
                L += ["par 0 %d %d" % (SLOT(s_) + 3, max(0, min(127, int(round((s["wd"] - 0.02) / 0.96 * 127))))), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            elif s["mod"] == 20:
                L += ["par 0 %d %d" % (SLOT(s_) + 3, max(0, min(127, int(round((s["wd"] - 0.02) / 0.96 * 127))))), "par 0 %d %d" % (SLOT(s_) + 4, s["waves"]), "par 0 %d %d" % (SLOT(s_) + 5, s["bal"]), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            elif s["mod"] == 15:
                L += ["par 0 %d %d" % (SLOT(s_) + 3, s["S1"]), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            else: L += ["par 0 %d %d" % (SLOT(s_) + 3, o)]
            L += ["par 0 %d %d" % (TUNE(s_), sm), "par 0 %d %d" % (TUNE(s_) + 1, fi), "par 0 %d 1" % (TUNE(s_) + 2)]
        s_ += 1
    if drv:
        L += ["par 0 %d 9" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, drv)]; s_ += 1
    kq = ktr * 512 // 127
    slope = (kq >> 4) * 150 / 256.0                          # cutoff units (1/256 of a step) per 1/16 semitone
    keyv = min(127, int(math.ceil(slope * 64 / 9.0 - 1e-9)))
    cutv = int(max(0, min(127, round(cut + (kq >> 4) * (960 - 576) * 150 / 256.0 / 256.0))))
    if model == 2:
        k = KT[max(0, min(127, res))] * 22453 / 16384.0 / 4096.0
        L += ["par 0 %d 11" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cutv), "par 0 %d %d" % (SLOT(s_) + 3, min(127, int(round(k * 127 / 3.9)))),
              "par 0 %d %d" % (SLOT(s_) + 4, keyv)]
    else:
        mode = {6: 3, 7: 1, 8: 2}.get(model, 0)
        if model not in (1, 6, 7, 8): notes.append("approx: filter model %d as a plain SVF low-pass" % model)
        L += ["par 0 %d 8" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, cutv), "par 0 %d %d" % (SLOT(s_) + 3, A.damping_to_res(res)),
              "par 0 %d %d" % (SLOT(s_) + 4, keyv), "par 0 %d %d" % (SLOT(s_) + 5, mode)]
    s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    # the filter's own envelope: ENV 2 > cutoff in place of the amplitude envelope's ENV > FILTER; the poly mod's envelope > pitch (the whole part's)
    cam = max(-63, min(63, fenv + (pmf if pdc and pdf == 0 else 0)))
    L += ["par 0 5 0", "par 0 %d %d" % (4096 + 161, fa), "par 0 %d %d" % (4096 + 163, fd), "par 0 %d %d" % (4096 + 164, fs), "par 0 %d %d" % (4096 + 165, fr),
          "par 0 %d 0" % (4096 + 160), "par 0 %d 0" % (4096 + 162)]
    free = [k for k in range(4) if cur.get(49 + 3 * k, 0) == 0 and cur.get(51 + 3 * k, 0) == 0]
    if cam and free:
        k = free.pop(0); L += ["par 0 %d 18" % (49 + 3 * k), "par 0 %d 2" % (50 + 3 * k), "par 0 %d %d" % (51 + 3 * k, cam)]
    elif cam: notes.append("approx: no free matrix slot for the filter envelope")
    if pdf & 3 and pmf and not synced:
        amt = max(-63, min(63, int(round(pmf * 2.5))))
        if abs(pmf * 2.5) > 63: notes.append("approx: pitch sweep clipped to the matrix's reach (11.8 semitones)")
        if (pdf & 3) != 3 and m2 > 0: notes.append("approx: envelope > pitch of one oscillator moves both")
        if free:
            k = free.pop(0); L += ["par 0 %d 18" % (49 + 3 * k), "par 0 %d 1" % (50 + 3 * k), "par 0 %d %d" % (51 + 3 * k, amt)]
        else: notes.append("approx: no free matrix slot for the pitch sweep")
    return L, notes


def one(idx, name, row, X, out=None):
    nm = "pr2al_%d" % os.getpid()
    tgt, cur = F.target(ENGINE, name, nm)
    L, notes = translate(idx, name, row, cur, X)
    xa, _ = F.run(["wait 600", "sound 0 %s %s" % (ENGINE, name), "wait 400"] + F.notes_lines(nm), nm)
    xb = A.render_alloy(L, nm)
    sc = F.dist(tgt, F.feats(xb))
    ra, rb = np.sqrt(np.mean(xa ** 2)) + 1e-9, np.sqrt(np.mean(xb ** 2)) + 1e-9
    if out:
        g = ra / rb; pk = max(np.abs(xa).max(), np.abs(xb).max() * g); k = 30000.0 / pk if pk > 30000 else 1.0
        A.save(os.path.join(out, "AB_PROPHET_%03d_%s.wav" % (idx, re.sub(r"[^A-Za-z0-9]+", "_", name))), np.concatenate([xa * k, np.zeros(int(0.8 * 44100)), xb * g * k]))
    return sc, notes, 20 * math.log10(ra / rb)


if __name__ == "__main__":
    R = rows(); XT = xtable()
    assert len(R) == len(XT), (len(R), len(XT))
    assert all(R[i][0] == XT[i][1] for i in range(len(R))), "preset order differs from prophet_data.h"
    if sys.argv[1] == "--all":
        res = []
        for i, (n, r) in enumerate(R):
            try: sc = one(i, n, r, XT[i][0])[0]
            except Exception as ex: sc = 99.0; print("fail", n, ex, file=sys.stderr)
            res.append((i, n, sc)); print("%3d %-18s %5.1f" % (i, n, sc), flush=True)
        print("median %.1f" % np.median([s for _, _, s in res]))
    else:
        out = sys.argv[1]; os.makedirs(out, exist_ok=True)
        for n in sys.argv[2:]:
            i = [r[0] for r in R].index(n)
            sc, notes, d = one(i, n, R[i][1], XT[i][0], out)
            print("%3d %-18s score %5.1f dB (level old-ALLOY %+.1f)  %s" % (i, n, sc, d, "; ".join(notes)))
