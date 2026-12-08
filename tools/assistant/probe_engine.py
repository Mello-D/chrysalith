#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the ENGINE PROBE (2026-12-06). For one engine: a sample of its presets x every candidate parameter set to 15% and 85% of its range (one host
process per render), measured against the preset's own render: dB change in the low (80-250 Hz) / mid (250-2k) / high (2k-12k) bands, level, the sustain (late envelope
relative to the peak), the attack time, the tier (assist.dist).  Writes OUT/probe_ENG.jsonl (re-run skips the presets done).
usage: probe_engine.py ENG ABS_OUTDIR [NPRESETS=40] [THREADS=12]"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
import review_wide as W
VF = 4096                      # par ID for a patch setting: 4096 + (ix - P_COUNT) ... see CAND (ix is the ix of pdump)
E = [(138 + i) for i in range(8)]
CAND = {  # name: (ix, lo, hi) of the whole range; ix >= 326 are patch settings (par id 0x1000 + ix)
 "PROPHET": [138, 139, 140, 141, 142, 143, 144, 145, 361, 362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 347, 348, 359, 360, 298, 1, 2, 3, 4, 44, 305, 306, 307],
 "ANALOG": [138, 139, 140, 141, 142, 143, 144, 145, 347, 358, 357, 345, 346, 348, 339, 338, 298, 1, 2, 3, 4, 44, 305, 306, 307],
 "JUNO": [138, 139, 140, 141, 142, 143, 144, 145, 298, 1, 2, 3, 4, 44, 305, 306, 307]}
def ranges(eng, name):
    f = os.path.join(OUT, "rng_%s.txt" % eng); open(f, "w").write("wait 600\nsound 0 %s %s\nwait 300\npdump 0\n" % (eng, name))
    o = subprocess.run([A.HOST, f, OUT], capture_output=True, text=True, cwd=OUT).stdout; r = {}
    for l in o.splitlines():
        if l.startswith("PDUMP "):
            p = l[6:].split("|"); r[int(p[0])] = (p[1], int(p[2]), int(p[3]))
    return r
def desc(sh):
    sp, env, lvl, body = sh; p = 10 ** (sp / 10)
    def band(a, b): return 10 * np.log10(p[a:b].sum() + 1e-12)
    pk = env.max(); late = env[int(.3 / .02):int(1.0 / .02)].mean() - pk if len(env) > 50 else -99
    att = int(np.argmax(env > pk - 6)) * 20
    return [band(0, 6), band(6, 16), band(16, 24), lvl, body, late, att]
def render(tag, eng, name, note, ix, v):
    f = os.path.join(OUT, tag + ".txt"); pid = 0 if ix is None else ix if ix < 326 else 4096 + ix
    s = ["wait 600", "sound 0 %s %s" % (eng, name), "wait 300"] + (["par 0 %d %d" % (pid, v)] if ix is not None else []) + ["wait 100", "wav %s.wav" % tag,
         "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""]
    open(f, "w").write("\n".join(s)); subprocess.run([A.HOST, f, OUT], check=True, stdout=subprocess.DEVNULL, cwd=OUT); os.remove(f)
    fn = os.path.join(OUT, tag + ".wav"); sh = A.shape(A.load(fn)); os.remove(fn); return sh
def one(job):
    eng, row, rg = job; name = row["name"]; note = 48 if row["type"] == "BASS" else 60; tag = "%s_%d" % (eng, row["i"])
    b = render(tag + "_b", eng, name, note, None, 0); bd = desc(b); res = {}
    for ix in CAND[eng]:
        if ix not in rg: continue
        nm, lo, hi = rg[ix]
        for fr in (15, 85):
            v = lo + (hi - lo) * fr // 100; sh = render("%s_%d_%d" % (tag, ix, fr), eng, name, note, ix, v)
            d = np.array(desc(sh)) - np.array(bd); dd = A.dist(b, sh)
            res.setdefault(str(ix), {})[str(fr)] = [round(float(x), 1) for x in d] + [A.tier(dd), round(dd[0], 1), round(dd[1], 1), int(sh[3] < b[3] - 18)]
    return {"i": row["i"], "name": name, "type": row["type"], "base": [round(float(x), 1) for x in bd], "r": res}
def main():
    global OUT
    eng = sys.argv[1]; OUT = sys.argv[2]; n = int(sys.argv[3]) if len(sys.argv) > 3 else 40; th = int(sys.argv[4]) if len(sys.argv) > 4 else 12; os.makedirs(OUT, exist_ok=True)
    rows = [r for r in W.dataset() if r["sym"] == eng and r["type"] != "INIT"]; step = max(1, len(rows) // n); rows = rows[::step][:n]
    fn = os.path.join(OUT, "probe_%s.jsonl" % eng); done = set()
    if os.path.exists(fn):
        for l in open(fn): done.add(json.loads(l)["i"])
    rg = ranges(eng, rows[0]["name"]); rows = [r for r in rows if r["i"] not in done]; print(len(rows), "presets to do", flush=True)
    with ThreadPoolExecutor(th) as ex, open(fn, "a") as fo:
        for k, r in enumerate(ex.map(one, [(eng, r, rg) for r in rows])):
            fo.write(json.dumps(r) + "\n"); fo.flush(); print(k, r["name"], flush=True)
if __name__ == "__main__":
    main()
