#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Direct calls from RAM code out of it, read off an object's relocations (app/build/o2/synth_synth.o after ./build.sh):
each call (relocation type 2, a long jump) from an .app_ram section to a symbol outside .app_ram, with its callers.
The link names only one such call at a time ("relocation truncated"); this lists them all. Each wants YH_RAM on the
callee or YH_FAR at the call (yh_compat.h). Usage: tools/bench/ram_calls.py app/build/o2/synth_synth.o"""
import struct, sys, collections
d = open(sys.argv[1], 'rb').read()
shoff, = struct.unpack_from('<I', d, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x2e)
sh = [struct.unpack_from('<IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
def nm(tab, o): e = d.index(b'\0', tab + o); return d[tab + o:e].decode()
names = [nm(sh[shstrndx][4], s[0]) for s in sh]
symtab = [i for i, s in enumerate(sh) if s[1] == 2][0]
st = sh[symtab]; strtab = sh[st[6]][4]
syms = []
for i in range(st[5] // 16):
    n, v, sz, info, oth, shn = struct.unpack_from('<IIIBBH', d, st[4] + 16 * i)
    syms.append((nm(strtab, n), v, sz, info & 15, shn))
def secname(shn): return names[shn] if 0 < shn < len(names) else ('UND' if shn == 0 else str(shn))
out = collections.defaultdict(set)
for i, s in enumerate(sh):
    if s[1] != 4: continue
    tgt = s[7]; tname = names[tgt]
    if not tname.startswith('.app_ram'): continue
    funcs = sorted([(v, sz, n) for n, v, sz, t, shn in syms if shn == tgt and t == 2])
    for j in range(s[5] // 12):
        off, info, add = struct.unpack_from('<IIi', d, s[4] + 12 * j)
        typ = info & 255; sym = syms[info >> 8]

        ts = secname(sym[4])
        if ts.startswith('.app_ram'): continue
        tn = sym[0] if sym[3] != 3 else ts + f'+{add:#x}'
        caller = next((n for v, sz, n in funcs if v <= off < v + sz), '?')
        if typ == 2: out[(tn, ts)].add(caller)
for (tn, ts), c in sorted(out.items()): print(f"{tn} [{ts}] <- {' '.join(sorted(c))}")
