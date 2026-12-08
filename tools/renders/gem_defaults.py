#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Each gem on its two default effects (DESIGN.md §1.5, 2026-11-29), by ear. demo.txt's loop (CHORDS, BASS, LEAD
# recorded, 90 BPM) with all three tracks under the gem; per gem two WAVs, AGE (K3) and IMPURITY (K4), each moved on
# the three tracks together: one bar OFF, one bar at 100, then 100 down to 0 steadily over four bars (the render's
# shape, HANDOFF rule 3), then the tail.
#   tools/renders/gem_defaults.py OUTDIR [GEM ...]        (from the repo, after ./build.sh --host; GEM: diamond ..)
# Out: OUTDIR/<n>-<gem>-age-<effect>.wav, OUTDIR/<n>-<gem>-impurity-<effect>.wav
import os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BAR = 2667                                   # demo.txt: 90 BPM
GEMS = [("diamond", "delay", "overdrive"), ("bismuth", "granular", "downsample"), ("obsidian", "phaser", "bitcrush"),
        ("stibnite", "resonator", "ringmod"), ("tourmaline", "voicing", "amp"), ("blackopal", "shimmer", "cassette"),
        ("pyrite", "harmony", "tapesat"), ("amethyst", "octave", "oldphone"), ("calcite", "chorus", "vinyl")]
GEM0 = {0: 8, 1: 7, 2: 5}                    # the tracks' power-on gems: CHORDS CALCITE, BASS AMETHYST, LEAD OPAL


def script(want):
    demo = open(os.path.join(ROOT, "app/tests/demo.txt")).read().splitlines()
    cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-"))
    s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
    gem = dict(GEM0)
    sel = [2]                                                  # (demo.txt's loop ends on LEAD, the CRYSTAL page)
    out = []

    def track(to):
        if to != sel[0]:
            s.extend(["turn ALGO %d" % (to - sel[0])])
            sel[0] = to

    def all3(cmd):
        for t in (0, 1, 2):
            track(t)
            s.append(cmd)

    s.extend(["expect page 0"])
    for g, (name, age, imp) in enumerate(GEMS):
        if want and name not in want:
            continue
        for t in (0, 1, 2):
            track(t)
            d = g - gem[t]
            if d:
                s.extend(["turn K1 %d 2" % d, "wait 30"])
            s.append("expect crystal %d" % g)
            gem[t] = g
        for k, fx, kn in (("K3", age, "age"), ("K4", imp, "impurity")):
            f = "%d-%s-%s-%s.wav" % (g + 1, name, kn, fx)
            s.extend(["tap PLAY", "wav " + f, "wait %d" % BAR])
            all3("turn %s 40 1" % k)
            s.append("wait %d" % BAR)
            for _ in range(32):                                # 127 -> 0, 4 a detent, over four bars
                all3("turn %s -1 1" % k)
                s.append("wait %d" % (4 * BAR // 32))
            s.extend(["tap PLAY", "wait 2500", "wavstop", "wait 300"])
            all3("turn %s -40 1" % k)
            out.append(f)
    return s, out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__ if __doc__ else "gem_defaults.py OUTDIR [GEM ...]")
    od = os.path.abspath(sys.argv[1])
    os.makedirs(od, exist_ok=True)
    s, out = script(set(sys.argv[2:]))
    sp = os.path.join(od, "gem_defaults.txt")
    open(sp, "w").write("\n".join(s) + "\n")
    r = subprocess.run([os.path.join(ROOT, "app/build/host/chrysalith_host"), sp, od], capture_output=True, text=True)
    bad = [l for l in r.stdout.splitlines() + r.stderr.splitlines() if "FAIL" in l]
    for l in bad:
        print(l)
    for f in out:
        print(os.path.join(od, f))


if __name__ == "__main__":
    main()
