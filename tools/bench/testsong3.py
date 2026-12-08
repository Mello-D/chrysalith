#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CPU's test project, third set (2026-12-04): the worst REALISTIC case of the features added since the first set, and
the split of set 2's E (4 dropouts, 9 voices cut) into its parts. PROJECT 4 of a backup file the FM-1 can take (the installer's
backup page); a restore replaces the settings and all four projects.

    tools/bench/testsong3.py [OUT]     (default tools/bench/chrysalith-cpu-tests3.bak)

Every section: the S2D scene (the four power-on tracks, 16ths on every one), RELEASE 100 on the three pitched tracks (the notes
overlap: more voices at once than set 2), then:
  A  REAL   what a player would build, each part what suits it, all four parts:
            CHORDS: UNI2, OSC+ saw, 24 dB, EQ, FLANGER, LFO 2 + ENV 2 -> CUT.  BASS: 24 dB + DRIVE, OSC+ sine an octave down, COMP,
            ENV 2 -> CUT.  LEAD: UNI2, FLANGER, EQ, LFO 3 -> PITCH, LFO 2 -> SHP.  DRUMS: EQ, COMP
  B  CEIL   every feature on all four parts (set 2's E, UNI4, plus the drums' effects): the ceiling
  C  U+O    UNI4 + OSC+ on the three pitched tracks, nothing else (is OSC+ the cost UNI multiplies?)
  D  U+S    UNI4 + the sum's effects (24 dB, DRIVE, EQ, COMP, FLANGER) on the three pitched tracks, no OSC+
  E  OSC    OSC+ alone on the three pitched tracks
On the FM-1: SAVE, K1 PROJECT 4, K2 the section, K3 LOAD, OCT+, PLAY; GLO MENU's CPU STATS reset, ~30 s; CPU / PEAK / DROPOUTS / VOICES CUT."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench as B  # noqa: E402
import testsong as T  # noqa: E402

P = 4096
SRC = {"LFO2": 15, "LFO3": 16, "LFO4": 17, "ENV2": 18, "ENV3": 19}
DST = {"PITCH": 1, "CUT": 2, "SHP": 3}
SLOT = [49, 52, 55, 58, 219]                    # P_M1SRC .. P_M5SRC (DST +1, AMT +2)
REL100 = [(4, 100)]
UNI2, UNI4 = [(37, 4), (44, 40), (323, 2), (324, 60)], [(37, 5), (44, 60), (323, 2), (324, 50)]   # VOICE, DETUNE, PHASE EVEN, BLEND
OSC_SAW = [(299, 60), (300, 2)]
OSC_SUB = [(299, 70), (300, 0), (301, -1)]
OSC_PUL = [(299, 80), (300, 3), (301, -1), (303, 30), (304, 60)]
F24 = [(297, 1)]
F24D = [(297, 1), (298, 60)]
EQ_SOFT = [(306, -3), (307, 4)]
EQ_ALL = [(305, 6), (306, -6), (307, 8)]
COMP = [(309, 2), (310, 40), (313, 20)]
COMP_ALL = [(309, 3), (310, 40), (313, 30)]
FLANGE = [(314, 40), (318, 30)]
FLANGE_ALL = [(314, 100), (318, 60)]


def mod(*slots):
    s = []
    for (src, dst, amt), base in zip(slots, SLOT):
        s += [(base, SRC[src]), (base + 1, DST[dst]), (base + 2, amt)]
    return s


REAL = {0: UNI2 + OSC_SAW + F24 + EQ_SOFT + FLANGE + mod(("LFO2", "CUT", 30), ("ENV2", "CUT", 50)),
        1: F24D + OSC_SUB + COMP + mod(("ENV2", "CUT", 60)),
        2: UNI2 + FLANGE + EQ_SOFT + mod(("LFO3", "PITCH", 8), ("LFO2", "SHP", 30)),
        3: [(305, 4), (307, 3)] + COMP}
ALLM = mod(("LFO2", "CUT", 40), ("LFO3", "SHP", 30), ("LFO4", "PITCH", 10), ("ENV2", "CUT", 50), ("ENV3", "SHP", 40))
CEIL = {t: UNI4 + OSC_PUL + F24D + EQ_ALL + COMP_ALL + FLANGE_ALL + ALLM for t in (0, 1, 2)}   # (34 edits + REL a track)
CEIL[3] = EQ_ALL + COMP_ALL + FLANGE_ALL
SECTIONS = [("REAL", REAL), ("CEIL", CEIL),
            ("U+O", {t: UNI4 + OSC_SAW for t in (0, 1, 2)}),
            ("U+S", {t: UNI4 + F24D + EQ_ALL + COMP_ALL + FLANGE_ALL for t in (0, 1, 2)}),
            ("OSC", {t: OSC_SAW for t in (0, 1, 2)})]


def pars(setup):
    s = []
    for t in (0, 1, 2):
        s += ["epar %d %d %d" % (t, P + i, v) for i, v in REL100]
    for t, items in setup.items():
        s += ["epar %d %d %d" % (t, P + i, v) for i, v in items]
    return s + ["wait 100"]


def script(out):
    s = ["# the CPU's test project, third set (tools/bench/testsong3.py): PROJECT 4, A REAL, B CEIL, C U+O, D U+S, E OSC", "wait 600",
         "turn K2 64 2", "turn K3 64 2", "turn K4 64 2", "wait 100"]
    for n, (name, setup) in enumerate(SECTIONS):
        s += B.dense_tracks() + pars(setup) + T.save_as(n, n == 0)
    return s + ["backup out:%s" % os.path.basename(out)]


def main():
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(B.ROOT, "tools/bench/chrysalith-cpu-tests3.bak"))
    exe = os.path.join(B.ROOT, "app/build/host/chrysalith_host")
    if not os.path.exists(exe):
        sys.exit("testsong3: build the host first (./build.sh --host)")
    path = os.path.join(B.OUT, "scenes", "testsong3.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write("\n".join(script(out)) + "\n")
    r = subprocess.run([exe, path, os.path.dirname(out)], capture_output=True, text=True)
    if r.returncode or "FAIL" in r.stdout or not os.path.exists(out):
        sys.exit("testsong3: the script failed\n" + r.stdout[-3000:] + r.stderr[-2000:])
    print("testsong3: %s (%d bytes): PROJECT 4, A REAL, B CEIL, C U+O, D U+S, E OSC" % (out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
