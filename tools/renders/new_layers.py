#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The new layers by ear: demo.txt's loop recorded (CHORDS, BASS, LEAD), then one WAV a layer: layer-ring (CHORDS on
# STIBNITE), layer-phaser (CHORDS on MALACHITE), layer-fold (BASS on OBSIDIAN): HEAT 0 -> 127 over two passes, then
# held; layer-chop (CHORDS on OBSIDIAN): LATTICE through the seven chop patterns, two bars each.
#   tools/renders/new_layers.py SCRIPT.txt   then   app/build/host/chrysalith_host SCRIPT.txt OUTDIR   (from the repo)
import sys
demo = open("app/tests/demo.txt").read().splitlines()
cut = next(i for i, l in enumerate(demo) if l.startswith("# step2-heat"))
s = [l for l in demo[:cut] if not l.startswith("wav ") and l != "wavstop"]
# after the loop is recorded the current track is LEAD (ALGO 2). Tracks: 0 CHORDS (SELENITE 4), 1 BASS (MALACHITE 6)
def track(frm, to): s.extend(["turn ALGO %d" % (to - frm), "wait 20"])
def gem(d): s.extend(["turn SELECT 1", "wait 30", "turn K3 %d" % d, "wait 30", "turn SELECT -1", "wait 30"])
def sweep(name, knob, gemd, trk, expect):
    track(2, trk); gem(gemd); s.append("expect crystal %d" % expect)
    s.extend(["tap PLAY", "wav %s" % name])
    for _ in range(64): s.extend(["turn %s 1" % knob, "wait 333"])      # 0 -> 127 over two passes (21.3 s)
    s.extend(["wait 2700", "tap PLAY", "wait 2500", "wavstop", "turn %s -64" % knob, "wait 30"])
    gem(-gemd); track(trk, 2)
sweep("layer-ring.wav",   "K4", -2, 0, 2)   # CHORDS: SELENITE -> STIBNITE, HEAT = RING MOD
sweep("layer-phaser.wav", "K4",  2, 0, 6)   # CHORDS: -> MALACHITE, HEAT = PHASER
sweep("layer-fold.wav",   "K4", -5, 1, 1)   # BASS: MALACHITE -> OBSIDIAN, HEAT = WAVEFOLDER
# CHOP: CHORDS -> OBSIDIAN, K1 through its seven patterns, two bars each
track(2, 0); gem(-3); s.append("expect crystal 1"); s.extend(["tap PLAY", "wav layer-chop.wav"])
for p in range(7): s.extend(["turn K1 1", "wait 5333"])
s.extend(["tap PLAY", "wait 2500", "wavstop"])
open(sys.argv[1], "w").write("\n".join(s) + "\n")
