#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The cost tables (the user, 2026-11-27: what to cull): every sound, every effect K2..K4 can hold, every K1
pattern, measured on the host and scaled to the device by the devbench's own readings.

    tools/bench/costs.py [--jobs N] [--runs N] [--out FILE]   (default tools/bench/results/costs.json; ~1 min)

- **Sounds:** each engine's every preset on part 0 (bench sound: its own part effects, the floors, on), C3 G3 C4 E4
  held; the part's voices and its effects, host ticks a sample over 1 s.
- **K2..K4's effects:** the test project's section A (tools/bench/chrysalith-cpu-tests.bak: CHORDS, TINE EP, SELENITE,
  C F Dm Em) loaded, K2 holding the effect at 100, K3 K4 at 0; the part's voices + effects less the same with every
  knob at 0 (so a playing aid's extra notes count too), over the section's 4 bars.
- **K1's patterns:** the same, K2..K4 at 0, K1 each pattern's first rhythm.
- **To the device (% of one core):** an engine's ticks x its own ratio, the devbench's S4 (its first preset's chord)
  over the host's (DRUM, not in the devbench: the engines' median); the effects' ticks x the median of the
  devbench's S5 (each effect alone at full) over the host's S5. Estimates: the host runs the same C, but the device's
  costs differ by code (CPU-LEDGER)."""
import argparse
import datetime
import json
import os
import statistics
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bench as B  # noqa: E402

BAK = os.path.join(B.ROOT, "tools/bench/chrysalith-cpu-tests.bak")
FX = ["PITCH WOBBLE", "TAPE SATURATION", "CASSETTE", "VINYL", "TAPE STOP", "BITCRUSH", "DOWNSAMPLE", "AM RADIO",
      "OLD PHONE", "LOW-PASS", "CHORUS", "AUTO-PAN", "PHASER", "OVERDRIVE", "AMP", "SPUTTER FUZZ", "WAVEFOLDER",
      "RING MOD", "DELAY", "ECHO WARP", "SHIMMER", "PLAY OF COLOUR", "FREEZE", "GRANULAR", "RESONATOR", "FORMANT",
      "ENGINE CHAOS", "GLITCH", "HARMONY", "VOICING", "NOTE REPEATS", "NOTE SCATTER", "STRUM", "NOTE LENGTH",
      "PITCH DRIFT", "LOOSE TIMING"]           # (crystal.c CR_FX's order)
FX_GEM = 18                                    # SELENITE's K2: DELAY
PATTERNS = ["CHOP", "ECHO TAPS", "PULSE", "RETRIGGER", "RESONATOR STEPS", "FILTER STEPS", "REVERSE", "PITCH STEPS",
            "HALF-SPEED", "SCRATCH"]   # (crystal.c CR_PATTERN_NAME)
# the devbench (CPU-LEDGER: 2026-11-26, FM6 after its hand loop 2026-11-27): % of one core, a chord of four
DEV_ENG = {"HYBRID": 37.1, "STRINGS": 32.2, "JUNO": 29.0, "VOICE": 22.4, "FM6": 18.5, "DRIFT": 17.9, "NOISE": 15.4,
           "WSEQ": 15.2, "VECTOR": 14.1, "TERRAIN": 12.7, "WHEEL": 12.4, "DIGITAL": 12.0, "MODAL": 11.9, "OMNI": 11.3,
           "KALIMBA": 10.9, "ANIMAL": 9.4, "GUITAR": 8.3, "MINI": 8.0, "ACID": 6.1, "ANALOG": 5.9, "VPS": 4.5,
           "PLAITS": 4.1, "PHASE": 3.8, "LOFI": 2.4}
# .. each effect alone at full (S5), the bench's layer names
DEV_FX = {"LOWPASS": 3.5, "WEAR": 3.6, "OCTUP": 3.7, "DRIVE": 3.9, "PAN": 4.1, "WOBBLE": 4.2, "CRACKLE": 4.2,
          "SUBOCT": 4.3, "FREEZE": 4.4, "DOWNS": 4.6, "FOLD": 5.0, "CRUSH": 5.0, "PATTERN": 5.0, "RING": 5.1,
          "GLITCH": 5.1, "TAPESTOP": 5.1, "SAT": 5.2, "CHORUS": 5.2, "FORMANT": 5.2, "AMP": 5.5, "DELAY": 5.7,
          "WARP": 5.7, "PHASER": 5.8, "SHIMMER": 5.8, "SPUTTER": 6.0, "COLOUR": 6.1, "RADIO": 6.9, "GRAINS": 6.9,
          "PHONE": 6.8, "RES": 8.5}
CHORD = "48 55 60 64"


def presets(exe):
    path = os.path.join(B.OUT, "scenes", "costs-presets.txt")
    open(path, "w").write("wait 100\nbench presets\n")
    r = subprocess.run([exe, path, os.path.join(B.OUT, "run")], capture_output=True, text=True)
    out = []
    for line in r.stdout.splitlines():
        if line.startswith("preset "):
            _, eng, idx, ty, name = line.split(" ", 4)
            out.append((eng, int(idx), int(ty), name))
    return out


def sound_lines(eng, idx):
    lab = "snd_%s_%d" % (eng, idx)
    return ["bench sound 0 %s %d" % (eng, idx), "wait 300", "bench notes 0 100 " + CHORD, "wait 300",
            "bench start", "wait 1000", "bench stop %s" % lab, "bench up 0", "wait 1200"]


def section_a(k1=0, fx=None):
    """section A loaded; K1 at step k1; with fx: K2 holding CR_FX[fx] at 100, K3 K4 at 0; else all three at 0"""
    s = ["tap SAVE", "wait 30", "expect page 40", "expect proj 3", "turn K3 1", "wait 30", "tap OCT+", "wait 300",
         "tap HOME", "wait 30", "expect page 0"]
    if fx is not None:
        d = (fx - FX_GEM) % len(FX)
        d = d if d <= len(FX) // 2 else d - len(FX)
        s += ["tap FX", "wait 30"] + (["turn K2 %d 5" % d] if d else []) + ["wait 30", "expect fx2 %d" % fx,
                                                                            "tap HOME", "wait 30", "expect page 0"]
    else:
        s += ["turn K2 -64 2"]
    s += ["turn K3 -64 2", "turn K4 -64 2", "turn K1 -40 2"] + (["turn K1 %d 5" % k1] if k1 else []) + ["wait 100"]
    return s


def play_lines(label, setup):
    return setup + ["tap PLAY", "wait 1500", "bench start", "wait %d" % (4 * B.BAR), "bench stop %s" % label,
                    "tap PLAY", "wait 2500"]


def knob_items():
    items = [("knob_none", section_a())]
    items += [("knob_%d" % i, section_a(fx=i)) for i in range(len(FX))]
    items += [("k1_%d" % p, section_a(k1=p * 3 + 1)) for p in range(len(PATTERNS))]
    return items


def run_chunks(exe, chunks, cpus):
    """each chunk (a script's lines) on its own CPU at once: the records"""
    procs = []
    for i, lines in enumerate(chunks):
        path = os.path.join(B.OUT, "scenes", "costs-%d.txt" % i)
        open(path, "w").write("\n".join(lines) + "\n")
        work = os.path.join(B.OUT, "run-costs-%d" % i)
        os.makedirs(work, exist_ok=True)
        out = os.path.join(work, "rows.jsonl")
        if os.path.exists(out):
            os.remove(out)
        p = subprocess.Popen(["taskset", "-c", str(cpus[i % len(cpus)]), exe, path, work], stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True, env={**os.environ, "CHRYS_BENCH_OUT": out})
        procs.append((p, out, path))
    recs = []
    for p, out, path in procs:
        txt = p.communicate()[0]
        if p.returncode or "FAIL" in txt or not os.path.exists(out):
            sys.exit("costs: %s failed\n%s" % (path, txt[-3000:]))
        recs += [json.loads(l) for l in open(out)]
    return recs


def part0(rows):
    v, f = rows["part0.voices (all)"], rows["part0.fx (all)"]
    return sum(v), sum(f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=7)
    ap.add_argument("--runs", type=int, default=3)
    ap.add_argument("--out", default=os.path.join(B.RESULTS, "costs.json"))
    ap.add_argument("--page", default=os.path.join(B.OUT, "costs.html"), help="the page (tools/bench/costs_page.html filled)")
    ap.add_argument("--page-only", action="store_true", help="the page again from --out, nothing measured")
    a = ap.parse_args()
    if a.page_only:
        return write_page(json.load(open(a.out)), a.page)
    if not os.path.exists(BAK):
        sys.exit("costs: tools/bench/testsong.py first")
    exe = B.build(1)
    os.makedirs(os.path.join(B.OUT, "scenes"), exist_ok=True)
    cpus = [2 * i + 2 for i in range(a.jobs)]          # (one a core: the hyperthreads' twins left idle)
    plist = presets(exe)
    print("costs: %d sounds, %d knob effects, %d patterns on %d CPUs" % (len(plist), len(FX), len(PATTERNS), a.jobs))
    chunks = [["wait 600"] for _ in range(a.jobs)]
    for i, (eng, idx, _, _) in enumerate(plist):
        chunks[i % a.jobs] += sound_lines(eng, idx)
    for i, (lab, setup) in enumerate(knob_items()):
        c = chunks[i % a.jobs]
        if not any(l.startswith("restore ") for l in c):
            c += ["restore %s" % BAK, "expect restore_rc 0", "wait 100"]
        c += play_lines(lab, setup)
    s5 = ["wait 600"]                                  # (the host's S5 now, for the effects' ratio)
    s5 += B.scene("S5")[2:]
    chunks.append(s5)
    rows = B.least([run_chunks(exe, chunks, cpus + [0]) for _ in range(a.runs)])   # (each row's least of the runs)
    # the ratios
    eng_r = {e: DEV_ENG[e] / sum(rows["snd_%s_0" % e]["part0.voices (all)"]) for e in DEV_ENG}
    med_eng = statistics.median(eng_r.values())
    fx_r = {L: DEV_FX[L] / sum(rows[L]["part0.fx (all)"]) for L in DEV_FX if L in rows and
            sum(rows[L]["part0.fx (all)"]) > 1.0}
    med_fx = statistics.median(fx_r.values())
    res = {"date": datetime.date.today().isoformat(), "note": "host ticks a sample; dev: estimated % of one core (CPU-LEDGER, tools/bench/costs.py)",
           "ratio": {"engines": eng_r, "engines_median": med_eng, "fx": fx_r, "fx_median": med_fx},
           "sounds": [], "knobs": [], "patterns": []}
    for eng, idx, ty, name in plist:
        v, f = part0(rows["snd_%s_%d" % (eng, idx)])
        r = eng_r.get(eng, med_eng)
        res["sounds"].append({"engine": eng, "preset": idx, "type": ty, "name": name, "voices": round(v, 1),
                              "fx": round(f, 1), "dev_voices": round(v * r, 1), "dev_fx": round(f * med_fx, 1),
                              "dev": round(v * r + f * med_fx, 1)})
    bv, bf = part0(rows["knob_none"])
    # the knobs' section plays FM6 (TINE EP): its voices scale by FM6's ratio, its effects by the effects'
    for i, name in enumerate(FX):
        v, f = part0(rows["knob_%d" % i])
        dv, df = v - bv, f - bf
        res["knobs"].append({"name": name, "voices": round(dv, 1), "fx": round(df, 1),
                             "dev": round(dv * eng_r["FM6"] + df * med_fx, 1)})
    for p, name in enumerate(PATTERNS):
        v, f = part0(rows["k1_%d" % p])
        dv, df = v - bv, f - bf
        res["patterns"].append({"name": name, "voices": round(dv, 1), "fx": round(df, 1),
                                "dev": round(dv * eng_r["FM6"] + df * med_fx, 1)})
    res["base"] = {"voices": round(bv, 1), "fx": round(bf, 1), "dev": round(bv * eng_r["FM6"] + bf * med_fx, 1)}
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    json.dump(res, open(a.out, "w"), indent=1)
    print("costs: %s" % os.path.relpath(a.out, B.ROOT))
    write_page(res, a.page)


def write_page(res, page):
    """the page: the template with the results in (the sounds without the host's ticks)"""
    keep = ("engine", "preset", "type", "name", "dev_voices", "dev_fx", "dev")
    d = dict(res, sounds=[{k: s[k] for k in keep} for s in res["sounds"]])
    tpl = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "costs_page.html")).read()
    open(page, "w").write(tpl.replace("/*DATA*/null", json.dumps(d, separators=(",", ":"))))
    print("costs: %s" % os.path.relpath(page, B.ROOT))


if __name__ == "__main__":
    main()
