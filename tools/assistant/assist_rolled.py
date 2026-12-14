#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The sound assistant on ROLLED ALLOY sounds (2026-12-15). assist.py measures presets at absolute knob positions; the knob is absolute and each word RESTS where the
sound already is (edit.c as_standing), so on a rolled sound +5 can mean "darker than the rest". This rolls ALLOY sounds (TYPE x SEED), asks the firmware for each word's rest
(host command "assist T WORD 0" prints it), renders the rest and the steps 5 and 10 each side of it, and prints per word: how many sounds had room, and by the word's OWN metric
(words.json expect) how many moved the right way / not at all / the wrong way.
usage: tools/assistant/assist_rolled.py [TYPES 0,1,..7] [SEEDS 1,2,..5] [WORDS A,B] [OUT.json]   (needs the host build: ./build.sh --host)"""
import os, sys, subprocess, tempfile, re, json, collections
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import assist as A
WORDS = list(A.T["words"])
args = [a for a in sys.argv[1:]]
TYPES = [int(x) for x in (args[0].split(",") if args else "0,1,2,3,4,5,6,7".split(","))]
SEEDS = [int(x) for x in (args[1].split(",") if len(args) > 1 else "1,2,3,4,5".split(","))]
ONLY = args[2].split(",") if len(args) > 2 else WORDS
OUTJ = args[3] if len(args) > 3 else "/tmp/as_rel.json"
HOST = A.HOST
def setup(ty, seed):
    return ["wait 600", "sound 0 ALLOY ALLOY INIT", "wait 300", "par 0 4602 %d" % ty, "par 0 353 %d" % (3 + seed * 7 % 6), "par 0 352 %d" % seed, "wait 300"]
def rests(ty, seed):
    L = setup(ty, seed) + ["assist 0 %s 0" % w for w in ONLY] + ["wait 20", ""]
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(L))
        r = subprocess.run([HOST, d + "/s.txt", d], capture_output=True, text=True, cwd=d, timeout=120)
    out = {}
    for l in r.stdout.splitlines():
        m = re.match(r"assist (\w+) 0: \d+ changes \(rest (-?\d+)\)", l)
        if m: out[m.group(1)] = int(m.group(2))
    return out
def render(a):
    ty, seed, word, q = a
    note = 0x2d if ty == 1 else 0x39
    L = setup(ty, seed)
    if word: L.append("assist 0 %s %d apply" % (word, q))
    L += ["wait 100", "wav o.wav", "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""]
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(L))
        subprocess.run([HOST, d + "/s.txt", d], check=True, stdout=subprocess.DEVNULL, cwd=d, timeout=300)
        x = A.load(d + "/o.wav")
    return a, A.measure(x, note), A.shape(x)
sounds = [(t, s) for t in TYPES for s in SEEDS]
with ThreadPoolExecutor(8) as ex: R = dict(zip(sounds, ex.map(lambda a: rests(*a), sounds)))
jobs = [(t, s, None, 0) for t, s in sounds]
for (t, s) in sounds:
    for w in ONLY:
        r = R[(t, s)][w]
        for name, q in (("u5", min(10, r + 5)), ("d5", max(-10, r - 5)), ("u10", 10), ("d10", -10)):
            if q != r: jobs.append((t, s, w, q))
jobs = list(dict.fromkeys(jobs))
with ThreadPoolExecutor(8) as ex: res = {r[0]: r for r in ex.map(render, jobs)}
rows = collections.defaultdict(list)
for (t, s) in sounds:
    _, b, sb = res[(t, s, None, 0)]
    for w in ONLY:
        r = R[(t, s)][w]; metric, d = A.T["expect"][w]; row = dict(rest=r)
        for name, q in (("u5", min(10, r + 5)), ("d5", max(-10, r - 5)), ("u10", 10), ("d10", -10)):
            if q == r: row[name] = None; continue
            _, m, sh = res[(t, s, w, q)]
            dd = A.dist(sb, sh); sgn = 1 if q > r else -1
            sc = A.score(metric, b, m) * sgn
            row[name] = dict(q=q, tier=A.tier(dd), right=A.verdict(sc, d), lvl=sh[2] - sb[2], vanish=bool(sh[3] < sb[3] - 18), D=dd, b=b[metric], m=m[metric])
        rows[w].append(((t, s), row))
json.dump({w: [(list(k), r) for k, r in rows[w]] for w in ONLY}, open(OUTJ, "w"), default=float)
print("RELATIVE to each sound's rest position; N=%d sounds. room = a step exists on that side; for those: clear/marginal/none change, and of the changed ones how many went the WRONG way" % len(sounds))
print("word       room@+5 clr/mar/non wrong | room@+10 clr/mar/non wrong | room@-5 clr/mar/non wrong | room@-10 clr/mar/non wrong | loud vanish | rest avg")
for w in ONLY:
    rr = rows[w]; cols = []
    for nm in ("u5", "u10", "d5", "d10"):
        xs = [x[nm] for _, x in rr if x[nm]]
        c = [sum(1 for x in xs if x["tier"] == k) for k in (2, 1, 0)]
        wr = sum(1 for x in xs if x["tier"] and x["right"] == "x")
        cols.append("%2d  %2d/%2d/%2d  %2d" % (len(xs), c[0], c[1], c[2], wr))
    loud = sum(1 for _, x in rr for nm in ("u5", "d5", "u10", "d10") if x[nm] and abs(x[nm]["lvl"]) > 6)
    van = sum(1 for _, x in rr for nm in ("u5", "d5", "u10", "d10") if x[nm] and x[nm]["vanish"])
    print("%-9s  %s | %s | %s | %s | %3d %3d | %.1f" % (w, *cols, loud, van, sum(x["rest"] for _, x in rr) / len(rr)))

print()
D = {w: [(k, r) for k, r in rows[w]] for w in ONLY}
print("by the word's OWN metric, relative to rest. cells: right(+) / no change(=) / wrong(x) of the sounds that had room")
print("word       +5 room  +/=/x       +10          -5           -10        (metric)")
for w, rows in D.items():
    cells = []
    for nm in ("u5", "u10", "d5", "d10"):
        xs = [r[nm] for _, r in rows if r[nm]]
        c = [sum(1 for x in xs if x["right"] == k) for k in "+=x"]
        cells.append("%2d %2d/%2d/%2d" % (len(xs), *c))
    print("%-9s  %s   %s   %s   %s   %s" % (w, *cells, A.T["expect"][w][0]))
