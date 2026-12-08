#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Prophet-5's own factory sound-programming sheets (the original manual's 38 patch pages, 1-1 .. 5-6, MIDI Association's scan
https://midi.org/wp-content/uploads/2024/12/Original-Prophet-5-Patch-Sheets-1.1.pdf) as PROPHET presets.
tools/prophet_sheets_raw.json holds what was read off each page: the title and the printed OSC A / OSC B settings ("up 2 octaves + a
perfect 5th", "basic pitch", "LF mode"), every knob's position 0..10 (measured from the pointer's angle in the scan: the pointer's
direction around the knob's centre, 0 at the lower left stop, 10 at the lower right, 5 straight up; about +-0.4; the 25 knobs whose
pointer the measurement could not find were read by eye from an enlarged crop) and every switch (a filled square = on).
sheet_presets() turns them into rows of the same kind as prophet_presets.p600_presets() (the Prophet-600's laws, a knob 0..10 = 0..127):
  waves: bit 0 saw, 2 pulse (A); saw, triangle, pulse (B); A FRQ / B FRQ = 24 + the semitones from the oscillator that sounds at the key's pitch
  (the one the sheet marks "basic pitch", else the lower one), B LF mode / key off -> MODE LOW / FIXED; mixer: B's share of A + B, NOISE;
  CUT RES KTR (the keyboard switch = full), the filter envelope's amount and ADSR, the amplifier's ADSR (RELEASE switch off = no release),
  poly mod (FILT ENV amount, OSC B amount, FREQ A / PW A / FILTER), PW A / PW B (5 = a square), OSC B FINE (10 = 100 cents), GLIDE, UNISON,
  the LFO's rate and shape. NOT exact: the mod wheel (a hand on the real machine) is a fixed depth of the LFO in the destinations the wheel
  section switches on, its source mix's noise share left out; the Prophet-5 has no effects, the preset has a little reverb.
usage: tools/prophet_sheets.py   (prints each patch's converted values and its nearest existing PROPHET presets)"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
RAW = json.load(open(os.path.join(HERE, "prophet_sheets_raw.json")))

# the preset names (15 characters at most), the sound type letter; a patch not named here is not made
NAMES = {
    "1-1": ("PS BRASS", "R"), "1-2": ("PS LOW STRINGS", "S"), "1-3": ("PS MUTED CLAV", "K"), "1-4": ("PS PERC E PIANO", "K"), "1-5": ("PS FLUTES", "W"),
    "1-6": ("PS HARPSICHORD", "K"), "1-7": ("PS SYNC I", "L"), "1-8": ("PS PERC ORGAN", "O"), "2-1": ("PS UNI GLIDE", "L"), "2-2": ("PS HARMONIUM", "O"),
    "2-3": ("PS ORGAN RESO", "O"), "2-4": ("PS TOY PIANO", "K"), "2-5": ("PS TRUMPET FLT", "W"), "2-6": ("PS FILTER MOD", "L"), "2-7": ("PS REED ORGAN", "O"),
    "2-8": ("PS BRASS FIFTHS", "R"), "3-1": ("PS PIPE FLUTES", "O"), "3-2": ("PS SYNC II", "L"), "3-3": ("PS ELEC PIANO", "K"), "3-4": ("PS HIGH STRINGS", "S"),
    "3-5": ("PS OCT SAWTEETH", "P"), "3-6": ("PS REL REPEAT", "X"), "3-7": ("PS DELAYED HARM", "X"), "3-8": ("PS ECHO REPEAT", "X"), "4-1": ("PS PW MOD", "L"),
    "4-2": ("PS SLOW SYNC SW", "L"), "4-3": ("PS FOURTHS RESO", "L"), "4-4": ("PS SWEEP HARM", "X"), "4-5": ("PS SLOW SYNC", "L"), "4-6": ("PS RANDOM ARP", "A"),
    "4-7": ("PS SAW ARP", "A"), "4-8": ("PS CLANG BELLS", "E"), "5-1": ("PS ALIEN", "X"), "5-2": ("PS NOISE SWEEP", "X"), "5-3": ("PS DESC BELLS", "E"),
    "5-4": ("PS DESC PW MOD", "X"), "5-5": ("PS HELICOPTER", "X"), "5-6": ("PS RESO BELLS", "E"),
}
LD_PIT, LD_SHP, LD_FLT = 10, 24, 16          # the mod wheel's fixed depth (0..63) in vibrato / pulse width / filter


def k127(v):
    return max(0, min(127, round(v * 12.7)))


def convert(p):
    kn, sw = p["knobs"], set(p["switches"])
    a_oct, b_oct, lf = p["oct_a"], p["oct_b"], p["oct_b"] == "LF"
    sa = a_oct[0] * 12 + a_oct[1]
    sb = None if lf else b_oct[0] * 12 + b_oct[1]
    ref = sa if (p["basic"] == "A" or lf) else sb if p["basic"] == "B" else min(sa, sb)
    af = max(0, min(63, 24 + sa - ref))
    bf = 24 if lf else max(0, min(63, 24 + sb - ref))
    aw = (1 if "OA_SAW" in sw else 0) | (4 if "OA_PLS" in sw else 0)
    bw = (1 if "OB_SAW" in sw else 0) | (2 if "OB_TRI" in sw else 0) | (4 if "OB_PLS" in sw else 0)
    mixa, mixb = kn["MIX_A"], kn["MIX_B"] if kn["MIX_B"] is not None else kn["MIX_A"]      # (2-3's OSC B pointer is not visible: as OSC A)
    if not aw: mix = 127
    elif not bw: mix = 0
    else: mix = 64 if mixa + mixb == 0 else round(127 * mixb / (mixa + mixb))
    rel = "RELEASE" in sw
    bm = 2 if lf else (0 if "OB_KBD" in sw else 1)
    pm = ("PD_FREQA" in sw, "PD_PWA" in sw, "PD_FILT" in sw)
    lfo_wave = 1 if "LFO_TRI" in sw else 2 if "LFO_SAW" in sw else 3 if "LFO_SQR" in sw else 1
    share = max(0.0, 1.0 - kn["WHEEL"] / 10.0)                                   # the LFO's share of the wheel's source mix
    ldp = round(LD_PIT * share) if ("WD_FREQA" in sw or "WD_FREQB" in sw) else 0
    lds = round(LD_SHP * share) if ("WD_PWA" in sw or "WD_PWB" in sw) else 0
    ldf = round(LD_FLT * share) if "WD_FILT" in sw else 0
    uni = 1 if "UNISON" in sw else 0
    name, t = NAMES[p["num"]]
    row = dict(name=name, t=t, trim=0, e=[aw, mix, k127(kn["MIX_N"]), k127(kn["F_CUT"]), k127(kn["F_RES"]), 127 if "F_KBD" in sw else 0,
                                       round(kn["OB_FINE"] * 10), 0],
               env=(k127(kn["AMP_A"]), k127(kn["AMP_D"]), k127(kn["AMP_S"]), k127(kn["AMP_R"]) if rel else 0), fenv=k127(kn["F_ENV"]), mono=uni,
               fx=(0, 0, 0, 12), x=())
    Y = dict(af=af, bf=bf, bw=bw, bm=bm, sync=1 if "OA_SYNC" in sw else 0, pdf=int(pm[0]), pdp=int(pm[1]), pdc=int(pm[2]),
             fa=k127(kn["F_A"]), fd=k127(kn["F_D"]), fs=k127(kn["F_S"]), fr=k127(kn["F_R"]) if rel else 0,
             pmb=k127(kn["PM_B"]), pwb=k127(kn["OB_PW"]) - 64, pwa=k127(kn["OA_PW"]) - 64, pmf=k127(kn["PM_FE"]), full=1,
             lrate=k127(kn["LFO"]), lwave=lfo_wave, ldpit=ldp, ldshp=lds, ldflt=ldf, ldamp=0, glide=k127(kn["GLIDE"]), vint=24, uni=uni,
             detune=30 if uni else 0, src="PS", n=p["num"])
    return row, Y


# the ones made (2026-12-02, after a check against the 193 presets that were there: the other 21 are a sound a preset already is:
# BRASS (P5 BRASS, BRASS SWELL ..), LOW / HIGH STRINGS (STRING ENSEMBLE, SLOW STRINGS ..), MUTED CLAV (P5 CLAV), PERCUSSIVE E PIANO and ELECTRIC PIANO
# (E PIANO, EP, CHORUS EP, PIANET), FLUTES and TRUMPET/FLUTE (FLUTE, RESO FLUTE, TOTALLY TRUMPET), HARPSICHORD (MY SPINETT), SYNC I / II, SLOW SYNC
# and SLOW SYNC SWEEP (SYNC LEAD, SYNC SWEEP, COMMON SYNC ..), PERCUSSIVE ORGAN, ORGAN WITH RESONANCE and PIPE ORGAN FLUTES (the organs), HARMONIUM
# (the same family as REED ORGAN, which is made), BRASS IN FIFTHS (FIFTHS, BRASS SWELL), PULSE-WIDTH MOD (PWM LEAD, PW PAD), CLANGOROUS BELLS
# (GONG, METAL PLATE) and NOISE SWEEP (NOISE SWEEP))
MADE = ("2-1", "2-4", "2-6", "2-7", "3-5", "3-6", "3-7", "3-8", "4-3", "4-4", "4-6", "4-7", "5-1", "5-3", "5-4", "5-5", "5-6")


def sheet_presets(select=MADE):
    return [convert(p) for p in RAW if select is None or p["num"] in select]


if __name__ == "__main__":
    sys.path.insert(0, HERE)
    import importlib.util
    spec = importlib.util.spec_from_file_location("pp", os.path.join(HERE, "prophet_presets.py"))
    src = open(os.path.join(HERE, "prophet_presets.py")).read().replace("\nmain()\n", "\n")      # (the module's main() writes files: not here)
    ns = {"__file__": os.path.join(HERE, "prophet_presets.py"), "__name__": "pp"}
    exec(compile(src, "prophet_presets.py", "exec"), ns)
    old = ns["all_presets"]()
    KEYS = (("e0", 1, 0.0), ("e1", 0.12, 0.0), ("e3", 0.3, 0.0), ("e4", 0.3, 0.0), ("fenv", 0.3, 0.0))
    def vec(row, Y):
        e = row["e"]
        return dict(aw=e[0], mix=e[1], cut=e[3], res=e[4], fenv=row["fenv"], af=Y.get("af", 24), bf=Y.get("bf", 24), bw=Y.get("bw", 1), bm=Y.get("bm", 0),
                    sync=Y.get("sync", 0), pdf=Y.get("pdf", 0), pdp=Y.get("pdp", 0), pdc=Y.get("pdc", 0), pmf=Y.get("pmf", 0), pmb=Y.get("pmb", 0),
                    fa=Y.get("fa", 0), fd=Y.get("fd", 60), fs=Y.get("fs", 0), ea=row["env"][0], ed=row["env"][1], es=row["env"][2], er=row["env"][3])
    W = dict(aw=0.0, bw=0.0, mix=0.01, cut=0.02, res=0.02, fenv=0.02, af=0.03, bf=0.03, bm=0.5, sync=1.5, pdf=0.8, pdp=0.8, pdc=0.8, pmf=0.015, pmb=0.015,
             fa=0.01, fd=0.01, fs=0.01, ea=0.01, ed=0.01, es=0.01, er=0.01)
    def dist(a, b):
        d = 0.0
        for k, w in W.items():
            d += w * abs(a[k] - b[k])
        d += 0.8 * (a["aw"] != b["aw"]) + 0.8 * (a["bw"] != b["bw"])
        return d
    olds = [(r["name"], vec(r, Y)) for r, Y in old if r["name"] != "INIT"]
    for p in RAW:
        row, Y = convert(p); v = vec(row, Y)
        near = sorted((dist(v, o), n) for n, o in olds)[:3]
        print("%s %-26s  %s" % (p["num"], p["name"], "  ".join("%s %.1f" % (n, d) for d, n in near)))
