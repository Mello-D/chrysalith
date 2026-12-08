#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# BISMUTH, TOURMALINE, PYRITE by ear (HANDOFF rule 3's shape) over demo.txt's loop. Per gem:
#   <gem>-k1.wav:      two bars OFF, then K1's seven choices two bars each (at K1's own amount);
#   <gem>-k2/k3/k4.wav: two bars OFF, two bars at 100, then down to 0 over eight bars (K1 off: the knob alone).
# BISMUTH (REPEAT PATTERN) and PYRITE (HARMONY) on LEAD (a phrase; CHORDS has no HARMONY aid), TOURMALINE (CHORD
# VOICING) on CHORDS.
#   tools/renders/gems.py SCRIPT.txt   then   app/build/host/chrysalith_host SCRIPT.txt OUTDIR   (from the repo)
import sys
demo = open("app/tests/demo.txt").read().splitlines()
cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
# after the loop is recorded the current track is LEAD (ALGO 2). Gems at power-on: CHORDS SELENITE (4),
# BASS MALACHITE (6), LEAD BLACK OPAL (5)
BAR = 2667
def track(frm, to): s.extend(["turn ALGO %d" % (to - frm), "wait 20"])
def gem(d):
    if d: s.extend(["turn SELECT 1", "wait 30", "turn K3 %d" % d, "wait 30", "turn SELECT -1", "wait 30"])
def stop(): s.extend(["tap PLAY", "wait 2500", "wavstop"])
def render(name, trk, gemd, expect):
    track(2, trk); gem(gemd); s.append("expect crystal %d" % expect)
    s.extend(["tap PLAY", "wav %s-k1.wav" % name, "wait %d" % (2 * BAR)])
    for _ in range(7): s.extend(["turn K1 1", "wait %d" % (2 * BAR)])
    stop(); s.extend(["turn K1 -7", "wait 30"])
    for k in ("K2", "K3", "K4"):
        s.extend(["tap PLAY", "wav %s-%s.wav" % (name, k.lower()), "wait %d" % (2 * BAR), "turn %s 64" % k,
                  "wait %d" % (2 * BAR)])
        for _ in range(64): s.extend(["turn %s -1" % k, "wait %d" % (8 * BAR // 64)])
        s.append("wait 1000"); stop(); s.append("wait 30")
    gem(-gemd); track(trk, 2)
render("bismuth",    2, -5, 0)   # LEAD: BLACK OPAL -> BISMUTH
render("tourmaline", 0, -1, 3)   # CHORDS: SELENITE -> TOURMALINE
render("pyrite",     2,  2, 7)   # LEAD: BLACK OPAL -> PYRITE
open(sys.argv[1], "w").write("\n".join(s) + "\n")
