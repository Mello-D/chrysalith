#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CPU's test project, second set (2026-12-04): the features added since the first (modulation sources, unison, the
filter / oscillator / effects gaps), as sections of PROJECT 4 in a backup file the FM-1 can take (the installer's backup
page, or base/tools/fm1_backup.py restore). The first set (testsong.py) stays as it is; a restore replaces the settings and
all four projects, so load one file or the other.

    tools/bench/testsong2.py [OUT]     (default tools/bench/chrysalith-cpu-tests2.bak; made again when a section's format changes)

PROJECT 4's sections (each: the S2D scene, the four power-on tracks with 16ths on every one, then the settings below on the
three pitched tracks; DRUMS left alone):
  A  BASE  nothing added (= the first set's B, S2D, for the reading to compare with)
  B  MOD   matrix slots 1..5: LFO 2 -> CUT, LFO 3 -> SHP, LFO 4 -> PITCH, ENV 2 -> CUT, ENV 3 -> SHP
  C  UNI   VOICE UNI4, DETUNE 60, PHASE EVEN, BLEND 50
  D  FX    FILTER 24 dB + DRIVE, OSC+ (pulse, synced), EQ, COMP, FLANGER
  E  ALL   B + C + D together (the worst case; 34 edits a track, SYN_EDIT_MAX 36)
On the FM-1: SAVE, K1 PROJECT 4, K2 the section, K3 LOAD, OCT+; then PLAY; GLO MENU's CPU STATS reset, ~30 s, photograph
CPU / PEAK / DROPOUTS / VOICES CUT (CPU-LEDGER.md, How to measure)."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench as B  # noqa: E402
import testsong as T  # noqa: E402

P = 4096                                       # par T ID V: 0x1000 + the parameter's id (core.h P_*)
SRC = {"LFO2": 15, "LFO3": 16, "LFO4": 17, "ENV2": 18, "ENV3": 19}
DST = {"PITCH": 1, "CUT": 2, "SHP": 3}
SLOT_SRC = [49, 52, 55, 58, 219]               # P_M1SRC .. P_M4SRC, P_M5SRC (DST is +1, AMT +2)
MOD = [("LFO2", "CUT", 40), ("LFO3", "SHP", 30), ("LFO4", "PITCH", 10), ("ENV2", "CUT", 50), ("ENV3", "SHP", 40)]
UNI = [(37, 5), (44, 60), (323, 2), (324, 50)]                                  # VOICE UNI4, DETUNE, PHASE EVEN, BLEND
FX = [(297, 1), (298, 80), (299, 80), (300, 3), (301, -1), (303, 30), (304, 60),   # SLOPE 24, DRIVE, OSC+ LEVEL WAVE OCT PW SYNC
      (305, 6), (306, -6), (307, 8), (309, 3), (310, 40), (313, 30), (314, 100), (318, 60)]   # EQ LO MID HI, COMP RAT THR MK, FLANGER AMT FDBK
SECTIONS = [("BASE", []), ("MOD", ["mod"]), ("UNI", ["uni"]), ("FX", ["fx"]), ("ALL", ["mod", "uni", "fx"])]


def pars(kinds, tracks=(0, 1, 2)):
    s = []
    for t in tracks:
        for k in kinds:
            if k == "mod":
                for (src, dst, amt), base in zip(MOD, SLOT_SRC):
                    s += ["epar %d %d %d" % (t, P + base, SRC[src]), "epar %d %d %d" % (t, P + base + 1, DST[dst]),
                          "epar %d %d %d" % (t, P + base + 2, amt)]
            else:
                s += ["epar %d %d %d" % (t, P + i, v) for i, v in {"uni": UNI, "fx": FX}[k]]
    return s + ["wait 100"]


def script(out):
    s = ["# the CPU's test project, second set (tools/bench/testsong2.py): PROJECT 4, A BASE, B MOD, C UNI, D FX, E ALL", "wait 600",
         "turn K2 64 2", "turn K3 64 2", "turn K4 64 2", "wait 100"]
    for n, (name, kinds) in enumerate(SECTIONS):
        s += B.dense_tracks() + pars(kinds) + T.save_as(n, n == 0)
    return s + ["backup out:%s" % os.path.basename(out)]


def main():
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(B.ROOT, "tools/bench/chrysalith-cpu-tests2.bak"))
    exe = os.path.join(B.ROOT, "app/build/host/chrysalith_host")
    if not os.path.exists(exe):
        sys.exit("testsong2: build the host first (./build.sh --host)")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    path = os.path.join(B.OUT, "scenes", "testsong2.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write("\n".join(script(out)) + "\n")
    r = subprocess.run([exe, path, os.path.dirname(out)], capture_output=True, text=True)
    if r.returncode or "FAIL" in r.stdout or not os.path.exists(out):
        sys.exit("testsong2: the script failed\n" + r.stdout[-3000:] + r.stderr[-2000:])
    print("testsong2: %s (%d bytes): PROJECT 4, A BASE, B MOD, C UNI, D FX, E ALL" % (out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
