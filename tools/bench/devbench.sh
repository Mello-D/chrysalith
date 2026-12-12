#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The device's cost table (CPU-AUDIT.md Phase 0, item 3): a test firmware that times each effect alone (S5), every
# effect at half, the plate and each engine's chord (S4) at power-on, the audio held silent, and shows them in % of
# one core until a key is pressed (synth/bench_dev.c, ui/play.c bn_draw). Flash it, photograph the screen, then flash
# the normal firmware again. Built from a copy of app/ (build/bench/dev) with CHRYS_DEVBENCH 1 beside it.
#   tools/bench/devbench.sh           the firmware: build/bench/dev/build/chrysalith.fwsc
#   tools/bench/devbench.sh --host    the host simulator's, and its screen (build/bench/dev/devbench.png)
#   --fm6 first (either): instead, where FM6's cycles go (synth/bench_fm6.c: CHRYS_DEVBENCH 2)
#   --alloy first (either): instead, ALLOY's modules, a chord of four notes with VOICES 4 (synth/bench_alloy.c: CHRYS_DEVBENCH 3);
#   --alloy-roll: ten rolled patches for each WEIGHT, the largest and the mean cost and what the model thought (CHRYS_DEVBENCH 4)
set -e
cd "$(dirname "$0")/../.."
D=build/bench/dev
mkdir -p "$D"
rsync -a --delete --exclude=/build --exclude=/bench_cfg.h --exclude=/devbench.png app/ "$D/app/"
LEVEL=1
if [ "$1" = "--fm6" ]; then LEVEL=2; shift; fi
if [ "$1" = "--alloy" ]; then LEVEL=3; shift; fi
if [ "$1" = "--alloy-roll" ]; then LEVEL=4; shift; fi
echo "#define CHRYS_DEVBENCH $LEVEL" > "$D/app/bench_cfg.h"
# the bench firmware is a throwaway: its screen table takes some of the 8 KiB the build keeps spare (the level 1 build is under it too), so it keeps 4 KiB
export FM1B_POOL_SPARE=${FM1B_POOL_SPARE:-4096}
PY=python3
[ -x base/.venv/bin/python ] && PY=base/.venv/bin/python
if [ "$1" = "--host" ]; then
    "$PY" base/tools/build.py "$D/app" --host >/dev/null
    printf 'wait 3000\nshot devbench.png\n' > "$D/devbench.txt"
    "$D/app/build/host/chrysalith_host" "$D/devbench.txt" "$D" | tail -1
    echo "devbench: $D/devbench.png"
else
    "$PY" base/tools/build.py "$D/app" | tail -3
    echo "devbench: $D/app/build/chrysalith.fwsc"
fi
