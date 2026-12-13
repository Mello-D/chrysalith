#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fit an ALLOY patch to an existing engine's preset (2026-12-11): can ALLOY stand in for an old engine?
Renders the old preset on the host (three notes), copies its part-level settings (amp envelope, the part's filter, the matrix, LFO 1)
onto ALLOY, then searches ALLOY's slots (two sources, a filter or ladder, a drive, the filter's ENV 2 sweep) by random restarts and
hill climbing, scoring the spectrum in three time windows of each note (the attack, the body, the tail): bands of 1/6 octave from 100 Hz,
levels matched, the bands within 40 dB of the loudest, the RMS difference in dB (0 = the same; compare tools/compare/engine_vs_alloy.py:
under ~1.5 hard to hear apart, over ~4 a different sound).  The score hears the spectrum and how it moves, not the phase or the micro-timing.
usage: fit_alloy.py ENGINE "PRESET" [evals]     ENGINE as the host's instrument name (ANALOG, MINI, JUNO ...)
       fit_alloy.py --list ENGINE               its preset names (decoded from app/yh/preset_pack.h)
Needs app/build/host/chrysalith_host (./build.sh --host)."""
import os, sys, subprocess, wave, struct, random, json
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
H = os.path.join(ROOT, "app/build/host")
NOTES = [0x30, 0x3c, 0x48]
DUR, GAP = 650, 700
WINS = [(0.03, 0.13), (0.15, 0.35), (0.40, 0.60)]
EDGES = 100 * 2 ** (np.arange(0, 7.4, 1 / 6.0)); EDGES = EDGES[EDGES < 16000]
COPY = list(range(0, 17)) + [37, 38, 41, 44] + list(range(49, 61)) + [71, 112, 113, 114, 123]
ALM = dict(OFF=0, SAWS=1, SAW=2, SQUARE=3, TRI=4, SINE=5, TABLE=6, FM=7, FILTER=8, DRIVE=9, FOLD=10, LADDER=11, HIPASS=12,
           NOISE=13, PULSE=14, SYNC=15, CRUSH=16, TUBE=17, FORMANT=18, PHASER=19, MULTI=20)
SLOT = lambda s: 4096 + 409 + 7 * s                # MODULE ROUTE AMOUNT S1 S2 S3 S4 (an FX id: 4096 + the host dump's index)
TUNE = lambda s: 4096 + 469 + 4 * s                # SEMI FINE RESET WAVE
# the four settings of a module: (lo, hi) or None
SET = {1: [(1, 5), (0, 127), (0, 127), (0, 127)], 2: [(-2, 1)] + [None] * 3, 3: [(-2, 1)] + [None] * 3, 4: [(-2, 1)] + [None] * 3,
       5: [(-2, 1)] + [None] * 3, 6: [(0, 127), (0, 3), (0, 127), (-2, 1)], 7: [(0, 127), (0, 15), (0, 63), (-2, 1)],
       8: [(0, 127), (0, 127), (0, 3), None], 11: [(0, 127), (0, 127), None, None], 13: [(0, 127), None, None, None],
       14: [(0, 127), None, None, (-2, 1)], 15: [(0, 127), None, None, (-2, 1)], 17: [(0, 127), (0, 1), None, None]}
SRCS = [1, 1, 1, 2, 3, 4, 5, 6, 7, 13, 14, 15]
H_ = lambda: H

def run(lines, name):
    path = os.path.join(H, name + ".txt"); open(path, "w").write("\n".join(lines) + "\n")
    r = subprocess.run([H + "/chrysalith_host", path, H], capture_output=True, text=True, timeout=300)
    for _try in range(3):                                   # (a host run now and then leaves a short file: run again)
        try: w = wave.open(os.path.join(H, name + ".wav")); break
        except (wave.Error, EOFError):
            subprocess.run([H + "/chrysalith_host", path, H], capture_output=True, text=True, timeout=300)
    if "w" not in dir(): raise RuntimeError("no wav (the host crashed: rc %s)" % r.returncode)
    n = w.getnframes() * w.getnchannels()
    x = np.array(struct.unpack("<%dh" % n, w.readframes(w.getnframes())), float)[::w.getnchannels()]
    w.close(); os.remove(os.path.join(H, name + ".wav")); os.remove(path)
    return x, r.stdout

def notes_lines(name):
    L = ["wav %s.wav" % name]
    for n in NOTES: L += ["midi 90 %x 64" % n, "wait %d" % DUR, "midi 80 %x 0" % n, "wait %d" % GAP]
    return L

def feats(x):
    """per note, per window: the band spectrum in dB; and the note's rms"""
    out = []
    for i in range(len(NOTES)):
        t0 = i * (DUR + GAP) / 1000.0; row = []
        for a, b in WINS:
            y = x[int((t0 + a) * 44100):int((t0 + b) * 44100)]
            n = len(y)
            if n < 512: row.append(None); continue
            y = (y - y.mean()) * np.hanning(n); S = np.abs(np.fft.rfft(y, 8192)) ** 2; fr = np.fft.rfftfreq(8192, 1 / 44100)
            row.append(np.array([10 * np.log10(S[(fr >= lo) & (fr < hi)].sum() + 1e-9) for lo, hi in zip(EDGES[:-1], EDGES[1:])]))
        out.append(row)
    return out

def dist(ta, tb):
    d = []
    for ra, rb in zip(ta, tb):
        for fa, fb in zip(ra, rb):
            if fa is None or fb is None: continue
            # levels matched per window pair on the energy of the audible bands; a silent window of one against sound in the other counts as 40
            ea, eb = 10 * np.log10(np.sum(10 ** (fa / 10)) + 1e-9), 10 * np.log10(np.sum(10 ** (fb / 10)) + 1e-9)
            if ea < 20 and eb < 20: continue
            if abs(ea - eb) > 50: d.append(40.0); continue
            fb2 = fb - (eb - ea)
            m = (fa > fa.max() - 40) | (fb2 > fb2.max() - 40)
            d.append(float(np.sqrt(np.mean((fa[m] - fb2[m]) ** 2))))
    return float(np.mean(d)) if d else 99.0

def target(engine, preset, name):
    L = ["wait 600", "sound 0 %s %s" % (engine, preset), "wait 400", "pdump 0"] + notes_lines(name)
    x, out = run(L, name)
    cur = {}
    for l in out.splitlines():
        if l.startswith("PDUMP "):
            p = l[6:].split("|"); cur[int(p[0])] = int(p[4])
    return feats(x), cur

# a genome: slot 0 and 1 sources, slot 2 filter, slot 3 shaper, ENV 2's sweep into the filter's cutoff
def rnd_src(r, allow_off):
    m = 0 if allow_off and r.random() < 0.4 else r.choice(SRCS)
    return {"m": m, "amt": r.randint(60, 127), "s": [r.randint(*s) if s else 0 for s in SET.get(m, [None] * 4)],
            "semi": r.choice([0, 0, 0, 7, 12, -12, 5, -5]), "fine": r.randint(-20, 20)}
def rnd_gene(r):
    fm = r.choice([8, 11])
    return {"src": [rnd_src(r, False), rnd_src(r, True)],
            "flt": {"m": fm, "amt": r.randint(30, 127), "s": [r.randint(*s) if s else 0 for s in SET.get(fm, [None] * 4)]},
            "shp": {"m": r.choice([0, 0, 9, 10, 17]), "amt": r.randint(10, 90), "s": [r.randint(0, 1) if False else 0] * 4},
            "sweep": r.randint(-40, 63), "e2": [r.randint(0, 30), r.randint(20, 100), r.randint(0, 100), r.randint(20, 80)]}

def clampset(m, k, v):
    s = SET.get(m, [None] * 4)[k]
    return 0 if s is None else max(s[0], min(s[1], v))

def mutate(r, g):
    g = json.loads(json.dumps(g)); k = r.randint(0, 9)
    if k < 2:
        s = g["src"][k]
        if r.random() < 0.25:
            s.update(rnd_src(r, k == 1))
        else:
            c = r.randint(0, 4)
            if c == 0: s["amt"] = max(0, min(127, s["amt"] + r.randint(-30, 30)))
            elif c == 1: s["semi"] = r.choice([0, 7, 12, -12, 5, -5, 3, 4, -7])
            elif c == 2: s["fine"] = max(-50, min(50, s["fine"] + r.randint(-10, 10)))
            else:
                j = r.randint(0, 3); sp = SET.get(s["m"], [None] * 4)[j]
                if sp: s["s"][j] = clampset(s["m"], j, s["s"][j] + r.randint(-1, 1) if sp[1] < 6 else s["s"][j] + r.randint(-30, 30))
    elif k < 5:
        f = g["flt"]
        if r.random() < 0.15 or f["m"] == 0:
            f["m"] = r.choice([8, 8, 11, 11, 11, 0] if f["m"] else [8, 11]); f["s"] = [r.randint(*s) if s else 0 for s in SET.get(f["m"], [None] * 4)]
        elif r.random() < 0.5: f["amt"] = max(0, min(127, f["amt"] + r.randint(-30, 30)))
        else:
            j = r.randint(0, 1); f["s"][j] = clampset(f["m"], j, f["s"][j] + r.randint(-30, 30))
    elif k < 6:
        h = g["shp"]
        if r.random() < 0.3: h["m"] = r.choice([0, 9, 10, 17])
        h["amt"] = max(0, min(127, h["amt"] + r.randint(-30, 30)))
    elif k < 8: g["sweep"] = max(-64, min(63, g["sweep"] + r.randint(-25, 25)))
    else:
        j = r.randint(0, 3); g["e2"][j] = max(0, min(127, g["e2"][j] + r.randint(-25, 25)))
    return g

def lines_for(g, base):
    L = ["par 0 %d 1" % (4096 + 501)] + ["par 0 %d %d" % (i, v) for i, v in sorted(base.items())]   # VOICES 1 first: ALLOY refuses a module that takes the part over its cost allowance (INIT is at it)
    slots = [(g["src"][0], 0), (g["src"][1], 1)]
    s = 0
    for src, _ in slots:
        L += ["par 0 %d %d" % (SLOT(s), src["m"])]
        if src["m"]:
            L += ["par 0 %d %d" % (SLOT(s) + 1, 0), "par 0 %d %d" % (SLOT(s) + 2, src["amt"])]
            L += ["par 0 %d %d" % (SLOT(s) + 3 + j, clampset(src["m"], j, v)) for j, v in enumerate(src["s"]) if SET.get(src["m"], [None] * 4)[j]]
            if src["m"] not in (13,): L += ["par 0 %d %d" % (TUNE(s), src["semi"]), "par 0 %d %d" % (TUNE(s) + 1, src["fine"])]
        s += 1
    for blk in (g["flt"], g["shp"]):
        L += ["par 0 %d %d" % (SLOT(s), blk["m"])]
        if blk["m"]:
            L += ["par 0 %d %d" % (SLOT(s) + 2, blk["amt"])]
            L += ["par 0 %d %d" % (SLOT(s) + 3 + j, clampset(blk["m"], j, v)) for j, v in enumerate(blk["s"]) if SET.get(blk["m"], [None] * 4)[j]]
        s += 1
    for q in range(s, 8): L.append("par 0 %d 0" % SLOT(q))
    if g["flt"]["m"] and g["sweep"]:                  # ENV 2 -> the filter's amount (the E3 destination = slot 2's amount: 12 + 2), matrix slot 4 (SRC4 DEST4 AMT4 = 58 59 60)
        L += ["par 0 58 18", "par 0 59 14", "par 0 60 %d" % g["sweep"], "par 0 %d %d" % (4096 + 161, g["e2"][0]), "par 0 %d %d" % (4096 + 163, g["e2"][1]), "par 0 %d %d" % (4096 + 164, g["e2"][2]), "par 0 %d %d" % (4096 + 165, g["e2"][3])]
    return L

def evaluate(g, base, tgt, name):
    L = ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300"] + lines_for(g, base) + ["wait 200"] + notes_lines(name)
    try: x, _ = run(L, name)
    except Exception: return 99.0     # a patch that crashes the host (one is known: NOISE + TRI into a NOTCH filter, RES 124, ENV 2 sweep +63) is a bad candidate
    return dist(tgt, feats(x))

def fit(engine, preset, evals=400, seed=1, name=None):
    name = name or "fit_%d" % os.getpid()
    r = random.Random(seed)
    tgt, cur = target(engine, preset, name)
    base = {i: cur[i] for i in COPY if i in cur}
    pool = [(evaluate(g, base, tgt, name), g) for g in (rnd_gene(r) for _ in range(evals // 4))]
    pool.sort(key=lambda t: t[0]); best = pool[:3]; used = evals // 4
    per = (evals - used) // 3
    res = []
    for sc, g in best:
        for _ in range(per):
            h = mutate(r, g); s2 = evaluate(h, base, tgt, name)
            if s2 <= sc: sc, g = s2, h
        res.append((sc, g))
    res.sort(key=lambda t: t[0])
    return res[0][0], res[0][1], base

def names(engine):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import alloy_presets as S
    sym = {"MINI": "FMINI"}.get(engine, engine)
    for s, rows in S.decode(os.path.join(ROOT, "app/yh/preset_pack.h")):
        if s == sym: return [r[0].decode() for r in rows]
    return []

if __name__ == "__main__":
    if sys.argv[1] == "--list": print("\n".join(names(sys.argv[2]))); sys.exit()
    sc, g, base = fit(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 400)
    print("score %.2f" % sc); print(json.dumps(g))
