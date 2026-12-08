#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The wider preset review (2026-12-02): every preset of every engine (decoded from app/yh/preset_pack.h) is scored against the
generic and the engine functions, by rules on its type, wave, mono flag and what it already sets. Writes docs/PRESET-REVIEW-WIDE.md
(a verdict for every engine, the pick lists) and, with a directory, renders OFF/ON pairs for a spread of the proposed ones
(one WAV each: the preset as it is, a gap, then with the function on; see tools/renders/review.py).
Nothing here changes a preset.
usage: tools/renders/review_wide.py doc               write docs/PRESET-REVIEW-WIDE.md
       tools/renders/review_wide.py render ABSOLUTE_OUTDIR   render the picks (./build.sh --host first)"""
import json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, os.path.join(ROOT, "tools")); sys.path.insert(0, HERE)
import gen_presets as G
import review as R

# ---- the data -----------------------------------------------------------------------------------------------------------
def p_ids():
    src = open(os.path.join(ROOT, "app/yh/core.h")).read()
    a = src.index("enum {                          /* per-track parameters */"); b = src.index("P_COUNT", a)
    body = re.sub(r"/\*.*?\*/", "", src[a + 1:b], flags=re.S); body = body[body.index("{") + 1:]
    ids, n = {}, 0
    for tok in body.split(","):
        tok = tok.strip()
        if not tok: continue
        m = re.match(r"(P_\w+)\s*=\s*(P_\w+)\s*\+\s*(\d+)$", tok)
        if m: n = ids[m.group(2)] + int(m.group(3)); ids[m.group(1)] = n
        else: ids[tok] = n
        n += 1
    return ids
HAND = set(re.findall(r'^P\("([^"]*)"', open(os.path.join(ROOT, "tools/prophet_presets.py")).read(), re.M))   # our own 68 Prophet presets
PID = p_ids(); INV = {v: k for k, v in PID.items()}
TYPES = dict(B="BASS", L="LEAD", P="PAD", S="STRINGS", R="BRASS", K="KEYS", E="BELL", X="FX", M="MALLET", U="PLUCK", A="ARP",
             O="ORGAN", D="DRUM", V="VOICE", W="WIND", G="GUITAR", I="PIANO", H="HARP", N="INIT")
def decode(path):
    src = open(path).read(); arrs = {}
    for m in re.finditer(r"static const (?:char|uint8_t) (\w+)\[(\d+)\](?: YEHNAH_RES)? = \{(.*?)\};", src, re.S):
        arrs[m.group(1)] = bytes(int(x) for x in m.group(3).replace("\n", " ").split(",") if x.strip())
    out = []
    for m in re.finditer(r"#define (\w+)_NP (\d+)", src):
        sym, n = m.group(1), int(m.group(2)); pk = arrs[sym + "_PK"]; rb, nc = pk[0], pk[1]
        cols = [(pk[2 + 2 * i], pk[3 + 2 * i]) for i in range(nc)]; data = pk[2 + 2 * nc:]; pool = arrs[G.group(sym)]
        for r in range(n):
            full = G.unpack(cols, rb, data, r); off = full[0] | full[1] << 8; v = full[2:]
            x = {}
            for k in range(19, 27, 2):
                if v[k]: x[INV.get(v[k] - 1, v[k] - 1)] = v[k + 1] if v[k + 1] < 128 else v[k + 1] - 256
            out.append(dict(sym=sym, i=r, name=pool[off:pool.index(0, off)].decode(), e=v[:8], env=v[8:12], fenv=v[12], mono=v[13], x=x))
    return out
def type_strings():
    PT = {}
    for f in os.listdir(os.path.join(ROOT, "app/yh")):
        if not f.endswith((".c", ".h")): continue
        s = open(os.path.join(ROOT, "app/yh", f)).read()
        for m in re.finditer(r'static const char (\w+)_PT\[\] = ((?:\s*"[^"]*"\s*(?:/\*.*?\*/)?)+);', s, re.S):
            PT[m.group(1)] = "".join(re.findall(r'"([^"]*)"', re.sub(r"/\*.*?\*/", "", m.group(2), flags=re.S)))
    return PT
def dataset():
    d = decode(os.path.join(ROOT, "app/yh/preset_pack.h")); PT = type_strings(); dump = {}; eng = None
    for l in open(os.path.join(ROOT, "docs/PRESET-DUMP.md")):         # (FMINI's types: the old dump)
        m = re.match(r"## (\w+)", l)
        if m: eng = {"MINI": "FMINI"}.get(m.group(1), m.group(1))
        m = re.match(r"- \*\*(\w+)\*\* \(\d+\): (.*)", l)
        if m and eng:
            for n in m.group(2).split(", "): dump[(eng, n.strip())] = m.group(1)
    for r in d:
        r["type"] = TYPES[PT[r["sym"]][r["i"]]] if r["sym"] in PT else dump.get((r["sym"], r["name"]), "?")
    return d
INSTNAME = {"HY": "HYBRID", "FMINI": "MINI", "FORMANT": "VOICE"}

# ---- the rules ---------------------------------------------------------------------------------------------------------------
ANALOGLIKE = ("ANALOG", "JUNO", "PROPHET", "HY", "FMINI", "ACID", "VECTOR", "STRINGS")
TIER_A = ("PAD", "STRINGS", "BRASS", "KEYS", "WIND", "VOICE")      # sustained, chordal: voices that agree too exactly sound sterile
TIER_B = ("LEAD", "BASS")
def has_vint(r): return "P_VINT" in r["x"] or "P_DRIFT" in r["x"]
def vint_tier(r):
    if r["sym"] not in ANALOGLIKE or has_vint(r): return None
    if r["sym"] == "PROPHET" and r["name"] not in HAND: return None           # the converted Prophet-600 patches stay field for field
    if r["type"] in TIER_A: return "A"
    if r["type"] in TIER_B: return "B"
    return None
def juno_pwm(r):                                                       # a pulse or S+P wave whose width never moves
    return r["sym"] == "JUNO" and r["e"][0] in (1, 2) and "P_LD_SHP" not in r["x"] and r["type"] in ("KEYS", "PAD", "STRINGS", "BRASS", "LEAD", "PIANO", "ORGAN", "WIND")
SKIP = {
    "ANALOG": "has its own table (docs/PRESET-REVIEW.md, the first pass)",
    "DRUM": "no tone to drift", "ANIMAL": "no function applies", "NOISE": "no function applies", "WSEQ": "no function applies (wavetable sequencer)",
    "FM6": "a digital FM voice: no analog drift to add (its operators are exact)", "DIGITAL": "its own function only: the operator waves (below)",
    "PHASE": "phase-distortion: exact oscillators; none of the functions apply", "VPS": "none apply", "TERRAIN": "none apply", "OMNI": "none apply",
    "KALIMBA": "none apply", "DRIFT": "already drifts (its own engine)", "PLAITS": "FM model: new presets only", "MODAL": "new materials: new presets only",
    "FORMANT": "voices: none apply",
}
def rows_for(d, sym): return [r for r in d if r["sym"] == sym]

# ---- the picks to render --------------------------------------------------------------------------------------------------
def fig_for(r):
    t = r["type"]; tr = r["x"].get("P_TRANS", 0)
    if t == "BASS": return ([x + max(0, -tr) for x in R.BASS], 250)
    if t == "LEAD": return (R.LEAD, 300)
    return (R.CH, 0)
def spread(lst, k):
    if len(lst) <= k: return list(lst)
    return [lst[round(i * (len(lst) - 1) / (k - 1))] for i in range(k)]
def picks(d):
    done = set(v[1] for v in R.J.values()); P = {}
    uniq = lambda r: sum(1 for q in d if q["sym"] == r["sym"] and q["name"] == r["name"]) == 1 and r["name"] not in done
    for sym in ANALOGLIKE:
        if sym == "ANALOG": continue
        for tier, k, on in (("A", 3, [("par", R.VINT, 45), ("par", R.DRIFT, 105)]), ("B", 2, [("par", R.VINT, 30)])):
            lst = [r for r in rows_for(d, sym) if vint_tier(r) == tier and uniq(r)]
            for r in spread(lst, k):
                fg, ms = fig_for(r)
                P["wide-%s-%s-vint" % (sym.lower(), re.sub(r"[^a-z0-9]+", "-", r["name"].lower()).strip("-"))] = (INSTNAME.get(sym, sym), r["name"], fg, ms, on)
    lst = [r for r in rows_for(d, "JUNO") if juno_pwm(r) and uniq(r)]
    for r in spread(lst, 4):
        fg, ms = fig_for(r)
        P["wide-juno-%s-pwm" % re.sub(r"[^a-z0-9]+", "-", r["name"].lower()).strip("-")] = ("JUNO", r["name"], fg, ms, [("par", R.LRATE, 30), ("par", R.LD_SHP, 25)])
    return P
EXTRA = {   # hand-picked ones the rules cannot make: ANALOG's remaining presets, DIGITAL's waves
    "wide-analog-funk-bass-sub": ("ANALOG", "FUNK BASS", R.B24, 250, R.sub(40)),
    "wide-analog-mini-bass-sub": ("ANALOG", "MINI BASS", R.B24, 250, R.sub(40)),
    "wide-analog-dyn-bass-sub": ("ANALOG", "DYN BASS", R.B12, 250, R.sub(45)),
    "wide-analog-mini-lead-sub": ("ANALOG", "MINI LEAD", R.LEAD, 300, R.sub(30)),
    "wide-analog-supersaw-drift": ("ANALOG", "SUPERSAW", R.CH, 0, [("par", R.DRIFT, 100)]),
    "wide-analog-neon-saw-drift": ("ANALOG", "NEON SAW", R.LEAD, 300, [("par", R.DRIFT, 100)]),
    "wide-analog-jump-brass-fenv": ("ANALOG", "JUMP BRASS", R.CH, 0, R.fenv(10, 70, 60, 40) + [("par", R.DRIFT, 100)]),
    "wide-digital-afro-keys-half": ("DIGITAL", "AFRO KEYS", R.ARP, 500, [("edit", 7, 2)]),
    "wide-digital-suitcase-half": ("DIGITAL", "SUITCASE", R.ARP, 500, [("edit", 7, 2)]),
    "wide-digital-fm-grand-half": ("DIGITAL", "FM GRAND", R.ARP, 500, [("edit", 7, 2)]),
    "wide-digital-piano-half": ("DIGITAL", "PIANO", R.ARP, 500, [("edit", 7, 2)]),
    "wide-digital-fm-lead-half": ("DIGITAL", "FM LEAD", R.LEAD, 300, [("edit", 7, 2)]),
    "wide-digital-bass-gtr-half": ("DIGITAL", "BASS GTR", R.B24, 250, [("edit", 7, 2)]),
    "wide-digital-fm-pluck-half": ("DIGITAL", "FM PLUCK", R.ARP, 300, [("edit", 7, 2)]),
    "wide-digital-tube-bell-abs": ("DIGITAL", "TUBE BELL", R.ARP, 500, [("edit", 7, 4)]),
    "wide-digital-church-bel-qrt": ("DIGITAL", "CHURCH BEL", R.ARP, 500, [("edit", 7, 6)]),
    "wide-digital-steel-drum-half": ("DIGITAL", "STEEL DRUM", R.ARP, 400, [("edit", 7, 2)]),
    "wide-digital-syn-vibes-abs": ("DIGITAL", "SYN VIBES", R.ARP, 400, [("edit", 7, 4)]),
    "wide-digital-glass-pad-abs": ("DIGITAL", "GLASS PAD", R.CH, 0, [("edit", 7, 4)]),
}

# ---- the document ---------------------------------------------------------------------------------------------------------------
def doc(d):
    o = ["# Preset review, the wider pass (2026-12-02)", "",
         "Generated by `tools/renders/review_wide.py doc`: every one of the %d presets of the %d engines in app/yh/preset_pack.h is scored by a rule" % (len(d), len(set(r["sym"] for r in d))),
         "(type, wave, mono flag, what it already sets). **Proposals only: no preset changed, none added.** The first pass (docs/PRESET-REVIEW.md) stands; this adds the rest.",
         "The listening is the user's: the renders are a spread of each list (WAVs `wide-*`), the lists are what a pick would apply to (\"all of HYBRID's pads\").", "",
         "## What changed from the first pass", "",
         "- **VINTAGE and DRIFT are generic** (voice.c): any engine but DRUM. Only %d of the %d presets set either. Tier A (poly, sustained: PAD, STRINGS, BRASS, KEYS, WIND, VOICE) gains most: VINT 45 + DRIFT 105;" % (sum(has_vint(r) for r in d), len(d)),
         "  tier B (LEAD, BASS, mono: the pitch wander still helps, a lighter, optional case) VINT 30. Applied only to the analog-model engines (ANALOG, JUNO, PROPHET, HYBRID, MINI, ACID, VECTOR, STRINGS): a DX-style or exact digital voice should not wander.",
         "  Excluded: FX, BELL, MALLET, PLUCK, ARP, PIANO, DRUM, HARP, GUITAR, INIT (too short, or struck, or meant to be exact), the 125 converted Prophet-600 patches (field for field), anything that already sets VINT or DRIFT.",
         "- **JUNO's PWM** (LFO > SHAPE): the pulse and S+P presets whose width never moves.", "",
         "## Totals", ""]
    tot = {"A": 0, "B": 0}
    o += ["| Engine | Presets | VINT/DRIFT tier A | tier B | already has it | JUNO PWM | verdict for the rest |", "|---|---|---|---|---|---|---|"]
    for sym in dict.fromkeys(r["sym"] for r in d):
        rs = rows_for(d, sym); a = sum(vint_tier(r) == "A" for r in rs); b = sum(vint_tier(r) == "B" for r in rs); h = sum(has_vint(r) for r in rs)
        pw = sum(juno_pwm(r) for r in rs)
        if sym != "ANALOG": tot["A"] += a; tot["B"] += b
        o.append("| %s | %d | %d | %d | %d | %s | %s |" % (INSTNAME.get(sym, sym), len(rs), a, b, h, pw or "", "" if sym in ANALOGLIKE and sym != "ANALOG" else SKIP.get(sym, "engine functions only (below)")))
    o += ["", "Proposed in all: **%d tier A + %d tier B** for VINTAGE/DRIFT." % (tot["A"], tot["B"]), ""]
    for sym in ANALOGLIKE:
        if sym == "ANALOG": continue
        rs = rows_for(d, sym); o += ["## %s (%d)" % (INSTNAME.get(sym, sym), len(rs)), ""]
        for tier, lab in (("A", "tier A, VINT 45 + DRIFT 105"), ("B", "tier B, VINT 30")):
            by = {}
            for r in rs:
                if vint_tier(r) == tier: by.setdefault(r["type"], []).append(r["name"])
            if by: o.append("**%s**" % lab); o += ["- %s (%d): %s" % (t, len(n), ", ".join(n)) for t, n in sorted(by.items())]; o.append("")
        if sym == "JUNO":
            pw = [r["name"] for r in rs if juno_pwm(r)]
            o += ["**PWM** (LRATE 30, LD_SHP 25) on pulse / S+P presets whose width never moves (%d): %s" % (len(pw), ", ".join(pw)), ""]
        if sym == "PROPHET": o += ["(Only the 68 presets of ours: the 125 converted Prophet-600 patches are left alone.)", ""]
        if sym == "JUNO": o += ["*Caution: a Juno's DCOs are stable by design (no oscillator drift), so VINTAGE here is a taste choice, not authenticity; weakest case for the 106 factory bank (faithful patches). PWM is the Juno-true option.*", ""]
        keep = [r for r in rs if not vint_tier(r) and not (sym == "JUNO" and juno_pwm(r))]
        o += ["No change proposed: %d (types FX, BELL, MALLET, PLUCK, ARP, PIANO, DRUM, HARP, GUITAR, INIT, those already with VINT or DRIFT%s)." % (len(keep), ", the converted patches" if sym == "PROPHET" else ""), ""]
    o += ["## Engines the generic functions do not suit", ""] + ["- **%s** (%d): %s" % (INSTNAME.get(s, s), len(rows_for(d, s)), SKIP[s]) for s in SKIP if s != "ANALOG"] + [""]
    o += ["## ANALOG, the other presets (first pass: docs/PRESET-REVIEW.md)", "",
          "Added renders: FUNK BASS, MINI BASS, DYN BASS (SUB), MINI LEAD (SUB), SUPERSAW, NEON SAW (DRIFT), JUMP BRASS (filter swell + DRIFT).", "",
          "## DIGITAL's operator waves, every preset", "", "(Updated 2026-12-02 after listening: WAVE applies to the carriers only, has seven steps (SINE, HALF-, HALF, ABS-, ABS, QRT-, QRT) and a level make-up per step; the `digital-*` / `wide-digital-*` WAVs are the earlier all-operator ones, the new ones (full and -soft) are in app/build/review-wave7/.)", "",
          "| Verdict | Presets | Wave |", "|---|---|---|",
          "| gain | RHODES, DX RHODES, WURLI, CLAV, AFRO KEYS, SUITCASE (HALF / ABS / QRT as in the first pass), DX BASS, FM BASS, BASS GTR, FM BRASS, FM LEAD, PERC ORGAN | HALF, ABS |",
          "| maybe | PIANO, FM GRAND (HALF: brighter, less piano), TUBE BELL, CHURCH BEL (ABS / QRT), STEEL DRUM (HALF), SYN VIBES (ABS), GLASS PAD (ABS), FM PLUCK (HALF) | rendered, to hear |",
          "| no | TRAP BELL, MUSIC BOX, MARIMBA, KALIMBA, PLUGG BELL, GLOCKEN, CELESTA, XYLOPHONE, HARP, TOY PIANO, INIT (the operator sine is what makes them bell-like) | |", "",
          "## The rest of the six gap engines, every preset", "",
          "- **WHEEL** (15): HOUSE ORGN, REGGAE ORG, REED ORGAN gain V1/V2/V3 (rotor off); SOFT FLUTE, STRING ORG as maybes (they use the slow rotor); the other 9 keep the Leslie (a vibrato scanner replaces the rotor, so they cannot have both).",
          "- **LOFI** (12): CHIP NOISE gains the short register; ZAP a maybe; the other 10 use pulse/triangle waves, not noise: no change.",
          "- **GUITAR** (39): TWANG (BANJO), SHAMISEN (SITAR) gain; KOTO a maybe; the other 36 (the electric, nylon and bass models) keep theirs.",
          "- **MODAL** (19), **PLAITS** (17): no existing preset gains (new instruments: new presets only, the user's call).", ""]
    o += ["## The renders (`wide-*.wav`, OFF then ON, one file each)", ""]
    for n, (eng, pre, fig, ms, on) in sorted(dict(picks(d), **EXTRA).items()):
        o.append("- `%s`: %s %s" % (n, eng, pre))
    return "\n".join(o) + "\n"

if __name__ == "__main__":
    d = dataset()
    if sys.argv[1] == "doc":
        open(os.path.join(ROOT, "docs/PRESET-REVIEW-WIDE.md"), "w").write(doc(d)); print("written", len(d), "presets")
    else:
        out = sys.argv[2]; os.makedirs(out, exist_ok=True); allp = dict(picks(d)); allp.update(EXTRA)
        for n, (eng, pre, fig, ms, on) in allp.items():
            f = os.path.join(out, n + ".txt"); open(f, "w").write(R.script(n, eng, pre, fig, ms, on))
            subprocess.run([R.HOST, f, out], check=True, stdout=subprocess.DEVNULL, cwd=out)
            print(n, "(%s %s)" % (eng, pre), "gain %+.1f dB" % R.norm(os.path.join(out, n + ".wav"))[0])
