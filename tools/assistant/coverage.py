#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the COVERAGE scan (2026-12-06). Every preset (but DRUM and INIT) x every word at +10 and -10: one host process per render (a reload inside one run is not
reproducible), one note rendered and shape-measured at once (assist.py shape / dist), the WAV deleted. Appends one JSON line per preset to
OUTDIR/coverage.jsonl (a re-run skips the presets done): {"sym","name","type","base":{lvl,body},"noise":[the same sound rendered again: its tier, D0, D1, level, vanish],"w":{WORD:{"10":[tier,D0,D1,lvl,vanish],"-10":[..]}}}
usage: tools/assistant/coverage.py ABSOLUTE_OUTDIR [THREADS] [SYM ...]      report: tools/assistant/coverage_report.py OUTDIR"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
import review_wide as W
ENG = {s: e for e, n, s, no in A.SET + A.SET2}; ENG["PROPHET"] = "PROPHET"
WORDS = list(A.T["words"])
def render(out, tag, eng, name, note, word, q):
    """one host process per render (a fresh boot: the same sound rendered twice is identical; a reload inside one run is not)"""
    f = os.path.join(out, tag + ".txt"); open(f, "w").write(A.script(eng, name, note, word, q, tag))
    subprocess.run([A.HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out); os.remove(f)
    fn = os.path.join(out, tag + ".wav"); sh = A.shape(A.load(fn)); os.remove(fn); return sh
def one(job):
    out, row = job; sym = row["sym"]; eng = ENG[sym]; name = row["name"]; note = 48 if row["type"] == "BASS" else 60; tag = "%s_%d" % (sym, row["i"])
    b = render(out, tag + "_base", eng, name, note, None, 0); res = {}
    for w in WORDS:
        for q in (10, -10):
            sh = render(out, "%s_%s_%d" % (tag, w, q), eng, name, note, w, q); dd = A.dist(b, sh)
            res.setdefault(w, {})[str(q)] = [A.tier(dd), round(dd[0], 2), round(dd[1], 2), round(sh[2] - b[2], 1), int(sh[3] < b[3] - 18)]
    return {"sym": sym, "i": row["i"], "name": name, "type": row["type"], "base": {"lvl": round(b[2], 1), "body": round(b[3], 1)}, "w": res}
def main():
    out = sys.argv[1]; th = int(sys.argv[2]) if len(sys.argv) > 2 else 12; only = sys.argv[3:]; os.makedirs(out, exist_ok=True)
    fn = os.path.join(out, "coverage.jsonl"); done = set()
    if os.path.exists(fn):
        for l in open(fn): r = json.loads(l); done.add((r["sym"], r["i"]))
    rows = [r for r in W.dataset() if r["type"] != "INIT" and r["sym"] in ENG and (not only or r["sym"] in only) and (r["sym"], r["i"]) not in done]
    print("%d presets to do (%d done)" % (len(rows), len(done)), flush=True)
    with ThreadPoolExecutor(th) as ex, open(fn, "a") as fo:
        for n, r in enumerate(ex.map(one, [(out, r) for r in rows])):
            fo.write(json.dumps(r) + "\n"); fo.flush()
            if n % 20 == 0: print(n, r["sym"], r["name"], flush=True)
if __name__ == "__main__":
    main()
