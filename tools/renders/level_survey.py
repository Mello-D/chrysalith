#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Level survey (2026-12-04): every non-DRUM preset struck once (C4, velocity 100, held 1 s, 0.5 s of release) on track 1 in the host simulator; its peak and
RMS (first 0.5 s) -> DIR/survey.csv, to set the DRUM kits' hit levels (drum_levels.py) against the other engines.
  tools/renders/level_survey.py ABS_DIR"""
import os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
LEAD, SLOT, HOLD = 400, 2000, 1000
def main():
    out = os.path.abspath(sys.argv[1]); os.makedirs(out, exist_ok=True)
    by = {}
    for r in W.dataset():
        if r["sym"] != "DRUM": by.setdefault(r["sym"], []).append(r)
    from concurrent.futures import ThreadPoolExecutor
    def one(item):
        sym, rs = item; f = os.path.join(out, sym + ".txt"); s = ["wait 600", "wav %s.wav" % sym]; inst = W.INSTNAME.get(sym, sym)
        for r in rs:
            s += ["sound 0 %s %s" % (inst, r["name"]), "wait %d" % (LEAD - 100), "midi 90 3c 64", "wait %d" % HOLD, "midi 80 3c 0", "wait %d" % (SLOT - HOLD - LEAD + 100)]
        open(f, "w").write("\n".join(s + ["wavstop", ""]))
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    with ThreadPoolExecutor(4) as ex: list(ex.map(one, by.items()))
    with open(os.path.join(out, "survey.csv"), "w") as f:
        f.write("engine,idx,name,type,peak,rms\n")
        for sym, rs in by.items():
            w = wave.open(os.path.join(out, sym + ".wav")); sr = w.getframerate(); ch = w.getnchannels()
            x = np.frombuffer(w.readframes(10 ** 9), dtype=np.int16).astype(float).reshape(-1, ch).mean(1)
            for n, r in enumerate(rs):
                a = int((600 * 0 + n * SLOT + LEAD) * sr / 1000); seg = x[a:a + int(SLOT * sr / 1000) - int(LEAD * sr / 1000)]
                f.write("%s,%d,%s,%s,%d,%d\n" % (sym, r["i"], r["name"], r["type"], np.abs(seg).max(), int(np.sqrt(np.mean(x[a:a + int(.5 * sr)] ** 2)))))
main()
