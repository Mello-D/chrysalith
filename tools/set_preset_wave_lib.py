# SPDX-License-Identifier: GPL-3.0-only
"""decode / write_bin of the packed preset table (app/yh/preset_pack.h), shared by tools/set_preset_wave.py and tools/apply_review.py"""
import os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import gen_presets as G
def decode(path):
    src = open(path).read(); arrs = {}
    for m in re.finditer(r"static const (?:char|uint8_t) (\w+)\[(\d+)\](?: YEHNAH_RES)? = \{(.*?)\};", src, re.S):
        arrs[m.group(1)] = bytes(int(x) for x in m.group(3).replace("\n", " ").split(",") if x.strip())
    out = []
    for m in re.finditer(r"#define (\w+)_NP (\d+)", src):
        sym, n = m.group(1), int(m.group(2)); pk = arrs[sym + "_PK"]; rb, nc = pk[0], pk[1]
        cols = [(pk[2 + 2 * i], pk[3 + 2 * i]) for i in range(nc)]; data = pk[2 + 2 * nc:]; pool = arrs[G.group(sym)]
        rows = []
        for r in range(n):
            full = G.unpack(cols, rb, data, r); off = full[0] | full[1] << 8
            rows.append((pool[off:pool.index(0, off)], full[2:]))
        out.append((sym, rows))
    return out
def write_bin(recs, path):
    with open(path, "wb") as f:
        for sym, rows in recs:
            f.write(sym.encode().ljust(16, b"\0") + struct.pack("<I", len(rows)))
            for nm, r in rows: f.write(nm.ljust(16, b"\0") + bytes(r))
