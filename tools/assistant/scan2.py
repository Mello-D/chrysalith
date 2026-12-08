#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sound assistant: the SOLVER's data (2026-12-06). Three presets of each engine (presets.json: pad / lead / bass where the engine has them); on each,
every sound parameter (host "pdump", the SOUND list of sens_report.py) at 20 % and 80 % of its range and every layer at +80, one note rendered and
measured at once (assist.py measure: the measures and six spectral bands), the WAV deleted. Writes OUTDIR/scan2.json:
{engine: {preset: {"note", "base", "params": {ix: {sym, min, max, cur, lo, hi}}, "layers": {NAME: measures}}}}
usage: tools/assistant/scan2.py ABSOLUTE_OUTDIR PRESETS.json [ENGINE ...]"""
import json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "tools/renders")); sys.path.insert(0, os.path.join(ROOT, "tools"))
import assist as A
import sens as S
import review_wide as W
SYM = {v: k for k, v in W.p_ids().items()}
SOUND = re.compile(r"^P_(LEVEL|ATK|DEC|SUS|REL|ED_|LD_|DETUNE|FTYPE|FCUT|FRES|FSLP|FDRV|VELF|E[0-7]$|FM\d_|OX_|EQ_|CP_|FL_|UPHASE|UBLEND|EN\d_|LF\d_(RATE|DEP|RTG|WAVE)|LRATE|LWAVE|SLDEPTH|SLRATE|PHRATE|PHFB|VINT|DRIFT)")
LAYERS = ["DRIVE", "CHORUS", "DELAY", "PHASER", "PAN", "REV", "WEAR", "CRUSH", "CRACKLE", "WOBBLE", "DOWNS"]
def render(a):
    out, tag, eng, name, note, line = a
    f = os.path.join(out, tag + ".txt")
    open(f, "w").write("\n".join(["wait 600", "sound 0 %s %s" % (eng, name), "wait 300"] + ([line] if line else []) +
        ["wait 100", "wav %s.wav" % tag, "midi 90 %02x 64" % note, "wait 1200", "midi 80 %02x 0" % note, "wait 1800", "wavstop", ""]))
    subprocess.run([A.HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
    m = A.measure(A.load(os.path.join(out, tag + ".wav")), note); os.remove(f); os.remove(os.path.join(out, tag + ".wav"))
    return {k: float(x) for k, x in m.items()}
def main():
    out = sys.argv[1]; P = json.load(open(sys.argv[2])); only = sys.argv[3:]; os.makedirs(out, exist_ok=True); jobs = []; meta = {}
    for sym, (eng, pres) in P.items():
        if only and sym not in only: continue
        for name, typ in pres:
            note = 48 if typ == "BASS" else 60; ps = [p for p in S.pdump(out, eng, name) if SOUND.match(SYM.get(p[0], "")) and p[3] > p[2]]
            meta[(sym, name)] = (note, ps); tg = "%s-%s" % (sym, name.replace(" ", "_"))
            jobs.append((out, tg + "-base", eng, name, note, None))
            for ix, lab, mn, mx, cur, fmt in ps:
                for k, fr in (("lo", .2), ("hi", .8)): jobs.append((out, "%s-p%d-%s" % (tg, ix, k), eng, name, note, "par 0 %d %d" % (0x1000 + ix, int(round(mn + fr * (mx - mn))))))
            for L in LAYERS: jobs.append((out, "%s-L%s" % (tg, L), eng, name, note, "floor 0 %s 80" % L))
    print("%d renders" % len(jobs), flush=True)
    with ThreadPoolExecutor(6) as ex: M = {j[1]: m for j, m in zip(jobs, ex.map(render, jobs))}
    res = {}
    for (sym, name), (note, ps) in meta.items():
        tg = "%s-%s" % (sym, name.replace(" ", "_"))
        res.setdefault(sym, {})[name] = dict(note=note, base=M[tg + "-base"], layers={L: M["%s-L%s" % (tg, L)] for L in LAYERS},
            params={str(ix): dict(sym=SYM.get(ix), label=lab, min=mn, max=mx, cur=cur, lo=M["%s-p%d-lo" % (tg, ix)], hi=M["%s-p%d-hi" % (tg, ix)]) for ix, lab, mn, mx, cur, fmt in ps})
    json.dump(res, open(os.path.join(out, "scan2.json"), "w")); print("done")
if __name__ == "__main__":
    main()
