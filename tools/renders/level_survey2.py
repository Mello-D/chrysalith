#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Level survey, drift-free (2026-12-07): level_survey.py's one wav per engine drifted (a slot ran a few ms long, so late presets were measured on their decay).
Here each host run takes CHUNK presets at most, and the note's onset is found in the wav (the first sample over a small threshold after each slot starts).
Every non-DRUM preset: C4, velocity 100, held 1.2 s, 1 s of release, on track 1. DIR/survey2.csv: engine,idx,name,type,rms_held,rms_05,rms_400,peak
(rms_400: the loudest 400 ms RMS in the slot (a sliding window: a pluck counts by its attack, a pad by its body), the figure used; rms_held: RMS over
0.05 .. 1.2 s of the held note; rms_05: its first 0.5 s; peak: the whole slot).
  tools/renders/level_survey2.py ABS_DIR [GAIN_CSV]"""
import os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
PRE, HOLD, TAIL, CHUNK = 700, 1200, 1100, 8
SLOT = PRE + HOLD + TAIL
def m400(seg, sr):
    n = int(.4 * sr); e = np.concatenate(([0.0], np.cumsum(seg ** 2)))
    if len(seg) <= n: return int(np.sqrt(e[-1] / max(len(seg), 1)))
    return int(np.sqrt((e[n:] - e[:-n]).max() / n))
def main():
    out = os.path.abspath(sys.argv[1]); os.makedirs(out, exist_ok=True)
    jobs = []
    for r in W.dataset():
        if r["sym"] != "DRUM": jobs.append(r)
    chunks = []
    for sym in dict.fromkeys(r["sym"] for r in jobs):
        rs = [r for r in jobs if r["sym"] == sym]
        for c in range(0, len(rs), CHUNK): chunks.append((sym, c // CHUNK, rs[c:c + CHUNK]))
    from concurrent.futures import ThreadPoolExecutor
    def one(ch):
        sym, n, rs = ch; base = "%s_%03d" % (sym, n); inst = W.INSTNAME.get(sym, sym)
        s = ["wait 600", "wav %s.wav" % base]
        for r in rs:
            s += ["sound 0 %s %s" % (inst, r["name"]), "wait %d" % PRE, "midi 90 3c 64", "wait %d" % HOLD, "midi 80 3c 0", "wait %d" % TAIL]
        s += ["wavstop", ""]
        open(os.path.join(out, base + ".txt"), "w").write("\n".join(s))
        subprocess.run([HOST, base + ".txt", out], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=out)
        w = wave.open(os.path.join(out, base + ".wav")); sr = w.getframerate(); chn = w.getnchannels()
        x = np.frombuffer(w.readframes(10 ** 9), dtype=np.int16).astype(float).reshape(-1, chn).mean(1)
        rows = []; per = (len(x) / sr * 1000.0) / len(rs)
        for k, r in enumerate(rs):
            a = int(k * per * sr / 1000); seg = x[a:a + int(per * sr / 1000)]
            # onset: the note starts PRE after the slot: measure from there (drift under CHUNK * 4 ms)
            o = a + int(PRE * sr / 1000)
            held = x[o + int(.05 * sr):o + int(HOLD / 1000 * sr)]; h5 = x[o + int(.05 * sr):o + int(.55 * sr)]
            rows.append((r["sym"], r["i"], r["name"], r["type"], int(np.sqrt(np.mean(held ** 2))), int(np.sqrt(np.mean(h5 ** 2))), m400(seg, sr), int(np.abs(seg).max())))
        return rows
    with ThreadPoolExecutor(4) as ex: res = list(ex.map(one, chunks))
    with open(os.path.join(out, "survey2.csv"), "w") as f:
        f.write("engine,idx,name,type,rms_held,rms_05,rms_400,peak\n")
        for rows in res:
            for r in rows: f.write("%s,%d,%s,%s,%d,%d,%d,%d\n" % r)
main()
