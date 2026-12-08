#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The K1 modes by ear: demo.txt's loop recorded (CHORDS, BASS, LEAD), then one WAV a mode, two bars with K1 at 0
# (off), then K1 through its seven choices, two bars each (K2..K4 at 0: only what K1 turns on with it):
# k1-resonator (CHORDS on STIBNITE), k1-chorus (CHORDS on MALACHITE), k1-shimmer (LEAD on BLACK OPAL, its own),
# k1-delay (LEAD on SELENITE: a phrase shows the rhythm better than held chords).
#   tools/renders/k1_modes.py SCRIPT.txt   then   app/build/host/chrysalith_host SCRIPT.txt OUTDIR   (from the repo)
import sys
demo = open("app/tests/demo.txt").read().splitlines()
cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
# after the loop is recorded the current track is LEAD (ALGO 2). Gems at power-on: CHORDS SELENITE (4),
# BASS MALACHITE (6), LEAD BLACK OPAL (5)
def track(frm, to): s.extend(["turn ALGO %d" % (to - frm), "wait 20"])
def gem(d):
    if d: s.extend(["turn SELECT 1", "wait 30", "turn K3 %d" % d, "wait 30", "turn SELECT -1", "wait 30"])
def modes(name, trk, gemd, expect):
    track(2, trk); gem(gemd); s.append("expect crystal %d" % expect)
    s.extend(["tap PLAY", "wav %s" % name, "wait 5333"])
    for _ in range(7): s.extend(["turn K1 1", "wait 5333"])
    s.extend(["tap PLAY", "wait 2500", "wavstop", "turn K1 -7", "wait 30"])
    gem(-gemd); track(trk, 2)
modes("k1-resonator.wav", 0, -2, 2)   # CHORDS: SELENITE -> STIBNITE
modes("k1-chorus.wav",    0,  2, 6)   # CHORDS: -> MALACHITE
modes("k1-shimmer.wav",   2,  0, 5)   # LEAD: BLACK OPAL
modes("k1-delay.wav",     2, -1, 4)   # LEAD: BLACK OPAL -> SELENITE
open(sys.argv[1], "w").write("\n".join(s) + "\n")
