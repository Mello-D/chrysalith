#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes app/synth/assist_tab.h from tools/assistant/words.json: the on-device sound assistant's flash tables (ASSIST page, HOME).
AXES (names), WORDS (a word: name, descriptions (more / less), comparative, the axes of its mix with their weights, signs applied),
and MOVES (per axis the generic list, and per engine the list that replaces it; the engine map's part-level ids are resolved here to the
engine's own). usage: tools/gen_assist.py"""
import json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, ".."))
T = json.load(open(os.path.join(HERE, "assistant/words.json"))); OUT = os.path.join(ROOT, "app/synth/assist_tab.h")
LAYER = {"DRIVE": 0, "CHORUS": 1, "DELAY": 2, "PHASER": 3, "PAN": 4, "REV": 5, "WEAR": 6, "CRUSH": 7, "CRACKLE": 8, "WOBBLE": 9, "DOWNS": 10, "GAIN": 11}
def engi():
    """packed symbol -> ENGI_ name (as gen_preset_xt.py)"""
    core = open(os.path.join(ROOT, "app/yh/core.h")).read(); names = set(re.findall(r"#define (ENGI_\w+)\b", core)); m = {"PROPHET": "ENGI_PROPHET"}
    for f in os.listdir(os.path.join(ROOT, "app/yh")):
        if not (f.startswith("eng_") and f.endswith(".c")): continue
        s = open(os.path.join(ROOT, "app/yh", f)).read()
        for a in re.finditer(r"const engine_t ENG_(\w+) = \{(.*?)\n\};", s, re.S):
            pk = re.search(r"\.pk = (\w+)_PK", a.group(2))
            if pk: m[pk.group(1)] = "ENGI_VOICE" if a.group(1) == "FORMANT" else "ENGI_" + a.group(1)
    return m
E = engi(); AX = list(T["axes"]); em = T["engine_map"]
SHOWN = {"brightness": "TONE", "thickness": "WEIGHT", "snap": "ATTACK", "tightness": "TAIL", "movement": "MOTION", "dynamics": "LEVEL"}   # (the card holds ~7 characters)
SAFE = {"P_CP_MK": (0, 50), "P_ATK": (0, 18), "P_SUS": (40, 127), "P_DEC": (55, 127), "P_REL": (80, 127), "P_FCUT": (60, 127), "P_FRES": (0, 100), "P_LEVEL": (50, 127)}   # musical limits: where a sound stops being a sound (a +10 never kills the note)
SAFE_ENG = {("JUNO", "P_E5"): (55, 127), ("VECTOR", "P_E7"): (55, 127), ("WSEQ", "P_E6"): (55, 127), ("TERRAIN", "P_E6"): (55, 127),
            ("WHEEL", "P_E1"): (-4, 8), ("WHEEL", "P_E2"): (-4, 8), ("ANIMAL", "P_E5"): (25, 127)}   # per engine: its cutoff stops short of closed, a wheel's sub / body of silent, a rate of stopped
OWNENV = set()   # (was FM6 KALIMBA MODAL OMNI GUITAR: OSC+ ran at full level on them until fixed in voice.c, ox follows the engine)   # engines with their own envelope: OSC+ (P_OX_*) runs at full level on them until the voice ends (a held second note, then a click), so no OX moves
FILT_CUT = {"FM6": 4, "KALIMBA": 52, "MODAL": 52}      # where the low cut starts, by the register the engine's presets play in (a bass note must keep its fundamental; a bell has none down there)
def cmove(m, resolve=None, sym=None):
    """a move as its C initialiser {id, d, lo, hi, flags, engage}"""
    fl = 0; eng = m.get("engage", 0)
    k = m.get("k", 1.0)   # the move's scale: its step is a tenth of the range x k (the sign is d's; d's size is not used)
    if "layer" in m: return "{%d, %d, 0, 0, %d, 0}" % (LAYER[m["layer"]], (1 if m["d"] >= 0 else -1) * round(16 * k), 2 | (8 if m.get("posonly") else 0) | (16 if m.get("negonly") else 0) | (64 if m.get("primary") else 0))
    if m.get("kind") == "filt":   # the part's filter to HP / BP when it is unused: d = the cutoff it starts at, down / up = the type for each direction
        if sym in em: return None   # (an engine with its own filter: no part filter)
        return "{P_FTYPE, %d, %d, %d, %d, %d}" % (m["cut"] if "ramp" in m else FILT_CUT.get(sym, m["cut"]), m["down"] | (round(m.get("ramp", 0) / 0.05) << 2), m["up"] | (round(m.get("ramp", 0) / 0.05) << 2), 32 | (8 if m.get("posonly") else 0) | (16 if m.get("negonly") else 0), eng)
    if sym in OWNENV and m.get("p", "").startswith("P_OX_"): return None
    p = m["p"]; sc = 1
    if p.startswith("AL_"): fl |= 128; p = "%d" % AL_CODE[p]
    if resolve and p in resolve: p, sc = resolve[p]
    d = (1 if m.get("d", 0) * sc >= 0 else -1) * round(16 * k)
    if m.get("kind") == "enum": return "{%s, 0, %d, %d, %d, %d}" % (p, m["down"], m["up"], 1 | (8 if m.get("posonly") else 0) | (16 if m.get("negonly") else 0), eng)   # (engage: the weighted step count it switches at, 0 = 30)
    if m.get("tozero"): fl |= 4
    if m.get("posonly"): fl |= 8
    if m.get("negonly"): fl |= 16
    if m.get("primary"): fl |= 64
    lo, hi = m["lo"], m["hi"]
    if m["p"] in SAFE and not m.get("nosafe"): lo, hi = max(lo, SAFE[m["p"]][0]), min(hi, SAFE[m["p"]][1])
    if (sym, m["p"]) in SAFE_ENG and not m.get("nosafe"): lo, hi = max(lo, SAFE_ENG[(sym, m["p"])][0]), min(hi, SAFE_ENG[(sym, m["p"])][1])
    for v in (d, lo, hi): assert -128 <= v <= 127, m   # (d: sign x 16 k)
    return "{%s, %d, %d, %d, %d, %d}" % (p, d, lo, hi, fl, eng)
AL_CODE = {"AL_CUT": 0, "AL_RES": 1, "AL_DRV": 2, "AL_SPREAD": 3, "AL_SIDES": 4, "AL_DRIFT": 5, "AL_FMIDX": 6, "AL_HPF": 7, "AL_CRUSH": 8}
moves = []; gen = []; eng = []   # eng: (axis, ENGI, start, n)
for ai, ax in enumerate(AX):
    a = T["axes"][ax]; s = len(moves); moves += [cmove(m) for m in a["generic"]]; gen.append((s, len(moves) - s))
    for sym in sorted(set(a.get("engines", {})) | set(em) | OWNENV | set(FILT_CUT)):
        if sym in a.get("engines", {}): ms, res = a["engines"][sym], None
        else: ms, res = a["generic"], {k: tuple(v) for k, v in em.get(sym, {}).items()}
        if sym not in a.get("engines", {}) and not any(m.get("p") in res or (sym in OWNENV and m.get("p", "").startswith("P_OX_")) or (m.get("kind") == "filt" and sym in FILT_CUT) for m in ms): continue   # same as generic: no entry
        lst = [c for c in (cmove(m, res, sym) for m in ms) if c]
        for s0 in range(len(moves) - len(lst) + 1):          # the same run of moves already in the table (another engine's, or the generic list's): point at it
            if moves[s0:s0 + len(lst)] == lst: break
        else:
            s0 = len(moves); moves += lst
        eng.append((ai, E[sym], s0, len(lst)))
W = []   # (name, desc, opposite desc, comparative, axis, [(axis, weight x 10)]): the positive words only; LESS flips the sign on the device
for name, w in T["words"].items():
    home = max(w["mix"], key=lambda k: abs(w["mix"][k]))
    W.append((name, w["desc"], w["opp_desc"], w["comp"], AX.index(home), [(AX.index(k), round(v * 10)) for k, v in w["mix"].items()]))
W.sort(key=lambda x: x[4])     # stable: each axis's words together, a word then its opposite
L = ["/* SPDX-License-Identifier: GPL-3.0-only */", "/* Generated by tools/gen_assist.py from tools/assistant/words.json. Do not edit. */",
     "#define AS_NAX %d" % len(AX), "#define AS_NWORD %d" % len(W), "#define AS_NENG %d" % len(eng),
     "enum { ASL_DRIVE, ASL_CHORUS, ASL_DELAY, ASL_PHASER, ASL_PAN, ASL_REV, ASL_WEAR, ASL_CRUSH, ASL_CRACKLE, ASL_WOBBLE, ASL_DOWNS, ASL_GAIN, ASL_N };",
     "#define ASF_ENUM 1u   /* lo: the value for a negative direction, hi: for a positive */", "#define ASF_LAYER 2u  /* id: ASL_*, d: units of 1/127 */",
     "#define ASF_TOZERO 4u /* a negative move stops at 0 (no sign flip) */", "#define ASF_POSONLY 8u /* only a positive direction */", "#define ASF_NEGONLY 16u /* only a negative direction */", "#define ASF_PRIMARY 64u /* the axis's main parameter: when every primary of the list is at its limit in the direction asked, the rest of the list is left alone */", "#define ASF_SLOT 128u /* ALLOY: id is a code, alloy_target() finds the parameter in the patch's slots */", "#define ASF_FILT 32u /* the part filter to type lo / hi when unused, cutoff d (rising with the amount) */",
     "typedef struct { uint16_t id; int8_t d, lo, hi; uint8_t fl, engage; } as_move_t;", "typedef struct { uint8_t ax, eng; uint16_t at, n; } as_eng_t;",
     "typedef struct { const char *name, *desc, *odesc, *comp; uint8_t ax, nmix, mx[3]; int8_t mw[3]; } as_word_t;",
     "static const char *const AS_AXN[AS_NAX] = {%s};" % ", ".join('"%s"' % SHOWN.get(a, a.upper()) for a in AX),
     "static const char *const AS_AXD[AS_NAX] = {%s};" % ", ".join('"%s"' % T["axes"][a]["desc"] for a in AX),
     "static const as_move_t AS_MOVES[] = {"]
L += ["    %s," % m for m in moves]
L += ["};", "static const uint16_t AS_GEN[AS_NAX][2] = {%s};" % ", ".join("{%d, %d}" % g for g in gen), "static const as_eng_t AS_ENG[AS_NENG] = {"]
L += ["    {%d, %s, %d, %d}," % e for e in eng]
L += ["};", "static const as_word_t AS_WORDS[AS_NWORD] = {"]
for name, desc, odesc, comp, ax, mix in W:
    assert len(mix) <= 3
    pad = mix + [(0, 0)] * (3 - len(mix))
    L.append('    {"%s", "%s", "%s", "%s", %d, %d, {%s}, {%s}},' % (name, desc, odesc, comp, ax, len(mix), ", ".join(str(a) for a, _ in pad), ", ".join(str(w) for _, w in pad)))
L += ["};", ""]
open(OUT, "w").write("\n".join(L)); print("wrote %s: %d moves, %d engine lists, %d words on %d axes" % (OUT, len(moves), len(eng), len(W), len(AX)))
