#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Preset duplicate review (2026-12-02): every preset of every engine rendered through the host simulator (the firmware itself) with ONE
figure, a feature vector per preset, a similarity score per pair, clusters, a keeper per cluster.
  tools/renders/dupes.py render ABSOLUTE_OUTDIR     one WAV per preset (name = engine-index.wav), a single host run   (./build.sh --host first)
  tools/renders/dupes.py doc    ABSOLUTE_OUTDIR     features, scores, docs/PRESET-DUPES.md
The figure: the note that SOUNDS at C3 (the preset's own TRANS taken off), held 1.4 s, released, 1.0 s of tail; DRUM: the eight lanes in turn, 0.35 s apart.
Nothing is removed by this tool: it only recommends."""
import os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
INST = {"HY": "HYBRID", "FMINI": "MINI", "FORMANT": "VOICE"}
DRUMNOTES = [0, 1, 2, 3, 4, 5, 6, 7]       # the host "midi" command on a DRUM part: the note mod 8 is the LANE (KICK .. BELL), not the GM map
def fname(r): return "%s-%03d" % (r["sym"], r["i"])
def script(r):
    """one preset, a fresh host (so no state of the presets before it, the drums' sends and tails above all, leaks into it)"""
    s = ["wait 600", "sound 0 %s %s" % (INST.get(r["sym"], r["sym"]), r["name"]), "wait 700", "wav %s.wav" % fname(r)]
    if r["sym"] == "DRUM":
        for n in DRUMNOTES: s += ["midi 90 %02x 64" % n, "wait 120", "midi 80 %02x 0" % n, "wait 230"]
        s += ["wait 800"]
    else:
        n = max(0, min(127, 48 - r["x"].get("P_TRANS", 0)))
        s += ["midi 90 %02x 64" % n, "wait 1400", "midi 80 %02x 0" % n, "wait 1000"]
        n2 = max(0, min(127, 60 - r["x"].get("P_TRANS", 0)))      # figure 2: an octave up, soft and short (velocity and keyboard response)
        s += ["midi 90 %02x 28" % n2, "wait 260", "midi 80 %02x 0" % n2, "wait 740"]
    return "\n".join(s + ["wavstop", ""])
def render(out):
    from concurrent.futures import ThreadPoolExecutor
    os.makedirs(out, exist_ok=True); d = W.dataset()
    def one(r):
        f = os.path.join(out, fname(r) + ".txt"); open(f, "w").write(script(r))
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    with ThreadPoolExecutor(4) as ex: list(ex.map(one, d))
    print("rendered", len(d), "presets into", out)

# ---- features -------------------------------------------------------------------------------------------------------------------
import wave
import numpy as np
FS = 44100
EDGES = np.geomspace(60, 16000, 33)                       # 32 log bands
def bands(x, fs=FS):
    """mean power per band (dB), x a mono excerpt: level taken out by the caller"""
    n = len(x)
    if n < 256: return np.full(len(EDGES) - 1, -90.0)
    sp = np.abs(np.fft.rfft(x * np.hanning(n))) ** 2; f = np.fft.rfftfreq(n, 1.0 / fs)
    out = np.empty(len(EDGES) - 1)
    for k in range(len(EDGES) - 1):
        m = (f >= EDGES[k]) & (f < EDGES[k + 1]); out[k] = sp[m].sum() if m.any() else 0.0
    return 10 * np.log10(out + 1e-3)
def features(path, drum):
    w = wave.open(path); n = w.getnframes(); ch = w.getnchannels()
    d = np.frombuffer(w.readframes(n), dtype=np.int16).astype(float).reshape(-1, ch); w.close()
    L, R = d[:, 0], d[:, -1]; M = (L + R) / 2; S = (L - R) / 2
    rms = float(np.sqrt((M ** 2).mean())) + 1e-9
    fr = 441 * 2                                           # 20 ms frames
    nf = len(M) // fr; e = np.sqrt((M[:nf * fr].reshape(nf, fr) ** 2).mean(1)) + 1e-9
    edb = 20 * np.log10(e / e.max()); t = np.arange(nf) * 0.02
    marks = [0.0, 0.02, 0.04, 0.08, 0.16, 0.32, 0.64, 1.0, 1.3, 1.5, 1.7, 2.0, 2.3] if not drum else [x * 0.25 for x in range(13)]
    env = np.array([max(-60.0, float(np.interp(m, t, edb))) for m in marks])
    if drum:
        sus = bands(M[:int(1.2 * FS)]); att = bands(M[:int(0.15 * FS)])
    else:
        sus = bands(M[int(0.35 * FS):int(1.35 * FS)]); att = bands(M[:int(0.12 * FS)])
    sus = sus - sus.max(); att = att - att.max()
    seg = M[int(0.35 * FS):int(1.35 * FS)] if not drum else M[:int(1.2 * FS)]
    cen = []
    for k in range(0, len(seg) - 2048, 1024):
        sp = np.abs(np.fft.rfft(seg[k:k + 2048] * np.hanning(2048))); f = np.fft.rfftfreq(2048, 1.0 / FS)
        cen.append(np.log2((f * sp).sum() / (sp.sum() + 1e-9) + 1.0))
    cen = np.array(cen) if cen else np.zeros(1)
    flat = float(np.mean(np.log(np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2 + 1e-6)) - np.log(np.mean(np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2) + 1e-6)) if len(seg) > 64 else 0.0
    wid = 10 * np.log10((S ** 2).mean() + 1e-6) - 10 * np.log10((M ** 2).mean() + 1e-6)
    if not drum and len(M) > int(3.3 * FS):
        b2 = M[int(2.43 * FS):int(2.68 * FS)]; s2 = bands(b2); s2 = s2 - s2.max()
        e2 = [max(-60.0, float(np.interp(m, t, edb))) for m in (2.4, 2.46, 2.52, 2.6, 2.7, 2.85, 3.1, 3.4)]
    else:
        s2 = sus.copy() if drum else np.full(32, -60.0); e2 = list(env[:8])
    return dict(s2=s2, e2=np.array(e2), sus=sus, att=att, env=env, mov=np.array([cen.mean(), cen.std()]), flat=flat, width=wid, level=20 * np.log10(rms))

if __name__ == "__main__":
    if sys.argv[1] == "render": render(sys.argv[2])

# ---- scores, clusters, the document ----------------------------------------------------------------------------------------------
import glob, pickle
def vec(f):
    sus = np.maximum(f["sus"], -60) / np.sqrt(32) * 1.0; att = np.maximum(f["att"], -60) / np.sqrt(32) * 0.6
    s2 = np.maximum(f["s2"], -60) / np.sqrt(32) * 0.6; env = f["env"] / np.sqrt(13) * 0.9; e2 = f["e2"] / np.sqrt(8) * 0.5
    mov = np.array([f["mov"][0] * 6, f["mov"][1] * 10]) / np.sqrt(2) * 0.7
    oth = np.array([max(-40, f["flat"]) * 0.5, max(-40, f["width"]) * 0.2]) / np.sqrt(2) * 0.5
    return np.concatenate([sus, att, s2, env, e2, mov, oth])
def score_of(dist): return float(np.clip(100.0 - 5.0 * dist, 0.0, 100.0))        # 0 apart = 100; 3 dB-ish RMS = 85; 5 = 75; 20 = 0
STRONG, MAYBE = 85.0, 75.0
def named_in_code():
    """(engine symbol, preset) pairs the app's own code picks by name: idea.c's PK(ENGINE, "NAME") sets, its kit pairs, app.c's startup presets.
    Dropping one needs that table edited (a PK entry that is not found is skipped; a missing kit falls back to the first)"""
    refs = set(); eng = {"MINI": "FMINI", "HYBRID": "HY", "VOICE": "FORMANT"}
    for p in glob.glob(os.path.join(ROOT, "app/ui/*.c")) + glob.glob(os.path.join(ROOT, "app/crystal/*.c")):
        t = open(p, errors="replace").read()
        for e, nm in re.findall(r'PK\((\w+),\s*"([^"]+)"\)', t): refs.add((eng.get(e, e), nm))
        for a_, b_ in re.findall(r'\{"([A-Z0-9 +\-]+)",\s*"([A-Z0-9 +\-]+)"\}', t): refs.add(("DRUM", a_)); refs.add(("DRUM", b_))
    t = open(os.path.join(ROOT, "app/app.c")).read()
    refs.add(("DRUM", "STUDIO KIT"))
    for nm in re.findall(r'PRESET0\[NT\] = \{([^}]*)\}', t)[0].replace('"', "").split(", "): refs.add(("*", nm.strip()))
    return refs
def iconic_names():
    t = open(os.path.join(HERE, "iconic.py")).read(); t = t[:t.index("# PROPHET (2026-12-02)")]
    return set(re.findall(r'"[\w-]+":\s*\("(\w+)",\s*"([^"]+)"', t))
def analyse(out):
    d = W.dataset(); F = [features("%s/%s.wav" % (out, fname(r)), r["sym"] == "DRUM") for r in d]
    V = np.array([vec(f) for f in F]); n = len(V)
    Dm = np.sqrt(((V[:, None, :] - V[None, :, :]) ** 2).sum(2)); np.fill_diagonal(Dm, 1e9)
    Sc = np.clip(100.0 - 5.0 * Dm, 0, 100)
    for i, r in enumerate(d):                                  # the INIT templates are starting points, never duplicates
        if r["type"] == "INIT" or r["name"].startswith("INIT"): Sc[i, :] = 0; Sc[:, i] = 0
    return d, F, Dm, Sc
def clusters(Sc, T):
    n = len(Sc); iu = np.dstack(np.triu_indices(n, 1))[0]; sv = Sc[iu[:, 0], iu[:, 1]]; order = np.argsort(-sv)
    cl = {i: [i] for i in range(n)}; where = list(range(n))
    for k in order:
        if sv[k] < T: break
        a, b = iu[k]; ca, cb = where[a], where[b]
        if ca == cb: continue
        if all(Sc[x, y] >= T for x in cl[ca] for y in cl[cb]):
            for x in cl[cb]: where[x] = ca
            cl[ca] += cl.pop(cb)
    return [sorted(v) for v in cl.values() if len(v) > 1]

TIER_CLOSE, TIER_SIM = 80.0, 70.0          # very close / close
def doc(out):
    d, F, Dm, Sc = analyse(out); n = len(d); code = named_in_code(); icon = iconic_names()
    cl = clusters(Sc, TIER_SIM)
    where = {}
    for ci, c in enumerate(cl):
        for i in c: where[i] = ci
    def prot(i):
        r = d[i]; why = []
        if (INST.get(r["sym"], r["sym"]), r["name"]) in icon or (r["sym"], r["name"]) in icon: why.append("iconic sound")
        if (r["sym"], r["name"]) in code or ("*", r["name"]) in code: why.append("named in the app's code")
        return why
    def bank(i):
        r = d[i]
        return (r["sym"] == "JUNO" and re.match(r"^[AB][1-8][1-8]$", r["name"]) is not None) or (r["sym"] == "PROPHET" and r["name"] not in W.HAND)
    rows = []; recs = []
    for ci, c in enumerate(cl):
        med = max(c, key=lambda i: (sum(Sc[i, j] for j in c if j != i)))
        keeper = sorted(c, key=lambda i: (0 if prot(i) else 1, 1 if bank(i) else 0, 0 if i == med else 1, i))[0]
        recs.append((ci, c, keeper))
    cls_of = {}
    with open(os.path.join(ROOT, "docs/preset-similarity.csv"), "w") as fh:
        fh.write("engine,preset,type,nearest_engine,nearest_preset,score,cluster,role,protected\n")
        keeper_of = {}
        for ci, c, k in recs:
            for i in c: keeper_of[i] = k
        for i, r in enumerate(d):
            j = int(np.argmax(Sc[i])); role = ""
            if i in where:
                k = keeper_of[i]; role = "KEEP" if i == k else ("remove? (very close)" if Sc[i, k] >= TIER_CLOSE else "remove? (close)")
                if i != k and prot(i): role = "keep (protected)"
            fh.write("%s,%s,%s,%s,%s,%.1f,%s,%s,%s\n" % (r["sym"], r["name"], r["type"], d[j]["sym"], d[j]["name"], Sc[i, j], where.get(i, ""), role, "; ".join(prot(i))))
    L = ["# Preset duplicate review (2026-12-02): which presets sound alike\n",
         "**Proposals only: nothing was removed.** Every one of the %d presets of all %d engines was rendered through the host simulator (the firmware itself) with one figure (`tools/renders/dupes.py`):" % (n, len(set(r["sym"] for r in d))),
         "a note that SOUNDS at C3 (the preset's own TRANSPOSE taken off) held 1.4 s and released, then a short soft note an octave up (velocity and keyboard response); DRUM kits: eight lane notes. The renders were compared on the spectrum of the held note and of the attack, the level envelope,",
         "how much the brightness moves, noisiness and stereo width (level itself is left out). **Not listened** (listening is yours); the score says how alike the *measurements* are, so a pair can be alike on this figure and differ on a chord, a bend or a long hold.\n",
         "**Score** = 100 - 5 x distance: 100 identical, 80+ very close (the two almost always sound like one preset), 70-80 close (same family of sound), under 60 different. Every preset's score against its nearest match (any engine) is in `docs/preset-similarity.csv` (columns: engine, preset, type, nearest, score, cluster, role).",
         "**Clusters**: presets that all score %d+ against each other (complete linkage, so no chains). **Keeper** per cluster: a protected preset first (an iconic sound, or named in the app's code), then one that is not a converted bank patch, then the most central; the others are *recommended for removal*, never removed here." % TIER_SIM,
         "Presets named in the app's code (a genre, idea or startup table) cannot be dropped without editing that table: marked.\n",
         "Total: **%d clusters, %d presets in them, %d recommended for removal** (%d of those very close).\n" % (len(cl), sum(len(c) for _, c, _ in recs), sum(len(c) - 1 for _, c, _ in recs),
              sum(1 for _, c, k in recs for i in c if i != k and Sc[i, k] >= TIER_CLOSE))]
    L.append("| # | Cluster (keeper first) | Engines | Type | Score vs keeper | Recommendation |"); L.append("|---|---|---|---|---|---|")
    for ci, c, k in sorted(recs, key=lambda t: -max(Sc[t[2], i] for i in t[1] if i != t[2])):
        others = [i for i in c if i != k]
        names = "**%s** (%s)" % (d[k]["name"], d[k]["sym"]) + "".join(", %s (%s)" % (d[i]["name"], d[i]["sym"]) for i in others)
        sc = ", ".join("%.0f" % Sc[i, k] for i in others); ty = "/".join(sorted(set(d[i]["type"] for i in c)))
        rm = [i for i in others if not prot(i)]; pr = [i for i in others if prot(i)]
        rec = ("remove " + ", ".join(d[i]["name"] for i in rm) if rm else "") + ("; keep (protected): " + ", ".join("%s [%s]" % (d[i]["name"], "/".join(prot(i))) for i in pr) if pr else "")
        if prot(k): rec += " (keeper: %s)" % "/".join(prot(k))
        L.append("| %d | %s | %s | %s | %s | %s |" % (ci + 1, names, "/".join(sorted(set(d[i]["sym"] for i in c))), ty, sc, rec.strip("; ")))
    L.append("\n## By engine: how many presets have a close match (score 70+ against any preset)\n")
    L.append("| Engine | Presets | With a match 70+ | Of those recommended for removal |"); L.append("|---|---|---|---|")
    for e in sorted(set(r["sym"] for r in d)):
        ix = [i for i, r in enumerate(d) if r["sym"] == e]; close = [i for i in ix if Sc[i].max() >= TIER_SIM]
        rmv = [i for i in ix if i in where and keeper_of[i] != i and not prot(i)]
        L.append("| %s | %d | %d | %d |" % (INST.get(e, e), len(ix), len(close), len(rmv)))
    L.append("\nSilent or near-silent on this figure (no tone to compare): " + ", ".join("%s %s" % (INST.get(d[i]["sym"], d[i]["sym"]), d[i]["name"]) for i in range(n) if F[i]["level"] < 30) + ".")
    L.append("\nLimits: one note and one soft note per preset; arps, patterns, chords, modulation wheel and long evolutions are not compared; a DRUM kit is heard through one eight-note figure. Where two presets are alike here but meant for different genres, keep both: the genre is yours to judge.")
    open(os.path.join(ROOT, "docs/PRESET-DUPES.md"), "w").write("\n".join(L) + "\n")
    pickle.dump((d, recs, Sc), open(os.path.join(out, "recs.pkl"), "wb"))
    print("clusters", len(cl), "recommended removals", sum(len(c) - 1 for _, c, _ in recs))
if __name__ == "__main__" and sys.argv[1] == "doc": doc(sys.argv[2])

def ab(out, floor=75.0):
    """one WAV per recommended removal scoring floor+ against its keeper: the KEEPER, a gap, then the one recommended for removal (same figure, one gain)"""
    import pickle, review as R
    d, recs, Sc = pickle.load(open(os.path.join(out, "recs.pkl"), "rb")); names = []; jobs = []
    def fig(r):
        n = max(0, min(127, 48 - r["x"].get("P_TRANS", 0)))
        return ["sound 0 %s %s" % (INST.get(r["sym"], r["sym"]), r["name"]), "wait 700"] + (
            sum([["midi 90 %02x 64" % k, "wait 120", "midi 80 %02x 0" % k, "wait 230"] for k in DRUMNOTES], []) + ["wait 800"] if r["sym"] == "DRUM"
            else ["midi 90 %02x 64" % n, "wait 1400", "midi 80 %02x 0" % n, "wait 1000"])
    for ci, c, k in recs:
        for i in c:
            if i != k and Sc[i, k] >= floor:
                nm = re.sub(r"[^a-z0-9]+", "-", ("ab-%s-vs-%s-%s" % (d[k]["name"], d[i]["name"], d[i]["sym"])).lower()).strip("-"); names.append((nm, Sc[i, k]))
                jobs.append((nm, ["wait 600", "wav %s.wav" % nm] + fig(d[k]) + ["wait 300"] + fig(d[i]) + ["wavstop", ""]))
    for nm, s in jobs:                                       # one fresh host a file: nothing of the other pairs leaks in
        f = os.path.join(out, nm + ".txt"); open(f, "w").write("\n".join(s) + "\n")
        subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    for nm, sc in names: R.norm(os.path.join(out, nm + ".wav"))
    print(len(names), "A/B files:", " ".join(n for n, _ in names))
if __name__ == "__main__" and sys.argv[1] == "ab": ab(sys.argv[2])
