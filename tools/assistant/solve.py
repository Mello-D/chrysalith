#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant SOLVER (2026-12-06): from scan2.py's data (three presets an engine, every sound parameter and layer measured at two settings),
choose for each engine and axis the few moves whose combined effect best matches the axis's TARGET (targets below: the change in each measure that
+10 should make, in score units, 1 = the smallest change that counts; every other measure should hold still, lightly weighted). A move is a parameter
(or a layer), a direction and a scale k (the device's step is a tenth of the range x k, so +10 moves it k x its range, kept inside the range; the
effect is read from the measured response, interpolated between the 20 % point, the preset's own value and the 80 % point, per preset, so a
preset that is already near a limit counts as it is). Both directions (+10 and -10) are in the loss. Greedy forward choice, a penalty per move.
usage: tools/assistant/solve.py SCAN2.json [AXIS ...]               print the choices
       tools/assistant/solve.py SCAN2.json --apply [AXIS ...]       .. and write them into words.json (the axes' per-engine lists)"""
import json, math, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from assist import SIG
F = ["centroid", "flat", "low", "pres", "attack", "punch", "tail", "release", "width", "motion", "inharm", "wob", "b1", "b2", "b3", "b4", "b5"]
TARGETS = {
    "brightness": {"centroid": 8, "pres": 5, "b3": 3, "b4": 4, "b5": 3, "low": -2},
    "grit": {"flat": 8},
    "thickness": {"low": 8, "b1": 3},
    "snap": {"punch": 8, "attack": -6},
    "tightness": {"tail": -8, "release": -4},
    "movement": {"motion": 8},
    "width": {"width": 8},
    "body": {"b1": 5, "b2": 4, "low": 2},
    "bite": {"pres": 6, "b3": 5},
    "pitch": {"inharm": 8},
    "vibrato": {"wob": 8},
}
WHOLD = float(os.environ.get("S_WHOLD", .05)); PENALTY = float(os.environ.get("S_PEN", 3.0)); MAXMOVES = int(os.environ.get("S_MAX", 5)); NOISE = float(os.environ.get("S_NOISE", .5)); SKIP = ("_VEL", "VELF"); KS = (0.25, 0.5, 1.0, 2.0, 3.0); LAYER_KS = (0.25, 0.5, 0.63, 1.0)
LAYER_DEF = {"DRIVE": "DRIVE", "CHORUS": "CHORUS", "DELAY": "DELAY", "PHASER": "PHASER", "PAN": "PAN", "REV": "REV", "WEAR": "WEAR", "CRUSH": "CRUSH", "CRACKLE": "CRACKLE", "WOBBLE": "WOBBLE", "DOWNS": "DOWNS"}
def u(f, m, base):
    k, t = SIG[f]
    return m[f] / t if k == "abs" else math.log(m[f] + abs(base[f]) * 1e-3 + 1e-12) / math.log(1 + t)
def load(path):
    d = json.load(open(path)); out = {}
    for eng, pres in d.items():
        out[eng] = []
        for name, r in pres.items():
            b = r["base"]; U0 = np.array([u(f, b, b) for f in F]); params = []
            for ix, p in r["params"].items():
                if p["max"] - p["min"] < 2 or p["sym"] is None or not (-128 <= p["min"] and p["max"] <= 127) or any(x in p["sym"] for x in SKIP): continue
                R = p["max"] - p["min"]; v_lo, v_hi = p["min"] + .2 * R, p["min"] + .8 * R
                ulo = np.array([u(f, p["lo"], b) for f in F]); uhi = np.array([u(f, p["hi"], b) for f in F])
                pts = sorted([(v_lo, ulo), (float(p["cur"]), U0), (v_hi, uhi)], key=lambda x: x[0])
                params.append(dict(sym=p["sym"], min=p["min"], max=p["max"], cur=p["cur"], pts=pts))
            layers = {L: np.array([u(f, m, b) for f in F]) for L, m in r["layers"].items()}
            out[eng].append(dict(name=name, U0=U0, params=params, layers=layers))
    return out
def interp(pts, v):
    xs = [p[0] for p in pts]
    if v <= xs[0]: a, b = pts[0], pts[1]
    elif v >= xs[-1]: a, b = pts[-2], pts[-1]
    else:
        a, b = next((pts[i], pts[i + 1]) for i in range(len(pts) - 1) if xs[i] <= v <= xs[i + 1])
    if b[0] == a[0]: return a[1]
    return a[1] + (b[1] - a[1]) * (v - a[0]) / (b[0] - a[0])
def effects(presets):
    """candidate -> array [preset, dir(+10, -10), feature] of the change in score units"""
    C = {}
    for pi, pr in enumerate(presets):
        for pm in pr["params"]:
            R = pm["max"] - pm["min"]
            for s in (1, -1):
                for k in KS:
                    key = ("P", pm["sym"], s, k, pm["min"], pm["max"])
                    if key not in C: C[key] = np.zeros((len(presets), 2, len(F)))
                    for di, dr in enumerate((1, -1)):
                        v = min(pm["max"], max(pm["min"], pm["cur"] + dr * s * k * R))
                        C[key][pi, di] = interp(pm["pts"], v) - pr["U0"]
        for L, ul in pr["layers"].items():
            for s in (1, -1):
                for k in LAYER_KS:
                    key = ("L", L, s, k, 0, 0)
                    if key not in C: C[key] = np.zeros((len(presets), 2, len(F)))
                    for di, dr in enumerate((1, -1)):
                        fl = max(0.0, min(1.0, dr * s * k))      # the floor moved, from 0 (a layer's floor starts at 0): only a rise has an effect
                        C[key][pi, di] = (ul - pr["U0"]) * (fl / (80 / 127.0))
    return C
def solve(presets, target):
    C = effects(presets); keys = list(C); E = np.stack([C[k] for k in keys]); w = np.full(len(F), WHOLD)
    E = np.sign(E) * np.maximum(0.0, np.abs(E) - NOISE)          # below the noise of the measures an effect is nothing
    t = np.zeros(len(F))
    for f, v in target.items(): t[F.index(f)] = v; w[F.index(f)] = 1.0
    prim = (E[:, :, 0, :] * t).sum(-1) / np.abs(t).sum()          # [cand, preset]: how much of the target each does, per preset
    ok = (prim.mean(1) > float(os.environ.get("S_PRIM", .15))) & (prim.min(1) > -0.3)             # it must help on the whole, and not work against it on any preset
    tt = np.stack([t, -t])[None, :, :]           # [1, dir, feature]
    chosen = []; cur = np.zeros((len(presets), 2, len(F)))
    def loss(x): return float((w * (x - tt) ** 2).sum()) / len(presets)
    base = loss(cur)
    while len(chosen) < MAXMOVES:
        best = None
        for i, k in enumerate(keys):
            if not ok[i] or any(k[:2] == keys[j][:2] for j in chosen): continue
            l = loss(cur + E[i]) + PENALTY * (len(chosen) + 1)
            if best is None or l < best[0]: best = (l, i)
        if best is None or best[0] >= loss(cur) + PENALTY * len(chosen) - 1e-9: break
        chosen.append(best[1]); cur = cur + E[best[1]]
    return [keys[i] for i in chosen], loss(cur), base, cur
def main():
    a = [x for x in sys.argv[2:] if x != "--apply"]; axes = a or list(TARGETS); S = load(sys.argv[1]); res = {}
    for ax in axes:
        res[ax] = {}
        for eng, pr in S.items():
            ch, l, b0, cur = solve(pr, TARGETS[ax]); res[ax][eng] = ch
            got = {f: round(float(cur[:, 0, F.index(f)].mean()), 1) for f in TARGETS[ax]}
            print("%-10s %-8s loss %5.0f -> %5.0f  %s | got %s" % (ax, eng, b0, l, ", ".join("%s%s x%g" % ("+" if k[2] > 0 else "-", k[1], k[3]) for k in ch), got))
    if "--apply" in sys.argv:
        p = os.path.join(HERE, "words.json"); T = json.load(open(p))
        for ax, byeng in res.items():
            T["axes"][ax]["engines"] = {}
            for eng, ch in byeng.items():
                mv = []
                for typ, name, s, k, mn, mx in ch:
                    if typ == "P": mv.append({"p": name, "d": s * 20, "k": k, "lo": mn, "hi": mx})
                    else: mv.append({"layer": name, "d": s * 20, "k": k})
                T["axes"][ax]["engines"][eng] = mv
        json.dump(T, open(p, "w"), indent=1, ensure_ascii=False); print("written")
if __name__ == "__main__":
    main()
