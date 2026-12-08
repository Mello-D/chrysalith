#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The gems as lenses (DESIGN.md §1.3b), by ear: ONE effect on every gem's three knobs, so what differs is the gem's
# shaping (AGE time, IMPURITY where and the flaws, HEAT how it reacts). demo.txt's loop is recorded, every track muted
# but LEAD (FM KALIMBA, its power-on sound: short notes, velocities 80..100). Per effect and gem, one WAV:
#   <effect>-<gem>.wav: the effect on K2 AGE, then K3 IMPURITY, then K4 HEAT, each one bar OFF, one bar at 127, then
#   127 down to 0 over four bars; 1 s of silence between the three. OUTDIR/ref.wav: 6 bars, every knob 0.
#   tools/renders/gem_fx.py OUTDIR [EFFECT ...]      (from the repo, after ./build.sh --host; default DELAY BITCRUSH)
import os, re, subprocess, sys, wave

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BAR = 2667                                   # demo.txt: 90 BPM
GEMS = ["BISMUTH", "OBSIDIAN", "STIBNITE", "TOURMALINE", "SELENITE", "BLACK OPAL", "MALACHITE", "PYRITE"]
# the track under test: LEAD (FM KALIMBA, its power-on gem BLACK OPAL), or CHORDS (TINE EP, SELENITE) with
# CHRYS_FX_TRACK=0 (the note effects: STRUM, VOICING .. act on chords)
LEAD = int(os.environ.get("CHRYS_FX_TRACK", "2"))
LEAD_GEM = {0: 4, 2: 5, 3: 1}[LEAD]                     # (3: DRUMS, its power-on gem OBSIDIAN)
FS = 44100


def fx_tables():
    """CR_FX's names in order and each gem's three (crystal.c)"""
    src = open(os.path.join(ROOT, "app/crystal/crystal.c")).read()
    ids = re.findall(r"\b(FX_\w+)", src[src.index("enum { FX_"):src.index("FX_N };")])
    names = re.findall(r'\{"([^"]+)", CR_HV_', src)
    assert len(ids) == len(names), (len(ids), len(names))
    gem_fx = [[ids.index(a), ids.index(b), ids.index(c)]
              for a, b, c in re.findall(r"\{(FX_\w+), (FX_\w+), (FX_\w+)\}", src[src.index("CR_CRYSTALS[CR_NCRYSTALS]"):])]
    assert len(gem_fx) == len(GEMS)
    return names, gem_fx


def drum_beat():
    """DRUMS (track 4, STUDIO KIT): REC from stop (a bar counted in), drums.py's bar four times, then back to LEAD"""
    K = {"BD": 7, "SD": 9, "CH": 12, "OH": 14, "TM": 16, "RS": 18}
    BEAT = [{"BD": 115, "CH": 90}, {"CH": 55}, {"CH": 80}, {"CH": 55}, {"SD": 110, "CH": 85}, {"CH": 55},
            {"BD": 95, "CH": 80}, {"CH": 55}, {"BD": 110, "CH": 90}, {"CH": 55}, {"BD": 90, "CH": 80}, {"CH": 55},
            {"SD": 110, "CH": 85}, {"CH": 55}, {"OH": 85}, {"TM": 80, "RS": 70}]
    s = ["turn ALGO 1", "wait 30", "expect track 3", "tap REC", "wait %d" % BAR]
    for _ in range(4):
        for i, step in enumerate(BEAT):
            s += ["key %d down %d" % (K[n], v) for n, v in step.items()] + ["wait 20"]
            s += ["key %d up" % K[n] for n in step] + ["wait %d" % (BAR // 16 - 20 + (1 if i % 3 == 0 else 0))]
    return s + ["tap REC", "wait 50", "tap PLAY", "wait 2000", "turn ALGO -1", "wait 30"]


def script(effects, names, gem_fx):
    demo = open(os.path.join(ROOT, "app/tests/demo.txt")).read().splitlines()
    cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
    s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
    if LEAD == 3:                              # DRUMS: the loop has none; a beat recorded over its four bars
        s.extend(drum_beat())
    s.extend(["expect page 0", "expect track 2", "turn SELECT 2", "wait 30"])   # TRACKS: K2 MUTE (demo.txt ends on LEAD)
    sel = 2
    for t in [t for t in (0, 1, 2, 3) if t != LEAD]:
        s.extend(["turn ALGO %d" % (t - sel), "wait 20", "turn K2 1", "wait 20"])
        sel = t
    s.extend(["turn ALGO %d" % (LEAD - sel), "wait 20", "expect mute %d" % (15 & ~(1 << LEAD)), "turn SELECT -2", "wait 30"])
    s.extend(["tap PLAY", "wav ref.wav", "wait %d" % (6 * BAR), "tap PLAY", "wait 2000", "wavstop", "wait 300"])
    segs, gem = [], LEAD_GEM
    for ef in effects:
        want = names.index(ef)
        for g in range(len(GEMS)):
            d = g - gem
            s.extend(["turn SELECT 1", "wait 30", "turn K3 %d 2" % (d if d else 8), "wait 30", "turn SELECT -1",
                      "wait 30", "expect crystal %d" % g])
            gem = g
            s.extend(["tap FX", "wait 30", "expect page 50"])
            for k in range(3):                 # (the gem picked: its own three; each knob onto the effect)
                dk = want - gem_fx[g][k]
                if dk:
                    s.extend(["turn K%d %d 2" % (k + 2, dk), "wait 20"])
                s.append("expect fx%d %d" % (k + 2, want))
            s.extend(["expect grey 0", "tap FX", "wait 30", "expect page 0"])
            base = "%s-%s" % (ef.lower().replace(" ", ""), GEMS[g].lower().replace(" ", ""))
            parts = []
            for k in ("K2", "K3", "K4"):
                f = "%s-%s.wav" % (base, k.lower())
                # (the knob up 600 ms before the bar at 127: a chord on the bar's first step takes it; turned on
                # the bar, CHORDS' one chord a bar was played with the knob still at 0; the loop's bar lands 0.1 ..
                # 0.3 s before the recording's)
                s.extend(["tap PLAY", "wav " + f, "wait %d" % (BAR - 600), "turn %s 64 1" % k, "wait %d" % (BAR + 600)])
                for _ in range(32):            # (4 a detent: 127 to 0 in 32)
                    s.extend(["turn %s -1 1" % k, "wait %d" % (4 * BAR // 32)])
                s.extend(["tap PLAY", "wait 2000", "wavstop", "turn %s -64 1" % k, "wait 300"])
                parts.append(f)
            segs.append((base, parts))
    return s, segs


def read(path):
    with wave.open(path) as w:
        assert w.getnchannels() == 2 and w.getsampwidth() == 2 and w.getframerate() == FS, path
        return w.readframes(w.getnframes())


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit("usage: gem_fx.py OUTDIR [EFFECT ...]")
    out = os.path.abspath(a[0])
    os.makedirs(out, exist_ok=True)
    names, gem_fx = fx_tables()
    effects = [e.upper() for e in a[1:]] or ["DELAY", "BITCRUSH"]
    for e in effects:
        if e not in names:
            sys.exit("no effect %r (CR_FX: %s)" % (e, ", ".join(names)))
    s, segs = script(effects, names, gem_fx)
    path = os.path.join(out, "gem_fx.txt")
    open(path, "w").write("\n".join(s) + "\n")
    r = subprocess.run([os.path.join(ROOT, "app/build/host/chrysalith_host"), path, out], capture_output=True, text=True)
    if r.returncode or "FAIL" in r.stdout:
        sys.exit(r.stdout[-2000:] + r.stderr[-2000:])
    for base, parts in segs:
        data = b""
        for f in parts:
            data += read(os.path.join(out, f)) + b"\0" * (FS * 4)
            os.remove(os.path.join(out, f))
        with wave.open(os.path.join(out, base + ".wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(FS)
            w.writeframes(data)
        print(base + ".wav")


if __name__ == "__main__":
    main()
