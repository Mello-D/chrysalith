#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The layer renders (docs/DESIGN.md §1.4, §12.5): the firmware itself in the host simulator. One WAV a crystal: all four
# tracks set to it (each on its power-on preset: TINE EP, ROUND BASS, FM KALIMBA, STUDIO KIT), then each role plays a short
# phrase with each of its four controls at the centre (the preset as designed: CHORDS only), turned fully up, and
# turned fully down, the others at the centre; 90 BPM (a 1/16 of 167 ms).
#   tools/renders/layers.py OUTDIR
# writes OUTDIR/layers.txt and runs it: OUTDIR/<n>-<crystal>.wav (8 files; the sections run CHORDS, BASS, LEAD, DRUMS,
# a second of quiet between them; in each, controls LATTICE, AGE, PURITY, HEAT in turn, each a pair or a trio of phrases)
import os, subprocess, sys

CRYSTALS = ["quartz", "obsidian", "amber", "jade", "moonstone", "sunstone", "star-sapphire", "bismuth"]
START = [0, 3, 4, 0]                                # each track's power-on crystal
STEP = 167
K = {"BD": 7, "SD": 9, "CP": 11, "CH": 12, "OH": 14, "TM": 16}


def chords():
    s = []
    for key in (0, 3):                              # F3 C, G#3 G (HARP MAJ1)
        s += ["key %d down 100" % key, "wait 900", "key %d up" % key, "wait 200"]
    return s + ["wait 700"]


def notes(keys, hold, gap):
    s = []
    for key in keys:
        s += ["key %d down 100" % key, "wait %d" % hold, "key %d up" % key, "wait %d" % gap]
    return s + ["wait 600"]


def bass():
    return notes([0, 4, 7, 4], 260, 70)


def lead():
    return notes([4, 7, 9, 11, 9, 7], 190, 60)


def drums():
    bar = [{"BD": 115, "CH": 90}, {"CH": 55}, {"SD": 105, "CH": 85}, {"CH": 55}, {"BD": 100, "CH": 90}, {"CH": 55},
           {"SD": 110, "CH": 85}, {"OH": 80, "TM": 70}]
    s = []
    for step in bar:
        for name, vel in step.items():
            s.append("key %d down %d" % (K[name], vel))
        s.append("wait 20")
        s += ["key %d up" % K[name] for name in step]
        s.append("wait %d" % (STEP - 20))
    return s + ["wait 700"]


ROLES = [("chords", chords, True), ("bass", bass, False), ("lead", lead, False), ("drums", drums, False)]


def script():
    s = ["wait 600"]
    sel = 0
    cur = list(START)
    for ci, name in enumerate(CRYSTALS):
        for t in range(4):                          # every track to this crystal (TRACK page: SELECT, K3)
            if sel != t:
                s += ["turn ALGO %d" % (t - sel), "wait 30"]
                sel = t
            steps = (ci - cur[t]) % 8
            if steps:
                s += ["turn SELECT 1", "wait 30", "turn K3 %d" % steps, "wait 30", "turn SELECT -1", "wait 30"]
            cur[t] = ci
        s.append("wav %d-%s.wav" % (ci + 1, name))
        for t, (role, phrase, centre) in enumerate(ROLES):
            if sel != t:
                s += ["turn ALGO %d" % (t - sel), "wait 30"]
                sel = t
            for k in range(4):
                kn = "K%d" % (k + 1)
                if centre:
                    s += phrase()
                s += ["turn %s 40 3" % kn, "wait 150"] + phrase()           # up to 127
                s += ["turn %s -64 3" % kn, "wait 150"] + phrase()          # down to 0
                s += ["turn %s 32 3" % kn, "wait 150"]                      # the centre again
            s.append("wait 1000")
        s.append("wavstop")
    return "\n".join(s) + "\n"


def main():
    out = os.path.abspath(sys.argv[1])
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "layers.txt")
    with open(path, "w") as f:
        f.write(script())
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    subprocess.run([os.path.join(root, "app/build/host/chrysalith_host"), path, out], check=True)


if __name__ == "__main__":
    main()
