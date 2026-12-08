#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Hit levels of every DRUM kit (2026-12-04): one WAV a kit, each sound the kit has (the 18 rows of the roll, one key of each pair) struck in turn at one
velocity through the PLAY KEYS on a DRUMS track, SPACING ms apart; and levels.csv / levels.md: each sound's peak and RMS (first 0.5 s) per kit.
  tools/renders/drum_levels.py ABS_DIR [VEL]"""
import os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
ROWKEY = [0, 2, 4, 6, 8, 9, 10, 12, 14, 15, 16, 17, 18, 19, 20, 22, 24, 26]   # the first key of each of the 18 rows (synth.c DRUM_KEYROW)
ROWN = ["KICK", "KICK2", "SNARE", "SNR2", "RIM", "CLAP", "HAT", "HAT2", "OPEN", "RIDE", "RIDE2", "CRASH", "CRSH2", "CRSH3", "TOM L", "TOM M", "TOM H", "COWBL"]
LEAD, SPACING, HOLD = 300, 700, 60
def script(name, wav, vel):
    s = ["wait 600", "sound 4 DRUM %s" % name, "turn ALGO 3", "wait 700", "wav " + wav, "wait %d" % LEAD]
    for k in ROWKEY: s += ["key %d down %d" % (k, vel), "wait %d" % HOLD, "key %d up" % k, "wait %d" % (SPACING - HOLD)]
    return s + ["wait 1500", "wavstop", ""]
def main():
    out = os.path.abspath(sys.argv[1]); vel = int(sys.argv[2]) if len(sys.argv) > 2 else 100
    os.makedirs(out, exist_ok=True); kits = [r for r in W.dataset() if r["sym"] == "DRUM"]
    from concurrent.futures import ThreadPoolExecutor
    def one(r):
        wav = "kit-%03d.wav" % r["i"]; f = os.path.join(out, "kit-%03d.txt" % r["i"])
        open(f, "w").write("\n".join(script(r["name"], wav, vel)))
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    with ThreadPoolExecutor(4) as ex: list(ex.map(one, kits))
    rows = []
    for r in kits:
        w = wave.open(os.path.join(out, "kit-%03d.wav" % r["i"])); sr = w.getframerate(); ch = w.getnchannels()
        x = np.frombuffer(w.readframes(10 ** 9), dtype=np.int16).astype(float).reshape(-1, ch).mean(1)
        res = []
        for n in range(18):
            a = int((LEAD + n * SPACING) * sr / 1000); seg = x[a:a + int(SPACING * sr / 1000)]
            res.append((int(np.abs(seg).max()), int(np.sqrt(np.mean(x[a:a + int(.5 * sr)] ** 2)))))
        rows.append((r, res))
    with open(os.path.join(out, "levels.csv"), "w") as f:
        f.write("kit,name," + ",".join(n + " peak," + n + " rms" for n in ROWN) + "\n")
        for r, res in rows: f.write("%d,%s,%s\n" % (r["i"], r["name"], ",".join("%d,%d" % p for p in res)))
    for k, lab in ((0, "PEAK"), (1, "RMS 0.5 s")):
        print("\n### %s (velocity %d)\n" % (lab, vel)); print("| kit | name | " + " | ".join(ROWN) + " |"); print("|" + "---|" * (len(ROWN) + 2))
        for r, res in rows: print("| %d | %s | " % (r["i"], r["name"]) + " | ".join(str(p[k]) for p in res) + " |")
main()
