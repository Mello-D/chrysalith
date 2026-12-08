#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The nine gems x the 29 effects, measured (DESIGN.md §1.5.2): how far each gem moves an effect from the plain effect
# (impact), and how far the gems are from each other on the same effect (uniqueness).
#   tools/renders/gem_matrix.py render OUT [EFFECT ...]   (after ./build.sh --host; renders OUT/<effect>/*.wav, shaped and plain)
#   tools/renders/gem_matrix.py analyse OUT                (OUT/matrix.json, OUT/matrix.txt)
#   tools/renders/gem_matrix.py tour OUT EFFECT ...        (OUT/tour-<effect>.wav: the clean sound, then each gem at 100, 0.6 s apart)
# demo.txt's loop (CHORDS, BASS, LEAD recorded, 90 BPM) under one gem on all three tracks, one effect on its knob (AGE K3
# or IMPURITY K4; the other knob 0) at 40 and 100 (two amounts), chosen with FX held and the gem changed with FX held
# (the effect and amount kept, §1.5.4). Two bars from the play start, level-matched by RMS (not peak), compared as
# log-spectrograms (mid and side) in dB. plain = CHRYS_SHAPE_OFF (no gem shaping, no character).
import json, os, subprocess, sys, wave
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BAR = 2667                                   # demo.txt: 90 BPM
GEMS = ["DIAMOND", "BISMUTH", "OBSIDIAN", "STIBNITE", "TOURMALINE", "BLACK OPAL", "PYRITE", "AMETHYST", "CALCITE"]
AMOUNTS = {"mid": 10, "high": 25}            # detents: 4 an amount step -> 40 and 100
FX = ["DELAY", "SHIMMER", "PLAY OF COLOUR", "GRANULAR", "RESONATOR", "CHORUS", "PHASER", "AUTO-PAN", "HARMONY",
      "VOICING", "OCTAVE", "NOTE REPEATS", "NOTE SCATTER", "STRUM", "TAPE SATURATION", "CASSETTE", "VINYL", "TAPE STOP",
      "BITCRUSH", "DOWNSAMPLE", "AM RADIO", "OLD PHONE", "LOW-PASS", "OVERDRIVE", "AMP", "SPUTTER FUZZ", "RING MOD",
      "PITCH WOBBLE", "LOOSE TIMING"]
NAGE = 14
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
FS = 44100


def tag(s):
    return s.lower().replace(" ", "").replace("-", "")


def script(e):
    demo = open(os.path.join(ROOT, "app/tests/demo.txt")).read().splitlines()
    cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-"))
    s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
    sel = [2]
    out = []

    def track(to):
        if to != sel[0]:
            s.append("turn ALGO %d" % (to - sel[0]))
            sel[0] = to

    def all3(f):
        for t in (0, 1, 2):
            track(t)
            f(t)

    # every track on DIAMOND by K1 alone: its own two effects (DELAY 0, OVERDRIVE 23), amounts 0
    def to_diamond(t):
        s.extend(["turn K1 %d 150" % {0: 1, 1: 2, 2: 4}[t], "wait 300"])   # (the power-on gems CALCITE, AMETHYST, OPAL: K1 wraps)
    all3(to_diamond)
    cur = 0
    knob = "K3" if e < NAGE else "K4"
    first, n = (0, NAGE) if e < NAGE else (NAGE, 29 - NAGE)
    start = 0 if e < NAGE else 23

    def choose(t):
        d = (e - first) - (start - first)
        d = (d + n // 2) % n - n // 2 if n else d
        if d:
            s.extend(["press FX", "turn %s %d 150" % (knob, d), "wait 300", "release FX", "wait 30"])
        s.append("expect fx%s %d" % (knob[1], e))
    all3(choose)

    def gem_to(g):
        nonlocal cur
        if g == cur:
            return
        for t in (0, 1, 2):
            track(t)
            s.extend(["press FX", "turn K1 %d 150" % (g - cur), "wait 300", "release FX", "wait 300"])
            s.append("expect crystal %d" % g)
        cur = g

    def rec(name):
        s.extend(["tap PLAY", "wav " + name, "wait %d" % (2 * BAR), "tap PLAY", "wait 2500", "wavstop", "wait 300"])
        out.append(name)

    for g in range(9):                                     # the clean gem, amount 0
        gem_to(g)
        rec("%d-clean.wav" % g)
    have = 0
    for lab, d in AMOUNTS.items():
        def amt(t):
            s.extend(["turn %s %d 150" % (knob, d - have), "wait 500", "expect ctl%d %d" % (1 if e < NAGE else 2, 4 * d)])
        all3(amt)
        have = d
        for g in range(9):
            gem_to(g)
            rec("%d-%s.wav" % (g, lab))
    return s, out


def render(od, effects):
    for e in effects:
        for plain in (0,):      # (1: CHRYS_SHAPE_OFF's plain, crashes in the host: 2026-12-08)
            d = os.path.join(od, tag(FX[e]) + ("_plain" if plain else ""))
            os.makedirs(d, exist_ok=True)
            s, out = script(e)
            sp = os.path.join(d, "script.txt")
            open(sp, "w").write("\n".join(s) + "\n")
            env = dict(os.environ)
            if plain:
                env["CHRYS_SHAPE_OFF"] = "1"
            r = subprocess.run([HOST, sp, d], capture_output=True, text=True, env=env)
            bad = [l for l in r.stdout.splitlines() + r.stderr.splitlines() if "FAIL" in l and "nev0" not in l and not l.startswith("host:")]
            print(FX[e], "plain" if plain else "shaped", "FAIL: " + "; ".join(bad) if bad else "ok", flush=True)


def load(p):
    w = wave.open(p)
    x = np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, 2).astype(np.float64)
    return x / 32768.0


NF, HOP = 2048, 1024
AVG = 4
WIN = np.hanning(NF)
# 24 log-spaced bands 80 Hz .. 16 kHz
EDGES = np.geomspace(80, 16000, 25)
BIN = np.fft.rfftfreq(NF, 1.0 / FS)
BANDS = [np.where((BIN >= EDGES[i]) & (BIN < EDGES[i + 1]))[0] for i in range(24)]


def feat(x, n):
    """(mid, side) spectrograms in dB: 24 bands (1/3 octave), ~ 100 ms frames (power-averaged), RMS-matched"""
    x = x[:n]
    r = np.sqrt(np.mean(x ** 2)) + 1e-9
    x = x / r                                              # RMS-matched, not peak (the level rule)
    out = []
    for ch in ((x[:, 0] + x[:, 1]) * 0.5, (x[:, 0] - x[:, 1]) * 0.5):
        nfr = (len(ch) - NF) // HOP
        F = np.array([np.abs(np.fft.rfft(ch[i * HOP:i * HOP + NF] * WIN)) ** 2 for i in range(nfr)])
        B = np.stack([F[:, b].sum(1) for b in BANDS], 1)
        B = B[:len(B) // AVG * AVG].reshape(-1, AVG, 24).mean(1)
        out.append(10 * np.log10(B + 1e-12))
    return out


def dist(fa, fb, kind="b"):
    """kind b (broad): mean |dB| of the MID over 8 bands (1.5 oct) and ~100 ms frames, where either is within 40 dB of the
    loudest; n (narrow): the mean of the top 10 % |dB| of the mid's 24 band-frames (a narrow resonance shows); w (width):
    mean |dB| of the side-to-mid energy ratio per frame (the side alone is noisy even between two clean gems, so it is not
    mixed into b)"""
    a, b = fa[0], fb[0]
    top = max(a.max(), b.max())
    if kind == "w":
        r = lambda f: 10 * np.log10((10 ** (f[1] / 10)).sum(1) + 1e-12) - 10 * np.log10((10 ** (f[0] / 10)).sum(1) + 1e-12)
        return float(np.abs(r(fa) - r(fb)).mean())
    m = np.maximum(a, b) > top - 40
    if not m.any():
        return 0.0
    if kind == "n":
        d = np.sort(np.abs(a - b)[m])
        return float(d[int(len(d) * 0.9):].mean())
    p = lambda z: 10 * np.log10((10 ** (z / 10)).reshape(len(z), 8, 3).sum(2) + 1e-12)
    pa, pb = p(a), p(b)
    mm = np.maximum(pa, pb) > top + 4.8 - 40
    return float(np.abs(pa - pb)[mm].mean()) if mm.any() else 0.0


def analyse(od):
    """per effect and amount: vs_clean[kind][g] (how far gem g's sound moves from its own clean sound) and M[kind][a][b]
    (gem a vs gem b on the same effect), kind b / n / w (dist). (CHRYS_SHAPE_OFF's plain run crashes in the host as of
    2026-12-08, so no plain reference.)"""
    res = {}
    for e, name in enumerate(FX):
        base = os.path.join(od, tag(name))
        if not os.path.exists(os.path.join(base, "0-high.wav")):
            continue
        W = {lab: [load(os.path.join(base, "%d-%s.wav" % (g, lab))) for g in range(9)] for lab in ("clean", "mid", "high")}
        n = min(int(5.7 * FS), min(len(x) for v in W.values() for x in v))   # (the two bars and a little tail: later the play drifts)
        F = {lab: [feat(x, n) for x in v] for lab, v in W.items()}
        out = {}
        for lab in ("mid", "high"):
            out[lab] = {k: {"vs_clean": [dist(F[lab][g], F["clean"][g], k) for g in range(9)],
                            "M": [[dist(F[lab][a], F[lab][b], k) if a != b else 0.0 for b in range(9)] for a in range(9)]}
                        for k in "bnw"}
        out["clean"] = {k: [[dist(F["clean"][a], F["clean"][b], k) if a != b else 0.0 for b in range(9)] for a in range(9)]
                        for k in "bnw"}
        res[name] = out
    json.dump(res, open(os.path.join(od, "matrix.json"), "w"))
    return res


def report(res, od):
    L = []
    for k, kn in (("b", "broad (mid, 1.5-octave bands)"), ("n", "narrow (worst 10 % of 1/3-octave band-frames)"), ("w", "width (side/mid)")):
        fl = np.mean([np.array(o["clean"][k])[np.triu_indices(9, 1)].mean() for o in res.values()])
        L.append("##### %s: floor (two gems, no effect) %.2f dB" % (kn, fl))
        for lab in ("mid", "high"):
            L.append("== amount %s: gem's move from its own clean sound, dB | nearest other gem, dB ==" % ("40" if lab == "mid" else "100"))
            L.append("effect".ljust(17) + "mean " + " ".join(g[:5].ljust(5) for g in GEMS) + " | " + " ".join(g[:5].ljust(5) for g in GEMS))
            for name, o in res.items():
                d = o[lab][k]
                M = np.array(d["M"])
                nn = [min(M[g][h] for h in range(9) if h != g) for g in range(9)]
                L.append(name.ljust(17) + "%4.1f  " % np.mean(d["vs_clean"]) + " ".join("%5.1f" % v for v in d["vs_clean"]) + " | " +
                         " ".join("%5.1f" % v for v in nn))
            L.append("")
    open(os.path.join(od, "matrix.txt"), "w").write("\n".join(L))
    print("\n".join(L))


def tour(od, effects):
    gap = np.zeros((int(0.6 * FS), 2))
    for e in effects:
        b = os.path.join(od, tag(FX[e]))
        seg = lambda f: load(os.path.join(b, f))[:int(5.7 * FS)]
        x = np.concatenate([seg("0-clean.wav"), gap] + [np.concatenate([seg("%d-high.wav" % g), gap]) for g in range(9)])
        w = wave.open(os.path.join(od, "tour-%s.wav" % tag(FX[e])), "wb")
        w.setnchannels(2), w.setsampwidth(2), w.setframerate(FS)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes())
        w.close()


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    od = os.path.abspath(sys.argv[2])
    if sys.argv[1] == "render":
        want = [FX.index(a.upper()) for a in sys.argv[3:]] or range(len(FX))
        render(od, want)
    elif sys.argv[1] == "tour":
        tour(od, [FX.index(a.upper()) for a in sys.argv[3:]])
    else:
        report(analyse(od), od)
