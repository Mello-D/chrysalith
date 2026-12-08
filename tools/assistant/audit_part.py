#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Part-level parameter audit (2026-12-08), the sequel to audit_params.py (the engines' own slots): the envelopes, LFOs, modulation matrix, step sequence, drawn curves and the part's
inserts (OSC+, EQ, COMP, FLANGER, FX ORDER, UNISON, TUNING, FILTER+). Most of these do nothing until something is routed to them (an LFO needs a destination, ENV 2 a matrix slot, a flanger
its AMOUNT), so each GROUP names the conditions (par id value ...) its parameters need, in a few VARIANTS (a parameter can need one of several: an LFO's RANDOM needs the S&H wave).
Each parameter is set to its lowest and highest value on each variant and each sample preset; the render is compared byte for byte (the engine is deterministic) with the same variant's
base. A parameter that changes nothing anywhere is DEAD HERE: dead, or needing a condition this script does not set; the source is read for each one it reports.
usage: audit_part.py ABS_OUTDIR [GROUP ...]   env: ENGS (default ANALOG,FM6,DIGITAL,FMINI), VEL (hex, default 64)   -> OUT/audit_part.json, a report on stdout"""
import json, os, subprocess, sys, hashlib, threading
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import review_wide as W
HOST = os.path.join(ROOT, "app/build/host/chrysalith_host")
NAME = {"FMINI": "MINI", "FORMANT": "VOICE", "HY": "HYBRID"}
OUT = None

PLAY = -1
def pid(ix): return ix if ix < 146 else 4096 + ix          # ids past P_E7 are named by the editor's index
def host(script, tag):
    f = os.path.join(OUT, tag + ".txt"); open(f, "w").write(script)
    o = subprocess.run([HOST, f, OUT], capture_output=True, text=True, cwd=OUT).stdout; os.remove(f); return o

# the matrix: slot k (1..8) SRC id, DST = +1, AMT = +2
def slot(k): return 49 + 3 * (k - 1) if k <= 4 else 219 + 3 * (k - 5)
SRC = dict(LFO=1, ENV=2, VEL=3, KEY=4, RAND=5, STEP=13, NOISE=14, LFO2=15, LFO3=16, LFO4=17, ENV2=18, ENV3=19)
DST = dict(PITCH=1, CUT=2, SHP=3, AMP=4, RATE=10, VIB=11, E1=12, E2=13, E3=14, E4=15, E5=16, E6=17, E7=18, E8=19)
def route(k, src, dst, amt): return [(slot(k), src), (slot(k) + 1, dst), (slot(k) + 2, amt)]
def lfo_route(n):                                           # LFO n heard on the cutoff and on the pitch (slots 5, 6)
    src = {1: SRC["LFO"], 2: SRC["LFO2"], 3: SRC["LFO3"], 4: SRC["LFO4"]}[n]
    r = route(5, src, DST["CUT"], 40) + route(6, src, DST["PITCH"], 20)
    return r + ([(14, 60), (13, 20)] if n == 1 else [])      # (LFO 1 also has its own targets: FILTER, PITCH)
def env_route(n):
    src = {2: SRC["ENV2"], 3: SRC["ENV3"]}[n]
    return route(5, src, DST["CUT"], 50) + route(6, src, DST["PITCH"], 25)

G = {}                                                      # group -> (ids, variants [conds], note)
LFO0 = {1: 9, 2: 180, 3: 193, 4: 206}                       # RATE, WAVE, (SKW), PHASE ..: LFO 1's are 9..12 and 151..159; 2..4's are 13 in a row
def lfo_ids(n):
    return [9, 10, 11, 12] + list(range(151, 160)) if n == 1 else list(range(LFO0[n], LFO0[n] + 13))
def lfo_wave(n): return 10 if n == 1 else LFO0[n] + 1
def lfo_mode(n): return 157 if n == 1 else LFO0[n] + 10
for n in (1, 2, 3, 4):
    G["LFO%d" % n] = (lfo_ids(n), [lfo_route(n) + [(lfo_wave(n), w), (lfo_mode(n), m)] for w in (0, 4, 5) for m in (0, 1)] + [lfo_route(n) + [(PLAY, 1)]], 60)
env1 = [1, 2, 3, 4, 8, 5, 6, 7, 146, 147, 148, 149, 150]
G["ENV1"] = (env1, [[], [(5, 50)], [(8, 1), (2, 20), (3, 0), (5, 50)], [(5, 50), (6, 25), (7, 30)]], 60)
for n, b in ((2, 160), (3, 170)):
    G["ENV%d" % n] = (list(range(b, b + 10)), [env_route(n), env_route(n) + [(b + 3, 20), (b + 4, 0)]], 60)
def curve_variants(s):                                      # curve shape s: 0..3 LFO 1..4, 4..6 ENV 1..3
    if s < 4:
        n = s + 1
        return [lfo_route(n) + [(lfo_wave(n), 5)]]
    n = s - 3
    crv = 294 + n - 1
    return [([(5, 50)] if n == 1 else env_route(n)) + [(crv, 1)]]
for s in range(7):
    nm = ("LFO%d" % (s + 1)) if s < 4 else ("ENV%d" % (s - 3))
    G["CURVE-" + nm] = (list(range(231 + 9 * s, 240 + 9 * s)), curve_variants(s), 60)
G["CURVE-ON"] = ([294, 295, 296], [[(5, 50)], env_route(2), env_route(3)], 60)
G["MSEQ"] = ([93, 94, 95] + list(range(96, 112)), [route(5, SRC["STEP"], DST["CUT"], 60) + [(93, 16), (94, 3), (95, 0), (PLAY, 1)] + [(96 + i, 127 if i % 2 else 0) for i in range(16)]], 60)
G["OSC+"] = ([299, 300, 301, 302, 303, 304], [[(299, 80)], [(299, 80), (300, 3)], [(299, 80), (300, 2)]], 60)
G["EQ"] = ([305, 306, 307, 308], [[(306, 6)], [(306, 9), (305, 3)]], 60)
G["COMP"] = ([309, 310, 311, 312, 313], [[(309, 3), (310, 30)], [(309, 4), (310, 10), (311, 10), (312, 40)]], 60)
G["FLANGER"] = ([314, 315, 316, 317, 318], [[(314, 80)], [(314, 80), (318, 40)]], 60)
G["FXORDER"] = ([319, 320, 321, 322], [[(305, 6), (309, 3), (310, 30), (314, 80), (119, 80)]], 60)
G["UNISON"] = ([323, 324], [[(37, v)] for v in (2, 3, 4, 5)], 60)
G["TUNING"] = ([325], [[]], 64)
G["FILTER+"] = ([297, 298], [[(112, 0), (113, 60)], [(112, 0), (113, 60), (114, 80)]], 60)
# the matrix: slot SRC, DST, AMT swept (a slot's SRC with DST CUT and AMT 50; its DST with SRC LFO 2; its AMT with LFO 2 -> CUT), on slot 1 and slot 8 (both id schemes)
MSRC = [("SRC=%s" % k, v) for k, v in SRC.items()]
MDST = [("DST=%s" % k, v) for k, v in DST.items()]

def ranges(tag):
    r = {}
    for l in host("wait 600\nsound 0 ANALOG INIT\nwait 300\npdump 0\n", tag).splitlines():
        if l.startswith("PDUMP "):
            p = l[6:].split("|"); r[int(p[0])] = (p[1], int(p[2]), int(p[3]))
    return r
def render(eng, name, note, conds, tag):
    play = any(i == PLAY for i, _ in conds)                  # (PLAY: the transport runs, for what follows its clock: the step sequence, a bar retrigger)
    s = "wait 600\nsound 0 %s %s\nwait 300\n" % (NAME.get(eng, eng), name) + "".join("par 0 %d %d\n" % (pid(i), v) for i, v in conds if i != PLAY) + \
        ("tap PLAY\nwait 200\n" if play else "") + "wait 100\nwav %s.wav\nmidi 90 %02x %s\nwait 1500\nmidi 80 %02x 0\nwait 900\nwavstop\n" % (tag, note, os.environ.get("VEL", "64"), note)
    host(s, tag); fn = os.path.join(OUT, tag + ".wav"); h = hashlib.md5(open(fn, "rb").read()).hexdigest(); os.remove(fn); return h
def with_(conds, ix, v): return [c for c in conds if c[0] != ix] + [(ix, v)]
_cache = {}
_lock = threading.Lock()
def base(eng, row, note, vi, conds, grp):
    k = (grp, eng, row["i"], note, vi, tuple(conds))
    with _lock:
        if k not in _cache: _cache[k] = render(eng, row["name"], note, conds, "b_%s_%s_%d_%d_%d" % (grp, eng, row["i"], note, vi))
        return _cache[k]
def job(j):
    grp, eng, row, vi, conds, ix, v, note = j
    return (grp, ix, v, eng, vi, render(eng, row["name"], note, with_(conds, ix, v), "j_%s_%s_%d_%d_%d_%d" % (grp, eng, row["i"], ix, v, vi)) != base(eng, row, note, vi, conds, grp))
def main():
    global OUT
    OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True); d = W.dataset(); want = sys.argv[2:]
    engs = os.environ.get("ENGS", "ANALOG,FM6,DIGITAL,FMINI").split(",")
    pick = []
    for e in engs:
        rows = [r for r in d if r["sym"] == e and r["type"] not in ("INIT", "BASS", "DRUM")]
        pick.append((e, rows[len(rows) // 2]))
    rg = ranges("rg"); jobs = []; names = {}
    def add(grp, ids, variants, note):
        for ix in ids:
            if ix not in rg: continue
            nm, lo, hi = rg[ix]; names[(grp, ix)] = nm
            for e, row in pick:
                for vi, conds in enumerate(variants):
                    for v in (range(lo, hi + 1) if hi - lo <= 8 else (lo, hi)): jobs.append((grp, e, row, vi, conds, ix, v, note))
    for grp, (ids, variants, note) in G.items():
        if not want or grp in want: add(grp, ids, variants, note)
    if not want or "MATRIX" in want:                          # the matrix, one slot at a time (slot 1 and slot 8)
        for sl in (1, 8):
            for nm, v in MSRC:
                add("MATRIX%d" % sl, [], [], 72)
                for e, row in pick: jobs.append(("MATRIX%d" % sl, e, row, 0, route(sl, 0, DST["CUT"], 50) + [(PLAY, 1), (93, 16), (94, 3)] + [(96 + i, 127 if i % 2 else 0) for i in range(16)], slot(sl), v, 72)); names[("MATRIX%d" % sl, slot(sl))] = "SRC"
            for nm, v in MDST:
                for e, row in pick: jobs.append(("MATRIX%d" % sl + "d", e, row, 0, route(sl, SRC["LFO2"], 0, 50) + [(180, 60), (14, 60)], slot(sl) + 1, v, 72)); names[("MATRIX%dd" % sl, slot(sl) + 1)] = "DST"
            for e, row in pick: jobs.append(("MATRIX%da" % sl, e, row, 0, route(sl, SRC["LFO2"], DST["CUT"], 0), slot(sl) + 2, 63, 72)); names[("MATRIX%da" % sl, slot(sl) + 2)] = "AMT"
    print(len(jobs), "renders", flush=True)
    with ThreadPoolExecutor(16) as ex: out = list(ex.map(job, jobs))
    res = {}
    for grp, ix, v, eng, vi, ch in out:
        x = res.setdefault((grp, ix, v) if grp.startswith("MATRIX") else (grp, ix), [])
        x.append((eng, vi, ch))
    rep = {}
    for k, x in sorted(res.items()):
        alive = [(e, vi) for e, vi, c in x if c]
        grp, ix = k[0], k[1]; label = names.get((grp, ix), "?") + ("=%d" % k[2] if len(k) > 2 else "")
        rep["%s %d %s" % (grp, ix, label)] = sorted({e for e, _ in alive})
        print("%-12s %3d %-12s %s" % (grp, ix, label, ("changes on " + ",".join(sorted({e for e, _ in alive}))) if alive else "DEAD HERE"), flush=True)
    json.dump(rep, open(os.path.join(OUT, "audit_part.json"), "w"), indent=1)
if __name__ == "__main__":
    main()
