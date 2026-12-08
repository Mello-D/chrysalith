#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Every gem with its layers up, for checking a change to the layers gives the same sound (2026-11-24): demo.txt's
# loop recorded, then on CHORDS (t0) and LEAD (t2) each of the eight gems in turn (t<track>-g<gem>.wav): K2..K4 up
# 80, a bar, then K1 through its seven choices a bar each. The host is deterministic: render before and after a
# change and compare the WAVs byte for byte (cmp). Each file starts where the last left off: the first one that
# differs is the one to look at.
#   tools/renders/all_gems.py SCRIPT.txt   then   app/build/host/chrysalith_host SCRIPT.txt OUTDIR   (from the repo)
import sys
demo = open("app/tests/demo.txt").read().splitlines()
cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
BAR = 2667
def track(frm, to): s.extend(["turn ALGO %d" % (to - frm), "wait 20"])
def gem(d):
    if d: s.extend(["turn SELECT 1", "wait 30", "turn K3 %d" % d, "wait 30", "turn SELECT -1", "wait 30"])
def stop(): s.extend(["tap PLAY", "wait 2500", "wavstop"])
def render(trk, start):
    track(2, trk)
    for g in range(8):
        d = g - start
        gem(d)
        s.extend(["tap PLAY", "wav t%d-g%d.wav" % (trk, g)])
        for k in ("K2", "K3", "K4"): s.extend(["turn %s 80" % k, "wait 20"])
        s.append("wait %d" % BAR)
        for _ in range(7): s.extend(["turn K1 1", "wait %d" % BAR])
        stop()
        s.extend(["turn K1 -7", "wait 30"])
        for k in ("K2", "K3", "K4"): s.extend(["turn %s -80" % k, "wait 20"])
        gem(-d)
    track(trk, 2)
render(0, 4)
render(2, 5)
open(sys.argv[1], "w").write("\n".join(s) + "\n")
