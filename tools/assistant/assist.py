#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant measurement (2026-12-06, v3): each word is run through the FIRMWARE's own code (host command "assist T WORD Q": the word
at position Q, -10..+10, live; edit.c as_run) on a spread of presets, one held note rendered each, and measured. Per word and preset:
does +5 / -5 move the sound the right way, and is the move steady from -10 to +10 (monotonic)? The measures: centroid, flatness, low share,
attack, tail (decay + release), punch (the hit against the sustain), presence (2-5 kHz share), inharmonic share (energy between the harmonics:
detune, chorus), pitch wobble (cents), motion, width, crest.
usage: tools/assistant/assist.py ABSOLUTE_OUTDIR scan [WORD ...]     every word (or those) over the spread at -10 -5 +5 +10, a table
       tools/assistant/assist.py ABSOLUTE_OUTDIR new                 (scan over the 10 newer engines only)"""
import json, math, os, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
T = json.load(open(os.path.join(HERE, "words.json")))
SET = [("JUNO", "JUNO 106 PAD", "JUNO", 60), ("DIGITAL", "RHODES", "DIGITAL", 60), ("FM6", "SOFT PAD", "FM6", 60), ("PHASE", "CZ LEAD", "PHASE", 60),
       ("PLAITS", "TIDES LEAD", "PLAITS", 60), ("STRINGS", "SOLINA", "STRINGS", 60), ("HYBRID", "POLY PAD", "HY", 60), ("MINI", "MINI LEAD", "FMINI", 60),
       ("ACID", "ACID LINE", "ACID", 48), ("DRIFT", "DRIFT PAD", "DRIFT", 60), ("LOFI", "GAME LEAD", "LOFI", 60), ("VPS", "VPS LEAD", "VPS", 60),
       ("ANALOG", "WARM PAD", "ANALOG", 60), ("GUITAR", "CLEAN ELEC", "GUITAR", 52)]
SET2 = [('ANIMAL', 'CARDINAL', 'ANIMAL', 60), ('VOICE', 'AIR CHOIR', 'FORMANT', 60), ('KALIMBA', 'MUTED TINE', 'KALIMBA', 60), ('MODAL', 'CELESTA', 'MODAL', 60), ('NOISE', 'RISER', 'NOISE', 60), ('OMNI', 'AUTO DARK', 'OMNI', 60), ('TERRAIN', 'FOLD DRONE', 'TERRAIN', 60), ('VECTOR', 'STRING VS', 'VECTOR', 60), ('WHEEL', 'REGGAE ORG', 'WHEEL', 60), ('WSEQ', 'BELL STEPS', 'WSEQ', 60)]
FS = 44100
HOSTENG = {"FMINI": "MINI", "HY": "HYBRID", "FORMANT": "VOICE"}   # (the dataset's symbol, the host's engine name)
def script(eng, name, note, word, q, wav):
    eng = HOSTENG.get(eng, eng)
    cmd = ["assist 0 %s %d apply" % (word, q)] if word else []
    return "\n".join(["wait 600", "sound 0 %s %s" % (eng, name), "wait 300"] + cmd + ["wait 100", "wav %s.wav" % wav,
         "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""])
def run(args):
    out, tag, eng, name, note, word, q = args
    f = os.path.join(out, tag + ".txt"); open(f, "w").write(script(eng, name, note, word, q, tag))
    subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
def load(p):
    w = wave.open(p); return np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).astype(float) / 32768
def env_of(m, ms=5):
    k = int(FS * ms / 1000); return np.sqrt(np.convolve(m * m, np.ones(k) / k, "same"))
def measure(x, note):
    """the measures of one render (a note held 1.2 s then released)"""
    m = x.mean(1); fs = FS; a0, a1 = int(.35 * fs), int(1.2 * fs); sus = m[a0:a1]
    S = np.abs(np.fft.rfft(sus * np.hanning(len(sus)))) ** 2 + 1e-18; fr = np.fft.rfftfreq(len(sus), 1 / fs)
    band = (fr > 100) & (fr < 10000)
    cen = (S * fr).sum() / S.sum(); flat = math.exp(np.mean(np.log(S[band]))) / np.mean(S[band]); low = S[fr < 250].sum() / S.sum()
    pres = S[(fr > 2000) & (fr < 5000)].sum() / (S[band].sum() + 1e-18)
    # inharmonic share: energy of 100..5000 Hz more than 30 cents from a harmonic of the note
    f0 = 440 * 2 ** ((note - 69) / 12); b = (fr > 100) & (fr < 5000); h = np.maximum(np.round(fr[b] / f0), 1)
    cents = np.abs(1200 * np.log2(np.maximum(fr[b], 1e-9) / (h * f0))); inh = S[b][cents > 30].sum() / (S[b].sum() + 1e-18)
    env = env_of(m); pk = env[:int(1.2 * fs)].max() or 1e-9; on = int(np.argmax(env > .05 * pk))
    a = int(np.argmax(env > .1 * pk)); bb = int(np.argmax(env > .9 * pk)); attack = max(bb - a, 1) / fs * 1000
    hit = env[on:on + int(.12 * fs)].max(); body = np.sqrt((m[a0:int(1.0 * fs)] ** 2).mean()) + 1e-12; punch = hit / body
    off = int(.6 * fs) + 1200 * fs // 1000; tail = env[off:]; rel = (np.argmax(tail < pk * .03) if (tail < pk * .03).any() else len(tail)) / fs * 1000
    pi = int(np.argmax(env[:int(1.2 * fs)])); dec = env[pi:int(1.2 * fs)]; dms = (np.argmax(dec < pk * .5) if (dec < pk * .5).any() else len(dec)) / fs * 1000
    tail_ms = rel + dms
    l, r = x[a0:a1, 0], x[a0:a1, 1]; width = 1 - (np.corrcoef(l, r)[0, 1] if l.std() > 0 and r.std() > 0 else 1.0)
    n = int(.03 * fs); fr_ = [sus[i:i + n] for i in range(0, len(sus) - n, n)]; amp = np.array([math.sqrt((q ** 2).mean()) + 1e-12 for q in fr_])
    cs = np.array([((np.abs(np.fft.rfft(q * np.hanning(n))) ** 2) * np.fft.rfftfreq(n, 1 / fs)).sum() / ((np.abs(np.fft.rfft(q * np.hanning(n))) ** 2).sum() + 1e-18) for q in fr_])
    motion = amp.std() / amp.mean() + cs.std() / (cs.mean() + 1e-9)
    crest = np.abs(m[:int(1.2 * fs)]).max() / (math.sqrt((m[:int(1.2 * fs)] ** 2).mean()) + 1e-12)
    # pitch wobble: the strongest spectral peak within +-100 cents of f0 or its octaves, tracked over the sustain (cents, trend removed)
    wob = 0.0; N = 4096; ser = []
    for st in range(a0, a1 - N, 512):
        sp = np.abs(np.fft.rfft(m[st:st + N] * np.hanning(N))); ff = np.fft.rfftfreq(N, 1 / fs); best = None
        for k in (1, 2, 4):
            lo, hi = f0 * k * 2 ** (-100 / 1200), f0 * k * 2 ** (100 / 1200)
            ix = np.where((ff > lo) & (ff < hi))[0]
            if len(ix) < 3: continue
            j = ix[np.argmax(sp[ix])]
            if best is None or sp[j] > best[0]: best = (sp[j], j, k)
        if best and best[0] > 1e-4 and 0 < best[1] < len(sp) - 1:
            j = best[1]; y0, y1, y2 = np.log(sp[j - 1] + 1e-12), np.log(sp[j] + 1e-12), np.log(sp[j + 1] + 1e-12)
            d = max(-.5, min(.5, .5 * (y0 - y2) / (y0 - 2 * y1 + y2 + 1e-12))); ser.append(1200 * math.log2((j + d) * fs / N / (f0 * best[2])))
    if len(ser) > 8:
        t = np.arange(len(ser)); res = np.array(ser) - np.polyval(np.polyfit(t, ser, 1), t); wob = float(res.std())
    tot = S.sum() + 1e-18; bands = [(0, 250), (250, 600), (600, 1500), (1500, 4000), (4000, 8000), (8000, 20000)]
    bnd = {"b%d" % i: 10 * math.log10(S[(fr >= a) & (fr < b)].sum() / tot + 1e-7) for i, (a, b) in enumerate(bands)}
    return dict(**bnd, crest=crest, motion=motion, centroid=cen, flat=flat, low=low, attack=attack, release=rel, tail=tail_ms, width=width, punch=punch,
                pres=pres, inharm=inh, wob=wob, rms=math.sqrt((m ** 2).mean()))
# a measure's smallest change that counts: ("rel", fraction) or ("abs", amount)
SIG = {"crest": ("rel", .05), "motion": ("rel", .1), "centroid": ("rel", .05), "flat": ("rel", .1), "low": ("rel", .1), "attack": ("rel", .15),
       "release": ("rel", .1), "tail": ("rel", .1), "width": ("abs", .03), "punch": ("rel", .1), "pres": ("rel", .1), "inharm": ("abs", .03),
       "wob": ("abs", 1.0), "rms": ("rel", .1), **{"b%d" % i: ("abs", 1.5) for i in range(6)}}
def score(metric, b, m):
    k, t = SIG[metric]; return (m[metric] - b[metric]) / t if k == "abs" else (m[metric] / (b[metric] + 1e-12) - 1) / t
def verdict(sc, d): return "+" if sc * d > 1 else "x" if sc * d < -1 else "="
EDGES = np.geomspace(80, 12000, 25)
def shape(x):
    """(24 band levels in dB over the sustain, the envelope in dB per 20 ms, the level 0..0.9 s, the body level 0.5..1.1 s in dB) of a render"""
    m = x.mean(1); fs = FS; sus = m[int(.35 * fs):int(1.2 * fs)]; P = np.abs(np.fft.rfft(sus * np.hanning(len(sus)))) ** 2; f = np.fft.rfftfreq(len(sus), 1 / fs)
    spec = np.array([10 * math.log10(P[(f >= a) & (f < b)].sum() + 1e-12) for a, b in zip(EDGES[:-1], EDGES[1:])])
    n = int(.02 * fs); mm = m[:int(2.6 * fs)]; env = np.array([20 * math.log10(math.sqrt((mm[i:i + n] ** 2).mean()) + 1e-6) for i in range(0, len(mm) - n, n)])
    lvl = 20 * math.log10(math.sqrt((m[:int(.9 * fs)] ** 2).mean()) + 1e-9); body = 20 * math.log10(math.sqrt((m[int(.5 * fs):int(1.1 * fs)] ** 2).mean()) + 1e-9)
    return spec, env, lvl, body
def dist(a, b):
    """how different two renders sound at the same loudness: (mean band difference dB, mean envelope difference dB): calibrated on the user's listening, 2026-12-06:
    a clear change is 6 or more bands (or 4 envelope); 2.5 / 3 is marginal; under that nothing was heard"""
    d = b[0] - a[0]; d = d - d.mean(); n = min(len(a[1]), len(b[1])); ea = a[1][:n] - a[1][:n].mean(); eb = b[1][:n] - b[1][:n].mean()
    return float(np.abs(d).mean()), float(np.abs(eb - ea).mean())
def tier(dd, special=0.0):
    return 2 if dd[0] >= 6 or dd[1] >= 4 or special >= 2 else 1 if dd[0] >= 2.5 or dd[1] >= 3 or special >= 1 else 0
def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); mode = sys.argv[2] if len(sys.argv) > 2 else "scan"
    sset = SET2 if mode == "new" else SET + SET2; words = [w for w in sys.argv[3:] if w in T["words"]] or list(T["words"])
    Q = (-10, -5, 5, 10); jobs = []
    for eng, name, sym, note in sset:
        jobs.append((out, "%s-base" % sym, eng, name, note, None, 0))
        for w in words:
            for q in Q: jobs.append((out, "%s-%s-%+d" % (sym, w, q), eng, name, note, w, q))
    with ThreadPoolExecutor(6) as ex: list(ex.map(run, jobs))
    res = {w: [] for w in words}
    for eng, name, sym, note in sset:
        xb = load(os.path.join(out, sym + "-base.wav")); b = measure(xb, note); sb = shape(xb)
        for w in words:
            metric, d = T["expect"][w]; row = {}
            for q in Q:
                x = load(os.path.join(out, "%s-%s-%+d.wav" % (sym, w, q))); m = measure(x, note); sh = shape(x); dd = dist(sb, sh)
                sc = score(metric, b, m) * (1 if q > 0 else -1)          # along the word's own direction (negative q: flipped)
                sp = 0.0
                if metric == "width": sp = abs(m["width"] - b["width"]) / .15
                if metric in ("inharm", "wob"): sp = abs(sc) / (4.0 if metric == "inharm" else 3.0)
                row[q] = dict(tier=tier(dd, sp), D=dd, sc=sc * d, lvl=sh[2] - sb[2], vanish=(sh[3] < sb[3] - 18), right=verdict(score(metric, b, m) * (1 if q > 0 else -1), d))
            res[w].append((sym, row))
    for f in os.listdir(out):                    # (the renders are some 1.4 GB: gone once measured)
        if f.endswith(".wav") or f.endswith(".txt"): os.remove(os.path.join(out, f))
    n = len(sset); print("word      +5 clear/marg/none   +10 clear/marg/none | wrong@5  loud>6dB  vanish@10  weaker@10   (of %d presets; LESS side: -5 clear/marg/none)" % n)
    for w in words:
        r = res[w]; t = lambda q: [sum(1 for _, x in r if x[q]["tier"] == k) for k in (2, 1, 0)]
        wrong = sum(1 for _, x in r if x[5]["tier"] and x[5]["right"] == "x"); loud = sum(1 for _, x in r if abs(x[10]["lvl"]) > 6 or abs(x[-10]["lvl"]) > 6)
        van = sum(1 for _, x in r if x[10]["vanish"] or x[-10]["vanish"]); weak = sum(1 for _, x in r if x[10]["tier"] < max(x[5]["tier"], 1) or (x[10]["tier"] == 1 and x[5]["tier"] == 1 and x[10]["D"][0] < 1.3 * x[5]["D"][0]))
        print("%-9s  %2d/%2d/%2d          %2d/%2d/%2d    | %2d      %2d        %2d        %2d      LESS -5: %2d/%2d/%2d" % (w, *t(5), *t(10), wrong, loud, van, weak, *t(-5)))
    json.dump({w: [(sym, {str(q): dict(tier=v["tier"], D=v["D"], lvl=v["lvl"], vanish=bool(v["vanish"]), right=v["right"]) for q, v in row.items()}) for sym, row in res[w]] for w in words}, open(os.path.join(out, "scan.json"), "w"))
if __name__ == "__main__":
    main()
