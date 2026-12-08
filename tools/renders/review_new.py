#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only scan (2026-12-05): which presets would gain from the engine features of 2026-12-04 (unison PHASE / BLEND, filter
SLOPE / DRIVE / ENV 2 -> CUT, OSC+, EQ / COMP / FLANGER, LFO 2..4 / ENV 3 in the matrix, TEMPER), by engine and type, with a cost class.
Changes nothing. usage: tools/renders/review_new.py doc   -> writes docs/PRESET-REVIEW-NEW.md   (review_new.py json: the data)
Rules are by engine, type, name words and what the preset already sets; they are proposals for the user's ear, not facts."""
import json, os, re, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, "../.."))
sys.path.insert(0, HERE)
import review_wide as W

# host ticks / sample (HANDOFF, three parts); UNI2 and the matrix slot are estimates (half of UNI4; 25 / 5 slots)
COST = dict(U2=25, U4=45, S24=18, DRV=45, FENV=8, EQ=36, COMP=47, FLG=44, OSCP=36, MOD=5, TMP=0)
DESC = dict(U2="UNI2 (PHASE EVEN, BLEND ~70)", U4="UNI4 (PHASE EVEN, BLEND ~60)", S24="SLOPE 24 dB", DRV="DRIVE (replaces a DIST fake)",
            FENV="ENV 2 -> CUT (own filter envelope)", EQ="EQ", COMP="COMPRESSOR", FLG="FLANGER", OSCP="OSC+ (sub / layer)",
            MOD="LFO 2..4 / ENV 3 in a slot", TMP="TEMPER")
BUDGET_S, BUDGET_M = 30, 70
ANALOGLIKE = ("ANALOG", "JUNO", "PROPHET", "HY", "FMINI", "ACID", "VECTOR", "STRINGS", "DRIFT")
OWNENV = ("FMINI", "PROPHET", "ACID")                  # own filter envelopes: ENV 2 -> CUT adds little
EVOLVE = ("WSEQ", "TERRAIN", "VECTOR", "DRIFT", "HY")
BANKJ = re.compile(r"^[AB][1-8][1-8]$")
EXO = re.compile(r"OUD|SITAR|SAZ|SANTUR|KOTO|SHAMISEN|NEY|ZURNA|DUDUK|BOUZOUKI|MBIRA|GAMELAN|ARAB|RAGA|INDIAN|TURK|EASTERN", re.I)
JUSTWORDS = re.compile(r"CHOIR|ORGAN|ORGN|ORG\b|ORCHESTRA|ENSEMBLE|AAH|OOH|CHOIR|ANGEL|CHURCH|HARMONIUM|ACCORDION|REED|FLUTE|VOICE", re.I)
DRVWORDS = re.compile(r"DIST|FUZZ|GROWL|CRUNCH|DRIVE|GRIT|SCREAM|DIRTY|ACID|SQUELCH|303|OVERDR|RAW|HEAVY|SAW BASS|REESE", re.I)
UNIWORDS = re.compile(r"SUPERSAW|HOOVER|STACK|ANTHEM|SWARM|UNISON|UNI |DETUNE|SAW LEAD|NEON|TRANCE|SUPER|WIDE|BIG |FAT|THICK|MASSIVE|STRINGS", re.I)
WOBWORDS = re.compile(r"WOBBLE|WUB|WAH|SWEEP|MOTION|EVOLV|BLOOM|SWELL|MORPH|DRONE|SPACE|AIR", re.I)
EPWORDS = re.compile(r"RHODES|WURLI|\bEP\b|TINE|SUITCASE|CLAV|PIANO|KEYS", re.I)

def removals():
    """names the duplicate review recommends removing: set of (engine symbol, name)"""
    out = set(); txt = open(os.path.join(ROOT, "docs/PRESET-DUPES.md")).read()
    for l in txt.splitlines():
        if not l.startswith("|") or "remove" not in l: continue
        cells = [c.strip() for c in l.strip("|").split("|")]
        if len(cells) < 6: continue
        members = re.findall(r"([A-Z0-9][^,(]*?) \(([A-Z0-9]+)\)", cells[1].replace("**", ""))
        rec = re.search(r"remove (.*?)(?:;|\(keeper|$)", cells[5])
        if not rec: continue
        for n in [x.strip() for x in rec.group(1).split(",")]:
            for m, e in members:
                if m.strip() == n: out.add((e, n))
    return out

def suggest(r):
    sym, t, n, x = r["sym"], r["type"], r["name"], r["x"]
    mono, fenv, fx = r["mono"], r["fenv"], r.get("fx")
    if sym in ("DRUM", "NOISE", "ANIMAL") and t not in ("ACOUSTIC",): return [], "skip: " + sym
    if t == "INIT": return [], "skip: INIT"
    bank = (sym == "PROPHET" and n not in W.HAND) or (sym == "JUNO" and BANKJ.match(n))   # converted patches: light features only
    s = []                                              # (feature, why), most useful first
    A = sym in ANALOGLIKE
    uni = "P_VOICE" in x or "P_DETUNE" in x
    if t == "ACOUSTIC":
        return [("COMP", "kit bus: glue and punch")], ""
    if t in ("PAD", "STRINGS") and sym not in ("FORMANT", "DRIFT") and not uni:
        s.append(("U4" if UNIWORDS.search(n) and A else "U2", "a sustained poly sound: EVEN-phase unison widens it"))
    if t in ("LEAD",) and A and not uni:
        s.append(("U4" if UNIWORDS.search(n) else "U2", "lead: unison, BLEND to keep the core"))
    if t == "BRASS" and A and not uni and "ENS" in n.upper() + "ENS" * 0:
        s.append(("U2", "ensemble brass"))
    if t in ("BASS", "PLUCK", "ARP", "KEYS", "BRASS", "LEAD") and A and sym not in OWNENV and fenv:
        s.append(("FENV", "its filter shared the amp envelope: give the filter a snap / swell of its own"))
    if t == "BASS" and A and sym != "DRIFT":
        s.append(("DRV" if DRVWORDS.search(n) else "S24", "24 dB, steeper bass" if not DRVWORDS.search(n) else "drive instead of a dist send"))
    if t == "LEAD" and DRVWORDS.search(n): s.append(("DRV", "drive in the voice"))
    if t in ("BASS", "PLUCK") and re.search(r"FUNK|SLAP|PLUCK|GTR|PICK", n, re.I): s.append(("COMP", "plucked: compression evens the attack"))
    if t in ("PIANO",) or (t == "KEYS" and EPWORDS.search(n)):
        s.append(("COMP", "keys: gentle compression")); s.append(("EQ", "tone shaping (a touch of high / low)"))
    if (t == "STRINGS" or re.search(r"JET|WHOOSH|SWEEP|SHIMMER|PHASE|SPACE|ENSEMBLE|ELECTRIC|CLEAN", n, re.I)) and t in ("PAD", "STRINGS", "GUITAR", "FX", "KEYS") and not re.search(r"DRONE|DARK|DEEP", n, re.I):
        s.append(("FLG", "slow flange for movement (replaces / adds to chorus)"))
    if t in ("PAD", "FX") and (sym in EVOLVE or WOBWORDS.search(n)):
        s.append(("MOD", "an evolving sound: a second / third LFO on CUT, SHAPE or pan"))
    if t in ("ORGAN", "VOICE", "STRINGS", "PAD", "WIND") and JUSTWORDS.search(n):
        s.append(("TMP", "JUST (pure chords)"))
    if t == "ORGAN" and not JUSTWORDS.search(n): s.append(("TMP", "MEANTONE / JUST (organ stops)"))
    if EXO.search(n) or t == "HARP" and EXO.search(n): s.append(("TMP", "RAST (the instrument's maqam intervals)"))
    if t in ("BASS", "LEAD", "KEYS") and sym in ("ANALOG", "HY", "FMINI") and re.search(r"SUB|808|BASS|MINI", n, re.I) and not any(k == "OSCP" for k, _ in s):
        s.append(("OSCP", "a sub / layer oscillator under every voice (free on the device)"))
    seen, out = set(), []
    for k, w in s:
        if k not in seen: seen.add(k); out.append((k, w))
    if bank: out = [(k, w) for k, w in out if k in ("EQ", "COMP", "TMP")]
    # keep within the budget: drop the heaviest until <= BUDGET_M (never a preset in the L class)
    while out and sum(COST[k] for k, _ in out) > BUDGET_M:
        h = max(range(len(out)), key=lambda i: COST[out[i][0]]); out.pop(h)
    return out, ""

def cls(c): return "S" if c <= BUDGET_S else "M"

def build():
    d = W.dataset(); rem = removals(); rows = []
    for r in d:
        s, why = suggest(r)
        engname = W.INSTNAME.get(r["sym"], r["sym"])
        c = sum(COST[k] for k, _ in s)
        rows.append(dict(sym=r["sym"], eng=engname, name=r["name"], type=r["type"], mono=r["mono"], fenv=r["fenv"], x=sorted(r["x"]),
                         free=(4 - len(r["x"])), sug=[k for k, _ in s], why=[w for _, w in s], cost=c, cls=cls(c) if s else "-",
                         note=why, remove=(r["sym"], r["name"]) in rem or (engname, r["name"]) in rem))
    return rows
def main():
    rows = build()
    if len(sys.argv) > 1 and sys.argv[1] == "json": print(json.dumps(rows, indent=1)); return
    doc(rows)

def doc(rows):
    tot = len(rows); sug = [r for r in rows if r["sug"] and not r["remove"]]
    feat = collections.Counter(k for r in sug for k in r["sug"])
    L = ["# Preset review for the engine features of 2026-12-04 (the scan, 2026-12-05)", "",
         "Generated by `tools/renders/review_new.py doc`. **Read-only: nothing changed, nothing rendered, nothing listened to.** The rules are by engine, type,",
         "name words and what a preset already sets (tools/renders/review_wide.py's data); they are proposals for the user's ear and say.", "",
         "## 1. How a preset carries the new parameters (BUILT 2026-12-05: the sparse table, see the end of this section)", "",
         "- A preset row (`preset_src_t`, app/yh/core.h) holds 8 EDIT values, 4 envelope values, FILTER ENV, MONO, 4 FX sends, a pattern hint and **`x[8]`: four (parameter id + 1, value) pairs, both int8**.",
         "- `preset_extras` (app/yh/engines.c) applies a pair only when **id < P_E0**; every new parameter (unison PHASE / BLEND, SLOPE, DRIVE, OSC+, EQ / COMP / FLANGER, TEMPER, LFO 2..4, ENV 2..3, slots 5..8, curves; ids past P_E7, 4096 + P_*) is out of reach, and a value is limited to -128..127.",
         "- The packed rows (tools/gen_presets.py: 43 B plain, bit-packed per column; app/yh/preset_pack.h) have those 8 bytes; **99 presets already use all 4 pairs, 60 use 3**, so even an existing id cannot always be added.",
         "- The user's saved settings are edits over the preset (SYN_EDIT_MAX 36 a part per section), so a preset that sets the new parameters costs a song no edits: the edits count only what differs from the preset. (To be confirmed in synth/edit.c when the format is built.)",
         "- tools/apply_review.py / set_preset_wave.py only repack existing columns; they would need the new columns.", "",
         "**BUILT (tools/preset_xt.json -> tools/gen_preset_xt.py -> app/yh/preset_xt.h; synth.c preset_xt; tests/presetxt.txt). Applied so far: the unison batch (17 presets). The design was:** ( needs your OK because it touches the preset format and flash/RAM code):** a second, sparse table in flash, keyed by (engine, preset index): "
         "`{eng, idx, id16, value16}` records for only the presets that change (sorted; looked up by binary search on a preset load, never in the audio path), applied after `preset_extras` by the same set routine. "
         "It costs flash, not SRAM: the lookup is ~100 B of code which must live in flash (the checks of 2026-12-05 showed RAM code costs RAM 1:1, so the build must be checked for `SRAM free >= 8192 B` and the function kept out of the RAM region). The existing packed rows and the 1118 names are untouched; presets not in the table are bit for bit as now.", "",
         "## 2. The per-preset cost budget (set first)", "",
         "Host ticks a sample (HANDOFF, three parts): filter on +33, 24 dB +18, DRIVE +45, COMP +47, FLANGER +35..52 (44), UNI4 +45 (UNI2 estimated 25), EQ +36, 5 mod slots +25 (5 a slot), OSC+ +20..52 (36). ENV 2 -> CUT is one slot plus an envelope per voice: estimated 8.",
         "Device reading: REAL (UNI2 pad + 24 dB / DRIVE bass + effects, four parts) peaks 77 %, everything on four parts 107 % (FULL), LITE 69 %, ECO 60 %. LITE maps UNI4 to UNI2, drops 24 dB and FLANGER; ECO drops DRIVE / COMP / OSC+.",
         "**Budget proposed: a preset adds at most 70 ticks (class M; one heavy feature, or two light), most 30 or less (class S).** A project of four parts all at the cap would be ~280 ticks: over REAL (which is ~ 4 x 60), so **class M presets should be the minority of a song's four parts**; the heaviest (DRIVE, COMP, FLANGER, UNI4) at most one per preset in this scan, a preset over 70 is never proposed. "
         "Each updated preset's measured cost (tools/bench/featcost.py) is noted when it is changed. Bank patches (converted Prophet-600, JUNO-106) get only the light, character-keeping features (EQ, COMP, TEMPER); presets proposed for removal are not scanned.", "",
         "## 3. Totals", "", "%d presets scanned; **%d** get at least one suggestion (not counting the %d recommended for removal by docs/PRESET-DUPES.md, which are left alone).  " % (tot, len(sug), sum(1 for r in rows if r["remove"])),
         "Banks / skipped: %d." % sum(1 for r in rows if r["note"] and not r["sug"]), ""]
    L += ["| feature | presets |", "|---|---|"] + ["| %s | %d |" % (DESC[k], v) for k, v in feat.most_common()] + [""]
    byeng = collections.defaultdict(list)
    for r in sug: byeng[r["eng"]].append(r)
    L += ["| engine | presets | with a suggestion | S | M |", "|---|---|---|---|---|"]
    ne = collections.Counter(r["eng"] for r in rows)
    for e in sorted(ne): L.append("| %s | %d | %d | %d | %d |" % (e, ne[e], len(byeng[e]), sum(1 for r in byeng[e] if r["cls"] == "S"), sum(1 for r in byeng[e] if r["cls"] == "M")))
    L += ["", "## 4. The list, by engine (preset - type - suggested features [cost ticks, class])", "",
          "Features: " + "; ".join("%s = %s" % (k, v) for k, v in DESC.items()), ""]
    for e in sorted(byeng):
        L += ["### %s (%d of %d)" % (e, len(byeng[e]), ne[e]), "", "| preset | type | suggestions | cost | free pairs |", "|---|---|---|---|---|"]
        for r in sorted(byeng[e], key=lambda r: (r["type"], r["name"])):
            L.append("| %s | %s | %s | %d %s | %d |" % (r["name"], r["type"], ", ".join(r["sug"]), r["cost"], r["cls"], r["free"]))
        L.append("")
    L += ["## 5. Why each feature (the rules)", ""]
    for k in DESC:
        ex = next((r for r in sug if k in r["sug"]), None)
        if ex: L.append("- **%s** (%d ticks): %s" % (DESC[k], COST[k], ex["why"][ex["sug"].index(k)]))
    L += ["", "## 6. Proposed next steps (for the user's say)", "",
          "1. Agree the format change (section 1) and the budget (section 2).", "2. Pick a first batch (a type or an engine), e.g. the unison pads and leads of ANALOG / JUNO / HYBRID, or the ENV 2 -> CUT plucks and basses.",
          "3. For the batch: set the values, render OFF / 100 A/B WAVs by RMS-matched levels (tools/renders), send them, apply only what is approved.", "4. Duplicate removals: the 42 A/B WAVs in app/build/dupes-ab/ still need judging; presets proposed for removal are skipped above.", ""]
    open(os.path.join(ROOT, "docs/PRESET-REVIEW-NEW.md"), "w").write("\n".join(L)); print("wrote docs/PRESET-REVIEW-NEW.md: %d suggested of %d" % (len(sug), tot))
if __name__ == "__main__":
    main()
