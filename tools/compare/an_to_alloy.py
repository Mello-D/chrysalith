#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ANALOG preset -> ALLOY, translated by hand from eng_analog.c (2026-12-12), not searched for: each ANALOG setting goes to the ALLOY setting that does the same
job, the part-level settings (envelope, LFO, matrix, sends, TRANS, glide, voice mode) are copied as they are, and what is left over is the real difference
between the two engines' code (oscillator, filter, drive).  Renders the old preset and the translation, level-matched, as one WAV (A then B) and prints the
spectral distance (fit_alloy.dist: under ~1.5 dB hard to hear apart, over ~4 a different sound).
usage: an_to_alloy.py OUTDIR "PRESET" ["PRESET" ...]        (OUTDIR: where the WAVs go)    an_to_alloy.py --all   (the score of every preset)
Differences it cannot translate (marked 'approx' in the printout): POLY MOD (OSC 2 > OSC 1's FM goes to ALLOY's > FM join), RING (ALLOY's MULT join multiplies
the bus, ANALOG adds a x b), the filter envelope on OSC 1's pitch, the PWM's pulse-width source, ANALOG's filter models other than the plain SVF and the
MOOG ladder, and DRIVE's curve (ANALOG: up to 4x into a soft clip; ALLOY: up to 8.9x)."""
import os, re, sys, wave, struct, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import fit_alloy as F
ROOT = F.ROOT
SLOT, TUNE = F.SLOT, F.TUNE
WAVE_MOD = [2, 3, 4, 5, 14]                         # SAW SQR TRI SIN PWM -> ALLOY's SAW SQUARE TRI SINE PULSE
WAVE_RMS = [0.577, 1.0, 0.577, 0.707, 1.0]           # each wave's rms at full scale (an_saw .. an_pulse), ANALOG's mix is in these units
AN_RNG = [0, -12, 5, 7, 12, 19, 24, -5]
PART = [0, 1, 2, 3, 4, 5, 6, 7, 8] + list(range(9, 17)) + [28, 37, 38, 41, 42, 43, 44] + list(range(49, 61)) + [71, 73, 112, 113, 114, 123, 125, 126]

def tables():
    src = open(os.path.join(ROOT, "app/yh/eng_analog.c")).read()
    o2 = re.search(r"ANALOG_O2\[ANALOG_NP\] = \{(.*?)\};", src, re.S).group(1)
    O2 = {int(a): eval(b.strip().replace("<<", "<<")) for a, b in re.findall(r"\[(\d+)\] = ([^\[]*?)(?:,\s*(?=\[)|\s*$)", o2.strip())}
    xs = re.search(r"ANALOG_X\[ANALOG_NP\] = \{(.*?)\n\};", src, re.S).group(1)
    X = {int(a): [int(v) for v in b.split(",")] for a, b in re.findall(r"\[(\d+)\] = \{([^}]*)\}", xs)}
    return O2, X

def rows():
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import super_presets as S
    for s, rs in S.decode(os.path.join(ROOT, "app/yh/preset_pack.h")):
        if s == "ANALOG": return [(r[0].decode(), list(r[1])) for r in rs]

def split_semis(T):
    """total pitch offset in semitones (float) -> (OCT -2..1, SEMI -12..12, FINE -50..50)"""
    semis = int(round(T)); fine = int(round((T - semis) * 100))
    if fine > 50: semis, fine = semis + 1, fine - 100
    if fine < -50: semis, fine = semis - 1, fine + 100
    oct_ = 0
    if semis > 12: oct_, semis = 1, semis - 12
    elif semis < -12: oct_, semis = -1, semis + 12
    if oct_ == 1 and semis > 12: semis = 12
    return oct_, max(-12, min(12, semis)), fine

def damping_to_res(res):
    """ANALOG's SVF damping (2.0 .. 0.145 linear in RES) -> the RES at which ALLOY's (2 rr |rr|, rr = 1 - 1.15 res / 127) gives the same"""
    k = (8192 - res * 7600 / 127) / 4096.0
    rr = math.copysign(math.sqrt(abs(k) / 2.0), k)
    return int(max(0, min(127, round((1.0 - rr) * 127 / 1.15))))

def translate(idx, name, row, cur, O2, X):
    """-> (host lines, notes).  row: the pack's row (e0..e7, A D S R, fenv, mono, fx x4, 0, xp x8)"""
    e = row[0:8]; env = row[8:12]; fenv = row[12] if row[12] < 128 else row[12] - 256
    wave, dtn, mix, nois, cut, res, drv, ktr = e
    o2 = O2.get(idx, 0); x = X.get(idx, [0] * 10) + [0] * 10
    sub, fon, fa, fd, fs, fr, pmo, pme, ring, pwm = [(v if v < 128 else v - 256) for v in x[:10]]
    rng = AN_RNG[o2 & 7]; wave2 = ((o2 >> 3) & 7) - 1 if (o2 >> 3) & 7 else wave
    model = cur.get(122, 1)
    notes = []
    L = ["par 0 %d 1" % (4096 + 501)]
    for i in PART:
        if i in cur: L.append("par 0 %d %d" % (i, cur[i]))
    fx = [(v - 1 if v else 0) for v in row[14:18]]
    # (a sound load moves the sends out of the parameters: DIST CHOR DLY to the layers floors, REV to the reverb send, so "par" on them does nothing: "floor" does it)
    for nm_, v in zip(("DRIVE", "CHORUS", "DELAY", "REV"), fx):
        if v: L.append("floor 0 %s %d" % (nm_, v))
    xp = row[19:27]
    for j in range(0, 8, 2):
        if xp[j]:
            v = xp[j + 1]; v = v - 256 if v > 127 else v
            if xp[j] - 1 not in (122,): L.append("par 0 %d %d" % (xp[j] - 1, v))
    # the sources, in the units of ANALOG's own mix (an rms in full scale)
    m2 = mix / 127.0
    src = []            # (module, weight, total semis, extra)
    use2 = m2 > 0 or pmo or ring or pwm
    src.append(dict(w=(1 - m2) * WAVE_RMS[wave], wave=wave, T=0.0, name="osc1"))
    if m2 > 0 or pmo or ring: src.append(dict(w=m2 * WAVE_RMS[wave2], wave=wave2, T=rng + dtn / 100.0, name="osc2"))
    if sub: src.append(dict(w=sub * 200 / 32768.0, wave=1, T=-12.0, name="sub"))
    if nois: src.append(dict(w=0.00176 * nois, wave=None, T=0.0, name="noise"))
    if pmo:
        notes.append("approx: POLY MOD (OSC 2 > OSC 1 FM) as ALLOY's > FM join")
        src.sort(key=lambda s: s["name"] != "osc2")                 # osc 2 first, joined into osc 1
    if ring:    # ANALOG: s = the mix + a x b x RING: the product on bus B (osc 1, then osc 2 MULT), the mix on bus A, a filter on each
        src.append(dict(w=0, wave=wave, T=0.0, name="ring1")); src.append(dict(w=0, wave=wave2, T=rng + dtn / 100.0, name="ring2"))
        notes.append("approx: RING as a bus-B product (the MULT join), its level set by hand")
    if pme: notes.append("approx: filter envelope > OSC 1's pitch")
    if wave == 4 or wave2 == 4: notes.append("approx: PWM's width (a fixed 50 %, LFO > SHAPE copied)")
    wmax = max(s["w"] for s in src if not s["name"].startswith("ring")) or 1.0
    s_ = 0
    for k, s in enumerate(src):
        amt = max(1, int(round(127 * s["w"] / wmax)))
        if s["name"].startswith("ring"): amt = max(1, min(127, int(round(float(os.environ.get("RINGK", "3")) * ring))))
        if s["wave"] is None:
            L += ["par 0 %d 13" % SLOT(s_), "par 0 %d 0" % (SLOT(s_) + 1), "par 0 %d %d" % (SLOT(s_) + 2, amt), "par 0 %d 0" % (SLOT(s_) + 3)]
        else:
            mod = WAVE_MOD[s["wave"]]; o, sm, fi = split_semis(s["T"])
            rt = 0
            if pmo and s["name"] == "osc2": rt = 4               # bus A, join FM
            if s["name"] == "ring1": rt = 1                        # bus B
            if s["name"] == "ring2": rt = 3                        # bus B, join MULT
            L += ["par 0 %d %d" % (SLOT(s_), mod), "par 0 %d %d" % (SLOT(s_) + 1, rt), "par 0 %d %d" % (SLOT(s_) + 2, amt)]
            if mod == 14: L += ["par 0 %d 64" % (SLOT(s_) + 3), "par 0 %d %d" % (SLOT(s_) + 6, o)]
            else: L += ["par 0 %d %d" % (SLOT(s_) + 3, o)]
            L += ["par 0 %d %d" % (TUNE(s_), sm), "par 0 %d %d" % (TUNE(s_) + 1, fi), "par 0 %d 1" % (TUNE(s_) + 2)]   # RESET KEY: a fresh note from phase 0, as ANALOG's
        s_ += 1
    if drv:
        for bus in ((0, 1) if ring else (0,)):
            L += ["par 0 %d %s" % (SLOT(s_), os.environ.get("DRVM", "9")), "par 0 %d %d" % (SLOT(s_) + 1, bus), "par 0 %d %d" % (SLOT(s_) + 2, min(127, int(round(drv * float(os.environ.get("DRVF", "1"))))))]; s_ += 1
    keyv = min(127, int(math.ceil(ktr * 4 / 9.0 - 1e-9)))   # ALLOY follows by (KEY * 9) >> 6 per 1/16 semitone, ANALOG by KTR / 16
    for bus in ((0, 1) if ring else (0,)):
        if model == 2:
            L += ["par 0 %d 11" % SLOT(s_), "par 0 %d %d" % (SLOT(s_) + 1, bus), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, res), "par 0 %d %d" % (SLOT(s_) + 4, keyv)]
            if bus == 0: notes.append("approx: MOOG ladder's RES law (FMINI's) as ALLOY's")
        else:
            mode = {6: 3, 7: 1, 8: 2}.get(model, 0)
            if model not in (1, 6, 7, 8) and bus == 0: notes.append("approx: filter model %d as a plain SVF low-pass" % model)
            L += ["par 0 %d 8" % SLOT(s_), "par 0 %d %d" % (SLOT(s_) + 1, bus), "par 0 %d %d" % (SLOT(s_) + 2, cut), "par 0 %d %d" % (SLOT(s_) + 3, damping_to_res(res)),
                  "par 0 %d %d" % (SLOT(s_) + 4, keyv), "par 0 %d %d" % (SLOT(s_) + 5, mode)]
        s_ += 1
    for q in range(s_, 8): L.append("par 0 %d 0" % SLOT(q))
    # the filter's own envelope (ANALOG_X on): ENV 2 > cutoff in place of the amp envelope's ENV > FILTER
    if fon:
        L += ["par 0 5 0", "par 0 %d %d" % (4096 + 161, fa), "par 0 %d %d" % (4096 + 163, fd), "par 0 %d %d" % (4096 + 164, fs), "par 0 %d %d" % (4096 + 165, fr), "par 0 %d 0" % (4096 + 160), "par 0 %d 0" % (4096 + 162)]
        free = [k for k in range(4) if cur.get(49 + 3 * k, 0) == 0 and cur.get(51 + 3 * k, 0) == 0]
        if free:
            k = free[0]; L += ["par 0 %d 18" % (49 + 3 * k), "par 0 %d 2" % (50 + 3 * k), "par 0 %d %d" % (51 + 3 * k, fenv)]
            if pme and len(free) > 1:
                k = free[1]; L += ["par 0 %d 18" % (49 + 3 * k), "par 0 %d 1" % (50 + 3 * k), "par 0 %d %d" % (51 + 3 * k, max(-64, min(63, int(pme * 2.67))))]
        else: notes.append("approx: no free matrix slot for the filter envelope")
    return L, notes

def render_alloy(L, name):
    x, _ = F.run(["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300"] + L + ["wait 200"] + F.notes_lines(name), name)
    return x

def save(path, x):
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100)
        w.writeframes(struct.pack("<%dh" % len(x), *[int(max(-32768, min(32767, v))) for v in x]))

def one(idx, name, row, O2, X, out=None):
    nm = "an2al_%d" % os.getpid()
    tgt, cur = F.target("ANALOG", name, nm)
    L, notes = translate(idx, name, row, cur, O2, X)
    xa, _ = F.run(["wait 600", "sound 0 ANALOG " + name, "wait 400"] + F.notes_lines(nm), nm)
    xb = render_alloy(L, nm)
    got = F.feats(xb); sc = F.dist(tgt, got)
    if out:
        ra, rb = np.sqrt(np.mean(xa ** 2)) + 1e-9, np.sqrt(np.mean(xb ** 2)) + 1e-9
        g = ra / rb; pk = max(np.abs(xa).max(), np.abs(xb).max() * g)
        k = 30000.0 / pk if pk > 30000 else 1.0
        sil = np.zeros(int(0.8 * 44100))
        safe = re.sub(r"[^A-Za-z0-9]+", "_", name)
        save(os.path.join(out, "AB_%02d_%s.wav" % (idx, safe)), np.concatenate([xa * k, sil, xb * g * k]))
    return sc, notes, 20 * math.log10(ra / rb) if out else None

if __name__ == "__main__":
    O2, X = tables(); R = rows()
    if sys.argv[1] == "--all":
        from multiprocessing import Pool
        def job(i):
            try: return (i, R[i][0], one(i, R[i][0], R[i][1], O2, X)[0])
            except Exception as ex: return (i, R[i][0], 99.0)
        res = [job(i) for i in range(len(R))]
        for i, n, s in res: print("%2d %-18s %5.1f" % (i, n, s))
        print("median %.1f" % np.median([s for _, _, s in res]))
    else:
        out = sys.argv[1]; os.makedirs(out, exist_ok=True)
        for n in sys.argv[2:]:
            i = [r[0] for r in R].index(n)
            sc, notes, d = one(i, n, R[i][1], O2, X, out)
            print("%2d %-18s score %5.1f dB  (level: ALLOY %+.1f dB vs old before matching)  %s" % (i, n, sc, -d, "; ".join(notes)))
