#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CPU of an old ANALOG preset against its ALLOY translation (an_to_alloy.py), on the host cost bench (tools/bench: ticks a sample).
usage: cost_ab.py [--rebuild] ["PRESET" ...]     (no names: all 47)
Each preset: ONE held note (C4) on the old engine, then on the translation; the part's voices + effects ticks, the least of 3 runs.  Also the most VOICES
ALLOY accepts on the translation (it refuses an edit past its cost allowance), so the cost of a four-note chord is the one-note ticks x the voices held.
The host ticks of two engines are compared as they are: the device's code costs differ by engine (CPU-LEDGER), so a ratio near 1 means 'about the same',
not a measured device figure."""
import os, sys, json, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "bench"))
import an_to_alloy as A, fit_alloy as F, juno_to_alloy as J, prophet_to_alloy as P, super_to_alloy as SU, strings_to_alloy as ST, acid_to_alloy as AC, vps_to_alloy as VP
ENGINE = os.environ.get("ENGINE", "ANALOG")
import bench as B

NOTE = "60"


def max_voices(L, name):
    """the most VOICES (4 .. 1) the translation holds: pdump's VOICES after setting it"""
    for v in (4, 3, 2, 1):
        _, out = F.run(["wav %s.wav" % name, "wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300"] + L + ["par 0 %d %d" % (4096 + 501, v), "wait 100", "pdump 0"], name)
        for ln in out.splitlines():
            if ln.startswith("PDUMP %d|" % 501) and int(ln.split("|")[4]) == v:
                return v
    return 1


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    O2, X = A.tables(); R = A.rows() if ENGINE == "ANALOG" else (P.rows() if ENGINE == "PROPHET" else (SU._rows() if ENGINE == "SUPER" else (ST._rows() if ENGINE == "STRINGS" else (AC._rows() if ENGINE == "ACID" else (VP._rows() if ENGINE == "VPS" else J.rows())))))
    XT = P.xtable() if ENGINE == "PROPHET" else None
    names = args or [r[0] for r in R][::int(os.environ.get("STRIDE", "1"))]
    exe = B.build(1) if "--rebuild" in sys.argv else os.path.join(B.OUT, "app1/build/host/chrysalith_host")
    os.makedirs(os.path.join(B.OUT, "scenes"), exist_ok=True)
    res = []
    for n in names:
        i = [r[0] for r in R].index(n); row = R[i][1]
        nm = "cost_%d" % os.getpid()
        _, cur = F.target(ENGINE, n, nm)
        if ENGINE == "PROPHET": L, notes = P.translate(i, n, row, cur, XT[i][0])
        elif ENGINE == "SUPER": L, notes = SU.translate(i, n, row, cur)
        elif ENGINE == "STRINGS": L, notes = ST.translate(i, n, row, cur)
        elif ENGINE == "ACID": L, notes = AC.translate(i, n, row, cur)
        elif ENGINE == "VPS": L, notes = VP.translate(i, n, row, cur)
        else: L, notes = A.translate(i, n, row, cur, O2, X) if ENGINE == "ANALOG" else (J.translate_drift if ENGINE == "DRIFT" else J.translate)(i, n, row, cur)
        mv = max_voices(L, nm)
        sc = ["wait 600", "sound 0 %s " % ENGINE + n, "wait 400", "bench notes 0 100 " + NOTE, "wait 300", "bench start", "wait 1000", "bench stop old", "bench up 0", "wait 600",
              "sound 0 ALLOY ALLOY INIT", "wait 300"] + L + ["wait 300", "bench notes 0 100 " + NOTE, "wait 300", "bench start", "wait 1000", "bench stop alloy", "bench up 0", "wait 600"]
        path = os.path.join(B.OUT, "scenes", "cost_ab.txt"); open(path, "w").write("\n".join(sc) + "\n")
        runs = [B.run(exe, path, 2) for _ in range(3)]
        best = B.least(runs)
        v = {k: sum(best[k]["part0.voices (all)"]) for k in ("old", "alloy")}
        f = {k: sum(best[k]["part0.fx (all)"]) for k in ("old", "alloy")}
        r = dict(name=n, old_v=round(v["old"], 1), alloy_v=round(v["alloy"], 1), old_fx=round(f["old"], 1), alloy_fx=round(f["alloy"], 1), alloy_voices=mv,
                 ratio=round((v["alloy"] + f["alloy"]) / max(1e-9, v["old"] + f["old"]), 2))
        res.append(r)
        print("%-18s old %6.1f+%5.1f  ALLOY %6.1f+%5.1f  ALLOY/old %.2f   ALLOY holds %d voice(s)" % (n, v["old"], f["old"], v["alloy"], f["alloy"], r["ratio"], mv), flush=True)
    json.dump(res, open("/tmp/fit/cost_ab_%s.json" % ENGINE, "w"), indent=1)


if __name__ == "__main__":
    main()
