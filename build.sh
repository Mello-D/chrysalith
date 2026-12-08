#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build CHRYSALITH with fm1-base's build (base/tools/build.py; app/fm1.toml picks the parts).
#   ./build.sh                 the firmware: app/build/chrysalith.fwsc
#   ./build.sh --host          the host simulator (then app/build/host/chrysalith_host SCRIPT OUTDIR)
#   ./build.sh --web           the browser emulator
#   ./build.sh --release X.Y   a release build
# Toolchain: base/tools/setup_toolchain.sh (pinned, into base/.toolchain and base/.venv), or JIELI_TOOLCHAIN / AC79_SDK.
set -e
cd "$(dirname "$0")"
[ -f base/tools/build.py ] || { echo "build.sh: no fm1-base: git submodule update --init --recursive"; exit 1; }
PY="${PYTHON:-}"
if [ -z "$PY" ]; then
    if [ -x base/.venv/bin/python ]; then PY=base/.venv/bin/python; else PY=python3; fi
fi
exec "$PY" base/tools/build.py app "$@"
