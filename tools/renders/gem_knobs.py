#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# K1..K4 by ear, gem by gem, over presets of different engines and types (HANDOFF: "what each does to the sound now that
# every Yehnah engine is in"). demo.txt's loop is recorded (CHORDS, BASS, LEAD), every track muted but the one under
# test, that track's gem picked (so the preset no longer chooses it) and its preset set. Per preset and gem, one WAV:
#   <preset>-patterns.wav: K1's seven patterns (the same on every gem): two bars OFF, then each two bars;
#   <preset>-<gem>.wav: K2, K3, K4, each one bar OFF, one bar at 127, then 127 down to 0 over four bars (K1 OFF: the
#   knob alone), 1 s of silence between the three; OUTDIR/<preset>-ref.wav (8 bars, every knob 0) and
# OUTDIR/levels.txt: each bar against the reference's same bar (level, brightness, width, noise, onsets).
#   tools/renders/gem_knobs.py OUTDIR [PRESET_KEY ...]      (from the repo, after ./build.sh --host)
#   tools/renders/gem_knobs.py --rhythms OUTDIR [PRESET_KEY ...]: K1's patterns only, one WAV each,
#   <preset>-k1-<n><pattern>.wav: one bar OFF, then its three rhythms two bars each (2026-11-23)
import array, math, os, subprocess, sys, wave

PATS = ["chop", "echotaps", "pulse", "retrigger", "resonatorsteps", "filtersteps", "reverse"]
RHYTHMS = False
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BAR = 2667                                   # demo.txt: 90 BPM
GEMS = ["BISMUTH", "OBSIDIAN", "STIBNITE", "TOURMALINE", "SELENITE", "BLACK OPAL", "MALACHITE", "PYRITE"]
GEM0 = {0: 4, 1: 6, 2: 5}                    # the tracks' power-on gems: CHORDS SELENITE, BASS MALACHITE, LEAD OPAL
PRESET0 = {0: "TINE EP", 1: "ROUND BASS", 2: "FM KALIMBA"}   # (all FM6)
# key: (engine, preset index, track)  — a pad, a pluck, a bass, a lead with drive, an arp preset
TESTS = {"pad": (9, 0, 0, "JUNO 106 PAD on CHORDS"),
         "pluck": (10, 0, 2, "KALIMBA's KALIMBA on LEAD"),
         "bass": (0, 0, 1, "ACID LINE on BASS"),
         "drivelead": (7, 13, 2, "GUITAR's FUZZ LEAD (DIST 100) on LEAD"),
         "arp": (11, 2, 0, "LOFI's 8BIT ARP (sets the arp) on CHORDS")}
FS = 44100


def presets(out):
    exe = os.path.join(out, "preset_list")
    app = os.path.join(ROOT, "app")
    subprocess.run(["cc", "-O1", "-std=gnu11", "-w", "-I", app + "/synth", "-I", app + "/yh", "-I", app + "/yh/tables",
                    "-I", app + "/plate", "-I", ROOT + "/base/include", os.path.join(ROOT, "tools/renders/preset_list.c"),
                    app + "/plate/mi_reverb.c", "-lm", "-o", exe], check=True)
    rows = []
    for ln in subprocess.run([exe], check=True, capture_output=True, text=True).stdout.splitlines():
        e, ye, p, ty, arp, name = ln.split(" ", 5)
        rows.append((int(e), int(p), name))
    return rows


def script(rows, keys):
    demo = open(os.path.join(ROOT, "app/tests/demo.txt")).read().splitlines()
    cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
    s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
    flat = [(e, p) for e, p, n in rows if e != 5]             # PRESET's walk: every instrument but DRUM, in order
    at = {t: flat.index(next((e, p) for e, p, n in rows if e == 6 and n == PRESET0[t])) for t in PRESET0}
    gem = dict(GEM0)
    sel = [2]                                                  # (demo.txt ends on LEAD, HOME's CRYSTAL page)

    def track(to):
        if to != sel[0]:
            s.extend(["turn ALGO %d" % (to - sel[0]), "wait 20"])
            sel[0] = to
    s.extend(["expect page 0", "turn SELECT 2", "wait 30"])  # TRACKS: K2 MUTE, every track muted
    for t in (0, 1, 2, 3):
        track(t)
        s.extend(["turn K2 1", "wait 20"])
    s.extend(["expect mute 15", "turn SELECT -2", "wait 30"])
    segs = []
    for key in keys:
        e, p, t, _ = TESTS[key]
        track(t)
        s.extend(["turn SELECT 2", "wait 30", "turn K2 -1", "wait 20", "turn SELECT -2", "wait 30"])
        to = flat.index((e, p))
        s.extend(["turn PRESET %d 2" % (to - at[t]), "wait 400", "expect inst %d" % e])
        at[t] = to
        s.extend(["tap PLAY", "wav %s-ref.wav" % key, "wait %d" % (8 * BAR), "tap PLAY", "wait 2000", "wavstop",
                  "wait 300"])
        segs.append((key + "-ref", None))
        for g in range(8):
            d = g - gem[t]
            s.extend(["turn SELECT 1", "wait 30", "turn K3 %d 2" % (d if d else 8), "wait 30", "turn SELECT -1",
                      "wait 30", "expect crystal %d" % g])
            gem[t] = g
            base = "%s-%s" % (key, GEMS[g].lower().replace(" ", ""))
            parts = []
            if g == 0 and RHYTHMS:   # each pattern: a bar OFF, then its three rhythms two bars each
                for pi, pn in enumerate(PATS):
                    f = "%s-k1-%d%s.wav" % (key, pi + 1, pn)
                    s.extend(["tap PLAY", "wav " + f, "wait %d" % BAR, "turn K1 %d 2" % (3 * pi + 1), "wait %d" % (2 * BAR),
                              "turn K1 1", "wait %d" % (2 * BAR), "turn K1 1", "wait %d" % (2 * BAR),
                              "tap PLAY", "wait 2000", "wavstop", "turn K1 -21 2", "wait 300"])
                    segs.append((f[:-4], [f]))
                break
            if g == 0:   # K1's patterns: the same on every gem, once a preset: two bars OFF, then each (its first
                         # rhythm) two bars
                s.extend(["tap PLAY", "wav %s-patterns.wav" % key, "wait %d" % (2 * BAR)])
                for _ in range(7):
                    s.extend(["turn K1 3", "wait %d" % (2 * BAR)])
                s.extend(["tap PLAY", "wait 2000", "wavstop", "turn K1 -21 2", "wait 300"])
                segs.append((key + "-patterns", ["%s-patterns.wav" % key]))
            for k in ("K2", "K3", "K4"):
                f = "%s-%s.wav" % (base, k.lower())
                s.extend(["tap PLAY", "wav " + f, "wait %d" % BAR, "turn %s 64 1" % k, "wait %d" % BAR])
                for _ in range(64):
                    s.extend(["turn %s -1 1" % k, "wait %d" % (4 * BAR // 64)])
                s.extend(["tap PLAY", "wait 2000", "wavstop", "turn %s -64 1" % k, "wait 300"])
                parts.append(f)
            segs.append((base, parts))
        s.extend(["turn SELECT 2", "wait 30", "turn K2 1", "wait 20", "turn SELECT -2", "wait 30"])
    return s, segs


def read(path):
    with wave.open(path) as w:
        assert w.getnchannels() == 2 and w.getsampwidth() == 2 and w.getframerate() == FS, path
        return w.readframes(w.getnframes())


def bars(d):
    import numpy as np
    x = np.frombuffer(d, dtype=np.int16).reshape(-1, 2).astype(np.float64) / 32768.0
    n = BAR * FS // 1000
    return [x[i * n:(i + 1) * n] for i in range(len(x) // n)]


def feat(x, r):
    """x against the reference bar r: level (dB), brightness (the spectral centroid's shift, octaves), width (side re
    mid, dB), noise (spectral flatness, dB), onsets (rises in the 10 ms envelope, x's - r's)"""
    import numpy as np
    e = lambda v: float(np.sum(v * v)) + 1e-12
    def spec(v):
        return np.abs(np.fft.rfft(v.mean(axis=1))) + 1e-9
    def cen(v):
        m = spec(v)
        f = np.fft.rfftfreq(len(v), 1.0 / FS)
        return float(np.sum(m * f) / np.sum(m)) + 1e-6
    def flat(v):
        m = spec(v)[20:] ** 2
        return 10 * math.log10(float(np.exp(np.mean(np.log(m))) / np.mean(m)))
    def wid(v):
        return 10 * math.log10(e(v[:, 0] - v[:, 1]) / e(v[:, 0] + v[:, 1]))
    def ons(v):
        h = FS // 100
        env = np.sqrt(np.mean(v[:len(v) // h * h].mean(axis=1).reshape(-1, h) ** 2, axis=1)) + 1e-6
        d = 20 * np.log10(env[1:] / env[:-1])
        return int(np.sum((d[1:] > 3.0) & (d[:-1] <= 3.0)))
    return (10 * math.log10(e(x) / e(r)), math.log2(cen(x) / cen(r)), wid(x) - wid(r), flat(x) - flat(r),
            ons(x) - ons(r))


def fmt(f):
    return "lvl %+5.1f bri %+5.2f wid %+5.1f noise %+5.1f ons %+3d" % f


def main():
    global RHYTHMS
    a = sys.argv[1:]
    if a and a[0] == "--rhythms":
        RHYTHMS = True
        a = a[1:]
    out = os.path.abspath(a[0])
    os.makedirs(out, exist_ok=True)
    keys = a[1:] or list(TESTS)
    s, segs = script(presets(out), keys)
    path = os.path.join(out, "gem_knobs.txt")
    open(path, "w").write("\n".join(s) + "\n")
    r = subprocess.run([os.path.join(ROOT, "app/build/host/chrysalith_host"), path, out], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout[-2000:] + r.stderr[-2000:])
    lv, ref = [], None
    for base, parts in segs:
        if parts is None:
            ref = bars(read(os.path.join(out, base + ".wav")))
            continue
        data = b""
        lv.append(base)
        for i, f in enumerate(parts):
            d = read(os.path.join(out, f))
            bs = bars(d)
            if "-k1-" in base:   # each rhythm's second bar
                lv.extend("  rhythm %d " % c + fmt(feat(bs[2 * c], ref[2 * c])) for c in (1, 2, 3))
            elif base.endswith("-patterns"):   # K1: OFF, then each pattern's second bar
                lv.append("  K1 off " + fmt(feat(bs[1], ref[1])))
                lv.extend("  K1 %d   " % c + fmt(feat(bs[2 * c + 1], ref[(2 * c + 1) % 8])) for c in range(1, 8))
            else:        # the bar at 127, the sweep's second bar (~ 80 .. 50) and its last (~ 30 .. 0)
                lv.extend("  K%d %-4s" % (i + 2, w) + fmt(feat(bs[c], ref[c])) for c, w in ((1, "127"), (3, "~64"), (5, "~15")))
            data += d + b"\0" * (FS * 4)
            os.remove(os.path.join(out, f))
        with wave.open(os.path.join(out, base + ".wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(FS)
            w.writeframes(data)
    open(os.path.join(out, "levels.txt"), "a").write("\n".join(lv) + "\n")
    print("\n".join(lv))


if __name__ == "__main__":
    main()
