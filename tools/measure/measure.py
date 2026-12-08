#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound-quality measurements through the host simulator (2026-12-08). Repeatable numbers, not verdicts: listening is the user's.
usage: measure.py ABS_OUTDIR [ENG ..]   env NOTES=60,84,96 VEL=64 (hex, as the host reads it)
 per engine (its INIT preset, one part, no insert FX unless the preset has them):
  alias   a held note, FFT (Hann, 32768): power not on a harmonic of the note (+-4 bins), dB re the total; the worst such
          peak re the fundamental. Folded-back oscillator products show here (an INIT may still detune: read with that in mind)
  floor   no note: RMS dBFS and DC of 1 s of the whole mix (the 16-bit host WAV limits this to about -96 dBFS)
  tail    after note-off: ms until the 10 ms RMS falls 60 dB below the sustained level (the envelope's release)
 Writes OUT/measure.json and prints a table. Compare two builds by diffing the json."""
import json, os, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, os.path.join(ROOT, "tools/assistant")); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host"); SR = 44100
NAME = {"FMINI": "MINI", "FORMANT": "VOICE", "HY": "HYBRID"}
def run(script, tag, out):
    f = os.path.join(out, tag + ".txt"); open(f, "w").write(script)
    subprocess.run([HOST, f, out], capture_output=True, text=True, cwd=out); os.remove(f)
    w = wave.open(os.path.join(out, tag + ".wav")); x = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(float) / 32768
    return x.reshape(-1, 2).mean(1)
def spec(eng, name, note, out, tag):
    n = NAME.get(eng, eng); vel = os.environ.get("VEL", "64")
    s = "wait 600\nsound 0 %s %s\nwait 300\nwav %s.wav\nmidi 90 %02x %s\nwait 1400\nmidi 80 %02x 0\nwait 1600\nwavstop\n" % (n, name, tag, note, vel, note)
    return run(s, tag, out)
def alias(x, note):
    seg = x[int(0.5 * SR):int(0.5 * SR) + 32768]
    if len(seg) < 32768 or np.max(np.abs(seg)) < 1e-4: return None
    p = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2; f0 = 440 * 2 ** ((note - 69) / 12); bw = SR / 32768
    m = np.ones(len(p), bool); m[:int(40 / bw)] = False                       # below 40 Hz: DC and rumble, not aliasing
    k = 1
    while k * f0 < SR / 2:
        c = int(round(k * f0 / bw)); m[max(0, c - 4):c + 5] = False; k += 1
    fi = int(round(f0 / bw)); fund = p[max(0, fi - 4):fi + 5].max()
    return {"inharm_dB": round(10 * np.log10(p[m].sum() / p.sum() + 1e-30), 1), "worst_peak_dB": round(10 * np.log10(p[m].max() / fund + 1e-30), 1)}
def tail(x):
    w = 441; r = np.sqrt(np.add.reduceat(x ** 2, np.arange(0, len(x) - w, w)) / w); off = int(1.4 * SR / w) + 1   # (600 + 300 + 1400 ms in)
    base = r[off - 3:off].max() if off < len(r) else 0
    if base < 1e-4: return None
    thr = base * 1e-3
    for i in range(off, len(r)):
        if r[i] < thr: return int((i - off) * 10)
    return ">%d" % ((len(r) - off) * 10)
def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); d = W.dataset(); engs = sys.argv[2:] or sorted({r["sym"] for r in d})
    notes = [int(v) for v in os.environ.get("NOTES", "60,84,96").split(",")]; res = {}
    sil = run("wait 600\nwav sil.wav\nwait 1000\nwavstop\n", "sil", out)
    res["_floor"] = {"rms_dBFS": round(20 * np.log10(np.sqrt(np.mean(sil ** 2)) + 1e-12), 1), "dc": round(float(sil.mean()), 6)}
    print("silence: %s" % res["_floor"])
    print("%-8s %s" % ("engine", "  ".join("n%-3d inharm / worst" % n for n in notes) + "   tail ms(-60dB)"))
    for e in engs:
        rows = [r for r in d if r["sym"] == e and r["type"] == "INIT"] or [r for r in d if r["sym"] == e][:1]
        if not rows: continue
        nm = rows[0]["name"]; r = {"preset": nm}; line = []
        for n in notes:
            x = spec(e, nm, n, out, "m_%s_%d" % (e, n)); a = alias(x, n); r["n%d" % n] = a
            line.append("%+6.1f / %+6.1f" % (a["inharm_dB"], a["worst_peak_dB"]) if a else "      silent    ")
            if n == notes[0]: r["tail_ms"] = tail(x)
        res[e] = r; print("%-8s %s   %s" % (e, "   ".join(line), r["tail_ms"]), flush=True)
    json.dump(res, open(os.path.join(out, "measure.json"), "w"), indent=1)
if __name__ == "__main__": main()
