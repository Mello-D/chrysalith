#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The preset review's first batch (2026-12-05): unison pads and leads. One WAV a preset: the preset as it is, a gap, the same figure with unison
(PHASE EVEN, BLEND 70, DETUNE), the second half's level matched to the first by RMS over the whole figure (the gain is printed). Pads: UNI2 / UNI4
(P_VOICE 4 / 5, poly: a chord); mono leads: UNISON (P_VOICE 3: the old one-note unison stack, still one note at a time) with PHASE / BLEND; poly leads: UNI2.
usage: tools/renders/review_unison.py ABSOLUTE_OUTDIR   (./build.sh --host first). The values are first guesses for the ear; nothing is applied."""
import os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
VOICE, DETUNE, UPH, UBL = 4133, 4140, 4419, 4420
# (engine, preset, kind, voice mode, detune)   kind: pad (a chord) / lead (a legato phrase)
BATCH = [("ANALOG", "WARM PAD", "pad", 4, 40), ("ANALOG", "JUNO PAD", "pad", 4, 40), ("HYBRID", "NEON PAD", "pad", 5, 40), ("HYBRID", "POLY PAD", "pad", 4, 40),
         ("JUNO", "OUTRUN PAD", "pad", 4, 40), ("JUNO", "DREAM PAD", "pad", 4, 40), ("MINI", "WARM PAD", "pad", 4, 40), ("PROPHET", "P5 STRING PAD", "pad", 4, 40),
         ("STRINGS", "ENSEMBLE", "pad", 4, 40), ("VECTOR", "VS PAD", "pad", 4, 40),
         ("ANALOG", "FAT LEAD", "lead", 3, 30), ("HYBRID", "HOOVER", "lead", 3, 40), ("JUNO", "SAW LEAD 106", "lead", 3, 30), ("MINI", "TITAN", "lead", 3, 30),
         ("PROPHET", "P5 LEAD", "lead", 3, 30), ("MINI", "PULSE HERO", "lead", 3, 30), ("JUNO", "SYNTHWAVE LD", "lead", 3, 30)]
if len(sys.argv) > 2:                                  # a batch of your own: 'ENG:NAME:kind:mode:detune;...'
    BATCH = [(a, b, c, int(d), int(e)) for a, b, c, d, e in (x.split(':') for x in sys.argv[2].split(';'))]
def figure(kind):
    if kind == "pad":
        return ["midi 90 30 64", "midi 90 34 64", "midi 90 37 64", "wait 2200", "midi 80 30 0", "midi 80 34 0", "midi 80 37 0", "wait 700"]
    out = []
    for n in (60, 64, 67, 64):
        out += ["midi 90 %02x 64" % n, "wait 450", "midi 80 %02x 0" % n, "wait 60"]
    return out + ["wait 500"]
def render(path, eng, name, kind, setup):
    d = os.path.dirname(path); base = os.path.splitext(os.path.basename(path))[0]
    s = ["wait 600", "sound 0 %s %s" % (eng, name), "wait 150"] + setup + ["wait 150", "wav %s.wav" % base] + figure(kind) + ["wavstop", ""]
    f = os.path.join(d, base + ".txt"); open(f, "w").write("\n".join(s))
    subprocess.run([HOST, f, d], check=True, stdout=subprocess.DEVNULL, cwd=d); os.remove(f)
    w = wave.open(path); n = w.getnframes(); raw = w.readframes(n); ch, sw, fr = w.getnchannels(), w.getsampwidth(), w.getframerate()
    a = np.frombuffer(raw, dtype="<i2").astype(np.float32).reshape(-1, ch) / 32768.0; w.close(); os.remove(path); return a, fr
def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); tmp = os.path.join(out, "_t"); os.makedirs(tmp, exist_ok=True)
    for eng, name, kind, mode, det in BATCH:
        tag = "unison-%s-%s" % (eng.lower(), name.lower().replace(" ", "-"))
        a, fr = render(os.path.join(tmp, "a.wav"), eng, name, kind, [])
        b, _ = render(os.path.join(tmp, "b.wav"), eng, name, kind, ["par 0 %d %d" % (VOICE, mode), "par 0 %d %d" % (DETUNE, det), "par 0 %d 2" % UPH, "par 0 %d 70" % UBL])
        rms = lambda x: float(np.sqrt(np.mean(x[np.abs(x).max(axis=1) > 1e-4] ** 2))) if np.any(np.abs(x) > 1e-4) else 1e-9
        g = rms(a) / rms(b); db = 20 * np.log10(g)
        gap = np.zeros((int(fr * 0.6), a.shape[1]), np.float32); y = np.concatenate([a, gap, b * g])
        pk = float(np.abs(y).max()); y = y * (0.7 / pk)          # one gain for the whole file (the A/B stays exact)
        o = wave.open(os.path.join(out, tag + ".wav"), "wb"); o.setnchannels(a.shape[1]); o.setsampwidth(2); o.setframerate(fr)
        o.writeframes((np.clip(y, -1, 1) * 32767).astype("<i2").tobytes()); o.close()
        print("%-40s %-5s mode %d gain on the unison half %+.1f dB%s" % (tag, kind, mode, db, ""))
    import shutil; shutil.rmtree(tmp)
main()
