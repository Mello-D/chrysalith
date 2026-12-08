#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Renders the 2026-12-04 microtuning gap: TEMPER (id 4096 + P_TEMPER = 4421) per temperament, a C major chord (C E G) held, root C;
# then a check by FFT that the major third is where the temperament puts it.   usage: tools/renders/temper.py ABSOLUTE_OUTDIR   (./build.sh --host first)
import os, subprocess, sys, wave
import numpy as np
HOST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "app", "build", "host", "chrysalith_host")
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
TEMPER = 4421
NAMES = ["12tet", "just", "pythag", "meantone", "werck3", "rast"]
def run(name, notes, m):
    s = ["wait 600", "sound 0 ANALOG NEON SAW", "wait 100", "par 0 %d %d" % (TEMPER, m), "wait 100", "wav %s.wav" % name]
    s += ["midi 90 %02x 64" % n for n in notes] + ["wait 2500"] + ["midi 80 %02x 0" % n for n in notes] + ["wait 600", "wavstop", ""]
    f = os.path.join(out, name + ".txt"); open(f, "w").write("\n".join(s))
    subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
def freq(name):
    w = wave.open(os.path.join(out, name + ".wav")); r = w.getframerate(); ch = w.getnchannels()
    d = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(float).reshape(-1, ch)[:, 0]
    d = d[r // 2: r // 2 + 2 * r] * np.hanning(2 * r)
    sp = np.abs(np.fft.rfft(d, 8 * len(d))); fr = np.fft.rfftfreq(8 * len(d), 1 / r)
    k = (fr > 300) & (fr < 360)                     # the fundamental's band (a saw has sub-octave leakage)
    return fr[k][np.argmax(sp[k])]
for i, n in enumerate(NAMES):
    run("temper-" + n, [48, 52, 55], i)
    run("temper-E-" + n, [52], i)
    f = freq("temper-E-" + n)
    print("%-9s E4 %.2f Hz  %+.1f ct from 12-TET" % (n, f, 1200 * np.log2(f / 329.6276)))
