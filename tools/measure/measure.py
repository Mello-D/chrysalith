#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound-quality measurements through the host simulator (2026-12-08). Repeatable numbers, not verdicts: listening is the user's.
usage: measure.py ABS_OUTDIR [ENG ..]   env NOTES=60,84,96 VEL=64 (hex, as the host reads it)
 per engine (its INIT preset made clean: GENERIC and OVR below; one part):
  alias   a held note, FFT (4-term Blackman-Harris, 32768): power not on a harmonic of the note (+-4 bins), dB re the total; the worst such
          peak re the fundamental. Folded-back oscillator products show here (f0peaks > 1: the patch still spreads the pitch, so it is not clean yet)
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
# the clean patch: par ids (params.c) set after the INIT loads, then the note. Generic: DETUNE 44 = 0, VINTG 125 = 0, SPICE 126 = 0,
# DRIFT 73 = 127 (127 is 0 %). Per engine (its own slots 138..145, read from pdump): OVR. CLEAN=0 in the env leaves INIT as it is.
GENERIC = {44: 0, 125: 0, 126: 0, 73: 127}
OVR = {"SUPER": {138: 0, 139: 0, 140: 0},                              # SPREAD 0 (one pitch), SIDES, HPF off
       "ANALOG": {139: 0, 140: 0, 142: 127, 143: 0},                     # DTN 0, MIX 0 (osc 1 only), CUT open, RES 0
       "JUNO": {140: 0, 143: 127, 144: 0, 145: 0},                       # SUB 0, CUT, RES, CHOR off
       "PROPHET": {139: 0, 144: 0, 141: 127, 142: 0},                    # MIX 0 (osc A), DTN 0, CUT, RES
       "STRINGS": {138: 0, 140: 0, 141: 0, 142: 127, 143: 0},            # 8' only, ENS (the BBD chorus) 0, CUT open, RATE 0
       "WSEQ": {139: 127, 144: 127, 145: 0},                                # RATE 127: the sequence still (RATE 40 sweeps the wave: +-9 Hz sidebands)
       "DRIFT": {140: 0, 141: 0, 142: 0, 143: 0, 144: 0},
       "FMINI": {138: 127, 139: 0, 144: 0, 367: 0},                      # PM>FREQ 0 (INIT has the filter envelope modulate the pitch)
       "ACID": {139: 127, 140: 0, 141: 0, 144: 0},
       "LOFI": {141: 0, 142: 0, 143: 0, 144: 0, 145: 127},
       "FORMANT": {140: 0, 141: 0, 143: 0, 145: 0},                      # BREATH 0 (the noise)
       "WHEEL": {138: 0, 142: 0, 143: 0, 145: 0}}                         # REG 0 (INIT's REG 4 mixes the 16' and 5 1/3': the fundamental is an octave down), PERC off, CLICK 0, ROTR 0
# by design not a harmonic series (the alias column is not meaningful): struck or noisy or chaotic
# not clean yet (the patch itself is still not one plain oscillator, or the pitch is not the played note): read as unresolved
UNRESOLVED = set()   # (none now)
INHARM = {"DRUM", "NOISE", "KALIMBA", "MODAL", "ANIMAL", "OMNI", "GUITAR", "LOFI"}   # (LOFI: a chip: its aliasing is the sound)
def spec(eng, name, note, out, tag):
    n = NAME.get(eng, eng); vel = os.environ.get("VEL", "64")
    pars = {} if os.environ.get("CLEAN") == "0" else {**GENERIC, **OVR.get(eng, {})}
    ps = "".join("par 0 %d %d\n" % (k if k < 326 else 4096 + k, v) for k, v in pars.items())   # (patch settings 326 up: 4096 + id, as audit_params.py)
    s = "wait 600\nsound 0 %s %s\nwait 300\n" % (n, name) + ps + "wait 100\nwav %s.wav\nmidi 90 %02x %s\nwait 1400\nmidi 80 %02x 0\nwait 1600\nwavstop\n" % (tag, note, vel, note)
    return run(s, tag, out)
def alias(x, note):
    seg = x[int(0.5 * SR):int(0.5 * SR) + 32768]
    if len(seg) < 32768 or np.max(np.abs(seg)) < 1e-4: return None
    n_ = np.arange(len(seg)) * 2 * np.pi / len(seg); bh = 0.35875 - 0.48829 * np.cos(n_) + 0.14128 * np.cos(2 * n_) - 0.01168 * np.cos(3 * n_)
    p = np.abs(np.fft.rfft(seg * bh)) ** 2; f0 = 440 * 2 ** ((note - 69) / 12); bw = SR / 32768
    m = np.ones(len(p), bool); m[:int(40 / bw)] = False                       # below 40 Hz: DC and rumble, not aliasing
    k = 1
    while k * f0 < SR / 2:
        c = int(round(k * f0 / bw)); m[max(0, c - 6):c + 7] = False; k += 1
    fi = int(round(f0 / bw)); fund = p[max(0, fi - 6):fi + 7].max()
    lo, hi = int(f0 * 0.97 / bw), int(f0 * 1.03 / bw) + 1; q = p[lo:hi]; pk = int(((q[1:-1] > q[:-2]) & (q[1:-1] > q[2:]) & (q[1:-1] > fund * 0.01)).sum())
    return {"f0_peaks": pk, "inharm_dB": round(10 * np.log10(p[m].sum() / p.sum() + 1e-30), 1), "worst_peak_dB": round(10 * np.log10(p[m].max() / fund + 1e-30), 1)}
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
    print("%-8s %s" % ("engine", "  ".join("n%-3d inharm/worst/f0peaks" % n for n in notes) + "   tail ms(-60dB)"))
    for e in engs:
        rows = [r for r in d if r["sym"] == e and r["type"] == "INIT"] or [r for r in d if r["sym"] == e][:1]
        if not rows: continue
        nm = rows[0]["name"]; r = {"preset": nm}; line = []
        for n in notes:
            x = spec(e, nm, n, out, "m_%s_%d" % (e, n)); a = alias(x, n); r["n%d" % n] = a
            line.append("%+6.1f / %+6.1f /%d" % (a["inharm_dB"], a["worst_peak_dB"], a["f0_peaks"]) if a else "       silent      ")
            if n == notes[0]: r["tail_ms"] = tail(x)
        res[e] = r; print("%-8s %s   %s%s" % (e, "  ".join(line), r["tail_ms"], "   (inharmonic by design)" if e in INHARM else "   (UNRESOLVED: patch not clean)" if e in UNRESOLVED else ""), flush=True)
    json.dump(res, open(os.path.join(out, "measure.json"), "w"), indent=1)
if __name__ == "__main__": main()
