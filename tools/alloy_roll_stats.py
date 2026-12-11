#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ALLOY RANDOM's quality check (2026-12-11): roll seeds of a TYPE on the host, hold a note, and score what comes out:
MOVE (how much the brightness wanders over the note: std of the spectral centroid over 200 ms windows / its mean),
RICH (how many partials stand within 30 dB of the loudest up to 8 kHz), LEVEL (rms), and DULL = MOVE < 0.04 and RICH < 12.
usage: tools/alloy_roll_stats.py [TYPE 0..7] [N seeds] [first seed]"""
import os, subprocess, sys, wave, struct, tempfile
import numpy as np
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); H = R + "/app/build/host"
def score(ty, seed, size, note=0x39, hold=2400):
    L = ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300", "par 0 4601 %d" % ty, "par 0 353 %d" % size, "par 0 352 %d" % seed, "wait 100",
         "wav st.wav", "midi 90 %x 64" % note, "wait %d" % hold, "midi 80 %x 0" % note, "wait 300"]
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(L) + "\n")
        subprocess.run([H + "/chrysalith_host", d + "/s.txt", H], capture_output=True, timeout=120)
    w = wave.open(H + "/st.wav"); n = w.getnframes()
    x = np.array(struct.unpack("<%dh" % (n * w.getnchannels()), w.readframes(n)), float)[::2]
    sr = 44100; a = int(0.1 * sr); x = x[a:a + int(hold / 1000 * sr)]
    if len(x) < sr or x.std() < 1: return None
    cs = []
    for i in range(0, len(x) - 8820, 8820):
        y = x[i:i + 8820] * np.hanning(8820); S = np.abs(np.fft.rfft(y)); f = np.fft.rfftfreq(8820, 1 / sr)
        cs.append((S * f).sum() / max(S.sum(), 1e-9))
    move = float(np.std(cs) / max(np.mean(cs), 1))
    y = x[int(0.3 * sr):int(0.3 * sr) + 32768] * np.hanning(32768); S = np.abs(np.fft.rfft(y)); f = np.fft.rfftfreq(32768, 1 / sr)
    S = S[f < 8000]; pk = S.max()
    # partial count: local maxima within 30 dB of the loudest
    loc = (S[1:-1] > S[:-2]) & (S[1:-1] > S[2:]) & (S[1:-1] > pk * 0.0316)
    return move, int(loc.sum()), float(x.std())
def main():
    types = [int(sys.argv[1])] if len(sys.argv) > 1 else range(8)
    N = int(sys.argv[2]) if len(sys.argv) > 2 else 24; first = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    for ty in types:
        rows = []
        for k in range(N):
            seed = first + k * 41; size = 3 + (seed * 7) % 6
            r = score(ty, seed, size)
            if r: rows.append(r)
        if not rows: continue
        m = np.array(rows); dull = ((m[:, 0] < 0.04) & (m[:, 1] < 12)).mean()
        print("type %d: n %d  MOVE median %.3f (p10 %.3f)  RICH median %d (p10 %d)  rms median %d  DULL %.0f%%" %
              (ty, len(m), np.median(m[:, 0]), np.percentile(m[:, 0], 10), np.median(m[:, 1]), np.percentile(m[:, 1], 10), np.median(m[:, 2]), 100 * dull))
if __name__ == "__main__": main()
