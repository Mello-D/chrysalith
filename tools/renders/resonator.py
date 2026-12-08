#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The resonator by ear (HANDOFF rule 3's shape), CHORDS on STIBNITE over demo.txt's loop:
#   res-choices.wav: two bars OFF, then K1's seven choices two bars each (at K1's own amount);
#   res-length.wav:  two bars OFF, two bars of CHORD (K1's fourth) at RING LENGTH 100 (K2 full), then K2 down to 0
#                    over eight bars. (The resonator has no amount: every choice at one level.)
#   tools/renders/resonator.py SCRIPT.txt   then   app/build/host/chrysalith_host SCRIPT.txt OUTDIR   (from the repo)
import sys
demo = open("app/tests/demo.txt").read().splitlines()
cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
s.extend(["turn ALGO -2", "wait 20", "turn SELECT 1", "wait 30", "turn K3 -2", "wait 30", "turn SELECT -1", "wait 30",
          "expect crystal 2"])                                 # LEAD -> CHORDS; SELENITE -> STIBNITE
BAR = 2667
s.extend(["tap PLAY", "wav res-choices.wav", "wait %d" % (2 * BAR)])
for _ in range(7): s.extend(["turn K1 1", "wait %d" % (2 * BAR)])
s.extend(["tap PLAY", "wait 2500", "wavstop", "turn K1 -7", "wait 30"])
s.extend(["tap PLAY", "wav res-length.wav", "wait %d" % (2 * BAR), "turn K1 4", "turn K2 64", "wait %d" % (2 * BAR)])
for _ in range(64): s.extend(["turn K2 -1", "wait %d" % (8 * BAR // 64)])
s.extend(["wait 1000", "tap PLAY", "wait 2500", "wavstop"])
open(sys.argv[1], "w").write("\n".join(s) + "\n")
