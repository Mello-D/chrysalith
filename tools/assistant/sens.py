#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the per-engine SENSITIVITY SCAN (2026-12-06). For each engine's spread preset, every settable parameter (host "pdump") is set
to 20 % and to 80 % of its range, one note rendered each, and measured (assist.py's measures); what each parameter does to each measure is
the score of the move from its low to its high (assist.py score(): 1.0 = the smallest change that counts). The tables of words.json are then
chosen from this, not guessed.
usage: tools/assistant/sens.py ABSOLUTE_OUTDIR [ENGINE ...]    renders (each WAV is measured and deleted at once) and writes OUTDIR/sens.json and OUTDIR/sens.txt"""
import json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
import review_wide as W
SYM = {v: k for k, v in W.p_ids().items()}
MEAS = ["centroid", "flat", "low", "pres", "attack", "punch", "tail", "release", "width", "motion", "inharm", "wob", "rms"]
import math
def sc2(metric, b, lo, hi):
    """lo -> hi as a score (1.0 = the smallest change that counts): a ratio measure by its log (floored at a thousandth of the base), a share by its difference"""
    k, t = A.SIG[metric]
    if k == "abs": return (hi[metric] - lo[metric]) / t
    e = abs(b[metric]) * 1e-3 + 1e-12
    return max(-50.0, min(50.0, math.log((hi[metric] + e) / (lo[metric] + e)) / math.log(1 + t)))
def pdump(out, eng, name):
    f = os.path.join(out, "pd-%s.txt" % eng); open(f, "w").write("wait 600\nsound 0 %s %s\nwait 300\npdump 0\n" % (eng, name))
    r = subprocess.run([A.HOST, f, out], capture_output=True, text=True, cwd=out); ps = []
    for ln in r.stdout.splitlines():
        if ln.startswith("PDUMP "):
            ix, lab, mn, mx, cur, fmt = ln[6:].split("|"); ps.append((int(ix), lab, int(mn), int(mx), int(cur), int(fmt)))
    return ps
def render(args):
    """one render, measured at once and the WAV deleted (a scan is some 15 000 of them: 3.4 MB each); returns the measures"""
    out, tag, eng, name, note, ix, v = args
    f = os.path.join(out, tag + ".txt")
    open(f, "w").write("\n".join(["wait 600", "sound 0 %s %s" % (eng, name), "wait 300"] + (["par 0 %d %d" % (0x1000 + ix, v)] if ix is not None else []) +
        ["wait 100", "wav %s.wav" % tag, "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""]))
    subprocess.run([A.HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    m = A.measure(A.load(os.path.join(out, tag + ".wav")), note)
    os.remove(f); os.remove(os.path.join(out, tag + ".wav"))
    return {k: float(x) for k, x in m.items()}
def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); only = sys.argv[2:]
    sset = [s for s in A.SET + A.SET2 if not only or s[0] in only or s[2] in only]; res = {}; plist = {}; M = {}
    for eng, name, sym, note in sset:
        plist[sym] = pdump(out, eng, name)
    jobs = []
    for eng, name, sym, note in sset:
        jobs.append((out, "%s-base" % sym, eng, name, note, None, 0))
        for ix, lab, mn, mx, cur, fmt in plist[sym]:
            for k, fr in (("lo", .2), ("hi", .8)): jobs.append((out, "%s-p%d-%s" % (sym, ix, k), eng, name, note, ix, int(round(mn + fr * (mx - mn)))))
    print("%d renders" % len(jobs), flush=True)
    with ThreadPoolExecutor(6) as ex:
        for j, m in zip(jobs, ex.map(render, jobs)): M[j[1]] = m
    lines = []
    for eng, name, sym, note in sset:
        b = M[sym + "-base"]; rows = []
        if b["rms"] < 1e-4: lines.append("%s: silent base" % sym); continue
        for ix, lab, mn, mx, cur, fmt in plist[sym]:
            lo = M["%s-p%d-lo" % (sym, ix)]; hi = M["%s-p%d-hi" % (sym, ix)]
            if lo["rms"] < 1e-4 or hi["rms"] < 1e-4: sc = {m: 0.0 for m in MEAS}; sc["rms"] = float(hi["rms"] - lo["rms"]); sil = 1
            else: sc = {m: float(sc2(m, b, lo, hi)) for m in MEAS}; sil = 0
            rows.append(dict(ix=ix, sym=SYM.get(ix, str(ix)), label=lab, min=mn, max=mx, cur=cur, fmt=fmt, silent=sil, score=sc))
        res[sym] = rows
        lines.append("== %s (%s)" % (sym, name))
        for m in MEAS[:-1]:
            top = sorted(rows, key=lambda r: -abs(r["score"][m]))[:6]
            lines.append("  %-9s %s" % (m, "  ".join("%s %+.1f" % (r["sym"], r["score"][m]) for r in top if abs(r["score"][m]) >= 1)))
    json.dump(res, open(os.path.join(out, "sens.json"), "w")); open(os.path.join(out, "sens.txt"), "w").write("\n".join(lines) + "\n"); print("\n".join(lines))
if __name__ == "__main__":
    main()
