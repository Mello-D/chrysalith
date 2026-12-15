#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Test firmwares for the installer: release builds (0.1, the identity the installer checks) of commits, the devbench
# (tools/bench/devbench.sh's CHRYS_DEVBENCH 1) or the normal firmware, into build/devbench-fw/ with a label beside
# each. tools/site_extras.py puts every package there into the installer's firmware picker (tools/refresh.sh runs it,
# so the next refresh or commit shows them; run tools/site_extras.py build/site by hand to show them now).
#   tools/bench/devbench_pkgs.sh 638b359 d93e25b           the devbench at each commit
#   tools/bench/devbench_pkgs.sh --normal d93e25b          the normal firmware at a commit
#   tools/bench/devbench_pkgs.sh --normal --pad 260 5c553ea    with N stores of unrun code after layers.c's (the
#                                                          code after it shifts N: a test of the flash cache's layout)
#   tools/bench/devbench_pkgs.sh --normal --hot 256 638b359    with N stores of code RUN once a part a block, before
#                                                          its layers (~8 N bytes more hot code: a test of the cache's
#                                                          size, each call ~2 N cycles)
#   tools/bench/devbench_pkgs.sh --normal --ram engines HEAD   with a group's hot code in RAM (tools/bench/ram_group.py)
#   tools/bench/devbench_pkgs.sh --normal --stats HEAD   with the lattice page's readout (ui/view.c VW_STATS 1:
#                                                          frames a second, the drawing's share, a knob's build ms)
#   tools/bench/devbench_pkgs.sh --alloy HEAD / --alloy-roll HEAD   ALLOY's bench builds (devbench.sh --alloy, --alloy-roll)
#   tools/bench/devbench_pkgs.sh --clear                   take them all out of the picker
set -e
cd "$(dirname "$0")/../.."
OUT=build/devbench-fw
mkdir -p "$OUT"
if [ "$1" = "--clear" ]; then rm -f "$OUT"/*; echo "devbench_pkgs: $OUT emptied"; exit 0; fi
KIND=devbench
if [ "$1" = "--normal" ]; then KIND=normal; shift; fi
LVL=1
if [ "$1" = "--alloy" ]; then KIND=alloy; LVL=3; shift; fi
if [ "$1" = "--alloy-roll" ]; then KIND=alloyroll; LVL=4; shift; fi
PAD=0
if [ "$1" = "--pad" ]; then PAD=$2; shift 2; fi
HOT=0
if [ "$1" = "--hot" ]; then HOT=$2; shift 2; fi
RAM=
if [ "$1" = "--ram" ]; then RAM=$2; shift 2; fi
STATS=0
if [ "$1" = "--stats" ]; then STATS=1; shift; fi
[ $# -gt 0 ] || { sed -n '3,17p' "$0"; exit 1; }
PY=python3
[ -x base/.venv/bin/python ] && PY=base/.venv/bin/python
for c in "$@"; do
    sha=$(git rev-parse --short "$c")
    NAME=$KIND-$sha
    [ "$PAD" -gt 0 ] && NAME=$NAME-pad$PAD
    [ "$HOT" -gt 0 ] && NAME=$NAME-hot$HOT
    [ -n "$RAM" ] && NAME=$NAME-ram-$RAM
    [ "$STATS" = 1 ] && NAME=$NAME-stats
    D=build/bench/pkg/$NAME
    rm -rf "$D"
    mkdir -p "$D/docs/img"
    git archive "$sha" app | tar -x -C "$D"
    cp docs/img/screen.png "$D/docs/img/"
    [ "$KIND" != normal ] && echo "#define CHRYS_DEVBENCH $LVL" > "$D/app/bench_cfg.h"
    if [ "$KIND" = alloy ] && [ -f "$D/app/yh/alloy_table2.h" ] && grep -q "AL_TAB13" "$D/app/yh/alloy_table2.h"; then
        python3 tools/bench/trim_clav.py "$D/app/yh/alloy_table2.h"   # (the slot: tools/bench/trim_clav.py)
    fi
    if [ "$PAD" -gt 0 ]; then   # unrun bytes in layers.c's code, kept by one call from a cold setter (not the audio's)
        python3 - "$D/app/synth/layers.c" "$PAD" <<'PY'
import sys
p, n = sys.argv[1], int(sys.argv[2])
s = open(p).read()
k = "void synth_layer_modes(uint32_t part, const uint8_t *mode)\n{"
assert s.count(k) == 1, "synth_layer_modes moved"
# a function of n stores (~n * 8 B of code: tune n and check where part_block lands), after layers.c's last
# function, called only from the setter under a test that is never true
body = "".join(f"    ly_zarr[{i}] = 0x{(i * 2654435761 + 12345) & 0xFFFFFFFF:08x}u;\n" for i in range(n))
s = s.replace(k, "uint32_t ly_zarr[" + str(n) + "];\nvoid ly_zpad(void);\n" + k + "\n    if (part == 0xFFFFFFFFu) ly_zpad();")
s += "\n__attribute__((noinline)) void ly_zpad(void)\n{\n" + body + "}\n"
open(p, "w").write(s)
PY
    fi
    if [ "$HOT" -gt 0 ]; then   # run code: n stores, called before each part's layers every block (synth.c)
        python3 - "$D/app/synth/layers.c" "$D/app/synth/synth.c" "$HOT" <<'PY'
import sys
lp, sp, n = sys.argv[1], sys.argv[2], int(sys.argv[3])
body = "".join(f"    ly_zharr[{i}] = 0x{(i * 2246822519 + 777) & 0xFFFFFFFF:08x}u;\n" for i in range(n))
open(lp, "a").write(f"\nuint32_t ly_zharr[{n}];\n__attribute__((noinline)) void ly_zhot(void)\n{{\n" + body + "}\n")
s = open(sp).read()
k = "            on = lay_block(k, part, pl, pr, i, ly_bar);"
assert s.count(k) == 1, "synth.c's lay_block call moved"
open(sp, "w").write(s.replace(k, "            ly_zhot();\n" + k))
PY
    fi
    if [ "$STATS" = 1 ]; then
        grep -q '^#define VW_STATS 0 ' "$D/app/ui/view.c" || { echo "devbench_pkgs: VW_STATS moved"; exit 1; }
        sed -i 's/^#define VW_STATS 0 /#define VW_STATS 1 /' "$D/app/ui/view.c"
    fi
    [ -n "$RAM" ] && python3 tools/bench/ram_group.py "$D/app" "$RAM" > /dev/null
    FM1B_POOL_SPARE=4096 "$PY" base/tools/build.py "$D/app" --release 0.1 2>&1 | grep -E "^  ok +image|error" || true
    cp "$D/app/build/chrysalith-0.1.fwsc" "$OUT/$NAME.fwsc"
    if [ -f "$D/app/build/chrysalith-0.1-res.bin" ]; then cp "$D/app/build/chrysalith-0.1-res.bin" "$OUT/$NAME-res.bin"; fi
    when=$(git log -1 --format=%cd --date=format:'%Y-%m-%d %H:%M' "$sha")
    if [ "$KIND" = devbench ]; then label="DEVBENCH (cost table) at $sha, $when"; elif [ "$KIND" = alloy ]; then label="DEVBENCH ALLOY modules (4 notes) at $sha, $when (CLAV bank table left out to fit)"; elif [ "$KIND" = alloyroll ]; then label="DEVBENCH ALLOY rolled patches by WEIGHT at $sha, $when"; else label="Normal firmware at $sha, $when"; fi
    [ "$PAD" -gt 0 ] && label="$label, engines shifted (pad $PAD)"
    [ "$HOT" -gt 0 ] && label="$label, + hot filler ($HOT stores)"
    [ -n "$RAM" ] && label="$label, $RAM in RAM"
    [ "$STATS" = 1 ] && label="$label, lattice readout (fps, drawing %, build ms)"
    printf '%s\n' "$label" > "$OUT/$NAME.txt"
    echo "devbench_pkgs: $OUT/$NAME.fwsc"
done
