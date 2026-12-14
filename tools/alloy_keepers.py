#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ALLOY RANDOM's keep-this-seed list (2026-12-14): the rolls the user listened to and judged, kept in tools/alloy_keepers.txt, one a line:
    RATING CHARACTER TYPE SEED SEED2 SIZE VOICES WEIGHT MODE  [note]
RATING: + (a good one for the genre), - (wrong for it). CHARACTER, TYPE, WEIGHT and MODE are the names the RANDOM page shows (WEIGHT MID/LITE/HEAVY, MODE AUTO/MONO/POLY); SEED, SEED 2, SIZE and VOICES are the numbers it shows.
usage: tools/alloy_keepers.py        renders each entry (the same seeds always give the same sound), measures it as tools/alloy_char_check.py does, and for each character and type lists the good ones' numbers
                                     beside the wrong ones' and the character's targets: what the good ones have in common is what the recipe should aim at."""
import os, subprocess, sys, tempfile
import numpy as np
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); H = R + "/app/build/host"
sys.path.insert(0, R + "/tools")
import alloy_char_check as gc
TYPES = ["ANY", "BASS", "LEAD", "PAD", "KEYS", "PLUCK", "FX", "ARP"]; WT = ["MID", "LITE", "HEAVY"]; MD = ["AUTO", "MONO", "POLY"]
def entries():
    out = []
    for n, l in enumerate(open(R + "/tools/alloy_keepers.txt")):
        l = l.split("#")[0].split()
        if not l: continue
        try:
            r, g, t, s1, s2, sz, v, w, m = l[:9]
            out.append(dict(r=r, g=gc.GN.index(g), t=TYPES.index(t), s1=int(s1), s2=int(s2), sz=int(sz), v=int(v), w=WT.index(w), m=MD.index(m)))
        except (ValueError, IndexError):
            print("alloy_keepers.txt line %d: not understood: %s" % (n + 1, " ".join(l))); sys.exit(1)
    return out
def render(e, hold=2400):
    note = 0x2d if e["t"] == 1 else 0x39
    name = "kp_%d.wav" % os.getpid()
    L = ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300", "par 0 4609 %d" % e["g"], "par 0 4602 %d" % e["t"], "par 0 4607 %d" % e["w"], "par 0 4608 %d" % e["m"], "par 0 4598 %d" % e["v"],
         "par 0 353 %d" % e["sz"], "par 0 362 %d" % e["s2"], "par 0 352 %d" % e["s1"], "wait 100", "wav " + name, "midi 90 %x 64" % note, "wait %d" % hold, "midi 80 %x 0" % note, "wait 600"]
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(L) + "\n")
        subprocess.run([H + "/chrysalith_host", d + "/s.txt", H], capture_output=True, timeout=180)
    return gc.analyse(H + "/" + name, hold, note)
def main():
    es = entries()
    if not es:
        print("tools/alloy_keepers.txt has no entries yet: add the rolls you judged (the format is at its top)"); return
    keys = ["bright", "harsh", "low", "attack", "tail", "move"]
    groups = {}
    for e in es:
        m = render(e)
        if m: groups.setdefault((e["g"], e["t"]), []).append((e["r"], m))
    for (g, t), lst in sorted(groups.items()):
        print("\n%s %s" % (gc.GN[g], TYPES[t]))
        print("   %-3s %7s %6s %6s %7s %6s %6s" % ("", "BRIGHT", "HARSH", "LOW", "ATTACK", "TAIL", "MOVE"))
        for r, m in lst:
            print("   %-3s %7.0f %6.3f %6.3f %7.0f %6.1f %6.3f" % (r, m["bright"], m["harsh"], m["low"], m["attack"], m["tail"], m["move"]))
        good = [m for r, m in lst if r == "+"]
        if good:
            print("   good ones' medians: " + ", ".join("%s %.3g" % (k, float(np.median([m[k] for m in good]))) for k in keys))
        T = gc.TARGETS.get(gc.GN[g])
        if T: print("   the character's targets: " + ", ".join("%s %s-%s" % (k, *lim) for k, lim in T.items()))
if __name__ == "__main__":
    main()
