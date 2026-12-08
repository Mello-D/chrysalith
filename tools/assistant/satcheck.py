#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the SATURATION CHECK (2026-12-07; the rule: no move may reach its limit by +-5, +-5 and +-10 must differ, the first step not much bigger than the
second, the level steady). For one engine: NP presets spread over the engine's list (a bass and a pad when it has them) x the words x -10 -5 0 +5 +10, one host process per
render, 5 bands (20-150 150-600 600-2.5k 2.5k-6k 6k-16k) and the level against 0. Prints per word / preset the 4 steps (largest band change, dB) and flags
 SAT  (a side's 5 -> 10 step under 3 dB while 0 -> 5 is over 6: reached its limit by 5),  JUMP (0 -> 5 over 3 x the 5 -> 10 step),  DEAD (a side moves nothing: both under 3 dB),
 SAME (-5 and -10 / +5 and +10 under 3 dB apart), LVL (level more than 6 dB from 0 at +-5 or +-10).
usage: satcheck.py ENG ABS_OUTDIR [NP=4] [WORD,WORD...]  (keeps clips of the flagged ones in OUT/clips)"""
import json, math, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
sys.path.insert(0, os.environ.get("AUDDIR", HERE))
import aud as AU
import review_wide as W
AM = (-10, -5, 0, 5, 10); fs = 44100
def bands(x):
    m = x.mean(1)[int(.3 * fs):int(1.1 * fs)]; S = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2; fr = np.fft.rfftfreq(len(m), 1 / fs)
    return np.array([10 * math.log10(S[(fr >= a) & (fr < b)].sum() + 1e-12) for a, b in ((20, 150), (150, 600), (600, 2500), (2500, 6000), (6000, 16000))] + [20 * math.log10(math.sqrt((m ** 2).mean()) + 1e-12)])
def pick(eng, n):
    rows = [r for r in W.dataset() if r["sym"] == eng and r["type"] != "INIT"]; out = []
    for t in ("BASS", "PAD", "LEAD"):
        for r in rows:
            if r["type"] == t and "SYNC" not in r["name"] and r not in out: out.append(r); break
    step = max(1, len(rows) // n)
    for r in rows[::step]:
        if len(out) >= n: break
        if r not in out: out.append(r)
    return out[:n]
def atlimit(args):
    """(out, eng, name, word, q): True when the assistant changes nothing at q: the preset's primary parameter is already at its limit that way"""
    out, eng, name, word, q = args; f = os.path.join(out, "lim_%s_%d_%d.txt" % (word, abs(hash(name)) % 99999, q)); eng = A.HOSTENG.get(eng, eng)
    open(f, "w").write("wait 600\nsound 0 %s %s\nwait 300\nassist 0 %s %d\n" % (eng, name, word, q))
    r = subprocess.run([A.HOST, f, out], capture_output=True, text=True, cwd=out).stdout; m = re.search(r"assist \w+ -?\d+: (\d+) changes", r)
    return bool(m) and m.group(1) == "0"
def main():
    eng, out = sys.argv[1], sys.argv[2]; n = int(sys.argv[3]) if len(sys.argv) > 3 else 4; os.makedirs(out, exist_ok=True)
    words = sys.argv[4].split(",") if len(sys.argv) > 4 else list(A.T["words"]); rows = pick(eng, n)
    jobs = [(out, "%s_%d_%s_%d" % (eng, r["i"], w, q), eng, r["name"], 48 if r["type"] == "BASS" else 60, w if q else None, q) for w in words for r in rows for q in AM]
    jobs = [j for j in jobs if not os.path.exists(os.path.join(out, j[1] + ".wav"))]
    with ThreadPoolExecutor(int(os.environ.get("THREADS", "8"))) as ex: list(ex.map(A.run, jobs))
    ljobs = [(out, eng, r["name"], w, q) for w in words for r in rows for q in (-10, 10)]
    with ThreadPoolExecutor(int(os.environ.get("THREADS", "8"))) as ex: LIM = dict(zip([(j[3], j[2], j[4]) for j in ljobs], ex.map(atlimit, ljobs)))
    flagged = 0; res = []
    for w in words:
        metric, dirn = A.T["expect"][w]
        for r in rows:
            note = 48 if r["type"] == "BASS" else 60; X = {q: A.load("%s/%s_%d_%s_%d.wav" % (out, eng, r["i"], w, q)) for q in AM}
            M = {q: A.measure(X[q], note) for q in AM}; SH = {q: A.shape(X[q]) for q in AM}; T = {}; fl = []
            for q in (-10, -5, 5, 10):
                dd = A.dist(SH[0], SH[q]); sg = 1 if q > 0 else -1; sc = A.score(metric, M[0], M[q]) * sg; sp = 0.0
                if metric == "width": sp = abs(M[q]["width"] - M[0]["width"]) / .15
                if metric in ("inharm", "wob"): sp = abs(sc) / (4.0 if metric == "inharm" else 3.0)
                T[q] = dict(tier=A.tier(dd, sp), D=dd, lvl=SH[q][2] - SH[0][2], right=A.verdict(sc, dirn), vanish=SH[q][3] < SH[0][3] - 18)
            for s_ in (-1, 1):
                a5, a10 = T[5 * s_], T[10 * s_]; n = A.dist(SH[5 * s_], SH[10 * s_])
                if a5["tier"] < 1: fl.append("W5%+d" % s_)
                if a10["tier"] < 2: fl.append("W10%+d" % s_)
                if a5["tier"] >= 1 and a10["tier"] >= 1 and n[0] < 2.5 and n[1] < 2: fl.append("SAME%+d" % s_)
                if a10["tier"] and a10["right"] == "x": fl.append("WRONG%+d" % s_)
                if max(abs(a5["lvl"]), abs(a10["lvl"])) > 6: fl.append("LVL%+d" % s_)
                if a10["vanish"]: fl.append("VAN%+d" % s_)
            for s_ in (-1, 1):
                if LIM[(w, r["name"], 10 * s_)]:
                    fl = [x for x in fl if not x.endswith("%+d" % s_)] + ["LIM%+d" % s_]
            line = "%-8s %-14s %-4s tier -10:%d -5:%d +5:%d +10:%d | D0 %4.1f %4.1f %4.1f %4.1f | lvl %+4.0f %+4.0f %+4.0f %+4.0f  %s" % (w, r["name"][:14], r["type"][:4], T[-10]["tier"], T[-5]["tier"], T[5]["tier"], T[10]["tier"], T[-10]["D"][0], T[-5]["D"][0], T[5]["D"][0], T[10]["D"][0], T[-10]["lvl"], T[-5]["lvl"], T[5]["lvl"], T[10]["lvl"], " ".join(fl))
            print(line); flagged += bool(fl); res.append({"eng": eng, "word": w, "preset": r["name"], "type": r["type"], "flags": fl, "line": line})
    json.dump(res, open(os.path.join(out, "result.json"), "w")); print("flagged", flagged, "of", len(words) * len(rows))
    for f in os.listdir(out):
        if f.endswith(".wav") or f.endswith(".txt"): os.remove(os.path.join(out, f))
main()
