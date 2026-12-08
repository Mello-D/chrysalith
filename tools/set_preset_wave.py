#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Sets one EDIT value of named presets of one engine and repacks app/yh/preset_pack.h (the plain tables of tests/pack_test.c are not in this
tree, so the packed table is decoded, the rows changed, and repacked: every other engine's bytes stay identical, checked).
usage: tools/set_preset_wave.py ENGINE K 'NAME=V,NAME=V,...'   (K: the EDIT value 0..7 of the row's e[], V its new value)
The same rows' plain source in app/yh/eng_*.c is edited by hand to match (this tool prints the names it changed)."""
import os, re, struct, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import gen_presets as G
HDR = os.path.join(HERE, "..", "app", "yh", "preset_pack.h")
from set_preset_wave_lib import decode, write_bin
def main():
    eng, k, spec = sys.argv[1], int(sys.argv[2]), dict((a.split("=")[0].encode(), int(a.split("=")[1])) for a in sys.argv[3].split(","))
    old = decode(HDR); new = []; done = []
    for sym, rows in old:
        if sym == eng:
            rows = [(nm, (r[:k] + [spec[nm]] + r[k + 1:]) if nm in spec else r) for nm, r in rows]
            done = [nm for nm, _ in rows if nm in spec]
        new.append((sym, rows))
    missing = set(spec) - set(done)
    assert not missing, missing
    with tempfile.TemporaryDirectory() as d:
        write_bin(new, d + "/presets.bin"); G.main(d, d); text = open(d + "/preset_pack.h").read()
        open(d + "/chk.h", "w").write(text); chk = decode(d + "/chk.h")
    assert chk == new, "repack differs from the intended rows"
    for (s1, r1), (s2, r2) in zip(old, chk):
        if s1 != eng: assert r1 == r2, s1
    open(HDR, "w").write(text); print("set %s e[%d] on %d presets: %s" % (eng, k, len(done), ", ".join(n.decode() for n in done)))
main()
