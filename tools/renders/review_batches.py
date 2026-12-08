#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The preset review's remaining batches (2026-12-05, the user: "go ahead with all of them"): ENV 2 -> CUT (FENV), SLOPE 24 dB (S24), DRIVE (DRV),
COMPRESSOR (COMP), EQ, TEMPER (TMP), LFO 2 -> CUT (MOD): for every preset the scan (review_new.py) suggests one of them. Not here: UNISON (its own batch, applied),
FLANGER and OSC+ (not in the user's list). One rule table (values()) serves the render and the apply, so what was heard is what is written.
usage: review_batches.py render ABSOLUTE_OUTDIR   a sample of each feature: OFF half, gap, ON half (RMS-matched), one file a preset
       review_batches.py apply                    merges every preset's values into tools/preset_xt.json (then tools/gen_preset_xt.py)"""
import json, os, shutil, subprocess, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE)
import review_new as RN, review_wide as W
PID = W.PID; HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
FEATS = ("FENV", "S24", "DRV", "COMP", "EQ", "TMP", "MOD")
SRC = dict(LFO2=15, ENV2=18); DST = dict(CUT=2)
def values(r, only=None):
    """{param name: value} for a scan row: only the batches above (only=FEAT: just that one)"""
    t, v = r["type"], {}
    for k in r["sug"]:
        if only and k != only: continue
        if k == "FENV":
            a = dict(BASS=(0, 50, 25, 40, 36), BRASS=(40, 60, 70, 40, 28), LEAD=(5, 60, 55, 50, 24)).get(t, (0, 45, 15, 35, 40))
            v.update(P_EN2_ATK=a[0], P_EN2_DEC=a[1], P_EN2_SUS=a[2], P_EN2_REL=a[3], P_M5SRC=SRC["ENV2"], P_M5DST=DST["CUT"], P_M5AMT=a[4])
        elif k == "S24": v["P_FSLP"] = 1
        elif k == "DRV": v.update(P_FSLP=1, P_FDRV=35)
        elif k == "COMP":
            if t == "ACOUSTIC": v.update(P_CP_RAT=1, P_CP_THR=70, P_CP_MK=8)
            elif t == "BASS" or t == "PLUCK": v.update(P_CP_RAT=2, P_CP_THR=56, P_CP_MK=15)
            else: v.update(P_CP_RAT=1, P_CP_THR=64, P_CP_MK=10)
        elif k == "EQ": v.update(P_EQ_LO=2, P_EQ_MID=-1, P_EQ_HI=2)
        elif k == "TMP":
            w = r["why"][r["sug"].index("TMP")]
            v["P_TEMPER"] = 1 if "JUST" in w and "MEANTONE" not in w else 3 if "MEANTONE" in w else 5
        elif k == "MOD": v.update(P_LF2_RATE=28, P_LF2_WAVE=0, P_M6SRC=SRC["LFO2"], P_M6DST=DST["CUT"], P_M6AMT=22)
    return v
def rows():
    return [r for r in RN.build() if not r["remove"] and any(k in FEATS for k in r["sug"])]
def kind(r):
    t = r["type"]
    return "drums" if t == "ACOUSTIC" else "bass" if t == "BASS" else "chord" if t in ("PAD", "STRINGS", "ORGAN", "VOICE", "WIND", "FX") else "phrase"
def figure(k, tmp):
    o = []
    if k == "chord": return ["midi 90 30 64", "midi 90 34 64", "midi 90 37 64", "midi 90 3c 64", "wait 3000", "midi 80 30 0", "midi 80 34 0", "midi 80 37 0", "midi 80 3c 0", "wait 800"]
    notes, hold = {"bass": ([36, 36, 43, 39], 450), "phrase": ([60, 64, 67, 72], 300), "drums": ([36, 42, 38, 42, 36, 36, 38, 42], 200)}[k]
    for n in notes: o += ["midi 90 %02x 64" % n, "wait %d" % hold, "midi 80 %02x 0" % n, "wait 80"]
    return o + ["wait 600"]
def run(path, eng, name, k, setup):
    d = os.path.dirname(path); b = os.path.splitext(os.path.basename(path))[0]
    s = ["wait 600", "sound 0 %s %s" % (eng, name), "wait 150"] + setup + ["wait 150", "wav %s.wav" % b] + figure(k, 0) + ["wavstop", ""]
    f = os.path.join(d, b + ".txt"); open(f, "w").write("\n".join(s)); subprocess.run([HOST, f, d], check=True, stdout=subprocess.DEVNULL, cwd=d); os.remove(f)
    w = wave.open(path); n = w.getnframes(); ch, fr = w.getnchannels(), w.getframerate()
    a = np.frombuffer(w.readframes(n), dtype="<i2").astype(np.float32).reshape(-1, ch) / 32768.0; w.close(); os.remove(path); return a, fr
def render(out):
    os.makedirs(out, exist_ok=True); tmp = os.path.join(out, "_t"); os.makedirs(tmp, exist_ok=True); R = rows(); done = []
    for feat in FEATS:
        sel = [r for r in R if feat in r["sug"] and len(r["sug"]) == 1] or [r for r in R if feat in r["sug"]]
        sel = [x for x in sel if x["sym"] != "DRUM" or feat == "COMP"]
        step = max(1, len(sel) // 3); pick = sel[::step][:3]
        for r in pick:
            eng = W.INSTNAME.get(r["sym"], r["sym"]); on = ["par 0 %d %d" % (4096 + PID[p], x) for p, x in values(r).items()]
            a, fr = run(os.path.join(tmp, "a.wav"), eng, r["name"], kind(r), []); b, _ = run(os.path.join(tmp, "b.wav"), eng, r["name"], kind(r), on)
            rms = lambda x: float(np.sqrt(np.mean(x[np.abs(x).max(axis=1) > 1e-4] ** 2))) if np.any(np.abs(x) > 1e-4) else 1e-9
            g = rms(a) / rms(b); y = np.concatenate([a, np.zeros((int(fr * 0.6), a.shape[1]), np.float32), b * g]); y = y * (0.7 / max(1e-6, float(np.abs(y).max())))
            tag = "%s-%s-%s" % (feat.lower(), eng.lower(), r["name"].lower().replace(" ", "-").replace("/", "-"))
            o = wave.open(os.path.join(out, tag + ".wav"), "wb"); o.setnchannels(a.shape[1]); o.setsampwidth(2); o.setframerate(fr)
            o.writeframes((np.clip(y, -1, 1) * 32767).astype("<i2").tobytes()); o.close(); done.append(tag)
            print("%-48s gain on the ON half %+.1f dB  %s" % (tag, 20 * np.log10(g), values(r)))
    shutil.rmtree(tmp)
def _gate_one(job):
    """does feature f change the sound of the row? the mean |dB| difference of the two figures' spectra (60 log bands, 100 Hz..8 kHz), levels matched"""
    import tempfile
    r, f = job; eng = W.INSTNAME.get(r["sym"], r["sym"]); d = tempfile.mkdtemp(prefix="gate", dir=os.environ.get("GATE_TMP"))
    try:
        a, fr = run(os.path.join(d, "a.wav"), eng, r["name"], kind(r), [])
        b, _ = run(os.path.join(d, "b.wav"), eng, r["name"], kind(r), ["par 0 %d %d" % (4096 + PID[p], x) for p, x in values(r, f).items()])
    except Exception as e:
        return (r["sym"], r["name"], f, -1.0)
    finally: shutil.rmtree(d, ignore_errors=True)
    def sp(x):
        m = np.abs(np.fft.rfft(x.mean(axis=1))) ** 2; fq = np.fft.rfftfreq(x.shape[0], 1.0 / fr); e = np.geomspace(100, 8000, 61)
        return np.array([m[(fq >= e[i]) & (fq < e[i + 1])].sum() + 1e-12 for i in range(60)])
    sa, sb = sp(a), sp(b); sb = sb * (sa.sum() / sb.sum())
    return (r["sym"], r["name"], f, float(np.mean(np.abs(10 * np.log10(sa / sb)))))
GATE = os.path.join(ROOT, "app/build/review-batches/gate.json")
def gate():
    from multiprocessing import Pool
    R = rows(); jobs = [(r, f) for r in R for f in r["sug"] if f in ("FENV", "S24", "DRV", "MOD")]
    with Pool(max(1, (os.cpu_count() or 2) - 1)) as p: res = p.map(_gate_one, jobs, chunksize=4)
    os.makedirs(os.path.dirname(GATE), exist_ok=True); json.dump(res, open(GATE, "w")); print("gated %d: %d change the sound (>= 1 dB)" % (len(res), sum(1 for x in res if x[3] >= 1.0)))
def apply():
    p = os.path.join(ROOT, "tools/preset_xt.json"); d = json.load(open(p)); n = 0; cnt = {}
    gt = {(a, b, f): x for a, b, f, x in json.load(open(GATE))}
    for r in rows():
        v = {}
        for k in r["sug"]:
            if k in FEATS and (k not in ("FENV", "S24", "DRV", "MOD") or gt.get((r["sym"], r["name"], k), 0) >= 1.0): v.update(values(r, k))
        if not v: continue
        d.setdefault(r["sym"], {}).setdefault(r["name"], {}).update(v); n += 1
        for k in r["sug"]:
            if k in FEATS: cnt[k] = cnt.get(k, 0) + 1
    json.dump(d, open(p, "w"), indent=1); print("merged %d presets into preset_xt.json; by feature: %s" % (n, cnt))
if __name__ == "__main__":
    {"render": lambda: render(sys.argv[2]), "apply": apply, "gate": gate}[sys.argv[1]]()
