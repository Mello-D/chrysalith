#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Golden renders of every DRUM kit (2026-12-02): the check that the key-mapped kit work (docs/DRUM-KEYMAP-PLAN.md phase 1) changes no sound.
Each kit in a fresh host process: every GM note 35..81 in turn, then the touch bands (octaves below and above), overlapping hits of one
lane (retrigger), a closed hat over an open one (choke), and a chord of kick + snare + hat + tom + cymbal note. Writes DIR/DRUM-NNN.wav.
  tools/renders/drum_golden.py render ABS_DIR     tools/renders/drum_golden.py compare ABS_DIR_A ABS_DIR_B
  tools/renders/drum_golden.py renderkeys ABS_DIR   the same through the PLAY KEYS (the key map; `compare` the same way): the MIDI figure above reaches the engine as hit values, not GM notes"""
import os, subprocess, sys, hashlib
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
def hit(n, v=100, hold=60, gap=90): return ["midi 90 %02x %02x" % (n, v), "wait %d" % hold, "midi 80 %02x 0" % n, "wait %d" % gap]
def figure():
    s = []
    for n in range(35, 82): s += hit(n)
    for n in (11, 23, 30, 34, 82, 90, 94, 100, 106, 120): s += hit(n)
    for n in (36, 36, 36): s += hit(n, 100, 30, 30)                 # retrigger
    s += ["midi 90 2e 7f", "wait 40", "midi 90 2a 7f", "wait 400", "midi 80 2a 0", "midi 80 2e 0", "wait 100"]   # open hat 46, closed hat 42 over it
    for n in (45, 47, 41, 43): s += ["midi 90 %02x 7f" % n, "wait 25"]                                           # toms quickly, held together
    s += ["wait 400"] + ["midi 80 %02x 0" % n for n in (45, 47, 41, 43)] + ["wait 200"]
    s += ["midi 90 24 7f", "midi 90 26 7f", "midi 90 2a 70", "midi 90 31 7f", "midi 90 33 7f", "wait 900"]       # kick, snare, hat, crash 49, ride 51 at once
    for n in (36, 38, 42, 49, 51): s += ["midi 80 %02x 0" % n]
    return s + ["wait 800"]
def kfigure():
    """the PLAY KEYS' path (key-mapped kit): each of the 27 keys, the OCT styles, a retrigger, the hat choke, a chord of keys; the DRUMS track, key hits and lane hits alike"""
    def key(k, v=100, hold=60, gap=90): return ["key %d down %d" % (k, v), "wait %d" % hold, "key %d up" % k, "wait %d" % gap]
    s, cur = [], 0
    for k in range(27): s += key(k, 100, 60, 600 if 15 <= k <= 19 else 150)
    for o in (-1, -2, -3, 1, 2, 3, 0):                          # OCT: SHORT GHOST FLAM, then the ratchets x2 x4 x8, then plain
        s += ["tap OCT%s" % ("+" if o > cur else "-")] * abs(o - cur) if o != cur else []
        cur = o
        if o:
            for k in (0, 4, 11, 21): s += key(k, 100, 40, 400)
    s += ["wait 200"] + key(0, 100, 30, 30) + key(0, 100, 30, 30) + key(0, 100, 30, 30)                    # retrigger
    s += ["key 14 down 127", "wait 40", "key 10 down 112", "wait 400", "key 10 up", "key 14 up", "wait 100"]  # closed hat over the open one
    chord = (0, 4, 10, 17, 22)
    s += ["key %d down 110" % k for k in chord] + ["wait 900"] + ["key %d up" % k for k in chord]
    return s + ["wait 800"]
def fname(r): return "DRUM-%03d" % r["i"]
def render(out, keys=False):
    from concurrent.futures import ThreadPoolExecutor
    os.makedirs(out, exist_ok=True); d = [r for r in W.dataset() if r["sym"] == "DRUM"]
    def one(r):
        f = os.path.join(out, fname(r) + ".txt")
        head = ["wait 600", "sound 4 DRUM %s" % r["name"], "turn ALGO 3", "wait 700"] if keys else ["wait 600", "sound 0 DRUM %s" % r["name"], "wait 700"]
        open(f, "w").write("\n".join(head + ["wav %s.wav" % fname(r)] + (kfigure() if keys else figure()) + ["wavstop", ""]))
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    with ThreadPoolExecutor(4) as ex: list(ex.map(one, d))
    print("rendered", len(d), "kits into", out)
def compare(a, b, tol=16):
    """a kit passes when no sample differs by more than tol LSB (16 = -50 dB under a typical 4000 peak); the differences are listed"""
    import wave, numpy as np
    def pcm(p): return np.frombuffer(wave.open(p).readframes(10 ** 9), dtype=np.int16).astype(float)
    bad = 0; fs = sorted(f for f in os.listdir(a) if f.endswith(".wav")); worst = 0
    for f in fs:
        if not os.path.exists(os.path.join(b, f)): print("MISSING", f); bad += 1; continue
        x, y = pcm(os.path.join(a, f)), pcm(os.path.join(b, f))
        d = np.abs(x - y).max() if len(x) == len(y) else 1e9; worst = max(worst, d)
        if d > 0: print("%s differs by up to %d LSB%s" % (f, d, "" if d <= tol else "  <-- FAIL"))
        bad += d > tol
    print("%d of %d kits differ by more than %d LSB (worst %d)" % (bad, len(fs), tol, worst)); return bad
if __name__ == "__main__":
    if sys.argv[1] == "render": render(sys.argv[2])
    elif sys.argv[1] == "renderkeys": render(sys.argv[2], True)
    else: sys.exit(1 if compare(sys.argv[2], sys.argv[3]) else 0)
