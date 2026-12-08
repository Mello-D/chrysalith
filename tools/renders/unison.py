#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Renders the 2026-12-04 unison gap: PHASE (RANDOM / ALIGNED / EVEN) and BLEND (100 .. 0) under VOICE UNI, via "par T ID V" (ids = 4096 + P_*).
# usage: tools/renders/unison.py ABSOLUTE_OUTDIR   (./build.sh --host first)
import os, subprocess, sys
HOST = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "app", "build", "host", "chrysalith_host")
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
VOICE, DETUNE, UPH, UBL = 4133, 4140, 4419, 4420
def note(n, hold=2200):
    return ["midi 90 %02x 64" % n, "wait %d" % hold, "midi 80 %02x 0" % n, "wait 500"]
def render(name, setup, body):
    s = ["wait 600", "sound 0 ANALOG NEON SAW", "wait 100", "par 0 %d 3" % VOICE, "par 0 %d 70" % DETUNE] + setup + ["wait 200", "wav %s.wav" % name] + body + ["wavstop", ""]
    f = os.path.join(out, name + ".txt"); open(f, "w").write("\n".join(s))
    subprocess.run([HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
# phase: RANDOM (as before), ALIGNED, EVEN, a note each
render("unison-phase", [], sum([["par 0 %d %d" % (UPH, m), "wait 100"] + note(45) for m in (0, 1, 2)], []))
# blend: 100, then a steady sweep down to 0 over one held note
sw = ["par 0 %d 100" % UBL, "midi 90 2d 64", "wait 1500"]
for b in range(100, -1, -5):
    sw += ["par 0 %d %d" % (UBL, b), "wait 150"]
render("unison-blend", [], sw + ["midi 80 2d 0", "wait 600"])
