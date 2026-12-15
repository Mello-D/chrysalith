#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""ALLOY's presets (2026-12-08, stage 1): the source of ALLOY's rows in app/yh/preset_pack.h and of app/yh/alloy_data.h (sound types
and trims). The packed table is decoded from the current preset_pack.h, ALLOY's rows replaced or appended, and the whole repacked by
tools/gen_presets.py, as tools/prophet_presets.py does for PROPHET. usage: tools/alloy_presets.py"""
import os, re, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import gen_presets as G
YH = os.path.join(os.path.dirname(HERE), "app", "yh")
# (decode and write_bin as tools/prophet_presets.py has them, which runs its own main() on import, so they are repeated here)
def decode(path):
    src = open(path).read(); arrs = {}
    for m in re.finditer(r"static const (?:char|uint8_t) (\w+)\[(\d+)\](?: YEHNAH_RES)? = \{(.*?)\};", src, re.S):
        arrs[m.group(1)] = bytes(int(x) for x in m.group(3).replace("\n", " ").split(",") if x.strip())
    out = []
    for m in re.finditer(r"#define (\w+)_NP (\d+)", src):
        sym, n = m.group(1), int(m.group(2)); pk = arrs[sym + "_PK"]; rb, nc = pk[0], pk[1]
        cols = [(pk[2 + 2 * i], pk[3 + 2 * i]) for i in range(nc)]; data = pk[2 + 2 * nc:]; pool = arrs[G.group(sym)]; rows = []
        for r in range(n):
            full = G.unpack(cols, rb, data, r); off = full[0] | full[1] << 8
            rows.append((pool[off:pool.index(0, off)], full[2:]))
        out.append((sym, rows))
    return out
def write_bin(recs, path):
    with open(path, "wb") as f:
        for sym, rows in recs:
            f.write(sym.encode().ljust(16, b"\0") + struct.pack("<I", len(rows)))
            for nm, r in rows:
                f.write(nm.ljust(16, b"\0") + bytes(r))
def row_of(p):          # no XP extras: the 8 x bytes are 0
    b = list(p["e"]) + list(p["env"]) + [p["fenv"], p["mono"]] + [v + 1 for v in p["fx"]] + [0] + [0] * 8
    return p["name"].encode(), [v & 255 for v in b]
# name, type, trim, [S1, S2, S3, S4 (0 OFF 1 FILTER 2 DRIVE 3 FOLD), A1, A2, A3, A4], (saws, wave, spread, basic, sides, hpf, drift, res, key, oct, pos, warp, warp amount, fm feedback), (ATK DEC SUS REL), fenv, mono, fx (DIST CHOR DLY REV)
PRESETS = [
    ("INIT", "N", 0, [0, 0, 0, 0, 64, 64, 64, 64], (5, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
    ("ALLOY FLT-FOLD", "L", 0, [1, 3, 0, 0, 56, 36, 64, 64], (5, 0, 90, 40, 64, 40, 8, 64, 64, -1, 0, 0, 0, 0), (0, 80, 90, 30), 40, 0, (0, 30, 20, 20)),
    ("ALLOY FOLD-FLT", "L", 0, [3, 1, 0, 0, 36, 56, 64, 64], (5, 0, 90, 40, 64, 40, 8, 64, 64, -1, 0, 0, 0, 0), (0, 80, 90, 30), 40, 0, (0, 30, 20, 20)),
    ("ALLOY SOFT BASS", "B", 0, [1, 2, 0, 0, 40, 20, 64, 64], (3, 0, 20, 90, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 70, 100, 20), 20, 1, (0, 0, 0, 0)),
    ("ALLOY SINE SUB", "B", 0, [0, 0, 0, 0, 64, 64, 64, 64], (1, 3, 0, 127, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 70, 110, 25), 0, 1, (0, 0, 0, 0)),
    ("TABLE PAD", "P", 10, [1, 0, 0, 0, 72, 64, 64, 64], (3, 4, 50, 110, 64, 20, 12, 50, 64, -1, 30, 0, 0, 0), (60, 80, 100, 70), 20, 0, (0, 50, 20, 40)),
    ("SYNC SWEEP", "L", 14, [1, 0, 0, 0, 80, 64, 64, 64], (0, 4, 0, 127, 64, 0, 5, 40, 64, 0, 35, 2, 70, 0), (0, 60, 100, 25), 40, 1, (0, 0, 20, 15)),
    ("BEND BASS", "B", 6, [2, 1, 0, 0, 50, 40, 64, 64], (1, 4, 0, 127, 64, 0, 0, 30, 64, -1, 15, 0, 90, 0), (0, 70, 100, 20), 30, 1, (0, 0, 0, 0)),
    ("MIRROR PLUCK", "K", 16, [1, 0, 0, 0, 60, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 30, 64, 0, 55, 1, 80, 0), (0, 60, 0, 40), 50, 0, (0, 0, 25, 25)),
    ("WRAP BRASS", "L", 10, [1, 0, 0, 0, 50, 64, 64, 64], (2, 4, 30, 100, 64, 0, 8, 30, 64, 0, 70, 3, 50, 0), (25, 70, 90, 30), 60, 0, (0, 20, 0, 15)),
    ("GLASS MORPH", "K", 20, [1, 0, 0, 0, 90, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 70, 0, 0, 0), (0, 60, 60, 50), 30, 0, (0, 25, 20, 40)),
    ("FOLD TABLE", "L", 1, [3, 1, 0, 0, 50, 60, 64, 64], (0, 4, 0, 127, 64, 0, 4, 40, 64, 0, 45, 0, 40, 0), (0, 70, 90, 30), 40, 1, (0, 20, 15, 15)),
    ("FM BELL", "K", 11, [1, 0, 0, 0, 110, 64, 64, 64], (0, 5, 0, 127, 64, 0, 0, 40, 64, 0, 34, 0, 6, 0), (0, 117, 0, 75), 0, 0, (0, 25, 15, 50)),
    ("FM EP", "K", 23, [1, 2, 0, 0, 100, 22, 64, 64], (0, 5, 0, 127, 64, 0, 0, 40, 64, 0, 16, 0, 2, 6), (0, 95, 35, 40), 0, 0, (0, 45, 20, 25)),
    ("FM BASS", "B", 4, [2, 1, 0, 0, 30, 90, 64, 64], (1, 5, 0, 110, 64, 0, 0, 30, 64, -1, 20, 0, 2, 18), (0, 60, 100, 15), 0, 1, (0, 0, 0, 0)),
    ("FM BRASS", "L", 7, [1, 0, 0, 0, 70, 64, 64, 64], (2, 5, 35, 100, 64, 0, 6, 40, 64, 0, 25, 0, 2, 10), (20, 70, 90, 30), 70, 1, (0, 25, 0, 15)),
    # the VOCAL+ bank (2026-12-11; the table's BANK rides in the last x, where FM has its feedback): POS 0 OO, 18 AH, 36 EE, 54 digital 1, 72 digital 2, 91 metal, 109 and 127 sync saws
    ("VOWEL PAD", "P", 10, [1, 0, 0, 0, 72, 64, 64, 64], (2, 4, 40, 110, 64, 0, 12, 45, 64, -1, 22, 0, 0, 1), (60, 80, 100, 70), 20, 0, (0, 50, 20, 40)),
    ("CHOIR KEYS", "K", 14, [1, 0, 0, 0, 90, 64, 64, 64], (0, 4, 0, 127, 64, 0, 6, 30, 64, 0, 8, 0, 0, 1), (0, 90, 50, 45), 0, 0, (0, 40, 15, 35)),
    ("DIGI LEAD", "L", 13, [1, 2, 0, 0, 80, 40, 64, 64], (1, 4, 20, 120, 64, 0, 6, 50, 64, 0, 56, 0, 0, 1), (0, 70, 100, 30), 40, 1, (0, 20, 20, 15)),
    ("METAL BELL", "K", 8, [1, 0, 0, 0, 110, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 20, 64, 0, 91, 0, 0, 1), (0, 70, 0, 60), 0, 0, (0, 25, 20, 50)),
    ("SYNC TABLE", "L", 16, [1, 0, 0, 0, 90, 64, 64, 64], (1, 4, 20, 120, 64, 0, 4, 40, 64, 0, 115, 0, 0, 1), (0, 60, 100, 25), 50, 1, (0, 15, 20, 15)),
    ("DIGI BASS", "B", 3, [1, 2, 0, 0, 40, 20, 64, 64], (1, 4, 0, 127, 64, 0, 0, 30, 64, -2, 56, 0, 0, 1), (0, 70, 100, 20), 30, 1, (0, 0, 0, 0)),
    # the SUPER presets (2026-12-13, SUPER retired): seven saws, its HPF and filter, tools/compare/super_to_alloy.py's translation (trim = the level of the old engine)
    ('SUPER PAD', 'P', 2, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 64, 0, 64, 64, 0, 0, 64, -1, 0, 0, 0, 0), (40, 100, 110, 60), 0, 0, (0, 0, 0, 30)),
    ('SUPER PAD WIDE', 'P', 11, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 64, 0, 64, 64, 0, 0, 64, -1, 0, 0, 0, 0), (40, 100, 110, 60), 0, 0, (0, 80, 0, 30)),
    ('SUPER LEAD', 'L', 2, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 76, 0, 64, 64, 0, 0, 64, -1, 0, 0, 0, 0), (0, 80, 110, 30), 0, 0, (0, 0, 20, 20)),
    ('SUPER LEAD WIDE', 'L', 5, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 76, 0, 64, 64, 0, 0, 64, -1, 0, 0, 0, 0), (0, 80, 110, 30), 0, 0, (0, 70, 20, 20)),
    ('SUPER BASS', 'B', 1, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 30, 0, 50, 40, 0, 0, 64, -1, 0, 0, 0, 0), (0, 70, 100, 20), 0, 1, (0, 0, 0, 0)),
    ('SUPER ARP PLUCK', 'A', 27, [1, 0, 0, 0, 52, 64, 64, 64], (7, 0, 44, 0, 64, 50, 15, 45, 64, -1, 0, 0, 0, 0), (0, 52, 0, 22), 46, 0, (0, 20, 30, 20)),
    ('SUPER SWEEP BASS', 'B', 8, [1, 0, 0, 0, 44, 64, 64, 64], (7, 0, 10, 0, 30, 0, 0, 70, 64, -1, 0, 0, 0, 0), (0, 72, 55, 20), 52, 1, (0, 0, 0, 0)),
    ('SUPER OCT BASS', 'B', 6, [1, 0, 0, 0, 64, 64, 64, 64], (7, 0, 14, 0, 40, 36, 0, 30, 64, -1, 0, 0, 0, 0), (0, 60, 100, 20), 20, 1, (10, 0, 0, 0)),
    ('SUPER CHORD STAB', 'K', 23, [1, 0, 0, 0, 88, 64, 64, 64], (7, 0, 50, 0, 64, 40, 8, 20, 64, -1, 0, 0, 0, 0), (0, 66, 25, 28), 22, 0, (0, 40, 30, 25)),
    ('SUPER KEYS', 'K', 10, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 56, 0, 64, 60, 20, 0, 64, -1, 0, 0, 0, 0), (0, 90, 90, 40), 0, 0, (0, 85, 0, 30)),
    ('SUPER SOLO LEAD', 'L', 4, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 38, 0, 64, 56, 6, 0, 64, -1, 0, 0, 0, 0), (6, 90, 110, 40), 0, 1, (0, 60, 25, 35)),
    ('SUPER SOLO WIDE', 'L', 5, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 68, 0, 70, 56, 25, 0, 64, -1, 0, 0, 0, 0), (6, 90, 110, 40), 0, 1, (0, 60, 25, 35)),
    ('SUPER TRANCE LD', 'L', 10, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 96, 0, 90, 56, 10, 0, 64, -1, 0, 0, 0, 0), (0, 90, 110, 45), 0, 1, (0, 70, 35, 40)),
    ('SUPER TRANCE PAD', 'P', 10, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 88, 0, 85, 64, 12, 0, 64, -1, 0, 0, 0, 0), (55, 100, 110, 80), 0, 0, (0, 90, 0, 55)),
    ('SUPER SWEEP PAD', 'P', 14, [1, 0, 0, 0, 20, 64, 64, 64], (7, 0, 60, 0, 64, 48, 10, 35, 64, -1, 0, 0, 0, 0), (90, 100, 100, 70), 50, 0, (0, 70, 0, 45)),
    ('SUPER BRASS', 'R', 11, [1, 0, 0, 0, 42, 64, 64, 64], (7, 0, 34, 0, 64, 40, 8, 20, 64, -1, 0, 0, 0, 0), (18, 80, 80, 30), 34, 0, (0, 40, 10, 25)),
    ('SUPER SUB BASS', 'B', 12, [1, 0, 0, 0, 40, 64, 64, 64], (7, 0, 6, 0, 30, 0, 0, 8, 64, -1, 0, 0, 0, 0), (0, 70, 100, 25), 18, 1, (0, 0, 0, 0)),
    ('SUPER HOUSE BASS', 'B', 12, [1, 0, 0, 0, 30, 64, 64, 64], (7, 0, 12, 0, 40, 0, 0, 52, 64, -1, 0, 0, 0, 0), (0, 55, 45, 18), 60, 1, (0, 0, 0, 0)),
    ('SUPER STRINGS', 'S', 9, [0, 0, 0, 0, 64, 64, 64, 64], (7, 0, 38, 0, 64, 80, 18, 0, 64, -1, 0, 0, 0, 0), (60, 100, 110, 70), 0, 0, (0, 100, 0, 50)),
    ('SUPER OUTRUN ARP', 'A', 30, [1, 0, 0, 0, 74, 64, 64, 64], (7, 0, 30, 0, 60, 60, 6, 28, 64, -1, 0, 0, 0, 0), (0, 38, 0, 14), 30, 0, (0, 30, 40, 25)),
    # the new TABLE features (2026-12-15): banks ORGAN EPIANO CLAV SWEEP, curves, unison, the four new warps. fb byte = bank | curve << 3 | unison << 5; warp byte = warp | (detune + 1) << 3
    ("DRAWBAR ORGAN", "K", 4, [0, 0, 0, 0, 64, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 110, 0, 0, 2), (0, 70, 127, 18), 0, 0, (0, 20, 10, 20)),
    ("ORGAN SWELL", "P", 3, [1, 0, 0, 0, 70, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 25, 0, 0, 2), (45, 80, 110, 60), 0, 0, (0, 40, 20, 40)),
    ("EP TINE", "K", 6, [1, 0, 0, 0, 90, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 24, 0, 0, 3), (0, 95, 35, 40), 0, 0, (0, 45, 20, 25)),
    ("BARK EP", "K", 8, [1, 2, 0, 0, 100, 25, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 90, 0, 0, 3), (0, 90, 30, 35), 30, 0, (0, 40, 20, 20)),
    ("CLAV FUNK", "K", 15, [1, 0, 0, 0, 100, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 75, 0, 0, 4), (0, 55, 0, 20), 20, 0, (0, 0, 20, 15)),
    ("CLAV STAB", "K", 17, [1, 0, 0, 0, 100, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 40, 0, 0, 4), (0, 50, 15, 20), 20, 0, (0, 25, 20, 20)),
    ("SWEEP LEAD", "L", 9, [1, 0, 0, 0, 80, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 20, 48, 0, 37), (0, 70, 100, 30), 40, 1, (0, 20, 20, 15)),
    ("SWEEP BASS", "B", 13, [1, 2, 0, 0, 40, 20, 64, 64], (0, 4, 0, 127, 64, 0, 0, 30, 64, -1, 0, 40, 0, 37), (0, 70, 100, 20), 30, 1, (0, 0, 0, 0)),
    ("RIPPLE KEYS", "K", 9, [1, 0, 0, 0, 70, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 55, 7, 50, 0), (0, 80, 40, 40), 30, 0, (0, 30, 20, 25)),
    ("FM WARP LEAD", "L", 14, [1, 2, 0, 0, 80, 40, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 40, 6, 45, 0), (0, 70, 100, 30), 40, 1, (0, 20, 20, 15)),
    ("UNI SYNC LEAD", "L", 18, [1, 0, 0, 0, 90, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 40, 64, 0, 115, 40, 0, 33), (0, 60, 100, 25), 50, 1, (0, 15, 20, 15)),
    ("S CURVE PAD", "P", 15, [1, 0, 0, 0, 72, 64, 64, 64], (0, 4, 0, 127, 64, 0, 0, 45, 64, 0, 40, 0, 0, 25), (60, 80, 100, 70), 20, 0, (0, 50, 20, 40)),
    # (2026-12-15) a copy of a wavetable synth's FUNK preset, built from a recording of it (the user chose the version, H1): two detuned saws, a sine two octaves down, a ladder filter
    # that a slow envelope opens, a 1.5 Hz pulse on the cutoff. Its slots are written by PX below, not by the legacy x (which leaves every slot off)
    ("FUNKMOGUE", "L", 0, [0, 0, 0, 0, 64, 64, 64, 64], (0, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
    # (2026-12-15) picked from the template renders (BURST 2, SWELL 2, SWELL 6): their settings are in PX as the host script's par ids (par_rows)
    ("WAH BURST SLOW", "L", 0, [0, 0, 0, 0, 64, 64, 64, 64], (0, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
    ("SWELL WIDE", "P", 0, [0, 0, 0, 0, 64, 64, 64, 64], (0, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
    ("SWELL OPEN", "P", 0, [0, 0, 0, 0, 64, 64, 64, 64], (0, 0, 64, 0, 64, 0, 0, 64, 64, -1, 0, 0, 0, 0), (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
]
# preset name -> [(setting, value)]: a setting is ("vf", FX id) for a packed slot setting or ("p", P_ name) for a plain parameter; written after the legacy conversion (eng_alloy.c al_pset)
FB, FT = 47, 107                       # FX_ALB, FX_ALT (core.h; the generated header asserts them)
def _s(s, f): return ("vf", FB + 7 * s + f)    # field: 0 MODULE, 1 ROUTE, 3 S1, 4 S2
def par_rows(pairs):               # a host script's (par id, value) pairs -> PX rows: ids below P_COUNT (363) plain, +4096 plain (the later parameters), 363 + k a packed setting k
    out = []
    for i, v in pairs:
        i = i - 4096 if i >= 4096 else i
        out.append((("vf", i - 363) if i >= 363 else ("p", i), v))
    return out
PX = {"FUNKMOGUE": [
    (_s(0, 0), 2), (_s(0, 1), 0), (("p", "P_E0"), 113), (_s(0, 3), -1),                     # SAW, an octave down
    (_s(1, 0), 2), (_s(1, 1), 0), (("p", "P_E1"), 102), (_s(1, 3), 0), (("vf", FT + 5), -9),   # SAW, 9 cents flat
    (_s(2, 0), 5), (_s(2, 1), 0), (("p", "P_E2"), 84), (_s(2, 3), -2),                      # SINE, two octaves down
    (_s(3, 0), 0),
    (_s(4, 0), 11), (_s(4, 1), 0), (("p", "P_E4"), 18), (_s(4, 3), 80), (_s(4, 4), 64),     # LADDER: cutoff 18, resonance 80
    (_s(5, 0), 0), (_s(6, 0), 0), (_s(7, 0), 0),
    (("p", "P_ATK"), 0), (("p", "P_SUS"), 127),
    (("p", "P_M5SRC"), 18), (("p", "P_M5DST"), 16), (("p", "P_M5AMT"), 60),                    # ENV 2 to the ladder's cutoff
    (("p", "P_EN2_ATK"), 68), (("p", "P_EN2_DEC"), 94), (("p", "P_EN2_SUS"), 35),
    (("p", "P_LRATE"), 63), (("p", "P_M6SRC"), 1), (("p", "P_M6DST"), 16), (("p", "P_M6AMT"), 2),   # LFO 1 pulse on the cutoff
]}
_KEEP = {'WAH BURST SLOW': [[410, 2], [411, 0], [138, 113], [413, -1], [417, 2], [418, 0], [139, 102], [420, 0], [475, -9], [424, 5], [425, 0], [140, 84], [427, -2], [431, 11], [432, 0], [141, 18], [434, 85], [435, 64], [438, 0], [445, 0], [452, 0], [459, 0], [4315, 18], [4316, 15], [4317, 75], [4257, 100], [4259, 110], [4260, 40], [9, 63], [4318, 1], [4319, 15], [4320, 2], [1, 0], [3, 127]], 'SWELL WIDE': [[410, 2], [411, 0], [138, 80], [413, 0], [471, -14], [417, 2], [418, 0], [139, 80], [420, 0], [424, 2], [425, 0], [140, 80], [427, 0], [479, 14], [431, 5], [432, 0], [141, 84], [434, -2], [438, 11], [439, 0], [142, 10], [441, 30], [442, 64], [445, 0], [452, 0], [459, 0], [4315, 18], [4316, 16], [4317, 75], [4257, 127], [4259, 127], [4260, 60], [1, 100], [3, 127], [4, 90]], 'SWELL OPEN': [[410, 2], [411, 0], [138, 100], [413, 0], [471, -8], [417, 2], [418, 0], [139, 100], [420, 0], [475, 8], [424, 2], [425, 0], [140, 50], [427, 1], [431, 5], [432, 0], [141, 84], [434, -2], [438, 11], [439, 0], [142, 10], [441, 40], [442, 64], [445, 0], [452, 0], [459, 0], [4315, 18], [4316, 16], [4317, 100], [4257, 120], [4259, 127], [4260, 80], [1, 100], [3, 127], [4, 90]]}
for _n, _v in _KEEP.items():
    PX[_n] = par_rows([tuple(q) for q in _v])
def rows():
    return [row_of(dict(name=n, e=e, env=env, fenv=f, mono=m, fx=fx, x=())) for n, t, tr, e, x, env, f, m, fx in PRESETS]
def data_header():
    return ("/* generated by tools/alloy_presets.py: ALLOY's packed settings, sound types and trims, a preset by its position (the rows are in preset_pack.h). Do not edit. */\n"
            "typedef struct { uint8_t saws, wave, spread, basic, sides, hpf, drift, res, key; int8_t oct; uint8_t pos, warp, wamt, fb; } alloy_x_t;\nstatic const alloy_x_t ALLOY_X[%d] = {%s};\n"
            "static const char ALLOY_PT[] = \"%s\";\nstatic const int8_t ALLOY_TRIM[%d] = {%s};\n%s"
            % (len(PRESETS), ", ".join("{%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d}" % p[4] for p in PRESETS), "".join(p[1] for p in PRESETS), len(PRESETS), ", ".join(str(p[2]) for p in PRESETS), px_text()))
def px_text():
    names = [p[0] for p in PRESETS]; rows = []
    for nm, lst in PX.items():
        for (kind, k), v in lst:
            if kind == "vf" and v == 0:      # (a packed setting left at 0 is what a new patch holds)
                continue
            assert -128 <= v <= 127
            rows.append("{%s, %d, %d}" % (("ALPX_VF | %d" % k) if kind == "vf" else k, v, names.index(nm)))
    return ("/* settings a preset sets past the legacy layout (PX in tools/alloy_presets.py): a packed slot setting (ALPX_VF | its FX id, fmx_seta) or a plain parameter, after al_pset's conversion */\n"
            "#define ALPX_VF 0x8000u\n_Static_assert(FX_ALB == 47 && FX_ALT == 107, \"alloy_presets.py's PX uses these FX ids\");\n"
            "typedef struct { uint16_t k; int8_t v; uint8_t pi; } alloy_px_t;\nstatic const alloy_px_t ALLOY_PX[%d] = {%s};\n" % (len(rows), ", ".join(rows)))
def main():
    hdr = os.path.join(YH, "preset_pack.h")
    recs = [r for r in decode(hdr) if r[0] not in ("ALLOY", "ANIMAL", "TERRAIN", "VECTOR")]   # (the retired engines' packs are dropped: 1 KB of the resource region)
    recs.append(("ALLOY", rows()))
    with tempfile.TemporaryDirectory() as d:
        write_bin(recs, d + "/presets.bin")
        G.main(d, d)
        new = open(d + "/preset_pack.h").read()
    open(hdr, "w").write(new)
    open(os.path.join(YH, "alloy_data.h"), "w").write(data_header())
    print("ALLOY: %d presets" % len(PRESETS))
if __name__ == "__main__":
    main()
