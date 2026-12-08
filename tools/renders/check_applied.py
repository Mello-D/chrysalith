#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""After tools/apply_review.py: each applied preset, rendered as it now is (no ON settings), is compared with the ON half of its review render
(spectral shape, 40 bands; drift / vintage / PWM move in time, so only a gross difference shows). usage: check_applied.py ENGINE [ENGINE ...]   (./build.sh --host first)"""
import os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, ".."))
import review as R, review_wide as W
REV = os.path.join(HERE, "../../app/build/review"); OUT = os.path.join(HERE, "../../app/build/review-applied")
def seg(path, fig, ms):
    L = sum(2300 for _ in fig) if ms == 0 else 2 * len(fig) * ms
    w = wave.open(path); ch = w.getnchannels(); d = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(float).reshape(-1, ch).mean(1); w.close()
    return d[:int(44100 * L / 1000)], d[int(44100 * (L + 1400) / 1000):int(44100 * (2 * L + 1400) / 1000)]
def spec(x):
    n = min(len(x), 1 << 17); X = np.abs(np.fft.rfft(x[:n] * np.hanning(n))) + 1; f = np.fft.rfftfreq(n, 1 / 44100); e = np.geomspace(60, 12000, 40)
    s = np.array([20 * np.log10(X[(f >= a) & (f < b)].mean()) for a, b in zip(e[:-1], e[1:])]); return s - s.mean()
os.makedirs(OUT, exist_ok=True); allp = dict(R.J); allp.update(W.EXTRA); bad = 0; n = 0
for name, (e, p, fig, ms, on) in allp.items():
    if e not in sys.argv[1:]: continue
    f = os.path.join(OUT, name + ".txt"); open(f, "w").write(R.script(name, e, p, fig, ms, []))
    subprocess.run([R.HOST, f, OUT], check=True, stdout=subprocess.DEVNULL, cwd=OUT); R.norm(os.path.join(OUT, name + ".wav"))
    now = seg(os.path.join(OUT, name + ".wav"), fig, ms)[0]; ref = seg(os.path.join(REV, name + ".wav"), fig, ms)[1]
    d = np.mean(np.abs(spec(now) - spec(ref))); n += 1
    if d > 2.0: bad += 1; print("DIFF %-22s %s %.1f dB" % (p, name, d))
print("checked %d, spectral difference > 2 dB: %d" % (n, bad))
