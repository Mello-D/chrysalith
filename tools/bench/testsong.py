#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CPU's test project: the bench's scenes as sections of PROJECT 4, in a backup file the FM-1 can take (the
installer's backup page, or base/tools/fm1_backup.py restore), so the device is read on the same music every time.

    tools/bench/testsong.py [OUT]      (default tools/bench/chrysalith-cpu-tests.bak, kept in the repo: the same music every reading;
                                       made again when a section's format changes: song.c SEC_MAGIC)

PROJECT 4's sections (each recorded on the host from power-on's project, as tools/bench/bench.py's scenes):
  A  S1   CHORDS (TINE EP, SELENITE) alone: C F Dm Em, a bar each, held, strummed over; its K2..K4 100 %
  B  S2D  the four power-on tracks, 16ths on every one; every track's K2..K4 100 %  (the bar)
  C  S3   demo.txt's loop's CHORDS and the drum beat; BASS and LEAD muted; the knobs at power-on's
  D  S2   demo.txt's loop (CHORDS BASS LEAD) and the drum beat; every track's K2..K4 100 %
On the FM-1: SAVE, K1 PROJECT 4, K2 the section, K3 LOAD, OCT+; then PLAY. A restore replaces the settings and all
four projects (app.h APP_BACKUP_OBJS)."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench as B  # noqa: E402

PROJ = 3                                     # PROJECT 4


def s1_chords():
    """CHORDS recorded from stop (a bar counted in): C F Dm Em a bar each, the chord held, a strum over it (S1's
    hands); then stopped"""
    s = ["expect track 0", "tap REC", "wait %d" % B.BAR]
    for k in (0, 4, 2, 3):
        s += ["key %d down 100" % k, "wait 300", "strum 7 15 40", "wait %d" % (B.BAR - 300 - 9 * 40 - 30),
              "key %d up" % k, "wait 30"]
    return s + ["tap REC", "wait 50", "tap PLAY", "wait 2000"]


def save_as(sec, first):
    """the music now as PROJECT 4's section sec (SAVE's PROJECT page: K1 the project, K2 the section, K4 SAVE, OCT+);
    then the autosave's wait (the index kept), and a power-on for the next one. (The host's power-on keeps the page's
    section: K2 one on from the last; sused checks it)"""
    s = ["tap HOME", "wait 30", "tap SAVE", "wait 30", "expect page 40"]
    if first:
        s += ["turn K1 1"] * PROJ + ["wait 30"]
    s += ["expect proj %d" % PROJ] + ["turn K2 1"] * (0 if first else 1) + ["turn K4 1", "wait 30", "tap OCT+", "wait 300",
                                                             "tap HOME", "wait 3000"]
    return s + ["expect sused %d" % ((1 << (sec + 1)) - 1), "reboot", "wait 600"]


def script(out):
    s = ["# the CPU's test project (tools/bench/testsong.py): PROJECT 4, A S1, B S2D, C S3, D S2", "wait 600"]
    s += ["turn K2 64 2", "turn K3 64 2", "turn K4 64 2", "wait 100"] + s1_chords() + save_as(0, True)
    k, _ = B.knobs_up([3, 2, 1, 0], 3)
    s += B.dense_tracks() + k + save_as(1, False)
    m, _ = B.mute([1, 2], 2)
    s += B.demo_loop() + B.drum_beat() + m + save_as(2, False)
    k, _ = B.knobs_up([2, 1, 0, 3], 2)
    s += B.demo_loop() + B.drum_beat() + k + save_as(3, False)
    return s + ["backup out:%s" % os.path.basename(out)]


def main():
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(B.ROOT, "tools/bench/chrysalith-cpu-tests.bak"))
    exe = os.path.join(B.ROOT, "app/build/host/chrysalith_host")
    if not os.path.exists(exe):
        sys.exit("testsong: build the host first (./build.sh --host)")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    path = os.path.join(B.OUT, "scenes", "testsong.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write("\n".join(script(out)) + "\n")
    r = subprocess.run([exe, path, os.path.dirname(out)], capture_output=True, text=True)
    if r.returncode or "FAIL" in r.stdout or not os.path.exists(out):
        sys.exit("testsong: the script failed\n" + r.stdout[-3000:] + r.stderr[-2000:])
    print("testsong: %s (%d bytes): PROJECT 4, A S1, B S2D, C S3, D S2" % (out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
