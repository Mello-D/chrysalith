#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The sweep renders (docs/DESIGN.md §12.3): the firmware itself in the host simulator, one preset on track 1 (CHORDS),
# each control swept under each crystal: nine chords (C Am F G C Am F G C), the control stepped 0, 16 .. 112, 127
# before each one (the fifth chord at the centre: the preset as designed), the other three at the centre.
#   tools/renders/sweeps.py OUTDIR [PRESET_STEPS]   (PRESET_STEPS: PRESET encoder steps from TINE EP, default 0)
# writes OUTDIR/sweeps.txt and runs it: OUTDIR/<crystal>-<control>.wav (32 files)
import os, subprocess, sys

CRYSTALS = ["quartz", "obsidian", "amber", "jade", "moonstone", "sunstone", "star-sapphire", "bismuth"]
CONTROLS = ["lattice", "age", "purity", "heat"]
CHORD_KEYS = [0, 4, 2, 3, 0, 4, 2, 3, 0]          # F3 C, C4 Am, G3 F, G#3 G (HARP MAJ1)


def script(preset_steps):
    s = ["wait 600"]
    if preset_steps:
        s.append("turn PRESET %d" % preset_steps)
        s.append("wait 50")
    for ci, cry in enumerate(CRYSTALS):
        if ci:                                     # TRACK's K3: the next crystal
            s += ["turn SELECT 1", "wait 30", "turn K3 1", "wait 30", "turn SELECT -1", "wait 30"]
        for k, ctl in enumerate(CONTROLS):
            kn = "K%d" % (k + 1)
            s += ["turn %s -40" % kn, "wait 30"]   # to 0 (a detent is 2)
            s.append("wav %s-%s.wav" % (cry, ctl))
            for i, key in enumerate(CHORD_KEYS):
                if i:
                    s += ["turn %s 8" % kn, "wait 20"]
                s += ["key %d down 100" % key, "wait 1100", "key %d up" % key, "wait 400"]
            s += ["wait 2500", "wavstop", "turn %s -64" % kn, "wait 20", "turn %s 32" % kn, "wait 30"]
    return "\n".join(s) + "\n"


def main():
    out = os.path.abspath(sys.argv[1])
    steps = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "sweeps.txt")
    with open(path, "w") as f:
        f.write(script(steps))
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    subprocess.run([os.path.join(root, "app/build/host/chrysalith_host"), path, out], check=True)


if __name__ == "__main__":
    main()
