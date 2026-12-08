#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SUPER's presets (2026-12-08, stage 1): the source of SUPER's rows in app/yh/preset_pack.h and of app/yh/super_data.h (sound types
and trims). The packed table is decoded from the current preset_pack.h, SUPER's rows replaced or appended, and the whole repacked by
tools/gen_presets.py, as tools/prophet_presets.py does for PROPHET. usage: tools/super_presets.py"""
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
# name, type, trim, [SPREAD, SIDES, HPF, DRIFT, CUT, RES, FILTER, DRIVE], (ATK DEC SUS REL), fenv, mono, fx (DIST CHOR DLY REV)
PRESETS = [
    ("INIT", "N", 0, [64, 64, 64, 0, 127, 0, 0, 0], (0, 64, 127, 30), 0, 0, (0, 0, 0, 0)),
    ("SUPER PAD", "P", 0, [64, 64, 64, 0, 127, 0, 0, 0], (40, 100, 110, 60), 0, 0, (0, 0, 0, 30)),
    ("SUPER PAD WIDE", "P", 0, [64, 64, 64, 0, 127, 0, 0, 0], (40, 100, 110, 60), 0, 0, (0, 80, 0, 30)),
    ("SUPER LEAD", "L", 0, [76, 64, 64, 0, 127, 0, 0, 0], (0, 80, 110, 30), 0, 0, (0, 0, 20, 20)),
    ("SUPER LEAD WIDE", "L", 0, [76, 64, 64, 0, 127, 0, 0, 0], (0, 80, 110, 30), 0, 0, (0, 70, 20, 20)),
    ("SUPER BASS", "B", 0, [30, 50, 40, 0, 127, 0, 0, 0], (0, 70, 100, 20), 0, 1, (0, 0, 0, 0)),
    # (2026-12-09, stage 5: the French house / synthwave set; documented shapes only where a source has them: Nightcall's arpeggio is a three-voice saw unison with a
    #  plucked envelope and a heavily shaped filter, its verse bass a resonant sweep, its chorus bass two saws an octave apart with the filter half open, its keys unison and chorus)
    ("SUPER ARP PLUCK", "A", 0, [44, 64, 50, 15, 52, 45, 1, 0], (0, 52, 0, 22), 46, 0, (0, 20, 30, 20)),
    ("SUPER SWEEP BASS", "B", 0, [10, 30, 0, 0, 44, 70, 1, 0], (0, 72, 55, 20), 52, 1, (0, 0, 0, 0)),
    ("SUPER OCT BASS", "B", 0, [14, 40, 36, 0, 64, 30, 1, 0], (0, 60, 100, 20), 20, 1, (10, 0, 0, 0)),
    ("SUPER CHORD STAB", "K", 0, [50, 64, 40, 8, 88, 20, 1, 0], (0, 66, 25, 28), 22, 0, (0, 40, 30, 25)),
    ("SUPER KEYS", "K", 0, [56, 64, 60, 20, 127, 0, 0, 0], (0, 90, 90, 40), 0, 0, (0, 85, 0, 30)),
    ("SUPER SOLO LEAD", "L", 0, [38, 64, 56, 6, 127, 0, 0, 0], (6, 90, 110, 40), 0, 1, (0, 60, 25, 35)),
    ("SUPER SOLO WIDE", "L", 0, [68, 70, 56, 25, 127, 0, 0, 0], (6, 90, 110, 40), 0, 1, (0, 60, 25, 35)),   # (the first SOLO LEAD: wider and drifting, kept beside the tighter one)
    # (2026-12-09, the second set: JP-8000-style trance and French house sounds; shapes from the usual descriptions, none from a patch dump)
    ("SUPER TRANCE LD", "L", 0, [96, 90, 56, 10, 127, 0, 0, 0], (0, 90, 110, 45), 0, 1, (0, 70, 35, 40)),
    ("SUPER TRANCE PAD", "P", 0, [88, 85, 64, 12, 127, 0, 0, 0], (55, 100, 110, 80), 0, 0, (0, 90, 0, 55)),
    ("SUPER SWEEP PAD", "P", 0, [60, 64, 48, 10, 20, 35, 1, 0], (90, 100, 100, 70), 50, 0, (0, 70, 0, 45)),
    ("SUPER BRASS", "R", 0, [34, 64, 40, 8, 42, 20, 1, 0], (18, 80, 80, 30), 34, 0, (0, 40, 10, 25)),
    ("SUPER SUB BASS", "B", 0, [6, 30, 0, 0, 40, 8, 1, 0], (0, 70, 100, 25), 18, 1, (0, 0, 0, 0)),
    ("SUPER HOUSE BASS", "B", 0, [12, 40, 0, 0, 30, 52, 1, 0], (0, 55, 45, 18), 60, 1, (0, 0, 0, 0)),
    ("SUPER STRINGS", "S", 0, [38, 64, 80, 18, 127, 0, 0, 0], (60, 100, 110, 70), 0, 0, (0, 100, 0, 50)),
    ("SUPER OUTRUN ARP", "A", 0, [30, 60, 60, 6, 74, 28, 1, 0], (0, 38, 0, 14), 30, 0, (0, 30, 40, 25)),
]
def rows():
    return [row_of(dict(name=n, e=e, env=env, fenv=f, mono=m, fx=fx, x=())) for n, t, tr, e, env, f, m, fx in PRESETS]
def data_header():
    return ("/* generated by tools/super_presets.py: SUPER's sound types and trims, a preset by its position (the rows are in preset_pack.h). Do not edit. */\n"
            "static const char SUPER_PT[] = \"%s\";\nstatic const int8_t SUPER_TRIM[%d] = {%s};\n"
            % ("".join(p[1] for p in PRESETS), len(PRESETS), ", ".join(str(p[2]) for p in PRESETS)))
def main():
    hdr = os.path.join(YH, "preset_pack.h")
    recs = [r for r in decode(hdr) if r[0] != "SUPER"]
    recs.append(("SUPER", rows()))
    with tempfile.TemporaryDirectory() as d:
        write_bin(recs, d + "/presets.bin")
        G.main(d, d)
        new = open(d + "/preset_pack.h").read()
    open(hdr, "w").write(new)
    open(os.path.join(YH, "super_data.h"), "w").write(data_header())
    print("SUPER: %d presets" % len(PRESETS))
if __name__ == "__main__":
    main()
