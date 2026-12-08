#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""New presets for the models no preset used yet (the user, 2026-12-02: "add new presets for the unused models, only unique sounds").
Each row is inserted before the engine's INIT in app/yh/preset_pack.h (decoded, changed, repacked by gen_presets.py: every other
row stays byte for byte), its type letter goes into the engine's *_PT string (before INIT's N) and, for DIGITAL, a trim into *_TRIM.
Row = (name, e[8], adsr[4], mono, fx(drive, chorus, delay, reverb), {param name: value}, type letter, trim). Already present: skipped.
usage: tools/add_presets.py [ENGINE ...]"""
import os, re, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "renders"))
import gen_presets as G
import review_wide as W
import set_preset_wave_lib as L
HDR = os.path.join(ROOT, "app/yh/preset_pack.h")
ENV = [0, 64, 127, 40]
NEW = {
    "MODAL": [   # e: MODEL HARD DECY TONE BARK TREM DAMP CLIK  (its own envelope: the ADSR is not used)
        ("TUBULAR BELLS", [7, 70, 100, 65, 0, 0, 0, 35], ENV, 0, (0, 0, 10, 55), {}, "E", 0),
        ("STEEL PAN", [8, 45, 60, 55, 0, 0, 40, 30], ENV, 0, (0, 15, 10, 35), {}, "M", 0),
        ("BAMBOO PIPES", [9, 55, 50, 45, 0, 0, 0, 55], ENV, 0, (0, 0, 0, 40), {}, "M", 0),
    ],
    "GUITAR": [  # e: MODEL PICK PLUCK DECY TONE BODY MUTE DAMP
        ("SITAR", [5, 15, 90, 100, 85, 60, 0, 0], ENV, 0, (0, 15, 15, 40), {}, "G", 0),
    ],
    "PLAITS": [  # e: MODEL HARM TIMB MORPH AUX TONE LPG VEL ; FM: HARM = the modulator's ratio, TIMB the index, MORPH its feedback, AUX a sub
        ("FM GROWL", [4, 17, 60, 90, 40, 100, 40, 30], [0, 60, 100, 25], 0, (10, 0, 0, 15), {}, "B", 0),
        ("FM SCREAM", [4, 40, 100, 70, 0, 120, 0, 40], [4, 70, 110, 40], 0, (10, 0, 15, 25), {}, "L", 0),
    ],
    "DIGITAL": [  # e: ALG R2 R3 R4 IDX MDEC FB WAV  (WAV: 0 SINE 1 HALF- 2 HALF 3 ABS- 4 ABS 5 QRT- 6 QRT)
        ("ABS BASS", [0, 1, 1, 1, 40, 30, 20, 4], [0, 60, 80, 25], 1, (0, 0, 0, 5), {"P_TRANS": -12}, "B", 0),
        ("HALF REED", [0, 1, 2, 1, 30, 50, 5, 2], [12, 70, 100, 30], 0, (0, 10, 10, 25), {}, "W", 0),
        ("QRT PIPE", [0, 2, 1, 1, 25, 40, 0, 6], [5, 60, 127, 30], 0, (0, 20, 0, 30), {}, "O", -19),
    ],
}
ENGFILE = {"MODAL": "eng_modal.c", "GUITAR": "eng_guitar.c", "PLAITS": "eng_plaits.c", "DIGITAL": "eng_digital.c"}


def make_row(r, ids):
    name, e, adsr, mono, fx, x, _t, _tr = r
    row = list(e) + list(adsr) + [0, mono] + [v + 1 for v in fx] + [0] + [0] * 8
    for i, (p, v) in enumerate(x.items()):
        row[19 + 2 * i] = ids[p] + 1; row[20 + 2 * i] = v & 255
    assert len(row) == 27
    return name.encode(), row


def main():
    want = sys.argv[1:] or list(NEW)
    ids = W.PID
    recs = L.decode(HDR); out = []; added = {}
    for sym, rows in recs:
        if sym in want:
            have = {nm for nm, _ in rows}
            new = [r for r in NEW[sym] if r[0].encode() not in have]
            assert rows[-1][0] == b"INIT"
            rows = rows[:-1] + [make_row(r, ids) for r in new] + rows[-1:]
            added[sym] = new
            print(sym, "added", [r[0] for r in new])
        out.append((sym, rows))
    with tempfile.TemporaryDirectory() as t:
        L.write_bin(out, t + "/presets.bin"); G.main(t, t); text = open(t + "/preset_pack.h").read(); open(t + "/c.h", "w").write(text)
        assert L.decode(t + "/c.h") == out
    open(HDR, "w").write(text)
    for sym, new in added.items():                       # the type letters (and DIGITAL's trims) of the rows just added
        if not new: continue
        p = os.path.join(ROOT, "app/yh", ENGFILE[sym]); s = open(p).read()
        m = re.search(r'(static const char %s_PT\[\] = ")([A-Z]*)N(";)' % sym, s)
        s = s.replace(m.group(0), m.group(1) + m.group(2) + "".join(r[6] for r in new) + "N" + m.group(3))
        if sym == "DIGITAL":
            m = re.search(r"(static const int8_t DIGITAL_TRIM\[\] = \{)([^}]*)\};", s)
            vals = [int(v) for v in m.group(2).split(",")]
            vals = vals[:-1] + [r[7] for r in new] + vals[-1:]
            s = s.replace(m.group(0), m.group(1) + ", ".join(map(str, vals)) + "};")
        open(p, "w").write(s)


main()
