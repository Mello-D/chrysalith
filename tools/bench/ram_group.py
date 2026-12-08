#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A test build's hot code into RAM (CPU-LEDGER.md, "the cache's size"). Edits a copy of app/ (tools/bench/
devbench_pkgs.sh --ram GROUP), never app/ itself. A group is a per-block call tree (read off the flash build's call
graph: its roots and every function they call):

  - MOVE: the tree's own functions get section .app_ram (plat.h PLAT_RAM_CODE's; clang 4 has no section pragma),
    FM6's hand loops (fm6_op_pi32.S) too;
  - COPY: the tree's functions that cold code in the flash calls too: a RAM copy NAME_r beside the original (and its
    prototype), and the calls inside the moved and copied bodies renamed;
  - OUT: functions of other units the tree calls: through a pointer from the moved bodies (rg_out[]);
  - IN: the roots that the flash calls directly: through a pointer at synth.c's calls (rg_in[]), the rest through
    the engines' tables;
  - fm1.toml ram_code_allow: the moved functions that call through a pointer.

base/tools/ramcode.py refuses a direct call between RAM and the flash (at the edge of a call's reach). Calling flash
code from RAM is safe here: the audio runs in an interrupt, and the flash is turned off only with interrupts off.
What a build still finds (a helper the compiler leaves out of line: the link's "relocation truncated") goes in
tools/bench/ram_group.json (copy / out).

  tools/bench/ram_group.py APP_COPY GROUP      GROUP: engines (FM6, the kit, the plate: B's engines)"""
import json
import re
import sys
from pathlib import Path

G = {
    "engines": dict(
        files=["yh/eng_fm6.c", "yh/fm6_core.c", "yh/eng_drum.c", "yh/drumx_voice.c", "yh/drum_lcd4.c",
               "plate/mi_reverb.c"],
        move=["drum_bus", "drum_mach_block", "drum_render", "drum_side_add", "drum_side_of", "drum_side_ramp",
              "dx_layer", "dx_run", "fm6_block", "fm6_op_fb", "fm6_render", "ld_ex", "ld_fire", "ld_metal_incs",
              "ld_run", "ld_sine", "ld_svf", "ld_svfc", "mi_reverb_process"],
        copy=["fm6_env_advance", "fm6_sync", "tsvf_coef_k", "yh_mulsh", "yh_umulsh", "yh_usmulsh"],
        out=["plat_core", "memset", "memcpy", "res_blob"],
        alias={"fm1_cnum": "plat_core"},              # macros for an OUT function (yh_compat.h)
        decl="uint32_t plat_core(void);\n",
        before='#include "eng_drum.c"',               # engines.c: where rg_out[] goes (before the group's files)
        after='#include "eng_fm6.c"',
        units={"plate/mi_reverb.c": '#include "mi_reverb.h"'},   # separate units: the base copies in them too                 # engines.c: the group's last file (the macros put back after)
        inn=["drum_bus", "drum_mach_block", "mi_reverb_process"],
        allow=["drum_bus", "drum_mach_block", "drum_render", "dx_run", "fm6_block", "fm6_render", "ld_fire"],
    ),
}
STATE = Path(__file__).with_name("ram_group.json")
SEC = '__attribute__((section(".app_ram"))) '


def nocomment(t):
    return re.sub(r"/\*.*?\*/", "", re.sub(r"//[^\n]*", "", t), flags=re.S)


def defs(src, fn):
    """(start, brace, end) of fn's file-scope definition in src, or None"""
    for m in re.finditer(r"^[A-Za-z_][^;{}\n]*\b" + fn + r"\s*\(", src, re.M):
        i = m.end()
        d = 1
        while d:                                     # past the parameter list
            d += {"(": 1, ")": -1}.get(src[i], 0)
            i += 1
        rest = nocomment(src[i:i + 400]).lstrip()
        if not rest.startswith("{") and not rest.startswith("__attribute__"):
            continue                                 # a prototype or a call
        b = src.index("{", i)
        d, j = 0, b
        while True:
            d += {"{": 1, "}": -1}.get(src[j], 0)
            j += 1
            if d == 0:
                return m.start(), b, j
    return None


def rename(body, names, to):
    for f in names:
        body = re.sub(r"\b" + f + r"(\s*\()", to(f) + r"\1", body)
    return body


def main(app, group):
    app, g = Path(app), dict(G[group])
    found = json.loads(STATE.read_text()).get(group, {}) if STATE.exists() else {}
    for k in ("copy", "out", "allow"):
        g[k] = g[k] + [f for f in found.get(k, []) if f not in g[k]]
    srcs = sorted(list(app.rglob("*.c")) + list(app.rglob("*.h")), key=lambda p: ("yh" not in p.parts, str(p)))
    texts = {p: p.read_text(encoding="utf-8") for p in srcs}
    inner = lambda t: rename(rename(rename(t, list(g.get("alias", {})), lambda f: g["alias"][f]),
                                    g["copy"], lambda f: f + "_r"), g["out"], lambda f: f"RG_OUT_{f}")
    done = set()
    for fn in g["move"] + g["copy"]:
        for p in srcs:
            d = defs(texts[p], fn)
            if not d:
                continue
            s, b, e = d
            t = texts[p]
            head, body = t[s:b], t[b:e]
            if fn in g["move"]:                      # (the copies as macros too, inside it: a call in a macro's
                cs = [c for c in g["copy"] if defs(t, c)]   # expansion: the plate's RD; only the file's own: 'dec'
                                                              # is a field in the kit's)
                new = ("".join(f"#define {c} {c}_r\n" for c in cs) + SEC + head + inner(body) + "\n" +
                       "".join(f"#undef {c}\n" for c in cs))
            else:                                    # the original stays; its RAM copy after it
                proto = SEC + re.sub(r"\b" + fn + r"(\s*\()", fn + r"_r\1", head, count=1).rstrip()
                new = head + body + "\n" + proto + "\n" + inner(body)
                for m in reversed(list(re.finditer(r"^[A-Za-z_][^;{}\n]*\b" + fn + r"\s*\([^;{]*\);", t[:s], re.M))):
                    pr = m.group(0)                  # its prototypes before it: the copy's too
                    t = t[:m.end()] + "\n" + SEC + re.sub(r"\b" + fn + r"(\s*\()", fn + r"_r\1", pr, count=1) + t[m.end():]
                    s += len(SEC) + len(pr) + 1
                    b += len(SEC) + len(pr) + 1
                    e += len(SEC) + len(pr) + 1
            texts[p] = t[:s] + new + t[e:]
            done.add(fn)
            if fn in g["move"]:
                break                                # (a copy beside every definition: one may be #if'd out)
    basecp = baseproto = ""                           # fm1-base's helpers (its headers, never edited): copies in
    for fn in [f for f in g["copy"] if f not in done]:   # the engines' prelude, after the header itself
        for h in sorted((Path(__file__).resolve().parents[2] / "base" / "include").glob("*.h")):
            t = h.read_text(encoding="utf-8")
            d = defs(t, fn)
            if d:
                s0, b, e = d
                hd = SEC + re.sub(r"\b" + fn + r"(\s*\()", fn + r"_r\1", t[s0:b], count=1)   # (inline kept: the
                # compiler inlines only within a section, so the copies are what lets the moved code inline them)
                baseproto += hd.rstrip() + ";\n"   # (declared first: the copies call each other's)
                basecp += hd + inner(t[b:e]) + "\n"
                g.setdefault("base_h", []).append(h.name)
                done.add(fn)
                break
    missing = [f for f in g["move"] + g["copy"] if f not in done]
    if missing:
        raise SystemExit(f"ram_group: no definition of {' '.join(missing)}")
    p = app / "yh/engines.c"
    out = (g["decl"] + "void *rg_out[] = {" + ", ".join(f"(void *){f}" for f in g["out"]) + "};\n" +
           "".join(f"#define RG_OUT_{f} ((__typeof__(&{f}))rg_out[{i}])\n" for i, f in enumerate(g["out"])))
    out = "".join(f'#include "{h}"\n' for h in dict.fromkeys(g.get("base_h", []))) + out + baseproto + basecp
    for a, f in g.get("alias", {}).items():         # a macro's call (per-core buffers: fm1_cnum()) is out of reach of
        out += f"#undef {a}\n#define {a}() RG_OUT_{f}()\n"   # the bodies' renames: the macro itself, in the files
    for f in g["out"]:                              # (a call inside a macro: res_blob in the kits' SM_ / YH_RES_)
        if f != "plat_core":
            out += f"#define {f}(...) RG_OUT_{f}(__VA_ARGS__)\n"
    assert texts[p].count(g["before"]) == 1 and texts[p].count(g["after"]) == 1
    texts[p] = texts[p].replace(g["before"], out + g["before"])
    texts[p] = texts[p].replace(g["after"], g["after"] + "\n" + "".join(f"#undef {f}\n" for f in g["out"]
                                                                          if f != "plat_core") + "".join(
        f"#undef {a}\n#define {a}() {f}()\n" for a, f in g.get("alias", {}).items()))
    p = app / "synth/synth.c"
    k = '#include "engines.c"'                      # (right after the engines: voice.c's part_block calls the kit)
    assert texts[p].count(k) == 1
    k = texts[p][texts[p].index(k):texts[p].index("\n", texts[p].index(k)) + 1]
    texts[p] = texts[p].replace(k, k + '#include "mi_reverb.h"\n' + "void *rg_in[] = {" + ", ".join(f"(void *){f}" for f in g["inn"]) + "};\n" +
                                "".join(f"#define {f}(...) ((__typeof__(&{f}))rg_in[{i}])(__VA_ARGS__)\n"
                                        for i, f in enumerate(g["inn"])))
    for f, k in g.get("units", {}).items():
        p = app / f
        assert texts[p].count(k) == 1
        texts[p] = texts[p].replace(k, k + "\n" + baseproto + basecp, 1)
    for p, t in texts.items():
        p.write_text(t, encoding="utf-8")
    p = app / "synth/fm6_op_pi32.S"
    s = p.read_text(encoding="utf-8")
    for k in ("ma", "ms", "na", "ns"):
        s = s.replace(f".section .text.fm6_op_{k},", f".section .app_ram.fm6_op_{k},")
    p.write_text(s, encoding="utf-8")
    p = app / "fm1.toml"
    s = p.read_text(encoding="utf-8")
    assert "ram_code_allow" not in s
    i = s.index("\n[") if "\n[" in s else len(s)
    p.write_text(s[:i] + "\nram_code_allow = [" + ", ".join(f'"{f}"' for f in g["allow"]) + "]   # (ram_group.py)\n"
                 + s[i:], encoding="utf-8")
    print(f"ram_group: {group}: {len(g['move'])} moved, {len(g['copy'])} copied, {len(g['out'])} out, "
          f"{len(g['inn'])} in")


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[2] not in G:
        sys.exit(__doc__)
    main(*sys.argv[1:])
