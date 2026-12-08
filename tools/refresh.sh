#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Rebuild and (re)start both servers in the background: the emulator on :8000 and the installer site on :8001
# (what ./test.sh and ./install.sh do, without holding the terminal). The post-commit hook runs it after every commit.
#   tools/refresh.sh [VERSION]       log: build/refresh.log
set -e
cd "$(dirname "$0")/.."
. tools/emsdk_env.sh
mkdir -p build
exec 9>build/refresh.lock
flock -n 9 || { echo "refresh: already running"; exit 0; }   # one at a time; the next commit starts it again
VER="${1:-0.1}"
PY=base/.venv/bin/python
[ -x "$PY" ] || PY=python3
{
    echo "== refresh $(date '+%F %T') $(git rev-parse --short HEAD 2>/dev/null)"
    ./build.sh --release "$VER"
    ./build.sh --web
    rm -rf build/site
    "$PY" base/tools/make_site.py app "app/build/chrysalith-$VER.fwsc" "$VER" build/site
    "$PY" tools/site_extras.py build/site   # the test builds in build/devbench-fw (tools/bench/devbench_pkgs.sh)
    pkill -f "tools/serve.py (app/build/emu|build/site) " || true
    sleep 1
    nohup python3 tools/serve.py app/build/emu 8000 > build/serve-emu.log 2>&1 9>&- &
    nohup python3 tools/serve.py build/site 8001 install/ > build/serve-site.log 2>&1 9>&- &
    echo "== emulator http://localhost:8000/   installer http://localhost:8001/install/"
} > build/refresh.log 2>&1
tail -1 build/refresh.log
