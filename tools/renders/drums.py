#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The DRUM renders (docs/DESIGN.md §12.4): the firmware itself in the host simulator, track 4 (DRUMS), its keys played as
# a player would (§2.3), at the power-on tempo (90 BPM, a 1/16 of 167 ms), the controls at the centre: the kit as designed.
#   tools/renders/drums.py OUTDIR
# writes OUTDIR/drums.txt and runs it:
#   OUTDIR/kit-<n>-<name>.wav   two bars of one beat on each of a dozen kits (SMPL, DRUM-X, LCD-4)
#   OUTDIR/touch-<name>.wav     on STUDIO KIT and DRUM-X: every sound at each OCT style (plain, SHORT, GHOST, FLAM, ratchets x2 x4 x8),
#                               then the second key of each pair
import os, subprocess, sys

STEP = 167                                         # ms a 1/16 at 90 BPM
# the 27 play keys (play.c, synth.c DRUM_KEYNOTE): each lane's own key, and the second key of its pair (the lane's sound a step or so lower)
K = {"BD": 0, "SD": 4, "CP": 9, "CH": 10, "OH": 14, "TM": 22, "RS": 8, "CB": 26}
B = {"BD": 1, "SD": 5, "CP": 9, "CH": 11, "OH": 14, "TM": 23, "RS": 8, "CB": 26}   # (no pair key for CP RS OH CB: the same key)
# the style is OCT (DRUMS): -1 SHORT, -2 GHOST, -3 FLAM, +1 ratchet x2, +2 x4, +3 x8 (the modifier keys are gone)
OCTS = [(0, "plain"), (-1, "short"), (-2, "ghost"), (-3, "flam"), (1, "x2"), (2, "x4"), (3, "x8")]
START = 13                                         # STUDIO KIT, track 4's power-on kit
KITS = [(13, "studio"), (14, "tight"), (18, "dark"), (37, "big-room"), (40, "small-jazz"), (46, "funk"),
        (0, "drum-x"), (1, "808-boom"), (6, "techno-raw"), (9, "lcd4-808"), (10, "lcd4-909"), (12, "lcd4-box")]
# a bar of 1/16s: the sounds struck on each step and their velocities
BAR = [{"BD": 115, "CH": 90}, {"CH": 55}, {"CH": 80}, {"CH": 55}, {"SD": 110, "CH": 85}, {"CH": 55},
       {"BD": 95, "CH": 80}, {"CH": 55}, {"BD": 110, "CH": 90}, {"CH": 55}, {"BD": 90, "CH": 80}, {"CH": 55},
       {"SD": 110, "CH": 85}, {"CH": 55}, {"OH": 85}, {"TM": 80, "RS": 70}]


def hits(keys, vel):
    s = ["key %d down %d" % (k, vel) for k in keys]
    return s + ["wait 20"] + ["key %d up" % k for k in keys]


def oct_to(cur, o):
    return ["tap OCT%s" % ("+" if o > cur else "-")] * abs(o - cur)


def beat():
    s = []
    for bar in range(2):
        for step in BAR:
            for name, vel in step.items():
                s.append("key %d down %d" % (K[name], vel))
            s.append("wait 20")
            s += ["key %d up" % K[name] for name in step]
            s.append("wait %d" % (STEP - 20))
    return s + ["wait 1500"]


def touches():
    s, cur = [], 0
    for o, _ in OCTS:                    # each style over every sound, then the pair key at the plain style
        s += oct_to(cur, o)
        cur = o
        for name in K:
            s += hits([K[name]], 100) + ["wait %d" % (4 * STEP if o > 0 else 2 * STEP)]
    s += oct_to(cur, 0)
    for name in K:
        if B[name] != K[name]:
            s += hits([B[name]], 100) + ["wait %d" % (2 * STEP)]
    return s + ["wait 1500"]


def script():
    s = ["wait 600", "turn ALGO 3", "wait 30"]
    cur = START
    for n, (p, name) in enumerate(KITS):
        s += ["turn PRESET %d" % (p - cur), "wait 80"]
        cur = p
        s.append("wav kit-%02d-%s.wav" % (n + 1, name))
        s += beat() + ["wavstop"]
        if name in ("studio", "drum-x"):
            s.append("wav touch-%s.wav" % name)
            s += touches() + ["wavstop"]
    return "\n".join(s) + "\n"


def main():
    out = os.path.abspath(sys.argv[1])
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "drums.txt")
    with open(path, "w") as f:
        f.write(script())
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    subprocess.run([os.path.join(root, "app/build/host/chrysalith_host"), path, out], check=True)


if __name__ == "__main__":
    main()
