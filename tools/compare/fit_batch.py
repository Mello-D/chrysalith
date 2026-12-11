#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run fit_alloy over many presets in parallel (2026-12-11).
usage: fit_batch.py OUT.json EVALS ENGINE[:N]...   (N = every k-th preset so that about N are fitted; no N = all)
Appends {engine, preset, score, gene} per preset to OUT.json (skips the ones already there), prints a table at the end."""
import os, sys, json, multiprocessing as mp
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fit_alloy as F

def job(a):
    eng, pre, ev = a
    try:
        sc, g, base = F.fit(eng, pre, ev)
        return {"engine": eng, "preset": pre, "score": sc, "gene": g, "base": base}
    except Exception as e:
        return {"engine": eng, "preset": pre, "score": 99.0, "error": str(e)}

if __name__ == "__main__":
    out, ev = sys.argv[1], int(sys.argv[2])
    done = json.load(open(out)) if os.path.exists(out) else []
    have = {(d["engine"], d["preset"]) for d in done}
    todo = []
    for spec in sys.argv[3:]:
        eng, _, n = spec.partition(":")
        ns = F.names(eng)
        if n and len(ns) > int(n): ns = [ns[int(i * len(ns) / int(n))] for i in range(int(n))]
        todo += [(eng, p, ev) for p in ns if (eng, p) not in have]
    with mp.Pool(min(12, mp.cpu_count())) as pool:
        for r in pool.imap_unordered(job, todo):
            done.append(r); json.dump(done, open(out, "w"))
            print("%-8s %-22s %6.2f %s" % (r["engine"], r["preset"], r["score"], r.get("error", "")), flush=True)
