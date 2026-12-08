#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the reverb shootout (host only): CHRYSALITH's synth as the FM-1 has it, Mutable Instruments' plate (app/plate)
# reverb (tools/shootout/mi_reverb.c). Scalar, no fused multiply-add, as the device.
#   tools/shootout/build.sh && build/shootout/shootout shootout
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/shootout
${CC:-cc} -O2 -ffp-contract=off -fno-tree-vectorize -std=gnu11 -w -DPLAT_HOST \
    -Iapp/synth -Iapp/yh -Iapp/yh/tables -Iapp/plate -Ibase/include -Itools/shootout \
    -o build/shootout/shootout tools/shootout/shootout.c app/synth/synth.c app/plate/mi_reverb.c -lm
echo "shootout: build/shootout/shootout"
