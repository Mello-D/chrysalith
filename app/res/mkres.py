# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Mello-D
"""The resource region's payload (fm1.toml resources; app/res/res.c reads it), run by the build's gen step:
    mkres.py GEN    writes GEN/chrys_res.bin (the payload) and GEN/chrys_res.h (the blobs' numbers, and what the
                    readers need to know of them at compile time)

The payload: "CRS1", the count of blobs, then a {u32 offset, u32 length} a blob (offsets from the payload's start),
then the blobs, each at a multiple of 4. Little-endian.

The blobs, in this order (a blob's number is its place):
    SM_KICK1 .. SM_RIDE   SMPL's nine samples (4-bit IMA ADPCM), taken from app/yh/drum_smpl_data.h (Yehnah's, kept
                          as copied: the image no longer includes it; SM_CRASH, SM_RIDE: tools/cymbal_data.py)
    TABLES                (2026-11-25) Yehnah's read-only tables, taken from her headers as copied (app/yh, unchanged):
                          every engine's presets and their name pools (preset_pack.h), HYBRID's and FMINI's factory
                          patches, FM6's voices, VECTOR's waves, TERRAIN's terrains, PLAITS' shapers. Their readers take
                          them through the region (app/res/yh_res.h: YH_TAB, YH_PK), so the image's copies go unused and
                          the compiler leaves them out; GEN/chrys_res_check.h checks each blob's size against them.

The update loader takes 80 bytes at offset 0xF00 of any sector between 0x93000 and 0xFC000 for an update record when
it reads "AT" at 0xF06 (and a CRC-16 that checks; base/bsp/loader/ldr_core.c), and wipes it. The region sits there,
so no sector of it may read "AT" at 0xF06: a blob that would is moved on by 8 bytes."""
import re
import struct
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent.parent
MAGIC = 0x31535243                             # "CRS1"
HEAD = 32                                      # device/res.c's commit record before the payload in the region
SECTOR = 4096


def c_arrays(path, names):
    """the named `static const uint8_t NAME[n] = {...};` arrays of a C header, and its `#define NAME_N v` values"""
    text = path.read_text()
    out, ns = {}, {}
    for name in names:
        m = re.search(r"static const uint8_t " + name + r"\[(\d+)\] = \{(.*?)\};", text, re.S)
        if not m:
            raise SystemExit(f"mkres: {name} not in {path}")
        data = bytes(int(v, 0) for v in m[2].replace("\n", " ").split(",") if v.strip())
        if len(data) != int(m[1]):
            raise SystemExit(f"mkres: {name}: {len(data)} bytes, declared {m[1]}")
        out[name] = data
        n = re.search(r"#define " + name + r"_N (\d+)", text)
        if not n:
            raise SystemExit(f"mkres: {name}_N not in {path}")
        ns[name] = int(n[1])
    return out, ns


def layout(blobs):
    """the blobs' offsets: each at a multiple of 4, moved on 8 bytes while a sector would read "AT" at 0xF06"""
    n = len(blobs)
    pad = [0] * n
    while True:
        offs, at = [], 8 + 8 * n
        for k, b in enumerate(blobs):
            at = (at + 3) & ~3
            at += pad[k]
            offs.append(at)
            at += len(b)
        body = bytearray(at)
        body[0:8] = struct.pack("<II", MAGIC, n)
        for k, b in enumerate(blobs):
            body[8 + 8 * k:16 + 8 * k] = struct.pack("<II", offs[k], len(b))
            body[offs[k]:offs[k] + len(b)] = b
        bad = None
        for s in range(0, HEAD + len(body), SECTOR):    # the region's sector s: payload offset s + 0xF06 - HEAD
            p = s + 0xF06 - HEAD
            if 0 <= p and p + 2 <= len(body) and body[p:p + 2] == b"AT":
                bad = p
                break
        if bad is None:
            return bytes(body)
        k = max(i for i in range(n) if offs[i] <= bad) if offs[0] <= bad else None
        if k is None:
            raise SystemExit("mkres: the table reads \"AT\" at a sector's 0xF06")
        pad[k] += 8


# (2026-11-25) Yehnah's tables moved into the region: (header under app/yh, array names). Their element types are read
# from the declarations; the blob holds the values little-endian, in C's order.
TABLES = [
    ("preset_pack.h", None),                    # every `static const ... NAME[` in it: the presets' rows and name pools
    ("eng_fmini_pack.h", ["FMINI_G_D", "FMINI_XP_D"]),
    ("tables/yehnah_fm6.h", ["FM6V_PK"]),
    ("vector_tables.h", ["VEC_WAVE"]),
    ("terrain_tables.h", ["TERRAIN"]),
    ("plaits_tables.h", ["PL_WS"]),
    ("prophet_data.h", ["PROPHET_XB", "PROPHET_XT"]),   # (2026-12-12) PROPHET's presets' packed extras: 5.7 KB, tools/prophet_presets.py; XT (2026-12-15)
    ("harp_j6.h", ["J6_TY", "J6_CH"]),          # (2026-12-15) the J-6 chord sets: 4 KB out of the image
    ("harp_gtr.h", ["GT_NOTES"]),               # (2026-12-15) GUITAR's chord shapes: 1.5 KB
    ("alloy_table.h", ["AL_TAB0", "AL_TAB1", "AL_TAB2", "AL_TAB6", "AL_TAB3", "AL_TAB4", "AL_TAB5"]),   # (2026-12-09) ALLOY's wavetable: 7 KB, tools/alloy_tables.py
]
CTYPES = {"char": "<b", "int8_t": "<b", "uint8_t": "<B", "int16_t": "<h", "uint16_t": "<H", "uint32_t": "<I"}


def c_tables(path, names):
    """the named `static const TYPE NAME[..]... = {...};` arrays of a C header as little-endian bytes (names None: every
    one), in the header's order"""
    text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", path.read_text(), flags=re.S)
    out = []
    for m in re.finditer(r"static const (\w+) (\w+)\[[^=;]*?=\s*\{", text):
        ctype, name = m[1], m[2]
        if names is not None and name not in names or ctype not in CTYPES:
            continue
        depth, i = 1, m.end()
        while depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        vals = [int(v, 0) for v in re.findall(r"-?(?:0[xX][0-9A-Fa-f]+|\d+)", text[m.end():i - 1])]
        out.append((name, b"".join(struct.pack(CTYPES[ctype], v) for v in vals)))
    got = [n for n, _ in out]
    if names is not None and got != names:
        raise SystemExit(f"mkres: {path.name}: found {got}, wanted {names}")
    return out


def main():
    gen = Path(sys.argv[1])
    sm = ["SM_KICK1", "SM_KICK2", "SM_SNARE1", "SM_SNARE2", "SM_HAT1", "SM_TOM1", "SM_HAT2", "SM_CRASH", "SM_RIDE"]
    data, ns = c_arrays(APP / "yh" / "drum_smpl_data.h", sm)
    names = list(sm)
    blobs = [data[s] for s in sm]
    pk = []                                             # the presets' rows: engine descriptors' .pk, a token each
    for hdr, want in TABLES:
        for nm, b in c_tables(APP / "yh" / hdr, want):
            names.append(nm)
            blobs.append(b)
            if hdr == "preset_pack.h" and nm.endswith("_PK"):
                pk.append(nm)
    payload = layout(blobs)
    gen.mkdir(parents=True, exist_ok=True)
    (gen / "chrys_res.bin").write_bytes(payload)
    h = ["/* generated by app/res/mkres.py: the resource region's blobs (app/res/res.h) */", "#pragma once",
         f"#define CHRYS_RES_MAGIC {MAGIC:#010x}u", "enum {"]
    h += [f"    RES_{nm}," for nm in names]
    h += ["    RES_N", "};"]
    h += [f"#define {s} RES_{s}   /* drum_smpl.c's SM_SMP: the blob */\n#define {s}_N {ns[s]}   /* samples */" for s in sm]
    (gen / "chrys_res.h").write_text("\n".join(h) + "\n")
    t = ["/* generated by app/res/mkres.py: the presets' rows as tokens (app/res/yh_res.h YH_PK), after preset_pack.h */",
         "#pragma once"]
    t += [f"#undef {nm}\n#define {nm} ((const uint8_t *)(uintptr_t)(RES_{nm} + 1u))" for nm in pk]
    (gen / "chrys_res_pk.h").write_text("\n".join(t) + "\n")
    c = ["/* generated by app/res/mkres.py: each moved table's blob as long as the image's copy (synth.c, after the engines) */",
         "#pragma once"]
    c += [f"_Static_assert(sizeof {nm} == {len(blobs[k])}u, \"mkres: {nm}\");"
          for k, nm in enumerate(names) if k >= len(sm) and nm not in pk]
    (gen / "chrys_res_check.h").write_text("\n".join(c) + "\n")
    print(f"  ok    resources {len(payload)} B ({len(blobs)} blobs)")


main()
