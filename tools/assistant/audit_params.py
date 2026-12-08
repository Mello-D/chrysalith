#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Engine parameter audit (2026-12-08): for every engine, each of its own slots (par ids 138..145 and the patch settings 326 up), on a few presets: the slot at its lowest and
highest value against the preset's own render, byte for byte (the engine is deterministic). A slot that changes nothing anywhere is DEAD HERE: either dead, or conditional (it needs
another set: probe_cond.py), and the source is read for each. usage: audit_params.py ABS_OUTDIR [ENG ...]  -> OUT/audit.json, a report on stdout"""
import json, os, subprocess, sys, hashlib
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
def host(script, tag):
    f = os.path.join(OUT, tag + ".txt"); open(f, "w").write(script)
    o = subprocess.run([HOST, f, OUT], capture_output=True, text=True, cwd=OUT).stdout; os.remove(f); return o
NAME = {"FMINI": "MINI", "FORMANT": "VOICE", "HY": "HYBRID"}
def esc(n): return n
def ranges(eng, name, tag):
    r = {}
    for l in host("wait 600\nsound 0 %s %s\nwait 300\npdump 0\n" % (NAME.get(eng, eng), name), tag).splitlines():
        if l.startswith("PDUMP "):
            p = l[6:].split("|"); ix = int(p[0])
            if 138 <= ix <= 145 or (ix >= 326 and eng in ("PROPHET", "ANALOG")): r[ix] = (p[1], int(p[2]), int(p[3]))
    return r
def render(eng, name, note, ix, v, tag):
    pid = 0 if ix is None else ix if ix < 326 else 4096 + ix
    s = "wait 600\nsound 0 %s %s\nwait 300\n" % (NAME.get(eng, eng), name) + ("par 0 %d %d\n" % (pid, v) if ix is not None else "") + \
        "wait 100\nwav %s.wav\nmidi 90 %02x %s\nwait 900\nmidi 80 %02x 0\nwait 900\nwavstop\n" % (tag, note, os.environ.get("VEL", "64"), note)
    host(s, tag); fn = os.path.join(OUT, tag + ".wav"); h = hashlib.md5(open(fn, "rb").read()).hexdigest(); os.remove(fn); return h
def job(j):
    eng, row, ix, nm, lo, hi = j; note = 48 if row["type"] == "BASS" else 60; t = "%s_%d_%d" % (eng, row["i"], ix)
    b = render(eng, row["name"], note, None, 0, t + "b")
    return (eng, ix, nm, row["i"], [render(eng, row["name"], note, ix, v, t + str(k)) != b for k, v in enumerate((lo, hi))])
def main():
    global OUT
    OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); d = W.dataset(); engs = sys.argv[2:] or sorted({r["sym"] for r in d}); res = {}
    for eng in engs:
        rows = [r for r in d if r["sym"] == eng and r["type"] != "INIT"]
        if not rows: continue
        np_ = int(os.environ.get("PICKS", 4)); pick = [rows[i * (len(rows) - 1) // (np_ - 1)] for i in range(np_)] if len(rows) > np_ else rows
        rg = ranges(eng, pick[0]["name"], "rg_" + eng)
        jobs = [(eng, r, ix, nm, lo, hi) for r in pick for ix, (nm, lo, hi) in rg.items()]
        with ThreadPoolExecutor(16) as ex: out = list(ex.map(job, jobs))
        e = {}
        for _, ix, nm, i, ch in out:
            x = e.setdefault(ix, [nm, False]); x[1] = x[1] or any(ch)
        res[eng] = {str(k): v for k, v in e.items()}
        dead = ["%d %s" % (k, v[0]) for k, v in sorted(e.items()) if not v[1]]
        print(eng, len(e), "slots; changes nothing on %d presets:" % len(pick), ", ".join(dead) or "-", flush=True)
    json.dump(res, open(os.path.join(OUT, "audit.json"), "w"), indent=1)
if __name__ == "__main__":
    main()
